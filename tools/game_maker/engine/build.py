# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Builds the game maker's engine: one .wasm for every set of parts.

    python3 tools/game_maker/engine/build.py --out <folder>             all 92
    python3 tools/game_maker/engine/build.py --out <folder> --set move  one
    python3 tools/game_maker/engine/build.py --out <folder> --sizes     what each file weighs
    python3 tools/game_maker/engine/build.py --out <folder> --archive   and a zip of them

Each file of wasm/engine/ is compiled once, with the flags every card game is
compiled with (card.py), and linked for each set of one to three of the eight
parts. An image holds no game: describe/weld.py puts one at its __heap_base.
An image deeper than the smallest console allows (tools/wasm_depth.py) is
refused. Nothing built here is kept in the repository.
"""

import argparse
import hashlib
import itertools
import os
import re
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent.parent
sys.path[:0] = [str(HERE), str(HERE.parent), str(ROOT / "tools")]
import card            # noqa: E402
import packs           # noqa: E402
import wasm_budget     # noqa: E402
import wasm_depth      # noqa: E402

SOURCE = ROOT / "wasm" / "engine"
# What wasm3 reads, whichever clang builds it. A newer one's own choice writes
# the table's number in call_indirect as five bytes, which wasm3 refuses
# ("LEB encoded value overflow"): every image built with Emscripten's clang was
# one that no console plays, while Ubuntu's older clang made good ones.
CPU = ["-mcpu=mvp", "-msign-ext", "-mmutable-globals"]
PARTS = ("choose", "trace", "move", "board", "cards", "story", "beat", "sort")   # pack.h, BGE_P_*
SHARED = ("core", "text", "pic", "deck")
MOST = 3


def engine_format():
    text = (SOURCE / "pack.h").read_text(encoding="utf-8")
    return int(re.search(r"#define BGE_FORMAT (\d+)", text).group(1))


def written_parts():
    return [p for p in PARTS if (SOURCE / ("m_%s.c" % p)).exists()]


def sets(parts=None):
    parts = parts or written_parts()
    return [s for n in range(1, MOST + 1) for s in itertools.combinations(parts, n)]


def name(chosen):
    return "bge-" + "+".join(p for p in PARTS if p in chosen)


def run(argv):
    done = subprocess.run([str(a) for a in argv], capture_output=True, text=True)
    if done.returncode or done.stderr.strip():
        sys.stderr.write(done.stdout + done.stderr)
    if done.returncode:
        raise SystemExit("could not run: " + " ".join(str(a) for a in argv[:6]))


class Builder:
    def __init__(self, out, clang=None):
        self.out = Path(out)
        self.obj = self.out / "obj"
        self.obj.mkdir(parents=True, exist_ok=True)
        self.clang = clang or os.environ.get("CLANG") or shutil.which("clang")
        if not self.clang:
            raise SystemExit("clang is not here: the engine is built with clang and wasm-ld")
        self.compile_flags = [f for f in card.FLAGS if not f.startswith("-Wl,")] + CPU + ["-std=c17"] + card.WARNINGS
        self.link_flags = [f for f in card.FLAGS if f.startswith("-Wl,") or f in ("--target=wasm32", "-nostdlib")]
        self.objects = {}

    def compile(self, source, key=None):
        key = key or source.stem
        if key not in self.objects:
            made = self.obj / (key + ".o")
            run([self.clang, *self.compile_flags, "-I", SOURCE, "-c", source, "-o", made])
            self.objects[key] = made
        return self.objects[key]

    def table(self, chosen):
        """parts_<set>.c: which parts this image has."""
        text = '#include "engine.h"\n\nconst bge_part* const bge_parts[BGE_PARTS] = {\n'
        text += "".join("    [BGE_P_%s] = &bge_%s_part,\n" % (p.upper(), p) for p in PARTS if p in chosen)
        path = self.obj / ("parts_%s.c" % "_".join(chosen))
        path.write_text(text + "};\n", encoding="utf-8")
        return path

    def link(self, chosen):
        chosen = tuple(p for p in PARTS if p in chosen)
        objects = [self.compile(SOURCE / (s + ".c")) for s in SHARED]
        objects += [self.compile(SOURCE / ("m_%s.c" % p)) for p in chosen]
        objects.append(self.compile(self.table(chosen)))
        made = self.out / (name(chosen) + ".wasm")
        run([self.clang, *self.link_flags, "-o", made, *objects])
        return made

    def image(self, chosen):
        made = self.link(chosen)
        data = made.read_bytes()
        deep = wasm_depth.problem(data)
        if deep:
            raise SystemExit("%s: %s" % (made.name, deep))
        (self.out / (made.name + ".sha256")).write_text(
            "%s  %s\n" % (hashlib.sha256(data).hexdigest(), made.name), encoding="ascii")
        return made


def changing(builder, chosen):
    """How many bytes of an image change while it is played, from the linker's
    map: .data and .bss. Everything else may stay on a card."""
    drawn = builder.obj / "sizes.map"
    kept, builder.link_flags = builder.link_flags, builder.link_flags + ["-Wl,-Map=%s" % drawn]
    try:
        builder.link(chosen)
    finally:
        builder.link_flags = kept
    rows = re.findall(r"^\s*[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+) \.(?:data|bss)$", drawn.read_text(), re.M)
    if not rows:
        raise SystemExit("the linker's map has no .data and no .bss")
    return sum(int(size, 16) for size in rows)


def weigh(builder, chosen):
    made = builder.image(chosen)
    data = made.read_bytes()
    says = packs.heap_base_of(data)
    got = wasm_budget.measure(data, says)
    return dict(got, says=says, changes=changing(builder, chosen), name=made.stem, deepest=wasm_depth.measure(data))


def print_functions(builder, chosen):
    """Every function of an image: its bytes, its own stack, and the deepest
    way down from it. What to shorten when an image is too big or too deep."""
    kept, builder.link_flags = builder.link_flags, [f for f in builder.link_flags if f != "-Wl,--strip-all"]
    try:
        data = builder.link(chosen).read_bytes()
    finally:
        builder.link_flags = kept
    game, done = wasm_depth.Game(data), {}
    names = function_names(data)

    def deep(index):
        if index not in done:
            done[index] = wasm_depth._walk(game, index, deep)
        return done[index]
    bodies = dict(zip(range(len(game.imports), len(game.imports) + len(game.funcs)), code_bodies(data)))
    for index in bodies:
        deep(index)
    print("%-20s %6s %6s %6s  %s" % ("function", "code", "own", "deep", "by way of"))
    for index, size in sorted(bodies.items(), key=lambda kv: -done[kv[0]][0]):
        own = wasm_depth._walk(game, index, lambda _: (0, ()))[0]
        print("%-20s %6d %6d %6d  %s" % (names.get(index, index), size, own, done[index][0],
                                         " > ".join(names.get(i, str(i)) for i in done[index][1])))


def function_names(data):
    """{index: name} from the name section, which only an image that was not
    stripped has."""
    out = {}
    for kind, body in packs.sections_of(data):
        if kind != 0 or not body.startswith(b"\x04name"):
            continue
        at = 5
        while at < len(body):
            sub, (size, at) = body[at], packs._leb(body, at + 1)
            if sub == 1:
                n, i = packs._leb(body, at)
                for _ in range(n):
                    index, i = packs._leb(body, i)
                    long, i = packs._leb(body, i)
                    out[index], i = body[i:i + long].decode(), i + long
            at += size
    return out


def code_bodies(data):
    """How many bytes each function of the code section is."""
    for kind, body in packs.sections_of(data):
        if kind == 10:
            n, at = packs._leb(body, 0)
            for _ in range(n):
                size, at = packs._leb(body, at)
                yield size
                at += size


def print_sizes(builder):
    """What each part adds, from the images with and without it."""
    print("%-22s %6s %6s %5s %7s %7s %7s  %s" % ("image, no game in it", "file", "code", "funcs", "changes", "memory",
                                                   "holds", "of what the smallest board has"))
    for chosen in [(p,) for p in written_parts()] + ([tuple(written_parts()[:3])] if len(written_parts()) > 2 else []):
        w = weigh(builder, chosen)
        print("%-22s %6d %6d %5d %7d %7d %7d  %d%% of %d" % (w["name"], w["file"], w["code"], w["functions"],
                                                             w["changes"], w["says"], w["needs"], w["percent"], w["room"]))


def archive(out, images):
    made = Path(out) / ("braino-engine-%d.zip" % engine_format())
    with zipfile.ZipFile(made, "w", zipfile.ZIP_DEFLATED) as z:
        for path in sorted(images):
            for p in (path, path.with_name(path.name + ".sha256")):
                info = zipfile.ZipInfo(p.name, (2026, 1, 1, 0, 0, 0))
                info.compress_type = zipfile.ZIP_DEFLATED
                info.external_attr = 0o644 << 16
                z.writestr(info, p.read_bytes())
    return made


def main():
    ask = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ask.add_argument("--out", required=True)
    ask.add_argument("--set", action="append", help="one set, its parts joined with +")
    ask.add_argument("--sizes", action="store_true")
    ask.add_argument("--functions", action="store_true", help="what each function of a --set weighs, and goes down")
    ask.add_argument("--archive", action="store_true")
    asked = ask.parse_args()
    builder = Builder(asked.out)
    if asked.sizes:
        print_sizes(builder)
        return
    chosen = [tuple(s.split("+")) for s in asked.set] if asked.set else sets()
    for s in chosen:
        if not set(s) <= set(PARTS) or not 1 <= len(s) <= MOST:
            raise SystemExit("not a set of one to three parts: " + "+".join(s))
    if asked.functions:
        for s in chosen:
            print_functions(builder, s)
        return
    images = [builder.image(s) for s in chosen]
    print("%d image(s) in %s" % (len(images), asked.out))
    if asked.archive:
        print(archive(asked.out, images))


if __name__ == "__main__":
    main()
