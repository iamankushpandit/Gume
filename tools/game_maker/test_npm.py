# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The npm package, built and used the way a person does: with npx.

    python tools/game_maker/test_npm.py            nothing is downloaded: this
                                                   Python stands in for the pinned one
    python tools/game_maker/test_npm.py --fetch    the pinned Python is fetched

npm runs offline with a cache of its own, so this also shows that the package
needs nothing from the registry. Skipped where there is no Node.
"""

import json
import os
import shutil
import socket
import subprocess
import sys
import tarfile
import tempfile
import time
import urllib.request
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "installer"))
import ask_page  # noqa: E402

HERE = Path(__file__).resolve().parent
WINDOWS = os.name == "nt"
FETCH = "--fetch" in sys.argv
MADE = sys.argv[sys.argv.index("--made") + 1] if "--made" in sys.argv else None   # installer/made.py's folder


def lend_python(home):
    """This Python where the pinned one would be."""
    runtime = home / ".game-maker" / "runtime"
    runtime.mkdir(parents=True)
    if WINDOWS:
        subprocess.run(["cmd", "/c", "mklink", "/J", str(runtime / "python"), sys.base_prefix],
                       check=True, stdout=subprocess.DEVNULL, stdin=subprocess.DEVNULL)
    else:
        (runtime / "python" / "bin").mkdir(parents=True)
        (runtime / "python" / "bin" / "python3").symlink_to(sys.executable)


def take_python_back(home):
    """The link alone, before anything is deleted round it."""
    if WINDOWS and not FETCH:
        os.rmdir(home / ".game-maker" / "runtime" / "python")


def main():
    if not (HERE.parent.parent / ".git").exists():
        print("skipped: the package is built from the repository, and this is an installed copy")
        return 0
    npx = shutil.which("npx")
    assert npx or not FETCH, "there is no Node to try the package with"
    if not npx:
        print("skipped: there is no Node here")
        return 0
    work = Path(tempfile.mkdtemp())
    home = work / "a home with spaces"
    with socket.socket() as free:       # another copy of this test may run beside it
        free.bind(("127.0.0.1", 0))
        port = str(free.getsockname()[1])
    env = dict(os.environ, BRAINO_GAME_MAKER_HOME=str(home), npm_config_cache=str(work / "npm"),
               npm_config_offline="true", npm_config_update_notifier="false", BRAINO_MAKER_PORT=port)
    linked = False
    try:
        subprocess.run([sys.executable, "-B", str(HERE / "npm" / "build.py"), "--out", str(work)]
                       + (["--made", MADE] if MADE else []),
                       check=True, stdin=subprocess.DEVNULL)
        package = next(work.glob("*.tgz"))
        with tarfile.open(package) as t:
            about = json.load(t.extractfile("package/package.json"))
        assert about["private"] is True, "it could be published by mistake"
        assert "linux-x64" in about["computers"] and set(about["os"]) == {"win32", "linux"}
        assert not about.get("dependencies") and not about.get("scripts")

        def run(*args, ok=True):
            done = subprocess.run([npx, "--yes", "--package", str(package), "braino-game-maker", *args],
                                  env=env, cwd=work, text=True, stdin=subprocess.DEVNULL,
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=600)
            assert (done.returncode == 0) == ok, done.stdout
            return done.stdout

        assert run("--version").strip().endswith(about["version"])
        assert run("where").strip().endswith(home.name)
        assert "not installed" in run("uninstall", ok=False)
        print("ok npx finds it, offline", flush=True)

        if not FETCH:
            lend_python(home)
            linked = True
        assert "Putting" in run("--no-start")
        assert (home / "tools" / "game_maker" / "talk_server.py").is_file()
        assert json.loads((home / "game-maker-installed.json").read_text())["platform"] == "npm"
        assert "Putting" not in run("--no-start"), "it unpacks at every start"
        print("ok it installs, once", flush=True)

        python = home / ".game-maker" / "runtime" / "python" \
            / ("python.exe" if WINDOWS else "bin/python3")
        for name in ("test_voice.py", "test_parts.py"):
            done = subprocess.run([str(python), "-B", str(home / "tools" / "game_maker" / name)],
                                  cwd=home, text=True, stdin=subprocess.DEVNULL, timeout=600,
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            assert done.returncode == 0, done.stdout
        print("ok the installed copy hears and speaks, with the stand-ins", flush=True)

        launcher = next((work / "npm").rglob("braino-game-maker.js"))
        maker = subprocess.Popen(["node", str(launcher), "--no-browser"], env=env,
                                 stdin=subprocess.DEVNULL)
        try:
            wrong = ask_page.tried("http://127.0.0.1:%s/" % port)
            assert not wrong, wrong
        finally:
            if WINDOWS:             # the launcher and the maker it started
                subprocess.run(["taskkill", "/T", "/F", "/PID", str(maker.pid)],
                               stdout=subprocess.DEVNULL, stdin=subprocess.DEVNULL)
            else:
                maker.terminate()
            maker.wait(30)
        try:
            urllib.request.urlopen("http://127.0.0.1:%s/" % port, timeout=2)
            raise AssertionError("the maker goes on after its launcher")
        except OSError:
            pass
        print("ok it starts, and stops with its launcher", flush=True)

        game = home / "wasm" / "mygame" / "game.c"
        model = home / ".game-maker" / "models" / "a.gguf"
        other = home / ".game-maker" / "voice" / "x.bin"
        gone = home / "tools" / "of-an-earlier-version.py"
        talked = home / ".game-maker" / "made" / "20270101-100000" / "0001" / "description.json"
        for f in (game, model, other, gone, talked):
            f.parent.mkdir(parents=True, exist_ok=True)
            f.write_text("x")
        with open(home / "game-maker-files.txt", "a") as f:
            f.write("tools/of-an-earlier-version.py\n../npm/keep-me\n")
        outside = work / "npm" / "keep-me"
        outside.write_text("x")
        (home / "game-maker-npm.txt").write_text("0.0.1 x\n")
        assert "Putting" in run("--no-start")
        assert not gone.exists() and game.exists() and model.exists() and outside.exists()
        assert (home / "tools" / "game_maker" / "talk_server.py").is_file()
        print("ok an update takes the old files and nothing else", flush=True)

        take_python_back(home)
        linked = False
        assert "still in" in run("uninstall")
        left = sorted(p.relative_to(home).as_posix() for p in home.rglob("*") if p.is_file())
        assert left == [".game-maker/made/20270101-100000/0001/description.json", ".game-maker/models/a.gguf", "wasm/mygame/game.c"], left
        if not FETCH:
            lend_python_again = home / ".game-maker" / "runtime"
            assert not lend_python_again.exists()
            lend_python(home)
            linked = True
        run("--no-start")
        assert game.exists(), "installing again took a game made before"
        take_python_back(home)
        linked = False
        run("uninstall", "--everything")
        assert not home.exists()
        print("ok it uninstalls, and keeps what was made until told otherwise", flush=True)
        return 0
    finally:
        if linked:
            take_python_back(home)
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
