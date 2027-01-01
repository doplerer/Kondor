// ncx_dflash2.hpp - kernel of the DFlash2 drafts (--dflash2, ncx_dflash2.inc).
// Copyright (c) 2026 Niko1221 and the Strata contributors, SPDX-License-Identifier: MIT.
#pragma once
#include <cuda_runtime.h>
#include <cstddef>

namespace ncx {

// out [rows, stride]: the weighted sum of the three residual streams [rows, 3, H]. raw: the weights as they are (GGUF), else their sigmoid
void launch_dflash2_tap(const float* streams, const float* w, float* out, size_t stride, int rows, int H, bool raw, cudaStream_t st);

}  // namespace ncx
