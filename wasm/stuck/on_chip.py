# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Games that go too deep or need too much memory, on the real chip's code: env:qemu_cards in
Espressif's QEMU, no board needed.

    pio run -e qemu_cards
    python3 wasm/stuck/on_chip.py --build .pio/build/qemu_cards [--dir ~/esp-qemu] [<game.wasm> ...]

wasm/stuck/check.py opens the same games on a PC, where wasm3's calls are
jumps and a long function is no deeper than a short one. On an ESP32 every
instruction keeps stack until its function returns (src/wasm/WasmDepth.h),
and running past the end of it restarted the console. QEMU runs the
firmware's own ESP32 code, window overflows and all, so it shows both.

The games go over the serial console (`wasm-put`), each is run by the
administrator with the stack a small board gives, and:

  * each of make.DEEP and make.DEEP_ON_A_BOARD is ended with "went too deep",
    the console goes home, still answers, and has not restarted;
  * a game too big for what is free is not started, whichever place is the one
    that can tell: before wasm3 is given it, with the memory it asks for, or
    as its code is made ready, in many functions or in one. The console says
    it is too big, goes home, and has all its memory back;
  * the longest function that tools/wasm_depth.py lets a game have, each .wasm
    in released/ -- the games of past releases, which are on people's cards --
    the duel and the keeper beside this folder, and each .wasm named on the
    command line plays for a while and is not ended, and the stack it really
    used is no more than tools/wasm_depth.py says with what a host function
    may add, which is printed beside it. The memory it takes is no more than
    tools/wasm_budget.py says, and what the console worked out is the same.

  * a game reads a piece of its own data file, and is not started once that
    file is another;
  * one game opened and closed fifty times leaves the memory it found.

QEMU's time is not a board's, so nothing here is about speed.
"""

import argparse
import glob
import importlib.util
import os
import re
import shutil
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [HERE, os.path.join(ROOT, "tools")]
import esp32_qemu as emu   # noqa: E402  (path set just above)
import make                # noqa: E402
import wasm_budget         # noqa: E402
import wasm_depth          # noqa: E402

CHUNK = 48                 # bytes a `wasm-put`: the console's line is 128 characters
SILENT_S = 15              # a reply takes a tenth of a second, on a busy computer seconds; past 12 the console restarts
NUDGE_S = 2                # after this long an empty line goes, for a line whose end is stuck
AWAKE_S = 120              # a file that takes longer to send: the console goes idle after five minutes
SENDS = 3                  # how often one piece is sent at the most
MOST_LOST = 12             # pieces with no reply in one run of some 2,000, before it fails: a few are luck
PLAY_S = 25                # how long a game that must live is left to play
STACK_KB = (wasm_depth.GAME_DEPTH + wasm_depth.KEEP_BACK) // 1024
HELD = []                  # pieces an empty line brought
MARGIN = 6 * 1024          # how far each game too big is from doing what another is for
BLOCKS = 1000              # deepblocks as big as a board has the memory for

OK_OR_ERR = re.compile(r"^(ok|err)\b")
RAN = re.compile(r"native stack: deepest use (\d+) of (\d+) B")
TOOK = re.compile(r"app uses (\d+) to __heap_base.* runtime_heap=(\d+) B of (\d+) free, (\d+) worked out, "
                  r"largest_block (\d+) ->")
HEAP = re.compile(r"heap after \w[\w ]*: free=(\d+) usable=(\d+)")
TIMES, SETTLED = 50, 10    # openings of one game, and after how many its memory has settled
KEPT = 256                 # bytes: a lost opening is more, and there are forty
FREED = re.compile(r"heap after unload: free=(\d+) .*largest=(\d+)")
UNLOADED = re.compile(r"heap after unload: free=(\d+)")


def command(run, line):
    return emu.ask(run, line, OK_OR_ERR, "ok or err")


def must(run, line):
    said = command(run, line)
    if not said.startswith("ok"):
        emu.fail("`%s` was answered %r" % (line, said))
    return said


def answer(run, seconds):
    """The console's next reply, or None if it says none in that time."""
    until = time.time() + seconds
    bad = run.judge or emu.TROUBLE
    while time.time() < until:
        line = run.next_line(until)
        if line is None:
            emu.fail("QEMU stopped while a game was being sent")
        if line and bad.search(line):
            emu.trouble(run, line, "%r while a game was being sent" % line)
        if line and OK_OR_ERR.search(line):
            return line
    return None


def put(run, name, at, piece, lost):
    """One piece of a game's file, sent until the console has it.

    Only this command may be said twice: the console adds a piece only where
    the file ends (WasmFiles::writeChunk), and begins the file again at 0, so
    the same piece again changes nothing. A piece that arrived damaged is no
    line lost, and fails at once: the reply says the name and how far the
    piece reached. Each silence is added to `lost`, and too many of them are
    a fault on the port, not bad luck.

    The end of a line can stay behind in the emulator's port while the console
    has nothing to do: 13 pieces of 80 once, each answered at once when an
    empty line followed, however long it had waited. So one follows soon. An
    empty line does nothing by itself, and a piece it brings was not lost.

    A console that was only slow answers every copy it was sent. The answers
    still to come are taken here, or the next command would get one as its own."""
    line = "wasm-put %s %d %s" % (name, at, piece.hex())
    wanted = 'ok put="%s" size="%d"' % (name, at + len(piece))
    refused = "err put could not write at %d " % at
    for sent in range(1, SENDS + 1):
        run.type(line)
        said = answer(run, NUDGE_S)
        if said is None:
            run.type("")            # ends the line if only its newline is missing
            said = answer(run, SILENT_S - NUDGE_S)
            if said is not None:
                HELD.append((name, at))
        if said is None:
            lost.append((name, at))
            emu.say("LOST: no reply to %s at %d within %d s, %d so far; the piece goes again"
                    % (name, at, SILENT_S, len(lost)))
            if len(lost) > MOST_LOST:
                emu.fail("%d pieces had no reply: more than bad luck on the serial port" % len(lost))
            continue
        # Refused, it had arrived, and its reply was lost or late.
        if said == wanted or (sent > 1 and said.startswith(refused)):
            for _ in range(sent - 1):
                said = answer(run, 2 * SILENT_S)
                if said is None:
                    break
                if said != wanted and not said.startswith(refused):
                    emu.fail("`wasm-put %s %d`, sent %d times, was also answered %r" % (name, at, sent, said))
            return
        emu.fail("`wasm-put %s %d` was answered %r, not %r" % (name, at, said, wanted))
    emu.no_answer("no reply to `wasm-put %s %d`, sent %d times" % (name, at, SENDS))


def send(run, name, data, lost):
    """A game's file, whole. On a computer so busy that it takes minutes, the
    console is kept from going idle, which ends the administrator's session
    and so hides the game: a game that is not there is asked for. That counts
    as a press and opens nothing."""
    pressed = time.time()
    for at in range(0, len(data), CHUNK):
        if time.time() - pressed > AWAKE_S:
            must(run, "unlock 0000")
            said = command(run, "wasm none")
            if not said.startswith("err failed none"):
                emu.fail("the console could not be kept awake: `wasm none` was answered %r" % said)
            pressed = time.time()
        if at % (CHUNK * 100) == 0:
            must(run, "unlock 0000")          # it lasts two minutes
        put(run, name, at, data[at:at + CHUNK], lost)


def longest():
    """The longest line of instructions that is said to fit: were one of them
    counted for less than it keeps, the console would end it."""
    steps = 1
    while wasm_depth.measure(make.long_line(steps + 1))["bytes"] <= wasm_depth.GAME_DEPTH:
        steps += 1
    return make.long_line(steps)


def heard(run, since, text):
    return any(text in line for line in run.seen[since:])


def too_deep(run, name):
    """The game is ended for its depth, and the console is still there."""
    must(run, "unlock 0000")
    since = len(run.seen)
    run.type("wasm %s %d" % (name, STACK_KB))
    emu.wait_for(run, re.compile(r"'%s' went too deep: ended, going home" % name), 60, "%s being ended" % name)
    must(run, "get theme")
    used = [RAN.search(line) for line in run.seen[since:] if RAN.search(line)]
    emu.say("PASS: %s was ended for its depth (%s bytes of %s used) and the console carries on"
            % ((name,) + (used[-1].groups() if used else ("?", "?"))))


def early(data):
    """What a game takes before it has its memory: the file and wasm3's own,
    and wasm3's list of its functions, which has to be one block."""
    p = wasm_budget.parts(data)
    return len(data) + wasm_budget.N["RUNTIME"] + p["functions"] * wasm_budget.N["LEAST_FUNCTION"]


def too_big_games(free, largest):
    """A game for each place that can say one is too big, sized by what is free
    here and by the largest block of it: {name: (file, what the log must say,
    and what it must not)}. The first two cannot fit whatever happens; the
    other two only turn out not to, once wasm3 is making their code ready.

    What is free may lie in two pieces, and which one a thing goes in is the
    allocator's to say. So whatever a game needs before the place it is for has
    MARGIN to spare in the piece it may have to go in, and what refuses it is
    over by as much: this fits itself to the console as it is, and
    tools/check_on_chip_send.py tries it on many."""
    def least(data, memory):
        return wasm_budget.at_least(wasm_budget.parts(data), memory) + len(data)

    def runs_out(most):          # 2.4 bytes for one of the file's is the least measured
        return lambda data: least(data, most) + wasm_budget.parts(data)["code"] * 14 // 10

    def smallest(build, step, taken, room, sum_with, most):
        """The shortest file that takes more than there is: as many empty
        functions as `room` has space for, and then code. Its sum with
        `sum_with` of memory still says that it may fit."""
        for code in range(step, 100 * step, step):
            plain = build(code, 0, most)
            empty = min(room - early(plain), free - least(plain, sum_with)) - MARGIN
            empty //= 80         # 64 of its list, and what it is in the file, twice
            if empty < 0:
                break
            data = build(code, empty, most)
            if len(data) > wasm_budget.N["FILE_MAX"]:
                break
            if taken(data) > free + MARGIN:
                return data
        return None

    # A game's memory is one block too: all there is to give, or what fits, or
    # less where the other things then have room and with more they have none.
    header, whole = wasm_budget.N["MEMORY"], wasm_budget.N["MEMORY_MAX"]
    for most in range(min(whole, (largest - MARGIN - header) // 1024 * 1024), 8 * 1024, -4 * 1024):
        block = most + header
        beside = max(free - largest, largest - block)    # the rest: in the other piece, or the same
        memory = smallest(make.long_line, 200, lambda d: least(d, most), largest, 0, most)
        bodies = smallest(make.bodies, 5, runs_out(most), beside, most, most)
        line = smallest(make.long_line, 100, runs_out(most), beside, most, most)
        if memory and bodies and line:
            break
    else:
        emu.fail("no games for this trial with %d bytes free, %d of them in one block" % (free, largest))
    many = MARGIN
    while least(make.many(many // 64), 0) <= free + MARGIN:
        many += MARGIN // 2
    return {
        "bigcode": (make.many(many // 64), ["budget: needs"], ["heap after runtime"]),
        "bigmemory": (memory, ["budget: needs", "heap after runtime"], ["heap after load"]),
        "bigbodies": (bodies, ["heap after load", ("budget: leaves", "compile: memory allocation failed")],
                      ["budget: needs"]),
        "bigline": (line, ["heap after load", "compile: memory allocation failed when acquiring"], ["budget: "]),
    }


def too_big(run, name, says, never):
    """The game is not started for its size, by the look that is there for it,
    and nothing of it is left."""
    must(run, "unlock 0000")
    since = len(run.seen)
    run.type("wasm %s %d" % (name, STACK_KB))
    emu.wait_for(run, re.compile(r"'%s' is too big: ended, going home" % name), 60, "%s being refused" % name)
    must(run, "get theme")
    for text in says:
        # Two answers are one place: the last bytes may lie in two pieces.
        either = text if isinstance(text, tuple) else (text,)
        if not any(heard(run, since, one) for one in either):
            emu.fail("%s was not refused where it should be: the log does not say %r" % (name, text))
    for text in never:
        if heard(run, since, text):
            emu.fail("%s was not refused where it should be: the log says %r" % (name, text))
    left = [int(UNLOADED.search(line).group(1)) for line in run.seen if UNLOADED.search(line)]
    if len(left) < 2 or left[-1] < left[-2] - 256:
        emu.fail("%s: %s bytes free after it, not what there was before" % (name, left[-2:]))
    emu.say("PASS: %s was not started, being too big, and the console carries on" % name)


def plays(run, name, data):
    """The game is not ended, and its depth is what was worked out."""
    must(run, "unlock 0000")
    since = len(run.seen)
    said = command(run, "wasm %s %d" % (name, STACK_KB))
    if not said.startswith("ok running"):
        emu.fail("%s did not start: %r" % (name, said))
    until = time.time() + PLAY_S
    while time.time() < until:
        if run.next_line(until) is None:
            emu.fail("QEMU stopped while %s was playing" % name)
    if heard(run, since, "going home"):
        emu.fail("%s was ended; it must play" % name)
    must(run, "unlock 0000")
    must(run, "wasm stop")
    used = [RAN.search(line) for line in run.seen[since:] if RAN.search(line)]
    if not used:
        emu.fail("%s: the console did not say how much stack it used" % name)
    deepest, had = (int(n) for n in used[-1].groups())
    thought = wasm_depth.measure(data)["bytes"]
    emu.say("%s: %d bytes of %d used; tools/wasm_depth.py says %d, before what a host function adds"
            % (name, deepest, had, thought))
    if deepest > thought + wasm_depth.HOST_ROOM:
        emu.fail("%s used %d bytes, more than worked out: tools/wasm_depth.py counts too low" % (name, deepest))
    took = [TOOK.search(line) for line in run.seen[since:] if TOOK.search(line)]
    if not took:
        emu.fail("%s: the console did not say how much memory it took" % name)
    says, held, free, worked, largest = (int(n) for n in took[-1].groups())
    p = wasm_budget.parts(data)
    least = wasm_budget.at_least(p, wasm_budget.memory_for(says))
    if held < least:
        emu.fail("%s took %d bytes and the console would refuse it by %d: a game that fits is refused"
                 % (name, held, least))
    needs = wasm_budget.measure(data, says)["needs"]
    emu.say("%s: %d bytes of memory of %d free; tools/wasm_budget.py says %d" % (name, held, free, needs))
    if worked != needs:
        emu.fail("%s: the console worked out %d bytes and tools/wasm_budget.py %d" % (name, worked, needs))
    if held > needs:
        emu.fail("%s took %d bytes, more than worked out: src/wasm/WasmBudget.h counts too low" % (name, held))
    return free, largest


def reads(run, lost):
    """A game reads a piece of its own data file, and does not start once that
    file is another: the board's own file code, on the data partition. The
    card slot is not there in QEMU."""
    spec = importlib.util.spec_from_file_location("sandbox_make", os.path.join(ROOT, "wasm", "sandbox", "make.py"))
    sandbox = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(sandbox)
    data = sandbox.told_file()
    send(run, "teller", sandbox.teller(data), lost)
    send(run, "tellerdata1", data, lost)
    must(run, "unlock 0000")
    since = len(run.seen)
    said = command(run, "wasm teller %d" % STACK_KB)      # its reply comes after what the game logs
    if not said.startswith("ok running") or not heard(run, since, "app: " + sandbox.TOLD.decode()):
        emu.fail("the game did not read its piece: %r" % said)
    if not heard(run, since, "1 data file(s), %d B" % len(data)):
        emu.fail("the console did not say that it checked the game's file")
    must(run, "wasm stop")
    send(run, "tellerdata1", data[:-1] + b"!", lost)
    must(run, "unlock 0000")
    since = len(run.seen)
    said = command(run, "wasm teller %d" % STACK_KB)
    if not said.startswith("err failed") or not heard(run, since, "is not the one it came with"):
        emu.fail("a changed file was not refused: %r" % said)
    must(run, "get theme")
    emu.say("PASS: a game read a piece of its own file, and did not start with that file changed")


def fifty(run, name):
    """The same game opened and closed fifty times leaves the memory it found:
    as much, and in as large a piece. The console restarts nowhere on the way
    (emu.TROUBLE), and answers after it."""
    freed = []
    for n in range(1, TIMES + 1):
        must(run, "unlock 0000")
        since = len(run.seen)
        said = command(run, "wasm %s %d" % (name, STACK_KB))
        if not said.startswith("ok running"):
            emu.fail("%s did not open the %d. time: %r" % (name, n, said))
        must(run, "wasm stop")
        got = [FREED.search(line) for line in run.seen[since:] if FREED.search(line)]
        if not got:
            emu.fail("%s: the console did not say what it had free after the %d. time" % (name, n))
        freed.append(tuple(int(v) for v in got[-1].groups()))
    free, largest = (a - b for a, b in zip(freed[SETTLED - 1], freed[-1]))
    emu.say("%s opened %d times: free %d B then %d, largest piece %d then %d"
            % (name, TIMES, freed[SETTLED - 1][0], freed[-1][0], freed[SETTLED - 1][1], freed[-1][1]))
    if free > KEPT:
        emu.fail("%s: %d bytes are gone after %d openings" % (name, free, TIMES - SETTLED))
    if largest > KEPT:
        emu.fail("%s: the largest piece is %d bytes smaller after %d openings" % (name, largest, TIMES - SETTLED))
    must(run, "get theme")


def usable(run):
    """What ESP.getFreeHeap() counts and no game can use is no more than the
    budget takes off the figures measured on boards."""
    idle = [int(m.group(1)) - int(m.group(2)) for m in (HEAP.search(line) for line in run.seen) if m]
    emu.say("%s bytes of what getFreeHeap() counts are no use to a game; WasmBudget.h takes off %d"
            % (max(idle) if idle else "?", wasm_budget.N["NOT_USABLE"]))
    if not idle or max(idle) > wasm_budget.N["NOT_USABLE"]:
        emu.fail("src/wasm/WasmBudget.h's NOT_USABLE is too small, and START_FREE too much")


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--build", required=True, help="a `pio run -e qemu_cards` build directory")
    ap.add_argument("--dir", default=os.path.expanduser("~/esp-qemu"), help="where the emulator is kept")
    ap.add_argument("games", nargs="*", help="games that must live, as .wasm files")
    args = ap.parse_args()
    binary = emu.qemu_path(os.path.abspath(args.dir))
    if not os.path.isfile(binary):
        emu.die("no emulator at %s -- run tools/esp32_qemu.py fetch first" % binary)
    work = tempfile.mkdtemp(prefix="on-chip-")
    run = None
    try:
        image = emu.merged_from_build(args.build, os.path.join(work, "merged.bin"))
        run = emu.Qemu(binary, image, work)
        emu.wait_for(run, re.compile(r"^\[boot\] build="), emu.CONSOLE_BOOT_SECONDS, "Braino's boot banner")
        time.sleep(5)
        must(run, "unlock 0000")
        # A new console is left in its first-time setup: that session is the
        # administrator's, and Guest, who has the console after it, is given
        # no game from a card.
        lost = []
        deep = {name: make.GAMES[name][1] for name in sorted(make.DEEP | make.DEEP_ON_A_BOARD)}
        deep["deepblocks"] = make.nested(BLOCKS)
        for name, data in deep.items():
            send(run, name, data, lost)
            too_deep(run, name)
        data = longest()
        send(run, "longest", data, lost)
        big = too_big_games(*plays(run, "longest", data))
        for name, (data, says, never) in big.items():
            send(run, name, data, lost)
            too_big(run, name, says, never)
        games = sorted(glob.glob(os.path.join(HERE, "released", "*.wasm")))
        games += [os.path.join(ROOT, "wasm", n, n + ".wasm") for n in ("duel", "keeper")] + args.games
        for path in games:
            name = re.sub(r"[^a-z0-9]", "", os.path.splitext(os.path.basename(path))[0])
            with open(path, "rb") as f:
                data = f.read()
            send(run, name, data, lost)
            plays(run, name, data)
        reads(run, lost)
        fifty(run, "keeper")
        usable(run)
        emu.say("PASS: %d games ended for their depth, %d not started for their size, %d played; "
                "%d pieces were sent again, %d needed an empty line"
                % (len(deep), len(big), len(games) + 1, len(lost), len(HELD)))
        return 0
    except emu.Failed as why:
        emu.say("FAIL: %s" % why)
        return 1
    finally:
        if run is not None:
            run.stop()
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
