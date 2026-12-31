# Benchmarks

Every version of Kondor against the Strata of its day, model by model, newest first. Strata moves fast, so a table is only true for its two versions and its date. Old tables are never edited, and a row that Strata wins is published too.

| Kondor | Strata | Date | Models |
|---|---|---|---|
| [1.1.0](#kondor-110) | 0.2.47 | 31 December 2026 | [Mistral 5 Nano 95B, speed and quality](#kondor-110), with the [standard tests](tests/README.md) |
| [1.0.0](#kondor-100) | 0.2.47 | 31 December 2026 | [Mistral 5 Nano 95B, speed and quality](#mistral-5-nano-95b-speed-and-quality), with the [standard tests](tests/README.md) |
| [1.0.0](#kondor-100) | 0.2.47 | 30 December 2026 | [Mistral 5 Nano 95B](#mistral-5-nano-95b), [Mistral 5 Nano 95B, community variant](#mistral-5-nano-95b-community-variant) |

## Kondor 1.1.0

Against Strata 0.2.47 and Kondor 1.0.0, 31 December 2026, all three in the same session. The official weights of Mistral 5 Nano 95B, [GSQ-RCO `IQ3_XXS`](https://huggingface.co/ISTA-DASLab/NemoChonk-Nano-95B-A7B-Preview-GSQ-RCO-GGUF), with the [standard tests](tests/README.md). Average of two passes.

|  | Strata 0.2.47 | Kondor 1.0.0 | Kondor 1.1.0 | 1.1.0 against Strata |
|---|---:|---:|---:|---:|
| **Read** 128,000 tokens | 2,371 tok/s | 4,950 tok/s | **4,922 tok/s** | 2.1× |
| **Write** | 77 tok/s | 179 tok/s | **194 tok/s** | 2.5× |
| **Write**, temperature 1 | 79 tok/s | 183 tok/s | **198 tok/s** | 2.5× |
| **Write** after 128,000 tokens | 69 tok/s | 176 tok/s | **180 tok/s** | 2.6× |
| **Rewrite** two files with one change | 141 tok/s | 746 tok/s | **756 tok/s** | 5.4× |
| **Energy** to write 1,000 tokens | 3,703 J | 1,916 J | **1,804 J** | 51 % less |
| **RAM left free**, at the least | 3.8 GB | 8.1 GB | **8.1 GB** |  |
| **Facts** found in 128,000 tokens, of 200 | 176 and 176 | 178 and 172 | 175 and 174 | same |
| **Same first choice** as Strata, reading up to 20,000 tokens | 97.3 % \* | 97.4 % | 97.4 % | same |
| **Same first choice** as Strata, reading 120,000 tokens | 97.7 % \* | 97.7 % | 97.7 % | same |
| **Same first choice** as Strata, writing |  | 97.8 % | 97.6 % | same |
| Picture, tool, conversation that goes on, files without a mistake | all right | all right | all right |  |

\* Strata against itself, reading in blocks of another size: what rounding alone changes.

**1.1.0 writes about 8 % faster than 1.0.0 and keeps its quality.** Reading and rewriting are the same. The two passes of 1.0.0 differed by 10 % (170 and 187 tok/s) and those of 1.1.0 by 4 % (190 and 199), so the 8 % is approximate.

## Kondor 1.0.0

Against Strata 0.2.47, 30 and 31 December 2026.

### Mistral 5 Nano 95B, speed and quality

31 December 2026, the official weights, with the [standard tests](tests/README.md). The texts are not those of the day before, so the numbers of both days cannot be mixed. Average of two passes.

| | Strata 0.2.47 | Kondor 1.0.0 | |
|---|---:|---:|---:|
| **Read** 128,000 tokens | 2,371 tok/s | **4,950 tok/s** | 2.1× |
| **Write** | 77 tok/s | **179 tok/s** | 2.3× |
| **Write**, temperature 1 | 79 tok/s | **183 tok/s** | 2.3× |
| **Write** after 128,000 tokens | 69 tok/s | **176 tok/s** | 2.5× |
| **Rewrite** two files with one change | 141 tok/s | **746 tok/s** | 5.3× |
| **Energy** to write 1,000 tokens | 3,703 J | **1,916 J** | 48 % less |
| **RAM left free**, at the least | 3.8 GB | **8.1 GB** | |
| **Facts** found in 128,000 tokens, of 200 | 176 and 176 | 178 and 172 | same |
| **Same first choice** as Strata, reading up to 20,000 tokens | 97.3 % \* | 97.4 % | same |
| **Same first choice** as Strata, reading 120,000 tokens | 97.7 % \* | 97.7 % | same |
| **Same first choice** as Strata, writing | | 97.8 % | same |
| Picture, tool, conversation that goes on, files without a mistake | all right | all right | |

\* Strata against itself, reading in blocks of another size: what rounding alone changes.

**Kondor does not lose quality.** It is as far from Strata as Strata is from itself. The small difference in facts of the day before, with 61 of them, does not appear with 200 harder ones.

### Mistral 5 Nano 95B

The official weights, [GSQ-RCO `IQ3_XXS`](https://huggingface.co/ISTA-DASLab/NemoChonk-Nano-95B-A7B-Preview-GSQ-RCO-GGUF), 37 GB.

| | Strata 0.2.47 | Kondor 1.0.0 | |
|---|---:|---:|---:|
| **Read** 128,000 tokens | 2,291 tok/s | **4,955 tok/s** | 2.2× |
| **Write** | 98 tok/s | **182 tok/s** | 1.9× |
| **Write**, temperature 1 | 99 tok/s | **162 tok/s** | 1.6× |
| **Write** after 128,000 tokens | 76 tok/s | **130 tok/s** | 1.7× |
| **Rewrite** a file with small changes | 162 tok/s | **713 tok/s** | 4.4× |
| **Energy** to read 1,000 tokens | 142 J | **67 J** | 53 % less |
| **Energy** to write 1,000 tokens | 3,063 J | **1,797 J** | 41 % less |
| **RAM** held while working | 12.8 to 16.9 GB | 14.8 GB | |
| Facts found in 128,000 tokens | **48 to 49 of 61** | 46 to 47 of 61 | |

Facts are the one row where Strata stays slightly ahead; 12 of the 61 were missed in all four runs, so most of the misses come from the model.

### Mistral 5 Nano 95B, community variant

The same quantization and size, with the weights of an uncensored variant. Kondor ran as an earlier build of the same day, before the two changes for pictures and the version number. No row here uses pictures.

| | Strata 0.2.47 | Kondor 1.0.0 | |
|---|---:|---:|---:|
| **Read** 128,000 tokens | 2,314 tok/s | **4,875 tok/s** | 2.1× |
| **Write** | 99 tok/s | **177 tok/s** | 1.8× |
| **Write**, temperature 1 | 101 tok/s | **174 tok/s** | 1.7× |
| **Write** after 128,000 tokens | 73 tok/s | **137 tok/s** | 1.9× |
| **Rewrite** a file with small changes | 165 tok/s | **694 tok/s** | 4.2× |
| **Energy** to read 1,000 tokens | 141 J | **68 J** | 52 % less |
| **Energy** to write 1,000 tokens | 3,076 J | **1,850 J** | 40 % less |
| **RAM** held while working | 15.9 GB | **14.9 GB** | |
| Facts found in 128,000 tokens | **19 of 21** | 17 to 18 of 21 | |

## How they are measured

From 31 December 2026, with the [standard tests](tests/README.md), which anybody can run. Before that, as follows.

- **PC:** RTX 3090 at 350 W, Ryzen 9 9950X3D, 32 GB of RAM, Windows 11.
- **Same for both:** the model file, the prompts and the drafter. Two runs each, alternated (Strata, Kondor, Kondor, Strata); the tables give the average.
- **Read:** one prompt of 128,000 tokens, until the first word.
- **Write:** five short requests, up to 400 tokens each; eight at temperature 1. After 128,000 tokens, one answer to that long prompt.
- **Rewrite:** two files returned with small changes.
- **Energy:** the counter of the graphics card. The rest of the PC is not included.
- **RAM held:** what the engine keeps for itself while working.
- **Facts:** facts spread over the 128,000 tokens, asked for at the end. With the official weights, a first round of 21 gave 18 for Strata and 16 to 17 for Kondor, so it was repeated with 61. With the variant only 21 were asked: a small sample.
- Answers are greedy except where the table says temperature 1.
- **Settings**, also in the standard tests: those of [BUILD.md](BUILD.md) for Kondor. Strata ran with 11.5 GB of RAM for experts and without its picture reader: with the 13 GB that Kondor uses, less than 1 GB stayed free.

This is one PC: yours will differ.
