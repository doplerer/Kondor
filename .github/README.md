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
| **Companions** | [DFlash2 drafter](https://huggingface.co/RedHatAI/NemoChonk-Nano-95B-A7B-Preview-speculator.dflash2) of RedHatAI (0.9 GiB, 0.4 once prepared). From [Strata](https://huggingface.co/strata-engine/NemoChonk-Nano-95B-A7B-Preview-Strata), picture reader (1.6 GiB) and DMTP-5 drafter (1.0 GiB), for the files that cannot use the other one |
| **PC** | 24 GB card, 32 GB of RAM, NVMe SSD, Windows. Tested on an RTX 3090 |
| **On the card** | 16.2 GiB of experts, 2.4 GiB of the rest of the model, the drafter and the conversation. 1.8 GiB stays free |
| **In RAM** | 13 GiB of experts. The last 8 % of them stay on the SSD |
| **Context** | 458,752 tokens in `q8_0`, up to 2.7 GiB of video memory |

Kondor downloads all of them by itself and uses the settings of the benchmarks below. [What each setting does](kondor/BUILD.md#settings).

</details>

## Why Kondor

The Andean condor is one of the heaviest birds that fly, and it flaps its wings for about 1 % of the flight. That is the idea: **a huge model, on a normal PC, wasting nothing.**

**Kondor does not pick models at random.** It takes the best one that runs on this kind of PC and squeezes everything out of it. When a better one comes out, Kondor moves on to it, and the earlier ones are no longer tuned.

Strata is for everyone: many models, many cards, every system. Kondor does not replace it: what works here is offered there, and [some](https://github.com/Niko1221/Strata/pull/12228) [of it](https://github.com/Niko1221/Strata/pull/12249) already ships with it. **For any other model or card, use [Strata](https://github.com/Niko1221/Strata).**

## Benchmarks

**Kondor 1.3.1 and 1.4.0 against Strata 0.2.49, 2 January 2027.** Strata moves fast, so each version of Kondor is measured again against the Strata of its day, always with [the same tests](kondor/tests/README.md). [All versions and models](kondor/BENCHMARKS.md).

<table>
<tr><th align="left">Model</th><th align="left">Test</th><th align="right">Strata 0.2.49</th><th align="right">Kondor 1.3.1</th><th align="right">Kondor 1.4.0</th><th align="right">1.4.0 against Strata</th></tr>
<tr><th align="left" rowspan="9">Mistral 5 Nano 95B<br><sub>official, by <a href="https://huggingface.co/mistralai/NemoChonk-Nano-95B-A7B-Preview">Mistral</a></sub></th><td><b>Read</b> 128,000 tokens</td><td align="right">2,997 tok/s</td><td align="right">4,986 tok/s</td><td align="right"><b>4,963 tok/s</b></td><td align="right">1.7×</td></tr>
<tr><td><b>Write</b></td><td align="right">72 tok/s</td><td align="right">225 tok/s</td><td align="right"><b>232 tok/s</b></td><td align="right">3.2×</td></tr>
<tr><td><b>Write</b>, temperature 1</td><td align="right">73 tok/s</td><td align="right">242 tok/s</td><td align="right"><b>243 tok/s</b></td><td align="right">3.3×</td></tr>
<tr><td><b>Write</b> after 128,000 tokens</td><td align="right">68 tok/s</td><td align="right">212 tok/s</td><td align="right"><b>209 tok/s</b></td><td align="right">3.1×</td></tr>
<tr><td><b>Rewrite</b> two files with one change</td><td align="right">135 tok/s</td><td align="right">799 tok/s</td><td align="right"><b>1,119 tok/s</b></td><td align="right">8.3×</td></tr>
<tr><td><b>Energy</b> to write 1,000 tokens</td><td align="right">3,938 J</td><td align="right">1,571 J</td><td align="right"><b>1,523 J</b></td><td align="right">61 % less</td></tr>
<tr><td><b>Quality:</b> facts known in 128,000 tokens, of 600</td><td align="right">525</td><td align="right">529</td><td align="right"><b>529</b></td><td align="right">same</td></tr>
<tr><td><b>Quality:</b> same next word as Strata</td><td align="right">97.6 % *</td><td align="right">97.1 %</td><td align="right"><b>97.1 %</b></td><td align="right">same</td></tr>
<tr><td><b>Exams:</b> four very hard public ones, right answers</td><td align="right">22 of 61 †</td><td align="right">–</td><td align="right">–</td><td align="right">too few questions<br>to tell</td></tr>
<tr><th align="left" rowspan="9">Mistral 5 Nano 95B Heretic<br><sub>uncensored, by <a href="https://huggingface.co/synthetic0x/NemoChonk-Nano-95B-A7B-Heretic">synthetic0x</a></sub></th><td><b>Read</b> 128,000 tokens</td><td align="right">2,945 tok/s</td><td align="right">5,017 tok/s</td><td align="right"><b>4,985 tok/s</b></td><td align="right">1.7×</td></tr>
<tr><td><b>Write</b></td><td align="right">71 tok/s</td><td align="right">228 tok/s</td><td align="right"><b>230 tok/s</b></td><td align="right">3.2×</td></tr>
<tr><td><b>Write</b>, temperature 1</td><td align="right">71 tok/s</td><td align="right">235 tok/s</td><td align="right"><b>236 tok/s</b></td><td align="right">3.3×</td></tr>
<tr><td><b>Write</b> after 128,000 tokens</td><td align="right">68 tok/s</td><td align="right">210 tok/s</td><td align="right"><b>214 tok/s</b></td><td align="right">3.2×</td></tr>
<tr><td><b>Rewrite</b> two files with one change</td><td align="right">127 tok/s</td><td align="right">792 tok/s</td><td align="right"><b>1,115 tok/s</b></td><td align="right">8.8×</td></tr>
<tr><td><b>Energy</b> to write 1,000 tokens</td><td align="right">3,942 J</td><td align="right">1,556 J</td><td align="right"><b>1,527 J</b></td><td align="right">61 % less</td></tr>
<tr><td><b>Quality:</b> facts known in 128,000 tokens, of 600</td><td align="right">524</td><td align="right">520</td><td align="right"><b>520</b></td><td align="right">same</td></tr>
<tr><td><b>Quality:</b> same next word as Strata</td><td align="right">97.5 % *</td><td align="right">97.5 %</td><td align="right"><b>97.5 %</b></td><td align="right">same</td></tr>
<tr><td><b>Exams:</b> four very hard public ones, right answers</td><td align="right">15 of 61 †</td><td align="right">–</td><td align="right">–</td><td align="right">too few questions<br>to tell</td></tr>
</table>

<sub>\* Strata against itself, reading in blocks of another size: what rounding alone changes.<br>
† Strata 0.2.47. With so few questions, luck decides more than the engine, so these versions have not taken them. Earlier ones did: 18 of 61 with the official model (Kondor 1.1.0) and 21 of 61 with Heretic (Kondor 1.0.0). <a href="kondor/BENCHMARKS.md#3-how-does-it-do-in-public-exams">Each exam</a>.<br>
<b>Facts:</b> the test is new, and steadier. In the old one Strata found a few more with the official model: <a href="kondor/BENCHMARKS.md#2-does-it-answer-the-same">both are here</a>.<br>
<b>Files:</b> <a href="https://huggingface.co/ISTA-DASLab/NemoChonk-Nano-95B-A7B-Preview-GSQ-RCO-GGUF">GSQ-RCO <code>IQ3_XXS</code></a> of ISTA-DASLab, 37 GB. <a href="kondor/BENCHMARKS.md#the-models">What Heretic is and where its file comes from</a>.<br>
<b>PC:</b> RTX 3090 at 350 W, Ryzen 9 9950X3D, 32 GB of RAM, Windows 11. Average of two passes. Strata ran with less RAM for experts (11.5 GB, not 13), to fit in this PC. This is one PC: yours will differ.</sub>

## Problems it solves

<table>
<tr><th></th><th align="left">The problem</th><th align="left">What Kondor does</th><th align="right">Before → after</th><th align="left">By</th><th align="left">Since</th></tr>
<tr><th align="left" rowspan="3">Agents and long conversations</th><td>Going from one agent to another read the whole conversation again</td><td>Keeps conversations on the SSD, also after closing</td><td align="right">150 → <b>5 s</b> with 260,000 tokens</td><td>ji-tz, beforetheflood, erkineren, TobbyTravel</td><td>1.0.0</td></tr>
<tr><td>Every new agent read the same instructions</td><td>They share the common start</td><td align="right">read <b>once</b></td><td>doplerer</td><td>1.0.0</td></tr>
<tr><td>Stopping a long reading lost all of it</td><td>What was read is kept</td><td align="right">goes on from there</td><td>doplerer</td><td>1.0.0</td></tr>
<tr><th align="left" rowspan="3">Reading</th><td>With a new message of 130 to 2,048 tokens, such as a file or the output of a command, the answer waited for experts to reach the card</td><td>The processor computes part of them meanwhile. It also helps when a file is rewritten, which goes in steps of up to 256 tokens</td><td align="right">first word, 1,000 tokens: 447 → <b>327 ms</b><br>rewriting: 799 → <b>1,119 tok/s</b></td><td>Strata (the sharing), doplerer</td><td>1.4.0</td></tr>
<tr><td>A long prompt was read below what the card can do</td><td>Fast kernels for these model files</td><td align="right">2,899 → <b>4,550–4,950 tok/s</b> with 128,000 tokens</td><td>Makdok, mlg583</td><td>1.0.0</td></tr>
<tr><td>Reading slowed down past 262,144 tokens</td><td>Fast path up to 524,288</td><td align="right">2,110 → <b>3,720 tok/s</b> with 383,000 tokens</td><td>doplerer</td><td>1.0.0</td></tr>
<tr><th align="left" rowspan="10">Writing</th><td>Each word of the DFlash2 drafts was chosen by computing the whole vocabulary</td><td>One bit per weight leaves the best 512 words, and only those are computed</td><td align="right">0.76 → <b>0.28 ms</b> per step, about 2 % faster writing</td><td>Straull (the idea), doplerer</td><td>1.4.0</td></tr>
<tr><td>The drafts guessed few words, so each step wrote about two</td><td>A better drafter, DFlash2, which needs half the memory of the earlier one. Kondor downloads it and prepares it</td><td align="right">196 → <b>238 tok/s</b>, 2.0 → 2.9 words per step</td><td>RedHatAI (the drafter), Z Lab (the method), doplerer</td><td>1.3.0</td></tr>
<tr><td>The chosen word waited behind the experts that were on their way to the card</td><td>The card writes it to RAM directly</td><td align="right">0.78 → <b>0.20 ms</b> per step</td><td>doplerer</td><td>1.3.0</td></tr>
<tr><td>Steps of 5 to 8 words did not fit in the fast path</td><td>They do</td><td align="right">checking 8 words, 28 → <b>14 ms</b></td><td>Makdok (the path), doplerer</td><td>1.3.0</td></tr>
<tr><td>Processors with AVX-VNNI and without AVX-512, such as Intel Core of the 12th to 14th generations, did not use the faster expert kernels of 1.1.0</td><td>They use them too</td><td align="right">a tie, simulated here: 176 → 178 tok/s. Not tried on one of them</td><td>Makdok, doplerer</td><td>1.2.1</td></tr>
<tr><td>Since 1.1.0, choosing the word without <code>top_p</code> looked at more candidates than it needed</td><td>The long list is only for <code>top_p</code></td><td align="right">up to <b>0.02 ms</b> less per step, same words</td><td>doplerer</td><td>1.2.0</td></tr>
<tr><td>Experts computed on the processor converted the same input many times</td><td>Converts it once and shares it, with decoding made for AVX-512 processors</td><td align="right">154 → <b>169 tok/s</b></td><td>Makdok, jfo84, doplerer</td><td>1.1.0</td></tr>
<tr><td>Choosing the word with <code>top_p</code> copied and sorted thousands of candidates</td><td>The card leaves only the best 1,024</td><td align="right">0.8 → <b>0.45 ms</b> per step, same words</td><td>doplerer</td><td>1.1.0</td></tr>
<tr><td>Writing waited for the processor at every step</td><td>One job per step for the card</td><td align="right">132 → <b>166 tok/s</b></td><td>Makdok, mlg583, doplerer</td><td>1.0.0</td></tr>
<tr><td>Giving back a file with small changes wrote it all again, word by word</td><td>Copies up to 256 tokens at once</td><td align="right">1.5 to <b>2.4×</b></td><td>ShualYearot</td><td>1.0.0</td></tr>
<tr><th align="left" rowspan="6">Memory and disk</th><td>With 32 GB of RAM and a small page file, the usual one of Windows, the engine kept few experts in RAM without saying so</td><td>Counts what Windows can still make that file grow. If it is not enough, <code>Kondor.bat</code> says so before loading, and how to fix it</td><td align="right">87 → <b>188 tok/s</b>, simulated here</td><td>gfx1245 (the idea), doplerer</td><td>1.4.0</td></tr>
<tr><td>Since 1.2.0, a long chat that went back to an earlier point filled the card more than it should</td><td>The experts get back only the memory that the chat does not need</td><td align="right">23.8 → <b>23.0 GB</b> used, going back from 160,000 tokens to 130,000. Until the chat grows again, it writes about 6 % slower: 166 → 156 tok/s</td><td>reported by VladFlorinIlie; doplerer</td><td>1.2.1</td></tr>
<tr><td>Kondor 1.0.0 closed at the first message on processors with AVX2 but neither AVX-512 nor AVX-VNNI (such as Ryzen 3000 and 5000, or Intel Core of the 10th generation and older)</td><td>Waits for each reading before using it</td><td align="right">closed → <b>works</b></td><td>doplerer</td><td>1.1.0</td></tr>
<tr><td>Experts were stored twice, on the card and in RAM</td><td>One copy of each, and the RAM is given back after 5 idle minutes</td><td align="right">19.7 → <b>15.1 GB</b>, 2 GB idle</td><td>Lokza, doplerer</td><td>1.0.0</td></tr>
<tr><td>Windows read the SSD at half speed</td><td>Closes the model file before reading from it</td><td align="right">3.7 → <b>7 GB/s</b></td><td>doplerer</td><td>1.0.0</td></tr>
<tr><td>Changing between two versions of a model, such as the official one and Heretic (uncensored), loaded everything again</td><td>Loads only the parts that differ</td><td align="right">18 → <b>1 s</b></td><td>doplerer</td><td>1.0.0</td></tr>
<tr><th align="left" rowspan="2">Pictures</th><td>Without thinking, each new message in a chat with pictures read its last part again, up to 4,096 tokens</td><td>Goes on from the end of the last message</td><td align="right">0.47 → <b>0.22 s</b> for a short answer, 25,000 tokens</td><td>Burntgogi, doplerer</td><td>1.4.0</td></tr>
<tr><td>The processor took half a minute to read a picture</td><td>The card reads it, with space lent by the experts</td><td align="right">29.6 → <b>4.7 s</b></td><td>Niko1221, doplerer</td><td>1.0.0</td></tr>
<tr><th align="left" rowspan="5">Already in Strata</th><td>Reading sank when another program used the card</td><td>Keeps a margin of video memory</td><td align="right">3,108 → <b>4,708 tok/s</b></td><td>franktheglock, arianwen27</td><td>Strata <a href="https://github.com/Niko1221/Strata/pull/12148">0.2.48</a></td></tr>
<tr><td>A long prompt with a picture lost the fast reading</td><td>It is used there too</td><td align="right">38.5 → <b>29.9 s</b> to the first word, 128,000 tokens</td><td>ibbobud</td><td>Strata <a href="https://github.com/Niko1221/Strata/pull/11861">0.2.48</a></td></tr>
<tr><td>Loading the model read its experts one after another</td><td>Reads them ahead, several at a time</td><td align="right">13.9 → <b>11.0 s</b></td><td>doplerer</td><td>Strata <a href="https://github.com/Niko1221/Strata/pull/12228">0.2.47</a></td></tr>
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
| Messages of 130 to 2,048 tokens: processor and card share the missing experts | the sharing, Strata, for up to 256 tokens (asked for by [wronglebowsk](https://github.com/Niko1221/Strata/issues/12645)); for longer messages, doplerer. Also seen in the [fork of Radomir Mladenovic](https://github.com/radomirml/Strata) | [`a8acca5`](https://github.com/doplerer/kondor/commit/a8acca532) | up to 256 tokens; longer ones, [proposed](https://github.com/Niko1221/Strata/pull/13218) | 1.4.0 |
| The page file of Windows, counted with what it can grow | suggested by [gfx1245](https://github.com/Niko1221/Strata/issues/13201); doplerer, with Strata's own function | [`7a687fa`](https://github.com/doplerer/kondor/commit/7a687fa06) | [proposed](https://github.com/Niko1221/Strata/pull/13406) | 1.4.0 |
| A chat with pictures goes on where it was | [Burntgogi](https://github.com/Niko1221/Strata/pull/13076); the part for one conversation at a time, brought here by doplerer | [`244ebaa`](https://github.com/doplerer/kondor/commit/244ebaa06) | [proposed](https://github.com/Niko1221/Strata/pull/13076) | 1.4.0 |
| DFlash2 drafts: the drafter | [RedHatAI](https://huggingface.co/RedHatAI/NemoChonk-Nano-95B-A7B-Preview-speculator.dflash2), with the method of Z Lab | – | – | 1.3.0 |
| DFlash2 drafts in this engine, with Strata's own DFlash2 reader | doplerer. First proposed for Strata by [oberdfr](https://github.com/Niko1221/Strata/issues/10664); for AMD, Yxmura | [`7b8cca2`](https://github.com/doplerer/kondor/commit/7b8cca25c) [`c3f410a`](https://github.com/doplerer/kondor/commit/c3f410adb) | for AMD: [12891](https://github.com/Niko1221/Strata/pull/12891), open | 1.3.0 |
| A cheaper output head for those drafts, ranked with one bit per weight | idea of the 1-bit ranking, Straull ([ChonkStream](https://github.com/Straull/ChonkStream)); doplerer | [`ff9d1a3`](https://github.com/doplerer/kondor/commit/ff9d1a344) [`c653cfc`](https://github.com/doplerer/kondor/commit/c653cfc08) | no | 1.4.0 |
| The chosen word does not wait for the experts | doplerer | [`8ac2381`](https://github.com/doplerer/kondor/commit/8ac2381ce) | goes with writing in one job per step | 1.3.0 |
| Steps of 5 to 8 words in the fast path | doplerer, on that of Makdok | [`c0ce8b3`](https://github.com/doplerer/kondor/commit/c0ce8b3ab) | goes with writing in one job per step | 1.3.0 |
| The same, on processors with AVX-VNNI and without AVX-512 | doplerer | [`73c1a1e`](https://github.com/doplerer/kondor/commit/73c1a1e46) | goes with the previous one | 1.2.1 |
| Decoding IQ3 without tables on AVX-512 processors | the idea, jfo84; for these model files, doplerer | [`f9c0b11`](https://github.com/doplerer/kondor/commit/f9c0b11e2) | jfo84's, for another model: [12634](https://github.com/Niko1221/Strata/pull/12634), open | 1.1.0 |
| Choosing the word on the card with `top_p` too | doplerer | [`8c0f88c`](https://github.com/doplerer/kondor/commit/8c0f88c21) | [since 0.2.49](https://github.com/Niko1221/Strata/pull/12773) | 1.1.0 |
| One copy of each expert: the idea | Lokza | [`bf05f9f`](https://github.com/Niko1221/Strata/commit/bf05f9fb1) | [proposed](https://github.com/Niko1221/Strata/pull/10871) | 1.0.0 |
| One copy of each expert: this version, with idle release | doplerer, with Lokza | [`7b92d22`](https://github.com/doplerer/kondor/commit/7b92d22e6) | [offered](https://github.com/Niko1221/Strata/issues/13239) | 1.0.0 |
| Conversations on the SSD | ji-tz, beforetheflood, erkineren, TobbyTravel | [`d7e64cd`](https://github.com/Niko1221/Strata/commit/d7e64cd70) [`2df70e0`](https://github.com/Niko1221/Strata/commit/2df70e0af) [`8eac79e`](https://github.com/Niko1221/Strata/commit/8eac79e60) [`eed0232`](https://github.com/Niko1221/Strata/commit/eed02329c) | [proposed](https://github.com/Niko1221/Strata/pull/11616) | 1.0.0 |
| Common start shared between agents | doplerer | [`d501781`](https://github.com/doplerer/kondor/commit/d50178180) | [proposed](https://github.com/Niko1221/Strata/pull/13135) | 1.0.0 |
| Whole-row attention when reading | brandostrong | [`594dceb`](https://github.com/Niko1221/Strata/commit/594dceb54) | [since 0.2.48](https://github.com/Niko1221/Strata/pull/11038) | 1.0.0 |
| Fast reading up to 524,288 tokens | doplerer | [`a4e3656`](https://github.com/doplerer/kondor/commit/a4e365661) | [in antchonk 0.3.1](https://github.com/Makdok/antchonk/pull/10) | 1.0.0 |
| Copying up to 256 tokens at once | ShualYearot | [`a38f48f`](https://github.com/Niko1221/Strata/commit/a38f48f25) | [proposed](https://github.com/Niko1221/Strata/pull/11637) | 1.0.0 |
| Faster solve when reading | ShualYearot | [`722d52d`](https://github.com/Niko1221/Strata/commit/722d52d2f) | [since 0.2.47](https://github.com/Niko1221/Strata/pull/11598) | 1.0.0 |
| Margin of video memory on Windows | franktheglock, arianwen27 | [`3cf6cf3`](https://github.com/Niko1221/Strata/commit/3cf6cf36e) [`70e8ea2`](https://github.com/Niko1221/Strata/commit/70e8ea2bc) | [since 0.2.48](https://github.com/Niko1221/Strata/pull/12148) | 1.0.0 |
| Keeping that margin when a long chat goes back | reported by VladFlorinIlie; doplerer | [`4a5aabd`](https://github.com/doplerer/kondor/commit/4a5aabd0f) | [another fix, by Niko1221, since 0.2.49](https://github.com/Niko1221/Strata/issues/12868) | 1.2.1 |
| Strata's picture reader on the card, made safe with one copy of each expert | doplerer | [`fcd7325`](https://github.com/doplerer/kondor/commit/fcd73252c) | goes with the exchange | 1.0.0 |
| Fast reading of prompts with pictures | ibbobud | [`ab830e7`](https://github.com/Niko1221/Strata/commit/ab830e7f4) | [since 0.2.48](https://github.com/Niko1221/Strata/pull/11861) | 1.0.0 |
| Full SSD speed on Windows | doplerer | [`adcdd33`](https://github.com/doplerer/kondor/commit/adcdd3388) [`fff0921`](https://github.com/doplerer/kondor/commit/fff092192) | [explained](https://github.com/Niko1221/Strata/pull/10871) | 1.0.0 |
| Larger vocabulary and steadier timing for drafts | Alon-W | [`6d3b868`](https://github.com/Niko1221/Strata/commit/6d3b86897) [`f699cd2`](https://github.com/Niko1221/Strata/commit/f699cd20d) | [proposed](https://github.com/Niko1221/Strata/pull/11699); timing [since 0.2.47](https://github.com/Niko1221/Strata/pull/11696) | 1.0.0 |
| Skipping empty lanes | SvenMeyer | [`0fef61c`](https://github.com/Niko1221/Strata/commit/0fef61c1b) | [since 0.2.48](https://github.com/Niko1221/Strata/pull/11442) | 1.0.0 |
| Never writing unnamed tokens | TsarSecurity | [`08dc6bf`](https://github.com/Niko1221/Strata/commit/08dc6bf61) | [since 0.2.47](https://github.com/Niko1221/Strata/pull/12029) | 1.0.0 |
| Changing between two versions of a model, such as the official one and Heretic (uncensored), without loading it again | doplerer | [`d501781`](https://github.com/doplerer/kondor/commit/d50178180) | [explained](https://github.com/Niko1221/Strata/issues/7680) | 1.0.0 |
| Reading the experts ahead, several at a time | doplerer | [`d501781`](https://github.com/doplerer/kondor/commit/d50178180) | [since 0.2.47](https://github.com/Niko1221/Strata/pull/12228) | 1.0.0 |
| Next rows in advance for experts on the processor | doplerer | [`fa1ea1c`](https://github.com/doplerer/kondor/commit/fa1ea1cad) | [since 0.2.47](https://github.com/Niko1221/Strata/pull/12249) | 1.0.0 |

<sub>Many of these are open proposals to Strata, and they belong to their authors: discuss them there. The state in Strata is that of 2 January 2027. The same list, on its own page: [CREDITS.md](kondor/CREDITS.md).</sub>

MIT licence, like Strata and antchonk. AI-assisted code. The model files are not included. Not affiliated with Strata, Mistral, ISTA-DASLab or NVIDIA.

## Install

1. **[Download Kondor](https://github.com/doplerer/kondor/releases/latest)** and unzip it.
2. **Double click on `Kondor.bat`.**

That is all. The first time, it downloads the model, 41 GB, or uses the one you already have. Then the chat page opens. Close the window to stop it.

| | |
|---|---|
| **You need** | Windows, an RTX 30 card with 24 GB and NVIDIA driver 580 or newer, 32 GB of RAM and an NVMe SSD |
| **OpenCode** | Kondor offers to add itself the first time |
| **Other apps** | `http://127.0.0.1:8090/v1`, model `mistral-5-nano`, no key. OpenAI and Anthropic formats |
| **Your own model file** | `.\Kondor.bat --model FILE.gguf`, another version of the [same model](#models). It is remembered |
| **Update** | unzip the new version and use it. The model, the settings and the conversations are kept |
| **Remove** | delete its folder and `%LOCALAPPDATA%\Kondor` |

<sub>Python and Strata's server are inside the zip, and nothing is installed in Windows. The program is not signed, so Windows may ask before it runs it. It has only been tried on one PC: [tell how it goes on yours](https://github.com/doplerer/kondor/issues).</sub>
