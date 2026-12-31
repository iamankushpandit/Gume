"""Tests for card.py, scaffold.py and the agent's source rules:

    python tools/game_maker/test_card.py

Pure: no compiler is run. The .wasm files read are the examples the
repository already holds (wasm/duel/duel.wasm and its neighbours), and the
flags are held to wasm/duel/build.sh, where the firmware states them.
"""

import re
import subprocess
import sys
import tempfile
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import agent     # noqa: E402
import card      # noqa: E402
import host      # noqa: E402
import wasm_budget  # noqa: E402
import wasm_depth  # noqa: E402  (tools/wasm_depth.py; card.py puts tools/ on the path)
import scaffold  # noqa: E402
import walls     # noqa: E402

ROOT = card.ROOT
SPEC = {"title": "Zz Test Game", "subtitle": "Press the thing.", "blurb": "Press the thing to score.",
        "idea": "A thing to press.", "needs": ["colour", "nearby"]}


def test_flags_are_the_firmwares():
    text = (ROOT / "wasm" / "duel" / "build.sh").read_text(encoding="utf-8")
    text = text[text.index('"$CLANG"'):]            # the command, not the comments above it
    theirs = set(re.findall(r"(?<![\w-])(-(?:Wl,|O|f|nostdlib|-target)[^\s\\]*)", text))
    assert theirs, "wasm/duel/build.sh: no flags were read"
    ours = set(card.FLAGS) - set(card.WARNINGS)
    assert theirs <= ours, "missing from card.FLAGS: %s" % sorted(theirs - ours)
    assert ours <= theirs, "not in wasm/duel/build.sh: %s" % sorted(ours - theirs)


def test_limits_are_read_from_the_firmware():
    lim = card.limits()
    assert lim["file_bytes"] == 64 * 1024 and lim["memory_bytes"] == 48 * 1024
    assert lim["call_ms"] == 3000 and lim["format"] == 1 and lim["api"] >= 1
    assert lim["id_max"] == 15 and lim["title_max"] == 23 and lim["subtitle_max"] == 39
    assert len(card.host_calls()) >= 40 and "fill_rect" in card.host_calls()


def test_the_examples_are_card_games():
    seen = 0
    for wasm in sorted((ROOT / "wasm").glob("*/*.wasm")):
        info = card.inspect(wasm)
        assert {"init", "frame"} <= set(info["exports"]) or wasm.stem == "stress", wasm
        assert all(module == "braino" for module, _name in info["imports"]), wasm
        assert len(info["sha256"]) == 64
        seen += 1
    assert seen >= 1


def _leb(n):
    out = bytearray()
    while True:
        byte = n & 0x7F
        n >>= 7
        out.append(byte | (0x80 if n else 0))
        if not n:
            return bytes(out)


def _name(s):
    return _leb(len(s)) + s.encode()


def _section(kind, body):
    return bytes([kind]) + _leb(len(body)) + body


def _module(imports=(), exports=("init", "frame"), pages=1, heap=1200, init=b""):
    """A .wasm with the sections card.inspect() reads, and no code but `init`."""
    types = _section(1, _leb(1) + b"\x60\x00\x00")
    imp = _section(2, _leb(len(imports)) + b"".join(_name(m) + _name(n) + b"\x00\x00"
                                                    for m, n in imports)) if imports else b""
    funcs = _section(3, _leb(len(exports)) + b"\x00" * len(exports))
    mem = _section(5, _leb(1) + b"\x01" + _leb(pages) + _leb(pages))
    glob = _section(6, _leb(1) + b"\x7f\x00\x41" + _sleb(heap) + b"\x0b")
    exp = _section(7, _leb(len(exports) + 1) + b"".join(
        _name(e) + b"\x00" + _leb(len(imports) + i) for i, e in enumerate(exports))
        + _name("__heap_base") + b"\x03\x00")
    bodies = [b"\x00" + (init if e == "init" else b"") + b"\x0b" for e in exports]
    code = _section(10, _leb(len(exports)) + b"".join(_leb(len(b)) + b for b in bodies))
    return b"\0asm\x01\0\0\0" + types + imp + funcs + mem + glob + exp + code


def test_what_a_game_takes_of_a_small_board():
    """The same game and the same answer as test/host/wasm_budget_test.cpp, so
    the console's sum and this one cannot come apart; and a game too big for a
    small board is said to be, though a larger console plays it."""
    released = ROOT / "wasm" / "stuck" / "released" / "tapsquare-5.16.0.wasm"
    info = card.inspect(released)
    assert info["budget"]["needs"] == 16096 and info["budget"]["fits"] and not info["too_big"], info["budget"]
    big = _inspect(_module(heap=16 * 1024))
    assert not card.problems_in(big) and big["budget"]["percent"] > 100
    assert "%d%%" % big["budget"]["percent"] in big["too_big"], big["too_big"]
    # A file too large to read beside the open card is not told it needs 40%.
    padded = _module(heap=1024) + b"\0" + _leb(7003) + b"\x02xx" + b"\0" * 7000
    long_file = _inspect(padded)
    assert not long_file["budget"]["fits"] and "a small ESP32 board can read" in long_file["too_big"], long_file
    assert wasm_budget.memory_for(None) == wasm_budget.N["MEMORY_MAX"] == wasm_budget.memory_for(60000)


def _sleb(n):
    out = bytearray()
    while True:
        byte = n & 0x7F
        n >>= 7
        done = (n == 0 and not byte & 0x40) or (n == -1 and byte & 0x40)
        out.append(byte | (0 if done else 0x80))
        if done:
            return bytes(out)


def _inspect(data):
    with tempfile.TemporaryDirectory() as d:
        path = Path(d) / "g.wasm"
        path.write_bytes(data)
        return card.inspect(path)


def test_a_good_module_has_no_problems():
    info = _inspect(_module(imports=[("braino", "fill_rect")]))
    assert card.problems_in(info) == [], card.problems_in(info)
    assert info["heap_base"] == 1200 and card.memory_kb(info) == 2


def test_what_a_console_would_refuse_is_said():
    libc = card.problems_in(_inspect(_module(imports=[("env", "memcpy")])))
    assert libc and "memcpy" in libc[0]
    no_frame = card.problems_in(_inspect(_module(exports=("init",))))
    assert any("frame" in p for p in no_frame)
    big = card.problems_in(_inspect(_module(heap=60000)))
    assert any("memory" in p.lower() for p in big)


def test_a_small_file_cannot_keep_the_maker_busy():
    """Each of these took from seconds to hours; none may take two."""
    def soon(data, says):
        t = time.monotonic()
        try:
            got = " ".join(card.problems_in(_inspect(data)))
        except card.CardError as e:
            got = str(e)
        assert time.monotonic() - t < 2 and says in got, (says, got, time.monotonic() - t)
    head = b"\0asm\x01\0\0\0"
    soon(head + b"\x06\x02\xff\x07" * 14000 + b"\x0b" * 8000, "damaged")      # one part, again and again
    soon(head + b"\x06\x02\xff\x07" * 260000, "a console reads at most")     # more than any console reads
    soon(_module() + _section(1, _leb(0)), "damaged")                       # out of order
    soon(head + b"\x01\x7f\x00", "damaged")                                 # longer than the file
    # Four thousand calls through a table of a thousand functions.
    n, calls = 1000, 4000
    call = b"\x41\x00\x11\x00\x00"
    bodies = [b"\x00\x0b"] * n + [b"\x00" + call * calls + b"\x0b"]
    soon(head + _section(1, _leb(1) + b"\x60\x00\x00") + _section(3, _leb(n + 1) + b"\x00" * (n + 1))
         + _section(4, _leb(1) + b"\x70\x00" + _leb(n)) + _section(5, b"\x01\x01\x01\x01")
         + _section(7, _leb(1) + _name("init") + b"\x00" + _leb(n))
         + _section(9, _leb(1) + b"\x00\x41\x00\x0b" + _leb(n) + b"".join(_leb(i) for i in range(n)))
         + _section(10, _leb(n + 1) + b"".join(_leb(len(b)) + b for b in bodies)), "too deep")


def test_too_deep_a_game_is_not_packed():
    """The limit src/wasm/WasmDepth.h states, from both sides, and what costs
    nothing: a way not taken together with another, and a loop's turns."""
    line = b"\x41\x10\x41\x01\x36\x02\x00"                       # memory[16] = 1
    fits = (wasm_depth.GAME_DEPTH - wasm_depth.WAY_IN) // wasm_depth.WIDER - 10
    assert not card.problems_in(_inspect(_module(init=line * fits)))
    said = card.problems_in(_inspect(_module(init=line * (fits + 20))))
    assert len(said) == 1 and "init()" in said[0] and "too deep" in said[0], said
    # if (1) { half } else { half }: only one of them is on the way.
    either = b"\x41\x01\x04\x40" + line * (fits - 20) + b"\x05" + line * (fits - 20) + b"\x0b"
    assert not card.problems_in(_inspect(_module(init=either)))
    # block { block { br_table } first; br out } second -- a switch: the same.
    switch = (b"\x02\x40\x02\x40\x41\x00\x0e\x01\x00\x01\x0b" + line * (fits - 20) + b"\x0c\x00\x0b")
    assert not card.problems_in(_inspect(_module(init=switch)))
    itself = card.problems_in(_inspect(_module(init=b"\x10\x00")))
    assert len(itself) == 1 and "calls itself (init calls init)" in itself[0], itself


def test_no_game_that_worked_in_a_release_is_refused():
    """The games of past releases are on people's cards, and the ones tracked
    beside their source ran on the boards in 5.16.0. None may be too deep now."""
    root = Path(__file__).resolve().parent.parent.parent
    released = sorted((root / "wasm" / "stuck" / "released").glob("*.wasm"))
    tracked = [root / "wasm" / n / (n + ".wasm") for n in ("duel", "keeper", "runaway", "spinner", "stress")]
    assert released
    for path in released + tracked:
        assert wasm_depth.problem(path.read_bytes()) is None, (path.name, wasm_depth.problem(path.read_bytes()))


def test_listing():
    spec = scaffold.complete(SPEC)
    assert spec["id"] == "zztestgame" and spec["needs"] == ["colour"] and spec["better_with"] == ["nearby"]
    kept = card.listing_text(spec)
    assert "needs = colour\n" in kept and "better-with = nearby\n" in kept
    assert "sha256" not in kept and "memory" not in kept
    on_card = card.listing_text(spec, 2, "ab" * 32)
    assert on_card.startswith("format = 1\napi = ") and "memory = 2\n" in on_card
    assert on_card.rstrip().endswith("sha256 = " + "ab" * 32)


def test_pack_writes_the_card_folder():
    spec = scaffold.complete(SPEC)
    with tempfile.TemporaryDirectory() as d:
        wasm = Path(d) / "in.wasm"
        wasm.write_bytes(_module(imports=[("braino", "text")]))
        dest = card.pack(spec, wasm, base=Path(d) / "sd")
        assert dest == Path(d) / "sd" / "apps" / "zztestgame"
        assert sorted(p.name for p in dest.iterdir()) == ["game.txt", "game.wasm", "saves"]
        assert (dest / "saves").is_dir()
        assert card.inspect(dest / "game.wasm")["sha256"] in (dest / "game.txt").read_text()


def test_validate():
    assert scaffold.validate(SPEC) == []
    assert scaffold.validate(dict(SPEC, title="Chess"))                  # a built-in game's id
    assert scaffold.validate(dict(SPEC, subtitle="No full stop"))
    assert scaffold.validate(dict(SPEC, needs=["flying"]))
    assert scaffold.validate(dict(SPEC, title="T" * 30))
    assert scaffold.validate(dict(SPEC, blurb="a = b"))


def test_a_name_windows_keeps_is_not_a_game():
    for title in ("Con", "aux", "Nul", "COM1", "Lpt 9"):
        got = scaffold.validate({"title": title, "subtitle": "A game.", "blurb": "A game.", "idea": "x"})
        assert any("Windows keeps" in p for p in got), (title, got)


def test_the_notice_survives_the_model():
    body = '#include "../braino.h"\nstatic int a;\n'
    with_it = scaffold.with_notice("wasm/zz/zz.c", body)
    assert "SPDX-License-Identifier: GPL-3.0-or-later" in with_it
    assert scaffold.without_notice(with_it) == body
    assert scaffold.with_notice("wasm/zz/zz.c", with_it) == with_it


def test_the_starting_game_obeys_the_source_rules():
    text = (HERE / "templates" / "game.c.tmpl").read_text(encoding="utf-8")
    assert agent.source_problems(text) == [], agent.source_problems(text)


def test_source_rules():
    bad = '#include <string.h>\n#include "../braino.h"\nBRAINO_EXPORT("init") void init(void) {}\n'
    found = agent.source_problems(bad)
    assert any("string.h" in p for p in found) and any("frame" in p for p in found)


def test_a_number_that_never_ends_is_damage():
    """At once: 200 KB of it took twelve seconds to be read as one number. (A
    file of more than 64 KB is refused by its size, before it is read.)"""
    started = time.process_time()
    for data in (b"\0asm\x01\0\0\0\x02" + b"\xff" * 60000, _module() + b"\0" + b"\xff" * 60000):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "g.wasm"
            path.write_bytes(data)
            try:
                card.inspect(path)
            except card.CardError as e:
                assert "damaged" in str(e)
            else:
                raise AssertionError("it was read")
    # Each of the two readers by itself, because the first hides the other's loss.
    for read in (lambda: card._leb(b"\xff" * 1000000, 0), lambda: wasm_depth._Reader(b"\xff" * 1000000, 0, 1000000).leb()):
        try:
            read()
        except ValueError:
            pass
        else:
            raise AssertionError("it was read")
    assert time.process_time() - started < 2


def test_a_typesetters_signs_are_made_plain():
    """A model writes them in comments; a source may hold none."""
    answer = "```c\n// Tap \u2014 it\u2019s \u201cfun\u201d\u2026\nBRAINO_EXPORT(\"frame\")\n```"
    assert walls.problems(agent.parse_source(answer))
    assert walls.problems(agent.parse_source(agent.plain_letters(answer))) == []


def test_parse_source():
    answer = ('Here it is.\n```c\n// FILE: zz.c\n#include "../braino.h"\n'
              'BRAINO_EXPORT("init") void init(void) {}\n'
              'BRAINO_EXPORT("frame") void frame(int32_t now) { (void)now; }\n```\n')
    got = agent.parse_source(answer)
    assert got and got.startswith('#include "../braino.h"') and "FILE:" not in got
    assert agent.parse_source("```c\nint x;\n```") is None


def test_data_files_go_with_the_game():
    """Named in the .wasm, in order, so approving it approves them; and a
    game that reads them says the API that has the call."""
    import hashlib
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        for n, text in ((1, b"one"), (2, b"two")):
            (d / ("data%d.bin" % n)).write_bytes(text)
        wasm = d / "game.wasm"
        plain = (ROOT / "wasm" / "stuck" / "released" / "tapsquare-5.16.0.wasm").read_bytes()
        wasm.write_bytes(plain)
        card.attach_files(wasm, card.data_files(d))
        want = b"\x0cbraino.files" + hashlib.sha256(b"one").digest() + hashlib.sha256(b"two").digest()
        assert wasm.read_bytes() == plain + b"\0" + bytes([len(want)]) + want
        assert not card.problems_in(card.inspect(wasm))
        dest = card.pack({"id": "t", "title": "T", "subtitle": "T.", "blurb": "T."}, wasm, d / "sd",
                         card.data_files(d))
        assert (dest / "data2.bin").read_bytes() == b"two" and "\napi = 1\n" in (dest / "game.txt").read_text()
        assert card.api_for({"imports": [("braino", "file_read")]}) == 2 == card.limits()["api"]
        # What the console is tried with has them too.
        was, host.card.folder, host.RUNS = (host.card.folder, host.RUNS), lambda _id: dest, d / "runs"
        try:
            tried = host._fresh("one", "t") / "apps" / "t"
        finally:
            host.card.folder, host.RUNS = was
        assert (tried / "data1.bin").read_bytes() == b"one" and (tried / "data2.bin").read_bytes() == b"two"
        # The listing beside the source follows the game, up and down.
        (d / "game.txt").write_text("# api = 7\nformat = 1\napi = 1\nid = t\n", encoding="utf-8")
        for api in (2, 1):
            card.keep_api(d / "t.c", api)
            assert (d / "game.txt").read_text() == "# api = 7\nformat = 1\napi = %d\nid = t\n" % api
        # A game compiled by hand gets the same list.
        wasm.write_bytes(plain)
        tool = [sys.executable, str(HERE / "card.py"), "files", str(d)]
        assert subprocess.run(tool, capture_output=True).returncode == 0
        assert wasm.read_bytes() == plain + b"\0" + bytes([len(want)]) + want
        # And run again after a change, the list is made anew: one list, and
        # the game before it as it was.
        first = wasm.read_bytes()
        for one, two, said in ((b"one", b"two", "No data file has changed."), (b"ONE", b"two", "data1.bin is changed."),
                               (b"ONE", None, "data2.bin is gone."), (b"ONE", b"2", "data2.bin is new.")):
            (d / "data1.bin").write_bytes(one)
            (d / "data2.bin").write_bytes(two) if two else (d / "data2.bin").unlink()
            ran = subprocess.run(tool, capture_output=True, text=True)
            assert ran.returncode == 0 and said in ran.stdout, ran
            sums = b"".join(hashlib.sha256(t).digest() for t in (one, two) if t)
            body = b"\x0cbraino.files" + sums
            assert wasm.read_bytes() == plain + b"\0" + bytes([len(body)]) + body
            assert said[0] != "N" or wasm.read_bytes() == first
        # A cut file is refused and left as it is.
        wasm.write_bytes(first[:-1])
        assert subprocess.run(tool, capture_output=True).returncode == 1 and wasm.read_bytes() == first[:-1]

        def refused(why):
            try:
                card.data_files(d)
            except card.CardError:
                return
            raise AssertionError(why)

        (d / "data1.bin").unlink()
        refused("a gap in the numbers was taken")
        for n in range(1, 9):
            (d / ("data%d.bin" % n)).write_bytes(bytes(128 * 1024))
        assert len(card.data_files(d)) == 8          # eight, and 1 MB to the byte
        (d / "data8.bin").write_bytes(bytes(128 * 1024 + 1))
        refused("a byte over 1 MB was taken")
        (d / "data8.bin").write_bytes(b"8")
        (d / "data9.bin").write_bytes(b"9")
        refused("nine files were taken")


def test_the_brief_names_only_real_calls():
    brief = (HERE / "brief.md").read_text(encoding="utf-8")
    header = (ROOT / "wasm" / "braino.h").read_text(encoding="utf-8")
    for call in set(re.findall(r"\bbraino_[a-z_0-9]+", brief)):
        assert re.search(r"\b%s\b" % call, header), "%s is not in wasm/braino.h" % call
    for cue in set(re.findall(r"\bBRAINO_[A-Z_]+\b", brief)) - {"BRAINO_EXPORT"}:
        assert cue in header, "%s is not in wasm/braino.h" % cue



def test_a_call_no_console_can_read_is_refused():
    """The table's number of call_indirect in five bytes, as a newer clang
    writes it: wasm3 says "LEB encoded value overflow" and plays nothing."""
    def section(kind, body):
        return bytes([kind, len(body)]) + body

    def module(table):
        code = b"\x00\x41\x00\x11\x00" + table + b"\x0b"
        return b"\0asm\1\0\0\0" + section(1, b"\1\x60\0\0") + section(3, b"\2\0\0") + section(4, b"\1\x70\0\1") \
            + section(7, b"\1\5frame\0\0") + section(9, b"\1\0\x41\0\x0b\1\1") \
            + section(10, b"\2" + bytes([len(code)]) + code + b"\2\0\x0b")
    assert wasm_depth.problem(module(b"\0")) is None
    assert "No console can read this file" in wasm_depth.problem(module(b"\x80\x80\x80\x80\0"))


if __name__ == "__main__":
    for name, fn in sorted(globals().items()):
        if name.startswith("test_"):
            fn()
            print("ok", name)
