"""Compares engines that run the same model: does one of them answer worse, remember worse, or run slower?

  python run.py quick --engine strata=FOLDER --engine kondor=FOLDER    after every change
  python run.py full  --engine strata=FOLDER --engine kondor=FOLDER    before a release: also a text of 120,000 tokens, the facts of three texts and not of one, and two passes, the second one in reverse order

The first engine is the one the others are compared with: the official Strata.

FOLDER holds strata-nemochonk.exe and its libraries. A name that begins with "kondor" gets the settings of kondor.py; any other name, those of Strata for the same PC.
--model FILE.gguf      the first time; its drafter and its picture reader are looked for beside it
--only fidelity,facts  some of the tests: fidelity, facts, works, speed
--resume FOLDER        goes on with a test that was stopped, with the same words as the first time
README.md explains each test and its limits. Nothing else may use the card while it runs.
"""
import argparse, base64, ctypes, gzip, hashlib, json, math, os, random, re, socket, subprocess, sys, threading, time, urllib.request
from pathlib import Path

try:
    import numpy as np
    import psutil
except ImportError as e:
    raise SystemExit(f"{e}. From the root of the repository: python -m pip install -r terminal\\requirements.txt")

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import kondor

WORK = kondor.HOME / "tests"
EXE = kondor.ENGINE
READ, WRITE, LONG = ("text-2000", "text-6000", "text-20000", "answer"), ("text-2000", "answer"), ("text-120000",)
KL_MAX, SAME_MIN = 0.02, 94.0  # limits of antchonk: two right engines give 0.002 to 0.010, and the same first choice for 96 to 99 %
POSITION = np.dtype([("lse", "<f4"), ("ids", "<i4", 64), ("logits", "<f4", 64), ("other", "<f4", 64)])  # what the engine writes for each position
TESTS = ("fidelity", "facts", "works", "speed")
say = kondor.say


# ---------------------------------------------------------------- engines

class Setup:
    """How one engine is started: its folder, its environment and its options."""

    def __init__(self, name, folder, files):
        self.name, self.exe, self.files = name, Path(folder).resolve() / EXE, files
        if not self.exe.is_file():
            raise SystemExit(f"{self.exe} does not exist")
        self.kondor = name.lower().startswith("kondor")
        clean = {k: v for k, v in os.environ.items() if not k.startswith(("NCX_", "STRATA_"))}
        self.env = {**clean, **(kondor.SETTINGS if self.kondor else {"NCX_PAGEABLE_RAM_GIB": "2", "STRATA_IDLE_WARMUP": "0"})}
        self.version = subprocess.run([str(self.exe), "--version"], capture_output=True, text=True, env=self.env).stdout.strip().splitlines()[0]
        number = re.search(r"Kondor (\d+)\.(\d+)", self.version)
        self.dflash2 = self.kondor and number is not None and tuple(map(int, number.groups())) >= (1, 3)  # the versions that have it
        self.sha = hashlib.sha256(self.exe.read_bytes()).hexdigest()[:16]

    def options(self, context=458752, pictures=False):
        """The same for both, except the RAM for experts: Strata needs more besides it, and with 13 GB less than 1 GB of the 32 stayed free."""
        model, drafter, reader, drafts = map(str, self.files)
        return ["--model", model, "--dmtp5", drafter, "--ctx", str(context), "--kv", "q8_0", "--kv-resident", "0", "--vram-reserve-mib", "1792", "--ram-gib", "13" if self.kondor else "9.5",
                *(["--vision", reader, "--vision-mode", "gpu"] if pictures else []), *(["--dflash2", drafts] if self.dflash2 else [])]


class Engine:
    """An engine that is spoken to directly, as Strata's server does: token ids go in, token ids come out."""

    def __init__(self, setup, log, pictures=False):
        self.log = open(log, "w", encoding="utf8", errors="replace")
        self.p = subprocess.Popen([str(setup.exe), "--serve", *setup.options(pictures=pictures)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=self.log, text=True, encoding="utf8", env=setup.env)
        self.low, self.killed, self.done = 1 << 60, False, threading.Event()
        threading.Thread(target=self.guard, daemon=True).start()
        if not any(x.startswith("READY") for x in self.p.stdout):
            raise SystemExit(f"{setup.name} did not start: see {log}")
        self.ask([1, 3, 6483, 4], 20)

    def guard(self):
        """Stops the engine before Windows runs out of memory."""
        while not self.done.wait(0.25):
            self.low = min(self.low, psutil.virtual_memory().available)
            if self.low < 1 << 30:
                self.killed = True
                return self.p.kill()

    def ask(self, ids, most, temperature=0):
        """(token ids, seconds until the first one, seconds from the first to the last one). At temperature 0, always the most likely token."""
        began, first, last, out = time.perf_counter(), None, None, []
        self.p.stdin.write(f"GEN {most} temperature={temperature} top_p=1 min_p=0.005 seed=1 " + ",".join(map(str, ids)) + "\n")
        self.p.stdin.flush()
        for x in self.p.stdout:
            if x.startswith("T "):
                last = time.perf_counter()
                first = first or last
                out.append(int(x[2:]))
            elif x.startswith("ERR"):
                raise SystemExit(f"the engine answered {x.strip()}")
            elif x.startswith("DONE"):
                return out, (first or time.perf_counter()) - began, (last or 0) - (first or 0)
        raise SystemExit("the engine was stopped: less than 1 GB of RAM was free" if self.killed else f"the engine stopped by itself: see {self.log.name}")

    def close(self):
        self.done.set()
        try:
            self.p.stdin.write("QUIT\n")
            self.p.stdin.flush()
            self.p.wait(60)
        except (OSError, subprocess.TimeoutExpired):
            self.p.kill()
            self.p.wait()
        self.log.close()

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()


def model_files(saved):
    """Like Kondor, but a test never downloads the 40 GB of a model."""
    def missing(*_):
        kondor.say = said
        kondor.stop("The model, or one of its companions, was not found. Open Kondor once to prepare them, or say where the model is with --model FILE.gguf, with the others beside it.")
    ask, download, said = kondor.ask, kondor.download, kondor.say
    kondor.ask = kondor.download = missing
    kondor.say = lambda *_: None  # it offers a download
    try:
        return kondor.model_files(saved)
    finally:
        kondor.ask, kondor.download, kondor.say = ask, download, said


def free_card():
    """Waits until the memory of the last engine is back."""
    for _ in range(40):
        used = int(subprocess.run(["nvidia-smi", "--query-gpu=memory.used", "--format=csv,noheader,nounits"], capture_output=True, text=True).stdout.split()[0])
        if used < 3000:
            return
        time.sleep(0.5)
    raise SystemExit(f"{used} MiB of the card are in use: close the model or the game that uses it")


# ---------------------------------------------------------------- the tests

def fidelity(setup, texts, out, long, itself):
    """The engine reads fixed texts and writes down the probability it gives to each next token. "read" goes in blocks, "write" in the short steps of an answer.
    itself: also "again", the same reading in smaller blocks. Its rounding falls differently, so it tells how far a right engine is from itself."""
    result = {}
    names = READ + (LONG if long else ())
    for mode, some in (("read", names), ("write", WRITE), *([("again", names)] if itself else [])):
        free_card()
        folder = out / f"{setup.name}-{mode}"
        folder.mkdir(parents=True, exist_ok=True)
        prompts = folder / "prompts.json"
        prompts.write_text(json.dumps([p for p in texts["fidelity"] if p["id"] in some]), "utf8")
        env, more = setup.env, []
        if mode == "again":
            env, more = {**env, "NCX_PP_CHUNK": "0"}, ["--tmax", "1024"]  # without the 0, the engine takes larger blocks by itself
        elif mode == "write":  # Kondor writes 2 to 4 tokens per step, with wrong drafts that are taken back; an engine without that test, one by one
            env, more = ({**env, "NCX_GOLDEN_WINDOW": "4"}, []) if b"NCX_GOLDEN_WINDOW" in setup.exe.read_bytes() else (env, ["--tmax", "1"])
        with open(folder / "engine.log", "w") as log:
            code = subprocess.run([str(setup.exe), "golden", *setup.options(131072), *more, "--prompts", str(prompts), "--out", str(folder)],
                                  env=env, stdout=log, stderr=log, stdin=subprocess.DEVNULL).returncode
        if code or any(not (folder / f"{n}.bin").is_file() for n in some):
            raise SystemExit(f"{setup.name} did not finish the {mode} test (code {code}): see {folder}")
        result[mode] = {"folder": str(folder), "names": some}
    return result


def distances(texts, one, other, names):
    """Position by position, in the model's turn only: KL from one to the other, how much worse the other predicts the real next token (nats), and whether both have the same first choice."""
    kl, loss, same = [], [], []
    for t in texts["fidelity"]:
        if t["id"] not in names:
            continue
        a, b = (np.fromfile(Path(f) / f"{t['id']}.bin", POSITION, offset=4) for f in (one, other))
        if len(a) != len(t["ids"]) or len(b) != len(a):
            raise SystemExit(f"{t['id']}: a file is not complete")
        a, b, after = a[-t["judged"]:-1], b[-t["judged"]:-1], np.array(t["ids"][1 - t["judged"]:])
        la, lb = (x["logits"].astype(np.float64) - x["lse"][:, None] for x in (a, b))
        if not (np.isfinite(la).all() and np.isfinite(lb).all()):
            raise SystemExit(f"{t['id']}: NaN or infinity in the answers. The engine is broken.")
        equal = a["ids"][:, :, None] == b["ids"][:, None, :]
        found = equal.any(2)
        lq = np.where(found, np.take_along_axis(lb, equal.argmax(2), 1), lb.min(1)[:, None])  # not among the 64 best of the other: at most as likely as its last one
        pa, pb = np.exp(la), np.where(found, np.exp(lq), 0)
        rest_a, rest_b = np.maximum(1 - pa.sum(1), 1e-9), np.maximum(1 - pb.sum(1), 1e-9)
        kl.append(np.maximum((pa * (la - lq)).sum(1) + rest_a * np.log(rest_a / rest_b), 0))
        same.append(a["ids"][:, 0] == b["ids"][:, 0])
        real = [np.where(h.any(1), np.take_along_axis(l, h.argmax(1)[:, None], 1)[:, 0], l.min(1)) for l, h in ((la, a["ids"] == after[:, None]), (lb, b["ids"] == after[:, None]))]
        loss.append(real[0] - real[1])
    return tuple(map(np.concatenate, (kl, loss, same)))


def villages(encode, number):
    """7,063 villages in one text of 128,000 tokens. For 200 of them: where does each one take its wheat, and how many houses has that other village? Both answers are far apart in the text.
    The right answer comes after the question. Returns the tokens, where the answer begins, and the places of the two parts of each fact. Text 0 is the one of texts.json.gz."""
    luck, names = random.Random(42 + number), list(range(1000, 8063))
    luck.shuffle(names)
    houses, other = {k: luck.randint(100, 999) for k in names}, names[:]
    luck.shuffle(other)
    mill = dict(zip(names, other))
    asked = [names[i] for i in range(len(names) // 400, len(names), len(names) // 200)][:200]
    luck.shuffle(asked)
    ids = encode('<s>[MODEL_SETTINGS]{"reasoning_effort": "none"}[/MODEL_SETTINGS][INST]' + "".join(f"Village {k} has {houses[k]} houses and takes its wheat to village {mill[k]}. " for k in names)
                 + "\n\nFor each of these villages, write the village where it takes its wheat and how many houses that other village has, one per line, as `village: other village: houses`. Villages: "
                 + ", ".join(map(str, asked)) + ".[/INST][THINK][/THINK]")
    begins, places = len(ids), []
    for k in asked:
        parts = []
        for piece in (f"{k}:", f" {mill[k]}", ":", f" {houses[mill[k]]}", "\n"):
            new = encode(piece)
            parts.append(range(len(ids), len(ids) + len(new)))
            ids = ids + new
        places.append((parts[1], parts[3]))
    return ids, begins, places


def facts(setup, encode, texts, out, count):
    """Does it remember the facts? The engine reads the text with the right answer already written, and says how likely it found each word of it.
    So no luck is involved, and one slip does not spoil the facts that follow, as when the engine writes its own answer."""
    free_card()
    folder = out / f"{setup.name}-facts"
    folder.mkdir(parents=True, exist_ok=True)
    made = [villages(encode, n) for n in range(count)]
    if made[0][0][:made[0][1]] != texts["facts"]["ids"]:
        raise SystemExit("the text of the facts is not the one of texts.json.gz: another tokenizer?")
    prompts = folder / "prompts.json"
    prompts.write_text(json.dumps([{"id": f"facts-{n}", "ids": m[0]} for n, m in enumerate(made)]), "utf8")
    with open(folder / "engine.log", "w") as log:
        code = subprocess.run([str(setup.exe), "golden", *setup.options(140000), "--prompts", str(prompts), "--out", str(folder)], env=setup.env, stdout=log, stderr=log, stdin=subprocess.DEVNULL).returncode
    right, nats = [], []
    for n, (ids, _, places) in enumerate(made):
        file = folder / f"facts-{n}.bin"
        if code or not file.is_file():
            raise SystemExit(f"{setup.name} did not finish the facts test (code {code}): see {folder}")
        x = np.fromfile(file, POSITION, offset=4)
        for fact in places:
            lost, known = 0.0, True
            for p in (p for part in fact for p in part):
                row = x[p - 1]  # what it expected at p
                here = np.where(row["ids"] == ids[p])[0]
                lost += float(row["lse"]) - float(row["logits"][here[0]] if len(here) else row["logits"].min())
                known &= int(row["ids"][row["logits"].argmax()]) == ids[p]
            right.append(int(known))
            nats.append(round(lost, 5))
        file.unlink()  # 100 MB
    return {"known": right, "nats": nats}


def own_answer(engine, texts):
    """The same question, but the engine writes the answer. It says how fast it reads and writes; the facts it gets right are only a hint, because one slip changes several."""
    t = texts["facts"]
    out, first, rest = engine.ask(t["ids"], 4000)
    said = dict(re.findall(r"(\d{4}): (\d{4}: \d+)", TEXT(out)))
    return {"right": [int(said.get(k) == v) for k, v in t["answers"].items()], "answered": sum(k in said for k in t["answers"]), "read_tok_s": len(t["ids"]) / first, "write_after_tok_s": (len(out) - 1) / rest}


def rewrites(engine, texts):
    """Two files are given back with one name changed: every character has to be right."""
    rows = [(engine.ask(r["ids"], len(r["ids"]) + 500), r) for r in texts["rewrite"]]
    return {"exact": [TEXT(out).strip() == r["expected"].strip() for (out, _, _), r in rows], "rewrite_tok_s": sum(len(x[0]) - 1 for x, _ in rows) / sum(x[2] for x, _ in rows)}


def write_speed(engine, texts, joules):
    engine.ask(texts["write"][0], 200)  # warm-up
    r = {}
    for name, temperature in (("write", 0), ("write_t1", 1)):
        a = joules()
        rows = [engine.ask(x, 400, temperature) for x in texts["write"]]
        n = sum(len(x[0]) - 1 for x in rows)
        r |= {f"{name}_tok_s": n / sum(x[2] for x in rows), f"{name}_joules": 1000 * (joules() - a) / n}
    return r


class Counter:
    """The energy counter of the card, in joules."""

    def __init__(self):
        self.n = ctypes.WinDLL("nvml.dll")
        self.n.nvmlInit_v2()
        self.h = ctypes.c_void_p()
        self.n.nvmlDeviceGetHandleByIndex_v2(0, ctypes.byref(self.h))

    def __call__(self):
        v = ctypes.c_ulonglong()
        return v.value / 1000 if self.n.nvmlDeviceGetTotalEnergyConsumption(self.h, ctypes.byref(v)) == 0 else math.nan


def direct(setup, texts, out, wanted, turn):
    """Everything that is asked to the engine itself, in one start."""
    free_card()
    r, joules = {}, Counter()
    with Engine(setup, out / f"{setup.name}-{turn}.log") as e:
        if "speed" in wanted:
            r.update(write_speed(e, texts, joules))
        if "speed" in wanted or "works" in wanted:
            r.update(rewrites(e, texts))
        if "facts" in wanted or "speed" in wanted:
            r.update(own_answer(e, texts))
        r["free_ram_gib"] = e.low / 2**30
    return r


def picture():
    """A red triangle over a blue bar, drawn here so that no file is needed."""
    import io
    from PIL import Image, ImageDraw
    i = Image.new("RGB", (336, 336), "white")
    d = ImageDraw.Draw(i)
    d.polygon([(168, 60), (75, 230), (261, 230)], fill=(216, 30, 30))
    d.rectangle([60, 265, 276, 300], fill=(30, 60, 216))
    b = io.BytesIO()
    i.save(b, "PNG")
    return "data:image/png;base64," + base64.b64encode(b.getvalue()).decode()


def old_processor(setup, texts, out):
    """The first answer on a processor with AVX2 and without AVX-512, which this PC may not be: Kondor 1.0.0 closed there, and no other test saw it."""
    free_card()
    env, setup.env = setup.env, {**setup.env, "NCX_CPU_ISA": "avx2"}
    try:
        with Engine(setup, out / f"{setup.name}-avx2.log") as e:
            return len(e.ask(texts["write"][0], 200)[0]) > 100
    except SystemExit as reason:
        if "RAM" in str(reason):  # that says nothing about the processor
            raise
        return False
    finally:
        setup.env = env


def works(setup, out, tokenizer):
    """Strata's server with this engine: a picture, a tool, and a conversation that goes on."""
    free_card()
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        port = s.getsockname()[1]
    model, drafter, reader, _ = map(str, setup.files)
    options = setup.options(pictures=True)
    config = out / f"{setup.name}-server.json"
    config.write_text(json.dumps({
        "arch": "nemochonk", "family": "nemochonk", "exe": str(setup.exe), "cwd": str(out), "log": str(out / f"{setup.name}-works.log"), "tokenizer": str(tokenizer), "model_name": "test",
        "nemochonk_dmtp5": drafter, "nemochonk_vision": reader, "nemochonk_vision_device": "cpu", "lib_dirs": [], "drafting": "mtp", "gpu": 0,
        "sampling": {"temperature": 1.0, "top_p": 1.0, "min_p": 0.005}, "args": options[:2] + options[4:6] + options[2:4] + options[6:], "user_args": options[2:4] + options[6:]}), "utf8")
    log = open(out / f"{setup.name}-server.log", "w", encoding="utf8")
    server = subprocess.Popen([sys.executable, "-X", "utf8", "-I", "-B", str(kondor.TERMINAL / "serve/server.py"), "--engine", "strata", "--config", str(config), "--host", "127.0.0.1", "--port", str(port),
                               "--no-api-key", "--offline"], stdout=log, stderr=log, stdin=subprocess.DEVNULL, env={**setup.env, "LOCALAPPDATA": str(out / "server")})

    def chat(messages, **more):
        body = {"model": "test", "messages": messages, "temperature": 0, "max_tokens": 1500, **more}
        q = urllib.request.Request(f"http://127.0.0.1:{port}/v1/chat/completions", json.dumps(body).encode(), {"Content-Type": "application/json"})
        with urllib.request.urlopen(q, timeout=300) as f:
            return json.load(f)["choices"][0]["message"]

    try:
        until = time.time() + 180
        while not kondor.answers(port).get("loaded"):
            if server.poll() is not None or time.time() > until:
                raise SystemExit(f"{setup.name}: the server did not start, see {log.name}")
            time.sleep(0.5)
        seen = (chat([{"role": "user", "content": [{"type": "text", "text": "Which shapes are in this picture, and in which colours? One short sentence."},
                                                   {"type": "image_url", "image_url": {"url": picture()}}]}]).get("content") or "").lower()
        tool = {"type": "function", "function": {"name": "get_weather", "description": "The weather in a city", "parameters": {"type": "object", "properties": {"city": {"type": "string"}}, "required": ["city"]}}}
        ask = [{"role": "user", "content": "What is the weather in Lisbon now? Use the tool."}]
        first = chat(ask, tools=[tool])
        calls = first.get("tool_calls") or []
        called = len(calls) == 1 and calls[0]["function"]["name"] == "get_weather" and "lisbon" in calls[0]["function"]["arguments"].lower()
        after = chat(ask + [{"role": "assistant", "content": first.get("content") or "", "tool_calls": calls}, {"role": "tool", "tool_call_id": calls[0]["id"], "content": '{"celsius": 17, "sky": "rain"}'}],
                     tools=[tool]) if called else {}
        return {"picture": all(w in seen for w in ("red", "triangle", "blue")), "tool": called, "goes_on": "17" in (after.get("content") or "")}
    finally:
        for p in psutil.Process(server.pid).children(recursive=True) if server.poll() is None else []:
            p.kill()
        server.kill()
        server.wait()
        log.close()


# ---------------------------------------------------------------- the verdict

def between(x, block=1, draws=4000):
    """95 % interval of a mean: the values are drawn again and again, in blocks because neighbours depend on one another."""
    x = np.array([x[i:i + block].mean() for i in range(0, len(x) - block + 1, block)])
    i = np.random.default_rng(42).integers(0, len(x), (draws, len(x)))
    return [float(v) for v in np.quantile(x[i].mean(1), (0.025, 0.975))]


def word(low, high, least):
    """Better or worse only when the whole interval is on one side of 0 and its middle reaches `least`."""
    return "same" if low <= 0 <= high or abs(low + high) / 2 < least else "better" if low > 0 else "**worse**"


def report(results, texts, out, wanted):
    names = list(results)
    base, others = names[0], names[1:]
    lines = ["| | " + " | ".join(names + [f"{n}, verdict" for n in others]) + " |", "|---|" + "---:|" * len(names) + "---|" * len(others)]

    def row(title, cells, verdicts=()):
        lines.append(f"| {title} | " + " | ".join([*cells, *(verdicts or [""] * len(others))]) + " |")

    numbers = {n: {k: v for k, v in r.items() if k != "fidelity"} for n, r in results.items()}
    if "fidelity" in wanted and others:
        f = results[base]["fidelity"]
        for title, mode, some in (("reading", "read", READ), ("reading 120,000 tokens", "read", LONG), ("writing", "write", WRITE)):
            if not set(some) <= set(f[mode]["names"]):
                continue
            same_first, distance, verdicts = ["–"], ["–"], []
            if mode == "read":
                k, _, s = distances(texts, f["read"]["folder"], f["again"]["folder"], some)
                numbers[base].setdefault("fidelity", {})[title] = {"itself_kl": float(k.mean()), "itself_same_first": 100 * float(s.mean())}
                same_first, distance = [f"{100 * s.mean():.1f} %"], [f"{k.mean():.4f}"]
            for n in others:
                kl, loss, same = distances(texts, f[mode]["folder"], results[n]["fidelity"][mode]["folder"], some)
                low, high = between(-loss, 64)
                x = numbers[n].setdefault("fidelity", {})[title] = {
                    "positions": len(kl), "kl": float(kl.mean()), "kl_largest": float(kl.max()), "same_first": 100 * float(same.mean()), "loss": float(loss.mean()), "loss_interval": [-high, -low]}
                x["accepted"] = x["kl"] <= KL_MAX and x["same_first"] >= SAME_MIN
                same_first.append(f"{x['same_first']:.1f} %")
                distance.append(f"{x['kl']:.4f}")
                verdicts.append(word(low, high, 0.005) if x["accepted"] else "**too far**")
            row(f"Fidelity, {title}: same first choice as {base}", same_first, verdicts)
            row(f"Fidelity, {title}: distance to {base} (KL)", distance)
    runs = {n: results[n]["runs"] for n in names}
    if "facts" in wanted:
        known, nats = ({n: np.array(results[n]["facts"][k]) for n in names} for k in ("known", "nats"))
        x = {n: between(nats[base] - nats[n]) for n in others}
        for n in others:
            numbers[n]["facts"]["worse_by_nats"], numbers[n]["facts"]["interval"] = float((nats[n] - nats[base]).mean()), [-x[n][1], -x[n][0]]
        row(f"Facts known in 128,000 tokens, of {len(known[base])}", [str(known[n].sum()) for n in names], [word(*x[n], 0.0) for n in others])
        row("The same: how badly it guessed each one, nats", [f"{nats[n].mean():.3f}" for n in names])
        row(f"Facts right in its own answer, of {len(runs[base][0]['right'])}", [" and ".join(str(sum(r["right"])) for r in runs[n]) for n in names])
    if "works" in wanted:
        for k, title in (("picture", "Reads a picture"), ("tool", "Calls a tool"), ("goes_on", "Goes on with its answer"), ("avx2", "Answers on a processor without AVX-512")):
            row(title, ["yes" if results[n]["works"][k] else "**NO**" for n in names])
    if "works" in wanted or "speed" in wanted:
        row("Rewrites two files without a mistake", ["yes" if all(all(r["exact"]) for r in runs[n]) else "**NO**" for n in names])
    if "speed" in wanted:
        for k, title, more in (("read_tok_s", "Read 128,000 tokens, tok/s", 1), ("write_tok_s", "Write, tok/s", 1), ("write_t1_tok_s", "Write at temperature 1, tok/s", 1), ("write_after_tok_s", "Write after 128,000 tokens, tok/s", 1),
                               ("rewrite_tok_s", "Rewrite, tok/s", 1), ("write_joules", "Energy of the card to write 1,000 tokens, J", -1)):
            v = {n: float(np.mean([r[k] for r in runs[n]])) for n in names}
            row(title, [f"{v[n]:,.0f}" for n in names], ["same" if abs(v[n] / v[base] - 1) < 0.05 else "better" if (v[n] - v[base]) * more > 0 else "**worse**" for n in others])
    if any(runs.values()):
        row("RAM left free, at the least", [f"{min(r['free_ram_gib'] for r in runs[n]):.1f} GB" for n in names])
    table = "\n".join(lines)
    text = json.dumps({"date": time.strftime("%Y-%m-%d"), "texts": hashlib.sha256((HERE / "texts.json.gz").read_bytes()).hexdigest()[:16], "engines": numbers}, indent=1)
    text = re.sub(r"\[[^\[\]{}]*\]", lambda m: re.sub(r"\s+", " ", m[0]), text)  # each list in one line
    (out / "result.json").write_text(text, "utf8")
    (out / "result.md").write_text(table + "\n", "utf8")
    say("\n" + table + f"\n\n{out}")


def vocabulary(folder):
    """token ids -> text, from the vocab.json of the tokenizer."""
    v = {i: t for t, i in json.loads((Path(folder) / "vocab.json").read_text("utf8")).items()}
    plain = [*range(33, 127), *range(161, 173), *range(174, 256)]
    byte = {chr(b): b for b in plain} | {chr(256 + n): b for n, b in enumerate(b for b in range(256) if b not in plain)}
    return lambda ids: b"".join(bytes(byte.get(c, 63) for c in v.get(i, "")) for i in ids if i > 2).decode("utf-8", "replace")


def main():
    global TEXT
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("what", choices=("quick", "full"))
    a.add_argument("--engine", action="append", default=[], metavar="NAME=FOLDER")
    a.add_argument("--model", type=Path)
    a.add_argument("--tokenizer", type=Path, help="folder with vocab.json (default: the one of Kondor)")
    a.add_argument("--only", default=",".join(TESTS))
    a.add_argument("--resume", type=Path, metavar="FOLDER")
    o = a.parse_args()
    wanted = [x for x in o.only.split(",") if x]
    if set(wanted) - set(TESTS):
        a.error(f"--only takes {', '.join(TESTS)}")
    saved = json.loads(kondor.SAVED.read_text("utf8")) if kondor.SAVED.is_file() else {}
    if o.model:
        saved["model"] = str(o.model.resolve())
    files = model_files(saved)
    texts = json.loads(gzip.decompress((HERE / "texts.json.gz").read_bytes()))
    if not o.engine or any("=" not in x for x in o.engine):
        a.error("give the engines: --engine strata=FOLDER --engine kondor=FOLDER")
    tokenizer = o.tokenizer or kondor.words()
    TEXT = vocabulary(tokenizer)
    sys.path[:0] = [str(kondor.TERMINAL), str(kondor.TERMINAL / "tools")]
    import nemochonk_tokenizer
    words = nemochonk_tokenizer.load_dir(str(tokenizer))
    encode = lambda text: words.encode(text, parse_special=True)
    setups = [Setup(*x.split("=", 1), files) for x in o.engine]
    out = o.resume.resolve() if o.resume else WORK / time.strftime("%Y-%m-%d_%H%M%S")
    out.mkdir(parents=True, exist_ok=bool(o.resume))
    raw, began = out / "raw.json", time.time()
    results = json.loads(raw.read_text("utf8")) if raw.is_file() else {s.name: {"version": s.version, "sha256": s.sha, "runs": []} for s in setups}
    if [(s.name, s.sha) for s in setups] != [(n, r["sha256"]) for n, r in results.items()]:
        raise SystemExit(f"{out} is the test of other engines")

    def step(s, name, work):
        """Each part is saved when it ends, so that a test that is stopped can go on."""
        if name not in results[s.name]:
            results[s.name][name] = work()
            raw.write_text(json.dumps(results), "utf8")
            say(f"{s.name}: {name}  ({time.time() - began:.0f} s)")

    for s in setups:
        say(f"{s.name}: {s.version} ({s.sha})")
        if "fidelity" in wanted:
            step(s, "fidelity", lambda: fidelity(s, texts, out, o.what == "full", s is setups[0]))
        if "facts" in wanted:
            step(s, "facts", lambda: facts(s, encode, texts, out, 3 if o.what == "full" else 1))
        if "works" in wanted:
            step(s, "works", lambda: {**works(s, out, tokenizer), "avx2": old_processor(s, texts, out)})
    if set(wanted) - {"fidelity"}:
        done = sum(len(r["runs"]) for r in results.values())
        for turn, s in enumerate(setups + (setups[::-1] if o.what == "full" else [])):
            if turn < done:
                continue
            r = direct(s, texts, out, wanted, turn)
            results[s.name]["runs"].append(r)
            raw.write_text(json.dumps(results), "utf8")
            say(f"{s.name}: " + ", ".join(f"{k} {sum(v) if k == 'right' else v if isinstance(v, (list, int)) else round(v, 1)}" for k, v in r.items()) + f"  ({time.time() - began:.0f} s)")
    report(results, texts, out, wanted)


if __name__ == "__main__":
    sys.exit(main())
