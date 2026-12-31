# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""How each shape of console is played, and how to tell the game answered.

A console is tried the way it is held. Nothing here is a table of consoles:
what a shape is played with comes from where host.py found it.

  * a touchscreen board                        taps on the screen
  * a board with keys as well (the Attaky Core: GUME_HAS_NAV_KEYS in its
    profile)                                   the d-pad and A
  * a console profile with a d-pad (`controls = dpad ...`, the RG40XX V and
    the H700 family)                           the d-pad and A
  * a console profile on a television (`display = hdmi`, `controls =
    attached`: the Raspberry Pis)              a remote's arrows and OK;
                                               a phone's touch pad when the
                                               listing needs drawing, which
                                               is what that console gives a
                                               phone for; and phones'
                                               buzzers when the game draws
                                               four answers in two rows of two

Each goes in by a route the PC build already has. Taps are `@tap`. The d-pad
and A are `@key`, which holds them through BRAINO_TAPS's own key table, the
one a pad's d-pad and A meet in host/src/HostInput.cpp. A remote's keys are
sent as the phone page's Remote tab sends them (`key up 1` on its
WebSocket): the phone link hands them to the same handler a keyboard's and a
television remote's over HDMI-CEC reach (host/src/HostPhones.h). The touch
pad and the buzzers are the same page's own messages.

Whether the game answered is read off the console, never asked of the game:
the controls the selector can stop on changed (BRAINO_WALK_LOG's list), or
the game's area changed where the selector's ring is not. A game that changes
on its own -- a clock counting down -- only shows an answer by its controls,
so an idle look is taken first to know which.
"""

import base64
import json
import os
import socket
import struct
import threading
import time

ARROWS = ("up", "down", "left", "right")    # the order of a walk box's "to"

WORDS = {
    "taps": "taps on the screen",
    "pad": "the d-pad and A",
    "remote": "a remote's arrows and OK",
    "phone-pad": "a phone's touch pad",
    "buzzers": "phones' buzzers",
}


def controls(console):
    """How a console profile (needs.consoles()'s entry) is held: 'tv' or 'pad'."""
    if console.get("display") == "hdmi":
        return "tv"
    return "pad"


def routes(how, needs_words):
    """The routes one shape is driven by, before the game is seen. Buzzers
    are added once the game shows four answers (answer_grid())."""
    if how == "touch":
        return ["taps"]
    if how in ("keys", "pad"):
        return ["pad"]
    if how == "tv":
        return ["remote"] + (["phone-pad"] if "drawing" in needs_words else [])
    raise ValueError("no such way of holding a console: %r" % how)


# ---- the walk log ------------------------------------------------------------

def walk_state(line):
    """The JSON of a `[walk] {...}` line (host/src/HostInput.cpp's
    logWalk()), or None."""
    at = line.find("[walk] {")
    if at < 0:
        return None
    try:
        return json.loads(line[at + 7:])
    except ValueError:
        return None


def own(state):
    """The screen's own controls -- not the header's -- as (index, box)."""
    if not state:
        return []
    return [(i, b) for i, b in enumerate(state.get("boxes", [])) if not b.get("h")]


def boxes_of(state):
    """The screen's own controls as a sorted tuple of (x0, y0, x1, y1)."""
    return tuple(sorted(tuple(b["b"]) for _i, b in own(state)))


def card_spot(state, gap=20):
    """Where to press to put the phones' card away, or None when the screen
    is not that card. The card is the one screen whose stops carry no words
    at all; a press off its buttons only puts it away, so the point is just
    above them (or below, when there is no room above)."""
    boxes = [b for b in (state or {}).get("boxes", [])]
    if not boxes or any(b.get("n") for b in boxes):
        return None
    x0 = min(b["b"][0] for b in boxes)
    x1 = max(b["b"][2] for b in boxes)
    y0 = min(b["b"][1] for b in boxes)
    y1 = max(b["b"][3] for b in boxes)
    y = y0 - gap if y0 - gap >= 0 else y1 + gap
    return (x0 + x1) // 2, y


def centre(box):
    x0, y0, x1, y1 = box
    return (x0 + x1) // 2, (y0 + y1) // 2


def path(state, start, goal):
    """The arrows from control `start` to control `goal`, by each control's
    own neighbours; None if the selector cannot get there."""
    boxes = state["boxes"]
    seen = {start: None}
    todo = [start]
    while todo:
        i = todo.pop(0)
        if i == goal:
            out = []
            while seen[i] is not None:
                i, arrow = seen[i]
                out.append(arrow)
            return out[::-1]
        for arrow, n in zip(ARROWS, boxes[i].get("to", [])):
            if n >= 0 and n not in seen:
                seen[n] = (i, arrow)
                todo.append(n)
    return None


def next_goal(state, pressed):
    """The control to press next with keys: the nearest of the screen's own
    that has not been pressed where it is now, and the way there. None when
    every one has been, or none can be reached."""
    sel = state.get("sel", -1)
    if sel < 0:
        return None
    best = None
    for i, b in own(state):
        if tuple(b["b"]) in pressed:
            continue
        way = path(state, sel, i)
        if way is not None and (best is None or len(way) < len(best[1])):
            best = (i, way)
    return best


# ---- four answers in two rows of two ----------------------------------------

def answer_grid(boxes, slack=2):
    """The four answers, top left to bottom right, if the screen's own
    controls hold four of one size in two rows of two and no fifth of that
    size: HostPhones' readGrid(), which is what decides that phones may buzz
    in on what is on screen. `boxes` is (x0, y0, x1, y1) a control."""
    for b in boxes:
        w, h = b[2] - b[0], b[3] - b[1]
        same = [c for c in boxes if abs((c[2] - c[0]) - w) <= slack and abs((c[3] - c[1]) - h) <= slack]
        if len(same) != 4:
            continue
        g = sorted(same, key=lambda c: (c[1], c[0]))
        rows = abs(g[0][1] - g[1][1]) <= slack and abs(g[2][1] - g[3][1]) <= slack and g[2][1] > g[0][3]
        cols = abs(g[0][0] - g[2][0]) <= slack and abs(g[1][0] - g[3][0]) <= slack and g[1][0] > g[0][2]
        if rows and cols:
            return g
    return None


# ---- comparing two frames ----------------------------------------------------

def ring_masks(boxes, scale, inside=5, outside=3):
    """Where the selector's ring may be drawn round each control, in frame
    pixels: a band along its edges (host/CLAUDE.md, "The d-pad's selector":
    the outline and the row inside it, or two rows round it)."""
    out = []
    for x0, y0, x1, y1 in boxes:
        a = (x0 - outside) * scale, (y0 - outside) * scale
        b = (x1 + 1 + outside) * scale, (y1 + 1 + outside) * scale
        i = (inside + outside) * scale
        out += [(a[0], a[1], b[0], a[1] + i), (a[0], b[1] - i, b[0], b[1]),
                (a[0], a[1], a[0] + i, b[1]), (b[0] - i, a[1], b[0], b[1])]
    return out


def differs(a, b, top, masks=()):
    """Whether two frames (host._bmp()'s tuples, one size) differ below row
    `top` anywhere outside `masks` ((x0, y0, x1, y1), end exclusive, in frame
    pixels)."""
    if not a or not b or a[:3] != b[:3]:
        return True
    width, height, px, rows_a = a
    rows_b = b[3]
    for y in range(max(0, top), height):
        ra, rb = rows_a[y], rows_b[y]
        if ra == rb:
            continue
        x = 0
        for x0, x1 in sorted((max(0, m[0]), min(width, m[2])) for m in masks if m[1] <= y < m[3]):
            if x0 > x and ra[x * px:x0 * px] != rb[x * px:x0 * px]:
                return True
            x = max(x, x1)
        if x < width and ra[x * px:] != rb[x * px:]:
            return True
    return False


# ---- a phone on the console's page -------------------------------------------

class Phone:
    """A phone on the console's controller page: its WebSocket and only what
    the page sends (tools/walk_test.py's Remote, without the reading)."""

    def __init__(self, port, timeout=5):
        self.sock = socket.create_connection(("127.0.0.1", port), timeout=timeout)
        key = base64.b64encode(os.urandom(16)).decode()
        self.sock.sendall(("GET /ws HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\n"
                           "Connection: Upgrade\r\nSec-WebSocket-Key: %s\r\n"
                           "Sec-WebSocket-Version: 13\r\n\r\n" % key).encode())
        head = b""
        while b"\r\n\r\n" not in head:
            more = self.sock.recv(1024)
            if not more:
                raise OSError("the page closed the connection")
            head += more
        if b" 101 " not in head:
            raise OSError(head.decode(errors="replace")[:200])
        self.sock.settimeout(None)
        self.sending = threading.Lock()
        self.states = []          # every state the page was sent, newest last
        threading.Thread(target=self._read, daemon=True).start()
        self.send("hello 0")

    def _read(self):
        buf = b""
        try:
            while True:
                more = self.sock.recv(65536)
                if not more:
                    return
                buf += more
                while len(buf) >= 2:
                    size, at = buf[1] & 0x7F, 2
                    if size == 126:
                        size, at = int.from_bytes(buf[2:4], "big"), 4
                    elif size == 127:
                        size, at = int.from_bytes(buf[2:10], "big"), 10
                    if len(buf) < at + size:
                        break
                    asked = buf[0] & 0x0F == 0x9
                    body, buf = buf[at:at + size], buf[at + size:]
                    if asked:              # the console's "still there?", which a browser answers
                        with self.sending:
                            self.sock.sendall(b"\x8a\x80" + os.urandom(4))
                    if body.startswith(b'{"t":"state"'):
                        try:
                            self.states.append(json.loads(body))
                        except ValueError:
                            pass
        except OSError:
            pass

    def send(self, text):
        data = text.encode()
        mask = os.urandom(4)
        body = bytes(c ^ mask[i % 4] for i, c in enumerate(data))
        n = len(data)
        head = struct.pack("!BB", 0x81, 0x80 | n) if n < 126 else struct.pack("!BBH", 0x81, 0xFE, n)
        with self.sending:
            self.sock.sendall(head + mask + body)

    def pair(self, code, timeout=15):
        """Type the TV's code, so the console takes this phone's remote keys.
        Returns whether it does: the console says so in the state it sends
        back, and drops every key of a phone it has not paired."""
        self.send("pair %s" % code)
        end = time.time() + timeout
        while time.time() < end:
            if self.states and self.states[-1].get("paired"):
                return True
            time.sleep(0.05)
        return False

    def close(self):
        try:
            self.sock.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass
        self.sock.close()


def pad_point(x, y, width, height):
    """A point in logical pixels as the touch pad sends it: 0..1000 across
    and down the screen."""
    return (max(0, min(1000, x * 1000 // max(1, width))), max(0, min(1000, y * 1000 // max(1, height))))
