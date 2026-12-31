<img src="kondor/banner.svg" alt="Kondor" width="100%">

**Kondor runs huge models on normal PCs.** It is an unofficial fork of [Strata](https://github.com/Niko1221/Strata), tuned to the limit for one kind of PC: a 24 GB graphics card and 32 GB of RAM. It follows the best models of the moment for that PC. Today that is Mistral 5 Nano, with 95B parameters.

> **Thank you, [Niko1221](https://github.com/Niko1221).** Strata made this possible, and Kondor stands on it. If Kondor is useful to you, [support Strata](https://github.com/sponsors/Niko1221).

## Models

The models tuned so far. More will come as better ones appear for this kind of PC.

<details>
<summary><img src="../docs/media/models/mistral.svg" width="22" alt="" align="middle"> &nbsp;<b>Mistral 5 Nano 95B</b> (NemoChonk-Nano-95B-A7B)</summary>

| | |
|---|---|
| **File** | [ISTA-DASLab GSQ-RCO `IQ3_XXS`](https://huggingface.co/ISTA-DASLab/NemoChonk-Nano-95B-A7B-Preview-GSQ-RCO-GGUF), 3.00 bpw, 34.5 GiB. In its authors' tests it keeps 99.8 % of the original model |
| **Companions** | DMTP-5 drafter (1.0 GiB) and picture reader (1.6 GiB), from [Strata](https://huggingface.co/strata-engine/NemoChonk-Nano-95B-A7B-Preview-Strata) |
| **PC** | 24 GB card, 32 GB of RAM, NVMe SSD, Windows. Tested on an RTX 3090 |
| **On the card** | 15.4 GiB of experts, 2.4 GiB of the rest of the model, the drafter and the conversation. 1.8 GiB stays free |
| **In RAM** | 13 GiB of experts. The last 8 % of them stay on the SSD |
| **Context** | 458,752 tokens in `q8_0`, up to 2.7 GiB of video memory |

Kondor downloads the three files by itself and uses the settings of the benchmarks below. [What each setting does](kondor/BUILD.md#settings).

</details>

## Why Kondor

The Andean condor is one of the heaviest birds that fly, and it flaps its wings for about 1 % of the flight. That is the idea: **a huge model, on a normal PC, wasting nothing.**

**Kondor does not pick models at random.** It takes the best one that runs on this kind of PC and squeezes everything out of it. When a better one comes out, Kondor moves on to it, and the earlier ones are no longer tuned.

Strata is for everyone: many models, many cards, every system. Kondor does not replace it: what works here is offered there, and [some](https://github.com/Niko1221/Strata/pull/12228) [of it](https://github.com/Niko1221/Strata/pull/12249) already ships with it. **For any other model or card, use [Strata](https://github.com/Niko1221/Strata).**

## Benchmarks

**Kondor 1.0.0 and 1.1.0 against Strata 0.2.47, 31 December 2026.** Strata moves fast, so each version of Kondor is measured again against the Strata of its day, always with [the same tests](kondor/tests/README.md). [All versions and models](kondor/BENCHMARKS.md).

<table>
<tr><th align="left">Model</th><th align="left">Test</th><th align="right">Strata 0.2.47</th><th align="right">Kondor 1.0.0</th><th align="right">Kondor 1.1.0</th><th align="right">1.1.0 against Strata</th></tr>
<tr><th align="left" rowspan="13">Mistral 5 Nano 95B<br><sub>official, by <a href="https://huggingface.co/mistralai/NemoChonk-Nano-95B-A7B-Preview">Mistral</a></sub></th><td><b>Read</b> 128,000 tokens</td><td align="right">2,371 tok/s</td><td align="right">4,950 tok/s</td><td align="right"><b>4,922 tok/s</b></td><td align="right">2.1×</td></tr>
<tr><td><b>Write</b></td><td align="right">77 tok/s</td><td align="right">179 tok/s</td><td align="right"><b>194 tok/s</b></td><td align="right">2.5×</td></tr>
<tr><td><b>Write</b>, temperature 1</td><td align="right">79 tok/s</td><td align="right">183 tok/s</td><td align="right"><b>198 tok/s</b></td><td align="right">2.5×</td></tr>
<tr><td><b>Write</b> after 128,000 tokens</td><td align="right">69 tok/s</td><td align="right">176 tok/s</td><td align="right"><b>180 tok/s</b></td><td align="right">2.6×</td></tr>
<tr><td><b>Rewrite</b> two files with one change</td><td align="right">141 tok/s</td><td align="right">746 tok/s</td><td align="right"><b>756 tok/s</b></td><td align="right">5.4×</td></tr>
<tr><td><b>Energy</b> to write 1,000 tokens</td><td align="right">3,703 J</td><td align="right">1,916 J</td><td align="right"><b>1,804 J</b></td><td align="right">51 % less</td></tr>
<tr><td><b>Quality:</b> facts found in 128,000 tokens</td><td align="right">88.0 %</td><td align="right">87.5 %</td><td align="right"><b>87.3 %</b></td><td align="right">same</td></tr>
<tr><td><b>Quality:</b> same next word as Strata</td><td align="right">97.3 % *</td><td align="right">97.4 %</td><td align="right"><b>97.4 %</b></td><td align="right">same</td></tr>
<tr><td><b>Exam:</b> ArXivMath, mathematics from new papers</td><td align="right">2 of 6</td><td align="right">3 of 6</td><td align="right"><b>2 of 6</b></td><td align="right" rowspan="5">too few questions<br>to tell</td></tr>
<tr><td><b>Exam:</b> BFCL v4, using tools in long conversations</td><td align="right">9 of 20</td><td align="right">6 of 20</td><td align="right"><b>9 of 20</b></td></tr>
<tr><td><b>Exam:</b> KINA, expert knowledge of 261 subjects</td><td align="right">8 of 15</td><td align="right">5 of 15</td><td align="right"><b>4 of 15</b></td></tr>
<tr><td><b>Exam:</b> MultiNRC, reasoning in Spanish</td><td align="right">3 of 20</td><td align="right">4 of 20</td><td align="right"><b>3 of 20</b></td></tr>
<tr><td><b>Exam:</b> MRCR, memory in long texts, average mark</td><td align="right">66 %</td><td align="right">50 %</td><td align="right">–</td></tr>
<tr><th align="left" rowspan="13">Mistral 5 Nano 95B Heretic<br><sub>uncensored, by <a href="https://huggingface.co/synthetic0x/NemoChonk-Nano-95B-A7B-Heretic">synthetic0x</a></sub></th><td><b>Read</b> 128,000 tokens</td><td align="right">2,366 tok/s</td><td align="right">4,965 tok/s</td><td align="right"><b>4,955 tok/s</b></td><td align="right">2.1×</td></tr>
<tr><td><b>Write</b></td><td align="right">73 tok/s</td><td align="right">167 tok/s</td><td align="right"><b>185 tok/s</b></td><td align="right">2.6×</td></tr>
<tr><td><b>Write</b>, temperature 1</td><td align="right">75 tok/s</td><td align="right">169 tok/s</td><td align="right"><b>193 tok/s</b></td><td align="right">2.6×</td></tr>
<tr><td><b>Write</b> after 128,000 tokens</td><td align="right">68 tok/s</td><td align="right">176 tok/s</td><td align="right"><b>172 tok/s</b></td><td align="right">2.5×</td></tr>
<tr><td><b>Rewrite</b> two files with one change</td><td align="right">135 tok/s</td><td align="right">736 tok/s</td><td align="right"><b>739 tok/s</b></td><td align="right">5.5×</td></tr>
<tr><td><b>Energy</b> to write 1,000 tokens</td><td align="right">3,873 J</td><td align="right">1,996 J</td><td align="right"><b>1,885 J</b></td><td align="right">51 % less</td></tr>
<tr><td><b>Quality:</b> facts found in 128,000 tokens</td><td align="right">87.5 %</td><td align="right">85.0 %</td><td align="right"><b>84.3 %</b></td><td align="right">same †</td></tr>
<tr><td><b>Quality:</b> same next word as Strata</td><td align="right">97.5 % *</td><td align="right">97.5 %</td><td align="right"><b>97.5 %</b></td><td align="right">same</td></tr>
<tr><td><b>Exam:</b> ArXivMath, mathematics from new papers</td><td align="right">2 of 6</td><td align="right">3 of 6</td><td align="right">–</td><td align="right" rowspan="5">too few questions<br>to tell</td></tr>
<tr><td><b>Exam:</b> BFCL v4, using tools in long conversations</td><td align="right">9 of 20</td><td align="right">10 of 20</td><td align="right">–</td></tr>
<tr><td><b>Exam:</b> KINA, expert knowledge of 261 subjects</td><td align="right">0 of 15</td><td align="right">3 of 15</td><td align="right">–</td></tr>
<tr><td><b>Exam:</b> MultiNRC, reasoning in Spanish</td><td align="right">4 of 20</td><td align="right">4 of 20</td><td align="right">–</td></tr>
<tr><td><b>Exam:</b> MRCR, memory in long texts, average mark</td><td align="right">83 %</td><td align="right">67 %</td><td align="right">–</td></tr>
</table>

<sub>\* Strata against itself, reading in blocks of another size: what rounding alone changes.<br>
† The two passes gave 175 and 175 of 200 with Strata, and 168 and 169 with Kondor 1.1.0. Reading in blocks of three sizes there is no difference: 86.2 % and 86.1 %. <a href="kondor/BENCHMARKS.md#2-does-it-answer-the-same">Why</a>.<br>
<b>Exams:</b> right answers in very hard public tests. With so few questions, luck decides more than the engine: without MRCR, 39 of 122 with Kondor 1.0.0 and 37 with Strata. Kondor 1.1.0 has only taken four, with the official model: 18 of 61, like 1.0.0, against 22 with Strata.<br>
<b>Files:</b> <a href="https://huggingface.co/ISTA-DASLab/NemoChonk-Nano-95B-A7B-Preview-GSQ-RCO-GGUF">GSQ-RCO <code>IQ3_XXS</code></a> of ISTA-DASLab, 37 GB. <a href="kondor/BENCHMARKS.md#the-models">What Heretic is and where its file comes from</a>.<br>
<b>PC:</b> RTX 3090 at 350 W, Ryzen 9 9950X3D, 32 GB of RAM, Windows 11. Average of two passes. Strata ran with less RAM for experts (11.5 GB, not 13), to fit in this PC. This is one PC: yours will differ.</sub>

## Problems it solves

<table>
<tr><th></th><th align="left">The problem</th><th align="left">What Kondor does</th><th align="right">Before → after</th><th align="left">By</th><th align="left">Since</th></tr>
<tr><th align="left" rowspan="3">Agents and long conversations</th><td>Going from one agent to another read the whole conversation again</td><td>Keeps conversations on the SSD, also after closing</td><td align="right">150 → <b>5 s</b> with 260,000 tokens</td><td>ji-tz, beforetheflood, erkineren, TobbyTravel</td><td>1.0.0</td></tr>
<tr><td>Every new agent read the same instructions</td><td>They share the common start</td><td align="right">read <b>once</b></td><td>doplerer</td><td>1.0.0</td></tr>
<tr><td>Stopping a long reading lost all of it</td><td>What was read is kept</td><td align="right">goes on from there</td><td>doplerer</td><td>1.0.0</td></tr>
<tr><th align="left" rowspan="3">Reading</th><td>A long prompt was read below what the card can do</td><td>Fast kernels for these model files</td><td align="right">2,899 → <b>4,550–4,950 tok/s</b> with 128,000 tokens</td><td>Makdok, mlg583</td><td>1.0.0</td></tr>
<tr><td>Reading slowed down past 262,144 tokens</td><td>Fast path up to 524,288</td><td align="right">2,110 → <b>3,720 tok/s</b> with 383,000 tokens</td><td>doplerer</td><td>1.0.0</td></tr>
<tr><td>Reading sank when another program used the card</td><td>Keeps a margin of video memory</td><td align="right">3,108 → <b>4,708 tok/s</b></td><td>franktheglock, arianwen27</td><td>1.0.0</td></tr>
<tr><th align="left" rowspan="4">Writing</th><td>Experts computed on the processor converted the same input many times</td><td>Converts it once and shares it, with decoding made for AVX-512 processors</td><td align="right">154 → <b>169 tok/s</b></td><td>Makdok, jfo84, doplerer</td><td>1.1.0</td></tr>
<tr><td>Choosing the word with <code>top_p</code> copied and sorted thousands of candidates</td><td>The card leaves only the best 1,024</td><td align="right">0.8 → <b>0.45 ms</b> per step, same words</td><td>doplerer</td><td>1.1.0</td></tr>
<tr><td>Writing waited for the processor at every step</td><td>One job per step for the card</td><td align="right">132 → <b>166 tok/s</b></td><td>Makdok, mlg583, doplerer</td><td>1.0.0</td></tr>
<tr><td>Giving back a file with small changes wrote it all again, word by word</td><td>Copies up to 256 tokens at once</td><td align="right">1.5 to <b>2.4×</b></td><td>ShualYearot</td><td>1.0.0</td></tr>
<tr><th align="left" rowspan="4">Memory and disk</th><td>Kondor 1.0.0 closed at the first message on processors with AVX2 but neither AVX-512 nor AVX-VNNI (such as Ryzen 3000 and 5000, or Intel Core of the 10th generation and older)</td><td>Waits for each reading before using it</td><td align="right">closed → <b>works</b></td><td>doplerer</td><td>1.1.0</td></tr>
<tr><td>Experts were stored twice, on the card and in RAM</td><td>One copy of each, and the RAM is given back after 5 idle minutes</td><td align="right">19.7 → <b>15.1 GB</b>, 2 GB idle</td><td>Lokza, doplerer</td><td>1.0.0</td></tr>
<tr><td>Windows read the SSD at half speed</td><td>Closes the model file before reading from it</td><td align="right">3.7 → <b>7 GB/s</b></td><td>doplerer</td><td>1.0.0</td></tr>
<tr><td>Changing between two versions of a model, such as the official one and Heretic (uncensored), loaded everything again</td><td>Loads only the parts that differ</td><td align="right">18 → <b>1 s</b></td><td>doplerer</td><td>1.0.0</td></tr>
<tr><th align="left" rowspan="2">Pictures</th><td>The processor took half a minute to read a picture</td><td>The card reads it, with space lent by the experts</td><td align="right">29.6 → <b>4.7 s</b></td><td>Niko1221, doplerer</td><td>1.0.0</td></tr>
<tr><td>A long prompt with a picture lost the fast reading</td><td>It is used there too</td><td align="right">38.5 → <b>29.9 s</b> to the first word, 128,000 tokens</td><td>ibbobud</td><td>1.0.0</td></tr>
<tr><th align="left" rowspan="3">Already in Strata</th><td>Loading the model read its experts one after another</td><td>Reads them ahead, several at a time</td><td align="right">13.9 → <b>11.0 s</b></td><td>doplerer</td><td>Strata <a href="https://github.com/Niko1221/Strata/pull/12228">0.2.47</a></td></tr>
<tr><td>Experts on the processor waited for the RAM</td><td>Asks for the next rows in advance</td><td align="right">4 to <b>25 %</b> less time</td><td>doplerer</td><td>Strata <a href="https://github.com/Niko1221/Strata/pull/12249">0.2.47</a></td></tr>
<tr><td>A few answers could contain unnamed tokens</td><td>They are never written</td><td align="right">none</td><td>TsarSecurity</td><td>Strata <a href="https://github.com/Niko1221/Strata/pull/12029">0.2.47</a></td></tr>
</table>

<sub>With Mistral 5 Nano. Each one measured on the same PC when it was added, against the version just before it, so they do not add up. The same list, on its own page: [PROBLEMS.md](kondor/PROBLEMS.md).</sub>

## What it adds to Strata, and who made it

| Improvement | By | Commit | In Strata | In Kondor since |
|---|---|---|---|---|
| Fast kernels for these model files | [Makdok](https://github.com/Makdok/antchonk), brought to Strata by mlg583 | [`353f36c`](https://github.com/mlg583/Strata/commit/353f36c32) | no | 1.0.0 |
| Writing in one job per step | Makdok, brought to Strata by mlg583 | [`eb70c4c`](https://github.com/mlg583/Strata/commit/eb70c4c92) | [proposed](https://github.com/Niko1221/Strata/issues/12544) | 1.0.0 |
| The same, with the compact `q8_0` memory | doplerer | [`a532b0e`](https://github.com/doplerer/kondor/commit/a532b0e9f) | [after the previous one](https://github.com/Niko1221/Strata/issues/12544) | 1.0.0 |
| Input converted once for the experts on the processor, and how the work is shared | [Makdok](https://github.com/Makdok/antchonk) | [`f9c0b11`](https://github.com/doplerer/kondor/commit/f9c0b11e2) | [after the previous ones](https://github.com/Niko1221/Strata/issues/12544) | 1.1.0 |
| Decoding IQ3 without tables on AVX-512 processors | the idea, jfo84; for these model files, doplerer | [`f9c0b11`](https://github.com/doplerer/kondor/commit/f9c0b11e2) | jfo84's, for another model: [12634](https://github.com/Niko1221/Strata/pull/12634), open | 1.1.0 |
| Choosing the word on the card with `top_p` too | doplerer | [`8c0f88c`](https://github.com/doplerer/kondor/commit/8c0f88c21) | no | 1.1.0 |
| One copy of each expert: the idea | Lokza | [`bf05f9f`](https://github.com/Niko1221/Strata/commit/bf05f9fb1) | [10871](https://github.com/Niko1221/Strata/pull/10871), open | 1.0.0 |
| One copy of each expert: this version, with idle release | doplerer, with Lokza | [`7b92d22`](https://github.com/doplerer/kondor/commit/7b92d22e6) | [offered](https://github.com/Niko1221/Strata/pull/10871) | 1.0.0 |
| Conversations on the SSD | ji-tz, beforetheflood, erkineren, TobbyTravel | [`d7e64cd`](https://github.com/Niko1221/Strata/commit/d7e64cd70) [`2df70e0`](https://github.com/Niko1221/Strata/commit/2df70e0af) [`8eac79e`](https://github.com/Niko1221/Strata/commit/8eac79e60) [`eed0232`](https://github.com/Niko1221/Strata/commit/eed02329c) | [11616](https://github.com/Niko1221/Strata/pull/11616), open | 1.0.0 |
| Common start shared between agents | doplerer | [`d501781`](https://github.com/doplerer/kondor/commit/d50178180) | no | 1.0.0 |
| Whole-row attention when reading | brandostrong | [`594dceb`](https://github.com/Niko1221/Strata/commit/594dceb54) | [11038](https://github.com/Niko1221/Strata/pull/11038), open | 1.0.0 |
| Fast reading up to 524,288 tokens | doplerer | [`a4e3656`](https://github.com/doplerer/kondor/commit/a4e365661) | [in antchonk 0.3.1](https://github.com/Makdok/antchonk/pull/10) | 1.0.0 |
| Copying up to 256 tokens at once | ShualYearot | [`a38f48f`](https://github.com/Niko1221/Strata/commit/a38f48f25) | [11637](https://github.com/Niko1221/Strata/pull/11637), open | 1.0.0 |
| Faster solve when reading | ShualYearot | [`722d52d`](https://github.com/Niko1221/Strata/commit/722d52d2f) | [since 0.2.47](https://github.com/Niko1221/Strata/pull/11598) | 1.0.0 |
| Margin of video memory on Windows | franktheglock, arianwen27 | [`3cf6cf3`](https://github.com/Niko1221/Strata/commit/3cf6cf36e) [`70e8ea2`](https://github.com/Niko1221/Strata/commit/70e8ea2bc) | [12148](https://github.com/Niko1221/Strata/pull/12148), open | 1.0.0 |
| Strata's picture reader on the card, made safe with one copy of each expert | doplerer | [`fcd7325`](https://github.com/doplerer/kondor/commit/fcd73252c) | goes with the exchange | 1.0.0 |
| Fast reading of prompts with pictures | ibbobud | [`ab830e7`](https://github.com/Niko1221/Strata/commit/ab830e7f4) | [11861](https://github.com/Niko1221/Strata/pull/11861), open | 1.0.0 |
| Full SSD speed on Windows | doplerer | [`adcdd33`](https://github.com/doplerer/kondor/commit/adcdd3388) [`fff0921`](https://github.com/doplerer/kondor/commit/fff092192) | [explained](https://github.com/Niko1221/Strata/pull/10871) | 1.0.0 |
| Larger vocabulary and steadier timing for drafts | Alon-W | [`6d3b868`](https://github.com/Niko1221/Strata/commit/6d3b86897) [`f699cd2`](https://github.com/Niko1221/Strata/commit/f699cd20d) | [11699](https://github.com/Niko1221/Strata/pull/11699), open; timing [since 0.2.47](https://github.com/Niko1221/Strata/pull/11696) | 1.0.0 |
| Skipping empty lanes | SvenMeyer | [`0fef61c`](https://github.com/Niko1221/Strata/commit/0fef61c1b) | [11442](https://github.com/Niko1221/Strata/pull/11442), open | 1.0.0 |
| Never writing unnamed tokens | TsarSecurity | [`08dc6bf`](https://github.com/Niko1221/Strata/commit/08dc6bf61) | [since 0.2.47](https://github.com/Niko1221/Strata/pull/12029) | 1.0.0 |
| Changing between two versions of a model, such as the official one and Heretic (uncensored), without loading it again | doplerer | [`d501781`](https://github.com/doplerer/kondor/commit/d50178180) | [explained](https://github.com/Niko1221/Strata/issues/7680) | 1.0.0 |
| Reading the experts ahead, several at a time | doplerer | [`d501781`](https://github.com/doplerer/kondor/commit/d50178180) | [since 0.2.47](https://github.com/Niko1221/Strata/pull/12228) | 1.0.0 |
| Next rows in advance for experts on the processor | doplerer | [`fa1ea1c`](https://github.com/doplerer/kondor/commit/fa1ea1cad) | [since 0.2.47](https://github.com/Niko1221/Strata/pull/12249) | 1.0.0 |

<sub>Many of these are open proposals to Strata, and they belong to their authors: discuss them there. The state in Strata is that of 30 December 2026. The same list, on its own page: [CREDITS.md](kondor/CREDITS.md).</sub>

MIT licence, like Strata and antchonk. AI-assisted code. The model files are not included. Not affiliated with Strata, Mistral, ISTA-DASLab or NVIDIA.

## Install

1. **[Download Kondor](https://github.com/doplerer/kondor/releases/latest)** and unzip it.
2. **Double click on `Kondor.bat`.**

That is all. The first time, it downloads the model, 40 GB, or uses the one you already have. Then the chat page opens. Close the window to stop it.

| | |
|---|---|
| **You need** | Windows, an RTX 30 card with 24 GB and NVIDIA driver 580 or newer, 32 GB of RAM and an NVMe SSD |
| **OpenCode** | Kondor offers to add itself the first time |
| **Other apps** | `http://127.0.0.1:8090/v1`, model `mistral-5-nano`, no key. OpenAI and Anthropic formats |
| **Your own model file** | `.\Kondor.bat --model FILE.gguf`, another version of the [same model](#models). It is remembered |
| **Update** | unzip the new version and use it. The model, the settings and the conversations are kept |
| **Remove** | delete its folder and `%LOCALAPPDATA%\Kondor` |

<sub>Python and Strata's server are inside the zip, and nothing is installed in Windows. The program is not signed, so Windows may ask before it runs it. It has only been tried on one PC: [tell how it goes on yours](https://github.com/doplerer/kondor/issues).</sub>
