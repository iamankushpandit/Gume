# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The pack: what pack.py writes, read back by a reader compiled from
wasm/engine/pack.h, and what a welded image is.

    python3 tools/game_maker/test_pack.py

Needs a C compiler (cc, gcc or clang) for the reader; without one those tests
say so and are skipped. BRAINO_ENGINE may name a folder of built engine images
(tools/game_maker/engine/build.py --out): the games are then welded into the
real ones too. With --all a test that was left out for want of either fails.
"""

import copy
import itertools
import json
import os
import random
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

from describe import ROOT, budget, check, colours, edit, letters, needs_of, pack, parts, pictures, start, strokes, upgrade, wall_out, weld  # noqa: E402

PACK_H = Path(os.environ.get("BRAINO_PACK_H", ROOT / "wasm/engine/pack.h"))
ENGINE = os.environ.get("BRAINO_ENGINE")
FIXTURES = [json.loads(p.read_text(encoding="utf-8")) for p in sorted((HERE / "describe/fixtures").glob("*.json"))]
NAMES = {p: i for i, p in enumerate(parts.NAMES)}


def games(count):
    """Many games: every set of parts, then random ones with odd values put in."""
    dice = random.Random(7)
    every = [s for n in (1, 2, 3) for s in itertools.combinations(parts.NAMES, n)]
    for i in range(count):
        chosen = list(every[i % len(every)])
        dice.shuffle(chosen)
        game = start.game(chosen[0], chosen[1:], title=dice.choice(["", "Été", "Œufs", "A \"b\" \\ c"]))
        n = game["numbers"]
        for key, most in (("lives", 9), ("seconds", 300), ("goal", 50), ("stages", 9), ("speed", 5)):
            n[key] = dice.randint(1, most)
        n["harder"] = dice.choice(["none", "faster", "more", "both"])
        yield game            # not all are games any more, and all can be packed


def expected(game):
    """What the reader should say, from the description alone."""
    def said(text, live=False):
        return letters.encode(text or "", game["title"], live).decode("latin-1")

    def pic(name):
        return "".join(pictures.grid(game, name)) if name else None
    look, n, chosen = game["look"], game["numbers"], parts.of(game)
    out = {"parts_bits": sum(1 << NAMES[p] for p in chosen), "flags": 0, "page": 0, "item": 0, "arena": 0, "title": said(game["title"]),
           "look": [colours.NAMES.index(look[k]) for k in ("ground", "ink", "accent")], "parts": [NAMES[p] for p in chosen], "pages": []}
    for p in game["pages"]:
        buttons = [v for b in p["buttons"] for v in (said(b["label"]), pack.GOES.index(b["goes"]))]
        out["pages"].append({"kind": pack.KINDS.index(p["kind"]), "picture": pic(p.get("picture")),
                             "words": ([said(w, True) for w in p["words"]] + ["", "", ""])[:3], "buttons": (buttons + ["", 0, "", 0])[:4]})
    out["numbers"] = [n["lives"], n["seconds"], n["goal"], n["stages"], n["speed"], ("none", "faster", "more", "both").index(n["harder"])]
    out["sounds"] = [pack.CUES[game["sounds"][k]] for k in ("good", "bad", "win", "lose")]
    for part in chosen:
        b = game[part]
        if part == "choose":
            rows = [int(b["order"] == "mixed")] + [[said(i["ask"]), said(i["answer"])] + ([said(w) for w in i["wrong"]] + ["", ""])[:3] +
                                                   [pic(i.get("picture")), i.get("count", 0)] for i in b["items"]]
        elif part == "trace":
            rows = [("none", "dots", "arrow").index(b["guide"]), b["care"], b["round"], None] + [
                [said(i["glyph"] if ord(i["glyph"][0]) < 0x900 else i["word"]), said(i.get("word")), pic(i.get("picture")), i["glyph"]]
                for i in b["items"]]
        elif part == "move":
            t, p = b.get("throw"), b.get("power")
            drawn = pic(t["picture"]) if t else None
            if t and t["way"] == "down":
                drawn = "".join(drawn[y * 16:y * 16 + 16] for y in reversed(range(16)))
            rows = [pack.STEERS.index(b["steer"]), drawn, pack.WAYS.index(t["way"]) if t else 0, t["many"] if t else 0,
                    pack.POWERS.index(p["does"]) if p else 0, p["seconds"] if p else 0,
                    colours.NAMES.index(b["ground"]) + 1 if "ground" in b else 0] + [
                [pic(x["picture"]), pack.MOVES.index(x["moves"]), pack.TOUCH.index(x["touch"]), x["many"], x.get("big", 1),
                 pack.TOUCH.index(x.get("hit", "nothing")), pack.TOUCH.index(x.get("away", "nothing")), int(x.get("rare", False))]
                for x in b["things"]]
        elif part == "board":
            keys = list(b["legend"])
            rows = [len(b["rows"]), len(b["rows"][0]),
                    ([[pic(b["legend"][k]["picture"]), pack.IS.index(b["legend"][k]["is"])] for k in keys] + [[None, 0]] * 6)[:6],
                    [{".": 0, "#": 1}.get(c, 2 + (keys + [c]).index(c)) for r in b["rows"] for c in r]]
        elif part == "cards":
            rows = [[said(p["a"]), said(p["b"]), pic(p.get("a_picture")), pic(p.get("b_picture"))] for p in b["pairs"]]
        elif part == "story":
            order = sorted(s["n"] for s in b["scenes"])
            rows = [[said(s["text"]), pic(s.get("picture")), len(s["choices"])] +
                    ([v for c in s["choices"] for v in (said(c["say"]), order.index(c["to"]))] + ["", 0, "", 0])[:4]
                    for s in sorted(b["scenes"], key=lambda s: s["n"])]
        elif part == "beat":
            rows = [b["tempo"], int(b["quicken"]), b["pattern"]]
        else:
            rows = [len(b["bins"])] + [[said(x["name"]), pic(x.get("picture")), 0] for x in b["bins"]] + [
                [said(x["thing"]), pic(x.get("picture")), x["bin"]] for x in b["items"]]
        out["part%d" % NAMES[part]] = rows
    return out


class Pack(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cc = next((c for c in map(shutil.which, ("cc", "gcc", "clang")) if c), None)
        cls.reader, cls.tmp = None, tempfile.TemporaryDirectory()
        if cc and PACK_H.is_file():
            made = Path(cls.tmp.name) / "read_pack"
            subprocess.run([cc, "-std=c17", "-Wall", "-Wextra", "-Werror", "-I", str(PACK_H.parent), str(HERE / "describe/read_pack.c"),
                            "-o", str(made)], check=True)
            cls.reader = str(made)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def read(self, packed):
        if not self.reader:
            self.skipTest("no C compiler, or no wasm/engine/pack.h: nothing read the pack back")
        got = subprocess.run([self.reader], input=packed, capture_output=True)
        self.assertEqual(got.returncode, 0)
        return json.loads(got.stdout)

    def same(self, game):
        got, want = self.read(pack.pack(game)), expected(game)
        if "trace" in game:
            b, rows, wanted = game["trace"], got["part1"], want["part1"]
            box = strokes.BOX[b["hand"]]
            wanted[3] = rows[3]
            for row, w in zip(rows[4:], wanted[4:]):
                line, drawn = strokes.glyph(b["hand"], w[3]), row[3]
                self.assertEqual(len(drawn), len(line))
                k = rows[3][0] / box[0]
                for a, z in zip(drawn, line):          # each stroke begins and ends where it did
                    for p, q in ((a[0], z[0]), (a[-1], z[-1])):
                        self.assertLess(abs(p[0] - q[0] * k) + abs(p[1] - q[1] * k), 3.1)
                w[3] = drawn
        self.assertEqual(got, want)

    def test_the_games_written_out(self):
        for game in FIXTURES:
            with self.subTest(game["id"]):
                self.same(game)

    def test_two_hundred_games(self):
        for game in games(200):
            with self.subTest(game["parts"]):
                self.same(game)

    def test_a_preview(self):
        got = self.read(pack.pack(FIXTURES[1], (2, 7)))
        self.assertEqual((got["flags"], got["page"], got["item"]), (1, 2, 7))

    def test_a_preview_of_nothing(self):
        quiz = start.game("choose")
        for page, item in ((9, 0), (1, len(quiz["choose"]["items"])), (-1, 0)):
            self.assertRaises(ValueError, pack.pack, quiz, (page, item))

    def test_hindi_and_print(self):
        self.same(start.game("trace", words="hindi letters"))
        self.same(start.game("trace", words="capital letters"))

    def test_a_thinned_line_is_the_same_line(self):
        for hand, letter in (("cursive", "g"), ("print", "S"), ("hindi", "क")):
            for line in strokes.glyph(hand, letter):
                kept, off = pack.thin(line, max(strokes.BOX[hand]) / 200), max(strokes.BOX[hand]) / 200
                for x, y in line:
                    near = min(_from((x, y), a, b) for a, b in zip(kept, kept[1:] or kept))
                    self.assertLessEqual(near, off + 0.01)

    def test_the_sounds_are_the_consoles(self):
        text = (ROOT / "wasm/braino.h").read_text(encoding="utf-8")
        for name, n in pack.CUES.items():
            if name != "none":
                self.assertIn("BRAINO_%s = %d" % (name.upper().replace(" ", "_"), n), text)

    def test_small(self):
        sizes = {g["id"]: len(pack.pack(g)) for g in FIXTURES}
        self.assertLess(sizes["dragonstars"], 700)
        self.assertLess(max(sizes.values()), 6144, sizes)


def _from(p, a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    size = dx * dx + dy * dy
    t = min(1, max(0, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / size)) if size else 0
    return ((p[0] - a[0] - t * dx) ** 2 + (p[1] - a[1] - t * dy) ** 2) ** 0.5


def image(base=4096, data=True, counted=False):
    """An engine image with nothing in it: one function, one page, one global."""
    def section(kind, body):
        return bytes([kind]) + weld.uleb(len(body)) + body
    out = b"\0asm\1\0\0\0" + section(1, b"\1\x60\0\0") + section(3, b"\2\0\0") + section(5, b"\1\1\1\1")
    out += section(6, b"\2\x7f\1\x41" + weld.sleb(1024) + b"\x0b\x7f\0\x41" + weld.sleb(base) + b"\x0b")
    out += section(7, b"\3" + b"".join(weld.uleb(len(n)) + n + bytes([k]) + bytes([i]) for n, k, i in (
        (b"init", 0, 0), (b"frame", 0, 1), (b"__heap_base", 3, 1))))
    out += section(12, b"\1") if counted else b""
    out += section(10, b"\2\2\0\x0b\2\0\x0b")
    return out + (section(11, b"\1\0\x41\x80\x08\x0b\3abc") if data else b"")


class Weld(unittest.TestCase):
    def test_the_pack_is_where_the_engine_looks(self):
        packed = pack.pack(FIXTURES[0])
        for data, counted in itertools.product((True, False), (True, False)):
            got = weld.weld(image(data=data, counted=counted), packed)
            self.assertEqual(weld.heap_base(got), 4096 + len(packed))
            inside = dict(weld.sections(got))
            body = inside[11]
            self.assertEqual(body.leb(), 1 + data)
            self.assertTrue(got.endswith(packed))
            if counted:
                self.assertEqual(inside[12].leb(), 2)

    def test_hostile_files_are_refused_fast(self):
        packed, good, dice = pack.pack(FIXTURES[0]), image(counted=True), random.Random(3)
        begun = time.perf_counter()
        for n in range(len(good)):
            self.assertRaises(weld.WeldError, weld.weld, good[:n] if n > 8 else b"", packed) if n not in _ends(good) else None
        for _ in range(3000):
            bad = bytearray(good)
            for _ in range(dice.randint(1, 4)):
                bad[dice.randrange(8, len(bad))] = dice.choice((0, 1, 0x7F, 0x80, 0xFF, dice.randrange(256)))
            try:
                weld.weld(bytes(bad), packed)
            except weld.WeldError:
                pass
        self.assertLess(time.perf_counter() - begun, 20)
        for bad in (b"", b"MZ", image(base=4100), image(base=65520), good + good[8:]):
            self.assertRaises(weld.WeldError, weld.weld, bad, packed)

    @unittest.skipUnless(ENGINE, "BRAINO_ENGINE names no folder of engine images")
    def test_into_the_real_engine(self):
        import card
        for g in FIXTURES + [start.game(p) for p in parts.NAMES]:
            if not (Path(ENGINE) / weld.image_name(g)).is_file():
                continue
            with self.subTest(g["id"]):
                begun = time.perf_counter()
                wasm = weld.game(g, ENGINE)
                took = time.perf_counter() - begun
                with tempfile.TemporaryDirectory() as tmp:
                    (Path(tmp) / "game.wasm").write_bytes(wasm)
                    self.assertEqual(card.problems_in(card.inspect(Path(tmp) / "game.wasm")), [])
                said, rows = budget.words(g, wasm)
                print("%-14s pack %5d, game %6d bytes, %3d%% of a small board, welded in %3d ms. %s" % (
                    g["id"], len(pack.pack(g)), len(wasm), budget.measure(wasm)["percent"], took * 1000, said))
                self.assertTrue(rows)


def _ends(data):
    """Where a cut leaves a file whose sections are whole."""
    return {b.end for _k, b in weld.sections(data)}


class Around(unittest.TestCase):
    @unittest.skipUnless(PACK_H.is_file(), "wasm/engine/pack.h is not here")
    def test_the_colours_are_the_engines(self):
        """What is judged and shown here is what a console draws."""
        drawn = [int(v, 16) for v in re.findall(r"0x([0-9A-Fa-f]{4}) /[*] *\w+", PACK_H.read_text(encoding="utf-8").split("BGE_COLOURS", 1)[1])]
        self.assertEqual([tuple((c >> s & m) * 255 // m for s, m in ((11, 31), (5, 63), (0, 31))) for c in drawn[:16]],
                         [colours.RGB[n] for n in colours.NAMES])

    def test_needs(self):
        for game, want in ((FIXTURES[0], ["dragging"]), (FIXTURES[1], ["drawing"]), (FIXTURES[-1], []), (start.game("choose"), []),
                           (start.game("beat"), ["quick-taps", "fast-screen"])):
            self.assertEqual(needs_of.needs_of(game), want, game["id"])
        self.assertEqual([k["plays"] for k in needs_of.who_plays(FIXTURES[1])["kinds"]][0], True)

    def test_the_budget_is_the_consoles(self):
        packed = pack.pack(FIXTURES[0])
        fit = budget.measure(weld.weld(image(), packed))
        self.assertTrue(fit["any"])
        self.assertEqual(fit["memory"], 4096 + len(packed))
        big = weld.weld(image(base=32768), packed)
        self.assertFalse(budget.measure(big)["small"])
        said, rows = budget.words(FIXTURES[0], big)
        self.assertEqual(said, "This game plays on the larger consoles. "
                               "A small ESP32 board with Wi-Fi set up does not have enough memory for it.")
        self.assertEqual(rows[0], (budget.SMALL, False, "not enough memory while Wi-Fi is set up"))
        self.assertTrue(rows[1][1], rows[1])
        self.assertEqual([r[0] for r in rows].count(budget.SMALL), 1)
        with mock.patch.object(weld, "SMALL_BOARDS_PLAY_CARTRIDGES", True):
            said, rows = budget.words(FIXTURES[0], big)
        self.assertEqual((said, rows[0]), ("This game has room on every console.", (budget.SMALL, True, "")))
        self.assertNotIn("too big", said)

    def test_a_card_waits_for_an_adult(self):
        """A word of the model's that nobody has read keeps a game off a card,
        and out of the way of playing it on the page."""
        with tempfile.TemporaryDirectory() as tmp:
            game = start.game("move", title="Ember", player="dragon", by="model")
            (Path(tmp) / weld.image_name(game)).write_bytes(image())
            self.assertTrue(weld.game(game, tmp))
            with self.assertRaises(weld.Unread) as no:
                weld.for_card(game, tmp)
            self.assertIn("Ember", str(no.exception))
            read = edit.read(game, [p for p, _w in edit.unread(game)])
            whole = weld.for_card(read, tmp)
            self.assertEqual(whole, weld.weld(*weld.for_card(read, tmp, apart=True)))
            self.assertEqual(whole, weld.game(game, tmp))           # nothing of who wrote it is in the game
            again = edit.change(read, [{"set": "/title", "to": "Cinder"}], "model").game
            self.assertRaises(weld.Unread, weld.for_card, again, tmp)

    def test_two_kinds_of_engine(self):
        """The engine for the paged processor is asked for by name, and only in two files yet."""
        with tempfile.TemporaryDirectory() as d:
            quiz = start.game("choose")
            (Path(d) / weld.image_name(quiz, "cartridge")).write_bytes(b"RV32 whatever it will be")
            image_, packed = weld.game(quiz, d, apart=True, kind="cartridge")
            self.assertEqual((weld.kind_of(image_), packed), ("cartridge", pack.pack(quiz)))
            self.assertRaises(weld.WeldError, weld.game, quiz, d, None, False, "cartridge")
            self.assertRaises(weld.WeldError, weld.game, quiz, d)          # that engine is not here
        self.assertEqual(weld.kind_of(image()), "wasm")

    def test_older_and_newer(self):
        self.assertEqual(upgrade.upgrade(FIXTURES[0]), FIXTURES[0])
        self.assertRaises(upgrade.TooNew, upgrade.upgrade, dict(FIXTURES[0], braino_game=2))
        for bad in (None, [], {}, {"braino_game": True}, {"braino_game": 0}):
            self.assertRaises(ValueError, upgrade.upgrade, bad)

    def test_words_out(self):
        for fine in ("A dragon called Ember", "What is 7 x 8?", "The capital of France", "l'été", "grass", "Assam", "Scunthorpe", "I am hungry!",
                     "class", "skill", "begun", "Sussex", "hello", "shell", "drum", "weeds"):
            self.assertIsNotNone(wall_out.said(fine), fine)
        for bad in ("see www.example.com", "write to me@example.org", "call 555 0123 99", "Kill the king", "a gun", "two\nlines", "", "   ",
                    "One. Two things.", "a {score}", "drunken beers", "\u661f", 7, None):
            self.assertIsNone(wall_out.said(bad), bad)
        self.assertEqual(wall_out.item({"ask": "Pick one", "answer": "cat", "wrong": ["dog", "gun"]}),
                         {"ask": "Pick one", "answer": "cat", "wrong": ["dog"]})
        self.assertIsNone(wall_out.item({"ask": "Pick a gun", "answer": "cat", "wrong": ["dog"]}))
        self.assertIsNotNone(wall_out.item({"n": 1, "text": "It rains. They go in.", "choices": [{"say": "Go on", "to": 2}]}))

    def test_what_the_maker_brings_passes_its_own_wall(self):
        for g in FIXTURES + [start.game(p) for p in parts.NAMES]:
            for path, text in check.shown(g):
                if "{" not in text:
                    self.assertIsNone(wall_out.why_not(text, "latin", path.startswith("/story")), text)
        from describe import ready
        for s in ready.SETS.values():
            for path, text in check.strings(copy.deepcopy(s.blocks)):
                if path.rsplit("/", 1)[1] in wall_out._NAMES or path.rsplit("/", 1)[1] in ("order", "hand", "guide"):
                    continue
                self.assertIsNone(wall_out.why_not(text, "latin", path.startswith("/story")), (s.name, text))


if __name__ == "__main__":
    everything = "--all" in sys.argv
    ran = unittest.main(argv=[a for a in sys.argv if a != "--all"], exit=False).result
    if everything and ran.skipped:
        print("--all: %d were left out, the first because: %s" % (len(ran.skipped), ran.skipped[0][1]), file=sys.stderr)
    sys.exit(not ran.wasSuccessful() or bool(everything and ran.skipped))
