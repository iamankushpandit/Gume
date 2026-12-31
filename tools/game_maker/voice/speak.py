# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Sound out of words: Piper, on this computer alone.

say() takes a line and gives a number at once; sound(number) gives that
line's WAV as it is made, sentence by sentence, so the voice begins before
the line is finished. Lines that never change are made once a start and kept
in memory (keep()); lines about this game are made ahead when the talk knows
them (prepare()), or when said. No sound is ever in a file.
"""

import itertools
import json
import queue
import struct
import subprocess
import sys
import threading
import time
from collections import OrderedDict
from pathlib import Path

import local

from . import sound as pcm_sound

CHILD = Path(__file__).resolve().parent / "piper_child.py"
SAID_KEPT = 6               # a page may ask for a line twice; an older one is gone
AHEAD_KEPT = 12             # lines made ahead and not said
LONGEST_TEXT = 600


def readable(text):
    """The text as the voice gets it: one line, and no [[ ]], which Piper
    takes for sounds rather than words."""
    return " ".join(text.replace("[", " ").replace("]", " ").split())[:LONGEST_TEXT]


class Line:
    """One line's sound, growing until done."""

    def __init__(self, text, slow):
        self.text, self.slow = text, slow
        self.parts, self.done, self.rate = [], False, None
        self.begun = self.unwanted = False
        self.change = threading.Condition()

    def add(self, data):
        with self.change:
            self.parts.append(data)
            self.change.notify_all()

    def finish(self):
        with self.change:
            self.done = True
            self.change.notify_all()

    def wav(self, wait=20):
        """The header, then the sound as it comes. Ends early, with what there
        is, if nothing comes for `wait` seconds or the line is not wanted."""
        at = 0
        while True:
            with self.change:
                if not self.change.wait_for(lambda: self.done or self.unwanted
                                            or len(self.parts) > at, wait):
                    return
                if self.unwanted:
                    return
                new, whole = self.parts[at:], self.done
            if at == 0 and new:             # a line that failed gives nothing at all
                yield pcm_sound.wav_header(
                    self.rate, sum(len(p) for p in new) if whole else None)
            for data in new:
                yield data
            at += len(new)
            if whole:
                return


class Speaking:
    """A voice program kept loaded. command starts it; it speaks the blocks
    piper_child.py describes."""

    def __init__(self, command, log=lambda line: None, env=None):
        self.command, self.log = [str(c) for c in command], log
        self.env = env
        self._state, self._ended = "off", False
        self._starting = threading.Lock()
        self._lock = threading.Lock()
        self._work = queue.PriorityQueue()
        self._order = itertools.count()
        self._numbers = itertools.count(1)
        self._said = OrderedDict()          # number -> Line
        self._fixed, self._ahead = {}, OrderedDict()
        self._proc = self._worker = None
        self.rate = None

    # ---- starting ----------------------------------------------------------

    def state(self):
        """off, loading, ready or stopped."""
        return self._state

    def start(self):
        """Load it now and stay loaded. Blocks; True once it can speak."""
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
            self._close()
            try:
                self._proc = subprocess.Popen(
                    self.command, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                    stderr=subprocess.DEVNULL, env=self.env, **local.no_window())
                local.ends_with_this_process(self._proc)
                if self._ended:
                    raise OSError("it is not wanted any more")
                first = json.loads(self._block().decode("utf-8"))
                if "error" in first:
                    raise OSError(first["error"])
                self.rate = first["rate"]
            except (OSError, ValueError, KeyError, AttributeError) as e:
                # Nothing has been said yet, so this can hold no word of a talk.
                self.log("The voice did not start: %s" % (str(e) or type(e).__name__))
                self._close()
                self._state = "off" if self._ended else "stopped"
                return False
            if self._ended:                     # stopped while it was loading
                self._close()
                self._state = "off"
                return False
            self._state = "ready"
            if self._worker is None:
                self._worker = threading.Thread(target=self._run, daemon=True)
                self._worker.start()
            self.log("The voice is ready, after %.1f s." % (time.time() - began))
            return True

    def stop(self):
        """End it. One being started again after a failure ends too."""
        self._ended, self._state = True, "off"
        self.hush(everything=True)
        self._close()
        with self._starting:                # one that was loading sees _ended and gives up
            self._close()

    # ---- lines -------------------------------------------------------------

    def keep(self, texts):
        """Lines that never change, made while nobody waits, and kept."""
        for text in texts:
            text = readable(text)
            with self._lock:
                if not text or text in self._fixed:
                    continue
                line = self._fixed[text] = Line(text, False)
            self._put(2, line)

    def prepare(self, texts):
        """Lines that may be said next, made before they are."""
        for text in texts:
            text = readable(text)
            with self._lock:
                if not text or text in self._fixed or text in self._ahead:
                    continue
                line = self._ahead[text] = Line(text, False)
                while len(self._ahead) > AHEAD_KEPT:
                    self._ahead.popitem(last=False)[1].unwanted = True
            self._put(1, line)

    def say(self, text, slow=False):
        """A line to be heard now: its number for sound(), or None when there
        is no voice. A line already made begins at once."""
        text = readable(text)
        if not text or self._state != "ready":
            return None
        with self._lock:
            line = None if slow else self._ahead.pop(text, None) or self._fixed.get(text)
            fresh = line is None
            if fresh:
                line = Line(text, slow)
            number = next(self._numbers)
            self._said[number] = line
            while len(self._said) > SAID_KEPT:
                self._said.popitem(last=False)
        if not line.done:
            # Before anything made ahead. One already queued is queued again,
            # further forward; _run() makes it once.
            self._put(0, line)
        return number

    def sound(self, number):
        """That line's WAV in pieces, or None if there is no such line."""
        with self._lock:
            line = self._said.get(number)
        return line.wav() if line else None

    def hush(self, everything=False):
        """The person speaks or presses: what was being said is not wanted.
        Lines made ahead stay, because they are for the answer to come;
        everything=True, for the end of a talk, drops them too."""
        with self._lock:
            ahead = list(self._ahead.values()) if everything else []
            for line in list(self._said.values()) + ahead:
                if self._fixed.get(line.text) is not line:
                    line.unwanted = True
                    with line.change:
                        line.change.notify_all()
            self._said.clear()
            if everything:
                self._ahead.clear()

    # ---- the program -------------------------------------------------------

    def _put(self, urgency, line):
        self._work.put((urgency, next(self._order), line))

    def _run(self):
        while True:
            _, _, line = self._work.get()
            if line.done or line.unwanted or line.begun:
                continue
            while self._state == "loading":     # it is being started again
                time.sleep(0.02)
            line.begun = True
            if self._state != "ready" or not self._make(line):
                line.finish()
                with self._lock:            # never keep a line with no sound
                    if self._fixed.get(line.text) is line:
                        del self._fixed[line.text]
                    self._ahead.pop(line.text, None)

    def _make(self, line):
        try:
            line.rate = self.rate
            self._proc.stdin.write(json.dumps({"text": line.text, "slow": line.slow}).encode("ascii")
                                   + b"\n")
            self._proc.stdin.flush()
            while True:
                data = self._block()
                if not data:
                    line.finish()
                    return bool(line.parts)
                line.add(data)
        except (OSError, ValueError, AttributeError) as e:
            if self._state == "ready":
                self._state = "loading"
                self.log("The voice stopped (%s) and is being started again." % type(e).__name__)
                threading.Thread(target=self._load, daemon=True).start()
            return False

    def _block(self):
        out = self._proc.stdout
        head = out.read(4)
        if len(head) != 4:
            raise OSError("it ended")
        size = struct.unpack("<I", head)[0]
        if size > 1 << 26:
            raise ValueError("no such block")
        data = out.read(size)
        if len(data) != size:
            raise OSError("it ended")
        return data

    def _alive(self):
        return self._proc is not None and self._proc.poll() is None

    def _close(self):
        proc, self._proc = self._proc, None
        if proc:
            if proc.poll() is None:
                proc.kill()                 # it has nothing to save
            proc.wait()
            for pipe in (proc.stdin, proc.stdout):
                try:
                    pipe.close()
                except OSError:
                    pass


def piper(packages, voice, log=lambda line: None):
    """Piper from its unpacked packages, with one voice, on this Python. -B:
    not even a compiled copy of its own code is written."""
    return Speaking([sys.executable, "-I", "-B", CHILD, packages, voice], log)
