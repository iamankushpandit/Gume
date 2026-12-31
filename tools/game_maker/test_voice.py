# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Hearing and speaking, with the stand-ins: python tools/game_maker/test_voice.py

    test_voice.py             the stand-ins, on any computer
    test_voice.py --windows   and the voice and the ear Windows brings
    test_voice.py --real      and whisper.cpp and Piper, as setup fetched them

What it is there to hold above all: every sound is wiped as soon as it has
been heard, and neither it nor a word of it is in a file or in the log.
"""

import array
import os
import sys
import tempfile
import threading
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import local  # noqa: E402
import voice  # noqa: E402
from voice import hear, sound, stand_ins  # noqa: E402

# Every file this program opens to write, every folder made, every rename:
# Python tells of each before it happens, whoever asks for it.
written = []


def watch(event, args):
    if event == "open":
        path, mode, flags = args
        writes = (os.O_WRONLY | os.O_RDWR | os.O_CREAT | os.O_APPEND)
        if isinstance(path, int):
            return
        if (mode and set(str(mode)) & set("wax+")) or (flags or 0) & writes:
            if str(path) not in (os.devnull, "nul", "NUL"):
                written.append(str(path))
    elif event in ("os.mkdir", "os.rename", "tempfile.mkstemp", "tempfile.mkdtemp"):
        written.append("%s %s" % (event, args[0]))


sys.addaudithook(watch)


def folders():
    """Where a program that wrote a sound might put it."""
    return [Path(tempfile.gettempdir()), Path.cwd(), HERE / "voice", Path.home(),
            local.WORK, local.WORK / "voice"]


def files():
    """Every file there, with its size and time: the folder itself, not what
    is under it, or a busy temporary folder would take all day."""
    seen = {}
    for folder in folders():
        try:
            for entry in os.scandir(folder):
                try:
                    s = entry.stat()
                    seen[entry.path] = (s.st_size, s.st_mtime_ns)
                except OSError:
                    pass
        except OSError:
            pass
    return seen


def holds(path, needles):
    """Is one of these in that file? Other programs write in the temporary
    folder too, so a new file is a fault only if it holds sound or words."""
    try:
        with open(path, "rb") as f:
            data = f.read(1 << 22)
    except OSError:
        return False
    return any(n in data for n in needles)


def made(v, timeout=120):
    v.start()
    end = time.time() + timeout
    while time.time() < end:
        states = v.state()
        if "loading" not in states.values() and "off" not in states.values():
            break
        time.sleep(0.02)
    assert v.state() == {"hearing": "ready", "speaking": "ready"}, v.state()
    return v


def at_16k(wav):
    """A voice's sound as the page would send it: raw, at 16 kHz."""
    rate = int.from_bytes(wav[24:28], "little")
    samples = array.array("h")
    samples.frombytes(wav[44:len(wav) // 2 * 2])
    if rate == sound.HEAR_RATE:
        return bytearray(samples.tobytes())
    ratio, out = rate / sound.HEAR_RATE, array.array("h")
    for i in range(int(len(samples) / ratio) - 1):
        at = i * ratio
        k = int(at)
        out.append(int(samples[k] + (samples[k + 1] - samples[k]) * (at - k)))
    return bytearray(out.tobytes())


def spoken(v, text, slow=False):
    return b"".join(v.sound(v.say(text, slow)))


def test_what_is_said_is_heard_and_nothing_is_left():
    log = []
    v = made(voice.Voice(log.append, "stand-in"))
    try:
        secret = "Zanzibar has a purple dragon"
        pcm = at_16k(spoken(v, secret))
        kept = bytes(pcm)
        before, started = files(), len(written)
        got = v.hear(pcm)
        assert got == ("Zanzibar has a purple dragon", ""), got
        assert len(pcm) == len(kept) and not any(pcm), "the sound was not wiped"
        assert written[started:] == [], "files were written: %s" % written[started:]
        needles = [kept[2000:2400], b"Zanzibar", "Zanzibar".encode("utf-16-le")]
        for path, now in files().items():
            if before.get(path) != now:
                assert not holds(path, needles), "%s holds what was said" % path
        assert not any("Zanzibar" in line or "dragon" in line for line in log), log
    finally:
        v.stop()


def test_it_is_wiped_when_hearing_fails_too():
    log = []
    v = made(voice.Voice(log.append, "stand-in"))
    try:
        pcm = bytearray(stand_ins.as_sound("BREAK Zanzibar" + " " * 100))
        assert v.hear(pcm).why == "stopped"
        assert not any(pcm)
        assert any("started again" in line for line in log) and "Zanzibar" not in str(log), log
        made(v)                                     # and it came back by itself
        assert v.hear(bytearray(stand_ins.as_sound("yes, the second one"))).text == "yes, the second one"
    finally:
        v.stop()
    pcm = bytearray(b"\x01\x02" * 9000)
    assert v.hear(pcm).why == "loading" and not any(pcm)
    pcm = bytearray(b"\x01\x02" * 9000)
    assert voice.Voice(kind="off").hear(pcm).why == "absent" and not any(pcm)


def test_the_copies_on_the_way_are_wiped():
    seen = []

    class Broken(hear.Whisper):
        def _request(self, method, path, body=None, headers=None, timeout=30):
            seen.append(body)
            raise OSError("no")

        def _alive(self):
            return True

        def _again(self):
            pass

    b = Broken(["x"], "x")
    b._state = "ready"
    wavs = []
    wrap = b._wrap
    b._wrap = lambda pcm, hints: wavs.append(wrap(pcm, hints)) or wavs[-1]
    assert b.hear(bytearray(stand_ins.as_sound("hello there" + " " * 40))).why == "stopped"
    assert len(seen) == 1 and len(seen[0]) > 1000 and not any(seen[0])
    assert not any(wavs[0][0])


def test_a_turn_can_come_in_pieces():
    v = made(voice.Voice(kind="stand-in"))
    try:
        whole = stand_ins.as_sound("in three pieces" + " " * 40)
        pieces = [bytearray(whole[at:at + 5000]) for at in range(0, len(whole), 5000)]
        for p in pieces:
            assert v.feed(p) is True and not any(p)
        assert any(v.ear._held)
        assert v.done(("three",)).text == "in three pieces"
        assert not any(v.ear._held), "what was fed is still there"
        assert v.done().why == "short", "the last turn was heard again"
        v.feed(bytearray(whole))
        v.drop()
        assert not any(v.ear._held) and v.done().why == "short"
        long = bytearray(stand_ins.as_sound("".join("%03d" % n for n in range(700))))
        assert v.feed(long) is False and not any(long)      # full: the page may stop
        assert v.feed(bytearray(b"\x01\x02" * 50)) is False
        heard = v.done().text.replace(" ", "")
        assert 1900 < len(heard) < 2020 and heard.startswith("000001") and "640641" in heard, len(heard)
        v.feed(bytearray(whole))
    finally:
        v.stop()
    assert not any(v.ear._held), "a talk that ended left sound"
    assert voice.Voice(kind="off").feed(bytearray(b"xx")) is False


def test_whisper_is_told_how_much_to_look_at():
    assert hear.window(1.2) == hear.window(hear.WAITS_S + 0.25) == hear.CTX_LEAST == 512 and hear.window(25) == 1346
    assert hear.window(29) == hear.CTX_MOST
    sent = []

    class Told(hear.Whisper):
        def _request(self, method, path, body=None, headers=None, timeout=30):
            sent.append(bytes(body))
            return 200, b'{"text": "ok"}'

    Told(["x"], "x")._ask(Told(["x"], "x")._wrap(bytearray(32000 * 10), "Rain clouds, Rocks."))
    assert b'name="audio_ctx"\r\n\r\n608\r\n' in sent[0], sent[0][:400]
    assert b'name="prompt"\r\n\r\nRain clouds, Rocks.\r\n' in sent[0]


def test_a_long_turn_is_heard_while_it_is_said():
    asked = []

    class Watched(hear.Whisper):
        def _ask_once(self, wav, prompt, steps):
            asked.append((time.time(), len(wav), prompt))
            return super()._ask_once(wav, prompt, steps)

    ear = Watched([sys.executable, "-B", str(HERE / "voice" / "stand_ins.py"), "whisper-server"],
                  HERE / "voice" / "stand_ins.py")
    assert ear.start()
    try:
        # A letter is a hundredth of a second; the spaces are the quietest.
        said = "".join("%-100s" % (w * 12) for w in ("one ", "two ", "six ", "ten ", "red ", "sun "))
        whole = stand_ins.as_sound(said * 3)
        del asked[:]
        for at in range(0, len(whole), 16000):
            assert ear.feed(bytearray(whole[at:at + 16000])) is True
        end = time.time() + 20
        while ear._worker and time.time() < end:
            time.sleep(0.01)
        ahead = len(asked)
        assert ahead >= 2, "nothing was heard before the button was let go"
        assert asked[0][2] == "" and "one" in asked[1][2], "a piece is not told what came before"
        got = ear.done(("Rocks",)).text
        assert len(asked) == ahead + 1 and asked[-1][1] < 9 * 32000, "the rest was not only the rest"
        for w in ("one", "two", "six", "ten", "red", "sun"):
            assert w in got, got
        assert not any(ear._held) and ear._got == []
        # The same all at once, and a turn thrown away while a piece is heard.
        assert "sun" in ear.hear(bytearray(whole)).text
        ear.feed(bytearray(whole))
        ear.drop()
        time.sleep(0.3)
        assert ear._got == [] and ear.done().why == "short"
    finally:
        ear.stop()


def test_a_hearing_that_runs_on_is_ended():
    tried, said = [], []

    class Slow(hear.Whisper):
        def _request(self, method, path, body=None, headers=None, timeout=30):
            tried.append((timeout, bytes(body)))
            if len(tried) < runs_on:
                raise TimeoutError
            return 200, b'{"text": "yes"}'

        def _alive(self):
            return True

    loud = stand_ins.as_sound("hello there" + " " * 40)
    for runs_on, text in ((2, "yes"), (3, "")):
        del tried[:]
        slow = Slow(["x"], "x", said.append)
        slow._state, slow._usual = "ready", 0.1
        got = slow.hear(bytearray(loud), ("Rocks",))
        assert got == (text, "" if text else "unclear") and slow.state() == "ready"
        assert [t for t, _b in tried] == [3, 3], tried
        assert b"Rocks" in tried[0][1] and b"Rocks" not in tried[1][1]
    slow._usual = 1.0                       # a slow computer is given longer
    assert slow._limit(1500) > slow._limit(512) > 3 and len(said) == 2


def test_sound_that_cannot_be_wiped_is_refused():
    try:
        hear.Hearing().hear(b"\0" * 9000)
        raise AssertionError("it took bytes, which stay in memory as they are")
    except TypeError:
        pass


def test_nobody_spoke():
    v = made(voice.Voice(kind="stand-in"))
    try:
        assert v.hear(bytearray(100)).why == "short"
        assert v.hear(bytearray(64000)).why == "quiet"
        assert v.hear(bytearray(array.array("h", [900] * 32000).tobytes())).why == "quiet"
        assert v.hear(bytearray(array.array("h", [901, -901] * 16000).tobytes())) == ("", "unclear")
        assert v.hear(bytearray(stand_ins.as_sound("yes" + " " * 40))).text == "yes"     # under a second
        long = bytearray(stand_ins.as_sound("a" * 3000))
        assert len(v.hear(long).text) < 2100 and not any(long)                # 20 s and no more
    finally:
        v.stop()


def test_noises_are_no_words():
    assert hear.clean(" [BLANK_AUDIO]\n") == ""
    assert hear.clean("(door slams) Rain clouds. *sighs*") == "Rain clouds."
    assert hear.clean(" \u266a \u266a ") == "" and hear.clean(" . ") == ""
    assert hear.clean("\u00e9t\u00e9") == "\u00e9t\u00e9"


def test_one_thing_over_and_over_is_said_once():
    assert hear.clean("On the cat. " * 40) == "On the cat."
    assert hear.clean("On the cat.\n On the cat. On the cat. On the cat. On the") == "On the cat. On the"
    assert hear.clean("Make it faster. make it faster!") == "Make it faster."
    assert hear.clean("yes Rain clouds Rain clouds Rain clouds") == "yes Rain clouds"
    assert hear.clean("no " * 30) == "no"
    assert hear.clean("a fox catches f*ck. Falling stars *sighs*") == "a fox catches Falling stars"
    for said in ("no no no", "very very big", "Tap, tap, tap!", "an analog clock",
                 "a fox and a fox cub and a hen"):
        assert hear.clean(said) == said


def test_the_ear_cannot_be_reached_by_a_page_that_guesses():
    v = made(voice.Voice(kind="stand-in"))
    try:
        ear = v.ear
        assert len(ear._path) > 20
        path, ear._path = ear._path, ""
        assert ear._request("GET", "/health")[0] == 404
        ear._path = path
    finally:
        v.stop()


def test_the_voice_begins_before_the_line_is_whole():
    v = made(voice.Voice(kind="stand-in"))
    try:
        began = time.time()
        pieces = v.sound(v.say("Here it is. STALL and the rest."))
        head, first = next(pieces), next(pieces)
        assert time.time() - began < 0.25, "it waited for the whole line"
        assert head[:4] == b"RIFF" and head[40:44] == b"\xdb\xff\xff\xff"
        assert stand_ins.as_words(first + b"".join(pieces)).split() == "Here it is. STALL and the rest.".split()
        assert v.sound(999) is None
    finally:
        v.stop()


def test_a_line_that_is_wanted_goes_first():
    v = made(voice.Voice(kind="stand-in"))
    try:
        v.keep(["STALL one", "STALL two", "STALL three", "STALL four", "Hello."])
        time.sleep(0.05)
        began = time.time()
        assert stand_ins.as_words(spoken(v, "Now.")[44:]).strip() == "Now."
        assert time.time() - began < 0.7, "it waited behind the lines made ahead"
        assert stand_ins.as_words(spoken(v, "STALL four")[44:]).strip() == "STALL four"
        time.sleep(1)
        whole = v.sound(v.say("Hello."))
        head = next(whole)
        assert int.from_bytes(head[40:44], "little") == len(b"".join(whole)), "a kept line knows its length"
        v.prepare(["Rain clouds."])
        v.hush()
        assert "Rain clouds." in v.mouth._ahead, "made for the answer, and gone before it"
        v.hush(everything=True)
        assert v.mouth._ahead == {} and "Hello." in v.mouth._fixed
    finally:
        v.stop()


def test_the_voice_comes_back():
    log = []
    v = made(voice.Voice(log.append, "stand-in"))
    try:
        broken = v.say("BREAK")
        v.keep(["Kept through it."])
        assert b"".join(v.sound(broken)) == b""
        made(v)
        time.sleep(0.3)
        assert v.mouth._fixed["Kept through it."].done, "a line that waited was thrown away"
        assert stand_ins.as_words(spoken(v, "Hello again.")[44:]).strip() == "Hello again."
        for _ in range(10):
            spoken(v, "More.")
        assert v.sound(1) is None, "old lines are kept"
    finally:
        v.stop()


def test_what_a_line_may_hold():
    from voice import speak
    assert speak.readable("a [[b]]\nc") == "a b c"
    v = made(voice.Voice(kind="stand-in"))
    try:
        assert v.say("  ") is None
    finally:
        v.stop()
    assert v.say("Hello.") is None


def test_no_program_is_left():
    v = made(voice.Voice(kind="stand-in"))
    ear, mouth = v.ear._proc, v.mouth._proc
    v.stop()
    assert ear.poll() is not None and mouth.poll() is not None
    v = voice.Voice(kind="stand-in")
    t = threading.Thread(target=v.ear.start)
    t.start()
    time.sleep(0.05)
    v.stop()                                        # while it is still loading
    t.join()
    assert v.ear._proc is None and v.ear.state() == "off"
    v = made(voice.Voice(kind="stand-in"))          # and while it comes back
    v.hear(bytearray(stand_ins.as_sound("BREAK" + " " * 40)))
    spoken(v, "BREAK")
    v.stop()
    assert v.state() == {"hearing": "off", "speaking": "off"}, v.state()
    assert v.ear._proc is None and v.mouth._proc is None


def try_kind(kind):
    """The same talk with programs that really speak and hear. Their voice is
    the only one used: no person is recorded for a test."""
    log = []
    began = time.time()
    v = made(voice.Voice(log.append, kind))
    print("  both ready after %.1f s" % (time.time() - began))
    right = asked = 0
    try:
        for text in ("Rain clouds.", "Yes, with a word and a picture.", "The second one.",
                     "A dragon who catches stars.", "Make it faster."):
            began = time.time()
            pieces = v.sound(v.say(text))
            first = next(pieces)
            to_voice = time.time() - began
            pcm = at_16k(first + b"".join(pieces))
            seconds = len(pcm) / 32000
            kept, before, started, began = bytes(pcm), files(), len(written), time.time()
            got = v.hear(pcm)
            to_words = time.time() - began
            assert not any(pcm) and written[started:] == []
            needles = [kept[len(kept) // 2:len(kept) // 2 + 400]]
            for path, now in files().items():
                if before.get(path) != now:
                    assert not holds(path, needles), "%s holds the sound" % path
            want, have = (set(t.lower().replace(".", "").replace(",", "").split()) for t in (text, got.text))
            right, asked = right + len(want & have), asked + len(want)
            print("  %.1f s of sound: voice began after %.2f s, words after %.2f s: %s"
                  % (seconds, to_voice, to_words, got.text or "(%s)" % got.why))
            assert not got.text or got.text not in " ".join(log)
    finally:
        v.stop()
    print("  %d of %d words heard right" % (right, asked))
    return right, asked


if __name__ == "__main__":
    for name, fn in list(globals().items()):
        if name.startswith("test_"):
            fn()
            print("ok", name, flush=True)
    if "--windows" in sys.argv:
        print("Windows' own voice and ear")
        try_kind("windows")
    if "--real" in sys.argv:
        print("whisper.cpp and Piper")
        good, all_ = try_kind("installed")
        assert good >= all_ * 0.8, "too few words were heard right"
