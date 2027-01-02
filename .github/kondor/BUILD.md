# Build Kondor

Only to change the code or to try another card. To use it, [download it](../README.md#install).

Windows, an RTX 30 card, Visual Studio 2022 Build Tools, CMake, Ninja and CUDA 13. From the root of the repository, in an x64 developer prompt:

```bat
cmake -G Ninja -S engine\src\nemochonk -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CUDA_ARCHITECTURES=86
cmake --build build --target ncx
```

The result, `build\ncx.exe`, is the engine that Strata calls `strata-nemochonk.exe`. It has only been built for `86`, the RTX 30 series. `ncx.exe --version` says which Kondor it is.

## Run

Install Python 3.12 and the packages of `terminal\requirements.txt`. Then, from the root of the repository:

```bat
python .github\kondor\kondor.py --engine build\ncx.exe
```

It is the same program as in the download. Its settings are in `%LOCALAPPDATA%\Kondor\settings.json`: port, length of the context, folder and size of the saved conversations. The logs are beside it, in `logs`.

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
| `NCX_CPU_SHORT_T` | 2048 | New messages of up to this many tokens share the missing experts between processor and card |
| `NCX_CPU_MAX_PINNED` | 2 | Experts per layer computed on the processor instead of copied |
| `NCX_CPU_MAX_PAGEABLE` | 4 | The same, for those read from the SSD |
| `NCX_MTP_HOT_EXPERTS` | 512 | Keeps the whole drafter on the card |

Engine options: `--ctx 458752 --kv q8_0 --kv-resident 0 --ram-gib 13 --vram-reserve-mib 1792 --dmtp5 FILE --dflash2 FILE`. `--dflash2` is the drafter that `kondor.py` prepares from [that of RedHatAI](https://huggingface.co/RedHatAI/NemoChonk-Nano-95B-A7B-Preview-speculator.dflash2) with `terminal/tools/dflash2_pack.py --q4_0`. If the model file cannot use it, the one of `--dmtp5` is used. For these drafts the output head is ranked with one bit per weight (97 MiB of video memory); `NCX_DRAFT_RANK=0` turns that off. For pictures, `--vision FILE --vision-mode gpu`. If you launch it through Strata yourself, ask for `--vision cpu --set vision-mode=gpu`: with `--vision gpu` it also holds 1.9 GB of video memory back, which Kondor does not need. For conversations on the SSD, add `--conversation-spill-dir FOLDER --conversation-spill-mib 51200 --conversation-spill-persist`, with one folder per model.
