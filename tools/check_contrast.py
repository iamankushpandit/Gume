#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Check every theme's palette for readable contrast, and say where it fails.

WHY THIS EXISTS

Nine palettes were chosen by eye, and by eye is how a pairing like grey-on-grey
survives: each colour looks right on its own and the combination is never
measured. The console is read by young players, through a resistive overlay that
diffuses everything behind it, so a pairing that is merely "fine" on a monitor
is not fine here.

So the palette is measured, with the same arithmetic the web uses -- WCAG 2
relative luminance and contrast ratio. It is not a perfect model of a diffused
TFT, but it is a floor, it is objective, and it catches the failures that
matter: text that disappears into what it sits on.

THE THRESHOLDS, AND WHY THEY ARE NOT ALL 4.5

  TEXT    4.5:1  body text, the WCAG AA figure for normal-size type
  LARGE   3.0:1  text drawn at font 4 and bigger -- titles, the clock
  GRAPHIC 3.0:1  something you have to SEE but not read: badges, bars, icons
  HAIRLINE 1.6:1 an outline. Its job is to separate two areas that are already
                 distinct; holding it to 3:1 would forbid a subtle border,
                 which is a real design, and the panel shows a 1.6 edge.

Run it after touching PALETTES in src/ui/Ui.cpp, and read the failures rather
than tuning until the number passes: "muted is 3.9 on surface" usually means
the theme wants a different muted, not a nudged one.

THE COLOUR-SAFE THEME IS ALSO CHECKED THROUGH THREE KINDS OF COLOUR VISION

A theme offered to players who see colour differently makes a promise the
ratios above cannot test: that a right answer and a wrong one, and the three
launcher tiles, can be told apart WITHOUT their hue. So each colour in it is
put through a simulation of protanopia, deuteranopia and tritanopia (Machado,
Oliveira and Fernandes 2009, severity 1.0, applied in linear RGB) and the
pairs are measured by luminance ratio in each view as well as in normal
vision -- see CVD_SAFE_THEMES and cvd_pairs(). Right, wrong and warning are
measured again as the words Ui::readOn() draws in them on each ground. The simulation is a model and
the panel is not a monitor, so this is a floor again, not a proof; the theme
sheets, put through the same matrices, are what to look at.

WORDS AND LABELS THAT TAKE A STATUS COLOUR ARE MEASURED THE WAY THEY ARE DRAWN

success, error and warning are held to GRAPHIC on a theme's grounds: they are
chosen to be seen. Words drawn in them have to be read, so the firmware draws
them through Ui::readOn(), and a label on a fill of one through Ui::inkFor().
Both are restated here and measured on every ground and fill (words()), with
Chess's rings on its two wooden squares (chess_rings()).

That arithmetic passes whatever the screens do, so the source is read as well
(scan_source()): a status colour used bare as the ink of words, a fixed colour
used for words on one of the theme's grounds, or a fixed black, white or ground
colour used as the ink on a status fill, fails with its file and line. The
functions that draw words in an ink they are handed are found from the source
(ink_helpers()), so a new one is covered from the commit that adds it. What it
cannot judge: a colour kept in a table or a member, and a fixed colour drawn
where the ground is not named beside it. Pocket's wrong answers were black on near-black in eight places
while every number in the palette table was fine.
"""

import io
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
UI = os.path.join(ROOT, "src", "ui", "Ui.cpp")

TEXT = 4.5
LARGE = 3.0
GRAPHIC = 3.0
HAIRLINE = 1.6
# Ui::onFillSoft()'s mix, restated. Change it in both or the check lies.
SOFT_MIX = 88

# Themes that promise to work for colour-blind players, by the name at the head
# of their palette row. Only these are held to the floors below: the other
# themes were never designed for it and say nothing about it.
CVD_SAFE_THEMES = ("Colour-safe",)

# Machado, Oliveira & Fernandes (2009), severity 1.0, on linear RGB.
CVD = {
    "protanopia": ((0.152286, 1.052583, -0.204868),
                   (0.114503, 0.786281, 0.099216),
                   (-0.003882, -0.048116, 1.051998)),
    "deuteranopia": ((0.367322, 0.860646, -0.227968),
                     (0.280085, 0.672501, 0.047413),
                     (-0.011820, 0.042940, 0.968881)),
    "tritanopia": ((1.255528, -0.076749, -0.178779),
                   (-0.078411, 0.930809, 0.147602),
                   (0.004733, 0.691367, 0.303900)),
}
# Right and wrong: the one pairing whose confusion costs a player something.
CVD_MEANING = 1.5
# The tiles: three kinds of tile on the first screen anyone sees.
CVD_TILES = 1.3
# The accent and the warning against right and wrong. Always a different
# shape (a labelled button, an arrow) from a right or wrong mark, so a smaller
# step is enough -- and on one ground there is not room in luminance for four
# colours 1.5x apart in all four views at once, which was measured, not
# assumed.
CVD_OTHER = 1.2


def rgb565_to_rgb(value):
    r = (value >> 11) & 0x1F
    g = (value >> 5) & 0x3F
    b = value & 0x1F
    # Replicate the high bits into the low ones, which is what the panel does.
    return (r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)


def luminance(rgb):
    def channel(c):
        c /= 255.0
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    r, g, b = (channel(c) for c in rgb)
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def ratio(a, b):
    la, lb = luminance(a), luminance(b)
    hi, lo = max(la, lb), min(la, lb)
    return (hi + 0.05) / (lo + 0.05)


def _linear(c):
    c /= 255.0
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def _encode(c):
    c = min(1.0, max(0.0, c))
    c = c * 12.92 if c <= 0.0031308 else 1.055 * c ** (1 / 2.4) - 0.055
    return int(round(c * 255))


def simulate(rgb, kind):
    """`rgb` as a player with `kind` of colour vision sees it, back in sRGB.
    tools/gen_screens.py --themes uses this too, for the simulated sheets."""
    lin = [_linear(c) for c in rgb]
    m = CVD[kind]
    return tuple(_encode(sum(m[i][j] * lin[j] for j in range(3))) for i in range(3))


def cvd_pairs():
    """(role, role, floor, why) for a colour-safe theme."""
    return [
        ("success", "error", CVD_MEANING, "right and wrong"),
        ("tile0", "tile1", CVD_TILES, "launcher tiles 1 and 2"),
        ("tile1", "tile2", CVD_TILES, "launcher tiles 2 and 3"),
        ("tile0", "tile2", CVD_TILES, "launcher tiles 1 and 3"),
        ("accent", "success", CVD_OTHER, "a primary action against right"),
        ("accent", "error", CVD_OTHER, "a primary action against wrong"),
        ("warning", "success", CVD_OTHER, "a warning against right"),
        ("warning", "error", CVD_OTHER, "a warning against wrong"),
    ]


def check_cvd(p):
    """Problems for one colour-safe theme, in every view including normal."""
    out = []
    colours = {r: rgb565_to_rgb(p[r]) for r in ("success", "error", "warning", "accent")}
    for i, t in enumerate(p["tile"]):
        colours["tile%d" % i] = rgb565_to_rgb(t)
    views = [("normal vision", None)] + [(k, k) for k in CVD]
    for a, b, floor, why in cvd_pairs():
        for view, kind in views:
            ca, cb = colours[a], colours[b]
            if kind:
                ca, cb = simulate(ca, kind), simulate(cb, kind)
            r = ratio(ca, cb)
            if r < floor:
                out.append("%s: %s and %s differ by only %.2f:1 in %s, needs %.1f -- %s"
                           % (p["name"], a, b, r, view, floor, why))
    # Right and wrong still have to be SEEN, on the ground and on a card,
    # through each simulation -- protanopia darkens a red towards the ground.
    for role in ("success", "error"):
        for kind in CVD:
            for ground in ("bg", "surface"):
                r = ratio(simulate(rgb565_to_rgb(p[role]), kind),
                          simulate(rgb565_to_rgb(p[ground]), kind))
                if r < GRAPHIC:
                    out.append("%s: %s on %s is %.1f:1 in %s, needs %.1f"
                               % (p["name"], role, ground, r, kind, GRAPHIC))
    # Words are drawn in what Ui::readOn() makes of a colour, which is lighter
    # or darker than the colour itself where it has to be, and so can bring
    # right and wrong together: on the panel they were 1.29:1 apart while the
    # colours above were 1.58. So the words are held to the same floors, on
    # each ground, and have to be seen on it in every view.
    for ground in ("bg", "surface", "panel"):
        words_in = {r: rgb565_to_rgb(read_on(p, p[r], p[ground])) for r in STATUS}
        for view, kind in views:
            seen = {r: simulate(c, kind) if kind else c for r, c in words_in.items()}
            under = rgb565_to_rgb(p[ground])
            under = simulate(under, kind) if kind else under
            for a, b, floor, why in cvd_pairs():
                if a in seen and b in seen and ratio(seen[a], seen[b]) < floor:
                    out.append("%s: %s and %s words on %s differ by only %.2f:1 in %s, "
                               "needs %.1f -- %s" % (p["name"], a, b, ground,
                                                     ratio(seen[a], seen[b]), view, floor, why))
            for r in STATUS:
                if ratio(seen[r], under) < GRAPHIC:
                    out.append("%s: %s words on %s are %.1f:1 in %s, needs %.1f"
                               % (p["name"], r, ground, ratio(seen[r], under), view, GRAPHIC))
    return out


def on_fill(rgb):
    """Ui::onFill(): black or white, whichever can be read on this fill."""
    return (0, 0, 0) if luminance(rgb) > 0.179 else (255, 255, 255)


def on_fill_soft(rgb):
    """Ui::onFillSoft(): SOFT_MIX of the way towards that ink -- unless the
    fill is too mid-tone to allow it, in which case the full ink."""
    ink = on_fill(rgb)
    soft = tuple(int(f + (i - f) * SOFT_MIX / 100) for f, i in zip(rgb, ink))
    return soft if ratio(soft, rgb) >= TEXT else ink


def mix565(a, b, pct):
    """Ui::mix(): per channel, truncating towards `a` as the C++ does."""
    out = []
    for shift, mask in ((11, 0x1F), (5, 0x3F), (0, 0x1F)):
        fa, fb = (a >> shift) & mask, (b >> shift) & mask
        out.append(fa + int((fb - fa) * pct / 100))
    return (out[0] << 11) | (out[1] << 5) | out[2]


def ratio565(a, b):
    return ratio(rgb565_to_rgb(a), rgb565_to_rgb(b))


def ink_for(p, ground):
    """Ui::inkFor(): the theme's text, its bar text, or black or white -- and
    on the bar the bar's own first, which is the title's beside a sign."""
    on_bar = ground == p["bar"] and ground not in (p["surface"], p["bg"])
    for ink in ((p["barText"], p["text"]) if on_bar else (p["text"], p["barText"])):
        if ratio565(ink, ground) >= TEXT:
            return ink
    return 0x0000 if on_fill(rgb565_to_rgb(ground)) == (0, 0, 0) else 0xFFFF


def seen_on(p, colour, ground):
    """Ui::seenOn(): the colour where it can be seen, else the ink."""
    return colour if ratio565(colour, ground) >= GRAPHIC else ink_for(p, ground)


def read_on(p, colour, ground):
    """Ui::readOn(): the colour where it can be read, else the nearest quarter
    step towards the ink that can."""
    if ratio565(colour, ground) >= TEXT:
        return colour
    ink = ink_for(p, ground)
    for pct in (25, 50, 75):
        step = mix565(colour, ink, pct)
        if ratio565(step, ground) >= TEXT:
            return step
    return ink


def grey_of(value):
    """Grey::of(): the colour's brightness as one of the panel's 32 greys."""
    r, g, b = (value >> 11) & 0x1F, (value >> 5) & 0x3F, value & 0x1F
    level = b if value == grey_at(b) else (r * 2 * 77 + g * 150 + b * 2 * 29 + 256) // 512
    return grey_at(level)


def grey_at(level):
    return (level << 11) | ((level * 2 + (level >> 4)) << 5) | level


def grey_ink(ground):
    """Grey::inkOn(): the faintest grey that can be read on a dimmed tile."""
    light = on_fill(rgb565_to_rgb(ground)) == (0, 0, 0)
    levels = range(ground & 0x1F, -1, -1) if light else range(ground & 0x1F, 32)
    return next((grey_at(v) for v in levels if ratio565(grey_at(v), ground) >= TEXT),
                grey_at(levels[-1]))


STATUS = ("success", "error", "warning")


def words(p):
    """(what, on what, ratio, floor, why) for words in a status colour on every
    ground, and for the label on every fill that means something."""
    out = []
    for role in STATUS + ("accent",):
        for ground in ("bg", "surface", "panel"):
            out.append(("%s words" % role, ground,
                        ratio565(read_on(p, p[role], p[ground]), p[ground]), TEXT,
                        "words drawn in a colour that means something"))
    fills = [(role, p[role]) for role in STATUS + ("accent",)]
    fills.append(("OK key", mix565(p["panel"], p["success"], 60)))    # Ui::goFill()
    fills.append(("DEL key", mix565(p["panel"], p["error"], 60)))     # Ui::stopFill()
    dimmed = grey_of(p["panel"])
    out.append(("title and subtitle", "a dimmed tile", ratio565(grey_ink(dimmed), dimmed), TEXT,
                "a game this console does not play, in greys (src/ui/GreyRenderer.h)"))
    for name, fill in fills:
        out.append(("label", name, ratio565(ink_for(p, fill), fill), TEXT,
                    "a right or wrong answer, Sure?, OK and DEL"))
    return out


CHESS = os.path.join(ROOT, "src", "games", "ChessDraw.cpp")


def chess_woods():
    """The two squares' colours, read out of ChessDraw.cpp."""
    src = io.open(CHESS, encoding="utf-8").read()
    m = re.search(r"fill = light \? Ui::rgb\((\d+), (\d+), (\d+)\) : "
                  r"Ui::rgb\((\d+), (\d+), (\d+)\)", src)
    if not m:
        raise SystemExit("could not find the squares' colours in ChessDraw.cpp")
    v = [int(x) for x in m.groups()]

    def pack(r, g, b):
        return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
    return (("the light square", pack(*v[:3])), ("the dark square", pack(*v[3:])))


ELEMENT_GROUPS = os.path.join(ROOT, "src", "games", "ElementGroups.h")


def element_marks(p):
    """The mark a gas or a liquid wears on Elements' chart, drawn in the
    symbol's ink: on its family's tint, and on that tint dimmed as
    ElementsGame::drawCell() dims it. And the line round each family against
    the dimmed squares, which are most of the chart."""
    with open(ELEMENT_GROUPS, encoding="utf-8") as f:
        table = re.search(r"TINTS\[10\] = \{(.*?)\n    \};", f.read(), re.S).group(1)
    tints = [tuple(int(v) for v in t) for t in re.findall(r"\{\s*(\d+),\s*(\d+),\s*(\d+)\}", table)]
    rows = [("element line", "family %d, dimmed" % i, ratio565(p["text"], mix565(r >> 3 << 11 | g >> 2 << 5 | b >> 3, p["bg"], 72)),
             GRAPHIC, "the line round a family") for i, (r, g, b) in enumerate(tints)]
    for family, at in (("transition", 2), ("nonmetal", 5), ("halogen", 6), ("noble gas", 7)):
        r, g, b = tints[at]
        tint = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3
        dim = mix565(tint, p["bg"], 72)
        ink = 0x0000 if on_fill(rgb565_to_rgb(tint)) == (0, 0, 0) else 0xFFFF
        rows += [("element mark", family, ratio565(ink, tint), GRAPHIC, "a gas's or a liquid's mark"),
                 ("element mark", family + ", dimmed", ratio565(seen_on(p, p["muted"], dim), dim), GRAPHIC, "the same, dimmed")]
    return rows


def signs(p):
    """The header's signs, on each ground a header has: the ink, the unlit
    part (Ui::signUnlit()), which has to be there and must not pass for lit,
    and the one colour, a low battery's red (Ui::drawBatteryBadge())."""
    rows = []
    for on in ("bar", "surface", "bg"):
        ground = p[on]
        ink = ink_for(p, ground)
        unlit = mix565(ground, ink, 38)
        rows += [("sign", on, ratio565(ink, ground), TEXT, "a header's signs"),
                 ("unlit sign", on, ratio565(unlit, ground), HAIRLINE, "an arc that is not lit"),
                 ("lit sign", "unlit", ratio565(ink, unlit), 2.0, "lit arcs apart from unlit"),
                 ("low battery", on, ratio565(read_on(p, p["error"], ground), ground), TEXT,
                  "the battery when it is low")]
    return rows


def chess_rings(p, woods):
    return [("move ring", name, ratio565(seen_on(p, p["success"], wood), wood), GRAPHIC,
             "Chess's legal moves have to be seen on both woods") for name, wood in woods]


# ---- the source: is the ink measured where it is drawn? ----------------------

STATUS_RE = re.compile(r"Ui::(?:success|error|warning)\(\)")
GROUND_RE = re.compile(r"Ui::(?:bg|panel|surface)\(\)")
# A colour no theme chose: a literal, or a constant whose name is in capitals
# (GREEN, YELLOW, SELECTED). Fine on a fill of the game's own; on a theme's
# ground, words in one have to be measured like any other.
FIXED_COLOUR_RE = re.compile(r"Ui::rgb\(|\b0x[0-9A-Fa-f]{4}\b|\b[A-Z][A-Z0-9_]{2,}\b")
FIXED_INK_RE = re.compile(r"\bTFT_(?:BLACK|WHITE)\b|Ui::(?:bg|panel|surface)\(\)")
MEASURED = ("readOn", "inkFor", "onFill", "onFillSoft", "seenOn")


def call_args(src, start):
    """The arguments of the call whose opening bracket is just before
    `start`, split at its own commas."""
    depth, out, at = 0, [], start
    for i in range(start, len(src)):
        ch = src[i]
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            if depth == 0:
                out.append(src[at:i])
                return out
            depth -= 1
        elif ch == "," and depth == 0:
            out.append(src[at:i])
            at = i + 1
    return out


def unmeasured(expr):
    """`expr` without the calls that measure: what is left is used bare."""
    while True:
        m = re.search(r"(?:Ui::)?\b(?:%s)\(" % "|".join(MEASURED), expr)
        if not m:
            return expr
        inner = ",".join(call_args(expr, m.end()))
        expr = expr[:m.start()] + "0" + expr[m.end() + len(inner) + 1:]


def strip_comments(src):
    """`src` with its comments blanked and its line numbers kept."""
    return re.sub(r"/\*.*?\*/|//[^\n]*",
                  lambda m: re.sub(r"[^\n]", " ", m.group(0)), src, flags=re.S)


def functions(src):
    """(name, [parameter names], body) for each function and each named
    lambda defined in `src`."""
    for m in re.finditer(r"^[ \t]*(?:[\w:<>&*]+[ \t]+)+[&*]?(?:\w+::)*(\w+)\("
                         r"|\bauto\s+(\w+)\s*=\s*\[[^\]]*\]\s*\(", src, re.M):
        if re.match(r"\s*(?:return|else|new|case)\b", m.group(0)):
            continue
        params = call_args(src, m.end())
        close = m.end() + len(",".join(params)) + 1
        brace = re.match(r"\s*(?:const\s*)?(?:override\s*)?\{", src[close:])
        if not brace:
            continue
        depth, start = 1, close + brace.end()
        for i in range(start, len(src)):
            depth += {"{": 1, "}": -1}.get(src[i], 0)
            if depth == 0:
                break
        names = [re.search(r"(\w+)\s*(?:=.*|\[\d*\])?$", p.strip(), re.S) for p in params]
        yield m.group(1) or m.group(2), [n.group(1) if n else "" for n in names], src[start:i]


def ink_helpers(sources):
    """{(name, how many parameters): {(which is the ink, the ground)}} for
    every function that draws words in an ink it is handed without measuring
    it. The ground is True for one of the theme's, a parameter's index, or
    None. Worked out from the source rather than listed: a list missed
    MoneyDraw's drawParts() and About's para() the first time."""
    defs = [d for src in sources for d in functions(src)]
    found = {}
    while True:
        before = sum(len(v) for v in found.values())
        for name, params, body in defs:
            def learn(ink, ground):
                ink = unmeasured(ink)
                for i, p in enumerate(params):
                    if not p or not re.search(r"\b%s\b(?!\s*[(.\[])" % p, ink):
                        continue
                    # Inside a condition it picks the colour; it is not one.
                    if re.search(r"\b%s\b[^?:]*\?" % p, ink):
                        continue
                    if any(re.search(r"\b%s\(" % f, a) for f in MEASURED for a in
                           re.findall(r"\b%s\s*=(?!=)([^;]*);" % p, body)):
                        continue
                    where = True if GROUND_RE.search(ground) else (
                        params.index(ground.strip()) if ground.strip() in params else None)
                    found.setdefault((name, len(params)), set()).add((i, where))
            for m in re.finditer(r"\bsetTextColor\(", body):
                args = call_args(body, m.end())
                learn(args[0], args[1] if len(args) > 1 else "")
            for m in re.finditer(r"\b(\w+)\(", body):
                args = call_args(body, m.end())
                for i, ground in list(found.get((m.group(1), len(args or [])), ())):
                    learn(args[i], "Ui::bg()" if ground is True
                          else args[ground] if ground is not None else "")
        if sum(len(v) for v in found.values()) == before:
            break
    # Drawn once with its ground and once without: the ground is known.
    for inks in found.values():
        known = {i for i, ground in inks if ground is not None}
        inks -= {(i, None) for i in known}
    # A call may leave the defaulted arguments off the end.
    for (name, count), inks in list(found.items()):
        for src in sources:
            for m in re.finditer(r"\b(?:void|bool|int16_t)\s+(?:\w+::)*%s\(" % name, src):
                params = call_args(src, m.end())
                if params and len(params) == count:
                    least = sum("=" not in p for p in params)
                    for n in range(least, count):
                        found.setdefault((name, n), set()).update(
                            (i, g) for i, g in inks if i < n and (g in (True, None) or g < n))
    return found


def colour_functions(sources):
    """Functions that hand back a bare status colour: a call to one is one."""
    return {name for src in sources for name, _, body in functions(src)
            if any(STATUS_RE.search(unmeasured(e)) for e in
                   re.findall(r"\breturn\b([^;]*);", body))} - {"success", "error", "warning"}


def arms(ink, ground):
    """[(ink, ground)] as they are drawn together: `on ? A : B` as the ink on
    `on ? C : D` is A on C and B on D, and never A on D."""
    a, b = (re.match(r"\s*([^?]+?)\s*\?(.*)$", e, re.S) for e in (ink, ground))
    if not a or not b or a.group(1) != b.group(1):
        return [(ink, ground)]
    split = []
    for rest in (a.group(2), b.group(2)):
        depth = at = 0
        for i, ch in enumerate(rest):
            depth += ch in "([{?"
            depth -= ch in ")]}"
            if ch == ":" and ":" not in (rest[i - 1:i], rest[i + 1:i + 2]):
                if depth == 0:
                    at = i
                    break
                depth -= 1
        split.append((rest[:at], rest[at + 1:]))
    return list(zip(*split))


def scan_text(src, helpers, colours):
    """[(line, what)] for one file's text, its comments already out."""
    found = {}

    def report(pos, what):
        found.setdefault(src.count("\n", 0, pos) + 1, what)

    def judge(pos, whole, on):
        for expr, ground in arms(whole, on):
            judge_one(pos, expr, ground)

    def judge_one(pos, expr, ground):
        """The ink `expr`, drawn at `pos` on `ground` ("" where that is not
        known). Ui::bg() on Ui::text() is the pair the palette is measured
        for, turned round."""
        on_theme = bool(GROUND_RE.search(ground))
        ink = unmeasured(expr)
        exprs = [(ink, "")]
        if re.fullmatch(r"\s*[a-z]\w*\s*", ink):
            # A variable: what was it given in this function?
            body = src[src.rfind("\n}", 0, pos) + 1:pos]
            exprs = [(unmeasured(a.group(1)), " in `%s`" % ink.strip()) for a in
                     re.finditer(r"\b%s\s*=(?!=)([^;]*);" % ink.strip(), body)]
        for e, name in exprs:
            if STATUS_RE.search(e) or any(c in colours for c in re.findall(r"\b(\w+)\(", e)):
                report(pos, "words%s in a bare status colour -- use Ui::readOn()" % name)
            elif not name and GROUND_RE.search(e) and "Ui::text()" not in ground:
                report(pos, "words in a ground's colour -- use Ui::inkFor(fill)")
            elif on_theme and FIXED_COLOUR_RE.search(e):
                report(pos, "words%s in a fixed colour on the theme's ground "
                            "-- use Ui::readOn()" % name)

    for m in re.finditer(r"\bsetTextColor\(", src):
        args = call_args(src, m.end())
        if args:
            judge(m.start(), args[0], args[1] if len(args) > 1 else "")
    for m in re.finditer(r"\b(\w+)\(", src):
        args = call_args(src, m.end())
        for i, ground in helpers.get((m.group(1), len(args or [])), ()):
            judge(m.start(), args[i], "Ui::bg()" if ground is True
                  else args[ground] if ground is not None else "")
    for m in re.finditer(r"\bdrawButton\(", src):
        args = call_args(src, m.end())
        if len(args) > 5 and STATUS_RE.search(args[3]) and FIXED_INK_RE.search(unmeasured(args[5])):
            report(m.start(), "a fixed ink on a status fill -- use Ui::inkFor(fill)")
    # fill = Ui::error(); ink = TFT_BLACK;  -- and the same as two declarations.
    for m in re.finditer(r"\b\w*(?:fill|Fill|Bg|ground)\s*=(?!=)([^;]*);\s*"
                         r"(?:const\s+)?(?:uint16_t\s+)?\w+\s*=(?!=)([^;]*);", src):
        if STATUS_RE.search(m.group(1)) and FIXED_INK_RE.search(unmeasured(m.group(2))):
            report(m.start(2), "a fixed ink on a status fill -- use Ui::inkFor(fill)")
    return sorted(found.items())


def scan_source(root):
    """Problems in every screen under `root`/src. The files directly in src/
    are bench probes with fixed colours of their own."""
    files = []
    for folder, _, names in sorted(os.walk(os.path.join(root, "src"))):
        if os.path.samefile(folder, os.path.join(root, "src")):
            continue
        for name in sorted(names):
            if name.endswith((".cpp", ".h")):
                path = os.path.join(folder, name)
                files.append((path, name, strip_comments(io.open(path, encoding="utf-8").read())))
    # The data tables draw nothing, and are most of the bytes.
    files = [f for f in files if "setTextColor(" in f[2] or "Ui::" in f[2]]
    helpers = ink_helpers([src for _, _, src in files])
    colours = colour_functions([src for _, _, src in files])
    out = []
    for path, name, src in files:
        hits = scan_text(src, helpers, colours)
        if name == "ChessDraw.cpp":
            for m in re.finditer(r"\bdrawCircle\(", src):
                if STATUS_RE.search(unmeasured(",".join(call_args(src, m.end())))):
                    hits.append((src.count("\n", 0, m.start()) + 1,
                                 "a ring on the wood in a bare status colour -- use Ui::seenOn()"))
        rel = os.path.relpath(path, root).replace(os.sep, "/")
        out += ["%s:%d: %s" % (rel, line, what) for line, what in hits]
    return out


def parse_palettes():
    """The PALETTES table, as dicts of role -> RGB565, in enum order."""
    src = io.open(UI, encoding="utf-8").read()
    consts = {m.group(1): int(m.group(2), 16) for m in
              re.finditer(r"constexpr uint16_t (\w+)\s*=\s*(0x[0-9A-Fa-f]+)", src)}
    tiles = re.search(r"#define TILES_RGB \{([^}]*)\}", src)
    shared_tiles = [int(v, 16) for v in re.findall(r"0x[0-9A-Fa-f]+", tiles.group(1))]

    block = re.search(r"constexpr Palette PALETTES\[[^\]]*\] = \{(.*?)\n\};", src, re.S)
    if not block:
        raise SystemExit("could not find PALETTES in src/ui/Ui.cpp")
    body = re.sub(r"/\*.*?\*/", "", block.group(1), flags=re.S)
    body = re.sub(r"//[^\n]*", "", body)

    names = theme_names(src)
    rows, depth, cur = [], 0, ""
    for ch in body:
        if ch == "{":
            depth += 1
            if depth == 1:
                cur = ""
                continue
        if ch == "}":
            depth -= 1
            if depth == 0:
                rows.append(cur)
                continue
        if depth >= 1:
            cur += ch

    # In the order Palette declares them: positional, so a field added to the
    # struct without a line here silently shifts every role after it.
    ROLES = ["bg", "bar", "barText", "surface", "panel", "text", "muted",
             "outline", "success", "error", "warning", "accent"]
    out = []
    for i, row in enumerate(rows):
        tokens = [t.strip() for t in re.split(r",(?![^{]*\})", row) if t.strip()]
        flat = []
        for t in tokens:
            if t.startswith("{"):
                flat.append([int(v, 16) for v in re.findall(r"0x[0-9A-Fa-f]+", t)])
            elif t.startswith("TILES_RGB"):
                flat.append(list(shared_tiles))
            elif t.startswith("0x"):
                flat.append(int(t, 16))
            elif t in consts:
                flat.append(consts[t])
            elif t.isdigit():
                flat.append(int(t))
            else:
                raise SystemExit("theme %d: cannot read palette entry %r" % (i, t))
        pal = {role: flat[n] for n, role in enumerate(ROLES)}
        pal["tile"] = flat[len(ROLES)]
        pal["radius"] = flat[len(ROLES) + 1]
        pal["name"] = names[i] if i < len(names) else "theme %d" % i
        out.append(pal)
    return out


def theme_names(src):
    """Theme names, from the comment at the head of each palette row."""
    block = re.search(r"constexpr Palette PALETTES\[[^\]]*\] = \{(.*?)\n\};", src, re.S)
    names = []
    for m in re.finditer(r"(?://\s*|/\*\s*)([A-Z][A-Za-z -]*?)\s*--", block.group(1)):
        names.append(m.group(1).strip())
    return names


def pairs(p):
    """Every pairing the firmware actually draws, with what it has to be.

    Keep this list honest: a pairing that is not here is not checked, and a
    pairing that is here but never drawn makes the check lie in the other
    direction. Each entry is (what, on what, floor, why).
    """
    return [
        ("text", "bg", TEXT, "body text on the ground"),
        ("text", "surface", TEXT, "body text on a card"),
        ("text", "panel", TEXT, "text on a control"),
        # muted on the bare ground was held to the LARGE floor for a while, on
        # the argument that what is drawn muted there is short hints at font 2
        # and up. That was too generous and it was reported from the device:
        # "grey text in teal is also bad in silver". 3:1 is a floor for a
        # SHAPE you have to notice, not for a word you have to read at 8px
        # behind a diffusing overlay. Secondary text is text wherever it is
        # drawn, so it is 4.5 everywhere -- and if that flattens a period
        # theme's muted into its text on the desktop, the desktop is the wrong
        # place for that theme to be drawing secondary text.
        ("muted", "bg", TEXT, "secondary text on the ground"),
        ("muted", "surface", TEXT, "secondary text on a card -- About, System Info"),
        ("muted", "panel", TEXT, "secondary text on a control"),
        ("barText", "bar", TEXT, "the top bar's title and glyphs"),
        ("success", "bg", GRAPHIC, "a right answer has to read as one"),
        ("success", "surface", GRAPHIC, "same, on a card"),
        # Success is also WORDS on a control: the line under "Maze solved!"
        # and "Microku solved", Odd One Out's chart heading and Expansions'
        # "Plays here" are font 2 in success on panel. So it is text there,
        # not a mark -- this pairing was missing, and Pocket's green measured
        # 3.0:1 and the light themes' as low as 2.5 before anybody looked.
        ("success", "panel", TEXT, "right-answer words on a control"),
        ("error", "bg", GRAPHIC, "a wrong answer has to read as one"),
        ("error", "surface", GRAPHIC, "same, on a card"),
        ("warning", "bg", GRAPHIC, "warnings and the tracing guide arrow"),
        ("warning", "surface", GRAPHIC, "same, on a card"),
        # The accent is a fill, and what has to be readable is the label on
        # it -- which is Ui::onFill(accent), checked below with the tiles.
        ("accent", "bg", GRAPHIC, "a primary action has to stand out"),
        ("accent", "surface", GRAPHIC, "same, on a card"),
        ("outline", "bg", HAIRLINE, "hairlines on the ground"),
        ("outline", "surface", HAIRLINE, "hairlines on a card"),
    ]


# A card on a ground, and a control on a card, are allowed to be subtle: every
# one of them is drawn with an outline round it, and a raised bevel besides. So
# the rule is that the EDGE has to be findable -- either the fills differ, or
# the outline differs from both. Holding the fills themselves to a contrast
# ratio would forbid the quiet card-on-ground look every one of these themes
# is built from, and would be measuring the wrong thing.
EDGE_FILL = 1.25
EDGE_LINE = 1.6


def edges(p):
    return [("surface", "bg", "a card has to be findable on the ground"),
            ("panel", "surface", "a control has to be findable on a card")]


def check(palettes):
    problems = []
    woods = chess_woods()
    print("%-13s %-26s %6s  %s" % ("theme", "pairing", "ratio", ""))
    for p in palettes:
        rows = []
        for what, on, floor, why in pairs(p):
            r = ratio(rgb565_to_rgb(p[what]), rgb565_to_rgb(p[on]))
            if r < floor:
                rows.append((what, on, r, floor, why))
                problems.append("%s: %s on %s is %.1f:1, needs %.1f -- %s"
                                % (p["name"], what, on, r, floor, why))
        for what, on, why in edges(p):
            fills = ratio(rgb565_to_rgb(p[what]), rgb565_to_rgb(p[on]))
            line = min(ratio(rgb565_to_rgb(p["outline"]), rgb565_to_rgb(p[what])),
                       ratio(rgb565_to_rgb(p["outline"]), rgb565_to_rgb(p[on])))
            if fills < EDGE_FILL and line < EDGE_LINE:
                rows.append((what, on, fills, EDGE_FILL,
                             "%s (outline only %.1f:1)" % (why, line)))
                problems.append("%s: %s on %s is %.1f:1 and the outline between "
                                "them only %.1f:1 -- %s"
                                % (p["name"], what, on, fills, line, why))
        # A launcher tile's label and subtitle take their ink from the fill --
        # Ui::onFill() / Ui::onFillSoft(), restated here. They used to be a
        # fixed white and a fixed near-white, which is what put a white label
        # on Classic's light grey tile at 1.3:1; if either of those ever goes
        # back to a constant, this check goes on passing while the panel stops
        # being readable, so keep the two in step.
        # The accent's own label, by the same rule as a tile's.
        acc = rgb565_to_rgb(p["accent"])
        r = ratio(on_fill(acc), acc)
        if r < TEXT:
            rows.append(("accent label", "accent", r, TEXT, "label on a primary action"))
            problems.append("%s: the label on the accent is %.1f:1, needs %.1f"
                            % (p["name"], r, TEXT))
        for what, on, r, floor, why in words(p) + signs(p) + element_marks(p) + chess_rings(p, woods):
            if r < floor:
                rows.append((what, on, r, floor, why))
                problems.append("%s: %s on %s is %.1f:1, needs %.1f -- %s"
                                % (p["name"], what, on, r, floor, why))
        for i, tile in enumerate(p["tile"]):
            fill = rgb565_to_rgb(tile)
            for what, colour in (("label", on_fill(fill)),
                                 ("subtitle", on_fill_soft(fill))):
                r = ratio(colour, fill)
                if r < TEXT:
                    rows.append(("tile %s" % what, "tile %d" % i, r, TEXT,
                                 "launcher tile %s" % what))
                    problems.append("%s: the tile %s is %.1f:1 on tile %d, needs "
                                    "%.1f -- launcher tile %s"
                                    % (p["name"], what, r, i, TEXT, what))
        if p["name"] in CVD_SAFE_THEMES:
            for problem in check_cvd(p):
                rows.append((None, None, None, None, problem))
                problems.append(problem)
        status = "clean" if not rows else "%d problem(s)" % len(rows)
        print("%-13s %s" % (p["name"], status))
        for what, on, r, floor, why in rows:
            if what is None:   # a colour-vision row says it all in `why`
                print("%-13s   %s" % ("", why.split(": ", 1)[1]))
                continue
            print("%-13s   %-24s %5.1f  (needs %.1f) %s" % ("", "%s on %s" % (what, on), r, floor, why))
    return problems


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "--source":
        # The source rules alone, over another tree: how a rule is shown to
        # fail on the code from before it.
        found = scan_source(sys.argv[2])
        print("\n".join(found) or "Source: clean.")
        return 1 if found else 0
    palettes = parse_palettes()
    print("Contrast check -- %d themes\n" % len(palettes))
    missing = [n for n in CVD_SAFE_THEMES if n not in [p["name"] for p in palettes]]
    if missing:
        # A renamed row must not quietly drop out of the colour-vision check.
        print("CVD_SAFE_THEMES names %s, which is not a palette row" % ", ".join(missing))
        return 1
    problems = check(palettes)
    source = scan_source(ROOT)
    if source:
        print("\nInk that is not measured where it is drawn:")
        print("\n".join("  " + s for s in source))
    problems += source
    if problems:
        print("\n%d problem(s). Fix the palette in src/ui/Ui.cpp, or the "
              "drawing code that pairs them." % len(problems))
        return 1
    print("\nContrast check: clean.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
