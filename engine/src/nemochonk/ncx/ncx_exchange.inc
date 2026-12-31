// NCX_EXCHANGE=1: one copy of every routed expert. An expert is on the card, in one place of the RAM store, or only in the pack file.
// The card <-> RAM exchange is after Lokza's #10871. The pool overwrites its coldest slot on a miss; the slots that are about to be overwritten are copied back
// to RAM AHEAD of their eviction, on a stream of their own, into
//   a. a free place, else
//   b. the place of an expert that is on the card and not about to leave it (its copy is redundant), else
//   c. the place of a less used expert that is not on the card (it then lives only in the file).
// An expert that lives only in the file is read whole and unbuffered by the reader threads while the CPU and the card compute the others, and it stays in RAM
// under the same rule. The store is one address range, committed and registered in blocks: NCX_RAM_IDLE_S gives all of it back to the system after a pause and
// NCX_RAM_FLOOR_GIB gives back a part when little RAM is free. The next request starts at once from the file while the blocks fill again in the background.
// The file keeps every expert, so no path can lose one. A place or a slot touched in a step is never reused in that step.

static uint8_t* xch_reserve(size_t n) {
#if defined(_WIN32)
    return (uint8_t*)::VirtualAlloc(nullptr, n, MEM_RESERVE, PAGE_READWRITE);
#else
    void* m = ::mmap(nullptr, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    return m == MAP_FAILED ? nullptr : (uint8_t*)m;
#endif
}
static bool xch_commit(uint8_t* p, size_t n) {
#if defined(_WIN32)
    return ::VirtualAlloc(p, n, MEM_COMMIT, PAGE_READWRITE) != nullptr;
#else
    (void)p; (void)n;
    return true;
#endif
}
static void xch_decommit(uint8_t* p, size_t n) {
#if defined(_WIN32)
    (void)::VirtualFree(p, n, MEM_DECOMMIT);
#else
    (void)::madvise(p, n, MADV_DONTNEED);
#endif
}

size_t Engine::xch_block_bytes(int b) const { return std::min<size_t>(Xch::BLOCK, xch.bytes - (size_t)b * Xch::BLOCK); }

// The RAM store: the experts of ram_order, in that order, up to `budget` bytes. No slab crosses a block border.
bool Engine::xch_alloc(const std::vector<int>& ram_order, size_t total_experts, uint64_t budget) {
    Xch& x = xch;
    std::vector<int64_t> offsets(total_experts, -1);
    std::vector<int> in;
    uint64_t off = 0;
    for (int g : ram_order) {
        const uint64_t n = pack.experts[(size_t)g].bytes;
        if (off / Xch::BLOCK != (off + n - 1) / Xch::BLOCK) off = (off / Xch::BLOCK + 1) * Xch::BLOCK;
        if (off + n > budget) break;
        offsets[(size_t)g] = (int64_t)off;
        off += n;
        in.push_back(g);
    }
    if (in.empty()) return false;
    x.bytes = (size_t)((off + 4095) & ~4095ull);
    x.base = xch_reserve(x.bytes);
    if (!x.base || !xch_commit(x.base, x.bytes)) {
        std::fprintf(stderr, "[ncx] exchange: cannot allocate %.2f GiB of RAM\n", x.bytes / 1073741824.0);
#if defined(_WIN32)
        if (x.base) ::VirtualFree(x.base, 0, MEM_RELEASE);
#endif
        x.base = nullptr;
        x.bytes = 0;
        return false;
    }
    if (pack.is_gguf && embed_t->synth_idx < 0 && pack.unmap()) { emb_rows = nullptr; emb_at.assign((size_t)VOCAB, -1); }
    std::sort(in.begin(), in.end(), [&](int a, int b) { return pack.experts[(size_t)a].off < pack.experts[(size_t)b].off; });
    const double t0 = now_s();
    std::atomic<bool> ok{true};
    std::atomic<size_t> next{0};
    std::vector<std::thread> th;
    for (int t = 0; t < 16; ++t)
        th.emplace_back([&]() {
            for (size_t i0; ok && (i0 = next.fetch_add(8)) < in.size();)
                for (size_t i = i0; i < std::min(i0 + 8, in.size()); ++i)
                    if (!pack.pread_expert(pack.experts[(size_t)in[i]], x.base + offsets[(size_t)in[i]])) ok = false;
        });
    for (auto& t : th) t.join();
    if (!ok) { std::fprintf(stderr, "expert read failed\n"); std::exit(8); }
    const double t1 = now_s();
    const int nb = (int)((x.bytes + Xch::BLOCK - 1) / Xch::BLOCK);
    x.live.assign((size_t)nb, 1);
    x.reg.assign((size_t)nb, 0);
    int bad = 0;
    for (int b = 0; b < nb; ++b) {
        x.reg[(size_t)b] = cudaHostRegister(x.base + (size_t)b * Xch::BLOCK, xch_block_bytes(b), cudaHostRegisterDefault) == cudaSuccess;
        if (!x.reg[(size_t)b]) { (void)cudaGetLastError(); ++bad; }
    }
    if (bad) std::fprintf(stderr, "[ncx] exchange: %d of %d RAM blocks could not be page-locked; their copies are slower\n", bad, nb);
    std::fprintf(stderr, "[ncx] exchange: RAM store read in %.1f s, page-locked in %.1f s\n", t1 - t0, now_s() - t1);
    tier.pin_ptr.assign(total_experts, nullptr);
    tier.pin_dev.assign(total_experts, nullptr);
    for (size_t g = 0; g < total_experts; ++g) if (offsets[g] >= 0) tier.pin_ptr[g] = x.base + offsets[g];
    tier.pin_bytes = off;
    return true;
}

void Engine::xch_init(size_t total_experts) {
    Tier& t = tier;
    Xch& x = xch;
    if (!x.base) return;
    for (size_t g = 0; g < total_experts; ++g) x.sizes.push_back(pack.experts[g].bytes);
    std::sort(x.sizes.begin(), x.sizes.end());
    x.sizes.erase(std::unique(x.sizes.begin(), x.sizes.end()), x.sizes.end());
    const size_t nc = x.sizes.size();
    x.place_of.assign(total_experts, -1);
    x.blk_places.resize(x.live.size());
    for (size_t g = 0; g < total_experts; ++g) {
        if (!t.pin_ptr[g]) continue;
        const int64_t off = t.pin_ptr[g] - x.base;
        const int b = (int)(off / (int64_t)Xch::BLOCK);
        x.place_of[g] = (int)x.places.size();
        x.blk_places[(size_t)b].push_back((int)x.places.size());
        x.places.push_back({(int)g, xch_cls(pack.experts[g].bytes), b, off, 0, 0, 0, -1});
    }
    x.plan.assign(x.places.size(), -1);
    x.slot_cls.resize((size_t)t.nhot);
    for (int s = 0; s < t.nhot; ++s) x.slot_cls[(size_t)s] = xch_cls(t.slot_cap[(size_t)s]);
    x.slot_seq.assign((size_t)t.nslots, 0);
    x.tail_tok.assign((size_t)t.nhot, 0);
    x.miss_avg.assign(nc, 2.f);
    x.miss_now.assign(nc, 0);
    x.dup.resize(nc); x.cold.resize(nc); x.freep.resize(nc); x.by.resize(nc);
    x.score.resize(total_experts);
    for (size_t i = 0; i < total_experts; ++i) x.score[i] = pack.experts[i].p_hit * TOPK * 500.0f;  // the prior weighs as much as 500 tokens
    CK(cudaStreamCreateWithFlags(&x.stx, cudaStreamNonBlocking));
    for (int i = 0; i < Xch::NX; ++i) CK(cudaEventCreateWithFlags(&x.ev[i], cudaEventDisableTiming));
    x.bounce.reset(new uint8_t[(size_t)Xch::NBOUNCE * t.slot_bytes]);
    x.readers.reset(new PPReadPool(12));
    CK(cudaMallocHost(&x.ring, (size_t)Xch::RN * t.slot_bytes));
    for (int i = 0; i < Xch::RN; ++i) CK(cudaEventCreateWithFlags(&x.ring_ev[i], cudaEventDisableTiming));
    if (const char* v = std::getenv("NCX_RAM_IDLE_S")) x.idle_s = std::max(0, std::atoi(v));
    if (const char* v = std::getenv("NCX_RAM_FLOOR_GIB")) x.floor_gib = std::max(0.0, std::atof(v));
    x.on = true;
    size_t only_file = 0, twice = 0;
    for (size_t g = 0; g < total_experts; ++g) { only_file += x.place_of[g] < 0 && t.res[g] < 0; twice += x.place_of[g] >= 0 && t.res[g] >= 0; }
    std::fprintf(stderr, "[ncx] exchange on: %.2f GiB of RAM in %zu blocks; %zu of %zu experts only in the file, %zu both on the card and in RAM; idle release %d s, RAM floor %.1f GiB\n",
                 x.bytes / 1073741824.0, x.live.size(), only_file, total_experts, twice, x.idle_s, x.floor_gib);
}

int Engine::xch_cls(uint32_t bytes) const { return (int)(std::lower_bound(xch.sizes.begin(), xch.sizes.end(), bytes) - xch.sizes.begin()); }

// a copy that reads or overwrites what save `seq` works on runs after it
void Engine::xch_after(uint64_t seq, cudaStream_t cs) {
    Xch& x = xch;
    if (seq == 0 || seq + Xch::NX <= x.seq) return;  // its ring entry was reused: complete
    CK(cudaStreamWaitEvent(cs, x.ev[seq % Xch::NX], 0));
}
void Engine::xch_host_wait(uint64_t seq) {  // the bytes of save `seq` are in their place
    Xch& x = xch;
    if (seq == 0 || seq + Xch::NX <= x.seq) return;
    CK(cudaEventSynchronize(x.ev[seq % Xch::NX]));
}
void Engine::xch_drain() {  // every save has landed: before slots are unmapped or lent, or other threads read the store
    if (xch.on) CK(cudaStreamSynchronize(xch.stx));
}

// a copy to the card is about to read expert g from its place and to overwrite `slot`
void Engine::xch_fetch(int g, int slot, cudaStream_t cs) {
    Xch& x = xch;
    if (slot < tier.nhot) {
        ++x.miss_now[(size_t)x.slot_cls[(size_t)slot]];
        if (x.slot_seq[(size_t)slot]) { xch_after(x.slot_seq[(size_t)slot], cs); x.slot_seq[(size_t)slot] = 0; }
    }
    if (const int p = x.place_of[(size_t)g]; p >= 0) {
        x.places[(size_t)p].tok = x.tok;
        xch_after(x.places[(size_t)p].seq, cs);
    }
}

void Engine::xch_own(int p, int g) {  // the place changes hands (g = -1: nobody)
    Xch& x = xch;
    Xch::Place& q = x.places[(size_t)p];
    if (q.owner >= 0) { x.place_of[(size_t)q.owner] = -1; tier.pin_ptr[(size_t)q.owner] = nullptr; }
    q.owner = g;
    q.tok = x.tok;
    if (g >= 0) { x.place_of[(size_t)g] = p; tier.pin_ptr[(size_t)g] = x.base + q.off; }
}

int Engine::xch_place(int g) {  // a place for expert g, or -1
    Xch& x = xch;
    const Tier& t = tier;
    const size_t nc = x.sizes.size(), c0 = (size_t)xch_cls(pack.experts[(size_t)g].bytes);
    for (size_t c = c0; c < nc; ++c) {
        auto& v = x.freep[c];
        while (!v.empty()) {
            const int p = v.back();
            v.pop_back();
            const Xch::Place& q = x.places[(size_t)p];
            if (q.owner < 0 && x.live[(size_t)q.blk]) return p;
        }
    }
    for (size_t c = c0; c < nc; ++c) {
        auto& d = x.dup[c];
        while (!d.empty()) {
            const int p = d.back().second;
            d.pop_back();
            const Xch::Place& q = x.places[(size_t)p];
            const int s = q.owner >= 0 ? t.res[(size_t)q.owner] : -1;
            if (s >= 0 && s < t.nhot && q.tok < x.tok && x.tail_tok[(size_t)s] != x.tok) return p;
        }
    }
    for (size_t c = c0; c < nc; ++c) {
        auto& v = x.cold[c];
        while (!v.empty()) {
            const int p = v.back().second;
            const Xch::Place& q = x.places[(size_t)p];
            if (q.owner < 0 || t.res[(size_t)q.owner] >= 0 || q.tok >= x.tok) { v.pop_back(); continue; }
            if (x.score[(size_t)q.owner] >= x.score[(size_t)g]) break;
            v.pop_back();
            return p;
        }
    }
    return -1;
}

void Engine::xch_save(int g, int slot, int p) {  // slot of the card -> place
    Xch& x = xch;
    const uint64_t seq = x.seq + 1;
    const int i = (int)(seq % Xch::NX);
    if (seq > Xch::NX) CK(cudaEventSynchronize(x.ev[i]));  // the entry of save seq-NX is reused
    x.seq = seq;
    xch_own(p, g);
    Xch::Place& q = x.places[(size_t)p];
    q.seq = seq;
    CK(cudaMemcpyAsync(x.base + q.off, tier.d_pool + tier.slot_off[(size_t)slot], pack.experts[(size_t)g].bytes, cudaMemcpyDeviceToHost, x.stx));
    CK(cudaEventRecord(x.ev[i], x.stx));
    x.slot_seq[(size_t)slot] = seq;
    ++x.n_saved;
}

// The tail (the slots the next ~3 steps overwrite, per slot size, in the order of the victim choice), the redundant places and the coldest places.
void Engine::xch_lists(bool all_cold) {
    Xch& x = xch;
    const Tier& t = tier;
    const size_t nc = x.sizes.size();
    const bool by_heat = cpool != nullptr && async_promo;
    for (size_t c = 0; c < nc; ++c) { x.by[c].clear(); x.dup[c].clear(); }
    for (int s = 0; s < t.nhot_active; ++s) {
        const int g = t.slot_g[(size_t)s];
        if (g < 0) continue;
        const double age = by_heat ? -(double)t.heat[(size_t)g] / (double)std::max<uint32_t>(1u, pack.experts[(size_t)g].bytes) - 1e-18 * (double)t.last[(size_t)s]
                                   : (double)(t.clock > t.last[(size_t)s] ? t.clock - t.last[(size_t)s] : 0) * (double)layer_slot_inv_weight(g / NEXP);
        x.by[(size_t)x.slot_cls[(size_t)s]].push_back({-age, s});
    }
    x.todo.clear();
    x.todo_next = 0;
    for (size_t c = 0; c < nc; ++c) {
        auto& v = x.by[c];
        if (v.empty()) continue;
        const size_t w = std::min(v.size(), std::max<size_t>(1, std::min(v.size() / 2, (size_t)std::max(8.f, 3.f * x.miss_avg[c]))));
        std::partial_sort(v.begin(), v.begin() + (long)w, v.end());
        for (size_t i = 0; i < w; ++i) {
            const int s = v[i].second, g = t.slot_g[(size_t)s];
            x.tail_tok[(size_t)s] = x.tok;
            if (x.place_of[(size_t)g] < 0) x.todo.push_back({(float)i / (float)w, s, g, t.last[(size_t)s]});
        }
        for (size_t i = w; i < v.size(); ++i) {
            const int s = v[i].second, p = x.place_of[(size_t)t.slot_g[(size_t)s]];
            if (p >= 0) x.dup[(size_t)x.places[(size_t)p].cls].push_back({t.last[(size_t)s], p});
        }
    }
    for (auto& d : x.dup) {  // most recently used last: taken first
        const size_t n = all_cold ? d.size() : std::min<size_t>(d.size(), 64);
        std::partial_sort(d.begin(), d.begin() + (long)n, d.end(), std::greater<>());
        d.resize(n);
        std::reverse(d.begin(), d.end());
    }
    std::sort(x.todo.begin(), x.todo.end(), [](const Xch::Todo& a, const Xch::Todo& b) { return a.rank < b.rank; });
    if (all_cold || x.tok % 16 == 1) {  // the least used places, coldest last
        for (auto& v : x.cold) v.clear();
        for (size_t p = 0; p < x.places.size(); ++p) {
            const Xch::Place& q = x.places[p];
            if (q.owner >= 0 && t.res[(size_t)q.owner] < 0) x.cold[(size_t)q.cls].push_back({x.score[(size_t)q.owner], (int)p});
        }
        for (auto& v : x.cold) {
            const size_t n = std::min<size_t>(v.size(), 1024);
            std::partial_sort(v.begin(), v.begin() + (long)n, v.end());
            v.resize(n);
            std::reverse(v.begin(), v.end());
        }
    }
    const size_t layers = h_tab_meta.size() / (size_t)NEXP;
    x.per_layer = (x.todo.size() + layers - 1) / std::max<size_t>(1, layers);
}

// start of a decode step, once the host has the router ids of the first MoE layer
// moving: experts whose copy to the card may still be running (ncx_c2_step.inc): their places are kept; null: wait for those copies
void Engine::xch_begin(int rows, const std::vector<int>* moving) {
    Xch& x = xch;
    if (!moving) CK(cudaStreamSynchronize(stc));  // the background promotions of the step before have read their places
    if (x.after_prefill) { xch_ring_stop(); x.hold = false; x.after_prefill = false; std::fill(x.miss_now.begin(), x.miss_now.end(), 0); }  // the slots a prefill borrowed were just restored: not misses
    ++x.tok;
    if (moving) for (int g : *moving) if (const int p = x.place_of[(size_t)g]; p >= 0) x.places[(size_t)p].tok = x.tok;
    if ((x.rows += rows) >= 2048) { for (float& v : x.score) v *= 0.5f; x.rows = 0; }
    for (size_t c = 0; c < x.sizes.size(); ++c) { x.miss_avg[c] = 0.9f * x.miss_avg[c] + 0.1f * (float)x.miss_now[c]; x.miss_now[c] = 0; }
    xch_integrate();
    if (x.floor_gib > 0 && x.tok % 64 == 0) xch_pressure();
    xch_lists(false);
}

// after the misses of a layer have been issued: save a share of the tail
void Engine::xch_step() {
    Xch& x = xch;
    const Tier& t = tier;
    for (size_t n = 0; n < x.per_layer && x.todo_next < x.todo.size();) {
        const Xch::Todo d = x.todo[x.todo_next++];
        if (t.slot_g[(size_t)d.slot] != d.g || t.last[(size_t)d.slot] != d.last || x.place_of[(size_t)d.g] >= 0) continue;  // used again or already gone
        const int p = xch_place(d.g);
        if (p < 0) continue;
        ++n;
        xch_save(d.g, d.slot, p);
    }
}

// A prefill is about to overwrite the borrowed slots: keep their experts in RAM, so that pp_end does not read them from the file.
void Engine::xch_lend(const std::vector<PPEvict>& ev) {
    xch.hold = false;  // a long prompt uses every expert several times: the sooner they are in RAM the better
    Xch& x = xch;
    if (!x.on) return;
    ++x.tok;
    xch_integrate();
    xch_lists(true);
    for (const PPEvict& v : ev) {
        if (x.place_of[(size_t)v.g] >= 0) continue;
        const int p = xch_place(v.g);
        if (p >= 0) xch_save(v.g, v.slot, p);
    }
    xch_drain();
}

// ---- experts that live only in the file ----

// The CPU is about to compute expert g. Returns its slab; a slab that is still being read has *left > 0 until its bytes are there.
const uint8_t* Engine::xch_cpu(int g, const std::atomic<int>** left) {
    Xch& x = xch;
    *left = nullptr;
    int p = x.place_of[(size_t)g];
    if (p >= 0) {
        x.places[(size_t)p].tok = x.tok;
        xch_host_wait(x.places[(size_t)p].seq);
        return x.base + x.places[(size_t)p].off;
    }
    const ncx::Expert& e = pack.experts[(size_t)g];
    Xch::Read& r = x.rd[x.n_rd];
    uint8_t* dst;
    p = xch_place(g);
    if (p >= 0) {
        xch_host_wait(x.places[(size_t)p].seq);
        xch_own(p, g);
        x.places[(size_t)p].rd_tok = x.tok;
        x.places[(size_t)p].rd = x.n_rd;
        dst = x.base + x.places[(size_t)p].off;
        ++x.n_kept;
    } else {
        dst = x.bounce.get() + (size_t)x.n_rd * tier.slot_bytes;
    }
    ++x.n_rd;
    ++tier.ssd_reads;
    r.a = r.b = PPReadPool::Job{};
    r.a.pack = r.b.pack = &pack;
    r.a.left = r.b.left = &r.left;
    r.a.dst = dst;
    if (pack.is_gguf) {  // two tensors: two reads at the same time
        const uint32_t tail = e.w2off + e.w2_raw_bytes;
        if (e.w2off > e.w1_raw_bytes) std::memset(dst + e.w1_raw_bytes, 0, e.w2off - e.w1_raw_bytes);
        if (e.bytes > tail) std::memset(dst + tail, 0, e.bytes - tail);
        r.a.off = e.off; r.a.bytes = e.w1_raw_bytes;
        r.b.off = e.w2_file_off; r.b.bytes = e.w2_raw_bytes; r.b.dst = dst + e.w2off;
        r.left.store(2, std::memory_order_relaxed);
        x.readers->submit(&r.a);
        x.readers->submit(&r.b);
    } else {
        r.a.exp = &e;
        r.left.store(1, std::memory_order_relaxed);
        x.readers->submit(&r.a);
    }
    *left = &r.left;
    return dst;
}
bool Engine::xch_reading(int g) const {
    const int p = xch.place_of[(size_t)g];
    return p >= 0 && xch.places[(size_t)p].rd_tok == xch.tok && xch.places[(size_t)p].rd >= 0 && xch.rd[xch.places[(size_t)p].rd].left.load(std::memory_order_acquire) != 0;
}
void Engine::xch_reads_done() {  // the CPU jobs of the layer have ended, and with them the reads
    Xch& x = xch;
    for (int i = 0; i < x.n_rd; ++i)
        if (x.rd[i].left.load(std::memory_order_acquire) != 0) { std::fprintf(stderr, "expert read failed\n"); std::exit(8); }
    x.n_rd = 0;
}
void Engine::xch_load(int g) {  // file -> place, now (an expert that would only pass through a scratch slot)
    Xch& x = xch;
    const int p = xch_place(g);
    if (p < 0) return;
    xch_host_wait(x.places[(size_t)p].seq);
    if (!pack.pread_expert(pack.experts[(size_t)g], x.base + x.places[(size_t)p].off)) { std::fprintf(stderr, "expert read failed\n"); std::exit(8); }
    xch_own(p, g);
    ++tier.ssd_reads;
    ++x.n_kept;
}

// The embedding rows of tokens not seen before, once the pack is not mapped any more.
void Engine::emb_read(const int* ids, int T) {
    std::vector<int> miss;
    for (int t = 0; t < T; ++t) {
        int& at = emb_at[(size_t)ids[t]];
        if (at >= 0) continue;
        at = (int)(emb_cache.size() / emb_row_bytes) + (int)miss.size();
        miss.push_back(ids[t]);
    }
    if (miss.empty()) return;
    const size_t base = emb_cache.size();
    emb_cache.resize(base + miss.size() * emb_row_bytes);
    std::atomic<size_t> next{0};
    std::atomic<bool> ok{true};
    auto run = [&]() {
        for (size_t i; (i = next.fetch_add(1)) < miss.size();)
            if (!pack.pread_all(emb_cache.data() + base + i * emb_row_bytes, embed_t->off + (uint64_t)miss[i] * emb_row_bytes, emb_row_bytes)) ok = false;
    };
    std::vector<std::thread> th;
    for (size_t k = 1; k < std::min<size_t>(16, miss.size() / 16); ++k) th.emplace_back(run);
    run();
    for (auto& x : th) x.join();
    if (!ok) { std::fprintf(stderr, "embedding read failed\n"); std::exit(8); }
}

// ---- prefill: read ahead of the copies ----

void Engine::xch_ring_stop() {
    Xch& x = xch;
    for (; x.ring_head < x.ring_tail; ++x.ring_head)
        while (x.ring_rd[x.ring_head % Xch::RN].left.load(std::memory_order_acquire) > 0) std::this_thread::yield();
    x.ring_want.clear();
    x.ring_next = 0;
}
void Engine::xch_ring_start(std::vector<int> gs) {
    xch_ring_stop();
    xch.ring_want = std::move(gs);
    if (!xch.ring_want.empty()) xch_ring_pump(false);
}
void Engine::xch_ring_pump(bool wait) {  // issue reads while buffers are free
    Xch& x = xch;
    while (x.ring_next < x.ring_want.size() && x.ring_tail - x.ring_head < Xch::RN) {
        const int i = (int)(x.ring_tail % Xch::RN);
        if (x.ring_busy[i]) {
            if (wait) CK(cudaEventSynchronize(x.ring_ev[i]));
            else if (cudaEventQuery(x.ring_ev[i]) != cudaSuccess) return;
            x.ring_busy[i] = false;
        }
        wait = false;
        Xch::Read& r = x.ring_rd[i];
        r.g = x.ring_want[x.ring_next++];
        r.a = PPReadPool::Job{};
        r.a.pack = &pack;
        r.a.exp = &pack.experts[(size_t)r.g];
        r.a.dst = x.ring + (size_t)i * tier.slot_bytes;
        r.a.left = &r.left;
        r.left.store(1, std::memory_order_relaxed);
        ++x.ring_tail;
        ++tier.ssd_reads;
        x.readers->submit(&r.a);
    }
}
bool Engine::xch_ring_take(int g, int slot, cudaStream_t cs) {  // the copies come in the order of the reads; an expert that is not in the ring is read by the caller
    Xch& x = xch;
    if (x.ring_head == x.ring_tail) xch_ring_pump(true);
    uint64_t k = x.ring_head;
    while (k < x.ring_tail && x.ring_rd[k % Xch::RN].g != g) ++k;
    if (k == x.ring_tail) return false;
    for (; x.ring_head <= k; ++x.ring_head) {
        int v;
        while ((v = x.ring_rd[x.ring_head % Xch::RN].left.load(std::memory_order_acquire)) > 0) std::this_thread::yield();
        if (v < 0) { std::fprintf(stderr, "expert read failed\n"); std::exit(8); }
    }
    const int i = (int)(k % Xch::RN);
    const uint32_t n = pack.experts[(size_t)g].bytes;
    xch_fetch(g, slot, cs);
    CK(cudaMemcpyAsync(tier.d_pool + tier.slot_off[(size_t)slot], x.ring + (size_t)i * tier.slot_bytes, n, cudaMemcpyHostToDevice, cs));
    CK(cudaEventRecord(x.ring_ev[i], cs));
    x.ring_busy[i] = true;
    tier.fetch_bytes += n;
    xch_ring_pump(false);
    return true;
}

// ---- RAM given back to the system ----

void Engine::xch_integrate(bool wait) {  // blocks filled in the background join the store (engine thread)
    Xch& x = xch;
    if (x.fill.empty()) return;
    if (wait) for (auto& t : x.fill) if (t.joinable()) t.join();
    if (!wait && x.n_ready.load(std::memory_order_acquire) == 0) return;
    std::vector<int> ready;
    { std::lock_guard<std::mutex> lk(x.mu); ready.swap(x.ready); x.n_ready.store(0, std::memory_order_release); }
    for (int b : ready) {
        x.live[(size_t)b] = 1;
        for (int p : x.blk_places[(size_t)b]) {
            const int g = x.plan[(size_t)p];
            if (g >= 0 && x.place_of[(size_t)g] < 0) xch_own(p, g);
            else x.freep[(size_t)x.places[(size_t)p].cls].push_back(p);
        }
    }
    if ((x.fill_left -= (int)ready.size()) > 0) return;
    for (auto& t : x.fill) if (t.joinable()) t.join();
    x.fill.clear();
    std::fprintf(stderr, "[ncx] RAM store: filled again %.1f s after the request\n", now_s() - x.t_fill);
}

void Engine::xch_release(int n, const char* why) {  // the n last live blocks go back to the system
    Xch& x = xch;
    xch_integrate(true);
    CK(cudaStreamSynchronize(st));
    CK(cudaStreamSynchronize(stc));
    xch_drain();
    const double t0 = now_s();
    size_t freed = 0;
    for (int b = (int)x.live.size() - 1; b >= 0 && n > 0; --b) {
        if (!x.live[(size_t)b]) continue;
        for (int p : x.blk_places[(size_t)b]) { xch_own(p, -1); x.places[(size_t)p].seq = 0; }
        uint8_t* q = x.base + (size_t)b * Xch::BLOCK;
        if (x.reg[(size_t)b]) CK(cudaHostUnregister(q));
        xch_decommit(q, xch_block_bytes(b));
        x.reg[(size_t)b] = x.live[(size_t)b] = 0;
        freed += xch_block_bytes(b);
        --n;
    }
    if (freed) std::fprintf(stderr, "[ncx] RAM store: %.2f GiB given back to the system (%s) in %.2f s\n", freed / 1073741824.0, why, now_s() - t0);
}

void Engine::xch_pressure() {
    const double avail = ncx_host_avail_bytes() / 1073741824.0;
    if (avail < xch.floor_gib) xch_release((int)std::ceil((xch.floor_gib + 0.5 - avail) * 1073741824.0 / Xch::BLOCK), "little free RAM");
}

void Engine::xch_wake() {  // a request arrives: fill the missing blocks in the background, as far as the free RAM allows
    Xch& x = xch;
    if (!x.on || !x.fill.empty()) return;
    std::vector<int> blocks;
    for (size_t b = 0; b < x.live.size(); ++b) if (!x.live[b]) blocks.push_back((int)b);
    if (blocks.empty()) return;
    if (x.floor_gib > 0) {
        const double room = (ncx_host_avail_bytes() / 1073741824.0 - x.floor_gib - 1.0) * 1073741824.0 / Xch::BLOCK;
        blocks.resize(std::min(blocks.size(), (size_t)std::max(0.0, room)));
        if (blocks.empty()) return;
    }
    // per slab size, the most used experts that are neither on the card nor in RAM, then the ones on the card
    std::vector<std::vector<std::pair<float, int>>> want(x.sizes.size());
    for (size_t g = 0; g < x.score.size(); ++g)
        if (x.place_of[g] < 0) want[(size_t)xch_cls(pack.experts[g].bytes)].push_back({tier.res[g] < 0 ? x.score[g] : x.score[g] - 1e9f, (int)g});
    for (auto& v : want) std::sort(v.begin(), v.end(), std::greater<>());
    std::vector<size_t> at(want.size(), 0);
    for (int b : blocks)
        for (int p : x.blk_places[(size_t)b]) {
            const size_t c = (size_t)x.places[(size_t)p].cls;
            x.plan[(size_t)p] = at[c] < want[c].size() ? want[c][at[c]++].second : -1;
        }
    x.todo_blocks = blocks;
    x.next_block = 0;
    x.fill_left = (int)blocks.size();
    x.t_fill = now_s();
    x.hold = true;
    int dev = 0;
    CK(cudaGetDevice(&dev));
    for (int k = 0; k < 16; ++k)
        x.fill.emplace_back([this, dev]() {
            Xch& x = xch;
            (void)cudaSetDevice(dev);
            while (x.hold.load(std::memory_order_relaxed) && now_s() - x.t_fill < 1.0) std::this_thread::sleep_for(std::chrono::milliseconds(2));
            for (;;) {
                const size_t i = x.next_block.fetch_add(1);
                if (i >= x.todo_blocks.size()) return;
                const int b = x.todo_blocks[i];
                uint8_t* q = x.base + (size_t)b * Xch::BLOCK;
                if (!xch_commit(q, xch_block_bytes(b))) { std::fprintf(stderr, "[ncx] exchange: out of memory\n"); std::exit(8); }
                for (int p : x.blk_places[(size_t)b]) {
                    const int g = x.plan[(size_t)p];
                    if (g >= 0 && !pack.pread_expert(pack.experts[(size_t)g], x.base + x.places[(size_t)p].off)) { std::fprintf(stderr, "expert read failed\n"); std::exit(8); }
                }
                x.reg[(size_t)b] = cudaHostRegister(q, xch_block_bytes(b), cudaHostRegisterDefault) == cudaSuccess;
                { std::lock_guard<std::mutex> lk(x.mu); x.ready.push_back(b); }
                x.n_ready.fetch_add(1, std::memory_order_release);
            }
        });
}

// NCX_EXCHANGE_CHECK=1: at the end of a request every slab in RAM and on the card is compared with the file
void Engine::xch_check() {
    Xch& x = xch;
    Tier& t = tier;
    if (!x.on) return;
    static const bool want = std::getenv("NCX_EXCHANGE_CHECK") && std::atoi(std::getenv("NCX_EXCHANGE_CHECK")) != 0;
    if (!want) return;
    c2_settle();  // the copies on their way enter the table
    CK(cudaStreamSynchronize(st));
    CK(cudaStreamSynchronize(stc));
    xch_drain();
    xch_integrate(true);
    std::atomic<size_t> bad_ram{0}, n_ram{0};
    std::vector<std::thread> th;
    for (int k = 0; k < 8; ++k)
        th.emplace_back([&, k]() {
            std::vector<uint8_t> f(t.slot_bytes);
            for (size_t p = (size_t)k; p < x.places.size(); p += 8) {
                const Xch::Place& q = x.places[p];
                if (q.owner < 0) continue;
                const ncx::Expert& e = pack.experts[(size_t)q.owner];
                const bool idx_ok = x.live[(size_t)q.blk] && x.place_of[(size_t)q.owner] == (int)p && t.pin_ptr[(size_t)q.owner] == x.base + q.off;
                if (!idx_ok || !pack.pread_expert(e, f.data()) || std::memcmp(f.data(), x.base + q.off, e.bytes) != 0) ++bad_ram;
                ++n_ram;
            }
        });
    for (auto& a : th) a.join();
    size_t bad_card = 0, n_card = 0;
    std::vector<uint8_t> f(t.slot_bytes), c(t.slot_bytes);
    for (int s = 0; s < t.nhot_active; ++s) {
        const int g = t.slot_g[(size_t)s];
        if (g < 0) continue;
        const ncx::Expert& e = pack.experts[(size_t)g];
        CK(cudaMemcpy(c.data(), t.d_pool + t.slot_off[(size_t)s], e.bytes, cudaMemcpyDeviceToHost));
        if (t.res[(size_t)g] != s || !pack.pread_expert(e, f.data()) || std::memcmp(f.data(), c.data(), e.bytes) != 0) ++bad_card;
        ++n_card;
    }
    std::fprintf(stderr, "[ncx] exchange check: RAM %zu slabs, %zu wrong; card %zu slabs, %zu wrong (%llu saves so far)\n", n_ram.load(), bad_ram.load(), n_card, bad_card, (unsigned long long)x.n_saved);
}
