# Benchmarks

Kondor against the Strata of its day, on the same PC and with the same model. Three questions, one table each:

1. [Is it faster?](#1-is-it-faster)
2. [Does it answer the same?](#2-does-it-answer-the-same)
3. [How does it do in public exams?](#3-how-does-it-do-in-public-exams)

What was measured before is in [Earlier versions](#earlier-versions), and how, in [How it is measured](#how-it-is-measured). If Strata wins somewhere, it is here too.

**Now: Kondor 1.1.0, Strata 0.2.47, 31 December 2026.** Mistral 5 Nano 95B, the official weights in [GSQ-RCO `IQ3_XXS`](https://huggingface.co/ISTA-DASLab/NemoChonk-Nano-95B-A7B-Preview-GSQ-RCO-GGUF), 37 GB.

## 1. Is it faster?

| | Strata 0.2.47 | Kondor 1.0.0 | Kondor 1.1.0 | 1.1.0 against Strata |
|---|---:|---:|---:|---:|
| **Read** 128,000 tokens | 2,371 tok/s | 4,950 tok/s | **4,922 tok/s** | 2.1× |
| **Write** | 77 tok/s | 179 tok/s | **194 tok/s** | 2.5× |
| **Write**, temperature 1 | 79 tok/s | 183 tok/s | **198 tok/s** | 2.5× |
| **Write** after 128,000 tokens | 69 tok/s | 176 tok/s | **180 tok/s** | 2.6× |
| **Rewrite** two files with one change | 141 tok/s | 746 tok/s | **756 tok/s** | 5.4× |
| **Energy** to write 1,000 tokens | 3,703 J | 1,916 J | **1,804 J** | 51 % less |
| **RAM left free**, at the least | 3.8 GB | 8.1 GB | **8.1 GB** | |

Average of two passes. In 1.0.0 they differed by 10 % when writing, so the 8 % that 1.1.0 gains is approximate.

## 2. Does it answer the same?

An engine must not change what the model thinks. **Kondor does not:** it is as far from Strata as Strata is from itself.

| | Strata 0.2.47 | Kondor 1.0.0 | Kondor 1.1.0 | |
|---|---:|---:|---:|---:|
| **Facts** found in 128,000 tokens, of 200, in two passes | 176 and 176 | 178 and 172 | 175 and 174 | same |
| **Same next word** as Strata, reading up to 20,000 tokens | 97.3 % \* | 97.4 % | 97.4 % | same |
| **Same next word** as Strata, reading 120,000 tokens | 97.7 % \* | 97.7 % | 97.7 % | same |
| **Same next word** as Strata, writing | | 97.8 % | 97.6 % | same |
| A picture, a tool, a conversation that goes on, two files rewritten | all right | all right | all right | |
| Answers on a processor with AVX2 and without AVX-512 | yes | **no, it closes** | yes | |

\* Strata against itself, reading in blocks of another size: what rounding alone changes.

## 3. How does it do in public exams?

Right answers in very hard public tests, with few questions of each (in KINA, the best model in the world gets 53 %). **They do not say which engine is better:** with so few, luck decides more than the engine. Kondor does worse with one set of weights and better with the other; in total, 39 of 122 against 37.

| | What it asks | Official weights:<br>Strata 0.2.47 | Official weights:<br>Kondor 1.0.0 | Community variant:<br>Strata 0.2.47 | Community variant:<br>Kondor 1.0.0 |
|---|---|---:|---:|---:|---:|
| **ArXivMath** | Mathematics from new papers | 2 of 6 | 3 of 6 | 2 of 6 | 3 of 6 |
| **BFCL v4** | Using tools in long conversations | 9 of 20 | 6 of 20 | 9 of 20 | 10 of 20 |
| **KINA** | Expert knowledge of 261 subjects | 8 of 15 | 5 of 15 | 0 of 15 | 3 of 15 |
| **MultiNRC** | Reasoning in Spanish | 3 of 20 | 4 of 20 | 4 of 20 | 4 of 20 |
| **Total** | | **22 of 61** | **18 of 61** | **15 of 61** | **21 of 61** |
| **MRCR** | Memory in long texts, average mark of 6 questions | 66 % | 50 % | 83 % | 67 % |

31 December 2026, with [EvalScope](https://github.com/modelscope/evalscope) 1.16.0, high reasoning effort, temperature 1 and `min_p` 0.005. Kondor 1.1.0 has not taken them.

## Earlier versions

<details>
<summary><b>Kondor 1.0.0 against Strata 0.2.47, 30 December 2026</b></summary>

<br>

With other texts and requests, so these numbers cannot be compared with those above.

| | Official weights:<br>Strata 0.2.47 | Official weights:<br>Kondor 1.0.0 | Community variant:<br>Strata 0.2.47 | Community variant:<br>Kondor 1.0.0 |
|---|---:|---:|---:|---:|
| **Read** 128,000 tokens | 2,291 tok/s | **4,955 tok/s** | 2,314 tok/s | **4,875 tok/s** |
| **Write** | 98 tok/s | **182 tok/s** | 99 tok/s | **177 tok/s** |
| **Write**, temperature 1 | 99 tok/s | **162 tok/s** | 101 tok/s | **174 tok/s** |
| **Write** after 128,000 tokens | 76 tok/s | **130 tok/s** | 73 tok/s | **137 tok/s** |
| **Rewrite** a file with small changes | 162 tok/s | **713 tok/s** | 165 tok/s | **694 tok/s** |
| **Energy** to read 1,000 tokens | 142 J | **67 J** | 141 J | **68 J** |
| **Energy** to write 1,000 tokens | 3,063 J | **1,797 J** | 3,076 J | **1,850 J** |
| **RAM** held while working | 12.8 to 16.9 GB | 14.8 GB | 15.9 GB | **14.9 GB** |
| Facts found in 128,000 tokens | **48 to 49 of 61** | 46 to 47 of 61 | **19 of 21** | 17 to 18 of 21 |

- Average of two runs each, alternated. The community variant ran with an earlier build of the same day.
- Strata found slightly more facts here. With 200 harder ones, the day after, there was no difference.
- **Write:** five short requests, up to 400 tokens each; eight at temperature 1.

</details>

## How it is measured

- **Tables 1 and 2:** with [the tests of this repository](tests/README.md). Anybody can run them, and every version of Kondor goes through the same ones.
- **Table 3:** with public tests that measure the model more than the engine, so their program is not here.
- **PC:** RTX 3090 at 350 W, Ryzen 9 9950X3D, 32 GB of RAM, Windows 11.
- **Same for both engines:** the model file, the texts and the drafter.
- **Not the same:** Kondor uses 13 GB of RAM for experts, with the settings of [BUILD.md](BUILD.md). Strata ran with 11.5 GB and without its picture reader, because with 13 less than 1 GB stayed free.
- **Energy:** only that of the graphics card.

This is one PC: yours will differ.
