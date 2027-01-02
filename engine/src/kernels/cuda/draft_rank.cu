// src/kernels/cuda/draft_rank.cu - see strata/core/draft_rank.hpp for the method and the layout.
//
// MIT License
// Copyright (c) 2026 Niko1221 and the Strata contributors
#include "strata/kernels/draft_rank.hpp"

#include <cuda_runtime.h>

#include <new>

namespace strata::kernels {

namespace dr = strata::core::draft_rank;

struct DraftRankHead {
    const uint8_t* raw;   // [V][N / 256][136]
    uint4* signs;         // dr::sign_index
    float* mean;          // [V] mean |weight|
    uint2* halves;        // [2][N]: dr::half of each column for minus and for plus, a byte per row
    int32_t* kept;        // [ROWS][CHUNKS][KEEP]
    int N, V;
};

namespace {

__device__ __forceinline__ float half_to_float(uint32_t h) {
    const uint32_t s = (h & 0x8000u) << 16, e = (h >> 10) & 31, m = h & 1023;
    return e ? __uint_as_float(s | (e + 112) << 23 | m << 13) : (s ? -1.f : 1.f) * (float)m * 5.9604645e-8f;
}
// the group g of 32 weights of a token: its codes, and the factor of their values
__device__ __forceinline__ float group(const uint8_t* row, int g, uint32_t q[4]) {
    const uint8_t* b = row + (g >> 3) * dr::IQ4_XS_BYTES;
    const uint2 *p = reinterpret_cast<const uint2*>(b + 8 + (g & 7) * 16), u = p[0], v = p[1];
    q[0] = u.x; q[1] = u.y; q[2] = v.x; q[3] = v.y;
    return half_to_float(*reinterpret_cast<const uint16_t*>(b)) * (float)dr::iq4_scale(b, g & 7);
}

__constant__ float VALUES[16] = {-127, -104, -83, -65, -49, -35, -22, -10, 1, 13, 25, 38, 53, 69, 89, 113};

// a block per strip, a thread per token
__global__ void k_build(const uint8_t* __restrict__ raw, uint4* __restrict__ signs, float* __restrict__ mean, int N) {
    const int token = blockIdx.x * dr::STRIP + threadIdx.x;
    const uint8_t* row = raw + (size_t)token * (N / 256 * dr::IQ4_XS_BYTES);
    float a = 0;
    for (int w = 0; w < N / 128; ++w) {
        uint32_t o[4];
        for (int k = 0; k < 4; ++k) {
            uint32_t q[4];
            const float f = group(row, w * 4 + k, q);
            o[k] = 0;
            for (int i = 0; i < 32; ++i) {
                const float v = f * VALUES[dr::iq4_code(q, i)];
                o[k] |= (uint32_t)(v >= 0) << i;
                a += fabsf(v);
            }
        }
        signs[dr::sign_index(token, w, N)] = make_uint4(o[0], o[1], o[2], o[3]);
    }
    mean[token] = a / N;
}

// a block per row, 256 threads; the rows that are not used are zeros
__global__ void k_levels(const float* __restrict__ x, uint8_t* __restrict__ halves, int rows, int N) {
    extern __shared__ float s[];
    const int r = blockIdx.x, t = threadIdx.x;
    auto at = [&](int c) { return r < rows ? x[(size_t)r * N + c] : 0.f; };
    float largest = 0, lost[dr::STEPS] = {};
    for (int c = t; c < N; c += 256) largest = fmaxf(largest, fabsf(at(c)));
    s[t] = largest;
    for (int n = 128; n; n >>= 1) { __syncthreads(); if (t < n) s[t] = fmaxf(s[t], s[t + n]); }
    __syncthreads();
    largest = fmaxf(s[0], 1e-20f);
    for (int k = 0; k < dr::STEPS; ++k) {
        const float d = dr::step_of(k, largest);
        for (int c = t; c < N; c += 256) { const float v = at(c), e = v - d * dr::level(v, d); lost[k] += e * e; }
    }
    __syncthreads();
    for (int k = 0; k < dr::STEPS; ++k) s[t * dr::STEPS + k] = lost[k];
    for (int n = 128; n; n >>= 1) { __syncthreads(); if (t < n) for (int k = 0; k < dr::STEPS; ++k) s[t * dr::STEPS + k] += s[(t + n) * dr::STEPS + k]; }
    __syncthreads();
    int best = 0;
    for (int k = 1; k < dr::STEPS; ++k) if (s[k] < s[best]) best = k;
    const float d = dr::step_of(best, largest);
    for (int c = t; c < N; c += 256) {
        const int l = dr::level(at(c), d);
        halves[(size_t)c * dr::ROWS + r] = (uint8_t)dr::half(l, false);
        halves[(size_t)(N + c) * dr::ROWS + r] = (uint8_t)dr::half(l, true);
    }
}

// The ranking. The table of PASS columns: for 4 columns and their 4 signs, the sum of the halves of the 8 rows.
constexpr int RANK_THREADS = 512, RANK_STRIPS = 2;  // strips per warp
__global__ void k_rank(const uint4* __restrict__ signs, const float* __restrict__ mean, const uint2* __restrict__ halves, float* __restrict__ out, int N, int V, int rows) {
    __shared__ uint2 table[dr::PASS / 4 * 16];
    const int t = threadIdx.x, lane = t & 31, first = (blockIdx.x * (RANK_THREADS / 32) + (t >> 5)) * RANK_STRIPS, strips = V / dr::STRIP;
    int sum[RANK_STRIPS][dr::ROWS] = {};
    for (int from = 0; from < N; from += dr::PASS) {
        if (from) __syncthreads();
        for (int e = t; e < dr::PASS * 4; e += RANK_THREADS) {
            uint2 s = make_uint2(0, 0);
            for (int j = 0; j < 4; ++j) { const uint2 a = halves[((e >> j) & 1) * N + from + (e >> 4) * 4 + j]; s.x += a.x; s.y += a.y; }
            table[e] = s;
        }
        __syncthreads();
        for (int n = 0; n < RANK_STRIPS && first + n < strips; ++n) {
            uint32_t a0 = 0, a1 = 0, b0 = 0, b1 = 0;  // two rows each, 16 bits a row
            #pragma unroll 1
            for (int w = 0; w < dr::PASS / 128; ++w) {
                const uint4 v = signs[dr::sign_index((first + n) * dr::STRIP + lane, from / 128 + w, N)];
                const uint32_t q[4] = {v.x, v.y, v.z, v.w};
                const uint8_t* base = reinterpret_cast<const uint8_t*>(table + w * 32 * 16);
                #pragma unroll
                for (int i = 0; i < 32; i += 4) {  // four entries of at most 60 fit in a byte
                    uint32_t x = 0, y = 0;
                    #pragma unroll
                    for (int j = i; j < i + 4; ++j) {
                        const int b = (j & 7) * 4;
                        const uint2 u = *reinterpret_cast<const uint2*>(base + j * 128 + ((b ? q[j >> 3] >> (b - 3) : q[j >> 3] << 3) & 0x78u));
                        x += u.x; y += u.y;
                    }
                    a0 += x & 0xff00ffu; a1 += (x >> 8) & 0xff00ffu;
                    b0 += y & 0xff00ffu; b1 += (y >> 8) & 0xff00ffu;
                }
            }
            int* s = sum[n];
            s[0] += a0 & 0xffff; s[1] += a1 & 0xffff; s[2] += a0 >> 16; s[3] += a1 >> 16;
            s[4] += b0 & 0xffff; s[5] += b1 & 0xffff; s[6] += b0 >> 16; s[7] += b1 >> 16;
        }
    }
    for (int n = 0; n < RANK_STRIPS && first + n < strips; ++n) {
        const int token = (first + n) * dr::STRIP + lane;
        for (int r = 0; r < rows; ++r) out[(size_t)r * V + token] = mean[token] * (float)dr::whole(sum[n][r], N);
    }
}

// A block per part of the vocabulary and row, 256 threads: the KEEP best go to `kept`, and the scores of the part are wiped
__global__ void k_keep(float* __restrict__ score, int32_t* __restrict__ kept, int V) {
    constexpr int BINS = 1024, MOST = dr::MAX_VOCAB / dr::CHUNKS / 256;
    __shared__ uint32_t count[BINS];
    __shared__ float hi_lo[2][256];
    const int c = blockIdx.x, r = blockIdx.y, t = threadIdx.x, mine = V / dr::CHUNKS / 256;
    score += (size_t)r * V;
    float v[MOST], hi = -1e30f, lo = 1e30f;
    for (int i = 0; i < mine; ++i) { v[i] = score[dr::chunk_token(c, i * 256 + t)]; hi = fmaxf(hi, v[i]); lo = fminf(lo, v[i]); }
    for (int i = t; i < BINS; i += 256) count[i] = 0;
    hi_lo[0][t] = hi; hi_lo[1][t] = lo;
    for (int n = 128; n; n >>= 1) {
        __syncthreads();
        if (t < n) { hi_lo[0][t] = fmaxf(hi_lo[0][t], hi_lo[0][t + n]); hi_lo[1][t] = fminf(hi_lo[1][t], hi_lo[1][t + n]); }
    }
    __syncthreads();
    hi = hi_lo[0][0]; lo = hi_lo[1][0];
    const float k = (BINS - 1) / fmaxf(hi - lo, 1e-20f);
    for (int i = 0; i < mine; ++i) atomicAdd(&count[(int)((hi - v[i]) * k)], 1u);
    __syncthreads();
    // the bins before `last` are kept whole, and `last` fills the places left
    if (t == 0) { uint32_t n = 0; int b = 0; while (n + count[b] <= dr::KEEP) n += count[b++]; count[0] = b; count[1] = 0; count[2] = n; }
    __syncthreads();
    const int last = (int)count[0];
    __syncthreads();
    for (int i = 0; i < mine; ++i) {
        const int token = dr::chunk_token(c, i * 256 + t), b = (int)((hi - v[i]) * k);
        if (b <= last) { const uint32_t p = atomicAdd(&count[b < last ? 1 : 2], 1u); if (p < dr::KEEP) kept[(r * dr::CHUNKS + c) * dr::KEEP + p] = token; }
        score[token] = dr::MISS;
    }
}

// the real product: a block per part and row, 16 threads per token
__global__ void k_exact(const uint8_t* __restrict__ raw, const float* __restrict__ x, const int32_t* __restrict__ kept, float* __restrict__ out, int N, int V) {
    extern __shared__ float xs[];
    __shared__ float value[16];
    const int r = blockIdx.y, t = threadIdx.x, part = t & 15;
    for (int i = t; i < N; i += dr::KEEP * 16) xs[i] = x[(size_t)r * N + i];
    if (t < 16) value[t] = VALUES[t];
    __syncthreads();
    const int token = kept[(r * dr::CHUNKS + blockIdx.x) * dr::KEEP + (t >> 4)];
    const uint8_t* row = raw + (size_t)token * (N / 256 * dr::IQ4_XS_BYTES);
    float s = 0;
    for (int g = part; g < N / 32; g += 16) {
        uint32_t q[4];
        const float f = group(row, g, q);
        float u = 0;
        #pragma unroll
        for (int i = 0; i < 32; ++i) u += value[dr::iq4_code(q, i)] * xs[g * 32 + i];
        s += f * u;
    }
    for (int n = 8; n; n >>= 1) s += __shfl_xor_sync(0xffffffffu, s, n);
    if (part == 0) out[(size_t)r * V + token] = s;
}

}  // namespace

DraftRankHead* draft_rank_create(int ggml_type, const void* weights, int n_embd, int n_vocab, void* stream) {
    if (!weights || !dr::supported(ggml_type, n_embd, n_vocab)) return nullptr;
    uint8_t* p = nullptr;
    if (cudaMalloc(reinterpret_cast<void**>(&p), dr::bytes(n_embd, n_vocab)) != cudaSuccess) { (void)cudaGetLastError(); return nullptr; }
    auto* h = new (std::nothrow) DraftRankHead{static_cast<const uint8_t*>(weights), reinterpret_cast<uint4*>(p), nullptr, nullptr, nullptr, n_embd, n_vocab};
    if (!h) { cudaFree(p); return nullptr; }
    h->mean = reinterpret_cast<float*>(p + (size_t)n_vocab * (n_embd / 8));
    h->halves = reinterpret_cast<uint2*>(h->mean + n_vocab);
    h->kept = reinterpret_cast<int32_t*>(h->halves + 2 * (size_t)n_embd);
    const auto s = static_cast<cudaStream_t>(stream);
    k_build<<<n_vocab / dr::STRIP, dr::STRIP, 0, s>>>(h->raw, h->signs, h->mean, n_embd);
    if (cudaGetLastError() == cudaSuccess && cudaStreamSynchronize(s) == cudaSuccess) return h;
    draft_rank_destroy(h);
    return nullptr;
}

void draft_rank_destroy(DraftRankHead* h) {
    if (h) cudaFree(h->signs);
    delete h;
}

void draft_rank_logits(const DraftRankHead* h, const float* x, int rows, float* logits, void* stream) {
    const auto s = static_cast<cudaStream_t>(stream);
    const int per_block = RANK_THREADS / 32 * RANK_STRIPS, strips = h->V / dr::STRIP;
    const dim3 parts(dr::CHUNKS, rows);
    k_levels<<<dr::ROWS, 256, 256 * dr::STEPS * sizeof(float), s>>>(x, reinterpret_cast<uint8_t*>(h->halves), rows, h->N);
    k_rank<<<(strips + per_block - 1) / per_block, RANK_THREADS, 0, s>>>(h->signs, h->mean, h->halves, logits, h->N, h->V, rows);
    k_keep<<<parts, 256, 0, s>>>(logits, h->kept, h->V);
    k_exact<<<parts, dr::KEEP * 16, h->N * sizeof(float), s>>>(h->raw, x, h->kept, logits, h->N, h->V);
}

}  // namespace strata::kernels
