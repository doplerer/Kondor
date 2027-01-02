// include/strata/core/draft_rank.hpp - a cheap output head for drafts: one bit per weight ranks the whole vocabulary, and only the best tokens are
// computed from the real weights.
//
// A draft is checked by the model, so a token that the ranking misses costs a draft and never changes the text. The steps, per row of hidden states:
//   1. the state in odd levels from -15 to 15 (one scale a row);
//   2. score(token) = mean |weight| x sum of (sign of the weight) x level, from a table of the 16 sign patterns of every 4 columns;
//   3. the vocabulary is cut in CHUNKS parts, and the KEEP best of each part stay;
//   4. the real product of those CHUNKS x KEEP tokens; the others get MISS.
// This file holds the rules and the layout, shared by the CUDA kernels (strata/kernels/draft_rank.hpp) and the CPU test. No CUDA needed.
// A 1-bit copy that ranks the rows of a head is the idea of ChonkStream (Straull, https://github.com/Straull/ChonkStream, MIT).
//
// MIT License
// Copyright (c) 2026 Niko1221 and the Strata contributors
#pragma once
#include <cstddef>
#include <cstdint>

#if defined(__CUDACC__) || defined(__HIPCC__)
#define STRATA_DR_HD __host__ __device__ __forceinline__
#else
#define STRATA_DR_HD inline
#endif

namespace strata::core::draft_rank {

constexpr int ROWS = 8;            // hidden states ranked at once: a byte each in a table entry
constexpr int STRIP = 32;          // tokens that lie together
constexpr int CHUNKS = 64;         // parts of the vocabulary: strips c, c + CHUNKS, c + 2 CHUNKS...
constexpr int KEEP = 8;            // tokens kept of each part
constexpr int PASS = 1024;         // columns whose table fits in the shared memory of a block
constexpr int MAX_VOCAB = 262144;
constexpr int TOP_LEVEL = 15;
constexpr float MISS = -1e30f;     // score of a token that was not computed
constexpr int IQ4_XS = 23;         // ggml type; 256 weights in 136 bytes
constexpr int IQ4_XS_BYTES = 136;

/// Heads the kernels can rank. The others keep their own product.
inline bool supported(int ggml_type, int n_embd, int n_vocab) {
    return ggml_type == IQ4_XS && n_embd > 0 && n_embd <= 8 * PASS && n_embd % PASS == 0 && n_vocab > 0 && n_vocab <= MAX_VOCAB && n_vocab % (CHUNKS * STRIP * 8) == 0;
}
/// VRAM of the signs, the factors and the working buffers
inline size_t bytes(int n_embd, int n_vocab) {
    return (size_t)n_vocab * ((size_t)n_embd / 8 + sizeof(float)) + (size_t)n_embd * 2 * ROWS + (size_t)ROWS * CHUNKS * KEEP * sizeof(int32_t);
}

// ---- where things are
/// The 128 signs `w` of a token: index in units of 128 bits. The tokens of a strip lie side by side.
STRATA_DR_HD size_t sign_index(int token, int w, int n_embd) { return ((size_t)(token / STRIP) * (n_embd / 128) + w) * STRIP + token % STRIP; }
/// Token number `i` of a part of the vocabulary
STRATA_DR_HD int chunk_token(int chunk, int i) { return (i / STRIP * CHUNKS + chunk) * STRIP + i % STRIP; }

// ---- the levels of a hidden state
/// Nearest odd level
STRATA_DR_HD int level(float x, float step) {
    const float h = (x / step - 1.f) * .5f;
    int k = (int)h;                                   // round to nearest without the math library
    const float d = h - (float)k;
    k += d > .5f ? 1 : d < -.5f ? -1 : 0;
    k = 2 * k + 1;
    return k < -TOP_LEVEL ? -TOP_LEVEL : k > TOP_LEVEL ? TOP_LEVEL : k;
}
/// Steps tried, as a part of the largest value; the one that loses least is used
constexpr int STEPS = 5;
STRATA_DR_HD float step_of(int k, float largest) { return largest * (k == 0 ? .25f : k == 1 ? .35f : k == 2 ? .5f : k == 3 ? .7f : 1.f) / TOP_LEVEL; }
/// What a column adds to a table entry when the sign is minus or plus: 0 to 15, so that the sums of 16 columns fit in a byte
STRATA_DR_HD uint32_t half(int level, bool plus) { return (uint32_t)((TOP_LEVEL + (plus ? level : -level)) >> 1); }
/// The sum over the columns of sign x level, from the sum of their halves
STRATA_DR_HD int whole(int halves, int n_embd) { return 2 * halves - TOP_LEVEL * n_embd; }

// ---- IQ4_XS
/// Scale (without the factor of the block) of the group `g` of 32 weights
STRATA_DR_HD int iq4_scale(const uint8_t* block, int g) {
    const uint32_t high = block[2] | (uint32_t)block[3] << 8, low = block[4 + (g >> 1)];
    return (int)((low >> ((g & 1) * 4) & 15) | (high >> (2 * g) & 3) << 4) - 32;
}
/// Code of the weight `i` of a group whose 16 bytes are `q`: the low halves of the bytes are weights 0 to 15, the high ones 16 to 31
STRATA_DR_HD uint32_t iq4_code(const uint32_t* q, int i) { return q[(i & 15) >> 2] >> ((i & 3) * 8 + (i >> 4) * 4) & 15; }

}  // namespace strata::core::draft_rank
