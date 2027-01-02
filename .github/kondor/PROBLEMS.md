# Problems it solves

Everything Kondor fixes or speeds up, with the version that brought it. The newest go on top of each section. Who made each part, with its commits, is in [CREDITS.md](CREDITS.md).

Each figure was measured on the same PC (RTX 3090, 32 GB of RAM, Windows 11) when the change was added, against the version just before it, so they do not add up. For Kondor as a whole against Strata, see [BENCHMARKS.md](BENCHMARKS.md).

## Several agents and long conversations

| The problem | What Kondor does | Before → after | By | Since |
|---|---|---:|---|---|
| Going from one agent to another read the whole conversation again | Keeps conversations on the SSD, also after closing | 150 → **5 s** with 260,000 tokens | ji-tz, beforetheflood, erkineren, TobbyTravel | 1.0.0 |
| Every new agent read the same instructions | They share the common start | read **once** | doplerer | 1.0.0 |
| Stopping a long reading lost all of it | What was read is kept | goes on from there | doplerer | 1.0.0 |

## Reading

| The problem | What Kondor does | Before → after | By | Since |
|---|---|---:|---|---|
| With a new message of 130 to 2,048 tokens, such as a file or the output of a command, the answer waited for experts to reach the card | The processor computes part of them meanwhile. It also helps when a file is rewritten, which goes in steps of up to 256 tokens | first word, 1,000 tokens: 447 → **327 ms**. Rewriting: 799 → **1,119 tok/s** | Strata (the sharing), doplerer | 1.4.0 |
| A long prompt was read below what the card can do | Fast kernels for these model files | 2,899 → **4,550–4,950 tok/s** with 128,000 tokens | Makdok, mlg583 | 1.0.0 |
| Reading slowed down past 262,144 tokens | Fast path up to 524,288 | 2,110 → **3,720 tok/s** with 383,000 tokens | doplerer | 1.0.0 |

## Writing

| The problem | What Kondor does | Before → after | By | Since |
|---|---|---:|---|---|
| Each word of the DFlash2 drafts was chosen by computing the whole vocabulary | One bit per weight leaves the best 512 words, and only those are computed | 0.76 → **0.28 ms** per step, about 2 % faster writing | Straull (the idea), doplerer | 1.4.0 |
| The drafts guessed few words, so each step wrote about two | A better drafter, DFlash2, which needs half the memory of the earlier one. Kondor downloads it and prepares it | 196 → **238 tok/s**, 2.0 → 2.9 words per step | RedHatAI (the drafter), Z Lab (the method), doplerer | 1.3.0 |
| The chosen word waited behind the experts that were on their way to the card | The card writes it to RAM directly | 0.78 → **0.20 ms** per step | doplerer | 1.3.0 |
| Steps of 5 to 8 words did not fit in the fast path | They do | checking 8 words, 28 → **14 ms** | Makdok (the path), doplerer | 1.3.0 |
| Processors with AVX-VNNI and without AVX-512, such as Intel Core of the 12th to 14th generations, did not use the faster expert kernels of 1.1.0 | They use them too | a tie, simulated here: 176 → 178 tok/s. Not tried on one of them | Makdok, doplerer | 1.2.1 |
| Since 1.1.0, choosing the word without `top_p` looked at more candidates than it needed | The long list is only for `top_p` | up to **0.02 ms** less per step, same words | doplerer | 1.2.0 |
| Experts computed on the processor converted the same input many times | Converts it once and shares it, with decoding made for AVX-512 processors | 154 → **169 tok/s** | Makdok, jfo84, doplerer | 1.1.0 |
| Choosing the word with `top_p` copied and sorted thousands of candidates | The card leaves only the best 1,024 | 0.8 → **0.45 ms** per step, same words | doplerer | 1.1.0 |
| Writing waited for the processor at every step | One job per step for the card | 132 → **166 tok/s** | Makdok, mlg583, doplerer | 1.0.0 |
| Giving back a file with small changes wrote it all again, word by word | Copies up to 256 tokens at once | 1.5 to **2.4×** | ShualYearot | 1.0.0 |

## Memory and disk

| The problem | What Kondor does | Before → after | By | Since |
|---|---|---:|---|---|
| With 32 GB of RAM and a small page file, the usual one of Windows, the engine kept few experts in RAM without saying so | Counts what Windows can still make that file grow. If it is not enough, `Kondor.bat` says so before loading, and how to fix it | 87 → **188 tok/s**, simulated here | gfx1245 (the idea), doplerer | 1.4.0 |
| Since 1.2.0, a long chat that went back to an earlier point filled the card more than it should | The experts get back only the memory that the chat does not need | 23.8 → **23.0 GB** used, going back from 160,000 tokens to 130,000. Until the chat grows again, it writes about 6 % slower: 166 → 156 tok/s | reported by VladFlorinIlie; doplerer | 1.2.1 |
| Kondor 1.0.0 closed at the first message on processors with AVX2 but neither AVX-512 nor AVX-VNNI (such as Ryzen 3000 and 5000, or Intel Core of the 10th generation and older) | Waits for each reading before using it | closed → **works** | doplerer | 1.1.0 |
| Experts were stored twice, on the card and in RAM | One copy of each, and the RAM is given back after 5 idle minutes | 19.7 → **15.1 GB**, 2 GB idle | Lokza, doplerer | 1.0.0 |
| Windows read the SSD at half speed | Closes the model file before reading from it | 3.7 → **7 GB/s** | doplerer | 1.0.0 |
| Changing between two versions of a model, such as the official one and Heretic (uncensored), loaded everything again | Loads only the parts that differ | 18 → **1 s** | doplerer | 1.0.0 |

## Pictures

| The problem | What Kondor does | Before → after | By | Since |
|---|---|---:|---|---|
| Without thinking, each new message in a chat with pictures read its last part again, up to 4,096 tokens | Goes on from the end of the last message | 0.47 → **0.22 s** for a short answer, 25,000 tokens | Burntgogi, doplerer | 1.4.0 |
| The processor took half a minute to read a picture | The card reads it, with space lent by the experts | 29.6 → **4.7 s** | Niko1221, doplerer | 1.0.0 |

## Already in Strata

Also part of Kondor, and now in Strata for everyone.

| The problem | What changed | Before → after | By | In Strata since |
|---|---|---:|---|---|
| Reading sank when another program used the card | Keeps a margin of video memory | 3,108 → **4,708 tok/s** | franktheglock, arianwen27 | [0.2.48](https://github.com/Niko1221/Strata/pull/12148) |
| A long prompt with a picture lost the fast reading | It is used there too | 38.5 → **29.9 s** to the first word, 128,000 tokens | ibbobud | [0.2.48](https://github.com/Niko1221/Strata/pull/11861) |
| Loading the model read its experts one after another | Reads them ahead, several at a time | 13.9 → **11.0 s** | doplerer | [0.2.47](https://github.com/Niko1221/Strata/pull/12228) |
| Experts on the processor waited for the RAM | Asks for the next rows in advance | 4 to **25 %** less time | doplerer | [0.2.47](https://github.com/Niko1221/Strata/pull/12249) |
| A few answers could contain unnamed tokens | They are never written | none | TsarSecurity | [0.2.47](https://github.com/Niko1221/Strata/pull/12029) |
