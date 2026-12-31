# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Get this computer ready to make Braino! games. Safe to run again.

    Windows:        double-click tools\\game_maker\\setup-windows.cmd
    macOS, Linux:   sh tools/game_maker/setup.sh

The starter fetched the Python this runs on; everything else is here, the
same on every computer, into .game-maker/ in this repository and nowhere
else. Nothing is installed system-wide and no administrator is asked for.
It says how much it will download before it starts, prints a progress line
for every download, checks each file against a published checksum, and when
a download is cut off, running setup again carries on where it stopped.

    setup.py                the model this computer's memory suits
    setup.py --model big    Qwen3-Coder 30B-A3B instead (32 GB of memory)
    setup.py --model small  Qwen2.5-Coder 1.5B instead
    setup.py --status       what is still to download, and nothing else

What it downloads, and from where, is listed in README.md.

The same steps are the game maker's first start. Its page asks status()
what is still to download, shows the list, the sizes and the free space,
and only on the person's click calls run(), which reports each download's
progress for the page to draw as a bar. The Windows installer and the
FydeOS one (installer/fydeos/) start the page, and get the same first start.
"""

import argparse
import hashlib
import json
import re
import shutil
import sys
import tarfile
import time
import urllib.error
import urllib.request
import zipfile
from pathlib import Path
from urllib.parse import urlsplit

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import local  # noqa: E402
import model  # noqa: E402
from voice import parts  # noqa: E402

# Python packages, into this Python only, pinned with the sum of every file:
# pip takes no other.
PIP_FILE = HERE / "requirements.txt"
PIP = [line.split()[0] for line in PIP_FILE.read_text(encoding="utf-8").splitlines() if "==" in line]
PIP_MB = 45

EMSDK_ZIP = ("https://github.com/emscripten-core/emsdk/archive/refs/tags/%s.zip" % local.EMSDK_VERSION,
             217681, "2497bfad7911a4da0ae75c4240f00efa5e89f760c98a1bbcaa21747d880ac066")
EMSDK_MB = 780          # emsdk itself, then LLVM with Emscripten, Node, and on Windows a Python

# What `emsdk install 7.0.5` fetches, fetched here first and checked, because
# emsdk itself checks nothing it downloads. Each goes where emsdk looks for
# it, under the name it gives it, and EMSDK_KEEP_DOWNLOADS makes it use that
# file instead of fetching its own. A system that is not listed (macOS) has
# them fetched unchecked, and setup says so.
# Node's sums are nodejs.org's (SHASUMS256.txt of v24.19.0), Emscripten's are
# emsdk's own (bazel/revisions.bzl of 7.0.5).
EMSDK_BUILDS = "https://storage.googleapis.com/webassembly/emscripten-releases-builds/"
EMSDK_RELEASE = "0c579737e35d4ae5609d3984dbda51ac113f7dff"      # Emscripten 7.0.5
EMSDK_ARCHIVES = {
    ("Windows", "AMD64"): [
        ("deps/node-v24.19.0-win-x64.zip", "node-v24.19.0-win-x64.zip", 37304352,
         "57f71ab3652e797d84acddc79c81cc9ff1c6ddb2a1974cdb83f00fee9bff4c73"),
        ("deps/python-3.13.3-0-win-amd64.zip", "python-3.13.3-0-win-amd64.zip", 29736374,
         "6fe7a540c6b8b185780467cf7495e884ee62316ec4abb19e1c735b8a77c62465"),
        ("win/%s/wasm-binaries.zip" % EMSDK_RELEASE, "%s-wasm-binaries.zip" % EMSDK_RELEASE,
         708707816, "cbd45c9ab1c1aed470d654d9c339c3e57f5e6190773f1a151c301225b6affe73"),
    ],
    ("Linux", "x86_64"): [
        ("deps/node-v24.19.0-linux-x64.tar.xz", "node-v24.19.0-linux-x64.tar.xz", 31633904,
         "14b342e71204f811bde6153be8e04b62aef63c236fef92b55f9c83154b409647"),
        ("linux/%s/wasm-binaries.tar.xz" % EMSDK_RELEASE, "%s-wasm-binaries.tar.xz" % EMSDK_RELEASE,
         307786972, "7f9040402eddaa48a673ba1d4268a83b3271222fe6534d7d579f8607e715ebd0"),
    ],
    ("Linux", "aarch64"): [
        ("deps/node-v24.19.0-linux-arm64.tar.xz", "node-v24.19.0-linux-arm64.tar.xz", 30553480,
         "01443c1e1a29e531ccad5a46fefa6df490d2189c49f7955904aecdbb0fe86fdc"),
        ("linux/%s/wasm-binaries-arm64.tar.xz" % EMSDK_RELEASE,
         "%s-wasm-binaries-arm64.tar.xz" % EMSDK_RELEASE, 288918544,
         "d19f4fec77700404906aa4a09a423e4f703c50832ef11761afb3b55cf78758ad"),
    ],
}


def _system():
    import platform
    return platform.system(), platform.machine().replace("amd64", "AMD64")

# The three libraries the PC build pins (host/cmake/BrainoSources.cmake),
# as archives rather than git clones, so no git is needed to build.
LIBRARIES = {
    "TFT_ESPI": ("https://github.com/Bodmer/TFT_eSPI/archive/refs/tags/V2.5.43.tar.gz", 5996150,
                 "a303b432cbdb647673ce9efbb94139667a30e2739d2aeba741e3e7db8f64c8b0"),
    "ARDUINOJSON": ("https://github.com/bblanchon/ArduinoJson/archive/refs/tags/v7.4.3.tar.gz",
                    307236, "a2a8a277fc3cd0404499199bf1468682ea3688f354be0eaf6af8648366911257"),
    "MAP_N_FLAG": ("https://github.com/iamankushpandit/map-n-flag/archive/"
                   "6f516cbfcb87ccd2cacacae5329ffe185ace00ab.tar.gz", 1293253,
                   "d92c3b6575bd88e9e010804508de91388eb659a29f54e8048b9cc4598cedf170"),
}
FREETYPE = ("https://download.savannah.gnu.org/releases/freetype/freetype-2.13.2.tar.gz", 3875020,
            "1ac27e16c134a7f2ccea177faba19801131116fd682efc1f5737037c5db224b5")

DOWNLOADS = local.WORK / "downloads"
SOURCES = local.TOOLCHAIN / "src"


class Stopped(Exception):
    """Setup cannot go on. Everything already done is kept."""


# Where setup's lines and progress go: the console when setup.py is run,
# the page's log and its bar when the game maker runs it (run()).
_out = {"log": None, "progress": None}


def say(text=""):
    if _out["log"]:
        _out["log"](text)
    else:
        print(text, flush=True)


def progress(**kw):
    if _out["progress"]:
        _out["progress"](kw)


def step(n, total, text):
    say()
    say("=" * 70)
    say("Step %d of %d: %s" % (n, total, text))
    say("=" * 70)
    progress(step=n, steps=total, title=text, file=None, got=0, total=0)


def fail(text):
    raise Stopped(text)


def mb(n):
    if n < 1e6:
        return "%.0f KB" % (n / 1e3)
    return "%.0f MB" % (n / 1e6) if n < 1e9 else "%.1f GB" % (n / 1e9)


def _windows_judges():
    """On Windows, let Windows judge a site's certificate. Python looks only
    at the ones already there, and a new Windows adds each the first time one
    of its own programs needs it, so there a good site would be refused. pip,
    in the Python setup brings, carries the way to ask."""
    if not local.IS_WINDOWS:
        return None
    try:
        import ssl
        from pip._vendor import truststore
        return truststore.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
    except ImportError:
        return None


# What a site answers when it is well and will not serve just now. It is asked
# again, after as long as it says, or this long where it does not say.
BUSY = (429, 500, 502, 503, 504)
WAITS = (15, 60, 180)
LONGEST = 330           # seconds; Hugging Face counts over five minutes


def _asked_to_wait(headers):
    """The seconds a site asks for, or None: Retry-After, or the t= of the
    RateLimit header Hugging Face sends."""
    after = (headers.get("Retry-After") or "").strip()
    if after.isdigit():
        return int(after)
    t = re.search(r"\bt=(\d+)", headers.get("RateLimit") or "")
    return int(t.group(1)) if t else None


def _ask(url, have, told):
    """The site's answer, after waiting where it asks for that."""
    host = urlsplit(url).hostname
    for usual in WAITS + (None,):
        req = urllib.request.Request(url, headers={"Range": "bytes=%d-" % have} if have else {})
        try:
            return urllib.request.urlopen(req, timeout=60, context=_windows_judges())
        except urllib.error.HTTPError as e:
            if e.code not in BUSY:
                fail("%s answered %s." % (url, e))
            asked, code = _asked_to_wait(e.headers), e.code
        except OSError as e:
            fail("could not reach %s (%s). Check the internet connection." % (host, e))
        if usual is None or (asked or 0) > LONGEST:
            break
        rest = max(asked or usual, 1)
        told("%s is busy (it answered %d). It is asked again in %d seconds." % (host, code, rest))
        time.sleep(rest)
    fail("%s turned this download away (it answered %d), because too many people ask it just now or "
         "it is not well. Nothing is wrong with this computer. What is downloaded is kept: try again "
         "in an hour." % (host, code))


def fetch(url, dest, size=None, sha256=None, told=None):
    """Download url to dest, carrying on from a .part file a cut-off run left,
    with a progress line every two seconds. Checks the size and the sha256.
    told(line) is given what is said while a busy site is waited for."""
    dest = Path(dest)
    if dest.exists():
        return dest
    dest.parent.mkdir(parents=True, exist_ok=True)
    part = dest.with_name(dest.name + ".part")
    have = part.stat().st_size if part.exists() else 0
    say("Downloading %s%s" % (dest.name, " (%s)" % mb(size) if size else ""))
    say("  from %s" % url)
    r = None
    if not (size and have == size):
        if have:
            say("  carrying on from %s" % mb(have))
        r = _ask(url, have, told or (lambda line: say("  " + line)))
    if r is not None:
        if have and r.status != 206:      # the server started again from the beginning
            have = 0
        total = size or (have + int(r.headers.get("Content-Length") or 0))
        start, last, shown, got = time.time(), 0.0, 0.0, have
        progress(file=dest.name, got=got, total=total, rate=0)
        with open(part, "ab" if have else "wb") as out:
            while True:
                try:
                    block = r.read(1 << 20)
                except OSError as e:
                    fail("the download of %s stopped (%s)." % (dest.name, e))
                if not block:
                    break
                out.write(block)
                got += len(block)
                now = time.time()
                rate = (got - have) / max(now - start, 0.1)
                if now - shown > 0.5:
                    shown = now
                    progress(file=dest.name, got=got, total=total, rate=rate)
                if now - last > 2:
                    last = now
                    left = (total - got) / rate if rate and total else 0
                    say("  %s of %s (%d%%), %.1f MB/s, about %s left"
                        % (mb(got), mb(total), 100 * got // max(total, 1), rate / 1e6,
                           model._minutes(left)))
        progress(file=dest.name, got=got, total=total, rate=0)
    if size and part.stat().st_size != size:
        fail("%s is %d bytes, and should be %d."
             % (dest.name, part.stat().st_size, size))
    if sha256:
        h = hashlib.sha256()
        with open(part, "rb") as f:
            for block in iter(lambda: f.read(1 << 20), b""):
                h.update(block)
        if h.hexdigest() != sha256:
            part.unlink()
            fail("%s is not the file that was published (sha256 %s). It was deleted; "
                 "run setup again to download it afresh." % (dest.name, h.hexdigest()))
        say("  checked: sha256 %s" % sha256)
    part.replace(dest)
    return dest


def unpack(archive, into):
    into = Path(into)
    into.mkdir(parents=True, exist_ok=True)
    if str(archive).endswith(".zip"):
        with zipfile.ZipFile(archive) as z:
            z.extractall(into)
    else:
        with tarfile.open(archive) as t:
            t.extractall(into, filter="data")


def _pip_ok(spec):
    name, version = spec.split("==")
    try:
        from importlib.metadata import version as installed
        return installed(name) == version
    except Exception:
        return False


# ---- the steps --------------------------------------------------------------

def python_packages():
    missing = [s for s in PIP if not _pip_ok(s)]
    if not missing:
        say("Installed: %s" % ", ".join(PIP))
        return
    # pip's cache goes in .game-maker too: left alone it is the user's own
    # (%LOCALAPPDATA%\pip, ~/.cache/pip), which is outside this repository.
    env = dict(local.tool_env(), PIP_CACHE_DIR=str(local.WORK / "pip-cache"))
    code, _ = local.run([sys.executable, "-m", "pip", "install", "--progress-bar", "on",
                         "--disable-pip-version-check", "--no-warn-script-location",
                         "--require-hashes", "-r", str(PIP_FILE)],
                        say, env=env)
    if code != 0:
        fail("the Python packages did not install. The lines above say why.")


def _emsdk_done():
    """Installed and activated: emsdk's config is written, its Emscripten
    says it is this version, and its Node is there."""
    version = local.EMSDK / "upstream" / "emscripten" / "emscripten-version.txt"
    return ((local.EMSDK / ".emscripten").exists() and version.exists()
            and version.read_text().strip().strip('"') == local.EMSDK_VERSION
            and local.node() is not None)


def emsdk():
    if _emsdk_done():
        say("Emscripten %s is installed." % local.EMSDK_VERSION)
        return
    if not (local.EMSDK / "emsdk.py").exists():
        url, size, sha = EMSDK_ZIP
        z = fetch(url, DOWNLOADS / ("emsdk-%s.zip" % local.EMSDK_VERSION), size, sha)
        tmp = local.TOOLCHAIN / "emsdk-unpack"
        shutil.rmtree(tmp, ignore_errors=True)
        unpack(z, tmp)
        shutil.rmtree(local.EMSDK, ignore_errors=True)
        next(tmp.iterdir()).replace(local.EMSDK)
        shutil.rmtree(tmp, ignore_errors=True)
    archives = EMSDK_ARCHIVES.get(_system(), [])
    kept = local.EMSDK / "downloads"
    if archives:
        say("Emscripten's compiler, Node and the rest, each checked before emsdk unpacks it:")
        for path, name, size, sha in archives:
            fetch(EMSDK_BUILDS + path, kept / name, size, sha)
    else:
        say("No checksums are kept here for Emscripten's parts on %s %s, so emsdk fetches "
            "them itself, unchecked." % _system())
    say("emsdk now installs Emscripten %s (its own lines follow; what it already has, it skips)."
        % local.EMSDK_VERSION)
    env = local.tool_env()
    if archives:
        env["EMSDK_KEEP_DOWNLOADS"] = "1"
    for verb in ("install", "activate"):
        code, _ = local.run([sys.executable, str(local.EMSDK / "emsdk.py"), verb,
                             local.EMSDK_VERSION], say, cwd=local.EMSDK, env=env)
        if code != 0:
            fail("emsdk %s did not finish." % verb)
    for _path, name, _size, _sha in archives:          # unpacked now: 780 MB back
        (kept / name).unlink(missing_ok=True)


def libraries():
    for name, (url, size, sha) in LIBRARIES.items():
        dest = SOURCES / name.lower()
        if dest.exists():
            say("%s is unpacked." % name)
            continue
        a = fetch(url, DOWNLOADS / (name.lower() + ".tar.gz"), size, sha)
        tmp = SOURCES / (name.lower() + "-unpack")
        shutil.rmtree(tmp, ignore_errors=True)
        unpack(a, tmp)
        next(tmp.iterdir()).replace(dest)
        shutil.rmtree(tmp, ignore_errors=True)


def ftraster():
    """FreeType built from source to WebAssembly, for the language tables:
    tools/gen_lang.py and tools/game_maker/ftraster/ftraster.c say why."""
    js = local.WORK / "build" / "ftraster" / "ftraster.js"
    if js.exists():
        say("The glyph rasteriser is built.")
        return
    src = SOURCES / "freetype-2.13.2"
    if not src.exists():
        a = fetch(FREETYPE[0], DOWNLOADS / "freetype-2.13.2.tar.gz", FREETYPE[1], FREETYPE[2])
        unpack(a, SOURCES)
    build = js.parent
    code, _ = local.run(["emcmake", "cmake", "-S", HERE / "ftraster", "-B", build, "-G", "Ninja",
                         "-DCMAKE_BUILD_TYPE=Release", "-DFREETYPE_SOURCE=%s" % src.as_posix()],
                        say)
    if code == 0:
        code, _ = local.run(["cmake", "--build", build], say)
    if code != 0:
        fail("the glyph rasteriser did not build. The lines above say why.")


def llama():
    if model.server_exe():
        say("llama.cpp %s is installed." % model.LLAMA_TAG)
        return
    own = parts.own_llama()
    if own:
        archive = parts.own_llama_archive()
        if not archive:
            say(parts.no_writing_model())
            return
        name, size, sha = own["file"], own["size"], own["sha256"]
        if isinstance(archive, Path):
            if hashlib.sha256(archive.read_bytes()).hexdigest() != sha:
                fail("%s is not the file that was made for this computer." % name)
        else:
            archive = fetch(archive, DOWNLOADS / name, size, sha)
        unpack(archive, local.RUNTIME / "llama")
    else:
        build = model.llama_build()
        if not build:
            fail("llama.cpp publishes no build for this computer.")
        name, size, sha = build
        url = "https://github.com/ggml-org/llama.cpp/releases/download/%s/%s" % (model.LLAMA_TAG, name)
        unpack(fetch(url, DOWNLOADS / name, size, sha), local.RUNTIME / "llama")
    exe = model.server_exe()
    if not exe:
        fail("llama-server is not in %s." % name)
    if not local.IS_WINDOWS:
        exe.chmod(0o755)


def the_model(key):
    if parts.no_writing_model():
        return                              # a gigabyte that nothing here could run
    m = model.MODELS[key]
    fetch(model.HF % (m["repo"], m["file"]), model.model_path(key), m["size"], m["sha256"])
    model.CHOICE_FILE.write_text(json.dumps({"model": key}) + "\n")


def first_build():
    """The PC build that runs games from a card, where this computer can
    make one. Setup does not fail without it: a game is still written,
    compiled and read, and only the step that opens it on every shape of
    console is left out (README.md, "What is not done")."""
    import card
    import host
    if not card.find_clang():
        fail("no compiler that can make a card game was found after installing Emscripten.")
    say("The compiler for games: %s" % card.find_clang())
    if host.program():
        say("The PC build with card games is there.")
        return
    if not host.can_build():
        say("This computer has no C++ compiler and SDL2 to make the PC build with, so games "
            "will be opened in the game maker's own player alone.")
        return
    say("Building Braino! for this PC, with card games (several minutes the first time)...")
    ok, _ = host.build(say)
    if not ok:
        say("The PC build did not finish; the lines above say why. Games will be opened "
            "in the game maker's own player alone until it does.")


def plan(key):
    """(what, bytes, where from) for every download still to do."""
    todo = []
    if not all(_pip_ok(s) for s in PIP):
        todo.append(("Python packages: CMake, Ninja, Pillow, uharfbuzz", PIP_MB * 1e6,
                     "pypi.org"))
    if not _emsdk_done():
        todo.append(("Emscripten %s, with its compiler and Node" % local.EMSDK_VERSION,
                     EMSDK_MB * 1e6, "github.com, storage.googleapis.com"))
    lib = sum(s for n, (_u, s, _h) in LIBRARIES.items() if not (SOURCES / n.lower()).exists())
    if lib:
        todo.append(("TFT_eSPI, ArduinoJson, map-n-flag", lib, "github.com"))
    if not (local.WORK / "build" / "ftraster" / "ftraster.js").exists():
        todo.append(("FreeType 2.13.2 source", FREETYPE[1], "download.savannah.gnu.org"))
    if parts.no_writing_model():
        return todo
    if not model.server_exe() and model.llama_build():
        own = parts.own_llama()
        todo.append(("llama.cpp %s" % model.LLAMA_TAG, own["size"] if own else model.llama_build()[1],
                     "github.com"))
    path = model.model_path(key)
    if not path.exists():
        part = path.with_name(path.name + ".part")
        done = part.stat().st_size if part.exists() else 0
        todo.append((model.describe(key), model.MODELS[key]["size"] - done, "huggingface.co"))
    return todo


def status(key=None):
    """What the first start shows before anything is downloaded: what is still
    to come, from where, how big, and whether there is room for it."""
    mach = local.machine()
    key = key or model.choose(mach["ram_gb"])
    todo = plan(key)
    total = sum(n for _w, n, _f in todo)
    local.WORK.mkdir(parents=True, exist_ok=True)
    free = shutil.disk_usage(str(local.WORK)).free
    need = room_needed(todo)
    return {"ready": not todo, "key": key, "model": model.describe(key),
            "todo": [{"what": w, "bytes": n, "size": mb(n), "from": f} for w, n, f in todo],
            "total": total, "total_size": mb(total), "free": free, "free_size": mb(free),
            "room": free >= need, "needs_size": mb(need)}


def room_needed(todo):
    """Disk space the downloads take once unpacked. The model is one file and
    is not unpacked; the rest unpacks to about three times its download
    (Emscripten's 780 MB became 2 GB). Measured on Windows: 6.9 GB in all
    for the 7B model, where this says 7.3."""
    model_bytes = sum(n for _w, n, f in todo if f == "huggingface.co")
    return model_bytes + 3 * (sum(n for _w, n, _f in todo) - model_bytes)


def _steps(key):
    return [("Python packages", python_packages), ("Emscripten, the compiler", emsdk),
            ("The libraries the build pins", libraries), ("The glyph rasteriser", ftraster),
            ("llama.cpp, which runs the model", llama), ("The model", lambda: the_model(key)),
            ("The compiler for games, and Braino! for this PC", first_build)]


def run(key, log, report=None):
    """Every step, for the game maker's first start: lines to log(), and to
    report() a dict saying which step it is on and how far its download has
    got. Returns {"ok": ...}; a step that stops says why, and everything
    already done is kept, so starting again carries on."""
    _out["log"], _out["progress"] = log, report
    try:
        if not status(key)["room"]:
            fail("there is not enough free disk space.")
        steps = _steps(key)
        for n, (title, fn) in enumerate(steps, 1):
            step(n, len(steps), title)
            fn()
        say("Ready. Model: %s." % model.describe(key))
        return {"ok": True, "step": "ready"}
    except Stopped as e:
        say("SETUP STOPPED: %s" % e)
        say("Start it again to carry on. Everything already done is kept.")
        return {"ok": False, "step": "ready", "why": str(e)}
    finally:
        _out["log"], _out["progress"] = None, None


def main():
    ap = argparse.ArgumentParser(description="Set up the Braino! game maker.")
    ap.add_argument("--model", choices=sorted(model.MODELS), help="which model to use")
    ap.add_argument("--yes", action="store_true", help="do not wait for Enter before downloading")
    ap.add_argument("--compiler", action="store_true",
                    help="fetch Emscripten alone, the compiler games are built with (CI's tests)")
    ap.add_argument("--status", action="store_true",
                    help="say what is still to download, download nothing")
    opts = ap.parse_args()
    if local.INSTALLED and opts.status:
        # The talking page needs nothing more; its voice is asked for there.
        from voice import parts
        voice = sum(m["bytes"] for m in parts.missing("voice"))
        say("The game maker is ready to open, and works without the internet.")
        if voice:
            say("To hear and to speak it needs %s more, fetched only when the adult asks for it on its page." % mb(voice))
        return 0
    if opts.compiler:
        try:
            emsdk()
        except Stopped as e:
            sys.exit("SETUP STOPPED: %s" % e)
        return

    mach = local.machine()
    key = opts.model or model.choose(mach["ram_gb"])
    say("Braino! game maker setup")
    say("This computer: %s, %s processors, %s GB of memory."
        % (mach["system"], mach["cpus"], mach["ram_gb"]))
    say("The model: %s." % model.describe(key))
    if key == "big" and (mach["ram_gb"] or 0) < 30:
        say("  This computer has less memory than the big model needs; it will be very slow.")

    s = status(key)
    if s["todo"]:
        say()
        say("Still to download:")
        for t in s["todo"]:
            say("  %-60s %8s  from %s" % (t["what"], t["size"], t["from"]))
        say("  %-60s %8s" % ("In all, about", s["total_size"]))
        say("Free space here: %s; unpacked, it needs about %s." % (s["free_size"], s["needs_size"]))
    elif opts.status:
        say("Nothing is left to download.")
    if opts.status:
        return 0
    try:
        if s["todo"]:
            if not s["room"]:
                fail("there is not enough free disk space.")
            if not opts.yes and sys.stdin and sys.stdin.isatty():
                input("Press Enter to start, or close this window to stop. ")
        steps = _steps(key)
        for n, (title, fn) in enumerate(steps, 1):
            step(n, len(steps), title)
            fn()
    except Stopped as e:
        say()
        say("SETUP STOPPED: %s" % e)
        say("Run setup again to carry on. Everything already done is kept.")
        return 1
    say()
    say("Ready. Model: %s." % model.describe(key))
    say("Start the game maker with %s" % (
        "the Start menu's Braino! Game Maker" if local.INSTALLED and local.IS_WINDOWS else
        "Braino! Game Maker in the launcher" if local.INSTALLED else
        "tools\\game_maker\\start-windows.cmd (double-click it)" if local.IS_WINDOWS
        else "sh tools/game_maker/start.sh"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
