#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Generate Human Body's figure from tools/human_body.svg.

Why a traced body
-----------------
The figure was thirteen rounded rectangles and circles: a ball for a head,
a box for a body and four sticks. It said "person" and nothing about where
a shoulder, a waist or a knee is, which is most of what a course about the
body is asking a player to find. This is a drawing of a real body in the
anatomical position -- standing, facing forward, arms a little away from the
sides, palms forward -- the position every anatomy diagram uses, so what the
player learns here matches what they will see anywhere else.

What is made
------------
  src/games/HumanBodyArt.{h,cpp}  the figure as a one-bit mask, W x H, for a
                                  board. Only the left half is stored and the
                                  right is its mirror: the figure is made
                                  symmetrical here -- the drawing's left half,
                                  mirrored -- so the skeleton's mirrored
                                  pairs (HumanBodyGame.cpp) land on both arms
                                  alike, and the mask costs half as much.
  host/src/HostBodyArt.cpp        the same outline as a polygon in the mask's
                                  coordinates, which the PC build fills at the
                                  panel's real resolution (PanelArt::
                                  drawPicture): the same left half, cut at
                                  the middle, and its mirror.
  the organs, in the same three     each organ the game lights -- brain,
  files                           windpipe, lungs, heart, intestines,
                                  bladder from tools/human_organs.svg, and
                                  the rest drawn here -- as a mask of its own
                                  box on the figure (HumanBodyArt::ORGANS)
                                  and the same silhouette as outlines
                                  (host ORGAN_SHAPES).
  docs/humanbody-art.png          a preview, the mask large beside the outline,
                                  then the organs on the figure.
                                  LOOK AT IT after regenerating.

Provenance
----------
tools/human_body.svg is "Human body silhouette.svg" from Wikimedia Commons,
https://commons.wikimedia.org/wiki/File:Human_body_silhouette.svg -- released
into the public domain worldwide by its authors (model and drawing Mikael
Haggstrom; traced by RexxS). Public domain asks nothing of this firmware; the
source is recorded in the SVG and here so whoever replaces it checks the new
one's licence first.

tools/human_organs.svg holds six organs' paths, unchanged, out of "202403
human anatomy organs.svg" by the DataBase Center for Life Science (DBCLS),
https://doi.org/10.7875/togopic.2024.040 -- CC BY 4.0, which asks for credit:
it is in that file's header and in NOTICE.md, and must stay in both. Its
body is a different drawing from this one, so the organs are laid on this
figure by two landmarks measured on both, the top of the head and the
crotch, and the middle line (organ_transform()); the organs keep their own
shapes and their places relative to each other.

tools/human_heart.png is the silhouette of the heart in "Surface anatomy of
the heart.svg" by Mikael Haggstrom, Wikimedia Commons,
https://commons.wikimedia.org/wiki/File:Surface_anatomy_of_the_heart.svg --
public domain. Its embedded picture's alpha, thresholded at half and
cropped, nothing more: DBCLS's heart is only the strip between the lungs.

DBCLS's liver and stomach are only the parts its intestines leave showing
-- a strip under the lungs and a sliver beside it -- so both are drawn here
instead (liver_hi(), stomach_hi()), from the anatomy books and laid against
this figure's own lungs, heart and vertebrae. So are the kidneys, the food
pipe and the spinal cord, which the front view hides, and the diaphragm and
the muscles: those are shapes of this file's own, under its licence.

The skeleton is DBCLS's too, drawn inside a different body. Laid on this
one by the organs' two landmarks alone, its bones stuck out of the arms,
the hands, the shoulders, the lower legs and the feet. So each bone is then
fitted to this figure (skeleton_fit()): the arms and legs turned at their
joints to follow the figure's own limbs, found in its mask, the shoulders
dropped under its shoulders and the skull made to fit its head. A bone is
moved whole, by one affine map, so it keeps its shape; the joints and the
muscles move with the bones they belong to.

    python tools/gen_body_art.py
"""
import math
import os
import re

from PIL import Image, ImageChops, ImageDraw, ImageFilter

from check_licenses import header_for
from gen_chess_sprites import parse_path
from host_shape_art import emit_shapes, simplify

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SVG = os.path.join(ROOT, "tools", "human_body.svg")
ORGANS_SVG = os.path.join(ROOT, "tools", "human_organs.svg")
HEART_PNG = os.path.join(ROOT, "tools", "human_heart.png")

# The organs, in the order of HumanBodyArt::Organ (and PanelArt's pictures
# after PICTURE_BODY). Each is the union of its group's paths.
SVG_ORGANS = ["brain", "windpipe", "lungs", "heart", "liver", "stomach", "intestines",
              "bladder"]
# Every organ the game lights, in the order of HumanBodyArt::Organ: those
# eight, then the ones made here (food_pipe_hi() and the rest say how).
ORGAN_NAMES = SVG_ORGANS + ["food_pipe", "spinal_cord", "kidneys", "diaphragm"]
# Of SVG_ORGANS, the two DBCLS's drawing shows too little of: drawn here.
DRAWN_HERE = ("liver", "stomach")
HI = 12           # high-resolution pixels to a mask pixel, for an organ
# Organs whose drawing has folds worth showing at the PC build's resolution:
# the creases of the brain, the coils and the large intestine's frame. A fold
# is wherever the original is darker than this (luminance 0..255), drawn in
# a darker shade of the lit colour. Too fine for a board's pixels, which
# draw the silhouette alone.
DETAIL = {"brain": 182, "intestines": 150, "windpipe": 205}

# The figure's box on the 320x240 canvas. HumanBodyGame.cpp places it, and
# static_asserts that the box, grown by two for the lit skin, stays inside the
# body's column. W is even, so the two halves are whole bytes: five a row.
W, H = 80, 183
HALF = W // 2
SS = 8            # supersampling for the mask
THRESHOLD = 0.5   # coverage at which a mask pixel is ink


def load_outline():
    text = open(SVG, encoding="utf-8").read()
    tx, ty = 0.0, 0.0
    m = re.search(r'transform="translate\(([-\d.]+),([-\d.]+)\)"', text)
    if m:
        tx, ty = float(m.group(1)), float(m.group(2))
    d = re.search(r'<path[^>]*?\sd="([^"]+)"', text, re.S).group(1)
    return [[(x + tx, y + ty) for x, y in sub] for sub in parse_path(d)]


def fit(subs):
    xs = [p[0] for s in subs for p in s]
    ys = [p[1] for s in subs for p in s]
    minx, maxx, miny, maxy = min(xs), max(xs), min(ys), max(ys)
    scale = min(W / (maxx - minx), H / (maxy - miny))
    ox = (W - (maxx - minx) * scale) / 2
    oy = (H - (maxy - miny) * scale) / 2
    return [[((x - minx) * scale + ox, (y - miny) * scale + oy) for x, y in s] for s in subs]


def clip_left(poly, edge):
    """The part of a closed outline left of x = edge (Sutherland-Hodgman
    against one half-plane), closed along the edge. The host fills it and
    its mirror, which meet exactly at the middle."""
    out = []
    for i, cur in enumerate(poly):
        prev = poly[i - 1]
        cin, pin = cur[0] <= edge, prev[0] <= edge
        if cin != pin:
            t = (edge - prev[0]) / (cur[0] - prev[0])
            out.append((edge, prev[1] + (cur[1] - prev[1]) * t))
        if cin:
            out.append(cur)
    return out


def coverage(subs):
    """Coverage 0..1 per mask pixel, the pixel (x, y) being [x, x+1) x [y, y+1)."""
    big = Image.new("1", (W * SS, H * SS), 0)
    for sub in subs:
        layer = Image.new("1", big.size, 0)
        ImageDraw.Draw(layer).polygon([(x * SS - 0.5, y * SS - 0.5) for x, y in sub], fill=1)
        big = Image.frombytes("1", big.size,
                              bytes(a ^ b for a, b in zip(big.tobytes(), layer.tobytes())))
    px = big.convert("L").load()
    cov = [[0.0] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            s = 0
            for j in range(SS):
                for i in range(SS):
                    s += px[x * SS + i, y * SS + j]
            cov[y][x] = s / (255.0 * SS * SS)
    return cov


def organ_transform():
    """Original drawing -> this figure's mask pixels: a uniform scale from
    the head-top and crotch of both, and the middle lines put together."""
    text = open(ORGANS_SVG, encoding="utf-8").read()
    top = float(re.search(r'data-head-top="([\d.]+)"', text).group(1))
    crotch = float(re.search(r'data-crotch="([\d.]+)"', text).group(1))
    centre = float(re.search(r'data-centre="([\d.]+)"', text).group(1))
    rows = [y for y in range(H) if any(MASK_ROWS[y])]
    our_top = rows[0]
    # The figure's crotch: the first row below the waist with the middle clear.
    our_crotch = next(y for y in range(H * 4 // 10, H) if not any(MASK_ROWS[y][HALF - 2:HALF + 2]))
    k = (our_crotch - our_top) / (crotch - top)
    return (lambda x, y: (HALF + (x - centre) * k, our_top + (y - top) * k),
            lambda x, y: (centre + (x - HALF) / k, top + (y - our_top) / k))


MASK_ROWS = []   # the figure, filled in by main() before the organs are made


def load_organs():
    text = open(ORGANS_SVG, encoding="utf-8").read()
    to = organ_transform()[0]
    organs = {}
    for name in [n for n in SVG_ORGANS if n not in DRAWN_HERE]:
        group = re.search(r'<g id="%s">(.*?)</g>' % name, text, re.S).group(1)
        subs = []
        for d in re.findall(r'\sd="([^"]+)"', group):
            subs += [[to(x, y) for x, y in sub] for sub in parse_path(d) if len(sub) >= 3]
        coloured = []
        for fill, d in re.findall(r'fill="(#[0-9a-fA-F]{6})"\s+d="([^"]+)"', group):
            coloured.append((fill, [[to(x, y) for x, y in sub]
                                    for sub in parse_path(d) if len(sub) >= 3]))
        organs[name] = (subs, coloured)
    return organs


def trace(img):
    """Every boundary of a one-bit image as closed loops of pixel corners,
    inside on the right (y down). Any split of the boundary edges into loops
    fills the same under even-odd, so a saddle may go either way."""
    w, h = img.size
    px = img.load()

    def on(x, y):
        return 0 <= x < w and 0 <= y < h and px[x, y] != 0

    nxt = {}
    for y in range(h):
        for x in range(w):
            if not on(x, y):
                continue
            if not on(x, y - 1):
                nxt.setdefault((x, y), []).append((x + 1, y))
            if not on(x + 1, y):
                nxt.setdefault((x + 1, y), []).append((x + 1, y + 1))
            if not on(x, y + 1):
                nxt.setdefault((x + 1, y + 1), []).append((x, y + 1))
            if not on(x - 1, y):
                nxt.setdefault((x, y + 1), []).append((x, y))
    loops = []
    while nxt:
        start = next(iter(nxt))
        loop, at = [], start
        while True:
            loop.append(at)
            outs = nxt[at]
            to = outs.pop()
            if not outs:
                del nxt[at]
            at = to
            if at == start:
                break
        # Keep the corners only: a run of collinear steps is one edge.
        corners = [p for i, p in enumerate(loop)
                   if (p[0] - loop[i - 1][0], p[1] - loop[i - 1][1])
                   != (loop[(i + 1) % len(loop)][0] - p[0], loop[(i + 1) % len(loop)][1] - p[1])]
        loops.append(corners)
    return loops


def organ_detail(coloured, bx, by, bw, bh, threshold, inside):
    """The organ's folds as outlines relative to its box: the original
    painted in its own colours, in its order, at HI, and every pixel darker
    than `threshold` inside the silhouette."""
    hi = Image.new("RGB", (bw * HI, bh * HI), (255, 255, 255))
    draw = ImageDraw.Draw(hi)
    for fill, subs in coloured:
        for sub in subs:
            draw.polygon([((x - bx) * HI, (y - by) * HI) for x, y in sub], fill=fill)
    lum = hi.convert("L").point(lambda v: 255 if v < threshold else 0)
    lum = Image.composite(lum, Image.new("L", lum.size, 0), inside)
    loops = [[(px_ / HI, py_ / HI) for px_, py_ in loop]
             for loop in trace(lum.point(lambda v: 1 if v >= 128 else 0, "1"))]
    return [simplify(l, 0.04) for l in loops if len(l) >= 4]


# ---------------------------------------------------------------- skeleton

SKELETON_SVG = os.path.join(ROOT, "tools", "human_skeleton.svg")

# The bones, in the order of HumanBodyCourse's parts from SKULL (and of
# HumanBodyArt::Bone, and PanelArt's PICTURE_BONE pictures).
BONE_NAMES = ["skull", "jawbone", "collarbone", "shoulder_blade", "breastbone", "ribs",
              "spine", "humerus", "forearm", "pelvis", "hand", "femur", "kneecap", "shin",
              "fibula", "foot"]
BONE_THRESHOLD = 100   # a rib is under two mask pixels thick: keep it whole
BONE_SHADE = 200       # the original darker than this is a bone's shading
BOARD_HOLLOW = {"skull": 190, "ribs": 178}   # ... and darker than this, a hole on a board


def bone_at(x, y):
    """Which bone a point of the skeleton's LEFT half belongs to, in the
    original's coordinates (tools/human_skeleton.svg: the middle at 289.5).
    The drawing has no names, so the bones are told apart by where they
    are, from landmarks read off it: the jaw below the teeth, the sternum
    down the middle of the chest (in front of the spine, which the front
    view shows above and below it), the elbow at y 355, the wrist at 493, the
    knee at 712, the ankle at 912. The skeleton is mirrored, so only the
    left half is ever asked."""
    c = 289.5
    m = c - x                       # how far left of the middle
    if y < 142:
        return "jawbone" if (y >= 112 and m < 34) else "skull"
    if m >= 89 and y >= 196:        # the arm, outside the ribcage
        if y < 355:
            return "humerus"
        return "forearm" if y < 493 else "hand"
    if y < 186 and m < 28:          # the neck's vertebrae, wider than the column below
        return "spine"
    if y < 200:
        if m < 15:
            return "breastbone"
        if m >= 89:
            return "shoulder_blade"   # the acromion, over the shoulder
        return "collarbone"
    if y < 300:
        if m < 14:
            return "breastbone" if y < 292 else "spine"
        if m >= 73:
            return "shoulder_blade"
        return "ribs"
    if y < 405:
        if m < 21:
            return "spine"
        return "ribs" if y < 362 else "spine"
    if y < 480:
        return "spine" if (m < 22 and y < 472) else "pelvis"
    if y < 712:
        if y < 528 and m < 39:
            return "pelvis"
        if y >= 680 and m < 46 and m > 21:
            return "kneecap" if abs(x - 256) < 14 and abs(y - 697) < 15 else "femur"
        return "femur"
    if y < 912:
        split = c - 42.5 + (y - 712) * 9.0 / 200
        return "fibula" if x < split else "shin"
    return "foot"


def load_skeleton(to):
    text = open(SKELETON_SVG, encoding="utf-8").read()
    return [(fill, [[to(x, y) for x, y in sub] for sub in parse_path(d) if len(sub) >= 3])
            for fill, d in re.findall(r'fill="(#[0-9a-fA-F]{6})"\s+d="([^"]+)"', text)]


def figure_hi(draw_fn, mode="L", ground=0):
    """A high-resolution image of the figure's LEFT half, HI to a mask
    pixel, drawn by `draw_fn(draw, scale)` in mask coordinates."""
    img = Image.new(mode, (HALF * HI, H * HI), ground)
    draw_fn(ImageDraw.Draw(img))
    return img


def hi_parts(hi, bx=0, by=0, threshold=128, mirror=False):
    """A high-resolution image -> (box x, box y, w, h, mask rows, outlines
    in the figure's coordinates). Board pixels are the image BOX-averaged and
    `threshold`ed; the outlines are traced at the full resolution."""
    w, h = hi.size[0] // HI, hi.size[1] // HI
    small = hi.resize((w, h), Image.BOX)
    sp = small.load()
    rows = [[sp[x, y] >= threshold for x in range(w)] for y in range(h)]
    keep_y = [y for y in range(h) if any(rows[y])]
    keep_x = [x for x in range(w) if any(rows[y][x] for y in range(h))]
    x0, y0 = keep_x[0], keep_y[0]
    rows = [r[x0:keep_x[-1] + 1] for r in rows[y0:keep_y[-1] + 1]]
    loops = [[(bx + px_ / HI, by + py_ / HI) for px_, py_ in loop]
             for loop in trace(hi.point(lambda v: 1 if v >= 128 else 0, "1"))]
    loops = [simplify(l, 0.04) for l in loops if len(l) >= 4]
    return bx + x0, by + y0, len(rows[0]), len(rows), rows, loops


# Which of skeleton_fit()'s maps moves each bone. A bone not named here
# (the breastbone, ribs, spine and pelvis) stays where the landmarks put it:
# the trunk already sits inside the figure.
BONE_REGION = {"skull": "skull", "jawbone": "skull", "collarbone": "girdle",
               "shoulder_blade": "girdle", "humerus": "humerus", "forearm": "forearm",
               "hand": "hand", "femur": "thigh", "kneecap": "thigh", "shin": "shank",
               "fibula": "shank", "foot": "foot"}
IDENTITY = (1.0, 0.0, 0.0, 0.0, 1.0, 0.0)


def affine_apply(a, p):
    return (a[0] * p[0] + a[1] * p[1] + a[2], a[3] * p[0] + a[4] * p[1] + a[5])


def affine_between(p, q, p2, q2, across=1.0, along=1.0):
    """The affine map taking p to p2 and turning p-q to point at q2,
    stretched along it to the new length (times `along`, where q is a
    centroid the bone's tip lies beyond) and `across` times that across it:
    a bone made a little slimmer than it is made longer, where the figure's
    limb is slimmer than the drawing's."""
    lx, ly = q[0] - p[0], q[1] - p[1]
    l2x, l2y = q2[0] - p2[0], q2[1] - p2[1]
    ln, l2n = math.hypot(lx, ly), math.hypot(l2x, l2y)
    u, n = (lx / ln, ly / ln), (-ly / ln, lx / ln)
    u2, n2 = (l2x / l2n, l2y / l2n), (-l2y / l2n, l2x / l2n)
    sl = l2n / ln * along
    sw = sl * across
    a = sl * u2[0] * u[0] + sw * n2[0] * n[0]
    b = sl * u2[0] * u[1] + sw * n2[0] * n[1]
    d = sl * u2[1] * u[0] + sw * n2[1] * n[0]
    e = sl * u2[1] * u[1] + sw * n2[1] * n[1]
    return (a, b, p2[0] - a * p[0] - b * p[1], d, e, p2[1] - d * p[0] - e * p[1])


def limb_rows(y):
    """The figure's arm (the first of two runs) or leg (the only run) on
    mask row y of the left half: (first, last) pixel, or None."""
    runs, x = [], 0
    row = MASK_ROWS[int(y)]
    while x < HALF:
        if row[x]:
            s0 = x
            while x < HALF and row[x]:
                x += 1
            runs.append((s0, x - 1))
        else:
            x += 1
    return runs


def run_centroid(rows, pick):
    """The centroid of the pixels in the runs `pick(runs)` chooses on each
    of `rows`."""
    sx = sy = n = 0
    for y in rows:
        for r in pick(limb_rows(y)):
            for x in range(r[0], r[1] + 1):
                sx, sy, n = sx + x + 0.5, sy + y + 0.5, n + 1
    return sx / n, sy / n


def hi_centroid(img, y0=0.0, y1=float(H)):
    """The centroid of a high-resolution image's ink between mask rows y0
    and y1."""
    small = img.resize((img.size[0] // 3, img.size[1] // 3), Image.BOX)
    px = small.load()
    sx = sy = n = 0
    for y in range(int(y0 * HI / 3), min(small.size[1], int(y1 * HI / 3) + 1)):
        for x in range(small.size[0]):
            v = px[x, y]
            if v:
                sx, sy, n = sx + v * (x + 0.5), sy + v * (y + 0.5), n + v
    return sx / n * 3 / HI, sy / n * 3 / HI


def skeleton_fit(to, labels):
    """One affine map per region of the skeleton (BONE_REGION), in the
    figure's coordinates, taking DBCLS's bones from where the landmarks put
    them into this figure's limbs. Every target is read off the figure's
    mask: the elbow at the arm's middle on the elbow's row, the wrist and
    the ankle at the narrowest row of the forearm and the shin, the hand and
    the foot centred on the figure's hand and foot."""
    J = {n: to(x, y) for n, (x, y, _r) in JOINTS.items()}
    fit = {}
    # The skull: a tenth smaller about the bottom of the skull, so the
    # cranium clears the head's outline by a pixel at its widest.
    k, pivot = 0.9, (HALF, 19.0)
    fit["skull"] = (k, 0.0, pivot[0] * (1 - k), 0.0, k, pivot[1] * (1 - k))
    # The shoulder girdle: the collarbone turned about its end at the
    # breastbone, so the acromion's tip, above the shoulder's outline in
    # DBCLS's broader-shouldered body, comes down inside this one's.
    sternal, tip = (37.0, 32.5), (21.2, 33.4)
    fit["girdle"] = affine_between(sternal, tip, sternal, (22.4, 35.6))
    # The arm: the humerus from the shoulder joint (where the girdle put
    # the socket) to the elbow at the middle of the figure's arm; the
    # forearm from there to the wrist; the hand into the figure's hand.
    shoulder = affine_apply(fit["girdle"], J["shoulder"])
    elbow_y = J["elbow"][1] + 0.5
    r = limb_rows(elbow_y)[0]
    elbow = ((r[0] + r[1] + 1) / 2.0, elbow_y)
    fit["humerus"] = affine_between(J["shoulder"], J["elbow"], shoulder, elbow, 0.95)
    arm = [y for y in range(int(elbow_y) + 18, int(elbow_y) + 34) if len(limb_rows(y)) >= 2]
    wy = max(arm, key=lambda y: (-(limb_rows(y)[0][1] - limb_rows(y)[0][0]), y))
    r = limb_rows(wy)[0]
    wrist = ((r[0] + r[1] + 1) / 2.0, wy + 0.5)
    wrist_row = to(0, 493)[1]          # bone_at()'s wrist
    src_wrist = hi_centroid(labels["forearm"], wrist_row - 1.5, wrist_row)
    fit["forearm"] = affine_between(J["elbow"], src_wrist, elbow, wrist, 0.85)
    # The hand is every run below the wrist left of the trunk's.
    hand = run_centroid(range(wy + 1, H), lambda runs: [r_ for r_ in runs if r_[1] < elbow[0]])
    fit["hand"] = affine_between(src_wrist, hi_centroid(labels["hand"]), wrist,
                                 (hand[0] - 0.35, hand[1]), 0.86, 0.86)
    # The leg: the femur from the hip, which stays in the pelvis, to the
    # knee at the middle of the figure's leg; the shin and fibula from
    # there to the ankle; the foot into the figure's foot.
    ky = J["knee"][1] - 0.5
    r = limb_rows(ky)[-1]
    knee = ((r[0] + r[1] + 1) / 2.0, ky)
    fit["thigh"] = affine_between(J["hip"], J["knee"], J["hip"], knee, 0.92)
    shin = range(int(ky) + 20, int(J["ankle"][1]) + 2)
    ay = max(shin, key=lambda y: (-(limb_rows(y)[-1][1] - limb_rows(y)[-1][0]), y))
    r = limb_rows(ay)[-1]
    ankle = ((r[0] + r[1] + 1) / 2.0, ay + 1.5)
    fit["shank"] = affine_between(J["knee"], J["ankle"], knee, ankle, 0.68)
    foot = run_centroid(range(ay + 2, H), lambda runs: runs[-1:])
    fit["foot"] = affine_between(J["ankle"], hi_centroid(labels["foot"]), (ankle[0] - 0.5, ankle[1]),
                                 (foot[0] + 0.2, foot[1]), 0.78, 0.84)
    return fit


def warp(img, a):
    """`img` (HI to a mask pixel) moved by the affine map `a` (mask pixels)."""
    if a == IDENTITY:
        return img
    det = a[0] * a[4] - a[1] * a[3]
    ia, ib, id_, ie = a[4] / det, -a[1] / det, -a[3] / det, a[0] / det
    c, f = a[2] * HI, a[5] * HI
    inv = (ia, ib, -(ia * c + ib * f), id_, ie, -(id_ * c + ie * f))
    return img.transform(img.size, Image.AFFINE, inv, resample=Image.BILINEAR)


def skeleton_art(to, back):
    """Every bone: (name, x, y, w, h, rows, outlines, shading outlines), the
    mask of the LEFT half only -- the game draws it and its mirror -- and the
    outlines in the figure's coordinates, cut at the middle; and the fit
    (skeleton_fit()) that moved them, for the joints and muscles to follow."""
    paths = load_skeleton(to)
    solid = figure_hi(lambda d: [d.polygon([(x * HI, y * HI) for x, y in s], fill=255)
                                 for _f, subs in paths for s in subs])
    colour = figure_hi(lambda d: [d.polygon([(x * HI, y * HI) for x, y in s], fill=f)
                                  for f, subs in paths for s in subs], "RGB", (255, 255, 255))
    shade = colour.convert("L").point(lambda v: 255 if v < BONE_SHADE else 0)
    labels = {name: Image.new("L", solid.size, 0) for name in BONE_NAMES}
    sp = solid.load()
    lp = {name: img.load() for name, img in labels.items()}
    cache = {}
    for py in range(solid.size[1]):
        for px in range(solid.size[0]):
            if sp[px, py] < 128:
                continue
            key = (px // 3, py // 3)
            name = cache.get(key)
            if name is None:
                name = cache[key] = bone_at(*back((px + 0.5) / HI, (py + 0.5) / HI))
            lp[name][px, py] = 255
            # The thoracic vertebrae lie behind the breastbone: from the front
            # the two are one picture, so the spine's mask runs on through
            # the breastbone's middle as well, and the spine lit (or drawn
            # behind the spinal cord) is a whole column.
            if name == "breastbone":
                ox, oy = back((px + 0.5) / HI, (py + 0.5) / HI)
                if 289.5 - ox < 9:
                    lp["spine"][px, py] = 255
    fit = skeleton_fit(to, labels)
    bones = []
    lum = colour.convert("L")
    for name in BONE_NAMES:
        a = fit.get(BONE_REGION.get(name), IDENTITY)
        src = labels[name]
        hi = warp(src, a)
        x, y, w, h, rows, loops = hi_parts(hi, threshold=BONE_THRESHOLD)
        if name in BOARD_HOLLOW:
            # A board's pixels are too few for the shading, so the darkest
            # of it -- the eye sockets and the nose, the spaces between the
            # ribs -- is left out of its mask instead, and the outlines are
            # kept from the whole bone.
            open_ = Image.composite(src, Image.new("L", src.size, 0),
                                    lum.point(lambda v: 255 if v >= BOARD_HOLLOW[name] else 0))
            hx, hy, hw, hh, hrows, _l = hi_parts(warp(open_, a), threshold=BONE_THRESHOLD)
            x, y, w, h, rows = hx, hy, hw, hh, hrows
        folds_hi = warp(Image.composite(shade, Image.new("L", src.size, 0), src), a)
        folds = []
        if folds_hi.getbbox():
            folds = [[(px_ / HI, py_ / HI) for px_, py_ in loop]
                     for loop in trace(folds_hi.point(lambda v: 1 if v >= 128 else 0, "1"))]
            folds = [simplify(l, 0.04) for l in folds if len(l) >= 4]
        bones.append((name, x, y, w, h, rows, loops, folds))
    return bones, fit


def heart_hi(lungs_box):
    """The heart from tools/human_heart.png on a figure-sized image. DBCLS's
    heart is only what shows between the lungs, a strip; this is the whole
    heart and its great vessels. It sits between the lungs: the vessels'
    tops level with the lungs' tops, the apex three rows above their
    bottoms, a column right of the middle (the body's left)."""
    src = Image.open(HEART_PNG).convert("L")
    lx, ly, lw, lh = lungs_box
    top, bottom = ly - 2.0, ly + lh - 3.0
    h = bottom - top
    w = h * src.size[0] / src.size[1]
    cx = HALF + 1.0
    hi = Image.new("L", (W * HI, H * HI), 0)
    art = src.resize((int(round(w * HI)), int(round(h * HI))), Image.LANCZOS)
    hi.paste(art, (int(round((cx - w / 2) * HI)), int(round(top * HI))))
    return hi.point(lambda v: 255 if v >= 128 else 0)


def full_hi(paint=None, mode="L", ground=0):
    img = Image.new(mode, (W * HI, H * HI), ground)
    if paint:
        paint(ImageDraw.Draw(img))
    return img


def svg_organ_hi(subs):
    """An organ's paths filled solid and united on a figure-sized image, the
    hairline gaps of the original's tracing closed and any hole filled."""
    hi = full_hi(lambda d: [d.polygon([(x * HI, y * HI) for x, y in s], fill=255) for s in subs])
    hi = hi.filter(ImageFilter.MaxFilter(7)).filter(ImageFilter.MinFilter(7))
    outside = hi.copy()
    ImageDraw.floodfill(outside, (0, 0), 128)
    return Image.eval(outside, lambda v: 0 if v == 128 else 255)


def svg_shading_hi(coloured, threshold, inside):
    """Where the original, painted in its own colours, is darker than
    `threshold`, inside `inside`: an organ's folds."""
    img = full_hi(lambda d: [d.polygon([(x * HI, y * HI) for x, y in s], fill=f)
                             for f, subs in coloured for s in subs], "RGB", (255, 255, 255))
    lum = img.convert("L").point(lambda v: 255 if v < threshold else 0)
    return Image.composite(lum, Image.new("L", lum.size, 0), inside)


def tube(d, pts, radii, fill=255):
    """A tube along the polyline `pts` (mask pixels), its radius going from
    radii[0] to radii[-1] along it (or per point, if as many as the points)."""
    if len(radii) != len(pts):
        radii = [radii[0] + (radii[-1] - radii[0]) * i / (len(pts) - 1) for i in range(len(pts))]
    for (x0, y0, r0), (x1, y1, r1) in zip(zip(*zip(*pts), radii), list(zip(*zip(*pts), radii))[1:]):
        n = max(2, int(math.hypot(x1 - x0, y1 - y0) * HI / 2))
        for i in range(n + 1):
            t = i / n
            x, y, r = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, (r0 + (r1 - r0) * t) * HI
            d.ellipse([x * HI - r, y * HI - r, x * HI + r, y * HI + r], fill=fill)


def smooth_path(pts, steps=6):
    """A Catmull-Rom curve through `pts`."""
    out = []
    ext = [pts[0]] + list(pts) + [pts[-1]]
    for i in range(1, len(ext) - 2):
        p0, p1, p2, p3 = ext[i - 1], ext[i], ext[i + 1], ext[i + 2]
        for k in range(steps):
            t = k / steps
            out.append(tuple(0.5 * ((2 * p1[j]) + (-p0[j] + p2[j]) * t
                                    + (2 * p0[j] - 5 * p1[j] + 4 * p2[j] - p3[j]) * t * t
                                    + (-p0[j] + 3 * p1[j] - 3 * p2[j] + p3[j]) * t * t * t)
                             for j in range(2)))
    out.append(pts[-1])
    return out


def bbox_of(hi):
    b = hi.getbbox()
    return b[0] / HI, b[1] / HI, (b[2] - b[0]) / HI, (b[3] - b[1]) / HI


def column_extent(hi, y, left):
    """The lung's medial edge at mask row `y`: the innermost lit hi pixel."""
    row = [hi.getpixel((x, int(y * HI))) for x in range(hi.size[0])]
    xs = [x for x, v in enumerate(row) if v >= 128 and ((x < HALF * HI) == left)]
    return (max(xs) if left else min(xs)) / HI


def bronchi(lungs_hi, carina):
    """The bronchial tree, from the carina into both lungs: the main
    bronchi (the right shorter and steeper, the left longer and flatter,
    passing under the arch of the aorta), then the lobar bronchi -- three
    on the right, two on the left -- and two branches of each. Returns
    (main bronchi image, whole tree image)."""
    main_img, tree = full_hi(), full_hi()
    md, td = ImageDraw.Draw(main_img), ImageDraw.Draw(tree)
    right = Image.composite(lungs_hi, full_hi(), full_hi(lambda d: d.rectangle(
        [0, 0, HALF * HI - 1, H * HI], fill=255)))
    left = Image.composite(lungs_hi, full_hi(), full_hi(lambda d: d.rectangle(
        [HALF * HI, 0, W * HI, H * HI], fill=255)))
    rx, ry, rw, rh = bbox_of(right)
    lx, ly, lw, lh = bbox_of(left)
    hr = (column_extent(lungs_hi, ry + rh * 0.36, True) - 1.2, ry + rh * 0.36)
    hl = (column_extent(lungs_hi, ly + lh * 0.40, False) + 1.2, ly + lh * 0.40)
    for d in (md, td):
        tube(d, [carina, hr], [0.62, 0.5])
        tube(d, [carina, hl], [0.62, 0.48])
    lobes = [(hr, (rx + rw * 0.45, ry + rh * 0.16)), (hr, (rx + rw * 0.22, ry + rh * 0.55)),
             (hr, (rx + rw * 0.48, ry + rh * 0.82)),
             (hl, (lx + lw * 0.52, ly + lh * 0.18)), (hl, (lx + lw * 0.55, ly + lh * 0.80))]
    for start, end in lobes:
        mid = ((start[0] + end[0]) / 2, (start[1] + end[1]) / 2)
        tube(td, [start, mid], [0.42, 0.32])
        for turn in (-0.55, 0.55):
            dx, dy = end[0] - mid[0], end[1] - mid[1]
            c, s_ = math.cos(turn), math.sin(turn)
            tip = (mid[0] + (dx * c - dy * s_) * 0.85, mid[1] + (dx * s_ + dy * c) * 0.85)
            tube(td, [mid, tip], [0.28, 0.14])
    return main_img, tree, (rx, ry, rw, rh), (lx, ly, lw, lh)


def fissures(lungs_hi, rbox, lbox):
    """The fissures that divide the lungs into lobes, as seen from the
    front: on the right lung (the viewer's left) the oblique fissure from
    its side down to its base, and the horizontal one across from it to the
    middle -- three lobes; on the left lung one oblique fissure -- two."""
    img = full_hi()
    d = ImageDraw.Draw(img)
    rx, ry, rw, rh = rbox
    lx, ly, lw, lh = lbox
    side_r = (rx, ry + rh * 0.50)
    lines = [[side_r, (rx + rw * 0.35, ry + rh * 0.78), (rx + rw * 0.70, ry + rh * 1.0)],
             [side_r, (rx + rw * 0.55, ry + rh * 0.46), (rx + rw * 1.0, ry + rh * 0.47)],
             [(lx + lw, ly + lh * 0.38), (lx + lw * 0.62, ly + lh * 0.70),
              (lx + lw * 0.30, ly + lh * 1.0)]]
    for line in lines:
        tube(d, smooth_path(line), [0.2])
    return Image.composite(img, full_hi(), lungs_hi)


def closed_smooth(pts, steps=6):
    """A closed Catmull-Rom curve through `pts`."""
    n = len(pts)
    out = []
    for i in range(n):
        p0, p1, p2, p3 = pts[i - 1], pts[i], pts[(i + 1) % n], pts[(i + 2) % n]
        for k in range(steps):
            t = k / steps
            out.append(tuple(0.5 * ((2 * p1[j]) + (-p0[j] + p2[j]) * t
                                    + (2 * p0[j] - 5 * p1[j] + 4 * p2[j] - p3[j]) * t * t
                                    + (-p0[j] + 3 * p1[j] - 3 * p2[j] + p3[j]) * t * t * t)
                             for j in range(2)))
    return out


def floor_of(above):
    """The underside of the chest -- the lowest row of the lungs and the
    heart, column by column, smoothed -- as a function of x: what the
    diaphragm and, under it, the liver and the stomach lie against."""
    small = above.resize((W * 4, H * 4), Image.BOX)
    px = small.load()
    cols = {}
    for x in range(small.size[0]):
        ys = [y for y in range(small.size[1]) if px[x, y] >= 128]
        if ys:
            cols[x] = max(ys) / 4.0 + 0.25
    xs = sorted(cols)
    sm = {x: sum(cols[c] for c in xs if abs(c - x) <= 6) / sum(1 for c in xs if abs(c - x) <= 6)
          for x in xs}

    def f(x):
        q = min(xs, key=lambda c: abs(c - x * 4))
        return sm[q]
    return f


def liver_hi(floor):
    """The liver: a wedge under the right dome of the diaphragm (the
    viewer's left), its right lobe big and rounded down to the lower ribs,
    tapering across the middle into the smaller left lobe that lies over
    the top of the stomach. Its lower edge runs up from the right lobe's
    bottom, under the ribs' edge, to the left lobe's point. Folds: the
    ligament between the two lobes, and the gallbladder peeping from under
    the right lobe's edge."""
    # The right lobe's dome rises behind the bottom of the right lung, as
    # the diaphragm's right dome does; from the heart on, the top lies
    # under the chest's floor.
    dome = [(26.4, 62.0), (27.0, 59.6), (28.5, 57.7), (30.5, 56.4), (33.0, 55.8),
            (35.5, 56.2), (37.6, 57.2)]
    top = [(x, floor(x) + 1.0) for x in [39.5 + 1.5 * i for i in range(5)]]
    pts = dome + top + [
        (48.2, floor(48.2) + 1.6), (49.6, floor(49.6) + 2.4),     # the left lobe's point
        (47.0, 61.2), (44.0, 62.0), (41.8, 62.6),                 # the left lobe's lower edge
        (41.2, 62.3), (40.4, 62.9),                               # the notch between the lobes
        (37.6, 64.6), (34.6, 66.6), (31.6, 68.6), (29.0, 69.6),   # the right lobe's lower edge
        (27.2, 69.2), (26.3, 67.4), (26.0, 64.4)]                 # its rounded corner and side
    img = full_hi(lambda d: d.polygon([(x * HI, y * HI) for x, y in closed_smooth(pts)],
                                      fill=255))
    folds = full_hi()
    fd = ImageDraw.Draw(folds)
    tube(fd, smooth_path([(41.0, floor(41.0) + 1.2), (41.4, 60.0), (41.0, 62.2)]), [0.22, 0.16])
    gx, gy = 34.6, 66.3
    fd.ellipse([(gx - 1.0) * HI, (gy - 1.5) * HI, (gx + 1.0) * HI, (gy + 1.5) * HI], fill=255)
    return img, Image.composite(folds, full_hi(), img)


# Where the food pipe joins the stomach (the cardia), on the figure: just
# left of the middle (the viewer's right), under the heart.
CARDIA = (43.2, 60.0)


def stomach_hi(floor):
    """The stomach: a J-shaped bag left of the middle (the viewer's right),
    under the left dome of the diaphragm and below the heart. The food pipe
    enters at the top (the cardia); the fundus rises above it under the
    dome; the body hangs down the left side; the greater curvature sweeps
    round the bottom and back up through the antrum to the pylorus, right of
    the middle at the first lumbar vertebra, where the duodenum leaves
    towards the right. Folds: the ridges of its lining (rugae)."""
    cx, cy = CARDIA
    f = lambda x: floor(x) + 1.0
    pts = [(cx + 0.6, cy - 0.5),                                  # the cardia, right side
           (45.0, max(f(45.0), 58.4)), (47.2, max(f(47.2), 58.0)),
           (49.4, max(f(49.4), 58.4)), (51.2, max(f(51.2), 59.4)),  # the fundus, under the dome
           (52.5, 61.4), (53.2, 63.9), (53.2, 66.5), (52.4, 69.0),  # the greater curvature
           (50.6, 71.1), (48.0, 72.5), (45.0, 72.9), (42.0, 72.3),
           (39.7, 71.0), (37.9, 69.4), (36.8, 68.2),              # the antrum
           (36.4, 67.6), (36.4, 66.0),                            # the pylorus
           (37.0, 65.7), (39.0, 66.4), (41.0, 67.1), (42.9, 67.2),  # the lesser curvature
           (44.3, 66.1), (44.9, 64.2), (44.8, 62.2), (44.0, 60.7),
           (cx - 0.6, cy + 0.2)]                                  # the cardia, left side
    img = full_hi(lambda d: d.polygon([(x * HI, y * HI) for x, y in closed_smooth(pts)],
                                      fill=255))
    # A finger's width of the duodenum, leaving the pylorus.
    tube(ImageDraw.Draw(img), smooth_path([(37.0, 66.8), (35.4, 66.9), (34.3, 67.9)]), [0.95, 0.8])
    folds = full_hi()
    fd = ImageDraw.Draw(folds)
    for line in ([(46.6, 61.0), (48.4, 63.6), (49.0, 66.8), (47.6, 69.6), (44.6, 70.7),
                  (41.4, 70.0), (39.2, 68.6)],
                 [(48.8, 60.4), (50.7, 63.0), (51.2, 66.4), (50.0, 69.6)],
                 [(36.9, 66.2), (37.0, 67.9)]):
        tube(fd, smooth_path(line), [0.2])
    return img, Image.composite(folds, full_hi(), img)


def food_pipe_hi(to):
    """The food pipe (oesophagus): behind the windpipe from the throat, a
    little to the body's left in the neck, back to the middle behind the
    heart, then forward and to the left through the diaphragm into the top
    of the stomach (CARDIA). Its path follows the anatomy books; DBCLS's
    drawing leaves it out, being hidden from the front."""
    cardia = (CARDIA[0], CARDIA[1] + 0.3)
    pts = [to(x, y) for x, y in [(291, 128), (294, 160), (295, 195), (292, 228), (290, 258),
                                 (292, 285)]]
    pts += [((pts[-1][0] + cardia[0]) / 2 + 0.2, (pts[-1][1] + cardia[1]) / 2 - 0.2), cardia]
    path = smooth_path(pts)
    img = full_hi(lambda d: tube(d, path, [0.82 + 0.1 * math.sin(i / len(path) * 9.0)
                                           for i in range(len(path))]))
    lumen = full_hi(lambda d: tube(d, path[1:-1], [0.18]))
    return img, lumen


def spinal_cord_hi(to, brain_hi):
    """The spinal cord as the front view shows it inside its column: down
    the middle from the brain stem, thicker where the arms' nerves leave
    (the neck) and the legs' (the lower back), ending in a point at the
    first lumbar vertebra; below it the bundle of roots (cauda equina) to
    the sacrum, and a pair of nerve roots at every vertebra -- 31 pairs."""
    _bx, by, _bw, bh = bbox_of(brain_hi)
    top = by + bh - 1.0
    conus = to(289.5, 346)[1]
    end = to(289.5, 466)[1]
    c = HALF

    def radius(y):
        t = (y - top) / (conus - top)
        r = 0.62 + 0.22 * math.exp(-((t - 0.18) / 0.10) ** 2) + 0.18 * math.exp(-((t - 0.86) / 0.06) ** 2)
        return r if t < 0.92 else max(0.2, r * (1 - (t - 0.92) / 0.08 * 0.8))

    def paint(d):
        ys = [top + (conus - top) * i / 60 for i in range(61)]
        tube(d, [(c, y) for y in ys], [radius(y) for y in ys])
        for dx in (-0.45, -0.15, 0.15, 0.45):
            tube(d, [(c, conus - 0.5), (c + dx, end)], [0.16, 0.12])
        levels = 31
        for i in range(levels):
            y = top + 0.8 + (end - top - 1.5) * i / (levels - 1)
            below = y > conus
            out = 1.8 + (0.9 if below else 0) + (0.5 if i < 8 else 0)
            drop = 0.6 + (1.4 if below else 0.35 * i / levels)
            for side in (-1, 1):
                x0 = c + side * (0.45 if below else radius(min(y, conus)) * 0.9)
                tube(d, [(x0, y), (c + side * out, y + drop)], [0.2, 0.14])
    return full_hi(paint)


# The kidneys' middles, in tools/human_skeleton.svg's coordinates. Its
# vertebrae, read off the drawing: the twelfth thoracic from y 335 to 348,
# then the lumbar ones, the first 348-362, the second 362-377, the third
# 377-394. Each kidney runs from the twelfth thoracic to the third lumbar,
# the right one (the viewer's left) a little lower, pushed down by the
# liver; each a hand's width from the middle, its dent just outside the
# vertebrae's bodies.
KIDNEYS = [(258, 372, -1), (321, 364, 1)]


def kidneys_hi(to):
    """Two kidneys, bean-shaped, at the back either side of the spine
    (KIDNEYS), the right (the viewer's left) a little lower under the liver,
    each tilted with its top towards the middle; the dent of each faces the
    spine. Folds: the renal pelvis that collects the urine at the dent."""
    img, pelvis = full_hi(), full_hi()
    d, pd = ImageDraw.Draw(img), ImageDraw.Draw(pelvis)
    k = (to(300, 0)[0] - to(290, 0)[0]) / 10
    for cx, cy, side in KIDNEYS:
        mx, my = to(cx, cy)
        a = 0.16 * side   # top towards the middle
        rx, ry = 15 * k, 27 * k
        poly = [(mx + rx * math.cos(t) * math.cos(a) - ry * math.sin(t) * math.sin(a),
                 my + rx * math.cos(t) * math.sin(a) + ry * math.sin(t) * math.cos(a))
                for t in [i * 2 * math.pi / 64 for i in range(64)]]
        d.polygon([(x * HI, y * HI) for x, y in poly], fill=255)
        hx = mx - side * rx * 1.05          # the dent, on the side towards the spine
        r = rx * 0.55 * HI
        d.ellipse([hx * HI - r, my * HI - r, hx * HI + r, my * HI + r], fill=0)
        tube(pd, [(hx - side * rx * 0.15, my), (mx + side * rx * 0.2, my - ry * 0.35)], [0.45, 0.22])
        tube(pd, [(hx - side * rx * 0.15, my), (mx + side * rx * 0.2, my + ry * 0.38)], [0.45, 0.22])
        tube(pd, [(hx - side * rx * 0.15, my), (mx + side * rx * 0.35, my)], [0.4, 0.2])
    return img, Image.composite(pelvis, full_hi(), img)


def diaphragm_hi(lungs_hi):
    """The diaphragm: a dome of muscle under the lungs, a band along their
    bases joined under the heart."""
    small = lungs_hi.resize((W * 4, H * 4), Image.BOX)
    px = small.load()
    pts = []
    for x in range(small.size[0]):
        ys = [y for y in range(small.size[1]) if px[x, y] >= 128]
        if ys:
            pts.append((x / 4.0, max(ys) / 4.0 + 0.4))
    # Under the heart the lungs part: bridge the gap at the higher of its ends.
    xs = [p[0] for p in pts]
    gap = [i for i in range(1, len(pts)) if pts[i][0] - pts[i - 1][0] > 0.5]
    if gap:
        i = gap[0]
        a, b = pts[i - 1], pts[i]
        mid_y = min(a[1], b[1]) - 0.6
        pts = pts[:i] + [(a[0] + (b[0] - a[0]) * t / 6, mid_y + (max(a[1], b[1]) - mid_y) * 0)
                         for t in range(1, 6)] + pts[i:]
    # A moving average, so the band is a curve rather than the lungs' steps.
    sm = []
    for i in range(len(pts)):
        win = pts[max(0, i - 6):i + 7]
        sm.append((pts[i][0], sum(p[1] for p in win) / len(win)))
    return full_hi(lambda d: tube(d, sm[::2], [0.75]))


def muscle_hi(to, ends, width, place):
    """A muscle on the figure's left half: a spindle between its two ends
    (the original's coordinates, moved by `place` with the bone it lies
    on), `width` across its belly."""
    (x0, y0), (x1, y1) = place(to(*ends[0])), place(to(*ends[1]))
    k = (to(300, 0)[0] - to(290, 0)[0]) / 10
    n = 24
    pts = [(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n) for i in range(n + 1)]
    radii = [max(0.3, width * k / 2 * math.sin(math.pi * (0.12 + 0.76 * i / n))) for i in range(n + 1)]
    return figure_hi(lambda d: tube(d, pts, radii))


# Joints, in the original's coordinates: (x, y, radius) on the left half.
JOINTS = {"shoulder": (192, 212, 17), "elbow": (160, 354, 12), "hip": (244, 497, 18),
          "knee": (256, 702, 16), "ankle": (263, 912, 11)}
MUSCLES = {"biceps": (((187, 238), (167, 336)), 20),
           "quadriceps": (((232, 522), (252, 684)), 38),
           "calf": (((236, 722), (246, 838)), 26)}
# The bone each joint and muscle moves with when the skeleton is fitted.
FOLLOWS = {"shoulder": "humerus", "elbow": "humerus", "hip": "thigh", "knee": "thigh",
           "ankle": "shank", "biceps": "humerus", "quadriceps": "thigh", "calf": "shank"}


def finish(name, hi, folds_hi=None, threshold=128, mirror=False):
    """A part from its figure-sized image: (name, x, y, w, h, rows, outlines,
    folds, mirror). A mirrored part keeps its LEFT half, and its outlines are
    in the figure's coordinates, cut at the middle; any other part's are
    relative to its own box."""
    if mirror and hi.size[0] != HALF * HI:
        hi = hi.crop((0, 0, HALF * HI, H * HI))
    x, y, w, h, rows, loops = hi_parts(hi, threshold=threshold)
    folds = []
    if folds_hi is not None:
        if mirror and folds_hi.size[0] != HALF * HI:
            folds_hi = folds_hi.crop((0, 0, HALF * HI, H * HI))
        if folds_hi.getbbox():
            folds = [[(px_ / HI, py_ / HI) for px_, py_ in loop]
                     for loop in trace(folds_hi.point(lambda v: 1 if v >= 128 else 0, "1"))]
            folds = [simplify(l, 0.04) for l in folds if len(l) >= 4]
    if not mirror:
        loops = [[(px_ - x, py_ - y) for px_, py_ in l] for l in loops]
        folds = [[(px_ - x, py_ - y) for px_, py_ in l] for l in folds]
    return (name, x, y, w, h, rows, loops, folds, mirror)


def main():
    subs = fit(load_outline())
    cov = coverage(subs)
    # Symmetrical: the left half, and its mirror. Averaging the two halves
    # instead left the host's edge at half strength wherever the drawing's
    # sides differ, which read as a second outline.
    mask = [[cov[y][x if x < HALF else W - 1 - x] >= THRESHOLD for x in range(W)] for y in range(H)]
    MASK_ROWS[:] = mask
    to, back = organ_transform()

    hi = {}
    shade = {}
    for name, (osubs, coloured) in load_organs().items():
        hi[name] = svg_organ_hi(osubs)
        if name in DETAIL:
            shade[name] = svg_shading_hi(coloured, DETAIL[name], hi[name])
    hi["heart"] = heart_hi(bbox_of(hi["lungs"]))
    wx, wy, ww, wh = bbox_of(hi["windpipe"])
    carina = (HALF, wy + wh - 0.4)
    main_bronchi, tree, rbox, lbox = bronchi(hi["lungs"], carina)
    lungs_only = hi["lungs"]
    hi["lungs"] = ImageChopsMax(ImageChopsMax(lungs_only, hi["windpipe"]), main_bronchi)
    shade["lungs"] = ImageChopsMax(Image.composite(tree, full_hi(), hi["lungs"]),
                                   fissures(lungs_only, rbox, lbox))
    hi["windpipe"] = ImageChopsMax(hi["windpipe"], main_bronchi)
    if "windpipe" in shade:
        shade["windpipe"] = Image.composite(shade["windpipe"], full_hi(), hi["windpipe"])
    floor = floor_of(ImageChopsMax(lungs_only, hi["heart"]))
    hi["liver"], shade["liver"] = liver_hi(floor)
    hi["stomach"], shade["stomach"] = stomach_hi(floor)
    hi["food_pipe"], shade["food_pipe"] = food_pipe_hi(to)
    hi["spinal_cord"] = spinal_cord_hi(to, hi["brain"])
    hi["kidneys"], shade["kidneys"] = kidneys_hi(to)
    hi["diaphragm"] = diaphragm_hi(lungs_only)

    bones, fitted = skeleton_art(to, back)
    bones = [b + (True,) for b in bones]

    def place(name):
        return lambda p: affine_apply(fitted[FOLLOWS[name]], p)

    thresholds = {"spinal_cord": 70, "food_pipe": 110}
    organs = [finish(n, hi[n], shade.get(n), thresholds.get(n, 128)) for n in ORGAN_NAMES]
    organs += [finish(n, muscle_hi(to, *MUSCLES[n], place(n)), None, 128, True) for n in MUSCLES]
    joints = {n: (place(n)(to(x, y)), r * (to(300, 0)[0] - to(290, 0)[0]) / 10)
              for n, (x, y, r) in JOINTS.items()}

    write_preview(subs, mask, organs, bones)
    write_sources(subs, mask, organs, bones, joints)


def ImageChopsMax(a, b):
    from PIL import ImageChops
    return ImageChops.lighter(a, b)


def write_preview(subs, mask, organs, bones):
    """docs/humanbody-art.png: the board's figure with every organ, then its
    skeleton, at 4x; then the PC build's drawing of the same, smooth."""
    z = 4
    tints = [(220, 170, 60), (70, 160, 200), (220, 110, 170), (190, 30, 50), (120, 50, 30),
             (230, 130, 50), (170, 100, 70), (200, 200, 40), (90, 200, 120), (240, 240, 90),
             (160, 60, 160), (200, 80, 80), (230, 90, 90), (230, 90, 90), (230, 90, 90)]

    def back_to_front(parts):
        # The organs behind the others first, so the stomach and the liver
        # are seen in front of the gut, as they are.
        back = ("kidneys", "intestines")
        return sorted(enumerate(parts), key=lambda ip: ip[1][0] not in back)

    def board(parts, bone_view):
        sheet = Image.new("RGB", (W * z, H * z), (60, 60, 66))
        sd = ImageDraw.Draw(sheet)
        for y in range(H):
            for x in range(W):
                if mask[y][x]:
                    sd.rectangle([x * z, y * z, x * z + z - 1, y * z + z - 1], fill=(120, 120, 140))
        for i, p in back_to_front(parts):
            name, ox, oy, ow, oh, rows, loops, folds, mirror = p
            tint = (225, 220, 200) if bone_view else tints[i % len(tints)]
            for y in range(oh):
                for x in range(ow):
                    if rows[y][x]:
                        for xx in ([ox + x, W - 1 - (ox + x)] if mirror else [ox + x]):
                            sd.rectangle([xx * z, (oy + y) * z, xx * z + z - 1,
                                          (oy + y) * z + z - 1], fill=tint)
        return sheet

    def smooth(parts, bone_view):
        S = z * 3
        img = Image.new("RGB", (W * S, H * S), (60, 60, 66))
        body = Image.new("L", img.size, 0)
        for s in subs:
            layer = Image.new("L", img.size, 0)
            ImageDraw.Draw(layer).polygon([(x * S, y * S) for x, y in s], fill=255)
            body = Image.frombytes("L", img.size, bytes(a ^ b for a, b in zip(body.tobytes(), layer.tobytes())))
        img.paste((120, 120, 140), (0, 0), body)
        for i, p in back_to_front(parts):
            name, ox, oy, ow, oh, rows, loops, folds, mirror = p
            tint = (225, 220, 200) if bone_view else tints[i % len(tints)]
            dark = tuple(int(c * 0.62) for c in tint)
            for group, col in ((loops, tint), (folds, dark)):
                m = Image.new("1", img.size, 0)
                for l in group:
                    for mir in ([False, True] if mirror else [False]):
                        layer = Image.new("1", img.size, 0)
                        pts = [((W - x if mir else x) + (0 if mirror else ox), y + (0 if mirror else oy))
                               for x, y in l]
                        ImageDraw.Draw(layer).polygon([(x * S, y * S) for x, y in pts], fill=1)
                        m = ImageChops.logical_xor(m, layer)
                img.paste(col, (0, 0), m.convert("L"))
        return img.resize((W * z, H * z), Image.LANCZOS)

    tiles = [board(organs, False), board(bones, True), smooth(organs, False), smooth(bones, True)]
    prev = Image.new("RGB", (len(tiles) * (W * z + 10) + 10, H * z + 20), (60, 60, 66))
    for i, t in enumerate(tiles):
        prev.paste(t, (10 + i * (W * z + 10), 10))
    os.makedirs(os.path.join(ROOT, "docs"), exist_ok=True)
    prev.save(os.path.join(ROOT, "docs", "humanbody-art.png"))


def pack(parts):
    table, bits = [], []
    for name, ox, oy, ow, oh, rows, loops, folds, mirror in parts:
        table.append("    {%d, %d, %d, %d, %d, %s},   // %s"
                     % (ox, oy, ow, oh, len(bits), "true" if mirror else "false", name))
        for r in rows:
            for b in range(0, ow, 8):
                v = 0
                for k in range(8):
                    if b + k < ow and r[b + k]:
                        v |= 0x80 >> k
                bits.append(v)
    return table, bits


def host_block(parts, symbol, folds_symbol, ns):
    entries = []
    for name, ox, oy, ow, oh, rows, loops, folds, mirror in parts:
        entries.append((name, loops, W if mirror else ow, H if mirror else oh, mirror))
    detailed = [p for p in parts if p[7]]
    for p in detailed:
        entries.append((p[0] + " (folds)", p[7], W if p[8] else p[3], H if p[8] else p[4], p[8]))
    code = emit_shapes("", "", entries, symbol)
    code = code.split('#include "HostPictureArt.h"', 1)[1]
    code = code.replace("namespace {", "namespace %s {" % ns).replace(
        "}   // namespace", "}   // namespace %s" % ns).replace(
        "{XY", "{%s::XY" % ns).replace(", ENDS", ", %s::ENDS" % ns)
    code += "\n/* %s[%d + n] is the folds of the part that names n here, in order. */\n" % (
        symbol, len(parts))
    code += "const uint8_t %s_PARTS = %d;\n" % (symbol, len(parts))
    code += "const int8_t %s[%d] = {%s};\n" % (
        folds_symbol, len(parts),
        ", ".join(str(detailed.index(p)) if p in detailed else "-1" for p in parts))
    return code


def write_sources(subs, mask, organs, bones, joints):
    names = ORGAN_NAMES + list(MUSCLES)
    joint_lines = "\n".join(
        "constexpr Joint JOINT_%s = {%d, %d, %d};" % (n.upper(), round(c[0] - 0.5), round(c[1] - 0.5),
                                                      max(2, round(r)))
        for n, (c, r) in joints.items())
    header = header_for(".h") + '''
#pragma once

#include <stdint.h>

/* Human Body's figure -- GENERATED by tools/gen_body_art.py from
 * tools/human_body.svg (public domain, Wikimedia Commons), with organs and
 * bones from tools/human_organs.svg and tools/human_skeleton.svg (DBCLS,
 * CC BY 4.0). Do not edit.
 *
 * A body standing in the anatomical position, W x H canvas pixels, as a
 * one-bit mask of its LEFT half: HALF_BYTES bytes a row, bit 7 of the first
 * byte leftmost. The right half is the left mirrored about the middle,
 * because the figure is made symmetrical. */
namespace HumanBodyArt {

constexpr uint8_t W = %d;
constexpr uint8_t H = %d;
constexpr uint8_t HALF_BYTES = %d;

extern const uint8_t MASK[H][HALF_BYTES];

/* A part the game lights, a one-bit mask of its own box on the figure (x, y
 * from the figure's top left, in its pixels), (w + 7) / 8 bytes a row, bit 7
 * leftmost, at BITS + offset. A mirrored part is the left half of a pair, or
 * of something across the middle, and is drawn again mirrored about the
 * figure's middle, as the body is. */
struct PartArt {
    uint8_t x, y, w, h;
    uint16_t offset;
    bool mirror;
};

/* The organs and muscles. PanelArt's PICTURE_ORGAN pictures follow this
 * order. */
enum Organ : uint8_t {
%s
    ORGAN_COUNT
};

/* The bones, in HumanBodyCourse's order from SKULL. PanelArt's
 * PICTURE_BONE pictures follow this order. */
enum Bone : uint8_t {
%s
    BONE_COUNT
};

extern const PartArt ORGANS[ORGAN_COUNT];
extern const PartArt BONES[BONE_COUNT];
extern const uint8_t BITS[];

/* The joints, centre and radius, on the figure's left half: each is drawn
 * again mirrored. */
struct Joint {
    uint8_t x, y, r;
};
%s

}   // namespace HumanBodyArt
''' % (W, H, HALF // 8, "\n".join("    ORGAN_%s," % n.upper() for n in names),
       "\n".join("    BONE_%s," % n.upper() for n in BONE_NAMES), joint_lines)

    body = [header_for(".cpp").rstrip("\n"), "",
            '#include "HumanBodyArt.h"', "",
            "/* GENERATED by tools/gen_body_art.py. Do not edit. */", "",
            "namespace HumanBodyArt {", "",
            "const uint8_t MASK[H][HALF_BYTES] = {"]
    for y in range(H):
        row = []
        for b in range(HALF // 8):
            v = 0
            for k in range(8):
                if mask[y][b * 8 + k]:
                    v |= 0x80 >> k
            row.append("0x%02X" % v)
        body.append("    {%s},   // %d" % (", ".join(row), y))
    body += ["};", ""]
    otable, bits = pack(organs)
    btable, bbits = pack(bones)
    btable = [re.sub(r"(\{\d+, \d+, \d+, \d+, )(\d+)", lambda m: m.group(1) + str(int(m.group(2)) + len(bits)), t)
              for t in btable]
    bits += bbits
    body += ["const PartArt ORGANS[ORGAN_COUNT] = {"] + otable + ["};", ""]
    body += ["const PartArt BONES[BONE_COUNT] = {"] + btable + ["};", ""]
    body.append("// %d bytes" % len(bits))
    body.append("const uint8_t BITS[] = {")
    for i in range(0, len(bits), 12):
        body.append("    " + " ".join("0x%02X," % v for v in bits[i:i + 12]))
    body += ["};", "", "}   // namespace HumanBodyArt", ""]

    host_subs = [simplify(c, 0.04) for c in (clip_left(s, HALF) for s in subs) if len(c) >= 3]
    host = emit_shapes(header_for(".cpp"),
                       "GENERATED by tools/gen_body_art.py from tools/human_body.svg "
                       "(public domain), tools/human_organs.svg and tools/human_skeleton.svg "
                       "(DBCLS, CC BY 4.0). Do not edit.",
                       [("the body", host_subs, W, H, True)], "BODY_SHAPE")
    host = host.rstrip("\n") + "\n\n/* The organs and muscles. */\n" + \
        host_block(organs, "ORGAN_SHAPES", "ORGAN_FOLDS", "organs") + \
        "\n/* The bones. */\n" + host_block(bones, "BONE_SHAPES", "BONE_FOLDS", "bones")

    open(os.path.join(ROOT, "src", "games", "HumanBodyArt.h"), "w", encoding="utf-8",
         newline="").write(header)
    open(os.path.join(ROOT, "src", "games", "HumanBodyArt.cpp"), "w", encoding="utf-8",
         newline="").write("\n".join(body))
    open(os.path.join(ROOT, "host", "src", "HostBodyArt.cpp"), "w", encoding="utf-8",
         newline="").write(host)
    print("board bits: %d bytes (%d organs and muscles, %d bones)" % (len(bits), len(organs), len(bones)))
    print("wrote src/games/HumanBodyArt.{h,cpp}, host/src/HostBodyArt.cpp and "
          "docs/humanbody-art.png -- look at the preview")


if __name__ == "__main__":
    main()
