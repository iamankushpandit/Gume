# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A pack into an engine image: a whole game, with no compiler.

    weld(image, pack)            the .wasm
    game(description, images)    checked, packed and welded, from the folder of images

The image says where its own memory ends (the global __heap_base). The pack
goes there as one more data segment, and the global is raised past it, because
a console sizes a game's memory from it. Everything else stays byte for byte.
"""

import struct
from collections import namedtuple
from pathlib import Path

from . import check, edit, parts
from .pack import pack

MEMORY = 65536         # the one page every game declares
ORDER = {1: 1, 2: 2, 3: 3, 4: 4, 5: 5, 13: 6, 6: 7, 7: 8, 8: 9, 9: 10, 12: 11, 10: 12, 11: 13}


class WeldError(Exception):
    """The image is not one of the engine's, or the game does not fit it."""


class Bytes:
    """A stretch of a file. Reading past its end is an error, not the next stretch."""

    def __init__(self, data, at=0, end=None):
        self.data, self.at, self.end = data, at, len(data) if end is None else end
        if self.end > len(data):
            raise WeldError("the file is cut short")

    def take(self, n):
        if n < 0 or self.at + n > self.end:
            raise WeldError("the file is cut short")
        self.at += n
        return self.data[self.at - n:self.at]

    def leb(self, signed=False, bits=32):
        value = shift = 0
        while True:
            b = self.take(1)[0]
            value |= (b & 127) << shift
            shift += 7
            if b < 128:
                break
            if shift >= bits:
                raise WeldError("a number in the file has no end")
        if signed and b & 64:
            value -= 1 << shift
        return value

    def name(self):
        return bytes(self.take(self.leb()))


def sections(data):
    """[(kind, Bytes of its body)], each held to its own end."""
    if data[:8] != b"\0asm\1\0\0\0":
        raise WeldError("this is not a WebAssembly file")
    out, r, last = [], Bytes(data, 8), 0
    while r.at < r.end:
        kind = r.take(1)[0]
        size = r.leb()
        out.append((kind, Bytes(data, r.at, r.at + size)))
        r.take(size)
        if kind:
            if ORDER.get(kind, 0) <= last:
                raise WeldError("the file's parts are out of order")
            last = ORDER[kind]
    return out


def uleb(n):
    out = bytearray()
    while n > 127:
        out.append(n & 127 | 128)
        n >>= 7
    return bytes(out + bytes([n]))


def sleb(n):
    out = bytearray()
    while not -64 <= n < 64:
        out.append(n & 127 | 128)
        n >>= 7
    return bytes(out + bytes([n & 127]))


def _imported_globals(body):
    n = 0
    for _ in range(body.leb()):
        body.name(), body.name()
        kind = body.take(1)[0]
        if kind == 0:
            body.leb()
        elif kind == 1 or kind == 2:
            if kind == 1:
                body.take(1)
            flags = body.leb()
            body.leb()
            if flags & 1:
                body.leb()
        elif kind == 3:
            body.take(2)
            n += 1
        else:
            raise WeldError("the file brings in something unknown")
    return n


def _exported(body, name):
    for _ in range(body.leb()):
        this, kind, index = body.name(), body.take(1)[0], body.leb()
        if this == name and kind == 3:
            return index
    return None


def _globals(body):
    """[(type and mutability, the opcode, value)], every one a plain number."""
    out = []
    for _ in range(body.leb()):
        head, op = bytes(body.take(2)), body.take(1)[0]
        if head[0] != 0x7F or op != 0x41:
            raise WeldError("a global of the image is not a plain number")
        out.append((head, body.leb(signed=True)))
        if body.take(1) != b"\x0b":
            raise WeldError("a global of the image is not a plain number")
    return out


def _again(body):
    return Bytes(body.data, body.at, body.end)


def _base(found):
    """(which global __heap_base is, all the globals)."""
    if 7 not in found or 6 not in found:
        raise WeldError("the image does not say where its memory ends")
    index = _exported(_again(found[7]), b"__heap_base")
    skip = _imported_globals(_again(found[2])) if 2 in found else 0
    all_of = _globals(_again(found[6]))
    if index is None or not 0 <= index - skip < len(all_of):
        raise WeldError("the image does not say where its memory ends")
    return index - skip, all_of


def heap_base(data):
    index, all_of = _base({k: b for k, b in sections(data) if k})
    return all_of[index][1]


def weld(image, packed):
    inside = sections(image)
    index, all_of = _base({k: b for k, b in inside if k})
    head, base = all_of[index]
    if base % 16 or not 0 < base < MEMORY:
        raise WeldError("the image's memory does not end where a game can go")
    all_of[index] = (head, base + len(packed) + struct.unpack_from("<H", packed, 8)[0])
    if all_of[index][1] > MEMORY:
        raise WeldError("the game is larger than a console's memory")
    segment = b"\0\x41" + sleb(base) + b"\x0b" + uleb(len(packed)) + packed
    out, done = bytearray(image[:8]), False

    def put(kind, body):
        out.extend(bytes([kind]) + uleb(len(body)) + body)
    for kind, body in inside:
        whole = bytes(body.data[body.at:body.end])
        if kind == 6:
            whole = uleb(len(all_of)) + b"".join(h + b"\x41" + sleb(v) + b"\x0b" for h, v in all_of)
        elif kind == 12:
            whole = uleb(_again(body).leb() + 1)
        elif kind == 11:
            count = body.leb()
            whole, done = uleb(count + 1) + bytes(body.data[body.at:body.end]) + segment, True
        put(kind, whole)
        if kind == 10 and 11 not in [k for k, _b in inside]:
            put(11, b"\1" + segment)
            done = True
    if not done:
        raise WeldError("the image has no program in it")
    return bytes(out)


# Does a small ESP32 board play a game made as a cartridge? Turn it on in the
# change that makes one play there; budget.py's sentence about such a board
# follows from it, and no other file may say it.
SMALL_BOARDS_PLAY_CARTRIDGES = False


def _into_cartridge(image, packed):
    """The pack into an engine for the paged processor (`game.rv`). Its layout is
    not settled; until it is, such a game goes on the card in two files."""
    raise WeldError("this kind of engine takes the game as a file of its own beside it")


# The kinds of engine image: how a file of it begins, what it ends in, and how a pack goes in.
# "wasm" plays now; "cartridge" is to be read from the card a page at a time, whatever its size.
Kind = namedtuple("Kind", "starts ending join")
KINDS = {"wasm": Kind(b"\0asm", ".wasm", weld), "cartridge": Kind(None, ".rv", _into_cartridge)}


def kind_of(image):
    """Which kind of engine image these bytes are; everything asks this, never a file's name."""
    return next((name for name, k in KINDS.items() if k.starts and image.startswith(k.starts)), "cartridge")


def image_name(description, kind="wasm"):
    chosen = set(parts.of(description))
    return "bge-%s%s" % ("+".join(p for p in parts.NAMES if p in chosen), KINDS[kind].ending)


class Unread(Exception):
    """Words of the model's that no adult has read: .words is [(path, words)]."""

    def __init__(self, words):
        super().__init__("Nobody has read this yet: %s" % "; ".join(w for _p, w in words[:5]))
        self.words = words


def for_card(description, images, apart=False, kind="wasm"):
    """The game for a card: game(), and refused while a word of the model's is
    unread. Who wrote what is in the description alone, never in the game."""
    left = edit.unread(description)
    if left:
        raise Unread(left)
    return game(description, images, apart=apart, kind=kind)


def game(description, images, preview=None, apart=False, kind="wasm"):
    """The game's file, or with `apart` (the engine image, the pack), for a card
    that holds the pack in a file of its own. ValueError, with the first reason,
    if it is not a game."""
    if preview is None:
        bad = check.refuses(description)
        if bad:
            raise ValueError(bad[0].why)
    path = Path(images) / image_name(description, kind)
    try:
        image = path.read_bytes()
    except OSError:
        raise WeldError("the engine for this kind of game is not here (%s)" % path.name)
    packed = pack(description, preview)
    return (image, packed) if apart else KINDS[kind].join(image, packed)
