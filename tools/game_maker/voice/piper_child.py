# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Piper in a program of its own: a line of text in, its sound out.

    python -I -B piper_child.py <Piper's packages> <voice.onnx>

speak.py starts it and keeps it. Piper's own command line can do this too
(--output-raw), but says nothing where one sentence's sound ends and the next
begins, so this says it. On stdin one JSON object a line, {"text", "slow"};
on stdout blocks of a 4-byte length and that many bytes:

    the first block   JSON: {"rate": 22050}, or {"error": "..."} and it ends
    then, for a line  a block for each sentence as it is made, then an empty one

It writes no file and says nothing on stderr about what it reads out.

The engine under Piper, ONNX Runtime, can report to its makers over the
internet: from 1.29 on its published builds do so unless told not to. The one
pinned (versions.lock.json) is from before that and has no such code. It is
told not to all the same, before it is loaded, and Windows' trace events are
turned off too, so that raising the pin one day cannot bring it back unseen.
"""

import json
import os
import struct
import sys

PAUSE_S = 0.25          # between two sentences; Piper itself leaves none
SLOW = 1.25             # for the words said to somebody hurt or afraid


def main():
    os.environ["ORT_DISABLE_TELEMETRY"] = "1"
    packages, voice_file = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
    out, sys.stdout = sys.stdout.buffer, sys.stderr     # nothing but blocks goes out

    def block(data):
        out.write(struct.pack("<I", len(data)))
        out.write(data)
        out.flush()

    try:
        sys.path.insert(0, packages)
        import onnxruntime
        onnxruntime.disable_telemetry_events()
        import piper_tts
        # espeak-ng opens its data by a name in the system's code page, which
        # a letter outside it in a person's folder would break. So: from there.
        os.chdir(os.path.dirname(piper_tts.__file__))
        voice = piper_tts.PiperVoice.load(voice_file, espeak_data_dir="espeak-ng-data")
        rate = voice.config.sample_rate
        for _ in voice.synthesize("Ready."):        # the first is always slower
            pass
    except Exception as e:                          # noqa: BLE001 -- told to speak.py
        block(json.dumps({"error": "%s: %s" % (type(e).__name__, e)}).encode("utf-8"))
        return 1
    block(json.dumps({"rate": rate}).encode("utf-8"))
    pause = bytes(int(rate * PAUSE_S) * 2)
    for line in sys.stdin.buffer:
        try:
            asked = json.loads(line.decode("utf-8"))
            how = piper_tts.SynthesisConfig(
                length_scale=voice.config.length_scale * SLOW if asked.get("slow") else None)
            for n, chunk in enumerate(voice.synthesize(asked["text"], how)):
                data = chunk.audio_int16_bytes
                if data:
                    block(pause + data if n else data)
        except Exception:                           # noqa: BLE001 -- that line stays unsaid
            pass
        block(b"")
    return 0


if __name__ == "__main__":
    sys.exit(main())
