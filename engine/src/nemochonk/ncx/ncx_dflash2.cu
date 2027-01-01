// ncx_dflash2.cu - what a DFlash2 drafter reads from the trunk: the residual streams as the mixer of a block reads them, before its norm.
// Copyright (c) 2026 Niko1221 and the Strata contributors, SPDX-License-Identifier: MIT.
#include "ncx_dflash2.hpp"

namespace ncx {

static __global__ void k_dflash2_tap(const float* __restrict__ streams, const float* __restrict__ w, float* __restrict__ out, size_t stride, int H, bool raw) {
    const int i = (int)(blockIdx.x * blockDim.x + threadIdx.x);
    if (i >= H) return;
    const size_t row = blockIdx.y;
    float v = 0.f;
    for (int r = 0; r < 3; ++r) v += (raw ? w[r] : 1.f / (1.f + expf(-w[r]))) * streams[(row * 3 + r) * H + i];
    out[row * stride + i] = v;
}

void launch_dflash2_tap(const float* streams, const float* w, float* out, size_t stride, int rows, int H, bool raw, cudaStream_t st) {
    k_dflash2_tap<<<dim3((H + 255) / 256, rows), 256, 0, st>>>(streams, w, out, stride, H, raw);
}

}  // namespace ncx
