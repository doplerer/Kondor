// DirectIoFile (strata/io/direct_io_queue.hpp): direct reads at any offset, with and without the handle of the system file cache.
#include "strata/io/direct_io_queue.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>

using namespace strata::io;

static int checks = 0, failures = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++failures; std::fprintf(stderr, "direct_io_file_test line %d: %s\n", __LINE__, #c); } } while (0)

int main() {
    const auto path = std::filesystem::temp_directory_path() / ("strata_direct_io_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::vector<uint8_t> data((3u << 20) + 777);   // the last sector is short
    for (size_t i = 0; i < data.size(); ++i) data[i] = (uint8_t)(i * 2654435761u >> 13);
    { std::ofstream f(path, std::ios::binary); f.write((const char*)data.data(), (std::streamsize)data.size()); }

    for (const bool keep : {true, false}) {
        DirectIoFile f;
        CHECK(f.open(path.string(), true, keep) && f.is_open() && f.file_size() == data.size());
        if (!f.direct_ok()) { std::printf("direct_io_file_test: this file system has no direct reads\n"); continue; }
        std::vector<uint8_t> out(data.size());
        CHECK(f.pread_buffered(out.data(), 5, 1000) == keep);   // without the handle a cached read says no, it does not fail later
        std::atomic<int> bad{0};
        std::vector<std::thread> th;
        for (int t = 0; t < 8; ++t) th.emplace_back([&, t] {
            auto* b = (uint8_t*)alloc_aligned((1u << 20) + kPlaneSlack);
            for (uint64_t i = 0; i < 40; ++i) {
                const uint64_t off = (i * 7919 * 97 + (uint64_t)t * 1000003) % data.size(), n = std::min<uint64_t>(data.size() - off, 1 + (i * 52361) % (1u << 20));
                if (!f.pread_direct_aligned(b, off, n) || std::memcmp(b + (off - align_down(off)), data.data() + off, (size_t)n) != 0) ++bad;
            }
            if (f.pread_direct_aligned(b, data.size() - 10, 11)) ++bad;   // past the end
            free_aligned(b, (1u << 20) + kPlaneSlack);
        });
        for (auto& t : th) t.join();
        CHECK(bad == 0);
        DirectIoFile g = std::move(f);
        CHECK(g.is_open() && g.direct_ok() && !f.is_open());
        g.close();
        CHECK(!g.is_open());
    }
    {   // direct reads not wanted: the cached handle stays whatever `keep_buffered` says
        DirectIoFile f;
        std::vector<uint8_t> out(1000);
        CHECK(f.open(path.string(), false, false) && !f.direct_ok() && f.pread_buffered(out.data(), 5, 1000) && std::memcmp(out.data(), data.data() + 5, 1000) == 0);
    }
    std::error_code ec;
    std::filesystem::remove(path, ec);
    CHECK(!ec);
    std::printf("direct_io_file_test: %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
