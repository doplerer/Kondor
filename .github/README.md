<img src="kondor/banner.svg" alt="Kondor" width="100%">

**Kondor runs a 95B model on one 24 GB graphics card.** It is an unofficial fork of [Strata](https://github.com/Niko1221/Strata), tuned to the limit for one model, Mistral 5 Nano, and one kind of PC: a 24 GB card and 32 GB of RAM.

> **Thank you, [Niko1221](https://github.com/Niko1221).** Strata made this possible, and Kondor stands on it. If Kondor is useful to you, [support Strata](https://github.com/sponsors/Niko1221).

## Why Kondor

The Andean condor is one of the heaviest birds that fly, and it flaps its wings for about 1 % of the flight. That is the idea: **a huge model, on a normal PC, wasting nothing.**

Strata is for everyone: many models, many cards, every system. Kondor does one thing and takes it to the extreme. It does not replace Strata. It lets you use these improvements today, while they make their way into Strata: what works here is offered there, and [some](https://github.com/Niko1221/Strata/pull/12228) [of it](https://github.com/Niko1221/Strata/pull/12249) already ships with it.

**For any other model or card, use [Strata](https://github.com/Niko1221/Strata).**

## Benchmarks

| | Strata 0.2.47 | Kondor | |
|---|---:|---:|---:|
| **Read** 128,000 tokens | 2,314 tok/s | **4,875 tok/s** | 2.1× |
| **Write** | 99 tok/s | **177 tok/s** | 1.8× |
| **Write** after 128,000 tokens | 73 tok/s | **137 tok/s** | 1.9× |
| **Rewrite** a file with small changes | 165 tok/s | **694 tok/s** | 4.2× |
| **Energy** to read 1,000 tokens | 141 J | **68 J** | half |
| **Energy** to write 1,000 tokens | 3,076 J | **1,850 J** | 40 % less |
| **RAM** held while working | 15.9 GB | **14.9 GB** | |
| Facts found in 128,000 tokens | **19 of 21** | 17 to 18 of 21 | |

<sub>RTX 3090 at 350 W, Ryzen 9 9950X3D, 32 GB of RAM, Windows 11, 30 December 2026. Same file ([GSQ-RCO `IQ3_XXS`](https://huggingface.co/ISTA-DASLab/NemoChonk-Nano-95B-A7B-Preview-GSQ-RCO-GGUF), with the weights of a community variant), same prompts, same drafter; average of two runs each, alternated. Energy is that of the card alone. These answers are greedy; at temperature 1, writing gave 101 and 174 tok/s. Strata ran with 11.5 GB of RAM for experts and without its picture reader; with the 13 GB that Kondor uses, less than 1 GB stayed free. The facts are a small sample. This is one PC: yours will differ.</sub>

## Problems it solves

| The problem | What Kondor does | Before → after |
|---|---|---:|
| Going from one agent to another read the whole conversation again | Keeps conversations on the SSD, also after closing | 150 → **5 s** with 260,000 tokens |
| Every new agent read the same instructions | They share the common start | read **once** |
| Experts were stored twice, on the card and in RAM | One copy of each, and the RAM is given back after 5 idle minutes | 19.7 → **15.1 GB**, 2 GB idle |
| Reading sank when another program used the card | Keeps a margin of video memory | 3,108 → **4,708 tok/s** |
| Reading slowed down past 262,144 tokens | Fast path up to 524,288 | 2,110 → **3,720 tok/s** |
| Writing waited for the processor at every step | One job per step for the card | 132 → **166 tok/s** |
| The processor took half a minute to read a picture | The card reads it, with space lent by the experts | 29.6 → **4.7 s** |
| Windows read the SSD at half speed | Closes the model file before reading from it | 3.7 → **7 GB/s** |

<sub>Each one measured on the same PC when it was added, against the version just before it, so they do not add up.</sub>

## What it adds to Strata, and who made it

| Improvement | By | Commit |
|---|---|---|
| Fast kernels for these model files | [Makdok](https://github.com/Makdok/antchonk), brought to Strata by mlg583 | [`353f36c`](https://github.com/mlg583/Strata/commit/353f36c32) |
| Writing in one job per step | Makdok, brought to Strata by mlg583 | [`eb70c4c`](https://github.com/mlg583/Strata/commit/eb70c4c92) |
| The same, with the compact `q8_0` memory | doplerer | [`a532b0e`](https://github.com/doplerer/kondor/commit/a532b0e9f) |
| One copy of each expert: the idea | Lokza | [`bf05f9f`](https://github.com/Niko1221/Strata/commit/bf05f9fb1) |
| One copy of each expert: this version, with idle release | doplerer, with Lokza | [`7b92d22`](https://github.com/doplerer/kondor/commit/7b92d22e6) |
| Conversations on the SSD | ji-tz, beforetheflood, erkineren, TobbyTravel | [`d7e64cd`](https://github.com/Niko1221/Strata/commit/d7e64cd70) [`2df70e0`](https://github.com/Niko1221/Strata/commit/2df70e0af) [`8eac79e`](https://github.com/Niko1221/Strata/commit/8eac79e60) [`eed0232`](https://github.com/Niko1221/Strata/commit/eed02329c) |
| Common start shared between agents | doplerer | [`d501781`](https://github.com/doplerer/kondor/commit/d50178180) |
| Whole-row attention when reading | brandostrong | [`594dceb`](https://github.com/Niko1221/Strata/commit/594dceb54) |
| Fast reading up to 524,288 tokens | doplerer | [`a4e3656`](https://github.com/doplerer/kondor/commit/a4e365661) |
| Copying up to 256 tokens at once | ShualYearot | [`a38f48f`](https://github.com/Niko1221/Strata/commit/a38f48f25) |
| Faster solve when reading | ShualYearot | [`722d52d`](https://github.com/Niko1221/Strata/commit/722d52d2f) |
| Margin of video memory on Windows | franktheglock, arianwen27 | [`3cf6cf3`](https://github.com/Niko1221/Strata/commit/3cf6cf36e) [`70e8ea2`](https://github.com/Niko1221/Strata/commit/70e8ea2bc) |
| Strata's picture reader on the card, made safe with one copy of each expert | doplerer | [`fcd7325`](https://github.com/doplerer/kondor/commit/fcd73252c) |
| Fast reading of prompts with pictures | ibbobud | [`ab830e7`](https://github.com/Niko1221/Strata/commit/ab830e7f4) |
| Full SSD speed on Windows | doplerer | [`adcdd33`](https://github.com/doplerer/kondor/commit/adcdd3388) [`fff0921`](https://github.com/doplerer/kondor/commit/fff092192) |
| Larger vocabulary and steadier timing for drafts | Alon-W | [`6d3b868`](https://github.com/Niko1221/Strata/commit/6d3b86897) [`f699cd2`](https://github.com/Niko1221/Strata/commit/f699cd20d) |
| Skipping empty lanes | SvenMeyer | [`0fef61c`](https://github.com/Niko1221/Strata/commit/0fef61c1b) |
| Never writing unnamed tokens | TsarSecurity | [`08dc6bf`](https://github.com/Niko1221/Strata/commit/08dc6bf61) |

Many of these are open proposals to Strata, and they belong to their authors: discuss them there. If one is yours and you want something changed here, open an issue.

## Try it

There is no installer yet: you build the engine. [How to build it and the settings used here](kondor/BUILD.md).

MIT licence, like Strata and antchonk. AI-assisted code. The model files are not included. Not affiliated with Strata, Mistral, ISTA-DASLab or NVIDIA.
