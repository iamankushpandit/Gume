# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The real programs, tried on a computer like a player's. GitHub runs this
(game-maker-parts.yml); it downloads about 1.3 GB, most of it the writing model.

    try_parts.py fetch      what versions.lock.json pins, and llama.cpp
    try_parts.py keep       what one site gives everybody, asked for once and put
                            in .game-maker/kept, where fetch looks first
    try_parts.py start      every program starts and says its version
    try_parts.py talk       the voice speaks, the ear hears it, nothing is left
    try_parts.py compare    the same, to see how another voice or model does
                            (BRAINO_SPEAKING_MODEL, BRAINO_HEARING_MODEL)
    try_parts.py settings   which of whisper.cpp's settings hear best; with the
                            maker's own, too few words heard right is a fault
    try_parts.py watch      the same talk, with every file opened and every
                            address spoken to read from strace (Linux)
    try_parts.py whole      the whole maker: its page answers, the writing
                            model writes, the voice speaks, the ear hears
    try_parts.py watch-whole   the same, with every address read (Linux):
                            one try to reach another computer is a fault

    try_parts.py lacking    a Windows without Microsoft's runtime: said, and
                            the page works
    try_parts.py refused    Microsoft's installer is not allowed: the same
    try_parts.py runtime    it is, and everything has what it needs

watch is what "no sound and no word leaves this computer or is kept" rests
on. test_voice.py sees only what Python itself opens; strace sees what
whisper.cpp, Piper, ONNX Runtime and llama.cpp do. When a pinned version is
raised, this decides. It cannot see what a program hands to Windows for
Windows to send, as ONNX Runtime's trace events are: piper_child.py turns
those off, and test_parts.py holds it to that.
"""

import hashlib
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.request
from pathlib import Path

MAKER = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(MAKER))

import local  # noqa: E402
import model  # noqa: E402
from voice import parts, runtime  # noqa: E402

CALLS = ("?open,openat,?openat2,?creat,?mkdir,mkdirat,?rename,?renameat,renameat2,"
         "?link,linkat,?symlink,symlinkat,connect,bind,sendto,sendmsg,?sendmmsg")
MODEL = "small"         # the one the first start fetches
# Written to and never a file with something in it.
NOWHERE = ("/dev/null", "/dev/tty")


def faults(lines):
    """What a strace log shows that must not be: a file opened to be written,
    or an address that is not this computer."""
    out = []
    for line in lines:
        call = re.search(r"\b([a-z_0-9]+)\((.*)", line)
        if not call:
            continue
        name, rest = call.groups()
        # A refused connection is a fault too: it was tried. A file that could
        # not be opened holds nothing.
        failed = re.search(r"= -1 [A-Z]", rest)
        path = re.search(r'"([^"]*)"', rest)
        if name in ("open", "openat", "openat2", "creat"):
            if (name == "creat" or re.search(r"O_WRONLY|O_RDWR|O_CREAT|O_TMPFILE", rest)) \
                    and not failed and path and path.group(1) not in NOWHERE:
                out.append("writes " + path.group(1))
        elif name in ("mkdir", "mkdirat", "rename", "renameat", "renameat2", "link", "linkat",
                      "symlink", "symlinkat"):
            if not failed:
                out.append("makes " + (path.group(1) if path else line.strip()))
        elif "AF_INET" in rest:
            at = re.search(r'inet_addr\("([^"]+)"\)|inet_pton\(AF_INET6, "([^"]+)"', rest)
            to = (at.group(1) or at.group(2)) if at else "?"
            # A name server is on this computer too, in a container and on
            # many a Linux; to ask it for a name is to ask the internet.
            asks = re.search(r"port=htons\((53|853)\)", rest)
            if asks or not (to.startswith("127.") or to in ("::1", "::ffff:127.0.0.1")):
                out.append("%s %s" % (name, to))
    return out


KEPT = local.WORK / "kept"


def _kept_name(url, sha256):
    return sha256 or hashlib.sha256(url.encode("ascii")).hexdigest()


def keep():
    """What Hugging Face publishes and any computer here needs, asked for once:
    seven computers asking at the same time are turned away. Each file is named
    after its checksum. The writing model lies apart: it is too large to keep
    from one run to the next."""
    import setup
    whole = parts.whole_lock()
    files = [f for p in whole["parts"] + [q for v in whole["other_speaking_models"].values() for q in v]
             for f in p["files"].values() if "//huggingface.co/" in f["url"]]
    for f in files:
        setup.fetch(f["url"], KEPT / "voice" / _kept_name(f["url"], f.get("sha256")), f["size"], f.get("sha256"))
    m = model.MODELS[MODEL]
    setup.fetch(model.HF % (m["repo"], m["file"]), KEPT / "writing" / m["sha256"], m["size"], m["sha256"])


def _lend_kept(setup):
    """setup.fetch(), which finds a kept file as if it had just been downloaded
    and holds it to its size and checksum like any other."""
    real = setup.fetch

    def fetch(url, dest, size=None, sha256=None, told=None):
        here = next(KEPT.rglob(_kept_name(url, sha256)), None) if KEPT.is_dir() else None
        if here and not Path(dest).exists():
            print("(kept from earlier: %s)" % Path(dest).name, flush=True)
            Path(dest).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(here, str(dest) + ".part")
        return real(url, dest, size, sha256, told)
    setup.fetch = fetch


def fetch():
    import setup
    _lend_kept(setup)
    for group in ("voice", "try"):
        for m in parts.missing(group):
            print("%-60s %7.1f MB  %s" % (m["what"], m["bytes"] / 1e6, m["from"]), flush=True)
        if not parts.gather(group, setup.fetch):
            sys.exit("%s: nothing is published for %s" % (group, parts.this_computer()))
        assert not parts.missing(group)
    setup.llama()
    if model.server_exe():
        parts.lend(model.server_exe().parent)
    setup.the_model(MODEL)


def without_the_model():
    """True where the maker itself says the writing model cannot start: ARM
    with Debian 12's C library, while no build for it is recorded. Anything
    else that does not start is a failure."""
    why = parts.no_writing_model()
    if why:
        print("::warning::" + why, flush=True)
    return bool(why)


def start():
    ear = parts.hearing()
    # whisper-server has no --version; --help loads the same libraries.
    ok = True
    for name, argv in (("Node", [parts.node(), "--version"]),
                       ("llama.cpp", None if without_the_model() else [model.server_exe(), "--version"]),
                       ("whisper.cpp", ear.command + ["--help"])):
        if not argv:
            continue
        done = subprocess.run([str(a) for a in argv], stdin=subprocess.DEVNULL, text=True,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120)
        said = (done.stdout.strip().splitlines() or ["(nothing)"])[0]
        ok = ok and done.returncode == 0
        print("%s: %s, ended with %s" % (name, said, done.returncode), flush=True)
    return ok


LINES = {"greeting": "Hello. I'm the Braino Game Maker. Tell me about a game you would like to make. "
                     "You can say it, or type it.",
         "question": "Is there something the dragon must stay away from?",
         "dragon": "A dragon who catches stars. Look, here is your dragon. Move it and catch one."}


def samples():
    """Three of the maker's own lines as WAV files, to choose a voice by."""
    from voice import sound
    mouth = parts.speaking()
    assert mouth.start()
    folder = local.WORK / "samples"
    folder.mkdir(parents=True, exist_ok=True)
    try:
        for name, text in LINES.items():
            wav = b"".join(mouth.sound(mouth.say(text)))
            rate = int.from_bytes(wav[24:28], "little")
            file = folder / ("%s-%s.wav" % (os.environ.get("BRAINO_SPEAKING_MODEL", "ljspeech"), name))
            file.write_bytes(sound.wav_header(rate, len(wav) - 44) + wav[44:])
            print("%s: %.1f s" % (file.name, (len(wav) - 44) / 2 / rate), flush=True)
    finally:
        mouth.stop()


def _known_temp():
    """Python finds the temporary folder by writing a file in it, and
    test_voice.py asks. Told, it writes nothing, so what watch sees is the
    programs' own."""
    if os.name != "nt":
        tempfile.tempdir = os.environ.get("TMPDIR", "/tmp")


SAID = ("Rain clouds.", "Yes.", "The second one.", "Make it faster.", "A dragon who catches stars.",
        "Yes, with a word and a picture.", "I don't know, you pick.", "Can we have three lives?",
        "No, I want the dragon to be green.", "When you lose, the frog says try again.",
        "I want a game where a little fox catches falling stars in a basket.")
PICKS = ("Rain clouds", "Nothing", "Strong wind")
RIGHT = 0.85            # of the words of SAID, three times over, as the maker hears them: the
                        # worst of six runs missed 12 of 174, and this allows 26


LONG = ("I want a game where a little fox catches falling stars in a basket. There are bad rain "
        "clouds that he has to jump away from. When he has ten stars he goes home to his family.",
        "There is a frog, and he wants to cross the river, but the logs keep moving, so you have to "
        "wait and then jump at the right time.",
        "Can you make the dragon blue and give him three lives, and when he eats a berry he can fly "
        "for a little while?",
        "My robot lost all his bolts in the garden. You walk around with the arrows and pick them up "
        "before it gets dark.")


def _words(text):
    return set(re.sub(r"[^a-z' ]", " ", text.lower()).split())


def while_said(ear, pcm):
    """(words, seconds after the button was let go), fed as a page feeds it."""
    began = time.time()
    for at in range(0, len(pcm), 16000):                # half a second
        time.sleep(max(0, began + (at + 16000) / 32000 - time.time()))
        ear.feed(bytearray(pcm[at:at + 16000]))
    let_go = time.time()
    return ear.done().text, time.time() - let_go


def settings():
    """The same sentences, three times each, under each choice. A turn ran on
    when it wrote far more words than were said: that is the slow one."""
    from voice import hear, sound
    import test_voice
    mouth = parts.speaking()
    ear = parts.hearing()
    assert mouth.start() and ear.start()
    clips = [(s, bytes(test_voice.at_16k(b"".join(mouth.sound(mouth.say(s)))))) for s in SAID * 3]
    ear.hear(bytearray(clips[0][1]))
    plain, given, judged = dict(hear.HOW), hear.CTX_LEAST, []
    print("hearing %s, %d threads" % (os.environ.get("BRAINO_HEARING_MODEL", "as given"), ear.threads))
    for idea in LONG:
        long = bytes(test_voice.at_16k(b"".join(mouth.sound(mouth.say(idea)))))
        in_pieces = while_said(ear, long)
        ear.ahead, began = False, time.time()
        at_once = ear.hear(bytearray(long)).text, time.time() - began
        del ear.ahead
        for how, (words, took) in (("while it was said", in_pieces), ("whole", at_once)):
            print("a long idea, %.1f s, heard %-17s: words %.2f s after letting go, %d of %d missed: %s"
                  % (len(long) / 32000, how, took, len(_words(idea) - _words(words)),
                     len(_words(idea)), words), flush=True)
    try:
        for stamps, quiet, least in ((1, 0, 512), (1, 0, 0)):
            hear.CTX_LEAST = least
            hear.HOW = dict(plain, no_timestamps="false" if stamps else "true",
                            suppress_nst="true" if quiet else "false")
            for hints in ((), PICKS):
                took, wrong, words, ran = [], 0, 0, []
                for said, pcm in clips:
                    began = time.time()
                    got = ear.hear(bytearray(pcm), hints).text
                    took.append(time.time() - began)
                    want, have = ([w for w in re.sub(r"[^a-z' ]", " ", t.lower()).split()]
                                  for t in (said, got))
                    wrong += len(set(want) - set(have))
                    words += len(set(want))
                    if len(have) > len(want) + 3:
                        ran.append(got)
                if least == given:
                    judged.append((words - wrong, words))
                print("timestamps %s, noises left out %s, window at least %3d, %s: middle %.2f s, "
                      "most %.2f s, %d slow, %d of %d words missed, %d of %d ran on%s"
                      % ("on " if stamps else "off", "yes" if quiet else "no ", least,
                         "told the picks" if hints else "told nothing  ", sorted(took)[len(took) // 2],
                         max(took), sum(t > 2.5 * sorted(took)[len(took) // 2] for t in took), wrong, words, len(ran), len(clips),
                         ": " + ran[0][:80] if ran else ""), flush=True)
    finally:
        ear.stop()
        mouth.stop()
    assert judged, "the setting the maker has was not among those tried"
    for right, words in judged:
        assert right >= words * RIGHT, "too few words were heard right: %d of %d" % (right, words)


def talk():
    """The voice speaks and the ear hears something near what was said. How well
    it hears is not judged here: five short sentences are nineteen words, and
    one of them misheard would hide what watch and whole are for. settings
    judges that."""
    import test_voice
    _known_temp()
    right, asked = test_voice.try_kind("installed")
    assert right * 2 >= asked, "what was heard is nothing like what was said"


def page():
    """The maker as its launcher starts it; the page answers, to an adult."""
    sys.path.insert(0, str(MAKER / "installer"))
    import ask_page
    port = "8799"
    running = subprocess.Popen([sys.executable, "-B", str(MAKER / "talk_server.py"), "--no-browser"],
                               env=dict(os.environ, BRAINO_MAKER_PORT=port), stdin=subprocess.DEVNULL)
    try:
        wrong = ask_page.tried("http://127.0.0.1:%s/" % port, alive=lambda: running.poll() is None)
        assert not wrong, wrong
        print("the maker answers, once an adult is there", flush=True)
    finally:
        running.terminate()
        running.wait(30)


def whole():
    page()
    if without_the_model():
        return talk()
    began = time.time()
    try:
        assert model.start(MODEL, print), "the writing model did not start"
        text, stats = model.chat(MODEL, [{"role": "user", "content": "Say one colour."}], print,
                                 max_tokens=8)
        print("the model started and wrote %d tokens in %.0f s" % (stats["tokens"], time.time() - began))
        assert text.strip()
    finally:
        model.stop()
    talk()


def _strace(what):
    with tempfile.TemporaryDirectory() as folder:
        log = Path(folder) / "strace.txt"
        done = subprocess.run(["strace", "-f", "--seccomp-bpf", "-qq", "-s", "300", "-e", "trace=" + CALLS,
                               "-o", str(log), sys.executable, "-B", __file__, what],
                              stdin=subprocess.DEVNULL)
        assert done.returncode == 0, "%s itself failed" % what
        lines = log.read_text(encoding="utf-8", errors="replace").splitlines()
    # An empty log would pass anything: it must show what is known to happen.
    whole = "\n".join(lines)
    for known in (parts.hearing().model.name, ".onnx", 'inet_addr("127.0.0.1")', "bind("):
        assert known in whole, "strace did not see %s" % known
    return lines


def _told(lines, found):
    print("strace: %d calls read, %d faults" % (len(lines), len(found)))
    for f in found:
        print("  " + f)
    return not found


def compare():
    import test_voice
    print("voice %s, hearing %s" % tuple(os.environ.get("BRAINO_%s_MODEL" % w, "as given")
                                         for w in ("SPEAKING", "HEARING")))
    test_voice.try_kind("installed")


def watch():
    lines = _strace("talk")
    return _told(lines, sorted(set(faults(lines))))


def watch_whole():
    lines = _strace("whole")
    assert without_the_model() or model.MODELS[MODEL]["file"] in "\n".join(lines), "strace did not see the writing model"
    # The maker keeps games and settings, so files are watch's question alone.
    return _told(lines, sorted({f for f in faults(lines) if not f.startswith(("writes ", "makes "))}))


def lacking():
    told = runtime.offer()
    assert told, "nothing is missing here, so this proves nothing"
    print("missing: %s\n%s" % (", ".join(told["missing"]), told["why"]))
    assert parts.hearing() is None and parts.speaking() is None
    page()


def _installer(allowed):
    """runtime.install() with nobody there to press Microsoft's buttons. Only
    here is its window kept away; the maker always shows it."""
    import setup
    runtime._open = lambda file: subprocess.run(
        [str(file), "/install", "/quiet", "/norestart"], stdin=subprocess.DEVNULL, timeout=900).returncode
    got = runtime.install(setup.fetch, print)
    assert got is allowed, "expected %s" % ("the files" if allowed else "a refusal")


def refused():
    with tempfile.TemporaryDirectory() as folder:      # this account may write nowhere else
        kept, local.WORK = local.WORK, Path(folder)
        try:
            _installer(False)
        finally:
            local.WORK = kept
    lacking()


def with_runtime():
    _installer(True)
    assert runtime.offer() is None and parts.hearing() and parts.speaking()


if __name__ == "__main__":
    sys.stdout.reconfigure(errors="replace")    # a console that lacks a letter is no failure
    what = {"keep": keep, "fetch": fetch, "start": start, "talk": talk, "compare": compare, "settings": settings,
            "samples": samples, "watch": watch, "whole": whole,
            "watch-whole": watch_whole, "lacking": lacking, "refused": refused,
            "runtime": with_runtime}
    from setup import Stopped
    try:
        sys.exit(1 if what[sys.argv[1]]() is False else 0)
    except Stopped as e:                        # a site's own words, not a list of our lines
        sys.exit("::error::%s" % e)
