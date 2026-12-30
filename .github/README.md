<img src="kondor/banner.svg" alt="Kondor" width="100%">

**Kondor runs huge models on normal PCs.** It is an unofficial fork of [Strata](https://github.com/Niko1221/Strata), tuned to the limit for one kind of PC: a 24 GB graphics card and 32 GB of RAM. It follows the best models of the moment for that PC. Today that is Mistral 5 Nano, with 95B parameters.

> **Thank you, [Niko1221](https://github.com/Niko1221).** Strata made this possible, and Kondor stands on it. If Kondor is useful to you, [support Strata](https://github.com/sponsors/Niko1221).

## Models

The models tuned so far. More will come as better ones appear for this kind of PC.

<details open>
<summary><img src="../docs/media/models/mistral.svg" width="22" alt="" align="middle"> &nbsp;<b>Mistral 5 Nano 95B</b> (NemoChonk-Nano-95B-A7B)</summary>

| | |
|---|---|
| **File** | [ISTA-DASLab GSQ-RCO `IQ3_XXS`](https://huggingface.co/ISTA-DASLab/NemoChonk-Nano-95B-A7B-Preview-GSQ-RCO-GGUF), 3.00 bpw, 34.5 GiB. In its authors' tests it keeps 99.8 % of the original model |
| **Companions** | DMTP-5 drafter (1.0 GiB) and picture reader (1.6 GiB), from [Strata](https://huggingface.co/strata-engine/NemoChonk-Nano-95B-A7B-Preview-Strata) |
| **PC** | 24 GB card, 32 GB of RAM, NVMe SSD, Windows. Tested on an RTX 3090 |
| **On the card** | 15.4 GiB of experts, 2.4 GiB of the rest of the model, the drafter and the conversation. 1.8 GiB stays free |
| **In RAM** | 13 GiB of experts. The last 8 % of them stay on the SSD |
| **Context** | 458,752 tokens in `q8_0`, up to 2.7 GiB of video memory |

With [Kondor installed](#install-and-use), and the three files in one folder:

```bat
.\kondor.bat --model-path D:\models\NemoChonk-Nano-95B-A7B-Preview-GSQ-RCO-IQ3_XXS.gguf
```

It uses the settings of the benchmarks below. [What each setting does](kondor/BUILD.md#settings).

</details>

## Why Kondor

The Andean condor is one of the heaviest birds that fly, and it flaps its wings for about 1 % of the flight. That is the idea: **a huge model, on a normal PC, wasting nothing.**

Strata is for everyone: many models, many cards, every system. Kondor picks a few models at a time and takes them to the extreme. It does not replace Strata. It lets you use these improvements today, while they make their way into Strata: what works here is offered there, and [some](https://github.com/Niko1221/Strata/pull/12228) [of it](https://github.com/Niko1221/Strata/pull/12249) already ships with it.

**For a model that is not in the list above, or for another card, use [Strata](https://github.com/Niko1221/Strata).**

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
| The processor took half a minute to read a picture | The card reads it, with space lent by the experts | 29.6 → **4.7 s** |

**[All the problems](kondor/PROBLEMS.md)**, by subject and version.

<sub>With Mistral 5 Nano. Each one measured on the same PC when it was added, against the version just before it, so they do not add up.</sub>

## What it adds to Strata, and who made it

| Improvement | By | Commit |
|---|---|---|
| Fast kernels for these model files | [Makdok](https://github.com/Makdok/antchonk), brought to Strata by mlg583 | [`353f36c`](https://github.com/mlg583/Strata/commit/353f36c32) |
| Writing in one job per step | Makdok, brought to Strata by mlg583 | [`eb70c4c`](https://github.com/mlg583/Strata/commit/eb70c4c92) |
| One copy of each expert: the idea | Lokza | [`bf05f9f`](https://github.com/Niko1221/Strata/commit/bf05f9fb1) |
| One copy of each expert: this version, with idle release | doplerer, with Lokza | [`7b92d22`](https://github.com/doplerer/kondor/commit/7b92d22e6) |
| Conversations on the SSD | ji-tz, beforetheflood, erkineren, TobbyTravel | [`d7e64cd`](https://github.com/Niko1221/Strata/commit/d7e64cd70) [`2df70e0`](https://github.com/Niko1221/Strata/commit/2df70e0af) [`8eac79e`](https://github.com/Niko1221/Strata/commit/8eac79e60) [`eed0232`](https://github.com/Niko1221/Strata/commit/eed02329c) |
| Copying up to 256 tokens at once | ShualYearot | [`a38f48f`](https://github.com/Niko1221/Strata/commit/a38f48f25) |

Also with work by Alon-W, arianwen27, brandostrong, franktheglock, ibbobud, SvenMeyer and TsarSecurity. **[Every improvement, its author and its commits](kondor/CREDITS.md)**.

## Install and use

For Windows and an RTX 30 card with 24 GB. There is nothing to build.

1. **Install [Strata](https://github.com/Niko1221/Strata)** and start Mistral 5 Nano with it once. Kondor uses its program and its NVIDIA libraries.
2. **Download the [model and its two companions](#models)** into one folder.
3. **Download [Kondor](https://github.com/doplerer/kondor/releases/latest)** and unzip it.
4. **Start it** from a terminal in its folder, with the path of your model: `.\kondor.bat --model-path FILE.gguf`
5. **Connect your apps** to the address it prints. It speaks the OpenAI and Anthropic formats.

| | |
|---|---|
| **Close it** | `strata launch --stop` |
| **Another port** | add `--port 8090` |
| **Saved conversations** | up to 50 GB per model, in `%LOCALAPPDATA%\Kondor`. For another folder, add `--conversations FOLDER` |
| **Update** | download the new version and use it instead |
| **Remove** | delete its folder and `%LOCALAPPDATA%\Kondor` |

It works beside Strata, whose own engine is not changed. Strata may say that it does not know a few options: they belong to Kondor, and they work. The program is not signed, so Windows may ask before it runs it.

For another card, or to change the code: [how to build it](kondor/BUILD.md).

MIT licence, like Strata and antchonk. AI-assisted code. The model files are not included. Not affiliated with Strata, Mistral, ISTA-DASLab or NVIDIA.
