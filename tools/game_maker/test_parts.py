# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What setup fetches is whole, pinned and found again: no network needed.

    python tools/game_maker/test_parts.py"""

import hashlib
import io
import json
import platform
import re
import shutil
import sys
import tarfile
import tempfile
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import local  # noqa: E402
from voice import parts, runtime  # noqa: E402

COMPUTERS = tuple(parts.computers())


def test_the_lock_is_whole():
    seen = set()
    for p in parts.lock():
        assert p["licence"] and p["by"] and p["group"] in ("voice", "try"), p["name"]
        assert not re.search(r"-NC|NonCommercial|-ND", p["licence"]), p["name"]
        for where, f in p["files"].items():
            assert where in COMPUTERS + ("any",), where
            assert f["url"].startswith("https://") and f["size"] > 0
            assert re.fullmatch("[0-9a-f]{64}", f["sha256"]), f["url"]
            assert "/main/" not in f["url"].replace("/pool/main/", "/") and "/latest/" not in f["url"], "not pinned: " + f["url"]
            assert f["url"] not in seen, f["url"]
            seen.add(f["url"])


def test_every_system_has_all_of_it():
    for c in COMPUTERS:
        assert {"whisper", "hearing-model", "piper", "speaking-model"} <= set(parts.folders("voice", c)), c
        assert set(parts.folders("try", c)) == {"node"}, c
        assert ("libgomp" in parts.folders("voice", c)) is c.startswith("Linux"), c
    assert parts.folders("voice", "Plan9-vax") == {}


def test_the_engine_that_reports_home_is_not_raised():
    ort = next(p for p in parts.lock() if p["name"] == "onnxruntime")
    assert ort["version"].startswith("1.28."), "read what it sends first (piper_child.py)"


def test_everybody_is_credited():
    sys.path.insert(0, str(HERE.parent))
    import third_party
    notice = " ".join((HERE.parent.parent / "NOTICE.md").read_text(encoding="utf-8").split())
    notice = notice[notice.index("**The game maker fetches"):]
    called = {"Whisper base": "**Whisper**'s base model"}
    for name, version, _licence, _by in third_party.maker_fetches():
        if name.startswith("Piper voice"):
            assert name.split(",")[0].split()[-1] in notice, name
            continue
        assert called.get(name, name) in notice, "NOTICE.md does not name " + name
        assert name in called or version in notice, "NOTICE.md has another version of " + name


def a_deb():
    inner = io.BytesIO()
    with tarfile.open(fileobj=inner, mode="w:xz") as t:
        lib = tarfile.TarInfo("./usr/lib/x/libgomp.so.1.0.0")
        lib.size = 3
        t.addfile(lib, io.BytesIO(b"lib"))
    deb = b"!<arch>\n"
    for name, data in (("debian-binary", b"2.0\n"), ("control.tar.xz", b"odd"),
                       ("data.tar.xz", inner.getvalue())):
        deb += b"%-16s%-12d%-6d%-6d%-8s%-10d`\n" % (name.encode(), 0, 0, 0, b"100644", len(data))
        deb += data + b"\n" * (len(data) % 2)
    return deb


def packed(name):
    """A small archive under the name a real one has."""
    if name.endswith(".deb"):
        return a_deb()
    out = io.BytesIO()
    exe = ".exe" if sys.platform == "win32" else ""
    inside = {"whisper": "Release/whisper-server" + exe, "piper": "piper_tts/__init__.py",
              "node": "node-v0/" + ("node.exe" if exe else "bin/node")}
    kind = next((k for k in inside if name.startswith(k)), None)
    files = {inside[kind]: b"x"} if kind else {name + ".txt": b"x", "a/tests/t.py": b"x"}
    if name.endswith((".zip", ".whl")):
        with zipfile.ZipFile(out, "w") as z:
            for n, data in files.items():
                z.writestr(n, data)
    elif ".tar" in name:
        with tarfile.open(fileobj=out, mode="w") as t:
            for n, data in files.items():
                i = tarfile.TarInfo(n)
                i.size, i.mode = len(data), 0o755
                t.addfile(i, io.BytesIO(data))
    else:
        out.write(b"model")
    return out.getvalue()


def test_a_group_is_fetched_once_and_found():
    kept, lacking = local.WORK, runtime.lacking
    local.WORK = Path(tempfile.mkdtemp())
    runtime.lacking = lambda folder=None: []
    asked = []

    def fetch(url, dest, size, sha256):
        asked.append(url)
        if len(asked) == broken:
            raise OSError("cut off")
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(packed(dest.name))
        return dest

    try:
        broken = 4
        assert parts.hearing() is None and parts.speaking() is None and parts.node() is None
        whole = len(parts.missing("voice"))
        assert whole >= 10 and sum(m["bytes"] for m in parts.missing("voice")) > 150e6
        try:
            parts.gather("voice", fetch)
            raise AssertionError("a cut-off download went unnoticed")
        except OSError:
            pass
        assert parts.speaking() is None, "half a folder was taken for a whole one"
        broken = 0
        assert parts.gather("voice", fetch) is True
        assert parts.missing("voice") == [] and len(set(asked)) == whole
        ear, mouth = parts.hearing(), parts.speaking()
        assert ear.command[0].endswith(("whisper-server", "whisper-server.exe"))
        assert ear.model.name.startswith("ggml-") and str(mouth.command[-1]).endswith(".onnx")
        assert not list(parts.home().rglob("tests")) and not list((local.WORK / "downloads").iterdir())
        assert parts.node() is None and parts.gather("try", fetch) and parts.node().is_file()
        before = len(asked)
        (parts.home() / "whisper-0000000000").mkdir()
        shutil.rmtree(parts.place("whisper"))
        parts.gather("voice", fetch)
        assert len(asked) == before + 1, "it fetched what it had"
        assert not (parts.home() / "whisper-0000000000").exists(), "an earlier version was left"
    finally:
        shutil.rmtree(local.WORK, ignore_errors=True)
        local.WORK, runtime.lacking = kept, lacking


def test_microsofts_runtime_is_asked_for_and_never_forced():
    need = runtime._pinned()
    assert need["url"].startswith("https://download.visualstudio.microsoft.com/")
    assert need["sha256"].upper() in need["url"], "the address names another file"
    folder = Path(tempfile.mkdtemp())
    try:
        assert runtime.lacking(folder) == need["files"], "an empty System32 lacks nothing?"
        for name in need["files"]:
            (folder / name).write_bytes(b"not a program")
        assert runtime.lacking(folder) == need["files"], "a file with no version was taken"
        if sys.platform == "win32":
            assert runtime._version(Path(sys.base_prefix) / "python.exe")[0] == sys.version_info[0]
            unsigned = folder / "a.exe"
            unsigned.write_bytes(b"MZ")
            assert not runtime.signed(unsigned)
    finally:
        shutil.rmtree(folder)
    # A Windows without it: said, nothing started, nothing fetched until asked.
    kept, run = runtime.lacking, runtime.subprocess.run
    asked, started = [], []

    def fetch(url, dest, size, sha256):
        asked.append(url)
        return dest

    class Closed:
        returncode = 1602                   # the person closed Microsoft's window
    runtime.lacking = lambda folder=None: ["msvcp140.dll"]
    signed, runtime.signed = runtime.signed, lambda path: False
    try:
        told = runtime.offer()
        assert told["missing"] == ["msvcp140.dll"] and "tapping and typing" in told["why"]
        assert parts.hearing() is None and parts.speaking() is None and asked == []
        runtime.subprocess.run = lambda argv, **kw: started.append(argv) or Closed
        try:
            runtime.install(fetch)
            raise AssertionError("an unsigned file was started")
        except OSError:
            assert started == [] and asked == [need["url"]]
        runtime.signed = lambda path: True
        said = []
        assert runtime.install(fetch, said.append) is False
        assert len(started[0]) == 1, "a switch would hide Microsoft's own terms"
        assert "1602" in said[-1] and "Tapping" in said[-1]
    finally:
        runtime.lacking, runtime.subprocess.run, runtime.signed = kept, run, signed
    assert runtime.offer() is None or sys.platform == "win32"


def test_the_engines_reporting_is_switched_off_before_it_is_loaded():
    child = (HERE / "voice" / "piper_child.py").read_text(encoding="utf-8")
    off = child.index('os.environ["ORT_DISABLE_TELEMETRY"] = "1"')
    loaded = child.index("import onnxruntime")
    assert off < loaded < child.index("onnxruntime.disable_telemetry_events()") \
        < child.index("import piper_tts")


def test_arm_hears_with_the_smaller_model():
    for c in COMPUTERS:
        (_p, f), = parts.folders("voice", c)["hearing-model"]
        assert f["url"].endswith("/ggml-base-q5_1.bin" if c == "Linux-aarch64" else "/ggml-base.bin"), c


def test_another_hearing_model_can_be_tried():
    import os
    os.environ["BRAINO_HEARING_MODEL"] = "base.en-q5_1"
    try:
        (_p, f), = parts.folders("voice", "Linux-x86_64")["hearing-model"]
        assert f["url"].endswith("/ggml-base.en-q5_1.bin")
    finally:
        del os.environ["BRAINO_HEARING_MODEL"]


def test_another_voice_can_be_tried():
    import os
    os.environ["BRAINO_SPEAKING_MODEL"] = "kristin"
    try:
        files = parts.folders("voice", "Linux-x86_64")["speaking-model"]
        assert len(files) == 2 and all("kristin" in f["url"] for _p, f in files)
        assert parts._place("speaking-model", files)
    finally:
        del os.environ["BRAINO_SPEAKING_MODEL"]


def test_a_debian_package_and_what_git_calls_a_file():
    folder = Path(tempfile.mkdtemp())
    try:
        (folder / "a.deb").write_bytes(a_deb())
        parts._unpack(folder / "a.deb", folder / "out")
        kept, parts.place = parts.place, lambda into: folder / "out"
        try:
            parts.lend(folder)
        finally:
            parts.place = kept
        assert (folder / "libgomp.so.1").read_bytes() == b"lib"

        def brings(url, dest, size, sha256):
            Path(dest).write_bytes(b"hello\n")
            return dest
        f = {"url": "x", "size": 6, "git": "ce013625030ba8dba906f756967f9e9ca394464a"}
        assert parts._fetch(brings, f, folder / "h").exists()
        try:
            parts._fetch(brings, dict(f, git="0" * 40), folder / "h")
            raise AssertionError("another file was taken")
        except OSError:
            assert not (folder / "h").exists()
    finally:
        shutil.rmtree(folder)


def test_one_site_is_asked_once_and_what_it_gave_is_checked_again():
    import setup
    from voice import try_parts
    real, was, asked = setup.fetch, try_parts.KEPT, []
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        try:
            try_parts.KEPT = tmp / "kept"
            setup.fetch = lambda url, dest, size, sha256=None: asked.append((url, Path(dest)))
            try_parts.keep()
            assert all(u.startswith("https://huggingface.co/") for u, _d in asked)
            lock = json.loads(parts.LOCK.read_text(encoding="utf-8"))
            every = {f["url"] for p in lock["parts"] for f in p["files"].values() if "huggingface" in f["url"]}
            assert every < {u for u, _d in asked}, "a file every computer needs is asked for by each"
            assert any("kristin" in u for u, _d in asked) and len({d for _u, d in asked}) == len(asked)

            setup.fetch = real
            try_parts._lend_kept(setup)
            good = hashlib.sha256(b"a voice").hexdigest()
            (tmp / "kept" / "voice").mkdir(parents=True)
            kept = tmp / "kept" / "voice" / good
            nowhere = "http://127.0.0.1:9/voice.onnx"
            kept.write_bytes(b"a voice")
            assert setup.fetch(nowhere, tmp / "a" / "v", 7, good).read_bytes() == b"a voice"
            kept.write_bytes(b"another")
            try:
                setup.fetch(nowhere, tmp / "b" / "v", 7, good)
                raise AssertionError("a kept file that is not the published one was taken")
            except setup.Stopped as e:
                assert "not the file that was published" in str(e)
        finally:
            setup.fetch, try_parts.KEPT = real, was


def test_the_watcher_sees_what_must_not_be():
    from voice.try_parts import faults
    good = """
12 openat(AT_FDCWD, "/w/ggml-base-q5_1.bin", O_RDONLY) = 3
12 openat(AT_FDCWD, "/dev/null", O_RDWR|O_CLOEXEC) = 4
12 openat(AT_FDCWD, "/x", O_WRONLY|O_CREAT, 0666) = -1 EACCES (Permission denied)
12 connect(5, {sa_family=AF_INET, sin_port=htons(80), sin_addr=inet_addr("127.0.0.1")}, 16) = 0
12 connect(5, {sa_family=AF_UNIX, sun_path="/var/run/nscd/socket"}, 110) = -1 ENOENT (No such file)
12 mkdir("/tmp/x", 0777) = -1 EEXIST (File exists)
""".splitlines()
    assert faults(good) == []
    for bad in ('7 openat(AT_FDCWD, "/tmp/turn.wav", O_WRONLY|O_CREAT|O_TRUNC, 0666) = 3',
                '7 open("/tmp", O_RDWR|O_TMPFILE, 0600) = 3',
                '7 creat("/tmp/a", 0644) = 3',
                '7 renameat2(AT_FDCWD, "/tmp/a", AT_FDCWD, "/tmp/b", 0) = 0',
                '7 connect(5, {sa_family=AF_INET, sin_port=htons(443), sin_addr=inet_addr("192.0.2.4")}'
                ', 16) = -1 EINPROGRESS (Operation now in progress)',
                '7 sendto(5, "x", 1, 0, {sa_family=AF_INET, sin_port=htons(53), '
                'sin_addr=inet_addr("192.0.2.5")}, 16) = 1',
                '7 bind(5, {sa_family=AF_INET, sin_port=htons(80), sin_addr=inet_addr("0.0.0.0")}, 16) = 0',
                '7 connect(5, {sa_family=AF_INET, sin_port=htons(53), sin_addr=inet_addr("127.0.0.11")}, 16) = 0',
                '7 connect(5, {sa_family=AF_INET6, sin6_port=htons(443), '
                'inet_pton(AF_INET6, "2600::1", &sin6_addr)}, 28) = 0'):
        assert len(faults([bad])) == 1, bad


def test_an_older_linux_on_arm_gets_the_build_made_for_it():
    """Debian 12 on ARM, as far as Python can tell, and three others."""
    import model
    import setup
    kept = platform.libc_ver, parts.this_computer, parts.LOCK, local.WORK, local.RUNTIME, setup.DOWNLOADS
    asked, said = [], []
    fetch, say = setup.fetch, setup.say
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        name = "llama-b13171-bin-debian12-arm64.tar.gz"
        (root / "downloads").mkdir()
        with tarfile.open(root / "downloads" / name, "w:gz") as t:
            info = tarfile.TarInfo("llama-b13171/llama-server" + parts.EXE)
            info.size = 3
            t.addfile(info, io.BytesIO(b"exe"))
        lock = json.loads(parts.LOCK.read_text(encoding="utf-8"))
        own = lock["llama_debian12"]
        assert own["file"] == name and model.LLAMA_TAG in name
        script = (Path(setup.__file__).parent / "installer" / "llama-debian12.sh").read_text(encoding="utf-8")
        assert "TAG=%s\n" % model.LLAMA_TAG in script, "the ARM build is of another version"

        def record(sha):
            own.update(sha256=sha, url="")
            (root / "lock.json").write_text(json.dumps(lock), encoding="utf-8")
        try:
            local.WORK, local.RUNTIME, setup.DOWNLOADS = root, root / "runtime", root / "downloads"
            parts.LOCK = root / "lock.json"
            setup.fetch = lambda *a: asked.append(a)
            setup.say = said.append
            for computer, libc, made in (("Linux-aarch64", "2.36", True), ("Linux-aarch64", "2.41", False),
                                         ("Linux-x86_64", "2.36", False), ("Windows-AMD64", "", False)):
                parts.this_computer = lambda c=computer: c
                platform.libc_ver = lambda *a, v=libc: ("glibc" if v else "", v)
                record("")
                assert bool(parts.own_llama()) is made and bool(parts.no_writing_model()) is made
            parts.this_computer = lambda: "Linux-aarch64"
            platform.libc_ver = lambda *a: ("glibc", "2.36")
            # Nothing recorded: said plainly, and nothing is downloaded for it.
            setup.llama()
            setup.the_model("small")
            assert "cannot start on this computer" in said[0] and not asked and not model.server_exe()
            assert not any("model" in what.lower() or "llama" in what for what, _n, _f in setup.plan("small"))
            record("0" * 64)
            try:
                setup.llama()
                raise AssertionError("a file that is not the one recorded was used")
            except setup.Stopped:
                pass
            record(hashlib.sha256((root / "downloads" / name).read_bytes()).hexdigest())
            assert parts.no_writing_model() is None
            setup.llama()
            assert model.server_exe() and not asked and parts.no_writing_model() is None
        finally:
            platform.libc_ver, parts.this_computer, parts.LOCK = kept[:3]
            local.WORK, local.RUNTIME, setup.DOWNLOADS = kept[3:]
            setup.fetch, setup.say = fetch, say


if __name__ == "__main__":
    for name, fn in list(globals().items()):
        if name.startswith("test_"):
            fn()
            print("ok", name, flush=True)
