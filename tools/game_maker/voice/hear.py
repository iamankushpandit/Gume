# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Words out of sound: whisper.cpp's server, on this computer alone.

The page sends one turn's sound as raw 16-bit samples; hear() puts a WAV
header in front of it in memory, gives it to whisper on 127.0.0.1, takes the
words and overwrites the sound. Nothing here writes a file, and no line that
is logged holds a word that was heard.

What was read in whisper.cpp 1.9.2's own source (examples/server/server.cpp)
before trusting it with this:

  - it writes the sound to a file only with --convert, which is not given, so
    a WAV is read from memory; try_parts.py watches the real program for it;
  - it prints the words only with --print-realtime, not given either, and its
    output goes nowhere in any case;
  - it lets every web page read its answers (Access-Control-Allow-Origin: *)
    and has a /load that swaps the model. So it listens on a port chosen
    afresh each start and under a path nobody can guess;
  - it keeps the last sound's features and words in its own memory until the
    next sound or its end. They are in no file; that is as far as it can be
    promised.
"""

import http.client
import json
import os
import re
import secrets
import socket
import subprocess
import threading
import time
from collections import namedtuple
from pathlib import Path

import local

from . import sound

# text: the words, or "". why: "" when there are words, else what happened:
#   short     the button was let go at once
#   quiet     nobody spoke, or the microphone is off
#   unclear   something was said, and no word was made out
#   loading   hearing is not ready yet
#   stopped   the program failed; it is being started again
Heard = namedtuple("Heard", "text why")

# whisper.cpp looks at 30 seconds however short the sound is, unless told how
# much of its window to use: 50 steps a second, 1500 in all. Measured on the
# maintainer's laptop, 30 December 2026, with the full base model, 6 threads
# and this margin: a sentence heard in 0.7 s in the middle and 1.1 at most;
# with the whole window, 3.7.
CTX_A_SECOND, CTX_MOST, CTX_MARGIN, CTX_LEAST = 50, 1500, 96, 512
# And never less than 512 of them: with a shorter window a short sentence was
# now and then heard over and over, ten times as long as the others, most of
# all when told what to expect. With 512, none was, in a thousand tries; with
# 640 some were again, so this is a number to measure and not to reason about
# (GitHub's computers, 31 December 2026; try_parts.py settings).
#
# Timestamps stay on although nobody reads them: without them, and with a
# short window, about half of the short sentences were heard over and over,
# for 5 to 19 s (GitHub's computers, 31 December 2026).
HOW = {"response_format": "json", "beam_size": "1", "best_of": "1"}
THREADS_MOST = 6                # 8 were no faster, and the voice needs some


def window(seconds):
    return min(CTX_MOST, max(CTX_LEAST, int(seconds * CTX_A_SECOND) + CTX_MARGIN))


# While somebody speaks, a piece is heard as soon as this many seconds wait,
# cut at the quietest tenth of a second between these two; when the button is
# let go only the rest is left. Eight seconds fill the smallest window, so
# anything shorter takes as long to hear; cut every three seconds, words were
# lost at the cuts and nothing was gained (GitHub's computers, 31 December
# 2026). Most turns are shorter and are never cut.
WAITS_S, CUT_FROM_S, CUT_TO_S = 8.0, 5.0, 7.5
BEFORE = 150                    # letters of what was already heard, told with the next piece


def quietest(pcm, start, end):
    """Where to cut 16-bit sound between two byte offsets: the middle of its
    quietest tenth of a second."""
    view = memoryview(pcm)[start:end].cast("h")
    step = sound.HEAR_RATE // 40
    try:
        loud = [sum(abs(s) for s in view[at:at + 4 * step:3])
                for at in range(0, len(view) - 4 * step + 1, step)]
    finally:
        view.release()
    return start + (loud.index(min(loud)) + 2) * step * 2


def once(text):
    """Told what to expect, whisper.cpp can say one thing over and over ("On
    the cat. On the cat. ..."). Two words or more said again at once, however
    they are written, are said once; one word only from the fourth time on,
    because people do say "no no no"."""
    words = text.split()
    plain = [re.sub(r"\W", "", w).lower() for w in words]
    at = 0
    while at < len(words):
        for many in range(1, (len(words) - at) // 2 + 1):
            end = at + many
            while plain[end:end + many] == plain[at:at + many]:
                end += many
            if end - at > (many if many > 1 else 3):
                del words[at + many:end], plain[at + many:end]
        at += 1
    return " ".join(words)


# Noises whisper writes down as words: [BLANK_AUDIO], (door slams), *sighs*.
_NOISE = re.compile(r"\[[^\]]*\]|\([^)]*\)|\*[^*]*\*|<\|[^|]*\|>|[\u266a\u266b]")


# A word with a star inside is a swear word written politely; one was "heard"
# where "falling" was said.
_STARRED = re.compile(r"\S*\w\*+\w\S*")


def clean(text):
    text = _STARRED.sub(" ", text or "")
    text = " ".join(_NOISE.sub(" ", text or "").split())
    text = once(text)
    return text if re.search(r"\w", text) else ""


def _bytes(seconds):
    return int(seconds * sound.HEAR_RATE) * 2


class Hearing:
    """What every way of hearing does alike. A subclass starts its program in
    _open(), and answers one WAV in _ask()."""

    name = "hearing"
    ahead = False           # hears pieces while somebody still speaks

    def __init__(self, log=lambda line: None):
        self.log = log
        self._state, self._ended = "off", False
        self._turn = threading.Lock()       # one sound at a time
        self._starting = threading.Lock()
        # Room for the longest turn, made once: a buffer that grows leaves
        # copies of the sound behind where it was.
        self._held = bytearray(sound.LONGEST_S * sound.HEAR_RATE * 2)
        self._filled = 0
        self._feeding = threading.Lock()
        self._forget_pieces()

    # ---- starting ----------------------------------------------------------

    def state(self):
        """off, loading, ready or stopped."""
        return self._state

    def start(self):
        """Load it now and stay loaded. Blocks; True once it can hear."""
        self._ended = False
        return self._load()

    def _load(self):
        with self._starting:
            if self._ended:
                return False
            if self._state == "ready" and self._alive():
                return True
            self._state = "loading"
            began = time.time()
            try:
                self._open()
                # The first sound is always slower: let it be a silent one.
                self._ask(self._wrap(bytearray(sound.HEAR_RATE * 2), ""))
            except Exception as e:                   # noqa: BLE001 -- said, not raised
                self._close()
                self._state = "off" if self._ended else "stopped"
                self.log("Hearing did not start (%s)." % type(e).__name__)
                return False
            if self._ended:                     # stopped while it was loading
                self._close()
                self._state = "off"
                return False
            self._state = "ready"
            self.log("Hearing is ready, after %.1f s." % (time.time() - began))
            return True

    def stop(self):
        """End it. One being started again after a failure ends too."""
        self._ended, self._state = True, "off"
        self.drop()
        self._close()
        with self._starting:                # one that was loading sees _ended and gives up
            self._close()

    # ---- one turn ----------------------------------------------------------

    def hear(self, pcm, hints=()):
        """The words in pcm, a bytearray of 16-bit samples at 16 kHz. pcm is
        overwritten before this returns, whatever happens. hints are words
        likely to come, such as the three picks on the screen."""
        if not isinstance(pcm, bytearray):
            raise TypeError("sound must come in a bytearray, which can be overwritten")
        try:
            return self._hear(pcm, hints)
        finally:
            sound.forget(pcm)

    def feed(self, piece):
        """More of a turn, while the button is held: a bytearray, which is
        overwritten. False once the longest turn is full; the rest is dropped."""
        if not isinstance(piece, bytearray):
            raise TypeError("sound must come in a bytearray, which can be overwritten")
        with self._feeding:
            size = min(len(piece), len(self._held) - self._filled)
            view = memoryview(piece)
            self._held[self._filled:self._filled + size] = view[:size]
            view.release()
            self._filled += size
            sound.forget(piece)
            if self.ahead and self._state == "ready" and not self._worker \
                    and self._filled - self._at > _bytes(WAITS_S):
                self._worker = threading.Thread(target=self._hear_ahead, args=(self._turns,),
                                                daemon=True)
                self._worker.start()
            return self._filled < len(self._held)

    def done(self, hints=()):
        """The button is let go: the words in everything fed since the last."""
        with self._feeding:
            self._let_go, worker = True, self._worker
        if worker:
            worker.join()                   # the piece it is at; it begins no other
        with self._feeding:
            pcm = self._copy(self._at, self._filled)
            got = self._got
            self._wipe_held()
        try:
            return self._hear(pcm, hints, got)
        finally:
            sound.forget(pcm)

    def drop(self):
        """The turn is not wanted: what was fed is overwritten, unheard."""
        with self._feeding:
            self._wipe_held()

    def _wipe_held(self):
        view = memoryview(self._held)
        sound.forget(view[:self._filled])
        view.release()
        self._filled = 0
        self._forget_pieces()

    def _forget_pieces(self):
        self._turns = getattr(self, "_turns", 0) + 1    # a piece of an older turn is not kept
        self._at, self._got, self._worker, self._let_go = 0, [], None, False

    def _copy(self, start, end):
        out = bytearray(end - start)
        view = memoryview(self._held)
        out[:] = view[start:end]
        view.release()
        return out

    def _hear_ahead(self, turn):
        """In a thread of its own, until too little waits or the button is
        let go. A piece that failed is left for done(), which says so."""
        while True:
            with self._feeding:
                if turn != self._turns:
                    return
                if self._let_go or self._filled - self._at <= _bytes(WAITS_S):
                    self._worker = None
                    return
                end = quietest(self._held, self._at + _bytes(CUT_FROM_S), self._at + _bytes(CUT_TO_S))
                piece, before = self._copy(self._at, end), " ".join(self._got)
            try:
                words = self._piece(piece, before[-BEFORE:])
            except Exception:                        # noqa: BLE001 -- done() meets it too
                with self._feeding:
                    if turn == self._turns:
                        self._let_go = True
                return
            finally:
                sound.forget(piece)
            with self._feeding:
                if turn != self._turns:
                    return
                self._at = end
                self._got.append(words)

    def _piece(self, pcm, prompt):
        """The words in one piece of sound, "" when nobody speaks in it."""
        if sound.loudest(pcm) < sound.QUIET:
            return ""
        wav = self._wrap(pcm, prompt)
        try:
            with self._turn:
                return clean(self._ask(wav))
        finally:
            for part in wav:
                if isinstance(part, bytearray):
                    sound.forget(part)

    def _hear(self, pcm, hints, got=()):
        if self._state in ("off", "loading"):
            return Heard("", "loading")
        if self._state == "stopped" or not self._alive():
            self._again()
            return Heard("", "stopped")
        got = [w for w in got if w]
        if len(pcm) < _bytes(sound.SHORTEST_S):
            return Heard(once(" ".join(got)), "" if got else "short")
        if sound.loudest(pcm) < sound.QUIET:
            return Heard(once(" ".join(got)), "" if got else "quiet")
        # What comes next is likelier after what was said than among the picks.
        prompt = ", ".join(hints)[:200] + "." if hints else ""
        at, most = 0, min(len(pcm), _bytes(sound.LONGEST_S))
        try:
            while self.ahead and most - at > _bytes(WAITS_S):       # sent all at once
                end = quietest(pcm, at + _bytes(CUT_FROM_S), at + _bytes(CUT_TO_S))
                piece = pcm[at:end]
                try:
                    got.append(self._piece(piece, " ".join(got)[-BEFORE:] or prompt))
                finally:
                    sound.forget(piece)
                at = end
            piece = pcm[at:most]
            try:
                got.append(self._piece(piece, " ".join(got)[-BEFORE:] or prompt))
            finally:
                sound.forget(piece)
        except Exception as e:                       # noqa: BLE001
            # Its type alone: a message can hold what was being read.
            self.log("Hearing stopped (%s) and is being started again." % type(e).__name__)
            self._again()
            return Heard("", "stopped")
        words = clean(" ".join(w for w in got if w))
        return Heard(words, "" if words else "unclear")

    def _again(self):
        self._state = "loading"
        self._close()
        threading.Thread(target=self._load, daemon=True).start()

    def _wrap(self, pcm, prompt):
        """pcm as a WAV in a new bytearray, with what to expect beside it: a
        tuple whose bytearrays are overwritten after the turn."""
        size = min(len(pcm) // 2 * 2, sound.LONGEST_S * sound.HEAR_RATE * 2)
        # whisper.cpp hears nothing in less than a second, and "yes" is less.
        padded = max(size + sound.HEAR_RATE // 2, int(1.2 * sound.HEAR_RATE) * 2)
        wav = bytearray(44 + padded)
        wav[:44] = sound.wav_header(sound.HEAR_RATE, padded)
        view = memoryview(pcm)
        wav[44:44 + size] = view[:size]
        view.release()
        return wav, prompt

    def _open(self):
        raise NotImplementedError

    def _ask(self, wrapped):
        raise NotImplementedError

    def _alive(self):
        return True

    def _close(self):
        pass


class Whisper(Hearing):
    """whisper-server with one model, kept loaded.

    command: the program and anything that goes before its options (the
    stand-in is a Python script). model: the model's file."""

    name = "whisper.cpp"
    ahead = True

    def __init__(self, command, model, log=lambda line: None, language="en", threads=None):
        super().__init__(log)
        self.command, self.model, self.language = [str(c) for c in command], Path(model), language
        self.threads = threads or max(1, min(THREADS_MOST, (os.cpu_count() or 2) // 2))
        self._proc = self._port = self._path = None
        self._usual = None                  # seconds for a second of silence, as it loaded

    def _open(self):
        with socket.socket() as s:
            s.bind(("127.0.0.1", 0))
            self._port = s.getsockname()[1]
        self._usual = None
        self._path = "/" + secrets.token_urlsafe(16)
        # The model is named from its own folder: whisper.cpp cannot open a
        # path with a letter outside the system's code page in it on Windows,
        # and a person's name can be in the path.
        argv = self.command + [
            "-m", self.model.name, "--host", "127.0.0.1", "--port", str(self._port),
            "--request-path", self._path, "-l", self.language, "-t", str(self.threads),
            "--no-fallback"]
        self._proc = subprocess.Popen(argv, cwd=str(self.model.parent), stdin=subprocess.DEVNULL,
                                      stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                                      **local.no_window())
        local.ends_with_this_process(self._proc)
        end = time.time() + 120             # a cold disk, a slow computer
        while time.time() < end and not self._ended:
            if self._proc.poll() is not None:
                raise OSError("it ended with %s" % self._proc.returncode)
            try:
                if self._request("GET", "/health", timeout=5)[0] == 200:
                    return
            except OSError:
                pass
            time.sleep(0.05)
        raise TimeoutError

    def _request(self, method, path, body=None, headers=None, timeout=30):
        """The status and the answer. http.client and not urllib: it sends a
        bytearray as it lies, without a copy that could not be overwritten,
        and no proxy setting can carry it elsewhere."""
        c = http.client.HTTPConnection("127.0.0.1", self._port, timeout=timeout)
        try:
            c.request(method, self._path + path, body=body, headers=headers or {})
            answer = c.getresponse()
            return answer.status, answer.read()
        except http.client.HTTPException as e:
            raise OSError(type(e).__name__) from None
        finally:
            c.close()

    def _limit(self, steps):
        """Seconds a sound may take before it is given up: many times what
        this computer needs, so that only one thing over and over meets it."""
        if self._usual is None:
            return 60
        return min(20, max(3, 6 * self._usual * steps / window(1.2)))

    def _ask(self, wrapped):
        """whisper.cpp ends its work when the connection is closed, so one
        that takes too long costs no more than the limit. It is tried once
        more, looking further and told nothing, which is what mends it."""
        wav, prompt = wrapped
        steps = window((len(wav) - 44) / 2 / sound.HEAR_RATE)
        began = time.time()
        try:
            text = self._ask_once(wav, prompt, steps)
        except TimeoutError:
            if self._usual is None:
                raise
            self.log("A sound took too long to hear and is tried once more.")
            steps = min(CTX_MOST, steps + 256)
            try:
                return self._ask_once(wav, "", steps)
            except TimeoutError:
                return ""
        if self._usual is None:
            self._usual = time.time() - began
        return text

    def _ask_once(self, wav, prompt, steps):
        edge = "braino" + secrets.token_hex(12)
        fields = dict(HOW, audio_ctx=str(steps))
        if prompt:
            fields["prompt"] = prompt
        head = "".join('--%s\r\nContent-Disposition: form-data; name="%s"\r\n\r\n%s\r\n'
                       % (edge, k, v.replace("\r", " ").replace("\n", " "))
                       for k, v in fields.items())
        head += ('--%s\r\nContent-Disposition: form-data; name="file"; filename="turn.wav"\r\n'
                 "Content-Type: audio/wav\r\n\r\n" % edge)
        head, tail = head.encode("utf-8"), ("\r\n--%s--\r\n" % edge).encode("ascii")
        body = bytearray(len(head) + len(wav) + len(tail))
        body[:len(head)] = head
        body[len(head):len(head) + len(wav)] = wav
        body[len(head) + len(wav):] = tail
        try:
            status, answer = self._request("POST", "/inference", body, {
                "Content-Type": "multipart/form-data; boundary=" + edge}, self._limit(steps))
        finally:
            sound.forget(body)
        if status != 200:
            raise OSError("it answered %d" % status)
        return json.loads(answer.decode("utf-8", "replace")).get("text", "")

    def _alive(self):
        return self._proc is not None and self._proc.poll() is None

    def _close(self):
        proc, self._proc = self._proc, None
        if proc and proc.poll() is None:
            proc.kill()                     # it has nothing to save
            proc.wait()
