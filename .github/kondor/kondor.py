"""Runs a model with Kondor through the Strata already installed on this PC. Strata's own files are not changed.

    .\\kondor.bat --model-path D:\\models\\FILE.gguf                            the download
    python kondor.py --engine build\\ncx.exe --model-path D:\\models\\FILE.gguf   your own build

The drafter (DMTP5) and the picture reader (Vision) are taken from the folder of the model. Any other option goes to `strata launch`,
for example --port 8090 or --data-dir D:\\strata. To stop it: strata launch --stop
"""
import argparse, hashlib, json, os, re, shutil, subprocess, sys
from pathlib import Path

LOCAL = Path(os.environ["LOCALAPPDATA"])
ENGINES = Path("shapes/nemochonk/engine")
READY = Path(__file__).resolve().parent / "kondor.exe"  # the one in the download
HOME = LOCAL / "Kondor/components"
# The settings of the benchmarks: a 24 GB card and 32 GB of RAM. A variable that is already set wins.
SETTINGS = {
    "NCX_EXCHANGE": "1", "NCX_RAM_IDLE_S": "300", "NCX_BATCH": "1", "NCX_C2_TPP": "0", "NCX_COPY_WINDOW": "256", "NCX_WDDM_GUARD": "1",
    "NCX_CPU_EXPERTS": "8", "NCX_CPU_MAX_PINNED": "2", "NCX_CPU_MAX_PAGEABLE": "4", "NCX_MTP_HOT_EXPERTS": "512", "STRATA_IDLE_WARMUP": "0",
}


def strata():
    base = LOCAL / "Strata"
    try:  # "strata update" leaves the newest program here
        folder = json.loads((base / "components/control/active.json").read_text("utf-8-sig"))["folder"]
        new = base / "components/control" / folder / "bin/strata.cmd"
        if new.is_file():
            return str(new)
    except (OSError, ValueError, KeyError):
        pass
    old = base / "terminal/current/bin/strata.cmd"
    if not old.is_file():
        sys.exit("Strata is not installed: https://github.com/Niko1221/Strata")
    return str(old)


def package(exe):
    """Puts the engine in a package of its own, a copy of Strata's with another executable."""
    official = sorted((LOCAL / "Strata/components" / ENGINES).glob("*-windows-x86_64-cuda-cuda13"), key=lambda p: [int(n) for n in re.findall(r"\d+", p.name.split("-")[0])])
    if not official:
        sys.exit("Start Mistral 5 Nano once with Strata, so that it downloads its engine. Kondor uses the libraries that come with it.")
    libraries = {**os.environ, "PATH": f"{official[-1]};{os.environ['PATH']}"}
    done = subprocess.run([str(exe), "--version"], capture_output=True, text=True, env=libraries)
    found = re.search(r"Kondor ([\d.]+)", done.stdout)
    if not found:
        sys.exit(f"{exe} is not Kondor, or it cannot start")
    version = found[1]
    new = HOME / ENGINES / f"{version}-windows-x86_64-cuda-cuda13"
    digest = hashlib.sha256(exe.read_bytes()).hexdigest()
    if (new / "strata-nemochonk.exe").is_file() and hashlib.sha256((new / "strata-nemochonk.exe").read_bytes()).hexdigest() == digest:
        return version
    if new.parent.exists():
        shutil.rmtree(new.parent)  # only copies of the engine live here
    shutil.copytree(official[-1], new)
    shutil.copy2(exe, new / "strata-nemochonk.exe")
    (new / "BUILD.json").write_text(json.dumps({"source": "local", "backend": "cuda", "archs": ["sm_86"]}), "utf8")
    card = json.loads((official[-1] / "engine-component.json").read_text("utf8"))
    card.update(version=version, signature=None, archs=["sm_86"], build_id="kondor-" + version)
    for f in card["files"]:
        data = (new / f["path"]).read_bytes()
        f.update(bytes=len(data), sha256=hashlib.sha256(data).hexdigest())
    (new / "engine-component.json").write_text(json.dumps(card, indent=1), "utf8")
    return version


if __name__ == "__main__":
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("--engine", type=Path, default=READY, help="the ncx.exe you built (default: the kondor.exe beside this file)")
    a.add_argument("--model-path", type=Path, required=True, help="the GGUF file")
    a.add_argument("--context", default="458752")
    a.add_argument("--conversations", type=Path, default=LOCAL / "Kondor/conversations", help="folder for the saved conversations, up to 50 GB per model")
    a, more = a.parse_known_args()
    for f in (a.engine, a.model_path):
        if not f.is_file():
            sys.exit(f"{f} does not exist")
    print("Kondor", package(a.engine.resolve()), flush=True)
    chats = a.conversations.resolve() / a.model_path.stem
    chats.mkdir(parents=True, exist_ok=True)
    env = {**SETTINGS, **os.environ, "STRATA_COMPONENTS_DIR": str(HOME), "STRATA_NO_AUTO_UPDATE": "1"}  # or Strata puts its own engine back
    engine = ["ram-gib=13", "kv=q8_0", "kv-resident=0", "vision-mode=gpu", "conversation-cache-mib=256", "conversation-cache-slots=2",
              f"conversation-spill-dir={chats}", "conversation-spill-mib=51200", "conversation-spill-persist=on"]
    sys.exit(subprocess.run([strata(), "launch", "--family", "nemochonk", "--model-path", str(a.model_path.resolve()), "--custom-label", "Kondor " + a.model_path.stem[:32],
                             "--context", a.context, "--kv", "q8_0", "--drafting", "mtp", "--vision", "cpu", *(x for s in engine for x in ("--set", s)),
                             "--vram-reserve-mib", "1792", "--tune", "skip", "--yes", "--no-tui", *more], env=env).returncode)
