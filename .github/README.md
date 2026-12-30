<img src="kondor/banner.svg" alt="Kondor" width="100%">

**Kondor runs huge models on normal PCs.** It is an unofficial fork of [Strata](https://github.com/Niko1221/Strata), tuned to the limit for one kind of PC: a 24 GB graphics card and 32 GB of RAM. It follows the best models of the moment for that PC. Today that is Mistral 5 Nano, with 95B parameters.

> **Thank you, [Niko1221](https://github.com/Niko1221).** Strata made this possible, and Kondor stands on it. If Kondor is useful to you, [support Strata](https://github.com/sponsors/Niko1221).

## Why Kondor

The Andean condor is one of the heaviest birds that fly, and it flaps its wings for about 1 % of the flight. That is the idea: **a huge model, on a normal PC, wasting nothing.**

Strata is for everyone: many models, many cards, every system. Kondor picks a few models at a time and takes them to the extreme. It does not replace Strata. It lets you use these improvements today, while they make their way into Strata: what works here is offered there, and [some](https://github.com/Niko1221/Strata/pull/12228) [of it](https://github.com/Niko1221/Strata/pull/12249) already ships with it.

**For a model that is not in the benchmarks below, or for another card, use [Strata](https://github.com/Niko1221/Strata).**

## Benchmarks

**Kondor 1.0.0 against Strata 0.2.47, 30 December 2026.** Strata moves fast, so each version of Kondor is measured again against the Strata of its day. [All versions and models](kondor/BENCHMARKS.md).

### Mistral 5 Nano 95B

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

<sub>[GSQ-RCO `IQ3_XXS`](https://huggingface.co/ISTA-DASLab/NemoChonk-Nano-95B-A7B-Preview-GSQ-RCO-GGUF), 37 GB. RTX 3090 at 350 W, Ryzen 9 9950X3D, 32 GB of RAM, Windows 11. Average of two runs each, alternated. Strata ran with less RAM for experts (11.5 GB, not 13) and without its picture reader, to fit in this PC. Facts are the one row where Strata stays slightly ahead; 12 of the 61 were missed in all four runs, so most of the misses come from the model. This is one PC: yours will differ. [How it is measured](kondor/BENCHMARKS.md#how-they-are-measured).</sub>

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

<sub>With Mistral 5 Nano. Each one measured on the same PC when it was added, against the version just before it, so they do not add up.</sub>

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
