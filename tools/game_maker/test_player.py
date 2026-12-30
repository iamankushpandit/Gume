# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Tests for the maker's own player and the examples it starts people from:

    python tools/game_maker/test_player.py

Needs Node and a clang with the wasm32 target; says so and passes over itself
where one is missing. Each game is built as the maker builds one, outside
wasm/, and opened on every shape of console. No console's own program runs.
"""

import contextlib
import json
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import card      # noqa: E402
import player    # noqa: E402
import scaffold  # noqa: E402
import wasm_depth  # noqa: E402  (tools/, on the path card.py set)

HEAD = """#include "../braino.h"
BRAINO_EXPORT("init") void init(void) {}
static int32_t n, was;
static int32_t pressed(void) {
    braino_touch t; int32_t new_press;
    braino_touch_read(&t); new_press = t.down && !was; was = t.down;
    return new_press;
}
"""
FRAME = 'BRAINO_EXPORT("frame") void frame(int32_t now) { (void)now; int32_t hit = pressed();\n%s\n(void)hit; }\n'
PAINT = "if (!n || hit) braino_fill_rect(0, 0, braino_screen_w(), braino_screen_h(), n & 1 ? 0x1F : 0x3F);\n"
BUTTON = 'braino_button(%d, 60, 100, 60, 0xFFFF, 0); braino_text(%d, 80, "Go", 2, 2, 0, 0xFFFF);\n'


@contextlib.contextmanager
def built(source, checks=None):
    """`source` as a game's own folder and card folder, in a temporary place."""
    kept = card.folder, scaffold.source_dir
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "zz").mkdir()
        (root / "braino.h").write_bytes((card.ROOT / "wasm" / "braino.h").read_bytes())
        (root / "zz" / "zz.c").write_text(source, encoding="utf-8")
        card.folder = scaffold.source_dir = lambda _gid: root / "zz"
        try:
            ok, said = card.compile_game(root / "zz" / "zz.c", root / "zz" / "game.wasm")
            assert ok, said
            if checks:
                player.save_checks("zz", checks)
            yield root / "zz"
        finally:
            card.folder, scaffold.source_dir = kept


def tried(source, checks=None, needs=()):
    with built(source, checks):
        got = player.test({"id": "zz", "needs": list(needs)})
    assert got["fault"] is None, got["fault"]
    return got


def said(source):
    return " ".join(tried(source)["problems"])


def test_every_example_plays_on_every_console():
    made = scaffold.examples()
    assert len(made) >= 4
    for e in made:
        assert (scaffold.EXAMPLES / e["id"] / "picture.png").exists(), e["id"]
        source = scaffold.TEMPLATES / "game.c.tmpl" if e.get("template") \
            else scaffold.EXAMPLES / e["id"] / "game.c"
        text = scaffold.fill(source.read_text(encoding="utf-8"),
                             {"TITLE": scaffold.c_string(e["title"]), "BLURB": e["blurb"]})
        with built(text) as folder:
            got = player.test({"id": "zz", "needs": e["needs"]})
            depth = wasm_depth.measure((folder / "game.wasm").read_bytes())["bytes"]
        assert got["problems"] == [], (e["id"], got["problems"])
        assert len(got["runs"]) == len(player.shapes({})) and all(r["answered"] for r in got["runs"])
        assert depth <= wasm_depth.GAME_DEPTH, (e["id"], depth)


def test_what_is_wrong_is_said_in_words():
    assert "The screen stays empty." in said(HEAD + FRAME % "n++;")
    assert "nothing to press" in said(HEAD + FRAME % "braino_fill_rect(9, 9, 50, 50, 0xFFFF);").lower()
    assert "Nothing happens when a button is pressed." in said(HEAD + FRAME % (BUTTON % (40, 70)))
    past = said(HEAD + FRAME % (PAINT + "n += !n || hit;" + BUTTON % (260, 290)))
    assert "Past the edge of the screen" in past, past


def test_a_game_that_ends_itself_is_said_to():
    trap = tried(HEAD + FRAME % (PAINT + "n = 1;" + BUTTON % (40, 70) +
                                 "if (hit) __builtin_trap();"))
    assert all(r["problems"] for r in trap["runs"])


def test_a_game_that_never_comes_back_is_ended():
    player.SHAPE_S, kept = 5, player.SHAPE_S
    try:
        words = said(HEAD + FRAME % (PAINT + "for (;;) n += braino_screen_w();"))
    finally:
        player.SHAPE_S = kept
    assert "never came back" in words, words


COUNTER = HEAD + """static char word[7] = "Taps 0";
""" + FRAME % (PAINT + "if (hit) word[5] = (char)('0' + (n - 1 + STEP) % 10);\n"
               "n = 1 + word[5] - '0'; braino_text(60, 20, word, 6, 2, 0xFFFF, 0x1F);" + BUTTON % (40, 70))


def test_a_check_that_was_kept_is_pressed_again():
    check = [{"say": "One press is one tap", "seed": 3, "after": 20, "sees": ["Taps 1"],
              "presses": [{"after": 20, "on": "Go", "x": .28, "y": .43}]}]
    got = tried(COUNTER.replace("STEP", "1"), check)
    assert got["problems"] == [] and got["checks"][0]["ok"], got
    got = tried(COUNTER.replace("STEP", "2"), check)
    assert not got["checks"][0]["ok"] and "Taps 1" in got["checks"][0]["why"], got["checks"]
    assert "One press is one tap" in got["problems"][0]


def test_a_check_holds_only_what_a_check_may():
    good = {"say": "a", "seed": 1, "after": 0, "sees": ["b"], "presses": []}
    rows = [good, {"say": "x"}, 7, dict(good, seed=-9, after=10 ** 9, extra="no"), dict(good, seed=float("inf"))]
    clean = player.clean_checks(rows)
    assert len(clean) == 2 and clean[1]["after"] == 3000 and "extra" not in clean[1]
    assert player.clean_checks({"checks": rows}) == [] and json.dumps(clean)


if __name__ == "__main__":
    missing = "Node" if not player.node() else "clang with the wasm32 target" if not card.find_clang() else None
    for name, fn in sorted(globals().items()):
        if name.startswith("test_") and callable(fn):
            if missing and name != "test_a_check_holds_only_what_a_check_may":
                print("skipped: no %s on this computer: %s" % (missing, name))
                continue
            fn()
            print("ok", name)
