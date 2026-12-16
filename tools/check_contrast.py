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
vision -- see CVD_SAFE_THEMES and cvd_pairs(). The simulation is a model and
the panel is not a monitor, so this is a floor again, not a proof; the theme
sheets, put through the same matrices, are what to look at.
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
    palettes = parse_palettes()
    print("Contrast check -- %d themes\n" % len(palettes))
    missing = [n for n in CVD_SAFE_THEMES if n not in [p["name"] for p in palettes]]
    if missing:
        # A renamed row must not quietly drop out of the colour-vision check.
        print("CVD_SAFE_THEMES names %s, which is not a palette row" % ", ".join(missing))
        return 1
    problems = check(palettes)
    if problems:
        print("\n%d problem(s). Fix the palette in src/ui/Ui.cpp, or the "
              "drawing code that pairs them." % len(problems))
        return 1
    print("\nContrast check: clean.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
