"""Kondor: a double click on Kondor.bat prepares what is missing, starts the model and opens the chat page. Closing the window stops it.

  Kondor.bat                      find or download the model, and start
  Kondor.bat --model FILE.gguf    use this file (it is remembered)
  Kondor.bat --port 8090          another port (it is remembered)
  Kondor.bat --opencode           also add Kondor to OpenCode
  Kondor.bat --no-browser         do not open the chat page

Everything it writes is in %LOCALAPPDATA%\\Kondor: NVIDIA's libraries, the model, the saved conversations and settings.json.
"""
import argparse, hashlib, json, os, shutil, socket, subprocess, sys, time, urllib.request, webbrowser, zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
TERMINAL = next((p for p in (HERE / "terminal", HERE.parents[1] / "terminal") if p.is_dir()), HERE)  # in the download, in the repository
HOME = Path(os.environ["LOCALAPPDATA"]) / "Kondor"
SAVED = HOME / "settings.json"
OPENCODE = Path.home() / ".config/opencode"
HF = "https://huggingface.co/{}/resolve/main/{}"
MODEL = ("NemoChonk-Nano-95B-A7B-Preview-GSQ-RCO-IQ3_XXS.gguf", 37009231456, "2cf406d8e2e4d1ac09012c77a5e47a0933ff91d2a80b174dffa053b067285276", "ISTA-DASLab/NemoChonk-Nano-95B-A7B-Preview-GSQ-RCO-GGUF")
DRAFTER = ("NemoChonk-Nano-95B-A7B-DMTP5.strata", 1075544064, "af6e03223b72cf7533fee38bd378751f35c94bb081b6051ea75d68ab227aa86a", "strata-engine/NemoChonk-Nano-95B-A7B-Preview-Strata")
PICTURES = ("NemoChonk-Nano-95B-A7B-Vision.strata", 1742110720, "61441ddcea8bba6e78495407f3e85ce6b2d04b9c15a16012b664d32c4b7259bf", "strata-engine/NemoChonk-Nano-95B-A7B-Preview-Strata")
# A better drafter, by RedHatAI with the method of Z Lab. The engine reads it packed in 4 bits; that of Strata stays for the model files that cannot use it
DRAFTS = ("NemoChonk-Nano-95B-A7B-DFlash2-RedHatAI-Q4.pack", 478960640)
DRAFTS_FROM = "https://huggingface.co/RedHatAI/NemoChonk-Nano-95B-A7B-Preview-speculator.dflash2/resolve/1c392949825fbed5ca5d949e6b348f065fa1eeb2/"
DRAFTS_PARTS = (("config.json", 2036, "7bda0c4c9401d51db51cb60dc8e8496a76ee57a70e799dbfe6db653ef04b86cf"),
                ("model.safetensors", 978000792, "2cb835e0285a14c15e402f7baeb5b9967b6325f29f1869d330f3f13c341bc0f0"))
WORDS = ("tokenizer/tokenizer.json", 22176222, "d1a79d6979bfe8037c6ef5cb42812ce9e0740261cdcdcd3e42e6e0d7d81547e3", "strata-engine/NemoChonk-Nano-95B-A7B-Preview-Strata")
# NVIDIA's own package, from PyPI: only these two libraries are taken out of it
CUBLAS = ("https://files.pythonhosted.org/packages/f3/91/bda39230b7a4c102bb724c21b50823efc63544490a885fea0b604911c0ab/nvidia_cublas-13.0.2.14-py3-none-win_amd64.whl",
          401887280, "5f7a90456b1392db60e28719547ba6e00696bfa81304b6887cf287f9edf2c1d7")
DLLS = ("cublas64_13.dll", "cublasLt64_13.dll")
NAME = "mistral-5-nano"
NEEDS = 41  # GB that Windows has to promise: 22 for the card, 13 for the experts in RAM and the 6 that the engine leaves free
ENGINE = "strata-nemochonk.exe"  # Strata's server knows the engine by this name
# The settings of the benchmarks: a 24 GB card and 32 GB of RAM. An environment variable that is already set wins.
SETTINGS = {
    "NCX_EXCHANGE": "1", "NCX_RAM_IDLE_S": "300", "NCX_BATCH": "1", "NCX_C2_TPP": "0", "NCX_COPY_WINDOW": "256", "NCX_WDDM_GUARD": "1",
    "NCX_CPU_EXPERTS": "8", "NCX_CPU_SHORT_T": "2048", "NCX_CPU_MAX_PINNED": "2", "NCX_CPU_MAX_PAGEABLE": "4", "NCX_MTP_HOT_EXPERTS": "512", "STRATA_IDLE_WARMUP": "0",
}


def say(*text):
    print(*text, flush=True)


def stop(text):
    say("\n" + text)
    sys.exit(1)


def ask(text):
    try:
        return input(text).strip().strip('"')
    except EOFError:
        stop("There is nobody to answer: run Kondor.bat in a window.")


def write(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, indent=1), "utf8")


def check_pc():
    try:
        out = subprocess.run(["nvidia-smi", "--query-gpu=name,compute_cap,memory.total,driver_version", "--format=csv,noheader,nounits"], capture_output=True, text=True).stdout
        cards = [[x.strip() for x in line.split(",")] for line in out.strip().splitlines()]
        name, cap, mib, driver = cards[0]
    except (OSError, IndexError, ValueError):
        stop("No NVIDIA card was found. Is its driver installed? https://www.nvidia.com/drivers")
    say(f"Card: {name}, {round(int(mib) / 1024)} GB")
    if not cap.startswith("8.") or float(cap) < 8.6 or int(mib) < 23000:
        stop("Kondor is made for RTX 30 cards with 24 GB. For this one:\n"
             "  antchonk, RTX 30, 40 and 50 from 8 GB   https://github.com/Makdok/antchonk\n  Strata, many cards and models           https://github.com/Niko1221/Strata")
    if cap != "8.6":
        say("Note: nobody has tried Kondor on this card yet. Please tell how it goes: https://github.com/doplerer/kondor/issues")
    if int(driver.split(".")[0]) < 580:
        stop(f"The NVIDIA driver is {driver}, and 580 or newer is needed: https://www.nvidia.com/drivers")
    import psutil
    ram = psutil.virtual_memory()
    if ram.total < 30 * 2**30:
        say(f"Note: this PC has {ram.total / 2**30:.0f} GB of RAM. Kondor is made for 32, and it will be slower.")
    elif ram.available < 15 * 2**30:
        say(f"Note: only {ram.available / 2**30:.0f} GB of RAM are free. Close the browser or the games if it is slow.")


def promised_memory():
    """The bytes Windows can still promise to programs: what is left of the RAM and the page files, and what those files may grow, counted as Strata does (platform/commit.hpp)."""
    import ctypes, winreg
    import psutil
    numbers = (ctypes.c_ulonglong * 8)()  # MEMORYSTATUSEX: two 32-bit fields, then the total and free RAM, and the total and free promise
    ctypes.cast(numbers, ctypes.POINTER(ctypes.c_ulong))[0] = ctypes.sizeof(numbers)
    ctypes.windll.kernel32.GlobalMemoryStatusEx(numbers)
    free = numbers[4]
    with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"SYSTEM\CurrentControlSet\Control\Session Manager\Memory Management") as key:
        files = winreg.QueryValueEx(key, "PagingFiles")[0]
    for line in files:  # "path [first MB, most MB]"; without sizes, or with 0 0, Windows manages it
        path, *sizes = line.split(" ") if line.strip() else [""]
        drive = (os.environ["SystemDrive"] if path.startswith("?") else path[:2]) + "\\"
        if not os.path.isdir(drive):
            continue
        disk = psutil.disk_usage(drive)
        now = next((x.stat().st_size for x in os.scandir(drive) if x.name.lower() == "pagefile.sys"), 0)
        most = int(sizes[-1]) * 2**20 if sizes and int(sizes[-1]) else min(max(3 * numbers[1], 4 * 2**30), disk.total // 8)
        free += min(max(most - now, 0), max(disk.free - disk.total // 10, 0))
    return free


def check_promised_memory():
    """Windows counts the card too. Without room for everything the engine keeps fewer experts in RAM, and only says so in its log."""
    try:
        free = promised_memory() / 2**30
    except (OSError, ValueError, IndexError):
        return
    if free < NEEDS:
        import psutil
        size = -(-(psutil.swap_memory().total / 2**30 + NEEDS - free + 2) // 4) * 4  # with 2 GB to spare, in steps of 4
        say(f"Note: Windows can only promise {free:.0f} GB more of memory, and Kondor needs about {NEEDS}. It will use less RAM and write more slowly.\n"
            "  Close other programs, or make the page file larger: press Windows + R and open  SystemPropertiesPerformance  > Advanced > Virtual memory > Change.\n"
            f"  There, choose Custom size, {size * 1024:.0f} MB in both boxes, press Set, and restart the PC. It takes that room on the disk.")


def download(url, to, size, sha):
    """Goes on from where it stopped, and is only given its name once it is the published file."""
    to.parent.mkdir(parents=True, exist_ok=True)
    part = to.with_name(to.name + ".part")
    have = lambda: part.stat().st_size if part.exists() else 0
    if shutil.disk_usage(to.parent).free < size - have() + 2 * 2**30:
        stop(f"There is no room for {to.name} in {to.parent}: it takes {size / 1e9:.1f} GB.")
    say(f"\nDownloading {to.name}, {f'{size / 1e9:.1f} GB' if size > 1e9 else f'{size / 1e6:.0f} MB'}. You can close this window and go on later.")
    tries = 0
    while have() < size:
        before = have()
        subprocess.run(["curl.exe", "-L", "--fail", "--connect-timeout", "30", "--speed-limit", "1000", "--speed-time", "60", "-C", "-", "-o", str(part), url])
        tries = 0 if have() > before else tries + 1
        if tries == 5:
            stop("The download does not go on. Open Kondor again later: it goes on from where it stopped.")
        if have() < size:
            time.sleep(3)
    say("Checking it...")
    with open(part, "rb") as f:
        good = part.stat().st_size == size and hashlib.file_digest(f, "sha256").hexdigest() == sha
    if not good:
        part.unlink()
        stop(f"{to.name} is not the published file, so it was deleted. Open Kondor again to download it.")
    part.replace(to)


def libraries():
    folder = HOME / "nvidia"
    if not all((folder / d).is_file() for d in DLLS):
        wheel = folder / "cublas.whl"
        if not wheel.is_file():
            download(CUBLAS[0], wheel, CUBLAS[1], CUBLAS[2])
        with zipfile.ZipFile(wheel) as z:
            for n in z.namelist():
                if n.rsplit("/", 1)[-1] in DLLS:
                    with z.open(n) as a, open(folder / "new", "wb") as b:
                        shutil.copyfileobj(a, b, 2**20)
                    (folder / "new").replace(folder / n.rsplit("/", 1)[-1])
        wheel.unlink()
    return folder


def find(item, folders):
    for folder in folders:
        for base, _, names in os.walk(folder):
            p = Path(base) / item[0]
            if item[0] in names and p.stat().st_size == item[1]:
                return p


def drafts(beside):
    """The DFlash2 drafter: downloaded once, and packed as the engine reads it."""
    done = find(DRAFTS, [beside, HOME / "models"])
    if done:
        return done
    done, parts = HOME / "models" / DRAFTS[0], HOME / "models/dflash2"
    for name, size, sha in DRAFTS_PARTS:
        if not (parts / name).is_file():
            download(DRAFTS_FROM + name, parts / name, size, sha)
    say("\nPreparing the drafter, once...")
    sys.path[:0] = [str(TERMINAL / "tools")]
    import dflash2_pack
    new = done.with_name(done.name + ".new")
    dflash2_pack.pack(str(parts / "model.safetensors"), str(parts / "config.json"), str(new), say=lambda *_: None, q4=True)
    new.replace(done)
    shutil.rmtree(parts)
    return done


def model_files(saved):
    """The model, its drafter, its picture reader and its DFlash2 drafter. A model that another program already downloaded is used where it is."""
    model = Path(saved["model"]) if saved.get("model") else None
    if model and not model.is_file():
        say(f"{model} is not there any more.")
        model = None
    if not model:
        user = Path.home()
        usual = [HOME / "models", HOME.parent / "Strata", user / ".lmstudio/models", user / ".cache/huggingface/hub", user / "Downloads"]
        model = find(MODEL, usual)
        if model:
            say(f"The model was already on this PC: {model}")
        else:
            say(f"\nThe model, Mistral 5 Nano 95B, is not on this PC yet. With its companions it takes 41 GB, better on an NVMe SSD.\n"
                f"  Press Enter to download it to {HOME / 'models'}\n  or type another folder, or the path of the .gguf file if you already have it.")
            answer = ask("> ")
            place = Path(answer) if answer else HOME / "models"
            if place.suffix.lower() == ".gguf":
                if not place.is_file():
                    stop(f"{place} does not exist.")
                model = place
            else:
                model = find(MODEL, [place]) or place / MODEL[0]
                if not model.is_file():
                    download(HF.format(MODEL[3], MODEL[0]), model, MODEL[1], MODEL[2])
    model = model.resolve()
    files = [model]
    for item in (DRAFTER, PICTURES):
        p = model.parent / item[0]
        if not p.is_file():
            p = find(item, [HOME / "models"]) or HOME / "models" / item[0]
        if not p.is_file():
            download(HF.format(item[3], item[0]), p, item[1], item[2])
        files.append(p)
    files.append(drafts(model.parent))
    for p in files:
        try:
            str(p).encode("mbcs", "strict")
        except UnicodeEncodeError:
            stop(f"The engine cannot open a path with these letters: {p}\nMove the model to a folder with a plain name.")
    return files


def words():
    """The tokenizer, prepared as Strata does it."""
    folder = HOME / "tokenizer"
    if not (folder / "chat_template.jinja").is_file():  # the last one written
        original = HOME / "tokenizer.original.json"
        if not original.is_file():
            download(HF.format(WORDS[3], WORDS[0]), original, WORDS[1], WORDS[2])
        sys.path[:0] = [str(TERMINAL), str(TERMINAL / "tools")]
        import nemochonk_tokenizer
        nemochonk_tokenizer.convert_files(original, TERMINAL / "data/nemochonk-chat_template.jinja", folder)
        original.unlink()
    return folder


def answers(port, path="/health"):
    try:
        with urllib.request.urlopen(f"http://127.0.0.1:{port}{path}", timeout=2) as r:
            return json.load(r)
    except (OSError, ValueError):
        return {}


def ours(port):
    return any(m.get("id") == NAME for m in answers(port, "/v1/models").get("data", []))


def add_to_opencode(port, context):
    """Adds Kondor to OpenCode's own settings, and changes nothing else in them."""
    file = OPENCODE / "opencode.json"
    sys.path.insert(0, str(TERMINAL))
    from strata_cli.launch import harness
    new = json.loads(harness.opencode_file(harness.Target(url=f"http://127.0.0.1:{port}", key="kondor", model=NAME, context=context, vision=True)))["providers"]["strata"]
    new["name"], new["models"][NAME]["name"] = "Kondor", "Mistral 5 Nano"
    try:
        settings = json.loads(file.read_text("utf8")) if file.is_file() else {"$schema": "https://opencode.ai/config.json"}
        settings.setdefault("providers", {})["kondor"] = new
        text = json.dumps(settings, indent=2, ensure_ascii=False)
    except (ValueError, AttributeError, TypeError):
        write(HOME / "opencode-kondor.json", {"providers": {"kondor": new}})
        return say(f"OpenCode's settings have comments, so they were not changed. Add this yourself: {HOME / 'opencode-kondor.json'}")
    if file.is_file():
        shutil.copy2(file, HOME / "opencode-before-kondor.json")
    file.parent.mkdir(parents=True, exist_ok=True)
    file.write_text(text, "utf8")
    say("Added to OpenCode: choose Mistral 5 Nano (Kondor) in its list of models. Kondor has to be open.")


def free(port):
    with socket.socket() as s:
        return s.connect_ex(("127.0.0.1", port)) != 0


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("--model", type=Path)
    a.add_argument("--port", type=int)
    a.add_argument("--opencode", action="store_true")
    a.add_argument("--no-browser", action="store_true")
    a.add_argument("--engine", type=Path, default=HERE / "engine" / ENGINE, help="another ncx.exe, for those who build it")
    a = a.parse_args()
    if a.model and not a.model.is_file():
        stop(f"{a.model} does not exist.")
    if not a.engine.is_file():
        stop(f"The engine is not in {a.engine}. Take the zip from https://github.com/doplerer/kondor/releases/latest, or give yours with --engine.")
    saved = json.loads(SAVED.read_text("utf8")) if SAVED.is_file() else {}
    port = a.port or saved.get("port", 8090)
    if ours(port):
        say(f"Kondor is already running: http://127.0.0.1:{port}")
        if not a.no_browser:
            webbrowser.open(f"http://127.0.0.1:{port}")
        return 0
    if not free(port):
        stop(f"Another program uses port {port}. Choose another one, for example: .\\Kondor.bat --port {port + 1}")

    engine = a.engine.resolve()
    if engine.name != ENGINE:
        HOME.mkdir(parents=True, exist_ok=True)
        engine = Path(shutil.copy2(engine, HOME / ENGINE))
    check_pc()
    nvidia = libraries()
    if a.model:
        saved["model"] = str(a.model.resolve())
    model, drafter, pictures, dflash2 = model_files(saved)
    context = saved.get("context", 458752)
    saved.update(model=str(model), port=port, context=context)
    saved.setdefault("conversations", str(HOME / "conversations"))
    saved.setdefault("conversations_gib", 50)
    write(SAVED, saved)

    tokenizer = words()
    chats = Path(saved["conversations"]) / model.stem  # the engine tells two variants of a model apart only by this folder
    chats.mkdir(parents=True, exist_ok=True)
    options = ["--dmtp5", str(drafter), "--dflash2", str(dflash2), "--vision", str(pictures), "--vision-mode", "gpu", "--ram-gib", "13", "--kv", "q8_0", "--kv-resident", "0",
               "--conversation-cache-mib", "256", "--conversation-cache-slots", "2", "--conversation-spill-dir", str(chats),
               "--conversation-spill-mib", str(saved["conversations_gib"] * 1024), "--conversation-spill-persist", "--vram-reserve-mib", "1792"]
    logs = HOME / "logs"
    write(HOME / "server.json", {
        "arch": "nemochonk", "family": "nemochonk", "exe": str(engine), "cwd": str(HOME), "log": str(logs / "engine.log"), "tokenizer": str(tokenizer),
        "model_name": NAME, "display_name": "Mistral 5 Nano (Kondor)", "nemochonk_dmtp5": str(drafter), "nemochonk_vision": str(pictures), "nemochonk_vision_device": "cpu",  # "gpu" would hold 1.9 GB of the card
        "lib_dirs": [str(nvidia)], "drafting": "mtp", "gpu": 0, "sampling": {"temperature": 1.0, "top_p": 1.0, "min_p": 0.005},
        "args": ["--model", str(model), "--ctx", str(context)] + options, "user_args": options})
    logs.mkdir(exist_ok=True)
    env = {**SETTINGS, **os.environ, "PATH": f"{nvidia};{os.environ['PATH']}", "LOCALAPPDATA": str(HOME / "server")}  # away from an installed Strata
    if a.opencode or ("opencode" not in saved and OPENCODE.is_dir() and ask("\nOpenCode is on this PC. Add Kondor to its models? [Y/n] ").lower() in ("", "y", "yes", "s", "si", "sí")):
        add_to_opencode(port, context)
    saved["opencode"] = True  # asked once
    write(SAVED, saved)
    check_promised_memory()
    say("\nLoading the model, about 20 seconds...")
    began = time.time()
    with open(logs / "server.log", "w", encoding="utf8") as log:
        server = subprocess.Popen([sys.executable, "-X", "utf8", "-I", "-B", str(TERMINAL / "serve/server.py"), "--engine", "strata", "--config", str(HOME / "server.json"),
                                   "--host", "127.0.0.1", "--port", str(port), "--no-api-key", "--offline"], stdout=log, stderr=log, stdin=subprocess.DEVNULL, env=env)
    try:
        while not answers(port).get("loaded"):
            if server.poll() is not None:
                last = [x for f in ("server.log", "engine.log") if (logs / f).is_file() for x in (logs / f).read_text("utf8", "replace").splitlines()[-8:]]
                stop("It could not start:\n  " + "\n  ".join(last) + f"\n\nThe whole story is in {logs}. To ask for help: https://github.com/doplerer/kondor/issues")
            time.sleep(0.5)
        url = f"http://127.0.0.1:{port}"
        say(f"Ready in {time.time() - began:.0f} s.\n\n  Chat        {url}\n  Your apps   {url}/v1   (model: {NAME}, no key)\n\nClose this window to stop Kondor.")
        if not a.no_browser:
            webbrowser.open(url)
        code = server.wait()
        stop(f"The model stopped by itself (code {code}). The reason is in {logs}.") if code else None
    except KeyboardInterrupt:
        say("Stopping...")
        server.wait()
    return 0


if __name__ == "__main__":
    sys.exit(main())
