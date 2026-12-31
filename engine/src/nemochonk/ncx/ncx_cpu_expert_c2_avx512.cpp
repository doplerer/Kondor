// ncx_cpu_expert_c2_avx512.cpp - AVX-512 (BW, VL, VNNI, VBMI) kernels of ncx_cpu_expert_c2.hpp for IQ3_XXS and IQ3_S
// (runtime-dispatched, cpu_has("avx512vnni")). For the IQ2 codes the same scheme gains nothing over the AVX2 kernels.
//
// The grid look-ups stay in registers: each grid is kept as 3 bits per weight in two byte tables, read 64 indices at a time with
// vpermi2b, and vpmultishiftqb spreads the bits. That decoding is jfo84's (Strata PR 12634, for Hy4), itself from sm120_v3/cpu_rows.hpp.
// The sums are those of the AVX2 kernels of Makdok (ncx_cpu_expert_c2.cpp): integers up to the end of the block, then the same single
// fmadd per block and the same horizontal sum, so the results are identical bit for bit.
#include "ncx_cpu_expert_c2.hpp"

#include <immintrin.h>

#include <cstring>

#if defined(_MSC_VER)
#define C5_INLINE __forceinline
#else
#define C5_INLINE inline __attribute__((always_inline))
#endif

namespace ncx::cpux {
namespace {

struct alignas(64) Tables {
    uint8_t even[128];         // 7 sign bits -> 8, with their parity on top
    uint32_t scale[4][16];     // the scales of 64 weights, one per 4 weights
    uint8_t shift3[64], sign7[32];
    constexpr Tables() : even{}, scale{}, shift3{}, sign7{} {
        for (unsigned v = 0; v < 128; ++v) {
            unsigned p = v ^ (v >> 4);
            p ^= p >> 2;
            p ^= p >> 1;
            even[v] = (uint8_t)(v | (p & 1) << 7);
        }
        for (int q = 0; q < 4; ++q)
            for (int i = 0; i < 16; ++i) scale[q][i] = (uint32_t)(2 * q + i / 8);
        for (int i = 0; i < 64; ++i) shift3[i] = (uint8_t)((i & 7) < 4 ? 3 * (i & 7) : 3 * (i & 7) + 4);
        for (int i = 0; i < 32; ++i) sign7[i] = (uint8_t)((i & 7) < 4 ? 7 * (i & 7) : 7 * (i & 7) + 4);
    }
};
constexpr Tables T{};

// lo, hi: the bits of the 4 weights of each grid entry; level: their magnitudes
template <int CODE> struct alignas(64) Book {
    static constexpr int N = CODE == DC_IQ3_S ? 512 : 256;
    uint8_t lo[N], hi[N], level[64];
    Book() {
        uint8_t lv[8] = {};
        int n = 0;
        for (int c = 0; c < N; ++c) {
            const uint32_t g = CODE == DC_IQ3_S ? iqtab::iq3s_grid[c] : iqtab::iq3xxs_grid[c];
            unsigned packed = 0;
            for (int j = 0; j < 4; ++j) {
                const uint8_t v = (uint8_t)(g >> 8 * j);
                int l = 0;
                while (l < n && lv[l] != v) ++l;
                if (l == n && n < 8) lv[n++] = v;
                packed |= (unsigned)l << 3 * j;
            }
            lo[c] = (uint8_t)packed;
            hi[c] = (uint8_t)(packed >> 8);
        }
        for (int i = 0; i < 64; ++i) level[i] = lv[i & 7];
    }
};
template <int CODE> const Book<CODE>& book() {  // made at the first use: nothing of this file may run on a processor without AVX-512
    static const Book<CODE> b;
    return b;
}

C5_INLINE __m512i ld(const void* p) { return _mm512_load_si512(p); }
C5_INLINE __m256i ldu256(const void* p) { return _mm256_loadu_si256(static_cast<const __m256i*>(p)); }
// a cast would do, but MSVC then stores 32 bytes and loads 64: a stall at every block
C5_INLINE __m512i up(__m256i v) { return _mm512_broadcast_i64x4(v); }
C5_INLINE __m512i look256(const uint8_t* t, __m512i c, __mmask64 b7) {
    return _mm512_mask_blend_epi8(b7, _mm512_permutex2var_epi8(ld(t), c, ld(t + 64)), _mm512_permutex2var_epi8(ld(t + 128), c, ld(t + 192)));
}
// 32 indices: the 12 bits of each in 16
C5_INLINE __m512i join(__m256i lo, __m256i hi) { return _mm512_or_si512(_mm512_cvtepu8_epi16(lo), _mm512_slli_epi16(_mm512_cvtepu8_epi16(hi), 8)); }

// same order as hsum8 of ncx_cpu_expert_c2.cpp
C5_INLINE float hsum8(__m256 v) {
    __m128 s = _mm_add_ps(_mm256_castps256_ps128(v), _mm256_extractf128_ps(v, 1));
    s = _mm_add_ps(s, _mm_movehl_ps(s, s));
    return _mm_cvtss_f32(_mm_add_ss(s, _mm_movehdup_ps(s)));
}

// 64 weights: products by 4, times the scale. 4 products fit in 16 bits, and the high halves of the scales are 0.
template <int M> C5_INLINE void quarter(int q, __m256i idx, __m512i level, __m512i sc, uint64_t neg, const C2Act* const* x, __m512i* acc) {
    const __m512i g = _mm512_permutexvar_epi8(_mm512_multishift_epi64_epi8(ld(T.shift3), _mm512_cvtepu32_epi64(idx)), level);
    const __m512i e = _mm512_permutexvar_epi32(ld(T.scale[q]), sc), zero = _mm512_setzero_si512();
    for (int m = 0; m < M; ++m) {
        const __m512i v = ld(x[m]->qs + 64 * q);
        acc[m] = _mm512_dpwssd_epi32(acc[m], _mm512_dpbusd_epi32(zero, g, _mm512_mask_sub_epi8(v, neg, zero, v)), e);
    }
}

template <int CODE, int M> C5_INLINE void block(const Book<CODE>& B, const uint8_t* sb, const C2Act* const* x, __m256* f) {
    alignas(32) uint64_t neg[4];
    const __m512i c = _mm512_loadu_si512(sb + 2);
    const __mmask64 b7 = _mm512_movepi8_mask(c);
    __m512i lo = look256(B.lo, c, b7), hi = look256(B.hi, c, b7);
    __m256i sg, sc;
    if constexpr (CODE == DC_IQ3_XXS) {  // 8 words: 4 x 7 sign bits, then the 4-bit scale at the top
        const __m256i v = ldu256(sb + 66);
        const __m256i s7 = _mm256_and_si256(_mm256_multishift_epi64_epi8(_mm256_load_si256(reinterpret_cast<const __m256i*>(T.sign7)), v), _mm256_set1_epi8(0x7F));
        sg = _mm512_castsi512_si256(_mm512_permutex2var_epi8(ld(T.even), up(s7), ld(T.even + 64)));
        sc = _mm256_srli_epi32(v, 28);
    } else {  // 64 high bits of the indices, 32 sign bytes, 8 scales
        uint64_t b8;
        std::memcpy(&b8, sb + 66, 8);
        lo = _mm512_mask_blend_epi8(b8, lo, look256(B.lo + 256, c, b7));
        hi = _mm512_mask_blend_epi8(b8, hi, look256(B.hi + 256, c, b7));
        sg = ldu256(sb + 74);
        const __m128i n = _mm_loadu_si32(sb + 106);
        sc = _mm256_cvtepu8_epi32(_mm_and_si128(_mm_unpacklo_epi8(n, _mm_srli_epi16(n, 4)), _mm_set1_epi8(15)));
    }
    _mm256_store_si256(reinterpret_cast<__m256i*>(neg), sg);
    const __m512i s = up(_mm256_or_si256(_mm256_add_epi32(sc, sc), _mm256_set1_epi32(1))), level = ld(B.level);
    const __m512i w0 = join(_mm512_castsi512_si256(lo), _mm512_castsi512_si256(hi)), w1 = join(_mm512_extracti64x4_epi64(lo, 1), _mm512_extracti64x4_epi64(hi, 1));
    __m512i acc[M];
    for (int m = 0; m < M; ++m) acc[m] = _mm512_setzero_si512();
    quarter<M>(0, _mm512_castsi512_si256(w0), level, s, neg[0], x, acc);
    quarter<M>(1, _mm512_extracti64x4_epi64(w0, 1), level, s, neg[1], x, acc);
    quarter<M>(2, _mm512_castsi512_si256(w1), level, s, neg[2], x, acc);
    quarter<M>(3, _mm512_extracti64x4_epi64(w1, 1), level, s, neg[3], x, acc);
    const __m128 dw = _mm_cvtph_ps(_mm_loadl_epi64(reinterpret_cast<const __m128i*>(sb)));
    for (int m = 0; m < M; ++m) {
        const __m256i a = _mm256_add_epi32(_mm512_castsi512_si256(acc[m]), _mm512_extracti64x4_epi64(acc[m], 1));
        f[m] = _mm256_fmadd_ps(_mm256_broadcastss_ps(_mm_mul_ss(dw, _mm_load_ss(&x[m]->d))), _mm256_cvtepi32_ps(a), f[m]);
    }
}

// Prefetch as in ncx_cpu_expert_c2.cpp: AHEAD bytes, rounded up to whole rows; past the end of the range, the start of the next one.
constexpr int AHEAD = 6144;
template <int CODE, int M>
void rows_dot(const uint8_t* base, int nsb, int r0, int nrows, const C2Act* const* xs, float* const* outs, const uint8_t* next) {
    constexpr int SBB = iq_sbb(CODE);
    const Book<CODE>& B = book<CODE>();
    const size_t row = (size_t)nsb * SBB;
    const uint8_t *sb = base + (size_t)r0 * row, *end = sb + (size_t)nrows * row;
    const ptrdiff_t dist = (ptrdiff_t)((AHEAD + row - 1) / row * row), jump = next ? next - end : -dist;
    for (int i = 0; i < nrows; ++i) {
        const uint8_t* pf = sb + dist < end ? sb + dist : sb + dist + jump;
        __m256 f[M];
        const C2Act* x[M];
        for (int m = 0; m < M; ++m) { f[m] = _mm256_setzero_ps(); x[m] = xs[m]; }
        for (int s = 0; s < nsb; ++s, sb += SBB, pf += SBB) {
            _mm_prefetch(reinterpret_cast<const char*>(pf), _MM_HINT_T0);
            _mm_prefetch(reinterpret_cast<const char*>(pf + SBB / 2), _MM_HINT_T0);
            block<CODE, M>(B, sb, x, f);
            for (int m = 0; m < M; ++m) ++x[m];
        }
        for (int m = 0; m < M; ++m) outs[m][i] = (CODE == DC_IQ3_S ? 1.0f : 0.25f) * hsum8(f[m]);
    }
}

using RowsFn = void (*)(const uint8_t*, int, int, int, const C2Act* const*, float* const*, const uint8_t*);
template <int CODE> constexpr RowsFn kRows[C2_MMAX] = {rows_dot<CODE, 1>, rows_dot<CODE, 2>, rows_dot<CODE, 3>, rows_dot<CODE, 4>};

}  // namespace

void c2_rows_dot_avx512(int code, const uint8_t* base, int K, int r0, int nrows, const C2Act* const* xs, int M, float* const* outs, const uint8_t* next) {
    if (code == DC_IQ3_XXS) kRows<DC_IQ3_XXS>[M - 1](base, K >> 8, r0, nrows, xs, outs, next);
    else if (code == DC_IQ3_S) kRows<DC_IQ3_S>[M - 1](base, K >> 8, r0, nrows, xs, outs, next);
    else c2_rows_dot(code, base, K, r0, nrows, xs, M, outs, next);
}

}  // namespace ncx::cpux
