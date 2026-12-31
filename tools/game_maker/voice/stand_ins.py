# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Stand-ins for whisper.cpp and Piper: the same doors, none of the work.

    python stand_ins.py whisper-server -m x --host 127.0.0.1 --port N ...
    python stand_ins.py piper

The voice "speaks" a line by writing its letters as samples, and the ear
reads them back, so what is said to one is heard by the other to the letter,
on any computer and in a moment. The page, the talk and the tests can run a
whole talk by voice with nothing downloaded: BRAINO_VOICE=stand-in.

A stand-in kinder than the real thing hides faults. So this ear refuses what
whisper-server refuses (another path, a sound that is not a WAV, no file
field), hears nothing in less than a second, as whisper.cpp does, and writes
down a noise as [BLANK_AUDIO]; and this voice speaks sentence by sentence.
Two words are orders, for the tests: BREAK ends the program, and STALL makes
a line take a while.
"""

import array
import json
import struct
import sys
import time
from http.server import BaseHTTPRequestHandler, HTTPServer

RATE = 16000                # one rate for both, so nothing is resampled
EACH = 160                  # samples a letter: 100 letters a second
STEP = 120                  # loudness between two letters
MARK = 32000                # the samples before the first letter


def as_sound(text):
    """text as samples: a mark, then each letter up and down by its number."""
    samples = array.array("h", [MARK, -MARK] * EACH)
    for letter in text.encode("latin-1", "replace"):
        samples.extend([letter * STEP, -letter * STEP] * (EACH // 2))
    if sys.byteorder == "big":
        samples.byteswap()
    return samples.tobytes()


def as_words(data):
    samples = array.array("h")
    samples.frombytes(data[:len(data) // 2 * 2])
    if sys.byteorder == "big":
        samples.byteswap()
    words, at = [], 0
    while at + EACH <= len(samples):
        if samples[at] == MARK:
            at += EACH * 2
            words.append(" ")
            continue
        letter = samples[at + 2]
        if letter > 0 and letter % STEP == 0 and letter // STEP < 256:
            words.append(chr(letter // STEP))
            at += EACH
        else:
            at += 2
    return "".join(words)


class Ear(BaseHTTPRequestHandler):
    prefix = ""

    def log_message(self, *args):
        pass

    def answer(self, status, body):
        body = json.dumps(body).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        self.answer(200, {"status": "ok"}) if self.path == self.prefix + "/health" \
            else self.answer(404, {})

    def do_POST(self):
        body = self.rfile.read(int(self.headers["Content-Length"]))
        if self.path != self.prefix + "/inference":
            return self.answer(404, {})
        at = body.find(b'name="file"')
        wav = body.find(b"RIFF", at)
        if at < 0:
            return self.answer(400, {"error": "no 'file' field in the request"})
        if wav < 0 or body[wav + 8:wav + 16] != b"WAVEfmt " \
                or struct.unpack_from("<HHI", body, wav + 20) != (1, 1, RATE):
            return self.answer(400, {"error": "failed to read audio data"})
        size = struct.unpack_from("<I", body, wav + 40)[0]
        words = as_words(body[wav + 44:wav + 44 + size]) if size >= RATE * 2 else ""
        if "BREAK" in words:
            sys.exit(3)
        self.answer(200, {"text": " %s\n" % (words.strip() or "[BLANK_AUDIO]")})


def ear(argv):
    options = dict(zip(argv, argv[1:]))
    assert options["--host"] == "127.0.0.1" and options["-m"]
    Ear.prefix = options["--request-path"]
    HTTPServer(("127.0.0.1", int(options["--port"])), Ear).serve_forever()


def voice():
    out = sys.stdout.buffer

    def block(data):
        out.write(struct.pack("<I", len(data)) + data)
        out.flush()

    block(json.dumps({"rate": RATE}).encode())
    for line in sys.stdin.buffer:
        text = json.loads(line)["text"]
        if "BREAK" in text:
            sys.exit(3)
        for sentence in text.replace(". ", ".\n").split("\n"):
            if "STALL" in sentence:
                time.sleep(0.3)
            block(as_sound(sentence))
        block(b"")


if __name__ == "__main__":
    ear(sys.argv[2:]) if sys.argv[1] == "whisper-server" else voice()
