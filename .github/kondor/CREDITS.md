# Who made it

Every improvement that Kondor adds to Strata, its author and its commits. All the rest is [Strata](https://github.com/Niko1221/Strata), by [Niko1221](https://github.com/Niko1221) and its contributors.

Many of these are open proposals to Strata, and they belong to their authors: discuss them there. If one is yours and you want something changed here, [open an issue](https://github.com/doplerer/kondor/issues). The state in Strata is that of 2 January 2027.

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

What each one fixes, with its figures, is in [PROBLEMS.md](PROBLEMS.md).
