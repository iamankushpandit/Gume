# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The engine as a cartridge: the same C, compiled for the paged RISC-V machine
the small boards may get (rv32im), with the pack behind it.

    python3 tools/game_maker/engine/carts.py build OUT [choose move choose+trace+move ...]
    python3 tools/game_maker/engine/carts.py prove OUT --stress FOLDER --wasm3 FOLDER

`build` writes bge-<parts>.cart for each set, or for those the example games
need, and every example game welded into its own (<game>.cart, with <game>.wasm
beside it). `prove` plays each example game well and badly in the rig, records
every frame, plays the record again from the .wasm in wasm3 and from the .cart
in the RISC-V loop, and fails unless all three did the same; it then says how
many pages a frame fetched and how much memory changed.

NOTHING IN BRAINO RUNS A CARTRIDGE YET, and the file's layout is the one of
the card stress firmware (feat/card-ways, tools/card_stress/build_games.py),
which is not settled:

    32 bytes   "CRT1", bytes of the fixed part (these 32 counted), bytes of
               .data, bytes of memory with the stack, init, frame, where the
               stack may begin, 0
    fixed      code, tables, then the pack: at 0x10000000, never written
    .data      the first values of what changes, copied to 0x20000000

So a pack goes in with no other change than to the fixed part's length: the
engine reads it at __heap_base, which here is the end of its own fixed part.
FOLDER for --stress is that branch's src/, for --wasm3 a copy of wasm3 0.5.0's
src/. It needs clang with riscv32 and wasm32, lld, gcc and g++.
"""

import argparse
import json
import re
import struct
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent.parent
sys.path[:0] = [str(HERE), str(HERE.parent), str(ROOT / "tools")]
import build           # noqa: E402
import card            # noqa: E402
import packs           # noqa: E402

FIXED, MEMORY, HEAD, MAGIC = 0x10000000, 0x20000000, 32, 0x31545243
STACK = 1024
WINDOWS = ("512:8192", "512:16384", "512:24576", "512:32768")   # a page, and the memory for them
FLAGS = ["--target=riscv32-unknown-elf", "-march=rv32im", "-mabi=ilp32", "-mno-relax", "-fno-pic", "-mcmodel=medlow",
         "-Os", "-nostdlib", "-fno-builtin", "-ffreestanding", "-ffunction-sections", "-fdata-sections", "-std=c17",
         "-Qunused-arguments"]
LINK = """
ENTRY(frame)
SECTIONS {
  . = 0x10000020;
  .text : { *(.text .text.*) }
  .rodata : ALIGN(4) { *(.rodata .rodata.* .srodata .srodata.*) }
  __heap_base = ALIGN(16);
  . = 0x20000000;
  .data : { *(.data .data.* .sdata .sdata.*) }
  .bss : { *(.bss .bss.* .sbss .sbss.* COMMON) }
  /DISCARD/ : { *(.comment .riscv.attributes .note.* .eh_frame .debug*) }
}
"""
# What the compiler may call by itself; WebAssembly has instructions for them.
HELP = """
typedef __SIZE_TYPE__ size;
void* memcpy(void* d, const void* s, size n) { char* a = d; const char* b = s; while (n--) *a++ = *b++; return d; }
void* memset(void* d, int c, size n) { char* a = d; while (n--) *a++ = (char)c; return d; }
"""


def calls():
    """The console's calls by their C names; a call's number is its place in braino.h."""
    text = (ROOT / "wasm" / "braino.h").read_text(encoding="utf-8")
    return re.findall(r'BRAINO_IMPORT\("(\w+)"\)\s*\w+\s+(braino_\w+)\(', text)


def sections(elf):
    """{name: (address, bytes or None, size)} and {symbol: value} of a 32-bit ELF."""
    start, = struct.unpack_from("<I", elf, 32)
    size, count, names = struct.unpack_from("<HHH", elf, 46)
    heads = [struct.unpack_from("<10I", elf, start + i * size) for i in range(count)]
    out, symbols = {}, {}

    def text(at):
        return elf[at:elf.index(b"\0", at)].decode()
    for h in heads:
        out[text(heads[names][4] + h[0])] = (h[3], None if h[1] == 8 else elf[h[4]:h[4] + h[5]], h[5])
        if h[1] == 2:
            for at in range(h[4], h[4] + h[5], 16):
                name, value = struct.unpack_from("<II", elf, at)
                symbols[text(heads[h[6]][4] + name)] = value
    return out, symbols


class CartBuilder(build.Builder):
    """The images of build.py, for the other machine."""

    def __init__(self, out, clang=None):
        super().__init__(out, clang)
        self.compile_flags = FLAGS + card.WARNINGS
        self.obj = self.out / "obj-rv32"
        self.obj.mkdir(exist_ok=True)

    def link(self, chosen):
        chosen = tuple(p for p in build.PARTS if p in chosen)
        stubs, helps, script = (self.obj / n for n in ("calls.s", "help.c", "link.ld"))
        stubs.write_text("".join('.section .text.%s,"ax"\n.global %s\n%s:\n li a7, %d\n ecall\n ret\n' % (c, c, c, i)
                                 for i, (_, c) in enumerate(calls())), encoding="ascii")
        helps.write_text(HELP, encoding="ascii")
        script.write_text(LINK, encoding="ascii")
        objects = [self.compile(build.SOURCE / (s + ".c")) for s in build.SHARED]
        objects += [self.compile(build.SOURCE / ("m_%s.c" % p)) for p in chosen]
        objects += [self.compile(self.table(chosen)), self.compile(helps), self.compile(stubs)]
        elf = self.obj / (build.name(chosen) + ".elf")
        build.run([self.clang, *FLAGS[:6], "-nostdlib", "-static", "-fuse-ld=lld", "-Wl,-T,%s" % script, "-Wl,--gc-sections",
                   "-Wl,-u,init", "-Wl,-u,frame", "-o", elf, *objects])
        made = self.out / (build.name(chosen) + ".cart")
        made.write_bytes(self.cart(elf.read_bytes()))
        return made

    @staticmethod
    def cart(elf):
        parts, names = sections(elf)
        fixed = bytearray(HEAD)
        for name in (".text", ".rodata"):
            at, data, _ = parts[name]
            fixed += bytes(at - FIXED - len(fixed)) + data
        fixed += bytes(names["__heap_base"] - FIXED - len(fixed))
        data = parts[".data"][1] if parts.get(".data", (0, b"", 0))[2] else b""
        changes = max(parts[n][0] + parts[n][2] for n in (".data", ".bss") if n in parts) - MEMORY
        changes = -(-changes // 16) * 16
        struct.pack_into("<8I", fixed, 0, MAGIC, len(fixed), len(data), changes + STACK, names["init"], names["frame"],
                         changes, 0)
        return bytes(fixed) + data

    def image(self, chosen):
        return self.link(chosen)


def weld(image, packed):
    """The pack behind the fixed part, where the engine looks for it."""
    magic, fixed = struct.unpack_from("<II", image)
    if magic != MAGIC or fixed % 16:
        raise SystemExit("not an engine for the paged machine")
    packed += bytes(-len(packed) % 16)
    return image[:4] + struct.pack("<I", fixed + len(packed)) + image[8:fixed] + packed + image[fixed:]


def games():
    """The example games, and one of choose, trace and move made out of them."""
    out = {p.stem: json.loads(p.read_text(encoding="utf-8")) for p in sorted((HERE / "fixtures").glob("*.json"))}
    mixed, writing = json.loads(json.dumps(out["threeinone"])), out["frenchwriting"]
    mixed.update(id="choosetracemove", letters="latin", trace=writing["trace"])
    mixed["pictures"].update(writing["pictures"])
    mixed["parts"]["also"] = ["trace", "move"]
    del mixed["sort"]
    next(p for p in mixed["pages"] if p["words"] and p["words"][0].startswith("Sort"))["words"] = ["Letter {n} of {of}"]
    out["choosetracemove"] = mixed
    return out


def used(d):
    return tuple(p for p in build.PARTS if p in [d["parts"]["main"]] + d["parts"]["also"])


def make(out, chosen=None):
    wasm, cart = build.Builder(out), CartBuilder(out)
    all_of = games()
    wanted = chosen or sorted({used(d) for d in all_of.values()}, key=lambda s: (len(s), [build.PARTS.index(p) for p in s]))
    print("%-26s %8s %8s %8s %8s" % ("engine", ".wasm", ".cart", "changes", "+ stack"))
    for s in wanted:
        a, b = wasm.image(s), cart.image(s)
        head = struct.unpack_from("<8I", b.read_bytes())
        print("%-26s %8d %8d %8d %8d" % (b.stem, a.stat().st_size, b.stat().st_size, head[6], head[3]))
    made = {}
    for name, d in all_of.items():
        if used(d) in wanted:
            made[name] = d
            packed = packs.pack(d)
            (Path(out) / (name + ".wasm")).write_bytes(packs.game_wasm(d, out))
            (Path(out) / (name + ".cart")).write_bytes(weld((Path(out) / (build.name(used(d)) + ".cart")).read_bytes(), packed))
    return made


def runner(out, stress, wasm3):
    """cart_run, from cart_run.cpp and the two ways of running."""
    out, stress, wasm3 = Path(out), Path(stress), Path(wasm3)
    objects = []
    for source in sorted(wasm3.glob("*.c")):
        if "wasi" not in source.name and "uvwasi" not in source.name:
            objects.append(out / "obj" / ("w3-" + source.stem + ".o"))
            build.run(["gcc", "-O2", "-w", "-Dd_m3HasWASI=0", "-I", wasm3, "-c", source, "-o", objects[-1]])
    made = out / "cart_run"
    build.run(["g++", "-std=gnu++17", "-O2", "-w", "-DGUME_CARD_STRESS=1", "-I", stress, "-I", wasm3, HERE / "cart_run.cpp",
               stress / "stress" / "StressWasm3.cpp", *objects, "-o", made])
    return made


def record(d, name, shape, good, path):
    """The game played in the rig, frame by frame. (How it ended, its sounds, its best.)"""
    import rig
    import test_engine
    test_engine.GAMES[name] = d
    seen, sounds = [], []

    class Recorder(rig.Rig):
        def frame(self, at=None, ms=20):
            super().frame(at, ms)
            seen.append(struct.pack("<4i", int(self.down), *map(int, self.at), self.now))
            sounds.extend(self.sounds())
    was, test_engine.Rig = test_engine.Rig, Recorder
    try:
        player = test_engine.Player(name, shape, seed=7, good=good)
        how, _ = player.play()
    finally:
        test_engine.Rig = was
    Path(path).write_bytes(struct.pack("<iiiI", *shape, 0, 7) + b"".join(seen))
    return how, "".join("%d," % s for s in sounds), player.r.get("rig_best")


def prove(out, stress, wasm3):
    made, run, bad = make(out), runner(out, stress, wasm3), 0
    listed = (Path(stress) / "stress" / "StressCalls.h").read_text(encoding="utf-8")
    if re.findall(r'\{"(\w+)", "', listed) != [n for n, _ in calls()]:
        raise SystemExit("the console's calls are not in the same order in %s" % stress)
    print("\n%-16s %-9s %-5s %6s %6s %6s | pages of 512 bytes: at the start, then a frame / the worst frame, with a window "
          "of 8, 16, 24 and 32 KB | instructions a frame, most | changes + stack used"
          % ("game", "screen", "ended", "frames", "file", "touched"))
    for name, d in made.items():
        for shape, goods in (((320, 208), (100, 0)), ((1280, 768), (100,))):
            for good in goods:
                path = Path(out) / "record.bin"
                how, sounds, best = record(d, name, shape, good, path)
                done = subprocess.run([str(run), str(path), *(str(Path(out) / (name + e)) for e in (".wasm", ".cart")), *WINDOWS],
                                      capture_output=True, text=True)
                rows = [dict(kv.split("=", 1) for kv in line.split() if "=" in kv) for line in done.stdout.splitlines()]
                wrong = done.stdout[-300:] + done.stderr[-300:] if done.returncode or len(rows) != 1 + len(WINDOWS) else ""
                for row in rows if not wrong else ():
                    if row["sounds"] != sounds or int(row["best"]) != best or row["outside"] != "0":
                        wrong = "the rig heard and scored something else"
                if wrong:
                    bad += 1
                    print("%-16s %-9s NOT THE SAME: %s" % (name, "%dx%d" % shape, wrong))
                    continue
                a = rows[-1]
                print("%-16s %-9s %-5s %6s %6d %6s | %2d, %s | %5s, %5s | %d + %s" % (
                    name, "%dx%d" % shape, how, a["frames"], (Path(out) / (name + ".cart")).stat().st_size,
                    int(a["pagesused"]) * 512 or "-", int(a["opening"]) + int(a["first"]),
                    "  ".join("%.3f / %2s" % (float(r["mean"]), r["worst"]) for r in rows[1:]), a["steps"],
                    a["moststeps"], int(a["ram"]) - STACK, a["deepest"]), flush=True)
                if int(a["deepest"]) > STACK - 128:
                    bad += 1
                    print("  its stack is nearly full")
    print("%d were not the same" % bad if bad else "every game did the same work in the rig, as .wasm and as .cart")
    return 1 if bad else 0


def main():
    ask = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ask.add_argument("do", choices=("build", "prove"))
    ask.add_argument("out")
    ask.add_argument("sets", nargs="*")
    ask.add_argument("--stress", help="src/ of the card stress firmware")
    ask.add_argument("--wasm3", help="src/ of wasm3 0.5.0")
    asked = ask.parse_args()
    Path(asked.out).mkdir(parents=True, exist_ok=True)
    if asked.do == "build":
        make(asked.out, [tuple(s.split("+")) for s in asked.sets] or None)
        return 0
    if not asked.stress or not asked.wasm3:
        raise SystemExit("prove needs --stress and --wasm3")
    return prove(asked.out, asked.stress, asked.wasm3)


if __name__ == "__main__":
    sys.exit(main())
