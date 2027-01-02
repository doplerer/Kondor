// The rules of strata/core/draft_rank.hpp on the CPU: layout, levels, table sums, IQ4_XS, and that the best token survives the ranking.
#include "strata/core/draft_rank.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <set>
#include <vector>

namespace dr = strata::core::draft_rank;

static int fails = 0;
static void expect(bool ok, const char* what) { std::printf("%s: %s\n", ok ? "PASS" : "FAIL", what); fails += !ok; }

int main() {
    expect(dr::supported(23, 3072, 262144) && dr::supported(23, 2048, 16384), "heads that can be ranked");
    expect(!dr::supported(14, 3072, 262144) && !dr::supported(23, 2560, 262144) && !dr::supported(23, 3072, 248320) && !dr::supported(23, 3072, 2 * 262144) && !dr::supported(23, 0, 0), "the others are refused");

    {   // every token is in one part, and every group of signs in one place
        const int V = 32768, N = 1024;
        std::vector<int> seen(V);
        for (int c = 0; c < dr::CHUNKS; ++c) for (int i = 0; i < V / dr::CHUNKS; ++i) { const int t = dr::chunk_token(c, i); if (t >= 0 && t < V) ++seen[t]; }
        expect(std::all_of(seen.begin(), seen.end(), [](int n) { return n == 1; }), "the parts cover the vocabulary once");
        std::vector<int> used((size_t)V * N / 128);
        for (int t = 0; t < V; ++t) for (int w = 0; w < N / 128; ++w) ++used[dr::sign_index(t, w, N)];
        expect(std::all_of(used.begin(), used.end(), [](int n) { return n == 1; }), "the signs fill their buffer once");
    }
    {   // odd levels, nearest, and halves that give the sum back
        bool odd = true, near = true, back = true, fits = true;
        for (int i = -400; i <= 400; ++i) {
            const float x = i * .05f + .003f;
            const int l = dr::level(x, 1.f);
            odd &= (l & 1) != 0 && std::abs(l) <= dr::TOP_LEVEL;
            near &= std::fabs(x) > 16.f || std::fabs(x - l) <= 1.001f;
            for (bool plus : {false, true}) { fits &= dr::half(l, plus) * 16 <= 255; back &= dr::whole((int)dr::half(l, plus), 1) == (plus ? l : -l); }
        }
        expect(odd, "levels are odd and bounded");
        expect(near, "the nearest level");
        expect(back, "the halves give sign x level back");
        expect(fits, "sixteen columns fit in a byte");
    }
    {   // the format, against its definition: 16 low halves, then 16 high ones
        uint8_t b[dr::IQ4_XS_BYTES];
        std::mt19937 rng(3);
        for (uint8_t& v : b) v = (uint8_t)rng();
        bool ok = true;
        for (int g = 0; g < 8; ++g) {
            const int lo = g % 2 ? b[4 + g / 2] / 16 : b[4 + g / 2] % 16, hi = (b[2] + 256 * b[3]) / (1 << (2 * g)) % 4;
            ok &= dr::iq4_scale(b, g) == lo + 16 * hi - 32;
            uint32_t q[4];
            std::memcpy(q, b + 8 + g * 16, 16);
            for (int i = 0; i < 32; ++i) ok &= (int)dr::iq4_code(q, i) == (i < 16 ? b[8 + g * 16 + i] % 16 : b[8 + g * 16 + i - 16] / 16);
        }
        expect(ok, "IQ4_XS scales and codes");
    }
    {   // the whole method on a made-up head: the best token must be among the kept ones
        const int V = 16384, N = 1024, tries = 24;
        std::mt19937 rng(11);
        std::normal_distribution<float> g;
        std::vector<float> W((size_t)V * N), mean(V);
        for (float& w : W) w = g(rng);
        for (int t = 0; t < V; ++t) { float a = 0; for (int c = 0; c < N; ++c) a += std::fabs(W[(size_t)t * N + c]); mean[t] = a / N; }
        int found = 0;
        bool sums = true;
        for (int k = 0; k < tries; ++k) {
            const int target = (int)(rng() % V);
            std::vector<float> x(N);
            for (int c = 0; c < N; ++c) x[c] = .25f * W[(size_t)target * N + c] + g(rng);
            float largest = 0, step = 0, least = 1e30f;
            for (float v : x) largest = std::max(largest, std::fabs(v));
            for (int s = 0; s < dr::STEPS; ++s) { const float d = dr::step_of(s, largest); float e = 0; for (float v : x) { const float q = v - d * dr::level(v, d); e += q * q; } if (e < least) { least = e; step = d; } }
            int best = 0;
            float top = -1e30f;
            std::vector<float> score(V);
            for (int t = 0; t < V; ++t) {
                int halves = 0, direct = 0;
                float real = 0;
                for (int c = 0; c < N; ++c) {
                    const float w = W[(size_t)t * N + c];
                    const int l = dr::level(x[c], step);
                    halves += (int)dr::half(l, w >= 0);
                    direct += w >= 0 ? l : -l;
                    real += w * x[c];
                }
                sums &= dr::whole(halves, N) == direct;
                score[t] = mean[t] * (float)direct;
                if (real > top) { top = real; best = t; }
            }
            const int c = best / dr::STRIP % dr::CHUNKS;
            int better = 0;
            for (int i = 0; i < V / dr::CHUNKS; ++i) better += score[dr::chunk_token(c, i)] > score[best];
            found += better < dr::KEEP;
        }
        expect(sums, "the table sums are the sums of sign x level");
        expect(found == tries, "the best token is kept");
    }
    if (fails) std::fprintf(stderr, "draft_rank: %d checks failed\n", fails);
    return fails != 0;
}
