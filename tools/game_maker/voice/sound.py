# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Sound as this package passes it about: raw 16-bit samples, one channel,
in memory that can be overwritten. No function here opens a file."""

import array
import struct
import sys

HEAR_RATE = 16000               # what whisper.cpp listens at, and the page sends
LONGEST_S = 20                  # the page stops at this; anything after it is cut
SHORTEST_S = 0.2                # a slip of the button, not a word
QUIET = 90                      # loudest tenth of a second under this is a room, not a voice


def wav_header(rate, size=None):
    """44 bytes in front of raw sound. With no size the sound is still being
    made: the header says "to the end", which players read as it comes."""
    data = 0xFFFFFFFF - 36 if size is None else size
    return struct.pack("<4sI4s4sIHHIIHH4sI", b"RIFF", data + 36, b"WAVE", b"fmt ", 16, 1, 1,
                       rate, rate * 2, 2, 16, b"data", data)


def forget(buffer):
    """Overwrite a buffer where it lies, so that dropping it leaves no sound
    behind in this program's memory."""
    view = memoryview(buffer).cast("B")
    view[:] = bytes(len(view))
    view.release()


def loudest(buffer, rate=HEAR_RATE):
    """The loudness (root mean square) of the loudest tenth of a second. One
    sample in three is enough to tell a voice from a room, and is quick."""
    samples = array.array("h")
    view = memoryview(buffer).cast("B")
    samples.frombytes(view[:len(view) // 2 * 2])
    view.release()
    if sys.byteorder == "big":
        samples.byteswap()
    try:
        step, best = rate // 10, 0.0
        for at in range(0, len(samples), step):
            part = samples[at:at + step:3]
            if len(part) * 3 >= step // 2:
                middle = sum(part) / len(part)      # a microphone's constant offset is not sound
                best = max(best, sum((s - middle) ** 2 for s in part) / len(part))
        return best ** 0.5
    finally:
        forget(samples)
