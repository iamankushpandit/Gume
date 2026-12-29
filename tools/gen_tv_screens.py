#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Pictures of what the Linux host draws and serves, which gen_screens.py cannot draw.

gen_screens.py draws the firmware's screens from their own geometry. The group
games, the join card and the phones' page are not the firmware's: the Linux
host draws the first two over the firmware's frame at the television's own
size (host/src/HostParty*.cpp, PhoneJoinCard.h) and serves the third to the
phones (host/src/HostPhonePage.h). So they are taken from the PC build itself,
playing with phones that are this script, and kept apart from the mock-ups:

    docs/screens/tv/<name>.png      the television, 1280x720
    docs/screens/phone/<name>.png   the page, on a 390x844 phone at 2x

Three commands, because the page needs a browser and the console needs Linux.
The build is a test build (-DBRAINO_TEST_HOOKS=ON), as tools/walk_test.py's
is: no other build takes the pairing code the phone types.

    python3 tools/gen_tv_screens.py tv build/host/braino
        Linux or WSL, after building host/. Starts the program at 1280x720,
        goes through the first-time setup and plays every group game with
        four phones. It runs in a network namespace of its own whose one
        interface has the address 192.168.1.20, so the join card shows a
        placeholder rather than the address of the machine it ran on.
        --all keeps every picture it took, under --out, to choose from.

        Then it starts the program again on the same data, as a television
        console with no Wi-Fi network saved, whose own network for phones is
        a stand-in script that makes none, and takes the join card that
        console shows (join-own): the network's name, its password and one
        code that joins it. The name and password are drawn afresh each run.

    python3 tools/gen_tv_screens.py serve build/host/braino --port 8123
        Linux or WSL: the program past its setup, serving phones on that
        port, until stopped. For the next command.

    python tools/gen_tv_screens.py phone http://127.0.0.1:8123
        Any machine with Chrome, Chromium or Edge (--browser to name one),
        against a console serving phones -- from Windows, WSL's port is
        reached on 127.0.0.1. The browser is one phone and leads; three more
        are this script.

The players are Fox, Owl, Bee and Elk. The questions are the same from one
run to the next: the console is started with BRAINO_SEED (walk_test's
Console), and the group games draw from it (host/src/HostSeed.h), so a
retake asks what the last take asked. Draw and guess is still taken while
the word is hidden, because the drawing here is always a clock. A round
whose question, answers, points or "times as much" hold the number 13 is
played and not taken (says_13()), and a game whose scores hold it is played
again. Look at every picture
this writes: the README shows them, and a picture of a screen as it no
longer is, is a worse lie than none. Only the standard library is used.
"""

from __future__ import annotations

import argparse
import base64
import importlib.util
import json
import math
import os
import re
import shutil
import signal
import socket
import struct
import subprocess
import sys
import tempfile
import time
import urllib.request
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs" / "screens"
PLAYERS = ("Fox", "Owl", "Bee", "Elk")
PLACEHOLDER = "192.168.1.20"
PANEL = "1280x720"
PHONE = (390, 844, 2)            # CSS width, height and pixel ratio

# What each picture is of: (the name the walk gives the moment, its file).
# The moment is a game's id and its phase, as the phones are told them.
TV_SHOTS = (
    ("start", "start"),
    ("join", "join"),
    ("join-own", "join-own"),
    ("list", "games"),
    ("map-reveal", "pin-drop"),
    ("draw-draw", "draw"),
    ("bluff-reveal", "bluff"),
    ("spell-spell", "spell"),
    ("race-reveal", "race"),
    ("more-reveal", "more"),
    ("names-reveal", "names"),
    ("quiz-reveal", "quiz"),
    ("draw-scores", "scores"),
)
PHONE_SHOTS = ("pair", "remote", "games", "race")

# Where a picture's players differ from the walk's (tools/walk_test.py), which
# plays to prove every game ends and not to be looked at: fakes a reader would
# write, votes that fool somebody, pins far enough apart to be read, and a
# drawing rather than a stroke.
FAKES = ("stampede", "rumble", "thunder", "crowd")
PINS = ((12, 50), (-60, -12), (100, 38), (22, 2))


def doodle(pen: int = 0) -> list[str]:
    """A clock: a ring and two hands, as strokes on the 0..1000 pad. The ring
    goes in pieces that carry on its stroke (a first number of 0), because
    walk_test's phone sends only frames under 126 bytes."""
    ring = [f"{500 + round(330 * math.sin(a * math.pi / 12))} {500 - round(330 * math.cos(a * math.pi / 12))}"
            for a in range(25)]
    pieces = [f"g d {1 if k == 0 else 0} {pen} " + " ".join(ring[k:k + 7]) for k in range(0, len(ring), 7)]
    return pieces + [f"g d 1 {pen} 500 500 500 280", f"g d 1 {pen} 500 500 660 590"]


def move(game: str, told: dict, phones: list, n: int) -> str | list[str] | None:
    phase = told.get("phase")
    if game == "bluff" and phase == "write" and not told.get("done"):
        return f"g fake {FAKES[n % len(FAKES)]}"
    if game == "bluff" and phase == "vote" and not told.get("done"):
        others = [i for i, a in enumerate(told.get("answers", [])) if not int(a[1])]
        return f"g vote {others[(2 * n) % len(others)]}" if others else None
    if game == "map" and phase == "aim" and not told.get("placed"):
        lon, lat = PINS[n % len(PINS)]
        return f"g pin {lon} {lat}"
    if game == "draw" and phase == "draw":
        return doodle()
    return wt.Walk.party_move(game, told, phones, n)

_spec = importlib.util.spec_from_file_location("walk_test", ROOT / "tools" / "walk_test.py")
wt = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(wt)


# --------------------------------------------------------------- pictures
def bmp_to_png(src: Path, dst: Path):
    """SDL_SaveBMP's file (24 or 32 bits, any masks) as a PNG, by hand."""
    data = src.read_bytes()
    offset, = struct.unpack_from("<I", data, 10)
    head, w, h, _, bits, comp = struct.unpack_from("<IiiHHI", data, 14)
    masks = (0xFF0000, 0x00FF00, 0x0000FF)
    if comp == 3 or head >= 52:
        masks = struct.unpack_from("<III", data, 54 if head >= 52 else 14 + head)
    step = bits // 8
    stride = (w * step + 3) & ~3
    shifts = [(m & -m).bit_length() - 1 for m in masks]
    rows = []
    for y in range(abs(h)):
        line = y if h < 0 else abs(h) - 1 - y
        at = offset + line * stride
        row = bytearray(b"\0")
        for x in range(w):
            px = int.from_bytes(data[at + x * step:at + x * step + step], "little")
            row += bytes(((px & m) >> s) & 0xFF for m, s in zip(masks, shifts))
        rows.append(bytes(row))
    write_png(dst, w, abs(h), b"".join(rows))


def write_png(dst: Path, w: int, h: int, raw: bytes):
    def chunk(kind: bytes, body: bytes) -> bytes:
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                    + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


# ------------------------------------------------------------ the phones
def seat(port: int, name: str) -> "wt.Remote":
    """A phone that has joined with a name, one at a time: the first leads."""
    phone = wt.Remote(port)
    phone.sync()
    want = phone.answers + 1
    phone.send(f"name {name}")
    if not wt.until(lambda: phone.answers >= want):
        raise RuntimeError(f"{name} was never seated")
    return phone


def says_13(phones: list) -> bool:
    """The number no picture may show is in what this round puts on the
    television: the phones are told the question, its answers and the
    points, and Which is more?'s foot is worked out from its two figures.
    Such a round is played but not taken; the next one is."""
    def told(stage):       # but not the clock's milliseconds, which nobody is shown
        return {k: v for k, v in stage.items() if k not in ("left", "len")}
    return any("13" in json.dumps(told(p.stage), ensure_ascii=False) or "13" in times_as_much(p.stage) for p in phones)


def times_as_much(told: dict) -> str:
    """The number at the foot of Which is more?, which no phone is told
    (paint() in host/src/HostPartyMore.cpp); "" where there is none."""
    scale = {"thousand": 1e3, "million": 1e6, "billion": 1e9, "g": 1e-3, "tonne": 1e3, "tonnes": 1e3}
    figures = []
    for amount in told.get("amounts") or []:
        number, unit = amount.split()[:2]
        figures.append(float(number.replace(",", "")) * scale.get(unit, 1))
    if len(figures) != 2 or min(figures) <= 0:
        return ""
    ratio = max(figures) / min(figures)
    return f"{ratio:.1f}" if ratio < 10 else f"{ratio:.0f}"


def play(game: str, lead, phones: list, shoot, moves: list) -> bool:
    """Open `game`, take its first offer at each question, and play it to
    its scores. `shoot(moment)` is called the first time each phase is
    seen, once every player but the last has moved in it; `moves` are the
    phones that answer (a browser seat answers for itself)."""
    lead_send = lead.send if hasattr(lead, "send") else lead
    first = phones[0]
    lead_send(f"pick {game}")
    if not wt.until(lambda: first.stage.get("mode") == "lobby" and first.stage.get("game") == game):
        return False
    for _ in range(4):
        asked = first.stage.get("ask")
        if not asked:
            break
        lead_send("choose 0")
        wt.until(lambda: first.stage.get("ask") != asked or first.stage.get("mode") != "lobby")
    lead_send("start")
    seen, acted, limit, drawn = set(), {}, time.monotonic() + 240, 0
    while time.monotonic() < limit:
        told = first.stage
        if told.get("mode") == "scores":
            time.sleep(0.8)
            if not says_13(phones):
                shoot(f"{game}-scores")
            return True
        if told.get("mode") == "play" and told.get("game") == game:
            phase = told.get("phase")
            for n, p in enumerate(moves):
                if phase not in seen and n == len(moves) - 1:
                    continue             # one player still to move when it is taken
                said = move(game, p.stage, moves, n)
                key = (p.stage.get("prompt") or p.stage.get("q") or p.stage.get("drawer"), p.stage.get("phase"),
                       p.stage.get("typed"), p.stage.get("n"), len(p.stage.get("answers") or []), str(said))
                if said and acted.get(n) != key:
                    acted[n] = key
                    for text in ([said] if isinstance(said, str) else said):
                        p.send(text)
            if phase not in seen:
                time.sleep(1.2)          # the moves land, and the stage draws them
                if not says_13(phones):
                    seen.add(phase)
                    shoot(f"{game}-{phase}")
            if phase == "reveal":
                time.sleep(0.5)
                drawn += 1
                # Draw and guess goes on until it is ended.
                lead_send("end" if game == "draw" and drawn >= len(phones) else "next")
                wt.until(lambda: first.stage.get("phase") != "reveal")
        time.sleep(0.05)
    return False


# ------------------------------------------------------------ the console
def in_placeholder_network(argv: list[str]) -> int | None:
    """Run this script again inside a network of its own, whose one address
    is the placeholder. None when already inside it."""
    if os.environ.get("BRAINO_TV_SCREENS_NS"):
        return None
    script = ("ip link set lo up && ip link add braino0 type dummy && "
              f"ip addr add {PLACEHOLDER}/24 dev braino0 && ip link set braino0 up && "
              'exec "$0" "$@"')
    env = dict(os.environ, BRAINO_TV_SCREENS_NS="1")
    return subprocess.call(["unshare", "-rn", "sh", "-c", script, sys.executable, *argv], env=env)


def start(binary: str, data: Path, port: int | None) -> "wt.Walk":
    console = wt.Console(binary, data, PANEL, port)
    walk = wt.Walk(console, None)
    walk.setup()
    walk.home()
    return walk


# A television console that has no Wi-Fi network (host/src/HotspotPolicy.h):
# HDMI, its own network allowed, and a script in place of the image's that
# reads the password it is handed and makes no network at all.
OWN_PROFILE = """name = Television console (gen_tv_screens)
match = braino,gen-tv-screens
display = hdmi
controls = attached
hotspot = yes
"""
OWN_SCRIPT = """#!/bin/sh
# Stands in for /usr/bin/braino-hotspot: takes the password and does nothing.
[ "$1" = start ] && IFS= read -r PASS
exit 0
"""


def take_own_network(binary: str, data: Path, taken: Path, tmp: Path) -> None:
    """The join card of a console that made its own network for phones."""
    profile, script = tmp / "own.conf", tmp / "braino-hotspot"
    profile.write_text(OWN_PROFILE, encoding="utf-8")
    script.write_text(OWN_SCRIPT, encoding="utf-8")
    script.chmod(0o755)
    c = wt.Console(binary, data, PANEL, 8080, extra={
        "BRAINO_CONSOLE_PROFILE": str(profile), "BRAINO_HOTSPOT_SCRIPT": str(script)})
    try:
        wt.until(lambda: any("[hotspot] up" in line for line in c.lines))
        # The card the console raised itself goes once a phone has a seat, as
        # this one takes; its "show" asks for the card again, as the phone
        # button does.
        phone = seat(c.port, PLAYERS[0])
        phone.send("show")
        wt.until(lambda: c.state["stage"] == 1)
        time.sleep(1.0)
        c.settle(0.3)
        c.shot("join-own", taken)
        print("  took join-own", flush=True)
    finally:
        c.proc.send_signal(signal.SIGTERM)
        try:
            c.proc.wait(timeout=15)
        except subprocess.TimeoutExpired:
            c.proc.kill()


def stop(walk) -> None:
    walk.c.proc.send_signal(signal.SIGTERM)
    try:
        walk.c.proc.wait(timeout=15)
    except subprocess.TimeoutExpired:
        walk.c.proc.kill()


def cmd_tv(args) -> int:
    ns = in_placeholder_network([os.path.abspath(sys.argv[0]), *sys.argv[1:]])
    if ns is not None:
        return ns
    keep = args.out / "tv"
    keep.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="braino-tv-") as tmp:
        taken = Path(tmp) / "taken"
        taken.mkdir()
        walk = start(args.binary, Path(tmp) / "data", 8080)
        c = walk.c

        def shoot(moment: str):
            if (taken / f"{moment}.bmp").exists():
                return                   # a game played again for its scores
            c.settle(0.3)
            # The remote's selector stays where the setup left it, which on
            # a game is End, the last control along the foot. One arrow puts
            # it on the one beside it. A box is [x0, y0, x1, y1].
            boxes, sel = c.state.get("boxes") or [], c.state.get("sel", -1)
            if c.state.get("stage") and 0 <= sel < len(boxes):
                foot = max(b["b"][1] for b in boxes)
                row = [b["b"] for b in boxes if b["b"][1] == foot]
                if len(row) > 1 and boxes[sel]["b"] == max(row, key=lambda b: b[2]):
                    c.press("left")
                    c.settle(0.3)
            c.shot(moment, taken)
            print("  took", moment, flush=True)

        try:
            # The group games' tile, first on the launcher, and what it opens
            # with nobody in the room.
            tiles = next(walk.pages())[1]
            shoot("home")
            walk.choose(tiles[0][1])
            wt.until(lambda: c.state["stage"] == 1)
            time.sleep(1.0)
            shoot("start")
            c.press("back")
            wt.until(lambda: not c.state["stage"])
            phones = [seat(c.port, name) for name in PLAYERS]
            phones[0].send("show")       # the join card, as a phone's button raises it
            wt.until(lambda: c.state["stage"] == 1)
            time.sleep(1.0)
            shoot("join")
            phones[0].send("pick list")
            wt.until(lambda: phones[0].stage.get("mode") == "pick")
            time.sleep(1.0)
            shoot("list")
            for game in wt.PARTY_GAMES:
                for _ in range(3):       # again while its scores say 13
                    if not play(game, phones[0], phones, shoot, phones):
                        print("  FAIL: never reached the scores of", game, flush=True)
                    phones[0].send("pick list")
                    wt.until(lambda: phones[0].stage.get("mode") == "pick")
                    if (taken / f"{game}-scores.bmp").exists():
                        break
        finally:
            stop(walk)
        take_own_network(args.binary, Path(tmp) / "data", taken, Path(tmp))
        wanted = {moment: name for moment, name in TV_SHOTS}
        missing = [m for m in wanted if not (taken / f"{m}.bmp").exists()]
        for bmp in sorted(taken.glob("*.bmp")):
            name = wanted.get(bmp.stem)
            if name:
                bmp_to_png(bmp, keep / f"{name}.png")
            if args.all:
                bmp_to_png(bmp, args.out / "all" / f"{bmp.stem}.png")
        if missing:
            print("missing:", ", ".join(missing))
            return 1
    print(f"wrote {len(TV_SHOTS)} pictures to {keep}")
    return 0


def cmd_serve(args) -> int:
    with tempfile.TemporaryDirectory(prefix="braino-serve-") as tmp:
        walk = start(args.binary, Path(tmp), args.port)
        print(f"serving phones on port {walk.c.port}; stop with Ctrl-C", flush=True)
        try:
            while walk.c.proc.poll() is None:
                time.sleep(1)
        except KeyboardInterrupt:
            pass
        finally:
            stop(walk)
    return 0


# ------------------------------------------------------- the phones' page
class DevTools:
    """Just enough of the DevTools protocol, over a WebSocket by hand."""

    def __init__(self, url: str):
        host, rest = url[len("ws://"):].split("/", 1)
        h, p = host.split(":")
        self.sock = socket.create_connection((h, int(p)), timeout=30)
        key = base64.b64encode(os.urandom(16)).decode()
        self.sock.sendall((f"GET /{rest} HTTP/1.1\r\nHost: {host}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                           f"Sec-WebSocket-Key: {key}\r\nSec-WebSocket-Version: 13\r\n\r\n").encode())
        head = b""
        while b"\r\n\r\n" not in head:
            head += self.sock.recv(1)
        self.next = 0

    def _exact(self, n: int) -> bytes:
        out = b""
        while len(out) < n:
            more = self.sock.recv(n - len(out))
            if not more:
                raise RuntimeError("the browser closed DevTools")
            out += more
        return out

    def _frame(self) -> bytes:
        body = b""
        while True:
            b0, b1 = self._exact(2)
            size = b1 & 0x7F
            if size == 126:
                size, = struct.unpack(">H", self._exact(2))
            elif size == 127:
                size, = struct.unpack(">Q", self._exact(8))
            body += self._exact(size)
            if b0 & 0x80:
                return body

    def call(self, method: str, **params):
        self.next += 1
        data = json.dumps({"id": self.next, "method": method, "params": params}).encode()
        mask = os.urandom(4)
        size = len(data)
        head = struct.pack("!BB", 0x81, 0x80 | size) if size < 126 else (
            struct.pack("!BBH", 0x81, 0x80 | 126, size) if size < 65536 else struct.pack("!BBQ", 0x81, 0xFF, size))
        self.sock.sendall(head + mask + bytes(b ^ mask[i % 4] for i, b in enumerate(data)))
        while True:
            reply = json.loads(self._frame())
            if reply.get("id") == self.next:
                if "error" in reply:
                    raise RuntimeError(f"{method}: {reply['error']}")
                return reply.get("result", {})

    def js(self, expression: str):
        return self.call("Runtime.evaluate", expression=expression, returnByValue=True).get("result", {}).get("value")


def find_browser(given: str | None) -> str:
    if given:
        return given
    for name in ("google-chrome", "google-chrome-stable", "chromium", "chromium-browser", "msedge"):
        if shutil.which(name):
            return shutil.which(name)
    for path in (r"C:\Program Files\Google\Chrome\Application\chrome.exe",
                 r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
                 "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"):
        if os.path.exists(path):
            return path
    raise SystemExit("no Chrome, Chromium or Edge found: name one with --browser")


def cmd_phone(args) -> int:
    url = args.url.rstrip("/") + "/"
    port = int(url.split(":")[2].split("/")[0])
    keep = args.out / "phone"
    with tempfile.TemporaryDirectory(prefix="braino-phone-") as profile:
        browser = subprocess.Popen([find_browser(args.browser), "--headless=new", "--remote-debugging-port=0",
                                    f"--user-data-dir={profile}", "--no-first-run", "--no-default-browser-check",
                                    "--hide-scrollbars", "about:blank"],
                                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        phones = []
        try:
            active = Path(profile) / "DevToolsActivePort"
            if not wt.until(lambda: active.exists() and active.read_text().strip(), 30):
                raise RuntimeError("the browser did not open DevTools")
            dport = active.read_text().split()[0]
            pages = json.load(urllib.request.urlopen(f"http://127.0.0.1:{dport}/json/list"))
            tab = DevTools(next(p for p in pages if p["type"] == "page")["webSocketDebuggerUrl"])
            w, h, ratio = PHONE
            tab.call("Emulation.setDeviceMetricsOverride", width=w, height=h, deviceScaleFactor=ratio, mobile=True)
            tab.call("Emulation.setTouchEmulationEnabled", enabled=True)
            tab.call("Page.navigate", url=url)

            def shoot(name: str):
                time.sleep(1.0)
                png = base64.b64decode(tab.call("Page.captureScreenshot", format="png")["data"])
                keep.mkdir(parents=True, exist_ok=True)
                (keep / f"{name}.png").write_bytes(png)
                print("  took", name, flush=True)

            if not wt.until(lambda: tab.js("document.getElementById('dot')?.className") == "on", 30):
                raise RuntimeError("the page never reached the console")
            # A phone types the TV's code before it is the remote; the program
            # was given it (tools/walk_test.py, BRAINO_PHONE_CODE).
            shoot("pair")
            tab.js(f"document.getElementById('pairIn').value={json.dumps(wt.PAIRING_CODE)};"
                   "document.getElementById('pairGo').click()")
            if not wt.until(lambda: tab.js("paired") is True, 15):
                raise RuntimeError("the browser's phone never paired")
            shoot("remote")
            tab.js("document.getElementById('tabP').click()")
            tab.js(f"document.getElementById('name').value={json.dumps(PLAYERS[0])};"
                   "document.getElementById('go').click()")
            if not wt.until(lambda: tab.js("joined") is True, 15):
                raise RuntimeError("the browser's phone was never seated")
            phones = [seat(port, name) for name in PLAYERS[1:]]
            tab.js("document.getElementById('games').click()")
            wt.until(lambda: phones[0].stage.get("mode") == "pick")
            shoot("games")
            def thirteen() -> bool:
                return bool(re.search(r"\b13\b", tab.js("document.body.innerText") or ""))

            def at(moment: str):
                if moment != "race-answer":     # the sum is on the TV, its answers here
                    return
                # No picture shows the number 13 (the maintainer's rule for
                # the animations, kept here too): a timer reading it ticks
                # past in a second; a sum or an answer with it is skipped.
                for _ in range(8):
                    if not wt.until(lambda: not thirteen(), 2.5):
                        asked = phones[0].stage.get("q")
                        tab.js("send('next')")
                        wt.until(lambda: phones[0].stage.get("phase") == "reveal", 10)
                        tab.js("send('next')")
                        wt.until(lambda: phones[0].stage.get("phase") == "answer"
                                 and phones[0].stage.get("q") != asked, 10)
                        continue
                    shoot("race")
                    if not thirteen():
                        return
                (keep / "race.png").unlink(missing_ok=True)
            play("race", lambda text: tab.js(f"send({json.dumps(text)})"), phones, at, phones)
        finally:
            for p in phones:
                p.sock.close()
            browser.terminate()
            try:
                browser.wait(timeout=10)
            except subprocess.TimeoutExpired:
                browser.kill()
    missing = [n for n in PHONE_SHOTS if not (keep / f"{n}.png").exists()]
    if missing:
        print("missing:", ", ".join(missing))
        return 1
    print(f"wrote {len(PHONE_SHOTS)} pictures to {keep}")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    tv = sub.add_parser("tv")
    tv.add_argument("binary")
    tv.add_argument("--all", action="store_true", help="keep every picture taken, under OUT/all")
    serve = sub.add_parser("serve")
    serve.add_argument("binary")
    serve.add_argument("--port", type=int, default=8123)
    phone = sub.add_parser("phone")
    phone.add_argument("url")
    phone.add_argument("--browser")
    for p in (tv, serve, phone):
        p.add_argument("--out", type=Path, default=OUT)
    args = ap.parse_args()
    return {"tv": cmd_tv, "serve": cmd_serve, "phone": cmd_phone}[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())
