#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Vector shapes for the PC build, written by the generators that make a
game's one-bit masks from an SVG.

A board draws a game's picture from its mask, one mask pixel to one panel
pixel or near it, and that is the art there. The PC build and the card images
draw the same 320x240 canvas three times larger, where a mask's pixels are
blocks. So a generator that makes a mask also hands the host the outline it
made the mask from, in the mask's own coordinates, and the host fills that
at the panel's real resolution (host/src/HostPictureArt.cpp, answering
PanelArt::drawPicture). The two come from one fitting in one script, so they
cannot disagree about where the picture is.

Used by tools/gen_chess_sprites.py, tools/gen_body_art.py and
tools/gen_sharp_art.py.
"""

# Host coordinates are fixed point: UNIT steps to one mask pixel.
UNIT = 32


def simplify(points, tolerance):
    """Douglas-Peucker on a closed outline, in mask pixels. A cubic flattened
    at twelve steps carries far more points than a 200px picture can show."""
    if len(points) < 4:
        return list(points)

    def dp(pts):
        if len(pts) < 3:
            return pts
        (ax, ay), (bx, by) = pts[0], pts[-1]
        dx, dy = bx - ax, by - ay
        norm = (dx * dx + dy * dy) ** 0.5
        best, at = -1.0, 0
        for i in range(1, len(pts) - 1):
            px, py = pts[i]
            if norm == 0:
                d = ((px - ax) ** 2 + (py - ay) ** 2) ** 0.5
            else:
                d = abs(dy * px - dx * py + bx * ay - by * ax) / norm
            if d > best:
                best, at = d, i
        if best <= tolerance:
            return [pts[0], pts[-1]]
        left = dp(pts[:at + 1])
        right = dp(pts[at:])
        return left[:-1] + right

    # Split the ring at its farthest point from the first so neither half is
    # degenerate, then simplify each half.
    far = max(range(len(points)),
              key=lambda i: (points[i][0] - points[0][0]) ** 2 + (points[i][1] - points[0][1]) ** 2)
    a = dp(points[:far + 1])
    b = dp(points[far:] + [points[0]])
    return a[:-1] + b[:-1]


def emit_shapes(header, name_comment, shapes, symbol, guard_lines=None):
    """C++ for host/src: `shapes` is a list of (label, subpaths, units_w,
    units_h, mirror), each subpath a list of (x, y) in mask pixels. Writes one
    HostPictureArt::Shape per entry into the array `symbol`."""
    out = [header.rstrip("\n"), "",
           "/* %s */" % name_comment, "",
           '#include "HostPictureArt.h"', "",
           "namespace {", ""]
    for n, (label, subs, _w, _h, _m) in enumerate(shapes):
        xy, ends, total = [], [], 0
        for sub in subs:
            for (x, y) in sub:
                xy.append((int(round(x * UNIT)), int(round(y * UNIT))))
            total += len(sub)
            ends.append(total)
        out.append("// %s: %d outlines, %d points" % (label, len(subs), total))
        out.append("const int16_t XY%d[] = {" % n)
        for i in range(0, len(xy), 6):
            out.append("    " + " ".join("%d, %d," % p for p in xy[i:i + 6]))
        out.append("};")
        out.append("const uint16_t ENDS%d[] = {%s};" % (n, ", ".join(str(e) for e in ends)))
        out.append("")
    out.append("}   // namespace")
    out.append("")
    out.append("const HostPictureArt::Shape %s[%d] = {" % (symbol, len(shapes)))
    for n, (label, subs, w, h, mirror) in enumerate(shapes):
        out.append("    {XY%d, ENDS%d, %d, %d, %d, %s},   // %s"
                   % (n, n, len(subs), int(round(w * UNIT)), int(round(h * UNIT)),
                      "true" if mirror else "false", label))
    out.append("};")
    out.append("")
    return "\n".join(out)
