# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""One game.rv out of a game's C: what every console plays from a card.

    python3 tools/pack_rv.py OUT.rv game.c [more.c ...] [--stack BYTES]
                             [--picture NUMBER=file.png ...]
    python3 tools/pack_rv.py --look FILE.rv

The first compiles the sources for RISC-V (rv32imf, a public instruction set
every ordinary clang can make), and writes them with their pictures and a
check sum for every 512 bytes into one file, laid out as src/vm/GameFile.h
says and reads. The second says what is in one, and whether it is whole.

What the console offers is wasm/braino.h: a call's number is its place there.
What a compiler calls by itself is wasm/rv/help.c, and wasm/rv/game.ld says
where the parts lie. There is no `double`: a game that uses one does not
link, and the linker's own words name it.

It needs clang with the riscv32 target, and ld.lld (Ubuntu: apt install clang
lld). CLANG names another. --picture needs Pillow; nothing else does."""

import argparse
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RV = ROOT / "wasm" / "rv"
PIECE, PROGRAM_AT, MEMORY_AT = 512, 0x10000000, 0x20000000
HEAD = "<4sHH16I"      # src/vm/GameFile.h, GameHead
ROW = "<HHHBBII"       # PictureRow
STACK = 2048
FLAGS = ["--target=riscv32-unknown-elf", "-march=rv32imf", "-mabi=ilp32f", "-mno-relax", "-msmall-data-limit=0",
         "-fno-pic", "-mcmodel=medlow", "-Os", "-ffreestanding", "-fno-builtin", "-nostdlib", "-static",
         "-ffunction-sections", "-fdata-sections", "-fuse-ld=lld"]
WARNINGS = ["-Wall", "-Wextra", "-Werror=implicit-function-declaration", "-Werror=return-type", "-Werror=int-conversion",
            "-Werror=incompatible-pointer-types"]
STARTS = ("init", "frame", "redraw")
PACKED = 1


class PackError(Exception):
    pass


def filled(n):
    return -(-n // PIECE) * PIECE


def limit(rel, name):
    """A number of the firmware's own: `name` in one of its headers."""
    m = re.search(r"\b%s = ([\d *]+)[;,]" % name, (ROOT / rel).read_text(encoding="utf-8"))
    if not m:
        raise PackError("%s: %s was not found" % (rel, name))
    out = 1
    for n in m.group(1).split("*"):
        out *= int(n)
    return out


def limits():
    return {"program": limit("src/vm/Vm.h", "PROGRAM_MAX"), "memory": limit("src/vm/Vm.h", "MEMORY_MAX"),
            "file": limit("src/vm/GameFile.h", "FILE_MAX"), "pictures": limit("src/vm/GameFile.h", "PICTURES_MAX"),
            "stack": limit("src/vm/GameFile.h", "STACK_LEAST"), "side": limit("src/vm/Picture.h", "MOST_W")}


def calls():
    """[(import name, C name)] of wasm/braino.h, in its order."""
    text = (ROOT / "wasm" / "braino.h").read_text(encoding="utf-8")
    return re.findall(r'BRAINO_IMPORT\("(\w+)"\)\s*\w+\s+(braino_\w+)\(', text)


# The API each call came with; those of API 1 are not here.
SINCE = {"file_read": 2, "picture": 3, "fill_shapes": 3}


# ---- the compiler ----------------------------------------------------------

def find_clang():
    for name in [os.environ.get("CLANG")] + ["clang"] + ["clang-%d" % n for n in range(21, 13, -1)]:
        found = name and shutil.which(name)
        if found:
            said = subprocess.run([found, "--print-targets"], capture_output=True, text=True).stdout
            if "riscv32" in said:
                return found
    raise PackError("no clang that can make RISC-V was found (Ubuntu: apt install clang lld), or name one in CLANG")


def sections(elf):
    """{name: (address, bytes or None for .bss, size)} and {symbol: address}."""
    shoff, = struct.unpack_from("<I", elf, 32)
    size, count, names = struct.unpack_from("<HHH", elf, 46)
    heads = [struct.unpack_from("<10I", elf, shoff + i * size) for i in range(count)]

    def text(at):
        return elf[at:elf.index(b"\0", at)].decode()
    out, symbols = {}, {}
    for h in heads:
        out[text(heads[names][4] + h[0])] = (h[3], None if h[1] == 8 else elf[h[4]:h[4] + h[5]], h[5])
        if h[1] == 2:
            for at in range(h[4], h[4] + h[5], 16):
                n, value, _, _, _, where = struct.unpack_from("<IIIBBH", elf, at)
                if where:
                    symbols[text(heads[h[6]][4] + n)] = value
    return out, symbols


def compiled(sources, more=()):
    """The parts of a game, from its sources: a dict for pack()."""
    table = calls()
    with tempfile.TemporaryDirectory() as work:
        stubs, out = Path(work, "calls.s"), Path(work, "game.elf")
        stubs.write_text("".join('.section .text.%s,"ax"\n.global %s\n%s:\n li a7, %d\n ecall\n ret\n' % (c, c, c, i)
                                 for i, (_, c) in enumerate(table)), encoding="utf-8")
        argv = [find_clang()] + FLAGS + WARNINGS + ["-I" + str(ROOT / "wasm")] + list(more)
        argv += ["-Wl,-T," + str(RV / "game.ld"), "-Wl,--gc-sections"] + ["-Wl,-u," + n for n in STARTS]
        done = subprocess.run(argv + ["-o", str(out)] + [str(s) for s in sources] + [str(RV / "help.c"), str(stubs)],
                              capture_output=True, text=True, encoding="utf-8", errors="replace")
        said = (done.stdout + done.stderr).strip()
        if done.returncode or not out.exists():
            raise PackError("it does not compile:\n" + said[:5000])
        parts, symbols = sections(out.read_bytes())
    known = {".text", ".rodata", ".init_array", ".data", ".bss", ".symtab", ".strtab", ".shstrtab", ""}
    odd = [n for n, p in parts.items() if n not in known and p[2]]
    if odd:
        raise PackError("it has parts no console knows: " + ", ".join(sorted(odd)))
    program = bytearray()
    for name in (".text", ".rodata", ".init_array"):
        if name in parts and parts[name][2]:
            at = parts[name][0] - PROGRAM_AT - PIECE
            program += b"\0" * (at - len(program)) + parts[name][1]
    ends = [parts[n][0] + parts[n][2] - MEMORY_AT for n in (".data", ".bss") if n in parts and parts[n][2]]
    if "frame" not in symbols:
        raise PackError("it has no frame()")
    api = max([1] + [SINCE.get(name, 1) for name, c in table if c in symbols])
    return {"program": bytes(program), "data": bytes(parts[".data"][1] or b"") if ".data" in parts else b"",
            "changes": max([0] + ends), "api": api, "said": said, **{n: symbols.get(n, 0) for n in STARTS}}


# ---- pictures --------------------------------------------------------------

def packed_picture(path):
    """(w, h, form, bytes) of an image, as src/vm/Picture.h reads a packed one:
    at most 128 of the panel's colours, and runs of them."""
    from PIL import Image
    img = Image.open(path)
    if img.mode in ("RGBA", "LA", "P"):
        img = Image.alpha_composite(Image.new("RGBA", img.size, (0, 0, 0, 255)), img.convert("RGBA"))
    img = img.convert("RGB")
    if max(img.size) > limits()["side"]:
        raise PackError("%s is larger than %d pixels a side" % (path, limits()["side"]))

    def panel(picture):
        raw = picture.tobytes()
        return [(raw[i] >> 3) << 11 | (raw[i + 1] >> 2) << 5 | raw[i + 2] >> 3 for i in range(0, len(raw), 3)]
    pixels = panel(img)
    if len(set(pixels)) > 128:
        few = img.quantize(128, method=Image.Quantize.MEDIANCUT, kmeans=2, dither=Image.Dither.NONE)
        pixels = panel(few.convert("RGB"))
    colours = sorted(set(pixels))
    place = {c: i for i, c in enumerate(colours)}
    body, last, run = bytearray(), None, 0
    for c in pixels + [None]:
        if c == last:
            run += 1
            continue
        while run:
            n = min(run, 128)
            body.append(127 + n)
            run -= n
        if c is not None:
            body.append(place[c])
        last = c
    head = struct.pack("<4sBBHHHHHII", b"BPIC", PACKED, len(colours) - 1, img.width, img.height, 0, 0, 0, len(body), 0)
    return img.width, img.height, PACKED, head + struct.pack("<%dH" % len(colours), *colours) + bytes(body)


# ---- the file --------------------------------------------------------------

def pack(game, stack=STACK, pictures=()):
    """The bytes of game.rv. `pictures`: [(number, w, h, form, bytes)]."""
    lim = limits()
    out = bytearray(PIECE)
    out += game["program"]
    out += b"\0" * (filled(len(out)) - len(out))
    program = len(out)
    changes, stack = (-(-n // 16) * 16 for n in (game["changes"], stack))
    if stack < lim["stack"]:
        raise PackError("a stack of %d bytes is under the least, %d" % (stack, lim["stack"]))
    if program > lim["program"]:
        raise PackError("its program is %d bytes; the most is %d" % (program, lim["program"]))
    if changes + stack > lim["memory"]:
        raise PackError("it changes %d bytes with its stack; the most is %d" % (changes + stack, lim["memory"]))
    out += game["data"]
    out += b"\0" * (filled(len(out)) - len(out))
    rows = sorted(pictures, key=lambda p: p[:4])
    if len(rows) > lim["pictures"]:
        raise PackError("it has %d pictures; the most is %d" % (len(rows), lim["pictures"]))
    if len({p[:4] for p in rows}) != len(rows):
        raise PackError("two pictures have one number and one size")
    listed = len(out) if rows else 0
    if rows:
        out += b"\0" * filled(16 * len(rows))
    for i, (number, w, h, form, body) in enumerate(rows):
        if not 1 <= number <= 0xFFFF:
            raise PackError("a picture's number is from 1 to 65535, not %d" % number)
        struct.pack_into(ROW, out, listed + 16 * i, number, w, h, form, 0, len(out), len(body))
        out += body
        out += b"\0" * (filled(len(out)) - len(out))
    sums = len(out)
    table = struct.pack("<%dI" % (sums // PIECE), 0, *(zlib.crc32(out[at:at + PIECE]) for at in range(PIECE, sums, PIECE)))
    out += table + b"\0" * (filled(len(table)) - len(table))
    if len(out) > lim["file"]:
        raise PackError("it is %d bytes; the most is %d" % (len(out), lim["file"]))
    head = struct.pack(HEAD, b"BRV1", 1, game["api"], len(out), program, len(game["data"]), changes, stack,
                       game["init"], game["frame"], game["redraw"], listed, len(rows), sums, zlib.crc32(table),
                       game.get("pack", 0), game.get("packFormat", 0), game.get("packParts", 0), 0)
    out[:len(head)] = head[:-4] + struct.pack("<I", zlib.crc32(head[:-4]))
    return bytes(out)


def look(data):
    """What a file says of itself, or PackError: it is not whole."""
    names = ("magic layout api bytes program data changes stack init frame redraw pictures count sums sumOfSums "
             "pack packFormat packParts sumOfHead").split()
    if len(data) < 3 * PIECE or data[:4] != b"BRV1":
        raise PackError("it is not a game.rv")
    h = dict(zip(names, struct.unpack_from(HEAD, data)))
    if h["layout"] != 1 or zlib.crc32(data[:68]) != h["sumOfHead"] or h["bytes"] != len(data) or h["sums"] >= len(data):
        raise PackError("its first piece is damaged, or it is cut short")
    count = h["sums"] // PIECE
    table = data[h["sums"]:h["sums"] + 4 * count]
    if zlib.crc32(table) != h["sumOfSums"]:
        raise PackError("its sums are damaged")
    for i, said in enumerate(struct.unpack("<%dI" % count, table)):
        if i and zlib.crc32(data[i * PIECE:(i + 1) * PIECE]) != said:
            raise PackError("the 512 bytes at %d are damaged" % (i * PIECE))
    h["sha256"] = hashlib.sha256(data).hexdigest()
    h["small"] = small_board(h)
    return h


def small_board(h):
    """Whether a small ESP32 board has room for it: src/vm/Window.h's own sum
    with its own numbers. (plays, bytes it takes, bytes there are)."""
    where = "src/vm/Window.h"
    n = {k: limit(where, k) for k in ("WINDOW_LEAST", "STAYS_FREE", "SMALL_BOARD", "SMALL_BOARD_PIECE", "EACH_IN_FILE")}
    memory, all_pieces = h["changes"] + h["stack"], h["program"] // PIECE
    takes = min(all_pieces, n["WINDOW_LEAST"] // PIECE) * (PIECE + 48) + memory + all_pieces * n["EACH_IN_FILE"] + n["STAYS_FREE"]
    return takes <= n["SMALL_BOARD"] and max(memory, 4 * all_pieces) <= n["SMALL_BOARD_PIECE"], takes, n["SMALL_BOARD"]


def said_of(h):
    plays, takes, there = h["small"]
    return ("%d bytes: %d of program, %d of memory with %d of stack, %d pictures, API %d\n"
            "a small ESP32 board: %s (%d of %d bytes)\nsha256 %s"
            % (h["bytes"], h["program"], h["changes"] + h["stack"], h["stack"], h["count"], h["api"],
               "plays it" if plays else "HAS NO ROOM FOR IT", takes, there, h["sha256"]))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("out", help="the game.rv to write")
    ap.add_argument("sources", nargs="*")
    ap.add_argument("--look", action="store_true", help="only say what is in OUT")
    ap.add_argument("--stack", type=int, default=STACK)
    ap.add_argument("--picture", action="append", default=[], metavar="NUMBER=FILE")
    args = ap.parse_args()
    try:
        if not args.look:
            if not args.sources:
                raise PackError("no source was named")
            pictures = []
            for one in args.picture:
                number, _, path = one.partition("=")
                if not number.isdigit() or not path:
                    raise PackError("--picture takes NUMBER=FILE, not %s" % one)
                pictures.append((int(number),) + packed_picture(path))
            game = compiled(args.sources)
            if game["said"]:
                print(game["said"])
            Path(args.out).write_bytes(pack(game, args.stack, pictures))
        print(said_of(look(Path(args.out).read_bytes())))
    except (PackError, OSError) as why:
        print("pack_rv: %s" % why)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
