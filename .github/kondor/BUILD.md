# Build Kondor

Only to change the code or to try another card. To use it, [download it](../README.md#install-and-use).

Windows, an RTX 30 card, Visual Studio 2022 Build Tools, CMake, Ninja and CUDA 13. From the root of the repository, in an x64 developer prompt:

```bat
cmake -G Ninja -S engine\src\nemochonk -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CUDA_ARCHITECTURES=86
cmake --build build --target ncx
```

The result, `build\ncx.exe`, is the engine that Strata calls `strata-nemochonk.exe`. It has only been built for `86`, the RTX 30 series. `ncx.exe --version` says which Kondor it is.

## Run

Install [Strata](https://github.com/Niko1221/Strata) and start Mistral 5 Nano with it once: Kondor uses its program and the libraries of its engine. Then:

```bat
python .github\kondor\kondor.py --engine build\ncx.exe --model-path D:\models\NemoChonk-Nano-95B-A7B-Preview-GSQ-RCO-IQ3_XXS.gguf
```

Keep the DMTP5 and Vision files in the folder of the model. Other options go to `strata launch`, such as `--port 8090`. Strata may say that it does not know a few options: they belong to this engine and they work. `strata launch --stop` closes it. Strata's own engine stays as it was, and starting Strata as usual uses it.

## Settings

`kondor.py` sets all of these.

These parts are off unless you set them as environment variables. The values are the ones used for the benchmarks:

| Variable | Value | What it does |
|---|---:|---|
| `NCX_EXCHANGE` | 1 | One copy of each expert |
| `NCX_RAM_IDLE_S` | 300 | Seconds without use before the RAM is given back |
| `NCX_BATCH` | 1 | Writes with one job per step |
| `NCX_C2_TPP` | 0 | Reads with Strata's own trunk kernels, faster here |
| `NCX_COPY_WINDOW` | 256 | Tokens copied at once, at most |
| `NCX_WDDM_GUARD` | 1 | Keeps the margin of video memory |
| `NCX_CPU_EXPERTS` | 8 | Processor threads for experts |
| `NCX_CPU_MAX_PINNED` | 2 | Experts per layer computed on the processor instead of copied |
| `NCX_CPU_MAX_PAGEABLE` | 4 | The same, for those read from the SSD |
| `NCX_MTP_HOT_EXPERTS` | 512 | Keeps the whole drafter on the card |

Engine options: `--ctx 458752 --kv q8_0 --kv-resident 0 --ram-gib 13 --vram-reserve-mib 1792`. For pictures, `--vision FILE --vision-mode gpu`. If you launch it through Strata yourself, ask for `--vision cpu --set vision-mode=gpu`: with `--vision gpu` it also holds 1.9 GB of video memory back, which Kondor does not need. For conversations on the SSD, add `--conversation-spill-dir FOLDER --conversation-spill-mib 51200 --conversation-spill-persist`, with one folder per model.
