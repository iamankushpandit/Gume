# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Tests for what a game's source can make the compiler read or tell:

    python tools/game_maker/test_walls.py

The first half needs nothing. The second needs a clang with the wasm32 target
(card.find_clang()) and passes over itself where there is none: it goes round
the first reading on purpose, to see that the walls behind it stand alone.
"""

import os
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import card      # noqa: E402
import walls     # noqa: E402

GAME = """#include "../braino.h"
BRAINO_EXPORT("init") void init(void) {}
BRAINO_EXPORT("frame") void frame(int32_t now) { braino_fill_rect(now, 0, 9, 9, 0xFFFF); }
"""
SECRET = "ZZ_NOBODY_IS_TO_SEE_THIS"
HIDDEN = "#if 0\n' /*\n#endif\n#include %s\n#if 0\n' */\n#endif\n"
GLUED = '#define J(a,b) a##b\nJ(as,m)(".incbin \\"%s\\"");\n'
# Each has been compiled into a game by a clang that was shown it.
TRIED = {
    "an include hidden by an apostrophe": HIDDEN % '"../secret.h"',
    "assembler glued together": GLUED % "../secret.h",
    "assembler glued to a name": '#define J(a,b) a##b\nJ(__as,m__)(".incbin \\"../secret.h\\"");\n',
    "a question about a file": '#if __has_include("../secret.h")\nstatic int32_t there;\n#endif\n',
    "a pragma glued together": '#define J(a,b) a##b\nJ(_Pra,gma)("GCC dependency \\"../secret.h\\"")\n',
    "the builder's folder": "static const char *who = __FILE__;\n",
    "the day": "static const char *when = __DATE__;\n",
    "another computer": '#include "//somebody/share/x.h"\n',
    "another computer, hidden": HIDDEN % '"//somebody/share/x.h"',
    "another computer, asked about": '#if __has_include("//somebody/share/x.h")\n#endif\n',
    "another computer, by a macro": '#define X "//somebody/share/x.h"\n#include X\n',
    "another computer, in assembler": GLUED % "//somebody/share/x",
    "a joined line": '#inc\\\nlude "../secret.h"\n',
    "a joined line with a space": '#inc\\ \nlude "../secret.h"\n',
    "an old Mac's line end": '// \r#include "../secret.h"\n',
    "the other sign for #": '%:include "../secret.h"\n',
    "a comment before it": '/* \n */ #include "../secret.h"\n',
    "a raw string": 'static const char *s = R"(" \n#include "../secret.h"\n)";\n',
    "a file as numbers": '#embed "../secret.h"\n',
    "plain assembler": '__asm__(".incbin \\"../secret.h\\"");\n',
    "a line said to be another": '#line 1 "/etc/passwd"\n',
    "a comment never closed": "/* and so on\n",
}
FINE = ("/* it's fine, \"really */ static int32_t a; // don't\n",
        "static const char q = '\"', b = '\\'', *s = \"it's /* no comment */ // nor this\";\n",
        "#define SQ(x) ((x) * (x))\n#define TWO(a, \\\n            b) a, b\n#ifndef X\n#define X 1\n#else\n#endif\n",
        "static const char *u = \"\u00e9 \\\"asm\\\"\"; static float f = 1.5e+3f;\r\n")


def test_what_reads_this_computer_is_refused():
    for name, text in TRIED.items():
        assert walls.problems(GAME + text), name
    for text in FINE:
        assert walls.problems(GAME + text) == [], (text, walls.problems(GAME + text))


def test_a_refused_source_never_reaches_the_compiler():
    """On Windows the asking alone would offer another computer the sign-in."""
    started, real = [], walls.subprocess.run
    walls.subprocess.run = lambda *a, **_k: started.append(a) or (_ for _ in ()).throw(OSError("started"))
    try:
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "zz.c"
            for name, text in TRIED.items():
                source.write_bytes((GAME + text).encode("utf-8"))
                ok, said = walls.compile("clang", source, Path(tmp) / "g.wasm", card.FLAGS, card.WARNINGS)
                assert not ok and "error:" in said and not started, name
    finally:
        walls.subprocess.run = real


def test_what_the_preprocessor_made_is_read_too():
    mine = lambda p: p.endswith("braino.h")     # noqa: E731
    fine = '# 1 "zz.c"\n# 1 "<built-in>" 1\n# 1 "../braino.h" 1 3\nint a;\n# 2 "zz.c" 2\nint b;\n'
    assert walls.problems_after(fine, mine) == []
    for bad in ('# 1 "C:\\\\x\\\\secret.h" 1\nint a;\n', "asm (\"x\");\n", " # include \"x\"\n",
                "#pragma GCC dependency \"x\"\n", "int a; __asm__ volatile(\"\");\n"):
        assert walls.problems_after(fine + bad, mine), bad


def _folder(tmp, text):
    root = Path(tmp)
    (root / "zz").mkdir()
    (root / "braino.h").write_bytes((card.ROOT / "wasm" / "braino.h").read_bytes())
    (root / "secret.h").write_text('static const char *secret = "%s";\n' % SECRET)
    (root / "zz" / "zz.c").write_text(text, encoding="utf-8")
    return root / "zz" / "zz.c", root / "out"


def test_the_walls_stand_without_the_first_reading():
    """problems() is passed over, as if a new trick had got by it."""
    clang, real = card.find_clang(), walls.problems
    walls.problems = lambda _text: []
    try:
        for name, text in TRIED.items():
            with tempfile.TemporaryDirectory() as tmp:
                if "//somebody" in text:        # a place of this computer in its stead
                    text = text.replace("//somebody/share/x.h", (Path(tmp) / "secret.h").as_posix()) \
                               .replace("//somebody/share/x", (Path(tmp) / "secret.h").as_posix())
                source, out = _folder(tmp, GAME + text + "BRAINO_EXPORT(\"p\") int32_t p(int32_t i) "
                                                         "{ return i; }\n")
                out.mkdir()
                walls.compile(clang, source, out / "g.wasm", card.FLAGS, card.WARNINGS)
                seen, _said = walls.preprocess(clang, source, out, card.FLAGS[:1])
                made = (out / "g.wasm").read_bytes() if (out / "g.wasm").exists() else b""
            assert SECRET.encode() not in made and SECRET not in (seen or ""), name
            assert "static int32_t there" not in (seen or ""), name
            assert Path(tmp).name.encode() not in made, name      # nor the folder it was built in
            if "assembler" in name:
                assert not made, name
    finally:
        walls.problems = real


def test_the_game_is_compiled_from_what_was_read():
    clang = card.find_clang()
    with tempfile.TemporaryDirectory() as tmp:
        source, out = _folder(tmp, GAME)
        ok, said = card.compile_game(source, out / "g.wasm")
        assert ok and not said, said
        assert card.problems_in(card.inspect(out / "g.wasm")) == []
        # The compiler's words are about the source's own lines, by its name alone.
        source.write_text(GAME + "\nstatic int32_t x = nothing;\n", encoding="utf-8")
        ok, said = card.compile_game(source, out / "g.wasm")
        assert not ok and "zz.c:5:" in said and "nothing" in said, said
        assert str(tmp) not in said and not (out / "g.wasm").exists(), said
        # A folder named in the surroundings is not looked in either.
        source.write_text('#include "../braino.h"\n#include "secret.h"\n', encoding="utf-8")
        os.environ["CPATH"] = str(tmp)
        try:
            seen, said = walls.preprocess(clang, source, out, card.FLAGS[:1])
        finally:
            del os.environ["CPATH"]
        assert seen is None and "secret.h" in said, said


if __name__ == "__main__":
    ALONE = ("test_what_reads_this_computer_is_refused", "test_a_refused_source_never_reaches_the_compiler",
             "test_what_the_preprocessor_made_is_read_too")
    for name, fn in sorted(globals().items()):
        if name.startswith("test_") and callable(fn):
            if name not in ALONE and not card.find_clang():
                print("skipped: no clang with the wasm32 target on this computer: %s" % name)
                continue
            fn()
            print("ok", name)
