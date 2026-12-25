#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Draw the animations on the site's Privacy and Get started cards.

    python tools/gen_site_anims.py [name ...]

Writes, into site/assets/, for every scene in SCENES (or only those named):

    <name>.gif   the animation the card shows
    <name>.png   its last frame, which the page serves instead to a reader
                 whose system asks for reduced motion

privacy-* go on the Privacy tab's cards, start-* on Get started's three
steps and three extras.

Every scene ends on a frame that holds the whole story at once, so that the
still is not a lesser version of the animation, only a quieter one.

The colours are the landing page's own (site/index.template.html, :root), and
the background is --ink-2, the Privacy section's, so a card shows no seam.
Every label drawn here is a claim -- about what the firmware sends, or about
what a board needs -- and the card beside it is where that claim is written in
words: change one and read the other. The facts behind the privacy scenes are
the README's Privacy section.

Look at every GIF after regenerating. Nothing else will say a label overlaps.
"""

import math
import os
import sys

from PIL import Image, ImageDraw, ImageFont

import gif_timing

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "site", "assets")

W, H = 640, 360          # output size; the card shows it at about half
S = 2                    # drawn at twice that, then reduced, for clean edges
FPS = 15
HOLD_MS = 2200           # the last frame stays up this long before the loop


def hex_rgb(value):
    value = value.lstrip("#")
    return tuple(int(value[i:i + 2], 16) for i in (0, 2, 4))


# The page's palette, :root in site/index.template.html.
INK = hex_rgb("#0b0c10")
BG = hex_rgb("#14161c")             # --ink-2, the Privacy section
YELLOW = hex_rgb("#ffd600")
PINK = hex_rgb("#d8336e")
TEAL = hex_rgb("#0e7c7b")
INDIGO = hex_rgb("#2f33b5")
GREEN = hex_rgb("#1f8a4c")
FG = (255, 255, 255)


def over(fg, bg, alpha):
    return tuple(round(f * alpha + b * (1 - alpha)) for f, b in zip(fg, bg))


MUTED = over(FG, BG, 0.66)          # --muted on --ink-2
LINE = over(FG, BG, 0.14)           # --line on --ink-2
PANEL = over(FG, BG, 0.05)
SOFT_PINK = (255, 120, 160)         # pink text that stays readable on ink
SOFT_GREEN = (88, 214, 140)


# ---------------------------------------------------------------- fonts

_FONTS = {}

# The maintainer asked that no animation show the number 13. Every string a
# scene draws goes through Canvas.text, which records it, and main() refuses
# to write a scene that drew one containing it.
FORBIDDEN = ("13",)
DRAWN = []


def font(size, bold=False, mono=False):
    key = (size, bold, mono)
    if key not in _FONTS:
        if mono:
            names = ("consolab.ttf", "DejaVuSansMono-Bold.ttf") if bold else (
                "consola.ttf", "DejaVuSansMono.ttf")
        else:
            names = ("segoeuib.ttf", "DejaVuSans-Bold.ttf") if bold else (
                "segoeui.ttf", "DejaVuSans.ttf")
        for name in names:
            try:
                _FONTS[key] = ImageFont.truetype(name, size * S)
                break
            except OSError:
                continue
        else:
            sys.exit("gen_privacy_anims.py: no usable font among %s" % (names,))
    return _FONTS[key]


# ---------------------------------------------------------------- timing

def clamp(x, lo=0.0, hi=1.0):
    return max(lo, min(hi, x))


def ease(x):
    x = clamp(x)
    return x * x * (3 - 2 * x)


def phase(t, start, length):
    """0 before start, 1 after start + length, eased in between."""
    return ease((t - start) / length)


def lerp(a, b, k):
    return a + (b - a) * k


def lerp_pt(a, b, k):
    return (lerp(a[0], b[0], k), lerp(a[1], b[1], k))


def fade(color, k, bg=BG):
    """color at strength k against the background (GIF has no alpha)."""
    return over(color, bg, clamp(k))


# ---------------------------------------------------------------- drawing

class Canvas:
    def __init__(self):
        self.image = Image.new("RGB", (W * S, H * S), BG)
        self.d = ImageDraw.Draw(self.image)

    def rrect(self, box, r=12, fill=None, outline=None, width=2):
        x0, y0, x1, y1 = box
        self.d.rounded_rectangle((x0 * S, y0 * S, x1 * S, y1 * S), radius=r * S,
                                 fill=fill, outline=outline,
                                 width=int(width * S) if outline else 0)

    def line(self, pts, color, width=2):
        self.d.line([(x * S, y * S) for x, y in pts], fill=color,
                    width=int(width * S), joint="curve")

    def dashed(self, a, b, color, width=2, dash=8, gap=7):
        length = math.dist(a, b)
        if length == 0:
            return
        pos = 0.0
        while pos < length:
            end = min(pos + dash, length)
            self.line([lerp_pt(a, b, pos / length), lerp_pt(a, b, end / length)],
                      color, width)
            pos = end + gap

    def circle(self, c, r, fill=None, outline=None, width=2):
        x, y = c
        self.d.ellipse(((x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S),
                       fill=fill, outline=outline,
                       width=int(width * S) if outline else 0)

    def arc(self, c, r, start, end, color, width=3):
        x, y = c
        self.d.arc(((x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S),
                   start, end, fill=color, width=int(width * S))

    def text(self, xy, s, size=18, color=FG, bold=False, mono=False, anchor="mm"):
        DRAWN.append(str(s))
        self.d.text((xy[0] * S, xy[1] * S), s, font=font(size, bold, mono),
                    fill=color, anchor=anchor)

    def text_w(self, s, size=18, bold=False, mono=False):
        return self.d.textlength(s, font=font(size, bold, mono)) / S

    def done(self):
        return self.image.resize((W, H), Image.LANCZOS)


def console(c, center, label=None, screen=None, screen_fill=INK, w=128, h=88,
            border=LINE, label_color=MUTED, screen_color=FG, screen_size=18):
    """The board: a dark case with a screen in it."""
    x, y = center
    c.rrect((x - w / 2, y - h / 2, x + w / 2, y + h / 2), 14, PANEL, border, 2)
    c.rrect((x - w / 2 + 10, y - h / 2 + 10, x + w / 2 - 10, y + h / 2 - 10), 7,
            screen_fill)
    if screen:
        lines = screen if isinstance(screen, (list, tuple)) else [screen]
        step = screen_size + 4
        top = y - step * (len(lines) - 1) / 2
        for i, s in enumerate(lines):
            c.text((x, top + i * step), s, screen_size, screen_color, bold=True)
    if label:
        c.text((x, y + h / 2 + 20), label, 20, label_color)


def tag(c, center, s, fill=YELLOW, color=INK, size=18, bold=True, border=None,
        mono=False, pad=12, height=32):
    w = c.text_w(s, size, bold, mono) + pad * 2
    x, y = center
    c.rrect((x - w / 2, y - height / 2, x + w / 2, y + height / 2), height / 2,
            fill, border, 2)
    c.text((x, y + 1), s, size, color, bold, mono)
    return w


def check(c, center, size, color, width=4):
    x, y = center
    c.line([(x - size * .5, y), (x - size * .12, y + size * .38),
            (x + size * .55, y - size * .4)], color, width)


def cross(c, center, size, color, width=4):
    x, y = center
    c.line([(x - size / 2, y - size / 2), (x + size / 2, y + size / 2)], color, width)
    c.line([(x - size / 2, y + size / 2), (x + size / 2, y - size / 2)], color, width)


def struck_chip(c, center, s, k=1.0):
    """A thing that is never sent: a pink-edged chip led by a pink cross. A
    line through the word was tried and made the word unreadable at the size
    the card shows it."""
    size, height = 20, 38
    x, y = center
    w = c.text_w(s, size) + 50
    c.rrect((x - w / 2, y - height / 2, x + w / 2, y + height / 2), height / 2,
            PANEL, fade(PINK, k), 2)
    cross(c, (x - w / 2 + 20, y), 11, fade(PINK, k), 3)
    c.text((x - w / 2 + 34, y + 1), s, size, fade(FG, k), anchor="lm")


def toggle(c, xy, on, label, label_color=MUTED):
    """A switch at xy (its left edge, vertical centre); on is 0..1."""
    x, y = xy
    track = over(YELLOW, PANEL, on)
    c.rrect((x, y - 14, x + 52, y + 14), 14, track, LINE, 2)
    knob_x = lerp(x + 14, x + 38, on)
    c.circle((knob_x, y), 10, over(INK, FG, on))
    c.text((x + 66, y), label, 21, label_color, anchor="lm")


def waves(c, origin, t, color, reach=200, gap=46, start=-38, end=38, speed=70,
          k=1.0):
    """Radio: arcs leaving origin, fading with distance."""
    if k <= 0:
        return
    offset = (t * speed) % gap
    r = offset + 18
    while r < reach:
        strength = (1 - r / reach) * k
        c.arc(origin, r, start, end, fade(color, strength), 3)
        r += gap


def rings(c, origin, t, color, reach=260, gap=55, speed=80, k=1.0):
    waves(c, origin, t, color, reach, gap, 0, 360, speed, k)


# ---------------------------------------------------------------- scenes
#
# Each scene is (seconds, draw(c, t)). The last frame must tell the whole
# story on its own: it is also the still.
#
# The card shows a scene at roughly half size -- 300 to 400 CSS pixels wide --
# so no label is drawn below 19px here, and a scene says only what a picture
# says better than the paragraph under it. The words are in the paragraph.

def scene_wifi(c, t):
    hub = (100, 104)
    console(c, hub, None, "12:41" if t > 2.0 else "--:--", w=140, h=96,
            screen_size=26)

    glow = phase(t, 7.4, 0.6)
    stays = (14, 224, 284, 352)
    c.rrect(stays, 14, PANEL, over(YELLOW, LINE, glow), 2)
    c.text((149, 246), "stays on the console", 20, over(YELLOW, MUTED, glow),
           bold=True)
    tag(c, (80, 282), "players", PANEL, FG, 20, False, LINE, height=34)
    tag(c, (204, 282), "scores", PANEL, FG, 20, False, LINE, height=34)
    tag(c, (149, 323), "Wi-Fi password", PANEL, FG, 20, False, LINE, height=34)

    dests = (
        (52, "Clock server", "the time", "time?", "12:41"),
        (176, "ip-api.com", "at start: time zone", "zone?", "UTC-5"),
        (300, "Update list", "daily, no device id", "newer?", "5.14"),
    )
    start = (170, 104)
    for i, (y, title, sub, ask, reply) in enumerate(dests):
        box = (382, y - 42, 626, y + 42)
        end = (382, y)
        c.dashed(start, end, LINE)
        local = t - (0.3 + i * 2.35)
        active = 0 <= local <= 2.35
        c.rrect(box, 14, PANEL,
                YELLOW if active and 0.9 <= local <= 1.4 else LINE, 2)
        c.text((box[0] + 18, y - 13), title, 23, FG, True, anchor="lm")
        c.text((box[0] + 18, y + 17), sub, 19, MUTED, anchor="lm")
        if active:
            if local < 1.0:
                tag(c, lerp_pt(start, end, ease(local)), ask, size=21)
            elif local > 1.3:
                tag(c, lerp_pt(end, start, ease(local - 1.3)), reply, TEAL, FG,
                    size=21)
        if t > 7.4:
            k = phase(t, 7.4 + i * .15, .4)
            tag(c, lerp_pt(start, end, .5), ask, fade(YELLOW, k),
                fade(INK, k, PANEL), size=21)


def scene_ble(c, t):
    on = phase(t, 1.5, .4)
    hub = (104, 96)
    console(c, hub, None, "A4F2" if on > .5 else None, w=140, h=96,
            screen_size=24)
    toggle(c, (40, 196), on, "Bluetooth")
    c.text((104, 244), "off by default" if on < .5 else "switched on", 21,
           SOFT_PINK if on < .5 else YELLOW, bold=True)
    waves(c, (174, 96), t, YELLOW, reach=100, k=phase(t, 1.9, .5))

    k = phase(t, 2.3, .5)
    if k > 0:
        x, y = 440, 50
        name, short, size = "Braino-", "A4F2", 26
        w1, w2 = c.text_w(name, size, True), c.text_w(short, size, True)
        w = w1 + w2 + 36
        c.rrect((x - w / 2, y - 26, x + w / 2, y + 26), 26, PANEL,
                fade(YELLOW, k, PANEL), 2)
        c.text((x - w / 2 + 18, y), name, size, fade(FG, k), True, anchor="lm")
        c.text((x - w / 2 + 18 + w1, y), short, size, fade(YELLOW, k), True,
               anchor="lm")
        c.text((x, y + 44), "on air", 19, fade(MUTED, k))

    panel = (226, 128, 626, 346)
    pk = phase(t, 2.8, .4)
    if pk > 0:
        c.rrect(panel, 14, fade(INK, pk), fade(LINE, pk), 2)
        c.text((246, 154), "shown on its own screen", 19, fade(MUTED, pk),
               anchor="lm")
        rows = (("02 01 06", ""), ("0C 09 42 72 61 69", ""),
                ("6E 6F 2D ", "41 34 46 32"))
        typed = (t - 3.0) / 1.6
        for i, (plain, hot) in enumerate(rows):
            rk = clamp(typed * len(rows) - i)
            if rk <= 0:
                continue
            y = 198 + i * 40
            c.text((246, y), plain, 24, fade(FG, rk), mono=True, anchor="lm")
            if hot:
                off = c.text_w(plain, 24, mono=True)
                c.text((246 + off, y), hot, 24, fade(YELLOW, rk), True, True,
                       anchor="lm")
        ek = phase(t, 4.6, .4)
        c.text((246, 318), '= "Braino-A4F2"', 21, fade(MUTED, ek), mono=True,
               anchor="lm")


def scene_nearby(c, t):
    console(c, (100, 92), None, "Maze", w=140, h=96, screen_size=24)
    toggle(c, (36, 190), 1, "Beacon")
    second = phase(t, 0.9, .4)
    toggle(c, (36, 238), second, "Nearby")
    c.text((100, 290), "off by default" if second < .5 else "switched on", 21,
           SOFT_PINK if second < .5 else YELLOW, bold=True)
    waves(c, (170, 92), t, YELLOW, reach=86, k=phase(t, 1.2, .5))

    for i, (s, at) in enumerate((("A4F2", 0.0), ("game: Maze", 1.6),
                                 ("best: 18", 2.2))):
        k = phase(t, at, .4)
        if k > 0:
            tag(c, (342, 44 + i * 50), s, fade(YELLOW, k), fade(INK, k), 22)

    never = phase(t, 3.2, .5)
    if never > 0:
        y = lerp(380, 296, never)
        struck_chip(c, (322, y), "player name", phase(t, 3.8, .5))
        struck_chip(c, (494, y), "profile", phase(t, 3.9, .5))
        c.text((408, 246), "never on air", 23,
               fade(SOFT_PINK, phase(t, 4.2, .4)), True)

    peer = phase(t, 4.8, .4)
    console(c, (552, 92), None, ["A4F2", "Maze · 18"] if peer > .5 else None,
            w=136, h=96, screen_size=20)
    c.text((552, 166), "another console", 19, MUTED)


def broadcast(c, origin, t, start, stop, reach):
    """Rings leaving origin while a message is going out, then held still and
    faint: moving rings repaint the whole frame, which is what makes a GIF
    heavy, and the still has to show that it was a broadcast."""
    if t < start:
        return
    k = 1 - .65 * phase(t, stop - .3, .6)
    rings(c, origin, min(t, stop), YELLOW, reach=reach, gap=60, k=k)


def scene_games(c, t):
    a, b, by = (88, 92), (530, 92), (300, 278)
    broadcast(c, a, t, .3, 3.2, 300)
    console(c, a, None, w=132, h=92)
    c.text((88, 162), "you", 21, MUTED)
    console(c, b, None, w=132, h=92)
    c.text((530, 162), "opponent", 21, MUTED)
    console(c, by, None, w=120, h=84)
    done = phase(t, 3.2, .4)
    if done > 0:
        check(c, b, 34, fade(SOFT_GREEN, done), 6)
        c.line([(by[0] - 14, by[1]), (by[0] + 14, by[1])], fade(MUTED, done), 5)
        c.text((530, 194), "checks it on its board", 20, fade(SOFT_GREEN, done))
        c.text((376, 264), "anyone else in range", 20, fade(FG, done), True,
               anchor="lm")
        c.text((376, 294), "hears it, plays nothing", 20, fade(MUTED, done),
               anchor="lm")

    move = "move 12: 12→28"
    centre = (309, 92)
    if t < 2.0:
        tag(c, lerp_pt((160, 92), centre, phase(t, .3, 1.6)), move, size=22)
    else:
        tag(c, centre, move, size=22)
        split = phase(t, 2.0, 1.1)
        if split < 1:
            c.circle(lerp_pt((380, 92), (458, 92), split), 7, YELLOW)
            c.circle(lerp_pt((309, 114), (309, 232), split), 7, YELLOW)

    dk = phase(t, 4.4, .5)
    if dk > 0:
        x, y = 88, 262
        c.rrect((x - 26, y - 26, x + 26, y + 26), 10, fade(FG, dk), None)
        for dx, dy in ((-12, -12), (12, 12), (0, 0)):
            c.circle((x + dx, y + dy), 5, fade(INK, dk, FG))
        c.line([(x - 36, y + 36), (x + 36, y - 36)], fade(PINK, dk), 6)
        c.text((x, y + 60), "dice never sent", 20, fade(SOFT_PINK, dk), True)


def scene_poke(c, t):
    sender = (92, 180)
    broadcast(c, sender, t, .3, 2.6, 330)
    console(c, sender, None, w=132, h=92)
    c.text((92, 250), "you", 21, MUTED)

    poke = "poke → B7C1"
    centre = (282, 180)
    if t < 2.4:
        tag(c, lerp_pt((170, 180), centre, phase(t, .3, 1.2)), poke, size=22)
    else:
        tag(c, centre, poke, size=22)

    reached = phase(t, 2.4, .9)
    react = t > 3.4
    for name, y in (("7C10", 56), ("B7C1", 180), ("33E9", 304)):
        mine = name == "B7C1"
        lit = mine and react
        shake = math.sin(t * 40) * 5 * (1 - phase(t, 4.6, .3)) if lit else 0
        console(c, (552 + shake, y), None, name, w=136, h=84,
                screen_fill=YELLOW if lit else INK,
                screen_color=INK if lit else FG,
                border=YELLOW if lit else LINE, screen_size=22)
        if 0 < reached < 1:
            c.circle(lerp_pt((364, 180), (480, y), reached), 7, YELLOW)
        if react:
            c.text((470, y), "rings" if mine else "ignores", 21,
                   YELLOW if mine else MUTED, bold=mine, anchor="rm")


def scene_names(c, t):
    console(c, (92, 84), None, "A4F2", w=132, h=92, screen_size=22)
    waves(c, (158, 84), t, YELLOW, reach=90)

    air = (252, 14, 626, 178)
    c.rrect(air, 14, INK, LINE, 2)
    c.text((272, 40), "on air", 19, MUTED, anchor="lm")
    for i, (label, at) in enumerate((("before", 0.4), ("after a label", 3.6))):
        k = phase(t, at, .5)
        if k <= 0:
            continue
        y = 82 + i * 40
        c.text((272, y), label, 20, fade(MUTED, k), anchor="lm")
        c.text((606, y), "Braino-A4F2", 22, fade(FG, k), True, True, anchor="rm")
    sk = phase(t, 4.3, .4)
    if sk > 0:
        check(c, (420, 154), 20, fade(SOFT_GREEN, sk), 5)
        c.text((438, 154), "identical", 21, fade(SOFT_GREEN, sk), True,
               anchor="lm")

    book = (14, 196, 330, 346)
    c.rrect(book, 14, PANEL, LINE, 2)
    c.text((172, 222), "saved on this console only", 19, MUTED)
    lk = phase(t, 3.2, .5)
    if lk > 0:
        tag(c, (172, 268), "B7C1 = Blue case", fade(YELLOW, lk), fade(INK, lk),
            22)
    else:
        c.text((172, 268), "no labels yet", 21, MUTED)
    tag(c, (172, 316), "admin only", PANEL, MUTED, 19, False, LINE, height=34)

    xk = phase(t, 4.6, .5)
    if xk > 0:
        c.dashed((330, 268), (380, 268), fade(LINE, xk))
        cross(c, (398, 268), 24, fade(PINK, xk), 5)
        c.text((422, 254), "the beacon", 21, fade(SOFT_PINK, xk), True,
               anchor="lm")
        c.text((422, 284), "never reads it", 21, fade(SOFT_PINK, xk), True,
               anchor="lm")


def scene_scores(c, t):
    c.rrect((14, 18, 360, 342), 18, PANEL, YELLOW, 2)
    c.text((36, 54), "on the console", 23, YELLOW, True, anchor="lm")
    players = (("Player 1", .82, YELLOW), ("Player 2", .55, TEAL),
               ("Player 3", .68, INDIGO))
    for i, (name, full, color) in enumerate(players):
        y = 114 + i * 64
        c.text((36, y), name, 21, FG, anchor="lm")
        c.rrect((150, y - 12, 336, y + 12), 12, INK)
        k = phase(t, .3 + i * .35, 1.6)
        if k > 0:
            c.rrect((150, y - 12, 150 + 186 * full * k, y + 12), 12, color)
    sk = phase(t, 2.6, .4)
    if sk > 0:
        c.text((306, 306), "saved", 21, fade(SOFT_GREEN, sk), True, anchor="rm")
        check(c, (324, 306), 20, fade(SOFT_GREEN, sk), 5)

    cx, cy = 510, 104
    for dx, dy, r in ((-36, 8, 28), (0, -10, 36), (38, 6, 28)):
        c.circle((cx + dx, cy + dy), r, PANEL, LINE, 2)
    c.rrect((cx - 64, cy + 4, cx + 66, cy + 34), 15, PANEL)
    c.text((cx, cy + 6), "accounts", 20, MUTED)

    c.dashed((360, 180), (500, 180), LINE)
    xk = phase(t, 3.2, .5)
    if xk > 0:
        cross(c, (432, 180), 26, fade(PINK, xk), 6)
    for i, s in enumerate(("no account", "no sign-in", "no upload")):
        k = phase(t, 3.6 + i * .3, .4)
        c.text((500, 236 + i * 36), s, 22, fade(FG, k), bold=i == 0)


def scene_page(c, t):
    win = (12, 96, 352, 346)
    c.rrect(win, 14, PANEL, LINE, 2)
    for i, col in enumerate((PINK, YELLOW, GREEN)):
        c.circle((34 + i * 18, 120), 5, col)
    c.rrect((94, 106, 338, 134), 14, INK)
    c.text((110, 120), "github.io/Gume", 19, MUTED, anchor="lm")
    c.rrect((106, 150, 258, 190), 20, YELLOW)
    c.text((182, 170), "Install", 22, INK, True)

    for i, (y, title, sub) in enumerate(((10, "GitHub Pages", "page + firmware"),
                                        (90, "unpkg", "installer code"))):
        c.rrect((376, y, 626, y + 68), 12, PANEL, LINE, 2)
        c.text((394, y + 24), title, 22, FG, True, anchor="lm")
        c.text((394, y + 50), sub, 19, MUTED, anchor="lm")
        start, end = (376, y + 34), (352, 130 + i * 20)
        c.dashed(start, end, LINE)
        k = phase(t, .3 + i * .5, 1.0)
        if 0 < k < 1:
            c.circle(lerp_pt(start, end, k), 7, TEAL)

    console(c, (560, 266), None, w=124, h=84)
    c.text((560, 328), "your board", 20, MUTED)
    c.line([(352, 266), (498, 266)], MUTED, 4)
    serial = phase(t, 2.2, .4)
    if serial > 0:
        for i in range(3):
            pos = (t * 0.9 + i / 3) % 1
            c.circle(lerp_pt((356, 266), (494, 266), pos), 6, fade(YELLOW, serial))
        c.text((425, 232), "Web Serial", 21, fade(YELLOW, serial), True)

    for i, (x, y, s) in enumerate(((104, 224, "ad trackers"), (266, 224, "cookies"),
                                   (182, 270, "web fonts"))):
        k = phase(t, 3.6 + i * .35, .5)
        if k > 0:
            struck_chip(c, (x, y), s, k)
    c.text((182, 318), "your board's details stay here", 20,
           fade(FG, phase(t, 4.9, .4)))


# ---------------------------------------------------------------- Get started

PCB = YELLOW                          # a Cheap Yellow Display is yellow
PCB_EDGE = over(INK, YELLOW, .25)
SILVER = (196, 200, 208)
TILES = (PINK, TEAL, INDIGO, GREEN, (242, 169, 0), (91, 42, 134))


def screen_tiles(c, box, k=1.0):
    """The launcher, as six coloured tiles: what Braino looks like at a glance."""
    x0, y0, x1, y1 = box
    gw, gh = (x1 - x0 - 16) / 3, (y1 - y0 - 12) / 2
    for i, col in enumerate(TILES):
        tx = x0 + 4 + (i % 3) * (gw + 4)
        ty = y0 + 4 + (i // 3) * (gh + 4)
        c.rrect((tx, ty, tx + gw, ty + gh), 5, fade(col, k, INK))


def cyd(c, center, w=200, h=150, side="front", squash=1.0, screen=None):
    """The board, front (screen) or back (the ESP32 and the USB socket).
    squash < 1 narrows it, for the flip."""
    x, y = center
    hw = w / 2 * max(squash, .02)
    c.rrect((x - hw, y - h / 2, x + hw, y + h / 2), 12, PCB, PCB_EDGE, 2)
    if hw < 14:
        return
    sx = hw / (w / 2)
    if side == "front":
        box = (x - hw + 14 * sx, y - h / 2 + 14, x + hw - 30 * sx, y + h / 2 - 14)
        c.rrect(box, 6, INK)
        if screen == "tiles" and squash > .6:
            screen_tiles(c, (box[0] + 6, box[1] + 6, box[2] - 6, box[3] - 6))
        elif screen and squash > .6:
            c.text(((box[0] + box[2]) / 2, (box[1] + box[3]) / 2), screen, 22,
                   YELLOW, True)
    else:
        mw, mh = w * .42 * sx, h * .5
        mod = (x - mw / 2 - 10 * sx, y - mh / 2 - 8, x + mw / 2 - 10 * sx, y + mh / 2 - 8)
        c.rrect(mod, 4, SILVER, over(INK, SILVER, .4), 2)
        if squash > .6:
            c.text(((mod[0] + mod[2]) / 2, (mod[1] + mod[3]) / 2), "ESP32", 20,
                   INK, True)
        usb = (x - 18 * sx, y + h / 2 - 12, x + 18 * sx, y + h / 2 + 4)
        c.rrect(usb, 4, SILVER, over(INK, SILVER, .4), 2)
        for i in range(3):
            px = x + hw - 26 * sx
            c.rrect((px, y - 40 + i * 22, px + 12 * sx, y - 30 + i * 22), 2, INK)


def scene_board(c, t):
    # Flip front, back, front in the middle; then front and back side by side.
    split = phase(t, 3.6, .8)
    if split < 1:
        angle = clamp((t - .9) / 2.4) * 2 * math.pi        # one full turn
        cos = math.cos(angle)
        side = "front" if cos >= 0 else "back"
        pos = lerp_pt((320, 160), (176, 160), split)
        cyd(c, pos, side=side, squash=abs(cos), screen="tiles")
    else:
        cyd(c, (176, 160), side="front", screen="tiles")
    if split > 0:
        cyd(c, (464, 160), side="back", squash=split)
        k = phase(t, 4.2, .5)
        c.text((176, 262), "the touchscreen", 21, fade(FG, k), True)
        c.text((464, 262), "the computer, ESP32", 21, fade(FG, k), True)
        c.text((464, 290), "already on the back", 19, fade(MUTED, k))
    nk = phase(t, 4.8, .5)
    if nk > 0:
        check(c, (210, 330), 20, fade(SOFT_GREEN, nk), 5)
        c.text((230, 330), "nothing to solder or wire", 21, fade(SOFT_GREEN, nk),
               True, anchor="lm")


def laptop(c, center, screen=None, screen_color=FG):
    x, y = center
    c.rrect((x - 110, y - 80, x + 110, y + 50), 12, PANEL, LINE, 2)
    c.rrect((x - 98, y - 68, x + 98, y + 38), 6, INK)
    c.rrect((x - 136, y + 50, x + 136, y + 64), 7, LINE)
    if screen:
        lines = screen if isinstance(screen, (list, tuple)) else [screen]
        for i, s in enumerate(lines):
            c.text((x, y - 15 + (i - (len(lines) - 1) / 2) * 30), s, 21,
                   screen_color, True)


def scene_plug(c, t):
    data = t > 3.4
    swap = phase(t, 3.0, .4)
    found = phase(t, 4.4, .3)
    if not data:
        laptop(c, (150, 130), ["no board", "found"], SOFT_PINK if t > 1.6 else MUTED)
    else:
        laptop(c, (150, 130), ["board", "found"] if found > .5 else None,
               SOFT_GREEN)
    cyd(c, (530, 130), w=160, h=120, screen="tiles" if t > .9 else None)

    a, b = (260, 150), (450, 150)
    c.line([a, b], over(PINK, BG, 1 - swap) if not data else SOFT_GREEN, 5)
    if not data:
        for i in range(3):
            pos = (t * .8 + i / 3) % 1
            c.circle(lerp_pt((272, 150), (438, 150), pos), 7, YELLOW)
        c.text((355, 212), "charge-only:", 20,
               fade(SOFT_PINK, phase(t, 1.6, .4)), True)
        c.text((355, 240), "power, no data", 20,
               fade(SOFT_PINK, phase(t, 1.6, .4)), True)
    else:
        for i in range(3):
            pos = (t * .8 + i / 3) % 1
            c.circle(lerp_pt((272, 140), (438, 140), pos), 7, YELLOW)
            c.circle(lerp_pt((438, 160), (272, 160), pos), 7, TEAL)
        c.text((355, 212), "data cable:", 20, SOFT_GREEN, True)
        c.text((355, 240), "both ways", 20, SOFT_GREEN, True)

    fk = phase(t, 5.2, .5)
    if fk > 0:
        struck_chip(c, (196, 316), "charge-only cable", fk)
        w = c.text_w("data cable", 20) + 50
        x, y = 454, 316
        c.rrect((x - w / 2, y - 19, x + w / 2, y + 19), 19, PANEL,
                fade(SOFT_GREEN, fk), 2)
        check(c, (x - w / 2 + 20, y), 14, fade(SOFT_GREEN, fk), 3)
        c.text((x - w / 2 + 34, y + 1), "data cable", 20, fade(FG, fk), anchor="lm")


def scene_install(c, t):
    win = (14, 28, 360, 300)
    c.rrect(win, 14, PANEL, LINE, 2)
    for i, col in enumerate((PINK, YELLOW, GREEN)):
        c.circle((36 + i * 18, 52), 5, col)
    c.rrect((96, 38, 346, 66), 14, INK)
    c.text((112, 52), "Chrome or Edge", 19, MUTED, anchor="lm")

    pressed = 0.8 <= t <= 1.1
    c.rrect((90, 96, 284, 142), 23, over(INK, YELLOW, .25) if pressed else YELLOW)
    c.text((187, 119), "Install", 23, INK, True)
    if t < 1.3:
        cx, cy = lerp_pt((320, 220), (210, 128), phase(t, .1, .7))
        c.d.polygon([(cx * S, cy * S), ((cx + 0) * S, (cy + 26) * S),
                     ((cx + 7) * S, (cy + 20) * S), ((cx + 18) * S, (cy + 20) * S)],
                    fill=FG)

    prog = clamp((t - 1.3) / 3.2)
    if t > 1.3:
        c.rrect((40, 178, 334, 202), 12, INK)
        c.rrect((40, 178, 40 + 294 * prog, 202), 12, YELLOW)
        label = "about a minute" if prog < 1 else "done"
        c.text((187, 232), label, 21, FG if prog < 1 else SOFT_GREEN, True)
        if prog >= 1:
            check(c, (130, 232), 18, SOFT_GREEN, 4)

    c.line([(360, 200), (420, 200)], MUTED, 4)
    boot = phase(t, 4.6, .4)
    if boot <= 0:
        screen = None
    elif t < 5.4:
        screen = "Braino!"
    else:
        screen = "tiles"
    cyd(c, (518, 170), w=196, h=148, screen=screen)
    c.text((518, 268), "boots into Braino", 20, fade(FG, phase(t, 5.4, .4)), True)

    pk = phase(t, 5.8, .5)
    if pk > 0:
        struck_chip(c, (187, 334), "phone or tablet", pk)


def speaker_drum(c, center, r=46):
    x, y = center
    c.circle((x, y), r, PANEL, LINE, 3)
    c.circle((x, y), r * .62, over(FG, PANEL, .12), LINE, 2)
    c.circle((x, y), r * .22, MUTED)


def scene_speaker(c, t):
    cyd(c, (200, 150), w=260, h=190, side="back")
    sock = (300, 202)
    c.rrect((sock[0] - 22, sock[1] - 12, sock[0] + 22, sock[1] + 12), 4, FG,
            over(INK, FG, .4), 2)
    c.text((sock[0] - 30, sock[1]), "SPK", 19, INK, True, anchor="rm")

    plug_in = phase(t, .5, 1.6)
    plug = lerp_pt((450, 290), (sock[0] - 16, sock[1]), plug_in)
    drum = (490, 136)
    c.line([(drum[0] - 30, drum[1] + 36), (plug[0] + 40, plug[1] + 4)],
           (60, 60, 60), 5)
    c.line([(drum[0] - 26, drum[1] + 40), (plug[0] + 40, plug[1] - 4)], PINK, 4)
    c.rrect((plug[0] - 6, plug[1] - 10, plug[0] + 40, plug[1] + 10), 3, FG,
            over(INK, FG, .4), 2)
    speaker_drum(c, drum)

    sound = phase(t, 2.3, .4)
    waves(c, (drum[0] + 40, drum[1]), t, YELLOW, reach=96, start=-50, end=50,
          k=sound)
    c.text((200, 290), "two pins, 1.25 mm", 21, fade(FG, phase(t, 2.3, .4)), True)
    c.text((200, 322), "none? it plays silently", 20, fade(MUTED, phase(t, 3.2, .4)))


def scene_case(c, t):
    come = phase(t, .6, 2.2)
    centre = (230, 172)
    back = lerp_pt((150, 236), centre, come)
    board = lerp_pt((230, 172), centre, come)
    front = lerp_pt((310, 108), centre, come)
    w, h = 250, 186
    bx, by = back
    c.rrect((bx - w / 2 - 12, by - h / 2 - 12, bx + w / 2 + 12, by + h / 2 + 12),
            22, over(TEAL, BG, .7), over(FG, TEAL, .2), 2)
    cyd(c, board, w=w, h=h, screen="tiles")
    fx, fy = front
    frame = over(TEAL, BG, .9)
    m = 12
    outer = (fx - w / 2 - m, fy - h / 2 - m, fx + w / 2 + m, fy + h / 2 + m)
    win = (fx - w / 2 + 14, fy - h / 2 + 14, fx + w / 2 - 30, fy + h / 2 - 14)
    for box in ((outer[0], outer[1], outer[2], win[1]),
                (outer[0], win[3], outer[2], outer[3]),
                (outer[0], outer[1], win[0], outer[3]),
                (win[2], outer[1], outer[2], outer[3])):
        c.rrect(box, 0, frame)
    c.rrect(outer, 22, None, over(FG, TEAL, .25), 2)

    labels = (("no screws", 3.2), ("no supports", 3.6), ("2.8, 3.2 and 4-inch", 4.0))
    for i, (s, at) in enumerate(labels):
        k = phase(t, at, .4)
        if k > 0:
            y = 112 + i * 52
            check(c, (424, y), 18, fade(SOFT_GREEN, k), 4)
            c.text((444, y), s, 21, fade(FG, k), i < 2, anchor="lm")
    c.text((520, 290), "optional", 20, fade(MUTED, phase(t, 4.4, .4)))


def battery(c, center, level):
    x, y = center
    c.rrect((x - 80, y - 46, x + 80, y + 46), 12, PANEL, LINE, 2)
    c.rrect((x - 68, y - 34, x - 68 + 136 * level, y + 34), 8,
            over(SOFT_GREEN, PANEL, .8))
    c.text((x, y), "3.7 V", 22, FG, True)


def scene_battery(c, t):
    # The socket on the board, with its + and - marks.
    c.rrect((24, 60, 300, 300), 18, PCB, PCB_EDGE, 2)
    sock = (210, 180)
    c.rrect((sock[0] - 22, sock[1] - 40, sock[0] + 22, sock[1] + 40), 5, FG,
            over(INK, FG, .4), 2)
    c.text((sock[0] - 50, sock[1] - 20), "+", 30, INK, True)
    c.text((sock[0] - 50, sock[1] + 20), "−", 30, INK, True)

    wrong = t < 3.0
    if wrong:
        come = phase(t, .3, 1.0) * (1 - phase(t, 2.2, .6))
        stop = 64                    # never reaches the socket
    else:
        come = phase(t, 3.2, 1.0)
        stop = 26
    px = lerp(420, sock[0] + stop, come)
    top_col, bottom_col = ((40, 40, 40), (214, 46, 46)) if wrong else (
        (214, 46, 46), (40, 40, 40))
    cell = (520, 180)
    c.line([(px + 22, sock[1] - 14), (cell[0] - 80, cell[1] - 14)], top_col, 6)
    c.line([(px + 22, sock[1] + 14), (cell[0] - 80, cell[1] + 14)], bottom_col, 6)
    c.rrect((px - 4, sock[1] - 30, px + 26, sock[1] + 30), 4, FG,
            over(INK, FG, .4), 2)

    level = .25 + .7 * phase(t, 5.6, 1.8)
    battery(c, cell, level)

    if wrong and t > 1.1:
        k = phase(t, 1.1, .3) * (1 - phase(t, 2.6, .3))
        cross(c, (380, 110), 28, fade(PINK, k), 6)
        c.text((404, 110), "red to −: stop", 21, fade(SOFT_PINK, k), True,
               anchor="lm")
    if not wrong:
        k = phase(t, 4.2, .4)
        if k > 0:
            check(c, (380, 110), 26, fade(SOFT_GREEN, k), 6)
            c.text((402, 110), "red wire to +", 21, fade(SOFT_GREEN, k), True,
                   anchor="lm")
        ck = phase(t, 5.2, .4)
        c.text((520, 262), "charges over USB", 20, fade(FG, ck), True)
    c.text((162, 330), "check before plugging in", 20,
           fade(YELLOW, phase(t, .2, .4)), True)


def handheld(c, center, w=150, h=220, screen=None, k=1.0):
    """A portrait retro handheld: screen on top, d-pad, four face buttons and a
    stick ringed with light below. The RG40XX V's shape, drawn as an outline
    in the page's palette rather than as a picture of it."""
    x, y = center
    x0, y0, x1, y1 = x - w / 2, y - h / 2, x + w / 2, y + h / 2
    c.rrect((x0, y0, x1, y1), 16, PANEL, LINE, 2)
    sb = (x0 + 12, y0 + 12, x1 - 12, y0 + 12 + (w - 24) * .78)
    c.rrect(sb, 6, INK)
    if screen == "tiles":
        screen_tiles(c, (sb[0] + 5, sb[1] + 5, sb[2] - 5, sb[3] - 5), k)
    elif screen:
        c.text(((sb[0] + sb[2]) / 2, (sb[1] + sb[3]) / 2), screen, 20,
               fade(YELLOW, k, INK), True)
    py = sb[3] + (y1 - sb[3]) * .32
    dx = x0 + w * .27
    c.rrect((dx - 15, py - 5, dx + 15, py + 5), 3, LINE)
    c.rrect((dx - 5, py - 15, dx + 5, py + 15), 3, LINE)
    bx = x1 - w * .27
    for (ox, oy), col in zip(((0, -11), (11, 0), (0, 11), (-11, 0)),
                             (INDIGO, PINK, YELLOW, GREEN)):
        c.circle((bx + ox, py + oy), 5, col)
    sy = sb[3] + (y1 - sb[3]) * .72
    c.circle((dx + 4, sy), 14, None, TEAL, 3)
    c.circle((dx + 4, sy), 8, LINE)


def sdcard(c, center, w=58, h=76, fill=SILVER, label=None):
    """A microSD card, with its cut corner, upright."""
    x, y = center
    x0, y0, x1, y1 = x - w / 2, y - h / 2, x + w / 2, y + h / 2
    cut = w * .28
    pts = [(x0, y0 + cut), (x0 + cut, y0), (x1, y0), (x1, y1), (x0, y1)]
    c.d.polygon([(px * S, py * S) for px, py in pts], fill=fill,
                outline=over(INK, fill, .4))
    for i in range(4):
        gx = x0 + w * .22 + i * w * .17
        c.rrect((gx, y0 + 6, gx + w * .1, y0 + 18), 1, over(INK, fill, .5))
    if label:
        c.rrect((x0 + 6, y + 2, x1 - 6, y1 - 8), 4, YELLOW)
        c.text((x, (y + 2 + y1 - 8) / 2), label, 13, INK, True)


def scene_handheld_get(c, t):
    hk = phase(t, .2, .6)
    handheld(c, (196, 160), screen=None, k=hk)
    c.text((196, 300), "Anbernic RG40XX V", 21, fade(FG, phase(t, .6, .4)), True)
    sk = phase(t, 1.6, .6)
    if sk > 0:
        sy = lerp(110, 150, sk)
        sdcard(c, (452, sy), w=70, h=92)
        c.text((452, 236), "a microSD card", 21, fade(FG, sk), True)
        c.text((452, 264), "1 GB or more", 19, fade(MUTED, sk))
    c.text((322, 160), "+", 34, fade(MUTED, phase(t, 1.2, .4)), True)
    nk = phase(t, 3.2, .5)
    if nk > 0:
        check(c, (196, 334), 18, fade(SOFT_GREEN, nk), 4)
        c.text((214, 334), "nothing to solder", 20,
               fade(SOFT_GREEN, nk), True, anchor="lm")


def scene_handheld_write(c, t):
    laptop(c, (180, 136))
    c.text((180, 98), "braino-rg40xxv.img", 18, YELLOW, True, mono=True)
    c.text((180, 124), "17 MB", 18, MUTED)
    prog = clamp((t - 1.0) / 3.0)
    c.rrect((110, 146, 250, 160), 7, PANEL)
    if prog > 0:
        c.rrect((110, 146, 110 + 140 * prog, 160), 7, YELLOW)
    c.line([(316, 150), (408, 150)], MUTED, 4)
    for i in range(3):
        if 0 < prog < 1:
            pos = (t * .9 + i / 3) % 1
            c.circle(lerp_pt((326, 150), (398, 150), pos), 6, YELLOW)
    c.rrect((416, 104, 520, 196), 12, PANEL, LINE, 2)
    sdcard(c, (468, 150), w=50, h=66, label="Braino" if prog >= 1 else None)
    c.text((468, 226), "the card", 20, MUTED)
    dk = phase(t, 4.1, .4)
    if dk > 0:
        check(c, (130, 226), 18, fade(SOFT_GREEN, dk), 4)
        c.text((150, 226), "written", 21, fade(SOFT_GREEN, dk), True, anchor="lm")
    wk = phase(t, 4.8, .5)
    if wk > 0:
        c.text((320, 312), "writing replaces everything on the card", 20,
               fade(YELLOW, wk), True)


def scene_handheld_boot(c, t):
    ins = phase(t, .4, 1.2)
    boot = phase(t, 2.0, .4)
    if boot <= 0:
        screen = None
    elif t < 2.8:
        screen = "Braino!"
    else:
        screen = "tiles"
    # The card goes into the slot in the middle of the left edge, lying on
    # its side, and is drawn first so that the case covers what is inside.
    cx = lerp(150, 236, ins)
    cy = 170
    if ins < 1:
        x0, y0, x1, y1 = cx - 30, cy - 22, cx + 30, cy + 22
        cut = 12
        pts = [(x0, y0), (x1 - cut, y0), (x1, y0 + cut), (x1, y1), (x0, y1)]
        c.d.polygon([(px * S, py * S) for px, py in pts], fill=SILVER,
                    outline=over(INK, SILVER, .4))
        c.rrect((x0 + 6, y0 + 7, x0 + 40, y1 - 7), 4, YELLOW)
        c.text((x0 + 23, cy), "Braino", 11, INK, True)
    handheld(c, (320, 170), w=170, h=250, screen=screen,
             k=phase(t, 2.0, .3) if t < 2.8 else phase(t, 2.8, .3))
    c.rrect((233, 158, 237, 182), 2, INK)
    nk = phase(t, 3.6, .5)
    if nk > 0:
        c.text((130, 150), "nothing on", 20, fade(MUTED, nk), True)
        c.text((130, 176), "the screen first", 20, fade(MUTED, nk), True)
        c.text((510, 150), "then Braino,", 20, fade(FG, nk), True)
        c.text((510, 176), "and nothing else", 20, fade(FG, nk), True)
        check(c, (446, 214), 16, fade(SOFT_GREEN, nk), 4)
        c.text((464, 214), "no menu", 19, fade(SOFT_GREEN, nk), True, anchor="lm")

def pi_board(c, center, w=150, h=70, turned=False):
    """A Raspberry Pi Zero, flat and seen from the top, with everything where
    the board has it: the two rows of pin holes along one long edge, a
    mounting hole in each corner, the card slot at the left end, the
    processor, and on the other long edge the mini HDMI socket at the left
    and the two USB sockets at the right (the right-hand one is the power's),
    with the camera socket at the right end. `turned` draws it with the
    sockets' edge up, for a board sitting under what it is plugged into. An
    outline in the page's palette, like the other devices here. Returns where
    a cable meets the HDMI socket and the power socket."""
    x, y = center
    x0, x1 = x - w / 2, x + w / 2
    u = w / 150.0
    s = -1 if turned else 1

    def Y(dy):
        return y + s * dy

    def box(xa, dya, xb, dyb, r, fill, outline=None, width=2):
        ya, yb = sorted((Y(dya), Y(dyb)))
        c.rrect((xa, ya, xb, yb), r, fill, outline, width)

    edge = over(INK, GREEN, .45)
    metal = over(INK, SILVER, .4)
    box(x0, -h / 2, x1, h / 2, 8 * u, GREEN, edge)
    for cx in (x0 + 8 * u, x1 - 8 * u):
        for dy in (-h / 2 + 8 * u, h / 2 - 8 * u):
            c.circle((cx, Y(dy)), 4.6 * u, YELLOW)
            c.circle((cx, Y(dy)), 2.2 * u, BG)
    for row in range(2):
        for i in range(16):
            c.circle((x0 + 21 * u + i * (w - 42 * u) / 15, Y(-h / 2 + (6 + row * 7) * u)),
                     1.7 * u, YELLOW)
    box(x0 + 4 * u, -13 * u, x0 + 30 * u, 10 * u, 2, SILVER, metal)
    box(x - 26 * u, -9 * u, x + 2 * u, 17 * u, 2, INK)
    box(x1 - 13 * u, -16 * u, x1 - 3 * u, 16 * u, 2, INK)
    hdmi_x, usb_x, power_x = x0 + 34 * u, x + 22 * u, x + 48 * u
    box(hdmi_x - 12 * u, h / 2 - 12 * u, hdmi_x + 12 * u, h / 2 + 3 * u, 2, SILVER, metal)
    for sx in (usb_x, power_x):
        box(sx - 8 * u, h / 2 - 9 * u, sx + 8 * u, h / 2 + 3 * u, 2, SILVER, metal)
    return (hdmi_x, Y(h / 2 + 3 * u)), (power_x, Y(h / 2 + 3 * u))


def tv(c, center, w=240, h=150, screen=None, k=1.0):
    """A television on its stand, the screen dark, saying a word, or showing
    the launcher's tiles."""
    x, y = center
    x0, y0, x1, y1 = x - w / 2, y - h / 2, x + w / 2, y + h / 2
    c.rrect((x0, y0, x1, y1), 8, PANEL, LINE, 2)
    sb = (x0 + 8, y0 + 8, x1 - 8, y1 - 8)
    c.rrect(sb, 4, INK)
    c.rrect((x - 5, y1, x + 5, y1 + 12), 2, LINE)
    c.rrect((x - 44, y1 + 12, x + 44, y1 + 18), 3, LINE)
    if screen == "tiles":
        screen_tiles(c, (sb[0] + 10, sb[1] + 8, sb[2] - 10, sb[3] - 8), k)
    elif screen:
        c.text(((sb[0] + sb[2]) / 2, (sb[1] + sb[3]) / 2), screen, 30,
               fade(YELLOW, k, INK), True)


def phone(c, center, w=62, h=112, k=1.0):
    """A phone held upright, showing the remote: a ring of arrows and a row of
    buttons under it."""
    x, y = center
    x0, y0, x1, y1 = x - w / 2, y - h / 2, x + w / 2, y + h / 2
    c.rrect((x0, y0, x1, y1), 10, fade(PANEL, k), fade(LINE, k), 2)
    c.rrect((x0 + 5, y0 + 8, x1 - 5, y1 - 8), 5, fade(INK, k))
    c.circle((x, y - 12), 19, None, fade(TEAL, k), 3)
    c.circle((x, y - 12), 7, fade(YELLOW, k))
    for i, col in enumerate((INDIGO, PINK, GREEN)):
        c.circle((x - 16 + i * 16, y + 30), 5, fade(col, k))


def scene_pi_get(c, t):
    pk = phase(t, .2, .6)
    if pk > 0:
        pi_board(c, (124, lerp(120, 150, pk)))
        c.text((124, 226), "Raspberry Pi", 21, fade(FG, pk), True)
        c.text((124, 254), "Zero W or Zero 2 W", 19, fade(MUTED, pk))
    c.text((228, 150), "+", 34, fade(MUTED, phase(t, 1.0, .4)), True)
    sk = phase(t, 1.4, .6)
    if sk > 0:
        sdcard(c, (300, lerp(110, 150, sk)), w=62, h=82)
        c.text((300, 226), "a microSD card", 21, fade(FG, sk), True)
        c.text((300, 254), "1 GB or more", 19, fade(MUTED, sk))
    c.text((384, 150), "+", 34, fade(MUTED, phase(t, 2.2, .4)), True)
    tk = phase(t, 2.6, .6)
    if tk > 0:
        tv(c, (510, lerp(110, 142, tk)), w=180, h=112)
        c.text((510, 226), "a TV with HDMI", 21, fade(FG, tk), True)
        c.text((510, 254), "and its cable", 19, fade(MUTED, tk))
    wk = phase(t, 3.4, .5)
    if wk > 0:
        c.text((320, 298), "power: a USB cable, the TV's own socket will do",
               20, fade(FG, wk))
    nk = phase(t, 4.2, .5)
    if nk > 0:
        check(c, (224, 334), 18, fade(SOFT_GREEN, nk), 4)
        c.text((242, 334), "nothing to solder", 20, fade(SOFT_GREEN, nk), True,
               anchor="lm")


def scene_pi_write(c, t):
    laptop(c, (180, 136))
    c.text((180, 98), "braino-rpizerow.img", 17, YELLOW, True, mono=True)
    c.text((180, 124), "or rpizero2w", 17, MUTED)
    prog = clamp((t - 1.0) / 3.0)
    c.rrect((110, 146, 250, 160), 7, PANEL)
    if prog > 0:
        c.rrect((110, 146, 110 + 140 * prog, 160), 7, YELLOW)
    c.line([(316, 150), (408, 150)], MUTED, 4)
    for i in range(3):
        if 0 < prog < 1:
            pos = (t * .9 + i / 3) % 1
            c.circle(lerp_pt((326, 150), (398, 150), pos), 6, YELLOW)
    c.rrect((416, 104, 520, 196), 12, PANEL, LINE, 2)
    sdcard(c, (468, 150), w=50, h=66, label="Braino" if prog >= 1 else None)
    c.text((468, 226), "the card", 20, MUTED)
    dk = phase(t, 4.1, .4)
    if dk > 0:
        check(c, (130, 226), 18, fade(SOFT_GREEN, dk), 4)
        c.text((150, 226), "written", 21, fade(SOFT_GREEN, dk), True, anchor="lm")
    wk = phase(t, 4.8, .5)
    if wk > 0:
        c.text((320, 312), "pick the image for your board", 20, fade(YELLOW, wk), True)


def scene_pi_boot(c, t):
    boot = phase(t, 1.6, .4)
    if boot <= 0:
        screen = None
    elif t < 2.6:
        screen = "Braino!"
    else:
        screen = "tiles"
    tv(c, (250, 132), w=300, h=188, screen=screen,
       k=phase(t, 1.6, .3) if t < 2.6 else phase(t, 2.6, .3))
    # The Pi under the TV, its sockets' edge towards it, on its two cables:
    # the picture from the HDMI socket, the power into the right-hand one.
    hdmi, power = pi_board(c, (250, 296), w=130, h=52, turned=True)
    c.line([(hdmi[0], 226), hdmi], MUTED, 3)
    c.line([(power[0], 226), power], YELLOW, 3)
    ck = phase(t, .3, .5)
    c.text((hdmi[0] - 10, 246), "HDMI", 19, fade(MUTED, ck), True, anchor="rm")
    c.text((power[0] + 10, 246), "USB power", 19, fade(YELLOW, ck), True, anchor="lm")
    pk = phase(t, 3.4, .5)
    if pk > 0:
        phone(c, (520, 150), k=pk)
        for i in range(3):
            pos = (t * .8 + i / 3) % 1
            c.circle(lerp_pt((482, 150), (410, 140), pos), 4, fade(YELLOW, pk))
        c.text((520, 232), "a phone is", 20, fade(FG, pk), True)
        c.text((520, 258), "the remote", 20, fade(FG, pk), True)
    nk = phase(t, 4.4, .5)
    if nk > 0:
        check(c, (446, 312), 16, fade(SOFT_GREEN, nk), 4)
        c.text((464, 312), "no app to install", 19, fade(SOFT_GREEN, nk), True,
               anchor="lm")


def attaky_deck(c, center, s=1.0, screen=None, k=1.0):
    """The Attaky Cyber Deck Plus: a screen over a gamepad over a keyboard, in
    Attaky's yellow. s scales it; at 1 it is 144 by 250."""
    x, y = center

    def P(dx, dy):
        return (x + dx * s, y + dy * s)

    def R(a, b, r, fill, outline=None, width=2):
        (x0, y0), (x1, y1) = P(*a), P(*b)
        c.rrect((x0, y0, x1, y1), r * s, fill, outline, width)

    deck = over(YELLOW, BG, .85)
    R((-72, -125), (72, 125), 10, deck, over(INK, YELLOW, .3))
    R((-60, -113), (46, -37), 5, INK)
    for i in range(4):
        R((52, -107 + i * 17), (64, -95 + i * 17), 3, FG)
    sb = P(-60, -113) + P(46, -37)
    if screen == "tiles":
        screen_tiles(c, (sb[0] + 4 * s, sb[1] + 4 * s, sb[2] - 4 * s, sb[3] - 4 * s), k)
    elif screen:
        c.text(((sb[0] + sb[2]) / 2, (sb[1] + sb[3]) / 2), screen, int(16 * s) or 12,
               fade(YELLOW, k, INK), True)
    c.line([P(-66, -27), P(66, -27)], over(INK, YELLOW, .3), 2)
    R((-42, -7), (-16, 1), 3, FG)
    R((-33, -16), (-25, 10), 3, FG)
    for ox, oy in ((0, -10), (10, 0), (0, 10), (-10, 0)):
        c.circle(P(32 + ox, -3 + oy), 5 * s, FG)
    c.line([P(-66, 21), P(66, 21)], over(INK, YELLOW, .3), 2)
    for r in range(4):
        for col in range(8):
            R((-58 + col * 14.8, 31 + r * 22), (-46 + col * 14.8, 48 + r * 22), 3, FG)


def scene_attaky_plug(c, t):
    found = phase(t, 2.6, .3)
    laptop(c, (150, 130), ["deck", "found"] if found > .5 else None, SOFT_GREEN)
    attaky_deck(c, (530, 160), .92,
                screen=None)
    c.line([(260, 150), (462, 150)], SOFT_GREEN, 5)
    for i in range(3):
        pos = (t * .8 + i / 3) % 1
        c.circle(lerp_pt((272, 140), (450, 140), pos), 7, YELLOW)
        c.circle(lerp_pt((450, 160), (272, 160), pos), 7, TEAL)
    c.text((360, 212), "data cable:", 20, SOFT_GREEN, True)
    c.text((360, 240), "both ways", 20, SOFT_GREEN, True)
    c.text((530, 312), "USB-C on the Core", 19, fade(MUTED, phase(t, 1.0, .4)))


def scene_privacy_handheld(c, t):
    # The handheld, with its card: Braino and Linux, nothing else.
    handheld(c, (120, 165), w=150, h=230, screen="tiles", k=phase(t, .2, .4))
    ck = phase(t, .6, .5)
    c.text((260, 52), "on the card", 21, fade(YELLOW, ck), True, anchor="lm")
    for i, s in enumerate(("Braino and Linux,", "nothing else")):
        c.text((260, 84 + i * 26), s, 20, fade(FG, ck), anchor="lm")
    sk = phase(t, 1.6, .5)
    if sk > 0:
        for i, s in enumerate(("no shell", "no login")):
            struck_chip(c, (330, 160 + i * 46), s, sk)
    lk = phase(t, 2.6, .5)
    if lk > 0:
        c.text((460, 52), "sealed on it", 21, fade(YELLOW, lk), True, anchor="lm")
        for i, s in enumerate(("Wi-Fi password", "administrator PIN")):
            c.text((460, 84 + i * 26), s, 20, fade(FG, lk), anchor="lm")
    rk = phase(t, 3.6, .5)
    if rk > 0:
        c.text((460, 170), "what leaves", 21, fade(YELLOW, rk), True, anchor="lm")
        for i, s in enumerate(("Braino’s own", "four requests,", "nothing more")):
            c.text((460, 202 + i * 26), s, 20, fade(FG, rk), anchor="lm")
        check(c, (440, 254), 16, fade(SOFT_GREEN, rk), 4)


SCENES = (
    ("privacy-wifi", 9.4, scene_wifi),
    ("privacy-ble", 6.0, scene_ble),
    ("privacy-nearby", 6.5, scene_nearby),
    ("privacy-games", 6.0, scene_games),
    ("privacy-poke", 6.0, scene_poke),
    ("privacy-names", 6.0, scene_names),
    ("privacy-scores", 5.0, scene_scores),
    ("privacy-page", 6.0, scene_page),
    ("privacy-handheld", 5.4, scene_privacy_handheld),
    ("start-board", 6.0, scene_board),
    ("start-plug", 7.0, scene_plug),
    ("start-install", 7.0, scene_install),
    ("start-speaker", 5.0, scene_speaker),
    ("start-case", 5.4, scene_case),
    ("start-battery", 8.0, scene_battery),
    ("start-handheld-get", 5.0, scene_handheld_get),
    ("start-handheld-write", 6.4, scene_handheld_write),
    ("start-handheld-boot", 5.2, scene_handheld_boot),
    ("start-attaky-plug", 5.0, scene_attaky_plug),
    ("start-pi-get", 5.6, scene_pi_get),
    ("start-pi-write", 6.4, scene_pi_write),
    ("start-pi-boot", 6.0, scene_pi_boot),
)


def render(seconds, draw):
    frames = []
    count = int(seconds * FPS) + 1
    for i in range(count):
        c = Canvas()
        draw(c, i / FPS)
        frames.append(c.done())
    return frames


def write(name, frames):
    # One palette for the whole animation, from a sample of its frames, so the
    # colours hold still while things move.
    sample = frames[::max(1, len(frames) // 8)] + [frames[-1]]
    strip = Image.new("RGB", (W, H * len(sample)))
    for i, frame in enumerate(sample):
        strip.paste(frame, (0, H * i))
    palette = strip.quantize(colors=128, method=Image.Quantize.MEDIANCUT)
    gif = [f.quantize(palette=palette, dither=Image.Dither.NONE) for f in frames]
    durations = [round(1000 / FPS)] * (len(gif) - 1) + [HOLD_MS]
    gif, durations = gif_timing.prepare(gif, durations)
    gif_path = os.path.join(OUT, "%s.gif" % name)
    gif[0].save(gif_path, save_all=True, append_images=gif[1:], loop=0,
                duration=durations, disposal=1, optimize=False)
    gif_timing.check(gif_path)
    png_path = os.path.join(OUT, "%s.png" % name)
    frames[-1].quantize(colors=128).save(png_path, optimize=True)
    return os.path.getsize(gif_path), os.path.getsize(png_path)


def main():
    wanted = set(sys.argv[1:])
    total = 0
    for name, seconds, draw in SCENES:
        if wanted and name not in wanted:
            continue
        DRAWN.clear()
        frames = render(seconds, draw)
        bad = sorted({t for t in DRAWN for f in FORBIDDEN if f in t})
        if bad:
            sys.exit("gen_site_anims.py: %s draws %s -- no animation may show %s"
                     % (name, ", ".join(repr(b) for b in bad), " or ".join(FORBIDDEN)))
        gif, png = write(name, frames)
        total += gif + png
        print("%-15s %4d KB gif  %3d KB png" % (name, gif // 1024, png // 1024))
    print("total %d KB" % (total // 1024))


if __name__ == "__main__":
    main()
