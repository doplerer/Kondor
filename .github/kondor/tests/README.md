# How we compare two engines

Every version of Kondor is compared with the official Strata and with the Kondor before it, always in the same way: the same model file, the same texts, the same questions, one command. Speed is not enough. An engine can be faster because it computes something wrong.

## The tests

| Test | What it checks | How |
|---|---|---|
| **Fidelity** | The engine does not change what the model thinks | Both engines read the same texts. After each word, the probabilities they give to the next one are compared |
| **Facts** | It does not lose anything in a long conversation | 7,063 villages in one text of 128,000 tokens. For 200 of them: where does it take its wheat, and how many houses has that other village? The two answers are far apart in the text |
| **Works** | Nothing is broken | A picture, a tool, a conversation that goes on, two files rewritten without one wrong character, and an answer as on a processor without AVX-512 |
| **Speed** | It is really faster | Reading, writing (also at temperature 1 and after a long text), rewriting, the energy of the card and the RAM left free |

Generated answers are not compared word by word: two right engines round differently, and after a few dozen words they write different texts.

## Run it

Close everything that uses the card. Each folder holds a `strata-nemochonk.exe` and its libraries. The first engine is the reference, and there can be more than two. From the root of the repository:

```bat
python .github\kondor\tests\run.py quick --engine strata=C:\engines\strata --engine kondor=C:\engines\kondor
```

- **`quick`**, after every change. With two engines, 9 minutes.
- **`full`**, before a release: also a text of 120,000 tokens, two passes, the second one in reverse order, and the facts read in blocks of two more sizes. With three engines, about 32 minutes on an RTX 3090.
- `--only fidelity,facts` runs some of them, and `--model FILE.gguf` says where the model is.
- The name before the `=` is the one in the table. If it begins with "kondor", the engine gets the settings of `kondor.py`; if not, those of Strata for the same PC.

It needs Python 3.12 and the packages of `terminal\requirements.txt`. The results go to `%LOCALAPPDATA%\Kondor\tests`: a table and a file with every number.

## When it is good

The limits were written before measuring.

| | Good when |
|---|---|
| **Fidelity** | The first choice is the same for at least 94 % of the words, and the distance (KL) is at most 0.02. Then, "worse" if the text that really follows is predicted worse by 0.005 nats or more, and chance does not explain it |
| **Facts** | "Better" or "worse" only if the 95 % interval of the difference, fact by fact, leaves out 0. In `full`, with the average of three sizes of block: a single size can say "worse" by chance |
| **Works** | Everything passes |
| **Speed** | "Same" below 5 % |

The table also says how far Strata is **from itself**, when it reads the same texts in blocks of another size. That is the distance that rounding alone gives.

## Does it notice a worse engine?

Tried with Kondor made less precise on purpose: the conversation kept in 4 bits instead of 8 (`--kv q4_0`). The fidelity test says "worse": the distance to Strata goes from 0.0037 to 0.0089, and the text that follows is predicted worse by 0.0054 nats (0.0025 to 0.0081). The facts test does not see it: 175 of 200, as many as a right engine. So neither is enough alone.

The facts were harder to choose than expected. A first version, with one answer per village and the villages in order, gave 199 of 200 for both engines: too easy to tell anything, so it was dropped.

## The results

In [BENCHMARKS.md](../BENCHMARKS.md), and every number in [`results`](results). The files that end in `heretic` are of the uncensored model, the others of the official one.

## The texts

`texts.json.gz` never changes, so that old and new results can be compared. If it has to change one day, its SHA-256, which is saved with each result, will say so.

- `text-2000`, `text-6000`, `text-20000` and `text-120000`: source files of a program, and the model "answers" with the one that is missing. They were made with antchonk's `make_prompts.py`.
- `answer`: a question in Spanish and what the model really answered, with its reasoning.
- `facts`, `write` and `rewrite`: what is asked in the other tests.
- In the fidelity test, only the turn of the model is judged: it never learned to predict what a user writes.

## What it does not tell

- Which of two models is more clever: that needs public exams.
- Whether Strata itself is right: it is the reference here.
- What Strata would do with all the RAM of a bigger PC. On 32 GB it runs with 11.5 GB for experts and Kondor with 13: with 13, Strata left less than 1 GB free.
- A difference smaller than chance. "Same" means that none was found, not that there is none.

The idea of comparing probabilities on given texts, its limits and the first four texts are from [antchonk](https://github.com/Makdok/antchonk), by Makdok (MIT).
