#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Draw every letter, matra and word of hindi_strokes.py on one page, each
stroke numbered at its beginning and with an arrow along it, for a person who
writes Hindi to read.

  python tools/gen_hindi_sheet.py sheet.html

Open the page in a browser, or photograph it with a headless one. Then LOOK AT
IT: a table that compiles can still hold a letter that is not the letter.
"""

import html
import math
import sys

import hindi_strokes as H

COLOURS = ["#d1242f", "#0a7d33", "#1f4fd1", "#a112a8", "#b35900", "#007a80"]
LINE_COLOUR = "#4a4f5c"


def near(p, points):
    return min(math.dist(p, q) for q in points)


def arrow(points, at, size):
    """An arrow head lying on the stroke, `at` of the way along it."""
    total = sum(math.dist(a, b) for a, b in zip(points, points[1:]))
    want, gone = total * at, 0
    for a, b in zip(points, points[1:]):
        d = math.dist(a, b)
        if gone + d >= want and d:
            ux, uy = (b[0] - a[0]) / d, (b[1] - a[1]) / d
            w = (want - gone) / d
            x, y = a[0] + (b[0] - a[0]) * w, a[1] + (b[1] - a[1]) * w
            tip = (x + ux * size, y + uy * size)
            back = (x - ux * size * .7, y - uy * size * .7)
            s = size * .85
            return [tip, (back[0] - uy * s, back[1] + ux * s),
                    (back[0] + uy * s, back[1] - ux * s)]
        gone += d
    return None


def drawing(text, height, matra_only=False):
    strokes, wide = H.write(text)
    if len(strokes) == 13:
        sys.exit("%s has a stroke numbered 13" % text)
    if len(strokes) > 13:
        sys.exit("%s has more strokes than a sheet numbers" % text)
    top, bottom, side = 985, -310, 90
    k = height / (top - bottom)
    out = ['<svg width="%d" height="%d" viewBox="%d %d %d %d">' % (
        (wide + 2 * side) * k, height, -side, -top, wide + 2 * side,
        top - bottom)]

    def path(points):
        return "M" + " L".join("%.0f %.0f" % (x, -y) for x, y in points)
    for points, _ in strokes:
        out.append('<path d="%s" fill="none" stroke="#dfe4f2" stroke-width="66"'
                   ' stroke-linecap="round" stroke-linejoin="round"/>'
                   % path(points))
    ink = [p for points, _ in strokes for p in points[::2] + points[-1:]]
    for points, _ in strokes:      # long straight strokes have few points
        a, b = points[0], points[-1]
        if len(points) == 2:
            ink += [(a[0] + (b[0] - a[0]) * i / 12, a[1] + (b[1] - a[1]) *
                     i / 12) for i in range(13)]
    discs, marks = [], []
    n = 0
    for i, (points, part) in enumerate(strokes):
        colour = (LINE_COLOUR if part == "line" else
                  COLOURS[n % len(COLOURS)])
        n += part != "line"
        long = sum(math.dist(a, b) for a, b in zip(points, points[1:]))
        dot = long < 60
        faint = matra_only and part == "letter"
        if faint:
            colour = "#9aa1b5"
        if dot:
            out.append('<circle cx="%.0f" cy="%.0f" r="34" fill="%s"/>' % (
                (points[0][0] + points[-1][0]) / 2,
                -(points[0][1] + points[-1][1]) / 2, colour))
        else:
            out.append('<path d="%s" fill="none" stroke="%s" stroke-width="17"'
                       ' stroke-linecap="round" stroke-linejoin="round"/>'
                       % (path(points), colour))
            for at in ((.5,) if long < 420 else (.3, .72) if long < 1100
                       else (.17, .4, .63, .87)):
                head = arrow(points, at, 27)
                if head:
                    out.append('<path d="%sZ" fill="%s"/>' % (path(head),
                                                              colour))
        # The number: beside the beginning, where there is most room.
        sx, sy = points[0]
        if part == "line":
            spots = [(sx - 52, sy + 0), (sx - 40, sy + 55), (sx + 30, sy + 66),
                     (sx - 30, sy - 60)]
        else:
            spots = [(sx + r * math.cos(t * math.pi / 12),
                      sy + r * math.sin(t * math.pi / 12))
                     for r in (62, 78, 96) for t in range(24)]
        best, best_score = None, -1e9
        for s in spots:
            if not (-side + 42 < s[0] < wide + side - 42
                    and bottom + 42 < s[1] < top - 42):
                continue
            score = min(near(s, ink), 70) - .25 * math.dist(s, (sx, sy))
            if discs:
                score -= max(0, 92 - near(s, discs)) * 4
            if score > best_score:
                best, best_score = s, score
        discs.append(best)
        marks.append('<path d="M%.0f %.0f L%.0f %.0f" stroke="%s" '
                     'stroke-width="7"/>' % (best[0], -best[1], sx, -sy,
                                             colour))
        marks.append('<circle cx="%.0f" cy="%.0f" r="13" fill="%s"/>' % (
            sx, -sy, colour))
        marks.append('<circle cx="%.0f" cy="%.0f" r="40" fill="%s" '
                     'stroke="#fff" stroke-width="6"/><text x="%.0f" y="%.0f" '
                     'font-size="58" font-weight="700" fill="#fff" '
                     'text-anchor="middle">%d</text>' % (
                         best[0], -best[1], colour, best[0], 20 - best[1],
                         i + 1))
    return "".join(out + marks) + "</svg>"


def cell(text, caption, height, cls="", matra_only=False, asked=False):
    return ('<div class="c %s">%s<div class=k><b>%s</b> %s%s</div></div>' % (
        cls, drawing(text, height, matra_only), text, html.escape(caption),
        "<i>?</i>" if asked else ""))


CSS = """*{box-sizing:border-box}body{margin:0;background:#fff;color:#171a24;
font-family:"Segoe UI","Nirmala UI",sans-serif;width:2400px;padding:48px}
h1{font-size:54px;margin:0 0 8px}h2{font-size:40px;margin:52px 0 14px;
border-bottom:4px solid #171a24;padding-bottom:6px}p{font-size:27px;
margin:6px 0;line-height:1.45}.r{display:flex;flex-wrap:wrap;gap:14px;
margin-bottom:14px}.v{width:130px;font-size:27px;font-weight:600;
align-self:center}.c{border:2px solid #cfd5e6;border-radius:12px;padding:2px;
text-align:center;min-width:270px}.w{flex:0 0 auto}.k{font-size:27px;
padding:2px 0 8px}.k b{font-size:38px;font-weight:600;margin-right:8px}
i{font-style:normal;background:#ffd84a;border-radius:8px;padding:0 12px;
margin-left:10px;font-weight:700}table{border-collapse:collapse;font-size:27px;
width:100%}td,th{border:2px solid #cfd5e6;padding:10px 16px;text-align:left;
vertical-align:top}td:first-child{font-size:40px;white-space:nowrap}"""


def page():
    o = ["<!doctype html><meta charset=utf-8><title>Hindi strokes</title>"
         "<style>%s</style>" % CSS]
    o.append("<h1>How each Hindi letter is written</h1><p>The numbers give "
             "the order of the strokes. Each stroke begins at its number and "
             "follows its arrows. The line on top is grey and comes last; only "
             "the dot below two letters comes after it. <i>?</i> marks one whose order no "
             "source showed: the table at the end says what was chosen.</p>")
    o.append("<h2>Consonants</h2>")
    for name, row in H.ROWS:
        o.append('<div class=r><div class=v>%s</div>' % name)
        o += [cell(t, H.SOUNDS[t], 330, asked=marked(t)) for t in row.split()]
        o.append("</div>")
    o.append("<h2>Vowels</h2><div class=r>")
    o += [cell(t, H.SOUNDS[t], 330, asked=marked(t)) for t in H.VOWELS.split()]
    o.append("</div><h2>Matras, on the letter क</h2>")
    for where, row in H.MATRA_ORDER:
        o.append('<div class=r><div class=v>%s</div>' % where)
        o += [cell("क" + m, "k" + H.MATRA_SOUNDS[m], 330, matra_only=True,
                   asked=marked(m)) for m in row.split()]
        o.append("</div>")
    for title, words in (("Words without a matra", H.WORDS_PLAIN),
                         ("Words with matras", H.WORDS_MATRA)):
        o.append("<h2>%s</h2><div class=r>" % title)
        o += [cell(t, "%s, %s" % (say, means), 350, "w")
              for t, say, means in words]
        o.append("</div>")
    o.append("<h2>Neither video shows the order of these</h2>"
             "<table><tr><th>Letter<th>Drawn here")
    for what, here in H.UNSEEN:
        o.append("<tr><td>%s<td>%s" % (what, html.escape(here)))
    o.append("</table>")
    o.append("<p>Sources, for the order alone: two teachers who write by hand on "
             "video, the letters (youtube.com/watch?v=4fAU55LiPo4) and the matras "
             "(youtube.com/watch?v=XoUBnuiKqRY).</p>")
    return "\n".join(o)


def marked(t):
    return any(t in what.split() for what, _ in H.UNSEEN)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    with open(sys.argv[1], "w", encoding="utf-8", newline="\n") as f:
        f.write(page())
    print("wrote", sys.argv[1])
