#pragma once
// A large RAM store that an engine can give back to the system while nobody uses it, and fill again in the background.
//
// The store is one address range in blocks.  The addresses never change; a block is either live (committed, filled and pinned) or
// missing.  release() makes every block missing.  refill() commits, fills and pins the missing ones on threads of its own, and the
// engine picks up what is ready with take_ready(), on its own thread: until then a block is not live and nobody reads it.
//
// The store knows when memory comes and goes.  The engine knows what is in it: its hooks fill a block and pin it for the card.
// A block that cannot be committed or filled stays missing and the next refill() tries it again, so the data must also exist elsewhere.
#include "strata/io/direct_io_queue.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <climits>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace strata::core {

class RamBlockStore {
public:
    /// Called until the store is closed or destroyed: what they use must live longer.
    struct Hooks {
        std::function<bool(int block)> fill;               // writes the bytes of a committed block (refill threads)
        std::function<bool(uint8_t* p, size_t n)> pin;     // page-locks a block; false: it stays usable, only pageable
        std::function<void(uint8_t* p, size_t n)> unpin;   // before the pages of a pinned block go away
        std::function<void()> on_thread;                   // once on every refill thread (e.g. select the card)
    };

    RamBlockStore() = default;
    ~RamBlockStore() { close(); }
    RamBlockStore(const RamBlockStore&) = delete;
    RamBlockStore& operator=(const RamBlockStore&) = delete;

    /// Commits `bytes` in blocks of `block_bytes` (a multiple of 4096).  The blocks are live; the caller fills them, then calls pin_live().
    bool open(size_t bytes, size_t block_bytes, Hooks hooks) {
        if (base_ || bytes == 0 || block_bytes == 0 || block_bytes % io::kDirectAlign != 0 || !hooks.fill) return false;
        const size_t whole = (size_t)io::align_up(bytes);
        uint8_t* p = static_cast<uint8_t*>(io::reserve_va(whole));
        if (!p) return false;
        if (!io::commit_va(p, whole)) { io::release_va(p, whole); return false; }
        base_ = p;
        bytes_ = whole;
        block_ = block_bytes;
        hooks_ = std::move(hooks);
        blocks_.assign((whole + block_bytes - 1) / block_bytes, Block{true, false});
        return true;
    }
    /// Only when no thread and no card reads the store.
    void close() {
        if (!base_) return;
        { std::lock_guard<std::mutex> lk(mu_); quit_ = true; }
        cv_.notify_all();
        join();
        ready_.clear();
        for (int b = 0; b < count(); ++b) drop(b);
        io::release_va(base_, bytes_);
        base_ = nullptr;
        bytes_ = 0;
        blocks_.clear();
        quit_ = false;
    }

    uint8_t* base() const { return base_; }
    size_t bytes() const { return bytes_; }
    int count() const { return (int)blocks_.size(); }
    int block_of(size_t offset) const { return (int)(offset / block_); }
    size_t block_bytes(int b) const { return std::min(block_, bytes_ - (size_t)b * block_); }
    bool live(int b) const { return blocks_[(size_t)b].live; }
    size_t live_bytes() const {
        size_t n = 0;
        for (int b = 0; b < count(); ++b) n += live(b) ? block_bytes(b) : 0;
        return n;
    }

    /// Pins the live blocks that are not; returns how many stay pageable.
    int pin_live() {
        int bad = 0;
        for (int b = 0; b < count(); ++b) {
            Block& k = blocks_[(size_t)b];
            if (!k.live || k.pinned) continue;
            k.pinned = hooks_.pin && hooks_.pin(at(b), block_bytes(b));
            bad += !k.pinned;
        }
        return bad;
    }

    /// Idle seconds after which the owner should call release(); 0: never.
    void set_idle(int seconds) { idle_s_ = std::max(0, seconds); }
    /// How long to wait for work before release(); 0: nothing to give back, or never.
    int release_after() const { return idle_s_ > 0 && (refilling() || live_bytes() > 0) ? idle_s_ : 0; }

    /// Gives the last `most` live blocks back to the system, all by default; returns the bytes.  The caller has taken its data out of the blocks (take_ready(.., true)
    /// first) and no thread and no card reads them.
    size_t release(int most = INT_MAX) {
        size_t n = 0;
        for (int b = count(); b-- > 0 && most > 0;) if (live(b)) { n += drop(b); --most; }
        return n;
    }

    std::vector<int> missing() const {
        std::vector<int> v;
        for (int b = 0; b < count(); ++b) if (!live(b)) v.push_back(b);
        return v;
    }
    bool refilling() const { return !threads_.empty(); }
    /// Fills the first `most` missing blocks in the background.  The threads start at resume(), or after `hold`: a request that reads from the same
    /// drive goes first.  False: nothing is missing, or a refill is running.
    bool refill(int threads, std::chrono::milliseconds hold = std::chrono::milliseconds(0), int most = INT_MAX) {
        if (!base_ || refilling()) return false;
        todo_ = missing();
        if (todo_.size() > (size_t)std::max(0, most)) todo_.resize((size_t)std::max(0, most));
        if (todo_.empty()) return false;
        next_ = 0;
        pending_ = (int)todo_.size();
        failed_ = 0;
        held_ = hold.count() > 0;
        const auto until = std::chrono::steady_clock::now() + hold;
        for (int t = 0; t < std::max(1, threads); ++t) threads_.emplace_back([this, until] { work(until); });
        return true;
    }
    void resume() {
        { std::lock_guard<std::mutex> lk(mu_); held_ = false; }
        cv_.notify_all();
    }
    /// Blocks that became live since the last call.  `wait`: all those of the running refill.
    std::vector<int> take_ready(bool wait = false) {
        std::vector<int> v;
        if (!refilling() || (!wait && done_.load(std::memory_order_acquire) == 0)) return v;
        if (wait) { resume(); join(); }
        int done;
        {
            std::lock_guard<std::mutex> lk(mu_);
            v.swap(ready_);
            done = done_.exchange(0, std::memory_order_acq_rel);
        }
        for (int b : v) blocks_[(size_t)b].live = true;
        pending_ -= done;
        if (pending_ == 0) join();
        return v;
    }
    /// Blocks of the last refill that could not be committed or filled.
    int failed() const { return failed_.load(std::memory_order_acquire); }

private:
    struct Block { bool live, pinned; };
    uint8_t* at(int b) const { return base_ + (size_t)b * block_; }
    size_t drop(int b) {
        Block& k = blocks_[(size_t)b];
        if (k.pinned && hooks_.unpin) hooks_.unpin(at(b), block_bytes(b));
        k.pinned = false;
        if (!k.live) return 0;
        io::decommit_va(at(b), block_bytes(b));
        k.live = false;
        return block_bytes(b);
    }
    void join() {
        for (auto& t : threads_) t.join();
        threads_.clear();
    }
    void work(std::chrono::steady_clock::time_point until) {
        if (hooks_.on_thread) hooks_.on_thread();
        {
            std::unique_lock<std::mutex> lk(mu_);
            cv_.wait_until(lk, until, [this] { return !held_ || quit_; });
        }
        for (size_t i; (i = next_.fetch_add(1)) < todo_.size();) {
            { std::lock_guard<std::mutex> lk(mu_); if (quit_) return; }
            const int b = todo_[i];
            const bool have = io::commit_va(at(b), block_bytes(b)), ok = have && hooks_.fill(b);
            if (ok) blocks_[(size_t)b].pinned = hooks_.pin && hooks_.pin(at(b), block_bytes(b));
            else if (have) io::decommit_va(at(b), block_bytes(b));
            if (!ok) failed_.fetch_add(1, std::memory_order_release);
            std::lock_guard<std::mutex> lk(mu_);
            if (ok) ready_.push_back(b);
            done_.fetch_add(1, std::memory_order_release);
        }
    }

    uint8_t* base_ = nullptr;
    size_t bytes_ = 0, block_ = 1;
    Hooks hooks_;
    std::vector<Block> blocks_;   // live: written by the owner only; pinned: by the one thread that fills the block, before it is ready
    int idle_s_ = 0;
    std::vector<int> todo_, ready_;
    std::vector<std::thread> threads_;
    std::atomic<size_t> next_{0};
    std::atomic<int> done_{0}, failed_{0};
    int pending_ = 0;
    std::mutex mu_;
    std::condition_variable cv_;
    bool held_ = false, quit_ = false;
};

}  // namespace strata::core
