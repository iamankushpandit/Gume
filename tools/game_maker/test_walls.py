# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Tests for what a game's source can make the compiler read, tell or use up:

    python tools/game_maker/test_walls.py

The first half needs nothing. The second needs a clang with the wasm32 target
(card.find_clang()) and passes over itself where there is none. It takes the
walls one at a time, the others switched off, so that none can hide that
another has gone. CI runs it with two compilers: Ubuntu's clang, and the one
the maker's own setup fetches (game-maker-installer.yml).
"""

import os
import random
import re
import sys
import tempfile
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import card      # noqa: E402
import scaffold  # noqa: E402
import walls     # noqa: E402

GAME = """#include "../braino.h"
BRAINO_EXPORT("init") void init(void) {}
BRAINO_EXPORT("frame") void frame(int32_t now) { braino_fill_rect(now, 0, 9, 9, 0xFFFF); }
"""
SECRET = "ZZ_NOBODY_IS_TO_SEE_THIS"
HIDDEN = "#if 0\n' /*\n#endif\n#include %s\n#if 0\n' */\n#endif\n"
GLUED = '#define J(a,b) a##b\nJ(as,m)(".incbin \\"%s\\"");\n'
MARKER = '# 1 "//nohost.invalid/share/x" 1\n'
# Two readers of C part here: one still sees a comment where the other sees code.
PARTED = "//x \\\n\r/*\n%s\n/* */\n"
PARTED_BY_A_LETTER = '#define Q \u2e2fR"(" /* )"\n%s\n/* */\n'
# Most have been compiled into a game by a clang that was shown them.
TRIED = {
    "an include hidden by an apostrophe": HIDDEN % '"../secret.h"',
    "assembler glued together": GLUED % "../secret.h",
    "assembler glued to a name": '#define J(a,b) a##b\nJ(__as,m__)(".incbin \\"../secret.h\\"");\n',
    "a question about a file": '#if __has_include("../secret.h")\nstatic int32_t there;\n#endif\n',
    "a pragma glued together": '#define J(a,b) a##b\nJ(_Pra,gma)("GCC dependency \\"../secret.h\\"")\n',
    "the builder's folder": "static const char *who = __FILE__;\n",
    "the builder's folder, by its function": "static const char *who = __builtin_FILE();\n",
    "the file's name": "static const char *who = __FILE_NAME__;\n",
    "the first file": "static const char *who = __BASE_FILE__;\n",
    "the file's day": "static const char *when = __TIMESTAMP__;\n",
    "the day": "static const char *when = __DATE__;\n",
    "another computer": '#include "//somebody/share/x.h"\n',
    "another computer, hidden": HIDDEN % '"//somebody/share/x.h"',
    "another computer, asked about": '#if __has_include("//somebody/share/x.h")\n#endif\n',
    "another computer, by a macro": '#define X "//somebody/share/x.h"\n#include X\n',
    "another computer, in assembler": GLUED % "//somebody/share/x",
    "another computer, as a line's place": MARKER,
    "another computer, by a joined comment": PARTED % MARKER,
    "another computer, by a letter": PARTED_BY_A_LETTER % MARKER,
    "a joined line": '#inc\\\nlude "../secret.h"\n',
    "a joined line with a space": '#inc\\ \nlude "../secret.h"\n',
    "a joined line with many": "#inc\\" + " \t" * 400 + '\nlude "../secret.h"\n',
    "a joined comment": PARTED % '#include "../secret.h"',
    "assembler in a joined comment": PARTED % '__asm__(".incbin \\"../secret.h\\"");',
    "an old Mac's line end": '// \r#include "../secret.h"\n',
    "a letter the compiler takes for none": PARTED_BY_A_LETTER % '#include "../secret.h"',
    "a letter said by its number": '\\u0061sm(".incbin \\"../secret.h\\"");\n',
    "a trigraph": '??=include "../secret.h"\n',
    "a trigraph that joins": '#inc??/\nlude "../secret.h"\n',
    "the other sign for #": '%:include "../secret.h"\n',
    "a comment before it": '/* \n */ #include "../secret.h"\n',
    "a raw string": 'static const char *s = R"(" \n#include "../secret.h"\n)";\n',
    "assembler between raw strings": 'static const char *a = R"(" )"; __asm__(R"(.incbin "../secret.h")"); '
                                     'static const char *b = R"( " )";\n',
    "a file as numbers": '#embed "../secret.h"\n',
    "a header of the compiler's": "#include <stdint.h>\n",
    "plain assembler": '__asm__(".incbin \\"../secret.h\\"");\n',
    "a line said to be another": '#line 1 "/etc/passwd"\n',
    "a comment never closed": "/* and so on\n",
    "a letter that is not a plain one": "/* caf\u00e9 */\n",
    "a nought": "/* \0 */\n",
}
FINE = ("/* it's fine, \"really */ static int32_t a; // don't\n",
        "static const char q = '\"', b = '\\'', *s = \"it's /* no comment */ // nor this\";\n",
        "#define SQ(x) ((x) * (x))\n#define SAY(x) #x\n#ifndef X\n#define X 1\n#else\n#endif // X\n",
        "static const char *u = \"\\\"asm\\\" ## __FILE__ really??\"; static float f = 1.5e+3f;\r\n",
        "static __attribute__((noinline)) int32_t m(void) { return __INT32_MAX__ % __LINE__; }\n",
        "  #  define   Y   1 /* two\n lines */ + 2\nstatic int32_t y = Y;\n/**/ #undef Y\n")


def test_what_reads_this_computer_is_refused():
    for name, text in TRIED.items():
        for whole in (GAME + text, (GAME + text).encode("utf-8")):
            assert walls.problems(whole), name
    for text in FINE:
        assert walls.problems(GAME + text) == [], (text, walls.problems(GAME + text))


def test_a_file_from_notepad_is_a_game():
    """A byte-order mark in front, and Windows' line ends."""
    saved = b"\xef\xbb\xbf" + GAME.replace("\n", "\r\n").encode("ascii")
    assert walls.problems(saved) == [] and walls.cleaned(saved) == GAME
    assert walls.problems(GAME.encode("ascii") + b"\xef\xbb\xbf")       # only in front


def test_reading_takes_no_longer_than_the_text_is():
    """256 KB of the worst there is, in far less than the time a person waits."""
    for bit in ('"\\"', '"', "'", "\\", "/*", "/* ", "/", "*/", '"" ', "1e+", ".", "a", " ", "\t", "?", "#", "##",
                "#\n", "\n", '"\n', "R", 'R"" ', "%:", "%", "\\ ", "$", "a\n", "/**/", "//\n", "\u00e9", "0'"):
        for front in ("", '"', "/*", "#define X "):
            most = walls.SOURCE_MOST if not front else walls.SOURCE_MOST // 8
            text = (front + bit * (most // len(bit)))[:most]
            for read in (walls.problems, walls.problems_after, lambda t: list(walls._tokens(t))):
                started = time.process_time()
                read(text)
                assert time.process_time() - started < 2, (read.__name__, front, bit)


def test_a_refused_source_never_reaches_the_compiler():
    """On Windows the asking alone would offer another computer the sign-in."""
    started, real = [], (walls.subprocess.run, walls.subprocess.Popen)

    def start(*a, **_k):
        started.append(a)
        raise OSError("started")
    walls.subprocess.run = walls.subprocess.Popen = start
    try:
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "zz.c"
            for name, text in TRIED.items():
                source.write_bytes((GAME + text).encode("utf-8"))
                ok, said = walls.compile("clang", source, Path(tmp) / "g.wasm", card.FLAGS, card.WARNINGS)
                assert not ok and "error:" in said and not started, name
    finally:
        walls.subprocess.run, walls.subprocess.Popen = real


def test_what_the_preprocessor_made_is_read_too():
    fine = ('# 1 "game.c"\n# 1 "<built-in>" 1\n# 1 "./../braino.h" 1 3\nint a;\n# 2 "../inc\\\\stdint.h" 2\n'
            '# 7 ".\\\\game.c"\nint b;\n')
    assert walls.problems_after(fine) == [], walls.problems_after(fine)
    asked, real = [], (os.path.realpath, os.path.exists, os.stat)
    os.path.realpath = os.path.exists = os.stat = lambda *a, **_k: asked.append(a)
    try:
        for bad in ('# 1 "C:\\\\x\\\\secret.h" 1\nint a;\n', "asm (\"x\");\n", " # include \"x\"\n", MARKER,
                    '# 1 "//nohost.invalid/share/game.c" 1\n', '# 1 "../../game.c"\n', '# 1 "game.c" 1 x\n',
                    "#pragma GCC dependency \"x\"\n", "int a; __asm__ volatile(\"\");\n",
                    'const char *a = R"(" )"; __asm__(R"( ... )"); const char *b = R"( " )";\n',
                    '#line 1 "x"\n', "a ## b\n", "\u2e2f\n", '"\n'):
            assert walls.problems_after(fine + bad), bad
    finally:
        os.path.realpath, os.path.exists, os.stat = real
    assert not asked, asked         # a name is compared, and nobody is asked for the file


def test_compile_asks_what_the_preprocessor_made():
    """And says nothing of this computer when the compiler falls over."""
    kept = (walls.preprocess, walls.make, walls.lay_out)
    with tempfile.TemporaryDirectory() as d:
        source, out = Path(d) / "zz.c", Path(d) / "zz.wasm"
        source.write_text("int a;\n")
        walls.lay_out = lambda *_a: Path(d)
        walls.make = lambda *_a: (_ for _ in ()).throw(AssertionError("it was compiled"))
        walls.preprocess = lambda *_a: ('# 1 "C:/x/secret.h" 1\nint a;\n', "")
        try:
            ok, said = walls.compile("clang", source, out, ["--target=wasm32"], [])
            assert not ok and said.startswith("zz.c: error: ") and not out.exists(), said
            walls.preprocess = lambda *_a: (None, "PLEASE submit a bug report\nStack dump:\n0. D:\\work of somebody\\clang")
            ok, said = walls.compile("clang", source, out, ["--target=wasm32"], [])
            assert not ok and "gave up" in said and "somebody" not in said, said
        finally:
            walls.preprocess, walls.make, walls.lay_out = kept


BITS = ['"', "'", "\\", '\\"', "\\'", "\\\\", "/*", "*/", "//", "/", "*", "\n", "\n", " ", "\t", "R", "u8", "L", "1", "0'",
        "e+", ".", "SEEN", "SEEN", "x", "?", "??", "(", ")", "%", ":", "%:", "<:", '"a"', "'b'", "-", "+", "_", "$",
        "\r", "\v", "\\ \n", "\\\n", "0x1p-", "\u2e2f"]


def test_the_compiler_reads_the_same_words():
    """Made-up texts that the first reading lets through: what is a comment, a
    string and a word to it is that to this compiler too."""
    dice, texts = random.Random(5), []
    while len(texts) < 120:
        text = "".join(dice.choice(BITS) for _ in range(dice.randint(3, 22)))
        if "SEEN" in text and not walls.problems(text):
            texts.append(walls.cleaned(text) + "\n")
    with tempfile.TemporaryDirectory() as tmp:
        for i, text in enumerate(texts):
            (Path(tmp) / ("%d.c" % i)).write_bytes(text.encode("utf-8"))
        out = walls.subprocess.run([str(card.find_clang()), card.FLAGS[0], "-w", *walls.LANGUAGE, "-E",
                                    *["%d.c" % i for i in range(len(texts))]], cwd=tmp, capture_output=True)
    got, at = {}, None
    for line in out.stdout.decode("utf-8").replace("\r\n", "\n").split("\n"):
        name = re.match(r'# \d+ "([^"]*)"', line)
        if name:
            at = int(name.group(1)[:-2]) if name.group(1)[0].isdigit() else at
        elif at is not None:
            got[at] = got.get(at, "") + line + "\n"

    def words(text):
        return "".join(t for kind, t in walls._tokens(text) if kind != "line")
    for i, text in enumerate(texts):
        assert words(text) == words(got.get(i, "")), (text, got.get(i))


class Build:
    """The folder of one build, with a secret beside it."""

    def __init__(self, text):
        self.text, self.tmp = text, tempfile.TemporaryDirectory()

    def __enter__(self):
        self.clang = str(card.find_clang())
        self.folder = walls.lay_out(self.clang, self.text, self.tmp.__enter__())
        self.secret = self.folder.parent / "secret.h"
        self.secret.write_text('static const char *secret = "%s";\n' % SECRET)
        return self

    def __exit__(self, *_a):
        self.tmp.__exit__(None, None, None)

    def here(self, text):
        """Another computer's file, as one of this computer's."""
        return text.replace("//somebody/share/x.h", self.secret.as_posix()) \
                   .replace("//somebody/share/x", self.secret.as_posix())

    def made(self):
        got = self.folder / "game.wasm"
        return got.read_bytes() if got.exists() else b""


def test_the_preprocessor_is_shown_no_other_file():
    """Its file system alone: neither reading is asked."""
    for name, text in TRIED.items():
        with Build("") as b:
            (b.folder / "game.c").write_bytes((GAME + b.here(text)).encode("utf-8"))
            seen, _said = walls.preprocess(b.clang, b.folder, card.FLAGS[0])
            assert SECRET not in (seen or ""), name
            assert "static int32_t there" not in (seen or ""), name
            assert b.folder.parent.name not in (seen or "").replace(b.secret.as_posix(), ""), name


def test_the_compiler_is_shown_no_other_file_and_takes_no_assembler():
    """The last step alone, given what no reading let through."""
    tail = 'BRAINO_EXPORT("p") const char *p(void) { return secret; }\n'
    with Build(GAME) as b:
        seen, _said = walls.preprocess(b.clang, b.folder, card.FLAGS[0])
        ok, said = walls.make(b.clang, b.folder, seen, card.FLAGS, card.WARNINGS)
        assert ok and b.made(), said
        for name in ('"%s"' % b.secret.as_posix(), '"../secret.h"', '"secret.h"'):
            (b.folder / "game.wasm").unlink(missing_ok=True)
            ok, _said = walls.make(b.clang, b.folder, seen + "#include %s\n" % name + tail.replace(
                'BRAINO_EXPORT("p")', '__attribute__((export_name("p")))'), card.FLAGS, card.WARNINGS)
            assert not ok and not b.made(), name
        for text in ('__asm__(".incbin \\"%s\\"");' % b.secret.as_posix(), '__asm__("nop");',
                     'int q(void) { __asm__ volatile("nop"); return 1; }', 'asm("nop");',
                     '_Pragma("clang diagnostic push") __asm("nop");'):
            ok, said = walls.make(b.clang, b.folder, seen + text + "\n", card.FLAGS, card.WARNINGS)
            assert not ok and not b.made(), (text, said)


def test_nothing_of_this_computer_is_in_what_is_made():
    """Both readings passed over: the names it is given say nothing."""
    real = walls.problems, walls.problems_after
    walls.problems = walls.problems_after = lambda _text: []
    try:
        with tempfile.TemporaryDirectory(prefix="zzsomebody") as tmp:
            source, out = Path(tmp) / "zz.c", Path(tmp) / "g.wasm"
            for word in ("__FILE__", "__BASE_FILE__", "__builtin_FILE()"):
                source.write_text(GAME + "BRAINO_EXPORT(\"p\") const char *p(void) { return %s; }\n" % word)
                ok, said = card.compile_game(source, out)
                assert ok, said
                made = out.read_bytes()
                assert b"game.c" in made and b"braino-" not in made and b"zzsomebody" not in made, word
            source.write_text(GAME + "static int32_t x = nothing;\n#warning \"look\"\n#include \"nowhere.h\"\n")
            _ok, said = card.compile_game(source, out)
            assert "zz.c:" in said and "braino-" not in said and "zzsomebody" not in said, said
    finally:
        walls.problems, walls.problems_after = real


def test_the_game_is_compiled_from_what_was_read():
    with tempfile.TemporaryDirectory() as tmp:
        source, out = Path(tmp) / "zz.c", Path(tmp) / "g.wasm"
        source.write_bytes(b"\xef\xbb\xbf" + GAME.replace("\n", "\r\n").encode("ascii"))
        ok, said = card.compile_game(source, out)
        assert ok and not said, said
        assert card.problems_in(card.inspect(out)) == []
        # The compiler's words are about the source's own lines, by its name alone.
        source.write_text(GAME + "\nstatic int32_t x = nothing;\n", encoding="utf-8")
        ok, said = card.compile_game(source, out)
        assert not ok and "zz.c:5:" in said and "nothing" in said, said
        assert str(tmp) not in said and not out.exists(), said
        # A folder named in the surroundings is not looked in either.
        (Path(tmp) / "secret.h").write_text("static int32_t secret;\n")
        os.environ["CPATH"] = str(tmp)
        try:
            with Build('#include "../braino.h"\n#include "elsewhere.h"\n') as b:
                (Path(tmp) / "elsewhere.h").write_text("static int32_t secret;\n")
                seen, said = walls.preprocess(b.clang, b.folder, card.FLAGS[0])
        finally:
            del os.environ["CPATH"]
        assert seen is None and "elsewhere.h" in said, said


DOUBLING = "#define A0 1+1\n" + "".join("#define A%d A%d+A%d\n" % (n + 1, n, n) for n in range(26))


def test_a_build_that_grows_and_grows_is_ended():
    with tempfile.TemporaryDirectory() as tmp:
        source, out = Path(tmp) / "zz.c", Path(tmp) / "g.wasm"
        for name, text in (("200 MB of table", "BRAINO_EXPORT(\"p\") char big[200 << 20] = {1};\n"),
                           ("8 MB of table", "BRAINO_EXPORT(\"p\") char big[9 << 20] = {1};\n"),
                           ("#defines that double", DOUBLING + "BRAINO_EXPORT(\"p\") int32_t p(void) "
                                                               "{ return A26; }\n"),
                           ("#defines that say 2 MB", DOUBLING + "BRAINO_EXPORT(\"p\") int32_t p(void) "
                                                                 "{ return A19; }\n")):
            text = text.replace('BRAINO_EXPORT("p") char', "char").replace("{1};\n", "{1};\nBRAINO_EXPORT(\"q\") "
                                                                           "char *q(void) { return big; }\n")
            source.write_text(GAME + text)
            started = time.monotonic()
            ok, said = card.compile_game(source, out)
            assert not ok and "zz.c: error: The game" in said and not out.exists(), (name, said[:300])
            assert time.monotonic() - started < walls.SECONDS_MOST + 20, name


def test_a_program_that_never_ends_or_takes_everything_is_ended():
    """The limits themselves, on programs of no compiler's."""
    real = walls.SECONDS_MOST, walls.MEMORY_MOST
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp) / "g"
        folder.mkdir()
        walls.SECONDS_MOST = 3
        try:
            try:
                walls.run([sys.executable, "-c", "while True: pass"], folder)
            except walls.TooMuch as e:
                assert "too long" in str(e)
            else:
                raise AssertionError("it was left running")
            walls.SECONDS_MOST, walls.MEMORY_MOST = 60, 64 << 20
            code, _said = walls.run([sys.executable, "-c", "x = b'1' * (900 << 20); print(len(x))"], folder)
            assert code != 0, "it had 900 MB"
        finally:
            walls.SECONDS_MOST, walls.MEMORY_MOST = real


def test_every_game_there_is_builds_with_this_compiler():
    """The starting game and the examples, as they are made on this computer:
    built, and shallow enough for the smallest console (--no-wasm-opt)."""
    whole = [("the starting game", scaffold.TEMPLATES / "game.c.tmpl")]
    whole += [(e["id"], scaffold.EXAMPLES / e["id"] / "game.c") for e in scaffold.examples() if not e.get("template")]
    assert len(whole) > 2
    print("   with %s %s" % (card.find_clang(), walls.leaves_functions_apart(str(card.find_clang()))))
    with tempfile.TemporaryDirectory() as tmp:
        source, out = Path(tmp) / "zz.c", Path(tmp) / "g.wasm"
        for name, path in whole:
            source.write_text(scaffold.fill(path.read_text(encoding="utf-8"), {"TITLE": "Zz", "BLURB": "Zz."}),
                              encoding="utf-8")
            ok, said = card.compile_game(source, out)
            assert ok, (name, said)
            assert card.problems_in(card.inspect(out)) == [], name


if __name__ == "__main__":
    ALONE = ("test_what_reads_this_computer_is_refused", "test_a_refused_source_never_reaches_the_compiler",
             "test_what_the_preprocessor_made_is_read_too", "test_a_file_from_notepad_is_a_game",
             "test_reading_takes_no_longer_than_the_text_is",
             "test_a_program_that_never_ends_or_takes_everything_is_ended")
    for name, fn in sorted(globals().items()):
        if name.startswith("test_") and callable(fn):
            if name not in ALONE and not card.find_clang():
                print("skipped: no clang with the wasm32 target on this computer: %s" % name)
                continue
            fn()
            print("ok", name, flush=True)
