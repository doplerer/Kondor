// include/strata/kernels/draft_rank.hpp - the CUDA kernels of strata/core/draft_rank.hpp: a head for drafts that ranks the vocabulary with one bit per weight.
//
// MIT License
// Copyright (c) 2026 Niko1221 and the Strata contributors
#pragma once
#include <cstdint>

#include "strata/core/draft_rank.hpp"

namespace strata::kernels {

struct DraftRankHead;

/// The ranking copy of a head whose rows are on the card (`weights` must stay there). Null if draft_rank::supported() says no or it does not fit.
DraftRankHead* draft_rank_create(int ggml_type, const void* weights, int n_embd, int n_vocab, void* stream);
void draft_rank_destroy(DraftRankHead* h);

/// x [rows][n_embd] -> logits [rows][n_vocab]: the real product for the tokens that the ranking keeps, draft_rank::MISS for the rest. rows <= draft_rank::ROWS.
/// Asynchronous on `stream`, and it can be recorded in a graph. One call at a time per head: the working buffers are shared.
void draft_rank_logits(const DraftRankHead* h, const float* x, int rows, float* logits, void* stream);

}  // namespace strata::kernels
