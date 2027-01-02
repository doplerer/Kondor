// ncx_dflash2.inc - DFlash2 drafts (--dflash2 PACK, made by terminal/tools/dflash2_pack.py). Included by ncx_main.cu.
// The drafter, its cache and its history are the Core's (strata/core/dflash2.hpp). This side hands over what only the engine knows: the tap rows of each forward pass, the embedding of
// the last token and the LM head. The rows of a pass wait in d_taps until the next draft or the next pass: by then `pos` says how many of them were accepted.
// Copyright (c) 2026 Niko1221 and the Strata contributors, SPDX-License-Identifier: MIT.
struct Engine::Dflash2 {
    static constexpr int WINDOW = 2048, TYPE_IQ4_XS = 23;
    strata::core::Dflash2Drafter d;
    strata::kernels::DraftRankHead* rank = nullptr;  // a cheaper head for the drafts (strata/core/draft_rank.hpp); NCX_DRAFT_RANK=0: the head of the trunk
    static bool rank_on() { const char* v = std::getenv("NCX_DRAFT_RANK"); return !(v && std::atoi(v) == 0); }
    float* d_taps = nullptr;      // [WINDOW, taps, H] the last rows of the last pass
    float* h_anchor = nullptr;    // [H] mapped: the embedding of the token to draft from
    float* d_mask = nullptr;      // [7, H] the embedding of the mask token
    std::vector<int32_t> ids;     // the tokens of the last pass, from position pos on
    int pos = 0;
    int from = 0;                 // rows below this position are never read by a draft of this request
};

// before the memory plan: can the drafter share the embeddings and the head of this file?
bool Engine::dflash2_fits(const std::string& model) {
    ncx::Pack p;
    std::string err;
    if (!p.open(model, err)) return false;
    const ncx::Tensor *emb = p.find("tok_embeddings.weight"), *head = p.find("output.weight");
    return emb && head && emb->code == ncx::C_BF16 && head->code == ncx::C_IQ4_XS;
}

double Engine::dflash2_plan_gib(const std::string& path) {
    std::error_code ec;
    const auto n = std::filesystem::file_size(path, ec);
    return ec ? 0.0 : ((double)n + (double)Dflash2::WINDOW * 5 * H * 4) / 1073741824.0 + 0.04 + (Dflash2::rank_on() ? (double)strata::core::draft_rank::bytes(H, VOCAB) / 1073741824.0 : 0.0);
}

bool Engine::load_dflash2(const std::string& path) {
    auto f = std::make_unique<Dflash2>();
    std::string err;
    const auto fail = [&](const char* why) { std::fprintf(stderr, "[ncx] dflash2: %s\n", why); return false; };
    if (!lm_head.raw) return fail("the head of this model is not on the card as it is in its file");
    if (!f->d.load(path, dev, err)) return fail(err.c_str());
    if (f->d.n_embd() != H) return fail("the drafter is of another model");
    for (size_t k = 0; k < f->d.tap_layers().size(); ++k) {
        const int i = f->d.tap_layers()[k];
        if (i < 0 || i >= (int)L.size() || !L[(size_t)i].mixer) return fail("the drafter reads a block this model does not have");
        L[(size_t)i].tap = (int)k;
    }
    const size_t width = f->d.tap_layers().size() * (size_t)H;
    f->d_taps = dalloc<float>((size_t)Dflash2::WINDOW * width);
    f->d_mask = dalloc<float>((size_t)7 * H);
    void* d_anchor = nullptr;
    CK(cudaHostAlloc((void**)&f->h_anchor, (size_t)H * 4, cudaHostAllocMapped));
    CK(cudaHostGetDevicePointer(&d_anchor, f->h_anchor, 0));
    std::vector<float> mask((size_t)7 * H);
    for (int r = 0; r < 7; ++r) embed_row_f32(f->d.mask_token(), mask.data() + (size_t)r * H);
    CK(cudaMemcpy(f->d_mask, mask.data(), mask.size() * 4, cudaMemcpyHostToDevice));
    const float* masks = f->d_mask;
    const auto embed = [d_anchor, masks](const int32_t*, int, float* out, cudaStream_t cs) {  // recorded once: a block is the anchor and seven masks
        ncx::c2::launch_copy_words(out, d_anchor, H, cs);
        cudaMemcpyAsync(out + H, masks, (size_t)7 * H * 4, cudaMemcpyDeviceToDevice, cs);
    };
    if (!f->d.bind_raw(embed, lm_head.raw, Dflash2::TYPE_IQ4_XS, VOCAB, {}, err)) return fail(err.c_str());
    if (Dflash2::rank_on()) f->rank = strata::kernels::draft_rank_create(Dflash2::TYPE_IQ4_XS, lm_head.raw, H, VOCAB, st);
    if (f->rank) {
        f->d.set_head([h = f->rank](const float* x, int rows, float* logits, cudaStream_t cs) { strata::kernels::draft_rank_logits(h, x, rows, logits, cs); });
        std::fprintf(stderr, "[ncx] DFlash2: the head is ranked with one bit per weight (%.0f MiB of VRAM)\n", strata::core::draft_rank::bytes(H, VOCAB) / 1048576.0);
    } else if (lm_head.lay) {  // the same product as in the trunk, several times faster than the Core's for this format
        ncx::c2::trunk_scratch(f->d.stream());  // not while a graph is being recorded
        f->d.set_head([w = lm_head.c2mat()](const float* x, int rows, float* logits, cudaStream_t cs) { ncx::c2::launch_lin(w, ncx::c2::Act(x), rows, logits, cs); });
    }
    if (!f->d.prepare(f->d_taps, err)) return fail(err.c_str());
    std::fprintf(stderr, "[ncx] DFlash2 loaded: %.0f MiB of VRAM and %.0f MiB for the rows it reads\n", f->d.vram_bytes() / 1048576.0, (double)Dflash2::WINDOW * width * 4 / 1048576.0);
    df2 = f.release();
    return true;
}

void Engine::embed_row_f32(int tok, float* out) {
    if (!emb_rows) emb_read(&tok, 1);
    const uint8_t* row = emb_rows ? emb_rows + (size_t)tok * emb_row_bytes : emb_cache.data() + (size_t)emb_at[(size_t)tok] * emb_row_bytes;
    for (int i = 0; i < H; ++i) {
        uint16_t v;
        std::memcpy(&v, row + (size_t)i * 2, 2);
        const uint32_t u = (uint32_t)v << 16;
        std::memcpy(out + i, &u, 4);
    }
}

// the streams as the mixer of block l reads them, for the last rows of a pass of T; on st, before the mixer writes
void Engine::dflash2_tap(const Layer& l, int T) {
    if (!df2 || l.tap < 0) return;
    const int n = std::min(T, (int)Dflash2::WINDOW);
    const size_t width = df2->d.tap_layers().size() * (size_t)H;
    ncx::launch_dflash2_tap(d_streams + (size_t)(T - n) * R * H, l.a_read, df2->d_taps + (size_t)l.tap * H, width, n, H, pack.is_gguf, st);
}

// before a pass of T tokens at pos: the rows of the one before go to the drafter, or d_taps would lose them
void Engine::dflash2_pass(const int* toks, int T) {
    dflash2_flush();
    df2->ids.assign(toks, toks + T);
    df2->pos = pos;
}

// the accepted rows of the last pass that no draft has taken: [lo, pos); returns how many, and where they start in d_taps
int Engine::dflash2_pending(int& lo, size_t& row) {
    Dflash2& f = *df2;
    const int T = (int)f.ids.size(), n = std::min(std::max(pos - f.pos, 0), T);
    if (n == 0) return 0;
    f.d.note_rows(f.ids.data(), n, f.pos);
    const int first = f.pos + T - std::min(T, (int)Dflash2::WINDOW);  // position of row 0 of d_taps
    lo = std::max({first, f.from, f.pos + n - Dflash2::WINDOW});
    row = (size_t)(lo - first);
    return std::max(f.pos + n - lo, 0);
}

void Engine::dflash2_flush() {
    if (!df2 || df2->ids.empty()) return;
    int lo = 0;
    size_t row = 0;
    const int n = dflash2_pending(lo, row);
    std::string err;
    if (n > 0) {
        CK(cudaStreamSynchronize(st));
        if (!df2->d.context(df2->d_taps + row * df2->d.tap_layers().size() * H, n, lo, err)) { std::fprintf(stderr, "[ncx] dflash2: %s\n", err.c_str()); std::exit(5); }
    }
    df2->ids.clear();
}

// a request: its whole prompt, of which the first `resume` tokens are in the cache
void Engine::dflash2_begin(const std::vector<int>& prompt, int resume) {
    if (!df2) return;
    df2->ids.clear();
    df2->from = std::max(0, (int)prompt.size() - Dflash2::WINDOW);
    df2->d.begin_request(prompt.data(), (int64_t)prompt.size(), resume, nullptr);
    df2->d.note_rows(prompt.data() + resume, (int64_t)prompt.size() - resume, resume);
}

// up to seven tokens after y (committed, not yet fed), each with its probability
void Engine::dflash2_draft(int y, int want, std::vector<int>& toks, std::vector<float>& probs) {
    Dflash2& f = *df2;
    toks.clear();
    probs.clear();
    int lo = 0;
    size_t row = 0;
    const int n = f.ids.empty() ? 0 : dflash2_pending(lo, row);
    const size_t width = f.d.tap_layers().size() * (size_t)H;
    std::string err;
    int32_t t[7];
    float p[7];
    embed_row_f32(y, f.h_anchor);
    CK(cudaStreamSynchronize(st));
    bool ok = true;
    if (n > 0 && row == 0) ok = f.d.draft(f.d_taps, n, lo, y, t, p, err);
    else ok = (n == 0 || f.d.context(f.d_taps + row * width, n, lo, err)) && f.d.draft_block_only(pos, y, t, p, err);
    if (!ok) { std::fprintf(stderr, "[ncx] dflash2: %s\n", err.c_str()); std::exit(5); }
    f.ids.clear();
    for (int i = 0; i < std::min(7, want); ++i) { toks.push_back(t[i]); probs.push_back(p[i]); if (t[i] == 2) break; }
}
