#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Run a WebAssembly app on a board built with the spike, and keep its log.

    python tools/wasm_bench.py --port COM6 wasm/stress/stress.wasm
    python tools/wasm_bench.py --port COM6 --no-send --seconds 120 stress

Over the serial console (env:wasmspike or env:wasmspike_e32r40t):

  1. unless --no-send, writes the .wasm into the board's apps folder with
     `wasm-put` -- the data partition on a board with no SD card, the card's
     /apps on one with a card -- and checks the size it reports;
  2. `wasm clear <name>`, then `wasm <name>`, and records every line the board
     prints for --seconds (the [wasm] lines are the live measurements);
  3. `wasm log <name>`, the same figures as the board kept them;
  4. sends `lock`, and writes both to --out, with this board's device id and
     any console's on-air tag masked: docs/wasm-spike/ is a published folder,
     and tools/check_identifiers.py refuses a log there that still has one.

An app the console would not run is asked for its log all the same, and what
there is is written before the tool ends with what the console answered: a
load that fails says why in that log.

However it ends -- a step refused, a board that does not answer, Ctrl+C --
`lock` is the last thing it sends and the port is closed, so the console is
never left unlocked behind it.

Everything but the bare `wasm` list needs the admin PIN, as every change
from the console does: the tool asks for it once (or reads it from the
BRAINO_ADMIN_PIN environment variable, so a script need not type it), never
takes it as an argument, never prints it, and sends `unlock` again before
each step, because the console forgets an unlock two minutes after its last
command and a run can be longer than that. `wasm <name>` opens the game for
whoever is playing, so the console refuses it unless the administrator is
the player using the console or the game has been given to that player --
pick the administrator on the board first. Going to sleep, or to the screen
saver, ends the administrator's session and leaves the board to Guest: it then
answers `err hidden` and nothing lights, whether its lock screen is switched
on or off, so wake it and pick the administrator again. `err lockscreen` is
only for a player who was given the game: hold the button on the lock screen,
then run the tool again.

The port is opened with DTR and RTS held low, so the board is never reset:
the 4-inch board can land in a ROM boot loop after a reset (CLAUDE.md, the
E32R40T). Nothing here reads or prints a MAC, and nothing is sent anywhere
but the cable.
"""

import argparse
import getpass
import os
import sys
import time

import serial

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from check_identifiers import mask_log  # noqa: E402  (path set just above)

CHUNK = 48   # bytes per `wasm-put`: the console's line is 128 characters


def open_port(port):
    s = serial.Serial()
    s.port = port
    s.baudrate = 115200
    s.timeout = 0.1
    s.dtr = False
    s.rts = False
    s.open()
    time.sleep(0.3)
    s.reset_input_buffer()
    return s


def command(s, line, wait=3.0, echo=False):
    """Sends one console line; returns its `ok`/`err` reply and every line
    before it."""
    s.write((line + "\n").encode())
    seen = []
    buf = b""
    end = time.time() + wait
    while time.time() < end:
        buf += s.read(256)
        while b"\n" in buf:
            raw, buf = buf.split(b"\n", 1)
            text = raw.decode("utf-8", "replace").rstrip("\r")
            if echo:
                print(text)
            seen.append(text)
            if text.startswith("ok") or text.startswith("err"):
                return text, seen
    return None, seen


def admin_pin():
    """The admin PIN, from BRAINO_ADMIN_PIN or asked for without echo."""
    pin = os.environ.get("BRAINO_ADMIN_PIN") or getpass.getpass("admin PIN: ")
    if len(pin) != 4 or not pin.isdigit():
        sys.exit("the admin PIN is four digits")
    return pin


def unlock(s, pin):
    """Sends `unlock`; exits on a refusal, since nothing after it would be
    accepted and three wrong PINs lock the console out."""
    reply, _ = command(s, "unlock " + pin)
    if not reply or not reply.startswith("ok"):
        sys.exit("unlock refused: %s" % (reply or "no reply"))


def leave(s):
    """The way out of every run: the console locked again, the port let go."""
    try:
        command(s, "lock")
    finally:
        s.close()


def send(s, name, data, pin):
    unlock(s, pin)
    for at in range(0, len(data), CHUNK):
        part = data[at:at + CHUNK]
        reply, _ = command(s, "wasm-put %s %d %s" % (name, at, part.hex()))
        if not reply or not reply.startswith("ok"):
            sys.exit("put failed at %d: %s" % (at, reply))
        if at // CHUNK % 20 == 0:
            print("  sent %d of %d bytes" % (at + len(part), len(data)))
    reply, _ = command(s, "wasm")
    print("  " + (reply or "no reply to `wasm`"))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("app", help="a .wasm file, or with --no-send the app's name")
    ap.add_argument("--port", required=True)
    ap.add_argument("--seconds", type=float, default=100.0)
    ap.add_argument("--no-send", action="store_true")
    ap.add_argument("--settle", type=float, default=0.0,
                    help="seconds to wait first: opening the port can restart a board, "
                         "and a run started while Wi-Fi joins measures the join")
    ap.add_argument("--stack", type=int, default=0,
                    help="native stack for the interpreter, in KB (4-16; default the console's own choice)")
    ap.add_argument("--out", help="where to write the log (default: beside the app)")
    args = ap.parse_args()

    name = os.path.splitext(os.path.basename(args.app))[0]
    out = args.out or os.path.splitext(args.app)[0] + "-%s.log" % time.strftime("%Y%m%d-%H%M")
    s = open_port(args.port)
    try:
        identify, live, logged, refused = bench(s, args, name)
    finally:
        leave(s)

    kept = [l[4:] for l in logged if l.startswith("log ")]
    lines = ["# " + identify, "# " + time.strftime("%Y-%m-%d %H:%M"), "", "## live serial"] \
        + live + ["", "## %s.log as the board kept it" % name] + kept
    with open(out, "w", encoding="utf-8") as f:
        f.write(mask_log("\n".join(lines)) + "\n")
    print("wrote " + out)
    if refused:
        sys.exit("the console did not run %s: %s" % (name, refused))


def bench(s, args, name):
    """One run on the open port: what the board said of itself, what it
    printed while the app ran, the log it kept, and the `err` it answered if
    it did not run the app."""
    reply, _ = command(s, "identify")
    print(reply or "the board did not answer `identify`")
    if not reply or not reply.startswith("ok"):
        sys.exit(1)
    identify = reply
    pin = admin_pin()

    live = []
    if args.settle > 0:
        print("letting the console settle for %.0f s" % args.settle)
        end = time.time() + args.settle
        buf = b""
        while time.time() < end:
            buf += s.read(512)
            while b"\n" in buf:
                raw, buf = buf.split(b"\n", 1)
                text = raw.decode("utf-8", "replace").rstrip("\r")
                if text.startswith("[wdt] up=") or text.startswith("[heap]") \
                        or text.startswith("[wasm]"):
                    print(text)
                    live.append(text)

    if not args.no_send:
        with open(args.app, "rb") as f:
            data = f.read()
        print("sending %s (%d bytes)" % (args.app, len(data)))
        send(s, name, data, pin)

    unlock(s, pin)
    command(s, "wasm clear %s" % name)
    print("running %s for %.0f s" % (name, args.seconds))
    s.write(("wasm %s%s\n" % (name, " %d" % args.stack if args.stack else "")).encode())
    buf = b""
    refused = None
    end = time.time() + args.seconds
    while time.time() < end and not refused:
        buf += s.read(512)
        while b"\n" in buf:
            raw, buf = buf.split(b"\n", 1)
            text = raw.decode("utf-8", "replace").rstrip("\r")
            if text.startswith("[wasm]") or text.startswith("ok") or text.startswith("err") \
                    or text.startswith("[heap]") or text.startswith("[wdt]"):
                print(text)
                live.append(text)
            if text.startswith("err"):
                refused = text
                break

    # Home: leaving the screen runs end(), which logs the unload and the heap.
    # The run may have outlasted the unlock, so it is sent again first. Not
    # after a refusal that opened nothing (`err hidden`: the player using the
    # console is not the administrator and was not given the game; `err
    # lockscreen`: the lock screen is up): what is on the screen then is
    # theirs. `err failed` leaves the app's own error there.
    unlock(s, pin)
    if not refused or refused.startswith("err failed"):
        _, tail = command(s, "wasm stop", wait=3.0)
        live += [t for t in tail if t.startswith("[wasm]")]
    _, logged = command(s, "wasm log %s" % name, wait=8.0)
    return identify, live, logged, refused


if __name__ == "__main__":
    main()
