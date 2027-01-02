// RamBlockStore: memory that goes back to the system and is filled again, with the pin and fill hooks of an engine replaced by counters.
#include "strata/core/ram_block_store.hpp"

#include <cstdio>
#include <cstring>
#include <set>

using strata::core::RamBlockStore;
using namespace std::chrono_literals;

static int checks = 0, failures = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++failures; std::fprintf(stderr, "ram_block_store_test line %d: %s\n", __LINE__, #c); } } while (0)

namespace {
constexpr size_t BLOCK = 1 << 20, BYTES = 5 * BLOCK + 12345;   // the last block is short
struct Engine {
    std::mutex mu;
    std::set<uint8_t*> pinned;
    std::atomic<int> fills{0}, threads{0}, bad_block{-1};
    std::atomic<bool> can_pin{true};
    RamBlockStore store;   // last: it goes first, and its hooks use the members above
    RamBlockStore::Hooks hooks() {
        RamBlockStore::Hooks h;
        h.fill = [this](int b) {
            ++fills;
            if (b == bad_block) return false;
            std::memset(store.base() + (size_t)b * BLOCK, b + 1, store.block_bytes(b));
            return true;
        };
        h.pin = [this](uint8_t* p, size_t) { std::lock_guard<std::mutex> lk(mu); return can_pin && pinned.insert(p).second; };
        h.unpin = [this](uint8_t* p, size_t) { std::lock_guard<std::mutex> lk(mu); CHECK(pinned.erase(p) == 1); };
        h.on_thread = [this] { ++threads; };
        return h;
    }
    bool filled(int b) const {
        const uint8_t* p = store.base() + (size_t)b * BLOCK;
        for (size_t i = 0; i < store.block_bytes(b); ++i) if (p[i] != (uint8_t)(b + 1)) return false;
        return true;
    }
    bool open() {
        if (!store.open(BYTES, BLOCK, hooks())) return false;
        for (int b = 0; b < store.count(); ++b) std::memset(store.base() + (size_t)b * BLOCK, b + 1, store.block_bytes(b));
        return true;
    }
};
}  // namespace

int main() {
    {   // geometry and bad arguments
        Engine e;
        CHECK(!e.store.open(0, BLOCK, e.hooks()) && !e.store.open(BYTES, 1000, e.hooks()) && !e.store.open(BYTES, BLOCK, {}));
        CHECK(e.open() && !e.store.open(BYTES, BLOCK, e.hooks()));
        CHECK(e.store.count() == 6 && e.store.bytes() == 5 * BLOCK + 16384 && e.store.block_bytes(5) == 16384);
        CHECK(e.store.block_of(BLOCK - 1) == 0 && e.store.block_of(BLOCK) == 1 && e.store.live_bytes() == e.store.bytes());
        CHECK(e.store.missing().empty() && !e.store.refill(4) && e.store.take_ready(true).empty());
    }
    {   // release, refill, several times: same addresses, right bytes, every pin undone
        Engine e;
        CHECK(e.open() && e.store.pin_live() == 0 && e.pinned.size() == 6);
        uint8_t* const base = e.store.base();
        for (int turn = 0; turn < 20; ++turn) {
            CHECK(e.store.release() == e.store.bytes() && e.pinned.empty() && e.store.live_bytes() == 0 && e.store.missing().size() == 6);
            CHECK(e.store.release() == 0);
            CHECK(e.store.refill(3) && !e.store.refill(3));
            std::set<int> got;
            if (turn % 2) for (int b : e.store.take_ready(true)) got.insert(b);
            else while (e.store.refilling()) for (int b : e.store.take_ready()) { CHECK(e.store.live(b) && got.insert(b).second); }
            CHECK(got.size() == 6 && !e.store.refilling() && e.store.failed() == 0 && e.store.base() == base && e.pinned.size() == 6);
            for (int b = 0; b < 6; ++b) CHECK(e.store.live(b) && e.filled(b));
        }
        CHECK(e.fills == 120 && e.threads == 60);
        e.store.close();
        CHECK(e.pinned.empty() && !e.store.base() && e.store.count() == 0);
    }
    {   // a block that cannot be filled stays missing, and the next refill brings it
        Engine e;
        CHECK(e.open() && e.store.release() > 0);
        e.bad_block = 2;
        CHECK(e.store.refill(4) && e.store.take_ready(true).size() == 5 && e.store.failed() == 1 && e.store.missing() == std::vector<int>{2});
        e.bad_block = -1;
        CHECK(e.store.refill(4) && e.store.take_ready(true) == std::vector<int>{2} && e.store.failed() == 0 && e.filled(2));
    }
    {   // the system refuses to pin: the block is live all the same, and is not unpinned
        Engine e;
        e.can_pin = false;
        CHECK(e.open() && e.store.pin_live() == 6 && e.store.release() > 0 && e.store.refill(2) && e.store.take_ready(true).size() == 6);
        e.can_pin = true;
        CHECK(e.store.pin_live() == 0 && e.pinned.size() == 6);
    }
    {   // a part of the store: the last live blocks go, the first missing ones come back
        Engine e;
        CHECK(e.open() && e.store.pin_live() == 0);
        CHECK(e.store.release(0) == 0 && e.store.release(2) == BLOCK + 16384 && e.store.missing() == (std::vector<int>{4, 5}) && e.pinned.size() == 4);
        CHECK(e.store.release(1) == BLOCK && e.store.missing() == (std::vector<int>{3, 4, 5}));
        CHECK(!e.store.refill(2, 0ms, 0) && e.store.refill(2, 0ms, 2) && e.store.take_ready(true).size() == 2);
        CHECK(e.store.missing() == std::vector<int>{5} && e.filled(0) && e.filled(3) && e.filled(4) && e.pinned.size() == 5);
        CHECK(e.store.refill(2, 0ms, 99) && e.store.take_ready(true).size() == 1 && e.store.missing().empty());
    }
    {   // the refill waits for resume(), or for its time; what is not taken is not live
        Engine e;
        CHECK(e.open() && e.store.release() > 0 && e.store.refill(2, 60s));
        std::this_thread::sleep_for(50ms);
        CHECK(e.fills == 0 && e.store.take_ready().empty() && e.store.live_bytes() == 0);
        e.store.resume();
        while (e.fills < 6) std::this_thread::yield();
        CHECK(e.store.live_bytes() == 0 && e.store.take_ready(true).size() == 6);
        e.fills = 0;
        CHECK(e.store.release() > 0 && e.store.refill(2, 20ms));
        while (e.fills < 6) std::this_thread::yield();
        CHECK(e.store.take_ready(true).size() == 6);
    }
    {   // closed in the middle of a held refill, and of a running one
        for (int k = 0; k < 2; ++k) {
            Engine e;
            CHECK(e.open() && e.store.release() > 0 && e.store.refill(4, k ? 0s : 60s));
            e.store.close();
            CHECK(e.pinned.empty() && !e.store.refilling());
            CHECK(e.open() && e.store.live_bytes() == e.store.bytes());
        }
    }
    {   // when to give the memory back
        Engine e;
        CHECK(e.open() && e.store.release_after() == 0);
        e.store.set_idle(300);
        CHECK(e.store.release_after() == 300);
        e.store.release();
        CHECK(e.store.release_after() == 0 && e.store.refill(1, 60s) && e.store.release_after() == 300);
    }
    std::printf("ram_block_store_test: %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
