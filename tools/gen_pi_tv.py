#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The Raspberry Pi on a television, for the site's line-up: devices-lineup5.jpg.

The Pi has no screen of its own, so the line-up of platforms under "One
console. Multiple platforms." shows it the way it is used: beside a
television showing Braino's home screen, on an HDMI cable and a second one
from the television's USB socket for its power. Its device card shows the
board alone (device-pi-zero.jpg, a photograph, not made here). The
television is an LG OLED evo G5 (55 inches, 2025), the kind of set the Pi
has been tested on, drawn at the angle and in the outline of Dennis S.
Hurd's photograph of one. Two commands, because the frame on its screen
comes from the PC build and that needs Linux:

    python3 tools/gen_pi_tv.py frame build/host/braino
        Linux or WSL, after building host/ as walk_test.py wants it
        (-DBRAINO_TEST_HOOKS=ON). Starts the program at 1280x720,
        goes through the first-time setup as tools/gen_tv_screens.py does,
        goes home and writes the launcher to tools/lineup/tv-launcher.png.
        Retake it when the launcher changes.

    python tools/gen_pi_tv.py
        Any machine with Pillow. Draws the set in the photograph's
        perspective -- its metal rim, the black border round the picture,
        its stand -- puts that frame inside the border, runs the two cables to
        the Pi beside it, and writes site/assets/devices-lineup5.jpg:
        tools/poster-devices-lineup3.jpg with the television beside it.

The set is drawn rather than cut out of the photograph because the
photograph's rim catches the window it stands by, and cut out onto black it
read as a ragged sheet with nothing round the picture. What is drawn is laid
out in millimetres on the set's own face and taken into the picture through
the photograph's perspective, so the border is thicker at the bottom than
the top, as reviewers measure the G5's, and it foreshortens with the set.

The sources, in tools/lineup/:
    lg-oled-g5-hurd.jpg  Dennis S. Hurd's photograph, CC BY 4.0, from
                         https://www.flickr.com/photos/dennissylvesterhurd/55191445713/
                         (the 2048x1152 size, unchanged). NOTICE.md credits
                         it. OUTER below was measured on it.
    pi-zero-2w.png       the Raspberry Pi Zero 2 W, already cut out of Anil
                         Oztas's photograph (CC BY 4.0, NOTICE.md) onto black.
    tv-launcher.png      the PC build's own frame, from `frame` above.

Look at the picture after running this, at a desktop's width and a
phone's.
"""

from __future__ import annotations

import argparse
import math
import importlib.util
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "tools" / "lineup"
PHOTO = SRC / "lg-oled-g5-hurd.jpg"
PI = SRC / "pi-zero-2w.png"
FRAME = SRC / "tv-launcher.png"
LINEUP3 = ROOT / "tools" / "poster-devices-lineup3.jpg"
LINEUP5 = ROOT / "site" / "assets" / "devices-lineup5.jpg"

# The edge of the set, its metal rim included, measured on
# lg-oled-g5-hurd.jpg (2048x1152), clockwise from top left. Everything else
# about the set is laid out in millimetres and taken through this.
OUTER = ((191, 41), (1854, 80), (1875, 1003), (212, 1099))

# The 55-inch G5's face, in millimetres. The picture is 16:9; round it,
# under the same glass, a black border reviewers put at about a centimetre
# at the sides, a little less at the top and about one and a half at the
# bottom, inside a thin metal rim. A little over those, so that the border
# can still be seen on a card a phone shows 300px wide.
PICTURE = (1218, 685)
BORDER = {"left": 13, "right": 13, "top": 11, "bottom": 20}
RIM = 3.5
SET_W = PICTURE[0] + BORDER["left"] + BORDER["right"]
SET_H = PICTURE[1] + BORDER["top"] + BORDER["bottom"]

RIM_COLOUR = (96, 98, 108)
RIM_LIGHT = (168, 170, 180)          # the top edge, where the room's light falls
BORDER_COLOUR = (10, 10, 12)
STAND = (40, 41, 46)
PLATE = (54, 56, 62)
PLATE_EDGE = (30, 31, 35)

# Where the Pi's mini HDMI socket and the micro USB socket marked PWR IN are
# in pi-zero-2w.png: each cable's plug goes under its own.
PI_HDMI = (76, 163)
PI_POWER = (283, 163)

PANEL_SIZE = (1400, 1000)     # the television's part of the line-up
PANEL_TV = 1160
# Full colour resolution: the default halves it, which blurs coloured writing.
JPEG = dict(quality=92, subsampling=0, optimize=True, progressive=True)
BLACK = (0, 0, 0)
SS = 4                        # everything drawn is drawn four times over, then shrunk


# ------------------------------------------------------------------ frame
def cmd_frame(args) -> int:
    """The launcher at 1280x720, from the PC build, by the walk's own setup."""
    spec = importlib.util.spec_from_file_location("gen_tv_screens", ROOT / "tools" / "gen_tv_screens.py")
    tv = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(tv)
    with tempfile.TemporaryDirectory(prefix="braino-pi-tv-") as tmp:
        taken = Path(tmp) / "taken"
        taken.mkdir()
        walk = tv.start(args.binary, Path(tmp) / "data", None)
        try:
            walk.c.settle(0.5)
            walk.c.shot("launcher", taken)
        finally:
            tv.stop(walk)
        shot = taken / "launcher.bmp"
        if not shot.exists():
            print("the program did not save a picture", file=sys.stderr)
            return 1
        tv.bmp_to_png(shot, FRAME)
    print("wrote", FRAME.relative_to(ROOT), "-- look at it")
    return 0


# ---------------------------------------------------------------- compose
def homography(src, dst) -> tuple:
    """The eight coefficients of the perspective that takes the four points
    `src` to the four points `dst` -- Pillow's PERSPECTIVE form."""
    rows, rhs = [], []
    for (x, y), (u, v) in zip(src, dst):
        rows.append([x, y, 1, 0, 0, 0, -x * u, -y * u])
        rhs.append(u)
        rows.append([0, 0, 0, x, y, 1, -x * v, -y * v])
        rhs.append(v)
    # Gaussian elimination with partial pivoting: eight unknowns.
    n = 8
    m = [r + [b] for r, b in zip(rows, rhs)]
    for col in range(n):
        piv = max(range(col, n), key=lambda r: abs(m[r][col]))
        m[col], m[piv] = m[piv], m[col]
        for r in range(n):
            if r != col:
                f = m[r][col] / m[col][col]
                m[r] = [a - f * b for a, b in zip(m[r], m[col])]
    return tuple(m[i][n] / m[i][i] for i in range(n))


def apply(h, x, y):
    a, b, c, d, e, f, g, k = h
    w = g * x + k * y + 1
    return ((a * x + b * y + c) / w, (d * x + e * y + f) / w)


def rect(x0, y0, x1, y1):
    return ((x0, y0), (x1, y0), (x1, y1), (x0, y1))


class Set:
    """Where a point on the set's face, in millimetres from its top left
    corner, lands in a picture with the set `width` pixels wide whose
    bounding box starts at (left, top)."""

    def __init__(self, width: float, left: float, top: float):
        xs, ys = [p[0] for p in OUTER], [p[1] for p in OUTER]
        self.scale = width / (max(xs) - min(xs))
        self.origin = (min(xs), min(ys))
        self.at = (left, top)
        self.h = homography(rect(0, 0, SET_W, SET_H), OUTER)

    def __call__(self, x, y, ss: int = 1):
        px, py = apply(self.h, x, y)
        return ((self.at[0] + (px - self.origin[0]) * self.scale) * ss,
                (self.at[1] + (py - self.origin[1]) * self.scale) * ss)

    def quad(self, q, ss: int = 1):
        return [self(x, y, ss) for x, y in q]


def polygon_mask(size, quad, Image, ImageDraw):
    """An anti-aliased mask of a polygon given in SS-times coordinates."""
    big = Image.new("L", (size[0] * SS, size[1] * SS), 0)
    ImageDraw.Draw(big).polygon(quad, fill=255)
    return big.resize(size, Image.BOX)


def bezier(p0, p1, p2, p3, steps: int = 80):
    pts = []
    for i in range(steps + 1):
        t = i / steps
        a, b, c, d = (1 - t) ** 3, 3 * t * (1 - t) ** 2, 3 * t * t * (1 - t), t ** 3
        pts.append((a * p0[0] + b * p1[0] + c * p2[0] + d * p3[0],
                    a * p0[1] + b * p1[1] + c * p2[1] + d * p3[1]))
    return pts


def scene(size, tv_width: int, tv_top: int, pi_scale: float, Image, ImageDraw, ImageChops, ImageFilter):
    """The television on its stand, the cable and the Pi on black, at `size`."""
    w, h = size
    xs = [p[0] for p in OUTER]
    tv = Set(tv_width, (w - tv_width) / 2, tv_top)
    mm = tv_width / (max(xs) - min(xs)) * (max(xs) - min(xs)) / SET_W   # about a pixel a millimetre

    layer = Image.new("RGB", (w * SS, h * SS), BLACK)
    d = ImageDraw.Draw(layer)

    # The stand: a neck behind the middle of the bottom edge, in the set's
    # plane, and the plate it stands on, flat on the table under it.
    mid = SET_W / 2
    neck = tv.quad(rect(mid - 42, SET_H - 40, mid + 42, SET_H + 58), SS)
    foot = tv(mid, SET_H + 58, SS)
    fx, fy = foot
    reach = 255 * mm * SS
    depth = 34 * mm * SS
    plate = [(fx - reach * 0.88, fy - depth * 0.55), (fx + reach, fy - depth * 0.95),
             (fx + reach * 1.08, fy + depth * 0.35), (fx - reach * 0.80, fy + depth * 0.75)]
    d.polygon(plate, fill=PLATE)
    d.line([plate[3], plate[2]], fill=PLATE_EDGE, width=round(5 * mm * SS))
    d.polygon(neck, fill=STAND)

    # Both cables leave the back of the neck, run along the table and come up
    # into the Pi's sockets, which face down. The power's is the outer one all
    # the way, so the two never cross.
    pi = Image.open(PI).convert("RGB")
    k = pi_scale
    pi = pi.resize((round(pi.width * k), round(pi.height * k)), Image.LANCZOS)
    low = h * 0.945
    pi_at = (round(w - pi.width - w * 0.045), round(low - (45 + 34) * k - PI_HDMI[1] * k))
    for socket, leaves, lean, fall, rise, plug_half, shell_half in (
            (PI_POWER, -8, 0, 0.10, 0.05, 12, 8),
            (PI_HDMI, 18, 20, 0.02, 0.03, 15, 11)):
        plug = (pi_at[0] + socket[0] * k, pi_at[1] + socket[1] * k)
        start = (fx / SS + leaves * mm, fy / SS - 20 * mm)
        end = (plug[0], plug[1] + 30 * k)
        path = bezier(start, (start[0] + lean, low + fall * h), (end[0], low + rise * h), end)
        path = [(x * SS, y * SS) for x, y in path]
        d.line(path, fill=(58, 60, 68), width=10 * SS, joint="curve")
        d.line([(x - 2 * SS, y - 2 * SS) for x, y in path], fill=(92, 95, 106), width=3 * SS,
               joint="curve")
        px, py, q = plug[0] * SS, plug[1] * SS, SS * k
        d.rounded_rectangle((px - plug_half * q, py + 10 * q, px + plug_half * q, py + 34 * q),
                            radius=4 * q, fill=(70, 72, 80))
        d.rectangle((px - shell_half * q, py + 2 * q, px + shell_half * q, py + 10 * q),
                    fill=(150, 152, 158))

    # The set: the metal rim, lit along the top; inside it the black border.
    outer = tv.quad(rect(0, 0, SET_W, SET_H), SS)
    d.polygon(outer, fill=RIM_COLOUR)
    d.line([outer[0], outer[1]], fill=RIM_LIGHT, width=round(1.5 * mm * SS))
    d.polygon(tv.quad(rect(RIM, RIM, SET_W - RIM, SET_H - RIM), SS), fill=BORDER_COLOUR)
    out = layer.resize(size, Image.LANCZOS)

    # The picture, inside the border: the frame is put on three times over
    # and shrunk, so it is resampled once, straight from the PC build's pixels.
    picture = rect(BORDER["left"], BORDER["top"], BORDER["left"] + PICTURE[0], BORDER["top"] + PICTURE[1])
    frame = Image.open(FRAME).convert("RGB")
    s3 = 3
    on = frame.transform((w * s3, h * s3), Image.PERSPECTIVE,
                         homography(tv.quad(picture, s3), rect(0, 0, *frame.size)), Image.BICUBIC)
    on = on.resize(size, Image.LANCZOS).filter(ImageFilter.UnsharpMask(radius=1.0, percent=60, threshold=2))
    out.paste(on, (0, 0), polygon_mask(size, tv.quad(picture, SS), Image, ImageDraw))

    # One sheet of glass over the picture and the border: a faint band of
    # the room's light across it, so the two read as one surface.
    glass = tv.quad(rect(RIM, RIM, SET_W - RIM, SET_H - RIM), SS)
    band = Image.new("L", size, 0)
    bd = ImageDraw.Draw(band)
    x0 = tv(SET_W * 0.18, 0)[0]
    x1 = tv(SET_W * 0.30, 0)[0]
    bd.polygon([(x0, 0), (x1, 0), (x1 - h * 0.55, h), (x0 - h * 0.55, h)], fill=16)
    band = band.filter(ImageFilter.GaussianBlur(24))
    band = ImageChops.multiply(band, polygon_mask(size, glass, Image, ImageDraw))
    out = Image.composite(Image.new("RGB", size, (255, 255, 255)), out, band)

    # The Pi is on black already: lighter-of keeps it whole and lets the
    # cable through where the cut-out is black.
    region = (pi_at[0], pi_at[1], pi_at[0] + pi.width, pi_at[1] + pi.height)
    out.paste(ImageChops.lighter(out.crop(region), pi), region[:2])
    return out


def to_come(size, Image, ImageDraw, ImageFont):
    """The place kept beside the four: a dashed outline and a plus, for the
    devices Braino does not run on yet. It names none, because none is
    promised."""
    ss = 3
    w, h = size
    im = Image.new("RGB", (w * ss, h * ss), BLACK)
    d = ImageDraw.Draw(im)
    x0, y0, x1, y1, r = 70, 220, w - 90, 780, 60
    ink, wide, dash, gap = (150, 156, 172), 7, 34, 24
    # Round the outline once, a step at a time, and draw it in dashes.
    path = []
    for (cx, cy, a0) in ((x1 - r, y0 + r, -90), (x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180)):
        path += [(cx + r * math.cos(math.radians(a0 + t)), cy + r * math.sin(math.radians(a0 + t))) for t in range(0, 91, 3)]
    path.append(path[0])
    fine = []
    for (ax, ay), (bx, by) in zip(path, path[1:]):
        n = max(1, int(math.hypot(bx - ax, by - ay)))
        fine += [(ax + (bx - ax) * i / n, ay + (by - ay) * i / n) for i in range(n)]
    whole = len(fine) / max(1, round(len(fine) / (dash + gap)))
    for i, (x, y) in enumerate(fine):
        if i % whole < dash:
            d.ellipse([(x - wide / 2) * ss, (y - wide / 2) * ss, (x + wide / 2) * ss, (y + wide / 2) * ss], fill=ink)
    cx, cy = (x0 + x1) / 2, 440
    for box in ((cx - 62, cy - 8, cx + 62, cy + 8), (cx - 8, cy - 62, cx + 8, cy + 62)):
        d.rounded_rectangle([v * ss for v in box], 8 * ss, fill=(255, 214, 10))
    font = ImageFont.truetype("segoeuib.ttf", 58 * ss)
    d.text((cx * ss, 610 * ss), "More to come", font=font, fill=(236, 238, 243), anchor="mm")
    return im.resize(size, Image.LANCZOS)


def cmd_compose(args) -> int:
    try:
        from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont
    except ImportError:
        print("needs Pillow: pip install pillow", file=sys.stderr)
        return 1
    for need in (PI, FRAME, LINEUP3):
        if not need.exists():
            print("missing", need.relative_to(ROOT), file=sys.stderr)
            return 1

    three = Image.open(LINEUP3).convert("RGB")
    panel = scene(PANEL_SIZE, PANEL_TV, 40, 0.8, Image, ImageDraw, ImageChops, ImageFilter)
    coming = to_come((680, max(three.height, panel.height)), Image, ImageDraw, ImageFont)
    lineup = Image.new("RGB", (three.width + panel.width + coming.width, coming.height), BLACK)
    lineup.paste(three, (0, 0))
    lineup.paste(panel, (three.width, 0))
    lineup.paste(coming, (three.width + panel.width, 0))
    lineup.save(LINEUP5, **JPEG)
    print("wrote", LINEUP5.relative_to(ROOT), lineup.size)
    print("look at it, at a desktop's width and a phone's")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd")
    f = sub.add_parser("frame", help="take the launcher from the PC build (Linux or WSL)")
    f.add_argument("binary")
    args = ap.parse_args()
    if args.cmd == "frame":
        return cmd_frame(args)
    return cmd_compose(args)


if __name__ == "__main__":
    sys.exit(main())
