# Benchmarks

Kondor against the Strata of its day, on the same PC and with the same model. Three questions, one table each:

1. [Is it faster?](#1-is-it-faster)
2. [Does it answer the same?](#2-does-it-answer-the-same)
3. [How does it do in public exams?](#3-how-does-it-do-in-public-exams)

What was measured before is in [Earlier versions](#earlier-versions), and how, in [How it is measured](#how-it-is-measured). If Strata wins somewhere, it is here too.

**Now: Kondor 1.1.0, Strata 0.2.47, 31 December 2026.**

## The models

| Name here | What it is | Made by | File |
|---|---|---|---|
| **Official** | Mistral 5 Nano 95B (NemoChonk-Nano-95B-A7B-Preview), as Mistral published it | [Mistral](https://huggingface.co/mistralai/NemoChonk-Nano-95B-A7B-Preview) | [GSQ-RCO `IQ3_XXS`](https://huggingface.co/ISTA-DASLab/NemoChonk-Nano-95B-A7B-Preview-GSQ-RCO-GGUF) of ISTA-DASLab, 37 GB |
| **Heretic** | The same model **without censorship**: changed so that it refuses less, with the tool [Heretic](https://github.com/p-e-w/heretic) of p-e-w | [synthetic0x](https://huggingface.co/synthetic0x/NemoChonk-Nano-95B-A7B-Heretic) | The file above, with the matrices that Heretic changes taken from [the one of synthetic0x](https://huggingface.co/synthetic0x/NemoChonk-Nano-95B-A7B-Heretic-GGUF). Put together on this PC and not published, 37 GB |

## 1. Is it faster?

<table>
<tr><th align="left">Model</th><th align="left">Test</th><th align="right">Strata 0.2.47</th><th align="right">Kondor 1.0.0</th><th align="right">Kondor 1.1.0</th><th align="right">1.1.0 against Strata</th></tr>
<tr><th align="left" rowspan="7">Mistral 5 Nano 95B<br><sub>official, by <a href="https://huggingface.co/mistralai/NemoChonk-Nano-95B-A7B-Preview">Mistral</a></sub></th><td><b>Read</b> 128,000 tokens</td><td align="right">2,371 tok/s</td><td align="right">4,950 tok/s</td><td align="right"><b>4,922 tok/s</b></td><td align="right">2.1×</td></tr>
<tr><td><b>Write</b></td><td align="right">77 tok/s</td><td align="right">179 tok/s</td><td align="right"><b>194 tok/s</b></td><td align="right">2.5×</td></tr>
<tr><td><b>Write</b>, temperature 1</td><td align="right">79 tok/s</td><td align="right">183 tok/s</td><td align="right"><b>198 tok/s</b></td><td align="right">2.5×</td></tr>
<tr><td><b>Write</b> after 128,000 tokens</td><td align="right">69 tok/s</td><td align="right">176 tok/s</td><td align="right"><b>180 tok/s</b></td><td align="right">2.6×</td></tr>
<tr><td><b>Rewrite</b> two files with one change</td><td align="right">141 tok/s</td><td align="right">746 tok/s</td><td align="right"><b>756 tok/s</b></td><td align="right">5.4×</td></tr>
<tr><td><b>Energy</b> to write 1,000 tokens</td><td align="right">3,703 J</td><td align="right">1,916 J</td><td align="right"><b>1,804 J</b></td><td align="right">51 % less</td></tr>
<tr><td><b>RAM left free</b>, at the least</td><td align="right">3.8 GB</td><td align="right">8.1 GB</td><td align="right"><b>8.1 GB</b></td><td align="right"></td></tr>
<tr><th align="left" rowspan="7">Mistral 5 Nano 95B Heretic<br><sub>uncensored, by <a href="https://huggingface.co/synthetic0x/NemoChonk-Nano-95B-A7B-Heretic">synthetic0x</a></sub></th><td><b>Read</b> 128,000 tokens</td><td align="right">2,366 tok/s</td><td align="right">4,965 tok/s</td><td align="right"><b>4,955 tok/s</b></td><td align="right">2.1×</td></tr>
<tr><td><b>Write</b></td><td align="right">73 tok/s</td><td align="right">167 tok/s</td><td align="right"><b>185 tok/s</b></td><td align="right">2.6×</td></tr>
<tr><td><b>Write</b>, temperature 1</td><td align="right">75 tok/s</td><td align="right">169 tok/s</td><td align="right"><b>193 tok/s</b></td><td align="right">2.6×</td></tr>
<tr><td><b>Write</b> after 128,000 tokens</td><td align="right">68 tok/s</td><td align="right">176 tok/s</td><td align="right"><b>172 tok/s</b></td><td align="right">2.5×</td></tr>
<tr><td><b>Rewrite</b> two files with one change</td><td align="right">135 tok/s</td><td align="right">736 tok/s</td><td align="right"><b>739 tok/s</b></td><td align="right">5.5×</td></tr>
<tr><td><b>Energy</b> to write 1,000 tokens</td><td align="right">3,873 J</td><td align="right">1,996 J</td><td align="right"><b>1,885 J</b></td><td align="right">51 % less</td></tr>
<tr><td><b>RAM left free</b>, at the least</td><td align="right">3.6 GB</td><td align="right">8.1 GB</td><td align="right"><b>8.1 GB</b></td><td align="right"></td></tr>
</table>

Average of two passes. With the official model, those of 1.0.0 differed by 10 % when writing, so what 1.1.0 gains there, 8 %, is approximate.

## 2. Does it answer the same?

An engine must not change what the model thinks. **Kondor does not:** it is as far from Strata as Strata is from itself.

<table>
<tr><th align="left">Model</th><th align="left">Test</th><th align="right">Strata 0.2.47</th><th align="right">Kondor 1.0.0</th><th align="right">Kondor 1.1.0</th><th align="right"></th></tr>
<tr><th align="left" rowspan="6">Mistral 5 Nano 95B<br><sub>official, by <a href="https://huggingface.co/mistralai/NemoChonk-Nano-95B-A7B-Preview">Mistral</a></sub></th><td><b>Facts</b> found in 128,000 tokens, of 200, in two passes</td><td align="right">176 and 176</td><td align="right">178 and 172</td><td align="right">175 and 174</td><td align="right">same</td></tr>
<tr><td><b>Same next word</b> as Strata, reading up to 20,000 tokens</td><td align="right">97.3 % *</td><td align="right">97.4 %</td><td align="right">97.4 %</td><td align="right">same</td></tr>
<tr><td><b>Same next word</b> as Strata, reading 120,000 tokens</td><td align="right">97.7 % *</td><td align="right">97.7 %</td><td align="right">97.7 %</td><td align="right">same</td></tr>
<tr><td><b>Same next word</b> as Strata, writing</td><td align="right">–</td><td align="right">97.8 %</td><td align="right">97.6 %</td><td align="right">same</td></tr>
<tr><td>A picture, a tool, a conversation that goes on, two files rewritten</td><td align="right">all right</td><td align="right">all right</td><td align="right">all right</td><td align="right"></td></tr>
<tr><td>Answers on a processor with AVX2 and without AVX-512</td><td align="right">yes</td><td align="right"><b>no, it closes</b></td><td align="right">yes</td><td align="right"></td></tr>
<tr><th align="left" rowspan="6">Mistral 5 Nano 95B Heretic<br><sub>uncensored, by <a href="https://huggingface.co/synthetic0x/NemoChonk-Nano-95B-A7B-Heretic">synthetic0x</a></sub></th><td><b>Facts</b> found in 128,000 tokens, of 200, in two passes</td><td align="right">175 and 175</td><td align="right">173 and 167</td><td align="right">168 and 169</td><td align="right">same †</td></tr>
<tr><td><b>Same next word</b> as Strata, reading up to 20,000 tokens</td><td align="right">97.5 % *</td><td align="right">97.5 %</td><td align="right">97.5 %</td><td align="right">same</td></tr>
<tr><td><b>Same next word</b> as Strata, reading 120,000 tokens</td><td align="right">97.5 % *</td><td align="right">98.1 %</td><td align="right">98.1 %</td><td align="right">same</td></tr>
<tr><td><b>Same next word</b> as Strata, writing</td><td align="right">–</td><td align="right">97.1 %</td><td align="right">97.5 %</td><td align="right">same</td></tr>
<tr><td>A picture, a tool, a conversation that goes on, two files rewritten</td><td align="right">all right</td><td align="right">all right</td><td align="right">all right</td><td align="right"></td></tr>
<tr><td>Answers on a processor with AVX2 and without AVX-512</td><td align="right">yes</td><td align="right"><b>no, it closes</b></td><td align="right">yes</td><td align="right"></td></tr>
</table>

\* Strata against itself, reading in blocks of another size: what rounding alone changes.

† In those two passes Kondor found fewer, and the test said "worse". But Strata repeats its two passes exactly, so they count as one, and the 200 answers come in one text, where one slip changes several. With the same text read in blocks of other sizes, too, there is no difference:

| Heretic, facts of 200 | Normal blocks | 1,536 tokens | 1,024 tokens | Average |
|---|---:|---:|---:|---:|
| Strata 0.2.47 | 175 | 170 | 172 | **86.2 %** |
| Kondor 1.1.0 | 168 and 169 | 173 | 175 | **86.1 %** |

## 3. How does it do in public exams?

Right answers in very hard public tests, with few questions of each (in KINA, the best model in the world gets 53 %). **They do not say which engine is better:** with so few, luck decides more than the engine. Kondor 1.0.0 does worse than Strata with the official model and better with Heretic; in total, 39 of 122 against 37. Kondor 1.1.0 has only taken four exams, with the official model: 18 of 61, like 1.0.0, against 22 with Strata.

<table>
<tr><th align="left">Model</th><th align="left">Exam</th><th align="left">What it asks</th><th align="right">Strata 0.2.47</th><th align="right">Kondor 1.0.0</th><th align="right">Kondor 1.1.0</th></tr>
<tr><th align="left" rowspan="6">Mistral 5 Nano 95B<br><sub>official, by <a href="https://huggingface.co/mistralai/NemoChonk-Nano-95B-A7B-Preview">Mistral</a></sub></th><td><b>ArXivMath</b></td><td>Mathematics from new papers</td><td align="right">2 of 6</td><td align="right">3 of 6</td><td align="right">2 of 6</td></tr>
<tr><td><b>BFCL v4</b></td><td>Using tools in long conversations</td><td align="right">9 of 20</td><td align="right">6 of 20</td><td align="right">9 of 20</td></tr>
<tr><td><b>KINA</b></td><td>Expert knowledge of 261 subjects</td><td align="right">8 of 15</td><td align="right">5 of 15</td><td align="right">4 of 15</td></tr>
<tr><td><b>MultiNRC</b></td><td>Reasoning in Spanish</td><td align="right">3 of 20</td><td align="right">4 of 20</td><td align="right">3 of 20</td></tr>
<tr><td><b>Total</b>, without MRCR</td><td></td><td align="right"><b>22 of 61</b></td><td align="right"><b>18 of 61</b></td><td align="right"><b>18 of 61</b></td></tr>
<tr><td><b>MRCR</b></td><td>Memory in long texts, average mark of 6 questions</td><td align="right">66 %</td><td align="right">50 %</td><td align="right">–</td></tr>
<tr><th align="left" rowspan="6">Mistral 5 Nano 95B Heretic<br><sub>uncensored, by <a href="https://huggingface.co/synthetic0x/NemoChonk-Nano-95B-A7B-Heretic">synthetic0x</a></sub></th><td><b>ArXivMath</b></td><td>Mathematics from new papers</td><td align="right">2 of 6</td><td align="right">3 of 6</td><td align="right">–</td></tr>
<tr><td><b>BFCL v4</b></td><td>Using tools in long conversations</td><td align="right">9 of 20</td><td align="right">10 of 20</td><td align="right">–</td></tr>
<tr><td><b>KINA</b></td><td>Expert knowledge of 261 subjects</td><td align="right">0 of 15</td><td align="right">3 of 15</td><td align="right">–</td></tr>
<tr><td><b>MultiNRC</b></td><td>Reasoning in Spanish</td><td align="right">4 of 20</td><td align="right">4 of 20</td><td align="right">–</td></tr>
<tr><td><b>Total</b>, without MRCR</td><td></td><td align="right"><b>15 of 61</b></td><td align="right"><b>21 of 61</b></td><td align="right">–</td></tr>
<tr><td><b>MRCR</b></td><td>Memory in long texts, average mark of 6 questions</td><td align="right">83 %</td><td align="right">67 %</td><td align="right">–</td></tr>
</table>

31 December 2026, with [EvalScope](https://github.com/modelscope/evalscope) 1.16.0, high reasoning effort, temperature 1 and `min_p` 0.005. –: Kondor 1.1.0 has not taken it yet.

## Earlier versions

<details>
<summary><b>Kondor 1.0.0 against Strata 0.2.47, 30 December 2026</b></summary>

<br>

With other texts and requests, so these numbers cannot be compared with those above.

| | Official:<br>Strata 0.2.47 | Official:<br>Kondor 1.0.0 | Heretic:<br>Strata 0.2.47 | Heretic:<br>Kondor 1.0.0 |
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

- Average of two runs each, alternated. Heretic ran with an earlier build of the same day.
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
