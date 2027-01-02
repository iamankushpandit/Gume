# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""
Render preview images of the UI for the README.

    python tools/gen_screens.py

These are MOCK-UPS, not device photos: they redraw each view in Python using
the exact rectangles and fonts from the C++ source, so they show real layout
and real artwork but are generated on the host. The display cannot be
read back over SPI (MISO is not wired for the panel on this board), so true
screenshots are not possible without a camera.

Flag and outline artwork is decoded from the generated map-n-flag arrays, so
those really are the pixels the device draws.

Output: docs/screens/*.png

Run on an unchanged tree, on Windows or in WSL, it leaves git status
clean. Four things used to stop that, and each is now pinned, a refusal,
or a file left alone rather than a quietly different picture:

- The artwork comes from map-n-flag at exactly the commit platformio.ini
  pins: this tree's own `.pio/libdeps/app` copy, or failing that any other
  worktree of this repository whose copy is at that commit. A fresh worktree
  with no `.pio` used to fall back to whatever checkout was lying around,
  draw the Sign ABC hands blank, and rewrite three pictures.
- The fonts are Consolas and Arial, Windows' own. They are not shipped here
  (their licence does not allow it). WSL reads them from
  /mnt/c/Windows/Fonts; anywhere neither is found, the generator stops
  instead of falling back to PIL's bitmap font.
- Text is laid out with PIL's basic engine. Pillow's Linux wheels carry
  Raqm and its Windows wheels do not, so leaving it to Pillow laid out the
  same string two ways.
- Pillow brings its own zlib: zlib-ng on Windows, plain zlib on Linux, and
  the same pixels compress to different bytes. save_png() does not rewrite
  a picture whose pixels did not change, so a file's bytes move only when
  its picture does. A changed picture is written by whichever system ran the
  generator; its pixels are the same either way.

Run it on Windows or in WSL with the Pillow the pictures were made with
(see MADE_WITH_PILLOW); a bare Linux box or CI has no Consolas and is
refused. What keeps these four true is in screen_art.py, apart from the
drawing, so that CI can try it (check_screen_art.py).
"""
from __future__ import annotations

import math
import re
import sys
from contextlib import contextmanager
from pathlib import Path

import PIL
from PIL import Image, ImageDraw

from lang_fit import panel_width
from screen_art import find_map_n_flag, save_png, system_font

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs" / "screens"

# map-n-flag pixel data, from the library the firmware actually links.
MNF_TOOLS = find_map_n_flag()
sys.path.insert(0, str(MNF_TOOLS))
from verify import decode_i4, parse_generated  # noqa: E402
IMAGES = parse_generated()

# The Pillow the committed pictures were made with. Another version can bring
# another FreeType or zlib, and those change the bytes even when every pixel
# that matters is the same, so the generator says so rather than letting a
# whole folder of pictures change in a diff for no visible reason.
MADE_WITH_PILLOW = "11.3.0"

# Product identity, mirroring include/AppVersion.h. The mock-ups are the
# fifth place the name used to be typed out; keep it in one name here too.
# This file cannot include a C header, so the mirror is manual: change
# either of these and change AppVersion.h in the same commit.
PRODUCT = "Braino!"
COPYRIGHT_SHORT = "(C) iamankushpandit"

W, H = 320, 240
BG, SURFACE, PANEL = (18, 20, 26), (32, 36, 46), (52, 58, 72)
# The top bar and its ink are palette roles, not the card colour -- Classic's
# bar is white with black glyphs. apply_theme() rewrites all of these.
BAR, BAR_TEXT = (16, 20, 48), (255, 255, 255)
# The fill of a primary action -- Ui::accent(). A role, not the tile blue it
# used to be typed as in two screens.
ACCENT = (28, 142, 216)
TEXT, MUTED, OUTLINE = (232, 236, 242), (140, 148, 162), (86, 94, 110)
SUCCESS, ERROR, WARN = (52, 254, 128), (247, 61, 82), (255, 230, 110)
BLUE, GREEN, RED, SHADOW = (36, 132, 204), (45, 154, 96), (222, 83, 83), (10, 11, 15)
RADIUS = 6   # Ui::cornerRadius(): the theme's; apply_theme() sets it
GOLD, INK, WHITE = (255, 200, 0), (24, 60, 136), (255, 255, 255)


def font(size, bold=False):
    return system_font(("consolab.ttf", "consola.ttf") if bold else ("consola.ttf",), size)


F1, F2, F4 = font(9), font(13), font(19, True)


def shade(c, pct):
    return tuple(min(255, v * pct // 100) for v in c)


def button(d, r, label, fill=None, tc=None, f=F2):
    # Resolved here rather than in the signature: a default argument is bound
    # once, at import, so a palette swapped afterwards would never reach it.
    fill = PANEL if fill is None else fill
    tc = TEXT if tc is None else tc
    x, y, w, h = r
    d.rounded_rectangle([x + 2, y + 3, x + w + 1, y + h + 2], 6, fill=shade(BG, 45))
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 6, fill=fill)
    if w > 10 and h > 8:
        d.line([(x + 4, y + 1), (x + w - 5, y + 1)], fill=shade(fill, 138))
        d.line([(x + 4, y + h - 2), (x + w - 5, y + h - 2)], fill=shade(fill, 68))
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 6, outline=OUTLINE)
    s = label
    while s and d.textlength(s, font=f) > w - 12:
        s = s[:-1]
    d.text((x + (w - d.textlength(s, font=f)) / 2, y + h / 2 - f.size / 2 - 1), s, font=f, fill=tc)


def plain_row(d, r, label, f=F2):
    """A lobby row that only says what another console is doing: a plain
    fill with no outline and no shadow, and muted words -- not a button,
    because nothing happens when it is pressed (drawPlainRow() in the games'
    lobby code)."""
    x, y, w, h = r
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 6, fill=SURFACE)
    s = label
    while s and d.textlength(s, font=f) > w - 12:
        s = s[:-1]
    d.text((x + (w - d.textlength(s, font=f)) / 2, y + h / 2 - f.size / 2 - 1), s, font=f,
           fill=MUTED)


def fitted_text(d, text, max_w, f):
    s = text
    while len(s) > 2 and d.textlength(s, font=f) > max_w:
        s = s[:-1]
    if len(s) < len(text) and len(s) > 1:
        s = s[:-1] + "."
    return s


def centered_fitted(d, text, cx, y, max_w, f, fill):
    s = fitted_text(d, text, max_w, f)
    d.text((cx - d.textlength(s, font=f) / 2, y), s, font=f, fill=fill)


CONTROL_H = 18   # Ui::CONTROL_H -- the slot of a control in a header
SIGN_H = 15      # Ui::SIGN_H -- the sign in it, and every other sign's height


def _read_signs():
    """tools/header_signs.txt: each sign's rows of pixels and how far left of
    its centre they start, as test/host/header_signs_test.cpp wrote them off
    the firmware's own drawing -- and fails while they are not that."""
    signs = {}
    text = (Path(__file__).parent / "header_signs.txt").read_text(encoding="utf-8")
    for block in text.strip().split("\n\n"):
        head, *rows = block.split("\n")
        name, left = head.rsplit(" ", 1)
        signs[name] = (int(left), rows)
    return signs


SIGNS = _read_signs()


def sign(d, name, cx, cy, bg, ink=None):
    """One of the header's signs, centred on (cx, cy), in the ground's ink."""
    ink = ink_for(bg) if ink is None else ink
    unlit = tuple(g + (i - g) * 38 // 100 for g, i in zip(bg, ink))
    left, rows = SIGNS[name]
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c != ".":
                d.point((cx + left + x, cy - len(rows) // 2 + y), fill=ink if c == "#" else unlit)


def slot_sign(d, name, r, bg, ink=None):
    """A sign in the middle of the slot that is pressed for it."""
    sign(d, name, r[0] + r[2] // 2, r[1] + r[3] // 2, bg, ink)


def sync_badge(d, cx, cy, synced=True, bg=None):
    sign(d, "clock set" if synced else "clock not set", cx, cy, SURFACE if bg is None else bg)


def wifi_badge(d, cx, cy, bars=3, bg=None):
    """`bars` is the lit level: 0 no network, 1 the dot, then one arc each."""
    sign(d, f"wifi, {bars} of 4" if bars else "wifi, none", cx, cy, SURFACE if bg is None else bg)


def lock_icon(d, r, color=None, bg=None):
    """Ui::drawLockIcon at a size of its own, on a screen: a hoop over a
    body, the keyhole punched back out. In a header it is a sign()."""
    color = TEXT if color is None else color
    bg = SURFACE if bg is None else bg
    x, y, w, h = r
    cx = x + w // 2
    body_w = max(8, w - w // 4) | 1
    body_h = max(7, h // 2)
    body_y = y + h - body_h
    shackle_w = (body_w - body_w // 3) | 1
    shackle_h = body_y - y + body_h // 2
    stroke = max(2, w // 12)
    for i in range(stroke):
        d.rounded_rectangle([cx - shackle_w // 2 + i, y + i,
                             cx + shackle_w // 2 - i, y + shackle_h - i],
                            max(2, shackle_w // 2 - i), outline=color)
    d.rounded_rectangle([cx - body_w // 2, body_y, cx + body_w // 2, body_y + body_h - 1],
                        max(2, body_w // 6), fill=color)
    key_r = max(1, body_w // 8)
    key_cy = body_y + body_h // 2 - key_r // 2
    d.ellipse([cx - key_r, key_cy - key_r, cx + key_r, key_cy + key_r], fill=bg)
    d.rectangle([cx - key_r // 2, key_cy, cx + key_r // 2, key_cy + body_h // 3 - 1], fill=bg)


def gear_icon(d, r, colour, bg=None):
    """Ui::drawGearIcon: a wheel, four rectangular teeth on the axes and four
    diamond teeth between them, and a bore punched out in the ground -- all
    fills, all integer offsets from the centre, so it is symmetric."""
    bg = BAR if bg is None else bg
    x, y, w, h = r
    cx, cy = x + w // 2, y + h // 2
    outer = (min(w, h) - 1) // 2
    wheel = outer * 3 // 4
    bore = max(2, outer * 3 // 8)
    half = max(1, (outer + 2) // 6)
    wide = 2 * half + 1
    ln = outer - wheel + 1
    d.rectangle([cx - half, cy - outer, cx - half + wide - 1, cy - outer + ln - 1], fill=colour)
    d.rectangle([cx - half, cy + outer - ln + 1, cx - half + wide - 1, cy + outer], fill=colour)
    d.rectangle([cx - outer, cy - half, cx - outer + ln - 1, cy - half + wide - 1], fill=colour)
    d.rectangle([cx + outer - ln + 1, cy - half, cx + outer, cy - half + wide - 1], fill=colour)
    dd = ((wheel + outer) * 181 + 256) // 512
    tip = half + 1
    for sy in (-1, 1):
        for sx in (-1, 1):
            tx, ty = cx + sx * dd, cy + sy * dd
            d.polygon([(tx - tip, ty), (tx, ty - tip), (tx + tip, ty), (tx, ty + tip)], fill=colour)
    d.ellipse([cx - wheel, cy - wheel, cx + wheel, cy + wheel], fill=colour)
    d.ellipse([cx - bore, cy - bore, cx + bore, cy + bore], fill=bg)


def topbar(d, title, synced=True, bars=3, muted=False, w=W, notice=None, battery=72, clock=True):
    """Ui::drawTopBar. Takes a width because the firmware reads tft.width() at
    render time -- that is what lets the portrait mock-ups carry the same bar
    the device draws. A notice takes the title's place, and the clock and its
    sync badge give way to it; every control stays where it is. The clock gives
    way as well where that lets the title be read whole: `clock` is False then."""
    d.rectangle([0, 0, w - 1, 29], fill=BAR)
    d.line([(0, 0), (w, 0)], fill=shade(BAR, 145))
    d.line([(0, 29), (w, 29)], fill=shade(BAR, 60))
    # Home narrowed from 42px to 32px to make room for Lock beside it.
    sign(d, "home", 16, 15, BAR)
    slot_sign(d, "padlock", (40, 6, CONTROL_H, CONTROL_H), BAR)
    # Mute, right of the padlock; the title starts after it now.
    slot_sign(d, "speaker, off" if muted else "speaker", (64, 6, CONTROL_H, CONTROL_H), BAR)
    t = "12:41A"
    batt_w = battery_width(battery)
    batt_right = w - 8 - CONTROL_H - 6
    wifi_cx = batt_right - batt_w - 6 - 8
    sync_cx = wifi_cx - 8 - 6 - SIGN_H // 2
    clock_right = sync_cx - SIGN_H // 2 - 4
    # TRUNCATE THE TITLE, as Ui::drawTopBar does. The mock used to draw it
    # whole and let it run straight through the clock, so a bar that does not
    # fit on the panel looked fine here -- exactly the kind of lie a mock-up
    # is not allowed to tell.
    #
    # And where there is not room for both, the CLOCK gives way rather than
    # the title -- the firmware's rule, restated. The title floor used to be
    # 32px, which on a 240px panel is wider than the gap, so the floor won and
    # the two were drawn on the same pixels. The speaker made that worse: it
    # moved the title from x=62 to x=86, taking 24px off a budget that had
    # none to give in portrait.
    title_left = 86
    status_left = int(clock_right - d.textlength(t, font=F2))
    title_gap = status_left - title_left - 4
    show_clock = clock and title_gap >= 44            # Ui::TOP_BAR_MIN_TITLE_W
    title_max = title_gap if show_clock else clock_right - title_left - 4
    fitted = title
    while len(fitted) > 2 and d.textlength(fitted, font=F2) > title_max:
        fitted = fitted[:-1]
    if notice is not None:
        notice_box(d, (title_left, 3, clock_right - title_left - 2, 24), notice)
    else:
        d.text((title_left, 8), fitted, font=F2, fill=BAR_TEXT)
        if show_clock:
            d.text((clock_right - d.textlength(t, font=F2), 8), t, font=F2, fill=BAR_TEXT)
            sync_badge(d, sync_cx, 15, synced, BAR)
    wifi_badge(d, wifi_cx, 15, bars, BAR)
    battery_badge(d, batt_right - batt_w // 2, 15, battery, BAR)
    slot_sign(d, "gear", (w - 8 - CONTROL_H, (30 - CONTROL_H) // 2, CONTROL_H, CONTROL_H), BAR)


BATT_H, BATT_PAD, BATT_TERM_W = 15, 3, 2
BATT_TRACK_H = 4


def battery_width(pct=72):
    """Mirrors Ui::batteryBadgeWidth. Font 1 advances exactly 6px on the
    device, so the width is counted in characters rather than measured with
    PIL's proportional stand-in -- otherwise the mock-up packs differently
    from the firmware and stops being evidence. One width at every level,
    the width "100" needs."""
    if pct is None or pct < 0:
        return 0
    inner = BATT_PAD * 2 + 6 * len("100")
    return max(inner, 11) + 2 + BATT_TERM_W


def battery_badge(d, cx, cy, pct=72, bg=None):
    """Mirrors Ui::drawBatteryBadge: the percentage as numerals inside the
    shell over a bordered two-pixel level gauge along the inside bottom. No
    charging state. One width, digits centred -- see battery_width."""
    text = "" if pct is None or pct < 0 else str(min(pct, 100))
    total = battery_width(pct)
    shell = total - BATT_TERM_W
    bx, by = cx - total // 2, cy - BATT_H // 2
    bg = SURFACE if bg is None else bg
    # Red when low, and only then: with an exclamation mark behind the number
    # in place of the gauge.
    low = pct is not None and 0 <= pct <= 15
    out = read_on(ERROR, bg) if low else ink_for(bg)
    d.rectangle([bx, by, bx + shell - 1, by + BATT_H - 1], outline=out)
    d.rectangle([bx + shell, cy - 3, bx + shell + 1, cy + 3], fill=out)
    track_x = bx + 2
    track_y = by + BATT_H - 1 - BATT_TRACK_H
    track_w = shell - 4
    if track_w > 2 and not low:
        d.rectangle([track_x, track_y, track_x + track_w - 1, track_y + BATT_TRACK_H - 1], outline=out)
    if pct > 0 and track_w > 2 and not low:
        gw = max(1, int(pct * (track_w - 2) / 100))
        d.rectangle([track_x + 1, track_y + 1, track_x + gw, track_y + BATT_TRACK_H - 2], fill=out)
    after = 4 if low else 0
    penx = bx + (shell - 6 * len(text) - after + 1) // 2
    if low:
        mark_x = penx + 6 * len(text) + 2
        d.rectangle([mark_x, cy - 4, mark_x + 1, cy], fill=out)
        d.rectangle([mark_x, cy + 3, mark_x + 1, cy + 4], fill=out)
    if text:
        d.text((penx, cy - 4 if low else cy - 6), text, font=F1, fill=out)


def ble_badge(d, cx, cy, bg=None):
    """Ui::drawBleBadge."""
    sign(d, "bluetooth", cx, cy, SURFACE if bg is None else bg)


def art(sym):
    if sym not in IMAGES:
        return None
    r = IMAGES[sym]
    return Image.fromarray(decode_i4(r["w"], r["h"], r["data"]), "RGBA")


def tinted(sym, ink):
    if sym not in IMAGES:
        return None
    r = IMAGES[sym]
    a = decode_i4(r["w"], r["h"], r["data"])[:, :, 3]
    out = Image.new("RGBA", (r["w"], r["h"]), ink + (0,))
    out.putalpha(Image.fromarray(a))
    return out


def blank(w=W, h=H):
    im = Image.new("RGB", (w, h), BG)
    return im, ImageDraw.Draw(im)


# ---------------------------------------------------------------- screens

def piano(lit=4):
    """Piano: one octave, a key held.

    Geometry taken from PianoGame's own rects, not approximated -- eight white
    keys dividing the span, black keys three fifths as wide and two thirds as
    tall, straddling the boundary between their neighbours.
    """
    im, d = blank(); topbar(d, "Piano")
    import math
    top, capH, m = 34, 22, 4
    kb = (m, top, W - m * 2, H - top - capH - m)
    whites = ["C", "D", "E", "F", "G", "A", "B", "C"]
    for i, name in enumerate(whites):
        x0 = kb[0] + kb[2] * i // 8
        x1 = kb[0] + kb[2] * (i + 1) // 8
        fill = SUCCESS if i == lit else (248, 248, 244)
        d.rectangle([x0, kb[1], x1 - 1, kb[1] + kb[3] - 1], fill=fill, outline=OUTLINE)
        tw = d.textlength(name, font=F2)
        d.text((x0 + (x1 - x0) / 2 - tw / 2, kb[1] + kb[3] - 20), name, font=F2,
               fill=BG if i == lit else (60, 60, 70))
    for i, after in enumerate([0, 1, 3, 4, 5]):
        x0 = kb[0] + kb[2] * after // 8
        x1 = kb[0] + kb[2] * (after + 1) // 8
        bw = (x1 - x0) * 3 // 5
        bx = x1 - bw // 2
        d.rectangle([bx, kb[1], bx + bw - 1, kb[1] + kb[3] * 2 // 3], fill=(24, 24, 28),
                    outline=OUTLINE)
    cap = "Tap the keys"
    d.text((W / 2 - d.textlength(cap, font=F1) / 2, H - 14), cap, font=F1, fill=MUTED)
    return im


def chess(selected=(3, 0), targets=None, moves=(), status=("White", "to move")):
    """Chess: a piece selected, its moves ringed, and the panel beside it.

    The geometry is ChessGame's, restated: the board takes the full height in
    landscape and the panel takes the width left over. Getting that wrong here
    would be worse than useless -- a mock-up is the only place most people look
    at this screen -- so every number below is derived the same way the
    firmware derives it, from TOP_BAR_H, MARGIN, ACTION_H and STATUS_H.

    The sprite masks are read from the generated table, so the pieces cannot
    drift from the ones the device actually draws.

    NOTE the standing caveat from CLAUDE.md: this draws elements in isolation
    with no clear rectangles at all, so it cannot show an erase-over between
    the panel and the board. Looking right here is not evidence.
    """
    im, d = blank(); topbar(d, "Chess")
    import re as _re
    top, m, gap = 33, 3, 3
    action_h, status_h = 26, 24
    side = (H - top - m) // 8 * 8
    bx, by = m, top
    cell = side // 8

    px = bx + side + gap
    pw = W - px - m
    controls = status_h + gap + action_h
    body = side - controls - gap
    each = (body - gap) // 2

    masks = {}
    src = (ROOT / "src" / "games" / "ChessSprites.cpp").read_text(encoding="utf-8")
    blocks = _re.findall(r"\{\s*//\s*(\w+)(.*?)\}", src, _re.S)
    for name, body_ in blocks:
        masks[name] = [int(v, 16) for v in _re.findall(r"0x([0-9A-Fa-f]{8})", body_)]

    # The opening position after 1.e4, with the white queen selected.
    back = ["ROOK", "KNIGHT", "BISHOP", "QUEEN", "KING", "BISHOP", "KNIGHT", "ROOK"]
    board = {}
    for f in range(8):
        board[(f, 0)] = (back[f], True)
        board[(f, 1)] = ("PAWN", True)
        board[(f, 6)] = ("PAWN", False)
        board[(f, 7)] = (back[f], False)
    del board[(4, 1)]
    board[(4, 3)] = ("PAWN", True)             # the pawn on e4
    for frm, to in moves:                      # gen_gameplay plays moves on
        board[to] = board.pop(frm)
    if targets is None:                        # the white queen's moves
        targets = [(4, 1), (5, 2), (6, 3), (7, 4)]

    def paint(mask, pxx, pyy, size, colour):
        for ry in range(size):
            row = mask[ry * 32 // size]
            for rx in range(size):
                if (row >> (31 - rx * 32 // size)) & 1:
                    d.point((pxx + rx, pyy + ry), fill=colour)

    def piece(mask, x0, y0, size, white):
        paint(mask, x0 + 1, y0 + 1, size, (20, 20, 26) if white else (250, 250, 246))
        paint(mask, x0, y0, size, (250, 250, 246) if white else (20, 20, 26))

    for f in range(8):
        for r in range(8):
            x0, y0 = bx + f * cell, by + (7 - r) * cell
            light = (f + r) % 2 != 0
            fill = SUCCESS if (f, r) == selected else ((222, 210, 180) if light else (120, 96, 72))
            d.rectangle([x0, y0, x0 + cell - 1, y0 + cell - 1], fill=fill)
            if (f, r) in board:
                name, white = board[(f, r)]
                piece(masks[name], x0 + 1, y0 + 1, cell - 2, white)
            if (f, r) in targets:
                cx, cy = x0 + cell // 2, y0 + cell // 2
                rr = cell // 2 - 2
                d.ellipse([cx - rr, cy - rr, cx + rr, cy + rr], outline=SUCCESS)
    d.rectangle([bx, by, bx + side - 1, by + side - 1], outline=OUTLINE)

    # The panel: what each side has lost, the status, and the one button.
    # The losses are whatever is missing from the board, never typed in: a
    # fixed list once showed five captured pieces beside a full board.
    full = {"PAWN": 8, "KNIGHT": 2, "BISHOP": 2, "ROOK": 2, "QUEEN": 1, "KING": 1}

    def lost_by(white):
        out = []
        for name, n in full.items():
            left = sum(1 for nm, w in board.values() if nm == name and w == white)
            out += [(name, white)] * (n - left)
        return out

    tcell = 20
    for i, (ty, lost) in enumerate((
            (by, lost_by(True)),
            (by + each + gap, lost_by(False)))):
        # Backed by the shade its pieces are NOT, exactly as ChessGame does:
        # White's losses on the dark square colour, Black's on the light one.
        strip = (120, 96, 72) if i == 0 else (222, 210, 180)
        d.rectangle([px, ty, px + pw - 1, ty + each - 1], fill=strip)
        cols = pw // tcell
        for n, (name, white) in enumerate(lost):
            x0 = px + (n % cols) * tcell
            y0 = ty + (n // cols) * tcell
            piece(masks[name], x0 + 1, y0 + 1, tcell - 2, white)

    sy = by + side - action_h - gap - status_h
    d.text((px, sy), status[0], font=F1, fill=TEXT)
    d.text((px, sy + 10), status[1], font=F1, fill=MUTED)
    button(d, (px, by + side - action_h, pw, action_h), "End game")
    return im


def sea_battle(misses=None, hits=None, pending=None,
               status=("Hit!", "fire again", None), tally="Hits 4/11  lost 3"):
    """Sea Battle: hunting the enemy fleet, with your own sea beside it.

    Geometry restated from SeaBattleGame: the board takes the canvas height and
    the panel takes the width left over. Landscape only, on the fixed 320x240
    canvas, which is why there is no orientation branch here either.
    """
    im, d = blank(); topbar(d, "Sea Battle")
    top, m, gap = 33, 3, 3
    action_h, status_h, tally_h, label_h = 26, 24, 12, 11
    side = (H - top - m) // 8 * 8
    bx, by = m, top
    cell = side // 8

    px = bx + side + gap
    pw = W - px - m

    SEA, GRIDL = (30, 62, 104), (58, 96, 142)
    MISS, HIT, SHIP = (150, 168, 190), (214, 66, 54), (120, 128, 140)

    # A game part way through: some misses, some hits, one ship going down.
    misses = {5, 9, 18, 22, 33, 41, 47, 52, 58, 61} if misses is None else misses
    hits = {26, 27, 28, 35} if hits is None else hits
    pending = {13} if pending is None else pending

    for c in range(64):
        col, row = c % 8, c // 8
        x0, y0 = bx + col * cell, by + row * cell
        d.rectangle([x0, y0, x0 + cell - 1, y0 + cell - 1], fill=SEA, outline=GRIDL)
        cx, cy = x0 + cell // 2, y0 + cell // 2
        if c in misses:
            r = cell // 6
            d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=MISS)
        elif c in hits:
            r = cell // 3
            d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=HIT)
        elif c in pending:
            r = cell // 3
            d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=WARN)
    d.rectangle([bx, by, bx + side - 1, by + side - 1], outline=OUTLINE)

    # Our own sea, small, in the column: ships, damage, and their wasted shots.
    ms = (pw // 8) * 8
    mx, my = px + (pw - ms) // 2, by + label_h
    mcell = ms // 8
    d.text((mx, my - label_h), "Your sea", font=F1, fill=MUTED)
    ours = {1, 2, 3, 4, 19, 27, 35, 44, 45, 58, 59}
    incoming = {4, 19, 27, 30, 51, 58}
    for c in range(64):
        col, row = c % 8, c // 8
        x0, y0 = mx + col * mcell, my + row * mcell
        if c in ours and c in incoming:
            fill = HIT
        elif c in ours:
            fill = SHIP
        elif c in incoming:
            fill = MISS
        else:
            fill = SEA
        d.rectangle([x0, y0, x0 + mcell - 1, y0 + mcell - 1], fill=fill)
    d.rectangle([mx, my, mx + ms - 1, my + ms - 1], outline=OUTLINE)

    sy = my + ms + gap + 2
    d.text((px, sy), status[0], font=F2, fill=SUCCESS if status[2] is None else status[2])
    d.text((px, sy + 14), status[1], font=F1, fill=MUTED)
    d.text((px, sy + status_h), tally, font=F1, fill=MUTED)
    button(d, (px, by + side - action_h, pw, action_h), "End game")
    return im


# Ludo. Every number here is restated from src/games/LudoBoard.cpp -- the
# cell size, the board and panel origins, the yard insets and spot offsets,
# the colours -- so the picture is the device's layout rather than an
# impression of it. Change one there, change it here.
LUDO_SEAT = [(220, 48, 48), (36, 160, 72), (240, 196, 24), (32, 112, 216)]
LUDO_NAMES = ["Red", "Green", "Yellow", "Blue"]
LUDO_PAPER, LUDO_RULE, LUDO_INK = (250, 250, 244), (120, 124, 132), (26, 34, 48)
LUDO_SPOT, LUDO_STAR, LUDO_HI = (226, 229, 234), (150, 154, 162), (120, 230, 255)
LUDO_QUARTER = [(1, 6), (2, 6), (3, 6), (4, 6), (5, 6), (6, 5), (6, 4), (6, 3),
                (6, 2), (6, 1), (6, 0), (7, 0), (8, 0)]
LUDO_YARD = [(0, 0), (9, 0), (9, 9), (0, 9)]
LUDO_CELL, LUDO_BX, LUDO_BY = 13, 6, 37
LUDO_PX = LUDO_BX + 15 * LUDO_CELL + 8
LUDO_PW = W - LUDO_PX - 6


def _ludo_rot(c, times):
    col, row = c
    for _ in range(times):
        col, row = 14 - row, col
    return col, row


def _ludo_track(a):
    return _ludo_rot(LUDO_QUARTER[a % 13], a // 13)


def _ludo_home(seat, step):
    return _ludo_rot((1 + step, 7), seat)


def _ludo_cell_xy(c):
    return LUDO_BX + c[0] * LUDO_CELL, LUDO_BY + c[1] * LUDO_CELL


def _ludo_on_seat(seat):
    return LUDO_INK if seat == 2 else WHITE


def _ludo_token(d, cx, cy, seat, r, count=1):
    """One token: a shape per colour as well as the colour, as on the device."""
    fill = LUDO_SEAT[seat]
    if seat == 0:
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=fill, outline=LUDO_INK)
    elif seat == 1:
        d.rectangle([cx - r + 1, cy - r + 1, cx + r - 1, cy + r - 1], fill=fill, outline=LUDO_INK)
    elif seat == 2:
        d.polygon([(cx, cy - r), (cx + r, cy), (cx, cy + r), (cx - r, cy)], fill=fill, outline=LUDO_INK)
    else:
        d.polygon([(cx, cy - r), (cx + r, cy + r), (cx - r, cy + r)], fill=fill, outline=LUDO_INK)
    if count > 1:
        s = str(count)
        d.text((cx - d.textlength(s, font=F1) / 2, cy - 5), s, font=F1, fill=_ludo_on_seat(seat))


def _ludo_star(d, cx, cy, r, fill):
    pts = []
    for i in range(10):
        rad = r if i % 2 == 0 else r * 0.45
        ang = -math.pi / 2 + i * math.pi / 5
        pts.append((cx + rad * math.cos(ang), cy + rad * math.sin(ang)))
    d.polygon(pts, fill=fill)


def _ludo_board(d, pos, lit):
    """pos: seat -> four relative squares (None = yard, 56 = home).
    lit: set of (seat, token) that can move and are lit cyan."""
    C = LUDO_CELL
    d.rectangle([LUDO_BX - 1, LUDO_BY - 1, LUDO_BX + 15 * C, LUDO_BY + 15 * C], outline=LUDO_INK)
    for s in range(4):
        yx, yy = LUDO_BX + LUDO_YARD[s][0] * C, LUDO_BY + LUDO_YARD[s][1] * C
        d.rectangle([yx, yy, yx + 6 * C - 1, yy + 6 * C - 1], fill=LUDO_SEAT[s])
        d.rounded_rectangle([yx + 9, yy + 9, yx + 6 * C - 10, yy + 6 * C - 10], 6, fill=LUDO_PAPER)
        for t in range(4):
            sx = yx + (54 if t & 1 else 24)
            sy = yy + (54 if t & 2 else 24)
            here = s in pos and pos[s][t] is None
            d.ellipse([sx - 8, sy - 8, sx + 8, sy + 8],
                      fill=LUDO_HI if here and (s, t) in lit else LUDO_SPOT, outline=LUDO_SEAT[s])
            if here:
                _ludo_token(d, sx, sy, s, 6)

    # Who stands on which grid cell.
    at = {}
    for s, toks in pos.items():
        for t, rel in enumerate(toks):
            if rel is None or rel >= 56:
                continue
            c = _ludo_track((rel + 13 * s) % 52) if rel <= 50 else _ludo_home(s, rel - 51)
            at.setdefault(c, []).append((s, t))

    cells = [(_ludo_track(a), a) for a in range(52)]
    cells += [(_ludo_home(s, k), None) for s in range(4) for k in range(5)]
    home_seat = {_ludo_home(s, k): s for s in range(4) for k in range(5)}
    for c, a in cells:
        x, y = _ludo_cell_xy(c)
        if a is not None and a % 13 == 0:
            base = LUDO_SEAT[a // 13]
        elif a is None:
            base = LUDO_SEAT[home_seat[c]]
        else:
            base = LUDO_PAPER
        here = at.get(c, [])
        is_lit = any(k in lit for k in here)
        d.rectangle([x, y, x + C - 1, y + C - 1], fill=LUDO_RULE)
        d.rectangle([x + 1, y + 1, x + C - 1, y + C - 1], fill=LUDO_HI if is_lit else base)
        cx, cy = x + C // 2 + 1, y + C // 2 + 1
        if a is not None and a % 13 == 8 and not here:
            _ludo_star(d, cx, cy, 5, LUDO_STAR)
        seats = sorted({s for s, _ in here})
        if len(seats) == 1:
            _ludo_token(d, cx, cy, seats[0], 5, len(here))
        elif seats:
            corner = [(-3, -3), (3, -3), (3, 3), (-3, 3)]
            for s in seats:
                _ludo_token(d, cx + corner[s][0], cy + corner[s][1], s, 3)

    x0, y0 = LUDO_BX + 6 * C, LUDO_BY + 6 * C
    x1, y1 = x0 + 3 * C - 1, y0 + 3 * C - 1
    mx, my = (x0 + x1) // 2, (y0 + y1) // 2
    d.polygon([(x0, y0), (x0, y1), (mx, my)], fill=LUDO_SEAT[0])
    d.polygon([(x0, y0), (x1, y0), (mx, my)], fill=LUDO_SEAT[1])
    d.polygon([(x1, y0), (x1, y1), (mx, my)], fill=LUDO_SEAT[2])
    d.polygon([(x0, y1), (x1, y1), (mx, my)], fill=LUDO_SEAT[3])
    d.line([(x0, y0), (x1, y1)], fill=LUDO_INK)
    d.line([(x1, y0), (x0, y1)], fill=LUDO_INK)
    span, mid = 3 * C - 1, (3 * C - 1) // 2
    spots = [(x0 + 7, y0 + mid), (x0 + mid, y0 + 7), (x0 + span - 7, y0 + mid), (x0 + mid, y0 + span - 7)]
    for s, toks in pos.items():
        home = sum(1 for rel in toks if rel is not None and rel >= 56)
        if home:
            hx, hy = spots[s]
            d.text((hx - d.textlength(str(home), font=F1) / 2, hy - 5), str(home), font=F1,
                   fill=_ludo_on_seat(s))


def ludo(pos=None, lit=None, msg="Pick a token"):
    """Ludo: Red, a player, holding a 4 against two computers.

    Red's two tokens on one square are a block and carry a 2; Green shares a
    star with nobody yet; Yellow has one token home and one in its column. The
    two squares Red can move from are lit, which is what a player sees after
    rolling when there is a real choice to make.
    """
    im, d = blank(); topbar(d, "Ludo")
    if pos is None:
        pos = {0: [None, 3, 20, 20], 1: [None, None, 8, 17], 2: [8, 30, 53, 56]}
    _ludo_board(d, pos, lit={(0, 1), (0, 2), (0, 3)} if lit is None else lit)

    px, pw = LUDO_PX, LUDO_PW
    _ludo_token(d, px + 7, 38 + 9, 0, 6)
    d.text((px + 17, 39), "Red", font=F2, fill=TEXT)

    dx, dy = px + (pw - 44) // 2, 62
    d.rounded_rectangle([dx, dy, dx + 43, dy + 43], 8, fill=LUDO_SEAT[0])
    d.rounded_rectangle([dx + 4, dy + 4, dx + 39, dy + 39], 6, fill=(252, 252, 250))
    cx, cy = dx + 22, dy + 22
    for ox, oy in ((-10, -10), (10, 10), (10, -10), (-10, 10)):
        d.ellipse([cx + ox - 4, cy + oy - 4, cx + ox + 4, cy + oy + 4], fill=LUDO_INK)

    d.text((px + (pw - d.textlength(msg, font=F2)) / 2, 114), msg, font=F2, fill=TEXT)

    y = 132
    for s, right in ((0, ""), (1, "CPU"), (2, "CPU")):
        if s == 0:
            # The turn dot, lit: it blinks beside whoever's turn it is.
            d.ellipse([px + 1, y + 5, px + 7, y + 11], fill=TEXT)
        _ludo_token(d, px + 14, y + 8, s, 5)
        d.text((px + 23, y + 1), LUDO_NAMES[s], font=F2, fill=TEXT)
        if right:
            d.text((px + pw - 2 - d.textlength(right, font=F2), y + 1), right, font=F2, fill=MUTED)
        y += 17
    button(d, (px + 6, 204, pw - 14, 28), "End game")
    return im


def ludo_lobby():
    """Ludo: the lobby. Each seat in its own corner, as on the board.

    Tapping a seat cycles Empty, Player, Computer. The level applies to every
    computer in the game. Start needs two seats and at least one person.
    """
    im, d = blank(); topbar(d, "Ludo")
    kinds = ["Player", "Computer", "Player", "Empty"]
    for s in range(4):
        col = 1 if s in (1, 2) else 0
        row = 1 if s >= 2 else 0
        x, y, w, h = 8 + col * 156, 38 + row * 50, 148, 44
        empty = kinds[s] == "Empty"
        d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 6,
                            fill=SURFACE if empty else LUDO_SEAT[s], outline=OUTLINE)
        tx, ty = x + 20, y + h // 2
        d.ellipse([tx - 12, ty - 12, tx + 12, ty + 12], fill=LUDO_PAPER)
        _ludo_token(d, tx, ty, s, 8)
        ink = MUTED if empty else _ludo_on_seat(s)
        d.text((x + 40, y + 5), LUDO_NAMES[s], font=F2, fill=ink)
        d.text((x + 40, y + 23), kinds[s], font=F2, fill=ink)

    d.text((8, 145), "Computer", font=F2, fill=TEXT)
    button(d, (112, 138, 94, 30), "Easy", fill=TEXT, tc=BG)
    button(d, (212, 138, 94, 30), "Normal", fill=SURFACE, tc=TEXT)
    hint = "Tap a seat to change who sits there"
    d.text((8 + (304 - d.textlength(hint, font=F2)) / 2, 178), hint, font=F2, fill=MUTED)
    button(d, (60, 198, 120, 34), "Start")
    button(d, (192, 198, 120, 34), "Nearby")
    return im


def ludo_table():
    """Ludo: the table lobby, as the host sees it. Geometry from LudoLobby.cpp.

    One console has answered, one is still being asked -- invitations go out
    one at a time -- and one has not been invited. A computer fills the fourth
    seat. The tags are the four hex digits a console advertises; a console the
    owner has named would show the name instead, looked up on this device.
    """
    im, d = blank(); topbar(d, "Ludo")
    rows = [("A4F2 joined", PANEL, SUCCESS), ("Asking B1C3...", PANEL, TEXT),
            ("Invite 7E09", SURFACE, TEXT)]
    for i, (label, fill, ink) in enumerate(rows):
        button(d, (8, 36 + i * 34, 304, 30), label, fill=fill, tc=ink)
    note = "Moves travel by Bluetooth. Anyone near hears them."
    d.text((8 + (304 - d.textlength(note, font=F1)) / 2, 36 + 3 * 34 + 4), note, font=F1,
           fill=MUTED)
    button(d, (8, 172, 148, 26), "Computers: 1", fill=SURFACE)
    button(d, (164, 172, 148, 26), "Level: Easy", fill=SURFACE)
    button(d, (8, 204, 110, 30), "Back")
    button(d, (202, 204, 110, 30), "Start")
    return im


# Backgammon. Restated from src/games/BackgammonDraw.cpp -- the board origin,
# the point width, the bar and tray, the checker size and pitch, the panel.
BG_BX, BG_BY, BG_COL, BG_BAR_W = 4, 34, 17, 14
BG_BAR_X = BG_BX + 6 * BG_COL
BG_RIGHT_X = BG_BAR_X + BG_BAR_W
BG_BOARD_R = BG_RIGHT_X + 6 * BG_COL
BG_TRAY_X, BG_TRAY_W = BG_BOARD_R + 2, 18
BG_BOARD_H, BG_PT_H, BG_TRI_H, BG_R, BG_PITCH = 202, 96, 88, 7, 15
BG_PANEL_X = BG_TRAY_X + BG_TRAY_W + 4
BG_PANEL_W = W - BG_PANEL_X - 4
BG_FELT, BG_WOOD, BG_TRAY = (28, 96, 62), (96, 62, 38), (70, 45, 28)
BG_TRI = [(222, 190, 140), (160, 70, 52)]
BG_WHITE, BG_WHITE_EDGE = (246, 242, 232), (120, 110, 95)
BG_BLACK, BG_BLACK_EDGE = (44, 44, 54), (190, 190, 205)
BG_HI, BG_INK = (120, 230, 255), (26, 34, 48)


def _bg_point_rect(i):
    if i < 6:
        x = BG_RIGHT_X + (5 - i) * BG_COL
    elif i < 12:
        x = BG_BX + (11 - i) * BG_COL
    elif i < 18:
        x = BG_BX + (i - 12) * BG_COL
    else:
        x = BG_RIGHT_X + (i - 18) * BG_COL
    y = BG_BY if i >= 12 else BG_BY + BG_BOARD_H - BG_PT_H
    return x, y


def _bg_checker(d, cx, cy, white):
    fill, edge = (BG_WHITE, BG_WHITE_EDGE) if white else (BG_BLACK, BG_BLACK_EDGE)
    d.ellipse([cx - BG_R, cy - BG_R, cx + BG_R, cy + BG_R], fill=fill, outline=edge)
    d.ellipse([cx - BG_R + 3, cy - BG_R + 3, cx + BG_R - 3, cy + BG_R - 3], outline=edge)


def backgammon(selected=12, targets=frozenset({7, 9}), moves=()):
    """Backgammon against the computer: a 5-3 rolled, the checker on White's
    13-point picked up, and the two points it can reach marked.

    The position is a plausible middle game with fifteen checkers a side; the
    pip counts in the panel are computed from it, not typed.
    """
    im, d = blank(); topbar(d, "Backgammon")
    pt = [0] * 24
    for i, n in ((5, 4), (7, 3), (12, 4), (15, 1), (23, 2), (3, 1)):
        pt[i] = n
    for i, n in ((0, 2), (11, 4), (16, 3), (18, 4), (20, 2)):
        pt[i] = -n
    for a, b in moves:                         # gen_gameplay: White moves a->b
        pt[a] -= 1
        pt[b] += 1
    d.rectangle([BG_BX - 2, BG_BY - 2, BG_BOARD_R + 1, BG_BY + BG_BOARD_H + 1], fill=BG_WOOD)
    for i in range(24):
        x, y = _bg_point_rect(i)
        top = i >= 12
        cx = x + BG_COL // 2
        d.rectangle([x, y, x + BG_COL - 1, y + BG_PT_H - 1], fill=BG_FELT)
        if top:
            d.polygon([(x, y), (x + BG_COL - 1, y), (cx, y + BG_TRI_H)], fill=BG_TRI[i & 1])
        else:
            base = y + BG_PT_H - 1
            d.polygon([(x, base), (x + BG_COL - 1, base), (cx, base - BG_TRI_H)], fill=BG_TRI[i & 1])
        n = abs(pt[i])

        def slot(s, top=top, y=y):
            return y + BG_R + 1 + s * BG_PITCH if top else y + BG_PT_H - 2 - BG_R - s * BG_PITCH
        for s in range(min(n, 5)):
            _bg_checker(d, cx, slot(s), pt[i] > 0)
        if i == selected:
            cy = slot(min(n, 5) - 1)
            d.ellipse([cx - BG_R, cy - BG_R, cx + BG_R, cy + BG_R], outline=BG_HI, width=2)
        if i in targets:
            cy = slot(min(n, 4))
            d.ellipse([cx - 4, cy - 4, cx + 4, cy + 4], fill=BG_HI)
            d.rectangle([x, y, x + BG_COL - 1, y + BG_PT_H - 1], outline=BG_HI)
    d.rectangle([BG_BAR_X, BG_BY, BG_RIGHT_X - 1, BG_BY + BG_BOARD_H - 1], fill=BG_WOOD)
    d.rectangle([BG_TRAY_X, BG_BY, BG_TRAY_X + BG_TRAY_W - 1, BG_BY + BG_BOARD_H - 1], fill=BG_TRAY)

    px, pw = BG_PANEL_X, BG_PANEL_W
    d.ellipse([px, 38, px + 12, 50], fill=BG_WHITE, outline=BG_WHITE_EDGE)
    d.text((px + 16, 37), "You", font=F2, fill=TEXT)
    for k, face in enumerate((5, 3)):
        x0 = px + 2 + k * 36
        d.rounded_rectangle([x0, 56, x0 + 27, 83], 5, fill=(252, 252, 250), outline=BG_INK)
        cx, cy = x0 + 14, 70
        spots = {5: [(-8, -8), (8, 8), (8, -8), (-8, 8), (0, 0)], 3: [(-8, -8), (0, 0), (8, 8)]}[face]
        for ox, oy in spots:
            d.ellipse([cx + ox - 3, cy + oy - 3, cx + ox + 3, cy + oy + 3], fill=BG_INK)

    def pips(white):
        total = 0
        for i, v in enumerate(pt):
            if white and v > 0:
                total += v * (i + 1)
            if not white and v < 0:
                total += -v * (24 - i)
        return total
    d.text((px + 2, 98), "W%d B%d" % (pips(True), pips(False)), font=F1, fill=MUTED)
    d.text((px, 110), "Pick a", font=F2, fill=TEXT)
    d.text((px, 128), "point", font=F2, fill=TEXT)
    button(d, (px, 150, pw, 26), "Roll", fill=SURFACE, tc=MUTED)
    button(d, (px, 180, pw, 24), "Undo", fill=SURFACE, tc=MUTED)
    button(d, (px, 207, pw, 26), "End")
    return im


def backgammon_lobby():
    """Backgammon: three ways to play -- one console, the computer, or a
    console nearby. Each console in the room is a row saying what it is
    doing: one offers this console a game, one is playing a third, which is
    a plain row because pressing it does nothing."""
    im, d = blank(); topbar(d, "Backgammon")
    rows = [("Two players", PANEL, TEXT), ("Play the computer", PANEL, TEXT),
            ("A4F2 invites you", SUCCESS, ink_for(SUCCESS)), ("B1C3 is playing 7E09", None, None)]
    for r, (label, fill, ink) in enumerate(rows):
        if fill is None:
            plain_row(d, (10, 38 + r * 34, 300, 30), label)
        else:
            button(d, (10, 38 + r * 34, 300, 30), label, fill=fill, tc=ink)
    note = "Moves travel by Bluetooth. Anyone near hears them."
    d.text(((W - d.textlength(note, font=F1)) / 2, H - 14), note, font=F1, fill=MUTED)
    return im


# Mirabble. Restated from src/games/MirabbleDraw.cpp -- the board origin, the
# square pitch, the bonus layout (Mb::bonus() in MirabbleRules.cpp), the tile
# art and the panel. The tile values are MirabbleRules.cpp's VALUE table.
MB_CELL, MB_BX, MB_BY, MB_FRAME, MB_SIZE = 18, 4, 34, 3, 11
MB_PANEL_X = MB_BX + MB_SIZE * MB_CELL + MB_FRAME + 6
MB_PANEL_W = W - MB_PANEL_X - 3
MB_TILE_W, MB_TILE_H, MB_GAP, MB_RACK_Y, MB_PITCH = 24, 26, 3, 74, 28
MB_FRAME_C, MB_PLAIN = (24, 66, 72), (220, 231, 218)
MB_W3, MB_W2, MB_L3, MB_L2 = (224, 86, 70), (244, 166, 150), (44, 116, 196), (148, 202, 238)
MB_STAR = (255, 204, 64)
MB_TONES = {   # face, edge
    0: ((252, 234, 186), (194, 150, 86)), 3: ((252, 234, 186), (194, 150, 86)),
    1: ((255, 208, 92), (206, 140, 30)), 4: ((255, 208, 92), (206, 140, 30)),
    2: ((206, 240, 214), (96, 166, 120)), 5: ((186, 186, 190), (120, 120, 126)),
}
MB_SHEEN, MB_INK, MB_PICK = (255, 248, 226), (52, 36, 22), (40, 196, 255)
MB_SACK, MB_SACK_DARK = (196, 148, 92), (124, 84, 46)
MB_SEAT = [(255, 178, 48), (84, 176, 255)]
MB_VALUE = dict(zip("ABCDEFGHIJKLMNOPQRSTUVWXYZ",
                    [1, 3, 3, 2, 1, 4, 3, 4, 1, 8, 5, 2, 3, 1, 1, 3, 9, 1, 1, 1, 2, 5, 4, 8, 4, 9]))
MB_DIGITS = [[7, 5, 5, 5, 7], [2, 6, 2, 2, 7], [7, 1, 7, 4, 7], [7, 1, 7, 1, 7], [5, 5, 7, 1, 1],
             [7, 4, 7, 1, 7], [7, 4, 7, 5, 7], [7, 1, 2, 2, 2], [7, 5, 7, 5, 7], [7, 5, 7, 1, 7]]


def _mb_bonus(r, c):
    r = min(r, MB_SIZE - 1 - r)
    c = min(c, MB_SIZE - 1 - c)
    a, b = min(r, c), max(r, c)
    if (a, b) == (5, 5):
        return "star"
    if a == 0 and b in (0, 5):
        return "3W"
    if a == b and a in (1, 2):
        return "2W"
    if (a, b) in ((3, 3), (1, 5)):
        return "3L"
    if (a, b) in ((0, 3), (4, 4), (2, 4)):
        return "2L"
    return None


def mb_cell_xy(r, c):
    return MB_BX + c * MB_CELL, MB_BY + r * MB_CELL


def mb_slot_rect(i):
    k, row = (i, 0) if i < 4 else (i - 4, 1)
    return (MB_PANEL_X + k * (MB_TILE_W + MB_GAP), MB_RACK_Y + row * MB_PITCH, MB_TILE_W, MB_TILE_H)


def _mb_star(d, cx, cy, radius, fill):
    pts = []
    for k in range(10):
        rr = radius if k % 2 == 0 else radius * 0.42
        a = -math.pi / 2 + k * math.pi / 5
        pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    d.polygon(pts, fill=fill)


def mb_tile(d, x, y, w, h, letter, tone):
    face, edge = MB_TONES[tone]
    big = h >= MB_TILE_H
    rad = 4 if big else 3
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], rad, fill=edge)
    d.rounded_rectangle([x, y, x + w - 2, y + h - 3], rad, fill=face)
    d.line([(x + rad, y + 1), (x + w - rad - 2, y + 1)], fill=face if tone == 5 else MB_SHEEN)
    f = F4 if big else F2
    cx, cy = (x + 11, y + 13) if big else (x + 7, y + 8)
    tw = d.textlength(letter, font=f)
    d.text((cx - tw / 2, cy - f.size / 2 - 1), letter, font=f, fill=MB_INK)
    vx, vy = (x + w - 6, y + h - 9) if big else (x + w - 5, y + h - 8)
    for rr, bits in enumerate(MB_DIGITS[MB_VALUE[letter]]):
        for cc in range(3):
            if bits & (4 >> cc):
                d.point((vx + cc, vy + rr), fill=MB_INK)


MB_LABEL_INK = {"3W": WHITE, "2W": (120, 40, 36), "3L": WHITE, "2L": (22, 70, 120)}
MB_FILL = {"3W": MB_W3, "2W": MB_W2, "3L": MB_L3, "2L": MB_L2, "star": MB_W2}


def _mb_board(d, board, pending, theirs):
    d.rounded_rectangle([MB_BX - MB_FRAME, MB_BY - MB_FRAME, MB_BX + MB_SIZE * MB_CELL + MB_FRAME - 2,
                         MB_BY + MB_SIZE * MB_CELL + MB_FRAME - 2], 4, fill=MB_FRAME_C)
    for r in range(MB_SIZE):
        for c in range(MB_SIZE):
            x, y = mb_cell_xy(r, c)
            b = _mb_bonus(r, c)
            d.rectangle([x, y, x + 16, y + 16], fill=MB_FILL.get(b, MB_PLAIN))
            if (r, c) in board:
                mb_tile(d, x, y, 17, 17, board[(r, c)], 2 if (r, c) in theirs else 0)
            elif (r, c) in pending:
                mb_tile(d, x, y, 17, 17, pending[(r, c)], 1)
            elif b == "star":
                _mb_star(d, x + 8, y + 8, 7, MB_STAR)
            elif b:
                tw = d.textlength(b, font=F1)
                d.text((x + 9 - tw / 2, y + 3), b, font=F1, fill=MB_LABEL_INK[b])


def _mb_panel(d, scores, names, to_move, rack, pending_slots, selected, bag, news, tone,
              play, recall_on, swap_on, action="End"):
    px, pw = MB_PANEL_X, MB_PANEL_W
    for seat in (0, 1):
        x, y, w, h = px, 33 + seat * 20, pw, 18
        if seat == to_move:
            d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 5, fill=SURFACE)
        cy = y + h // 2
        d.ellipse([x + 3, cy - 5, x + 13, cy + 5], fill=MB_SEAT[seat])
        if seat == to_move:
            d.ellipse([x + 2, cy - 6, x + 14, cy + 6], outline=TEXT)
        d.text((x + 17, cy - F2.size / 2 - 1), names[seat], font=F2, fill=TEXT)
        sc = str(scores[seat])
        d.text((x + w - 4 - d.textlength(sc, font=F2), cy - F2.size / 2 - 1), sc, font=F2, fill=TEXT)
    for i in range(7):
        x, y, w, h = mb_slot_rect(i)
        d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 4, fill=SURFACE)
        if rack[i] is None or i in pending_slots:
            continue
        if i == selected:
            mb_tile(d, x, y, w, h, rack[i], 4)
            d.rounded_rectangle([x - 1, y - 1, x + w, y + h], 5, outline=MB_PICK)
            d.rounded_rectangle([x, y, x + w - 2, y + h - 3], 4, outline=MB_PICK)
        else:
            mb_tile(d, x, y, w, h, rack[i], 3)
    bx, by, bw, bh = px + 3 * (MB_TILE_W + MB_GAP), MB_RACK_Y + MB_PITCH, MB_TILE_W + 1, MB_TILE_H
    d.rounded_rectangle([bx + 1, by + 7, bx + bw - 2, by + bh - 1], 7, fill=MB_SACK)
    d.rectangle([bx + 8, by + 2, bx + bw - 9, by + 8], fill=MB_SACK)
    d.rectangle([bx + 6, by + 6, bx + bw - 7, by + 7], fill=MB_SACK_DARK)
    n = str(bag)
    d.text((bx + bw / 2 - d.textlength(n, font=F2) / 2, by + 17 - F2.size / 2 - 1), n, font=F2, fill=MB_INK)
    ny = MB_RACK_Y + 2 * MB_PITCH
    col = MUTED if tone == 0 else TEXT
    if tone >= 2:
        fill = MB_STAR if tone == 3 else WARN
        d.rounded_rectangle([px, ny, px + pw - 1, ny + 17], 9, fill=fill)
        col = MB_INK if tone == 3 else (0, 0, 0)
    f = F2 if d.textlength(news, font=F2) <= pw - 8 else F1
    d.text((px + pw / 2 - d.textlength(news, font=f) / 2, ny + 9 - f.size / 2 - 1), news, font=f, fill=col)
    if play:
        button(d, (px, 150, pw, 26), play, fill=SUCCESS, tc=ink_for(SUCCESS))
    else:
        button(d, (px, 150, pw, 26), "Play", fill=SURFACE, tc=MUTED)
    half = (pw - 4) // 2
    if recall_on:
        button(d, (px, 180, half, 23), "Undo")
    else:
        button(d, (px, 180, half, 23), "Undo", fill=SURFACE, tc=MUTED)
    if swap_on:
        button(d, (px + pw - half, 180, half, 23), "Swap")
    else:
        button(d, (px + pw - half, 180, half, 23), "Swap", fill=SURFACE, tc=MUTED)
    button(d, (px, 207, pw, 26), action)


MB_PLAYED = {}
for _w, _r, _c, _across in (("PLANET", 5, 2, True), ("CAKE", 4, 4, False), ("STAR", 4, 7, False)):
    for _i, _ch in enumerate(_w):
        MB_PLAYED[(_r, _c + _i) if _across else (_r + _i, _c)] = _ch
MB_THEIRS = {(4, 7), (6, 7), (7, 7)}
MB_RACK = ["B", "A", "I", "M", "N", "S", "O"]
MB_RAIN = [((7, 8), 1), ((7, 9), 2), ((7, 10), 4)]   # square, rack slot
MB_RAIN_SCORE = 1 + 1 + 1 + 2 * 1   # R A I N, the N on a double-letter square


def mirabble(laid=3, selected=None, played=False):
    """Mirabble against the computer: the computer has just played STAR down
    through PLANET (its tiles in mint), and the player is laying RAIN off its
    R -- A, I and N on the board in gold, their slots empty on the rack, and
    Play saying what it scores.

    `laid` tiles of RAIN are down; `selected` is a rack slot picked up;
    `played` shows the turn after Play (gen_gameplay.py)."""
    im, d = blank(); topbar(d, "Mirabble")
    board = dict(MB_PLAYED)
    pending = {}
    slots = set()
    for rc, slot in MB_RAIN[:laid]:
        pending[rc] = MB_RACK[slot]
        slots.add(slot)
    if played:
        board.update(pending)
        pending = {}
    _mb_board(d, board, pending, set(pending) if played else MB_THEIRS)
    scores = [34 + (MB_RAIN_SCORE if played else 0), 41]
    bag = 82 - 14 - len(MB_PLAYED) - (3 if played else 0)
    names = ["You", "CPU"]
    if played:
        rack = ["B", "E", "U", "M", "D", "S", "O"]
        _mb_panel(d, scores, names, 1, rack, set(), None, bag, "RAIN +%d" % MB_RAIN_SCORE, 1,
                  None, False, False)
    elif laid:
        # RA and RAI are not on the list: the news line asks, as the game does.
        word = "R" + "AIN"[:laid]
        whole = laid == 3
        _mb_panel(d, scores, names, 0, MB_RACK, slots, selected, bag,
                  word if whole else word + "?", 1 if whole else 2,
                  "Play +%d" % (MB_RAIN_SCORE if whole else laid + 1), True, False)
    else:
        _mb_panel(d, scores, names, 0, MB_RACK, slots, selected, bag,
                  "CPU: STAR +9" if selected is None else "Now tap a square",
                  1 if selected is None else 0, None, False, True)
    return im


def mirabble_lobby():
    """Mirabble: the name spelled in tiles, then three ways to play -- one
    console, the computer, or a console nearby, one of which is asking."""
    im, d = blank(); topbar(d, "Mirabble")
    name = "MIRABBLE"
    w = len(name) * MB_TILE_W + (len(name) - 1) * MB_GAP
    x0 = (W - w) // 2
    for i, ch in enumerate(name):
        mb_tile(d, x0 + i * (MB_TILE_W + MB_GAP), 36 + (2 if i & 1 else 0), MB_TILE_W, MB_TILE_H, ch,
                1 if i == 0 else 3)
    rows = [("Two players", PANEL, TEXT), ("Play the computer", PANEL, TEXT),
            ("A4F2 invites you", SUCCESS, ink_for(SUCCESS)), ("B1C3 is playing 7E09", None, None)]
    # The computer's row is the button and the Level chip beside it
    # (MirabbleGame::computerRect() / levelChipRect(): a 92px chip, 8px gap).
    chip_w, chip_gap = 92, 8
    for r, (label, fill, ink) in enumerate(rows):
        width = 300 - chip_w - chip_gap if r == 1 else 300
        if fill is None:
            plain_row(d, (10, 68 + r * 34, width, 30), label)
        else:
            button(d, (10, 68 + r * 34, width, 30), label, fill=fill, tc=ink)
    x, y = 10 + 300 - chip_w, 68 + 34
    d.rounded_rectangle([x, y, x + chip_w - 1, y + 29], 6, fill=SURFACE, outline=OUTLINE)
    d.text((x + 7, y + 3), "Level", font=F1, fill=MUTED)
    d.text((x + 7, y + 12), "Medium", font=F2, fill=TEXT)
    d.polygon([(x + chip_w - 16, y + 12), (x + chip_w - 8, y + 12), (x + chip_w - 12, y + 18)], fill=MUTED)
    note = "Tiles travel by Bluetooth. Anyone near hears them."
    d.text(((W - d.textlength(note, font=F1)) / 2, H - 14), note, font=F1, fill=MUTED)
    return im


# MicroPoly. Restated from src/games/MicroPolyDraw.cpp and MicroPolyRules.cpp --
# the 29px squares of a 7x7 ring, the middle's banner, card and dice, the panel.
MP_CELL, MP_BX, MP_BY, MP_BAND = 29, 4, 33, 7
MP_MID_X, MP_MID_Y, MP_MID_W = MP_BX + MP_CELL, MP_BY + MP_CELL, 5 * MP_CELL
MP_PANEL_X = MP_BX + 7 * MP_CELL + 5
MP_PANEL_W = W - MP_PANEL_X - 4
MP_PAPER, MP_INK, MP_FELT, MP_FELT_DARK = (250, 245, 228), (34, 40, 52), (196, 228, 200), (150, 196, 158)
MP_BANNER, MP_BANNER_LOW = (206, 38, 48), (120, 20, 28)
MP_GOLD, MP_GOLD_EDGE, MP_LUCKY = (246, 196, 40), (170, 120, 20), (124, 72, 196)
MP_HILITE, MP_HOUSE, MP_TOWER = (0, 190, 255), (40, 170, 80), (214, 40, 48)
MP_SEAT = [(228, 58, 58), (58, 118, 232), (36, 168, 80), (240, 190, 30)]
MP_SEAT_NAME = ["Red", "Blue", "Green", "Gold"]
MP_RENT_TIMES = (1, 4, 10, 20, 30)   # MicroPolyRules.h's RENT_TIMES
MP_GROUP = [(140, 86, 52), (120, 196, 240), (232, 96, 168), (246, 146, 40),
            (222, 52, 52), (246, 212, 48), (46, 166, 88), (44, 72, 170)]
# (kind, group, price, name) round the ring -- MicroPolyRules.cpp's BOARD.
MP_BOARD = [
    ["start", None, 0, "Start"], ["street", 0, 60, "Pebble Path"], ["street", 0, 70, "Acorn Alley"],
    ["lucky", None, 0, "Lucky"], ["street", 1, 80, "Kite Hill"], ["street", 1, 90, "Cloud Court"],
    ["jail", None, 0, "Jail"], ["street", 2, 100, "Candy Lane"], ["street", 2, 110, "Cupcake Row"],
    ["toll", None, 0, "Toll Bridge"], ["street", 3, 120, "Pumpkin Patch"], ["street", 3, 125, "Marigold Way"],
    ["rest", None, 0, "Rest Stop"], ["street", 4, 140, "Robin Road"], ["street", 4, 150, "Ruby Square"],
    ["lucky", None, 0, "Lucky"], ["street", 5, 160, "Sunny Street"], ["street", 5, 170, "Honey Hollow"],
    ["tojail", None, 0, "Go to Jail"], ["street", 6, 180, "Fern Gardens"], ["street", 6, 190, "Maple Grove"],
    ["toll", None, 0, "Toll Gate"], ["street", 7, 200, "Starlight Ave"], ["street", 7, 220, "Moon Plaza"],
]


def _mp_rect(q):
    if q <= 6:
        col, row = 6 - q, 6
    elif q <= 12:
        col, row = 0, 12 - q
    elif q <= 18:
        col, row = q - 12, 0
    else:
        col, row = 6, q - 18
    return MP_BX + col * MP_CELL, MP_BY + row * MP_CELL


def _mp_token(d, cx, cy, r, c):
    fill = MP_SEAT[c]
    if c == 0:
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=fill, outline=MP_INK)
    elif c == 1:
        d.rectangle([cx - r, cy - r, cx + r, cy + r], fill=fill, outline=MP_INK)
    elif c == 2:
        d.polygon([(cx - r - 1, cy), (cx, cy - r - 1), (cx + r + 1, cy), (cx, cy + r + 1)],
                  fill=fill, outline=MP_INK)
    else:
        d.polygon([(cx - r - 1, cy + r), (cx + r + 1, cy + r), (cx, cy - r - 1)], fill=fill, outline=MP_INK)


def _mp_text_c(d, text, cx, cy, f, fill):
    d.text((cx - d.textlength(text, font=f) / 2, cy - f.size / 2 - 1), text, font=f, fill=fill)


def _mp_coin(d, cx, cy, r):
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=MP_GOLD, outline=MP_GOLD_EDGE)
    if r >= 5:
        d.ellipse([cx - r + 2, cy - r + 2, cx + r - 2, cy + r - 2], outline=MP_GOLD_EDGE)


def _mp_mix(a, b):
    return tuple((p + q) // 2 for p, q in zip(a, b))


def _mp_darker(c):
    return _mp_mix(c, (0, 0, 0))


def _mp_lighter(c):
    return _mp_mix(c, (255, 255, 255))


def _mp_shadow(g):
    return _mp_mix(g, _mp_darker(g))


def _mp_fill(d, x, y, w, h, c):
    if w > 0 and h > 0:
        d.rectangle([x, y, x + w - 1, y + h - 1], fill=c)


def _mp_disc(d, cx, cy, r, c):
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=c)


# MicroPolyDraw.cpp's bird's-eye art, restated: lit top, dark rim, a shadow
# down and to the right.
def _mp_thick_coin(d, cx, cy, r, ground):
    _mp_disc(d, cx + 2, cy + 3, r, _mp_shadow(ground))
    _mp_disc(d, cx, cy + 2, r, MP_GOLD_EDGE)
    _mp_disc(d, cx, cy, r, MP_GOLD)
    if r >= 5:
        d.ellipse([cx - r + 2, cy - r + 2, cx + r - 2, cy + r - 2], outline=MP_GOLD_EDGE)
    _mp_disc(d, cx - r // 2, cy - r // 2, 1, _mp_lighter(MP_GOLD))


def _mp_jail_art(d, ox, oy, ground):
    stone, face = (176, 176, 188), (112, 112, 126)
    _mp_fill(d, ox + 8, oy + 6, 17, 15, _mp_shadow(ground))
    _mp_fill(d, ox + 5, oy + 3, 17, 14, stone)
    _mp_fill(d, ox + 5, oy + 17, 17, 3, face)
    _mp_fill(d, ox + 5, oy + 3, 17, 1, _mp_lighter(stone))
    _mp_fill(d, ox + 8, oy + 6, 11, 9, (70, 58, 66))
    _mp_fill(d, ox + 8, oy + 12, 11, 3, (96, 82, 90))
    for i in range(4):
        bx = ox + 9 + i * 3
        _mp_fill(d, bx, oy + 5, 1, 11, (232, 232, 240))
        _mp_fill(d, bx + 1, oy + 5, 1, 11, (90, 90, 104))
    _mp_fill(d, ox + 8, oy + 6, 11, 1, (232, 232, 240))


def _mp_police_art(d, ox, oy, ground):
    body, glass = (40, 62, 150), (150, 200, 235)
    d.rounded_rectangle([ox + 5, oy + 10, ox + 26, oy + 22], 4, fill=_mp_shadow(ground))
    for wx in (6, 18):
        _mp_fill(d, ox + wx, oy + 7, 4, 2, MP_INK)
        _mp_fill(d, ox + wx, oy + 20, 4, 2, MP_INK)
    d.rounded_rectangle([ox + 3, oy + 8, ox + 24, oy + 20], 4, fill=body)
    _mp_fill(d, ox + 10, oy + 8, 8, 13, (250, 250, 250))
    _mp_fill(d, ox + 6, oy + 10, 3, 9, glass)
    _mp_fill(d, ox + 20, oy + 10, 2, 9, glass)
    _mp_fill(d, ox + 5, oy + 9, 18, 1, _mp_lighter(body))
    _mp_fill(d, ox + 12, oy + 10, 4, 4, (226, 40, 40))
    _mp_fill(d, ox + 12, oy + 15, 4, 4, (40, 96, 236))


def _mp_start_art(d, ox, ay, ground):
    top, side, lit = (30, 150, 70), (16, 96, 44), (120, 210, 140)
    for k, tone in ((2, _mp_shadow(ground)), (1, side), (0, top)):
        d.polygon([(ox + 5 + k, ay - 2 + k), (ox + 14 + k, ay - 10 + k), (ox + 14 + k, ay + 6 + k)], fill=tone)
        _mp_fill(d, ox + 14 + k, ay - 5 + k, 10, 7, tone)
    d.line([(ox + 6, ay - 3), (ox + 13, ay - 9)], fill=lit)
    _mp_fill(d, ox + 14, ay - 5, 10, 1, lit)


def _mp_lucky_art(d, ox, oy, ground):
    d.rounded_rectangle([ox + 9, oy + 6, ox + 23, oy + 26], 3, fill=_mp_shadow(ground))
    d.rounded_rectangle([ox + 7, oy + 4, ox + 21, oy + 24], 3, fill=MP_LUCKY)
    _mp_fill(d, ox + 9, oy + 5, 11, 1, _mp_lighter(MP_LUCKY))
    _mp_fill(d, ox + 8, oy + 6, 1, 17, _mp_lighter(MP_LUCKY))


def _mp_house3d(d, hx, hy, band):
    _mp_fill(d, hx + 1, hy + 1, 5, 5, _mp_darker(band))
    _mp_fill(d, hx, hy, 5, 5, MP_HOUSE)
    _mp_fill(d, hx, hy, 5, 2, _mp_lighter(MP_HOUSE))
    _mp_fill(d, hx + 4, hy + 2, 1, 3, _mp_darker(MP_HOUSE))


def _mp_tower3d(d, x, y, w, h, band):
    _mp_fill(d, x + 1, y + 1, w, h, _mp_darker(band))
    _mp_fill(d, x, y, w, h, MP_TOWER)
    if w >= h:
        _mp_fill(d, x, y, w, 1, _mp_lighter(MP_TOWER))
        for k in range(x + 2, x + w - 1, 3):
            d.point((k, y + h // 2 + 1), fill=MP_GOLD)
    else:
        _mp_fill(d, x, y, 1, h, _mp_lighter(MP_TOWER))
        for k in range(y + 2, y + h - 1, 3):
            d.point((x + w // 2 + 1, k), fill=MP_GOLD)


def _mp_die(d, x, y, s, face):
    d.rounded_rectangle([x, y, x + s - 1, y + s - 1], 5, fill=MP_INK)
    d.rounded_rectangle([x + 1, y + 1, x + s - 2, y + s - 2], 4, fill=(252, 252, 250))
    if not face:
        return
    cx, cy, k, p = x + s // 2, y + s // 2, s // 4, 3
    col = MP_BANNER if face == 1 else MP_INK
    spots = []
    if face & 1:
        spots.append((0, 0))
    if face >= 2:
        spots += [(-k, -k), (k, k)]
    if face >= 4:
        spots += [(k, -k), (-k, k)]
    if face == 6:
        spots += [(-k, 0), (k, 0)]
    for ox, oy in spots:
        d.ellipse([cx + ox - p, cy + oy - p, cx + ox + p, cy + oy + p], fill=col)


def _mp_wrap(d, text, width, f):
    words, line, lines = text.split(), "", []
    for word in words:
        test = (line + " " + word).strip()
        if d.textlength(test, font=f) > width and line:
            lines.append(line)
            line = word
        else:
            line = test
    lines.append(line)
    return lines


def _mp_square(d, q, owner, level, tokens, focus):
    x, y = _mp_rect(q)
    kind, group, price, _ = MP_BOARD[q]
    side = 4 if q % 6 == 0 else q // 6
    ground = {"start": (206, 240, 210), "jail": (255, 222, 170), "rest": (200, 232, 250),
              "tojail": (255, 206, 196), "lucky": (237, 222, 239)}.get(kind, MP_PAPER)
    d.rectangle([x, y, x + MP_CELL - 1, y + MP_CELL - 1], fill=ground, outline=MP_INK)
    fx, fy, fw, fh = x + 1, y + 1, MP_CELL - 2, MP_CELL - 2
    cx, cy = x + MP_CELL // 2, y + MP_CELL // 2
    if kind == "street":
        bx, by, bw, bh = fx, fy, fw, fh
        if side == 0:
            bh = MP_BAND; fy += MP_BAND; fh -= MP_BAND
        elif side == 1:
            bx = x + MP_CELL - 1 - MP_BAND; bw = MP_BAND; fw -= MP_BAND
        elif side == 2:
            by = y + MP_CELL - 1 - MP_BAND; bh = MP_BAND; fh -= MP_BAND
        else:
            bw = MP_BAND; fx += MP_BAND; fw -= MP_BAND
        d.rectangle([bx, by, bx + bw - 1, by + bh - 1], fill=MP_GROUP[group])
        across = side in (0, 2)
        if level == 4:
            if across:
                _mp_tower3d(d, bx + 6, by + 1, bw - 13, bh - 3, MP_GROUP[group])
            else:
                _mp_tower3d(d, bx + 1, by + 6, bw - 3, bh - 13, MP_GROUP[group])
        else:
            for h in range(level):
                hx, hy = (bx + 3 + h * 8, by + 1) if across else (bx + 1, by + 3 + h * 8)
                _mp_house3d(d, hx, hy, MP_GROUP[group])
        if owner is not None:
            oc = MP_SEAT[owner]
            d.rectangle([fx, fy, fx + fw - 1, fy + fh - 1], outline=oc)
            d.rectangle([fx + 1, fy + 1, fx + fw - 2, fy + fh - 2], outline=oc)
        else:
            py = fy + 5 if side == 2 else fy + fh - 5
            _mp_text_c(d, str(price), fx + fw // 2, py, F1, (110, 110, 110))
    elif kind == "start":
        _mp_start_art(d, x, cy - 1, ground)
        _mp_text_c(d, "+100", cx, y + MP_CELL - 6, F1, (20, 100, 40))
    elif kind == "jail":
        _mp_jail_art(d, x, y, ground)
        _mp_text_c(d, "Jail", cx, y + MP_CELL - 5, F1, MP_INK)
    elif kind == "rest":
        for ox, oy in ((0, -5), (-5, 3), (5, 3)):
            _mp_thick_coin(d, cx + ox, cy + oy, 6, ground)
    elif kind == "tojail":
        _mp_police_art(d, x, y, ground)
    elif kind == "lucky":
        _mp_lucky_art(d, x, y, ground)
        _mp_text_c(d, "?", cx, cy + 1, F2, WHITE)
    elif kind == "toll":
        _mp_thick_coin(d, cx, cy - 4, 8, ground)
        _mp_text_c(d, "$", cx, cy - 3, F2, MP_GOLD_EDGE)
        _mp_text_c(d, "75", cx, y + MP_CELL - 5, F1, MP_INK)
    for i, c in enumerate(tokens):
        tx = fx + fw // 2 + (5 if i & 1 else -5)
        ty = fy + fh // 2 + (5 if i & 2 else -5)
        _mp_disc(d, tx + 1, ty + 2, 4, _mp_shadow(ground))
        _mp_token(d, tx, ty, 4, c)
    if focus:
        d.rectangle([x + 1, y + 1, x + MP_CELL - 2, y + MP_CELL - 2], outline=MP_HILITE)
        d.rectangle([x + 2, y + 2, x + MP_CELL - 3, y + MP_CELL - 3], outline=MP_HILITE)


def _mp_card(d, focus, card, owners, levels, turn_name, turn_colour, rnd):
    x, y, w, h = MP_MID_X + 4, MP_MID_Y + 31, MP_MID_W - 8, 79
    if card is not None:
        d.rounded_rectangle([x + 2, y + 2, x + w + 1, y + h + 1], 6, fill=MP_FELT_DARK)
        d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 6, fill=MP_LUCKY)
        d.rounded_rectangle([x + 3, y + 3, x + w - 4, y + h - 4], 4, outline=WHITE)
        _mp_text_c(d, "Lucky!", x + w // 2, y + 14, F2, MP_GOLD)
        for i, ln in enumerate(_mp_wrap(d, card, w - 16, F2)[:3]):
            _mp_text_c(d, ln, x + w // 2, y + 34 + i * 15, F2, WHITE)
        return
    if focus is not None:
        kind, group, price, name = MP_BOARD[focus]
        band = MP_GROUP[group]
        d.rounded_rectangle([x + 2, y + 2, x + w + 1, y + h + 1], 5, fill=MP_FELT_DARK)
        d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 5, fill=WHITE, outline=MP_INK)
        d.rectangle([x + 3, y + 3, x + w - 4, y + 19], fill=band)
        _mp_text_c(d, name, x + w // 2, y + 12, F2, on_fill(band))
        base = price // 10
        rows = ["Price $%d   Rent $%d" % (price, base), "Both colours: rent $%d" % (base * 2),
                "Houses $%d/%d/%d" % (base * MP_RENT_TIMES[1], base * MP_RENT_TIMES[2], base * MP_RENT_TIMES[3]),
                "Tower $%d  Build $%d" % (base * MP_RENT_TIMES[4], 50 * (1 + group // 2))]
        for i, row in enumerate(rows):
            d.text((x + 6, y + 24 + i * 10), row, font=F1, fill=MP_INK)
        if owners.get(focus) is None:
            d.text((x + 6, y + 66), "For sale", font=F1, fill=(30, 140, 70))
        else:
            o = owners[focus]
            _mp_token(d, x + 10, y + 69, 4, o)
            d.text((x + 18, y + 66), "%s  %dh  Rent $%d" % (MP_SEAT_NAME[o], levels.get(focus, 0), base), font=F1,
                   fill=MP_INK)
        return
    cx = x + w // 2
    _mp_token(d, cx, y + 22, 11, turn_colour)
    label = "Your turn" if turn_name == "You" else "%s's turn" % turn_name
    _mp_text_c(d, label, cx, y + 46, F4, MP_INK)
    _mp_text_c(d, rnd, cx, y + 68, F1, (60, 100, 70))


def micropoly(tokens=None, owners=None, levels=None, focus=7, card=None, dice=(4, 3), pot=75,
              cash=(1000, 905, 932), msg="Buy Candy Lane for $100?",
              primary=("Buy $100", True), secondary=("Pass", True), turn=0, rnd="Round 2 of 15"):
    """Vepoly: Red, a player against two computers, has rolled 4 + 3 from
    Start onto Candy Lane.

    Blue (a computer) owns both sky-blue streets and has built a house on
    one; Green owns Acorn Alley. The street's card is up in the middle of the
    board and the panel offers Buy or Pass. Everything here is the firmware's
    geometry, restated -- including which side of each square the colour band
    faces."""
    im, d = blank(); topbar(d, "Vepoly")
    tokens = {7: [0], 4: [1], 15: [2]} if tokens is None else tokens
    owners = {4: 1, 5: 1, 2: 2} if owners is None else owners
    levels = {4: 1} if levels is None else levels
    d.rectangle([MP_BX - 1, MP_BY - 1, MP_BX + 7 * MP_CELL, MP_BY + 7 * MP_CELL], outline=MP_INK)
    d.rectangle([MP_MID_X, MP_MID_Y, MP_MID_X + MP_MID_W - 1, MP_MID_Y + MP_MID_W - 1], fill=MP_FELT)
    bx, by, bw, bh = MP_MID_X + 4, MP_MID_Y + 3, MP_MID_W - 8, 25
    d.rounded_rectangle([bx + 2, by + 2, bx + bw + 1, by + bh + 1], 6, fill=MP_FELT_DARK)
    d.rounded_rectangle([bx, by, bx + bw - 1, by + bh - 1], 6, fill=MP_BANNER, outline=MP_BANNER_LOW)
    d.line([(bx + 6, by + 2), (bx + bw - 7, by + 2)], fill=(240, 110, 110))
    _mp_text_c(d, "Vepoly", bx + bw // 2 + 1, by + bh // 2 + 2, F4, MP_BANNER_LOW)
    _mp_text_c(d, "Vepoly", bx + bw // 2, by + bh // 2 + 1, F4, WHITE)
    for q in range(24):
        _mp_square(d, q, owners.get(q), levels.get(q, 0), tokens.get(q, []), q == focus)
    names = [MP_SEAT_NAME[i] for i in range(len(cash))]
    _mp_card(d, focus, card, owners, levels, names[turn], turn, rnd)
    # The pot on Rest Stop, then the dice.
    dx, dy, dw, dh = MP_MID_X + 4, MP_MID_Y + 112, MP_MID_W - 8, 31
    _mp_coin(d, dx + 9, dy + dh // 2, 8)
    d.text((dx + 21, dy + dh // 2 - 8), "$%d" % pot, font=F2, fill=MP_INK)
    _mp_die(d, dx + dw - 62, dy + 1, 28, dice[0])
    _mp_die(d, dx + dw - 29, dy + 1, 28, dice[1])

    px, pw = MP_PANEL_X, MP_PANEL_W
    for i, money in enumerate(cash):
        y = 34 + i * 21
        if i == turn:
            d.rounded_rectangle([px, y, px + pw - 1, y + 19], 4, fill=SURFACE)
            d.rectangle([px, y + 3, px + 2, y + 16], fill=MP_SEAT[i])
        _mp_token(d, px + 12, y + 10, 5, i)
        label = names[i] if i == 0 else names[i] + " CPU"
        d.text((px + 21, y + 1), label, font=F1, fill=TEXT)
        amount = "$%d" % money
        d.text((px + pw - 3 - d.textlength(amount, font=F2), y + 2), amount, font=F2, fill=TEXT)
    ny = 34 + 4 * 21
    d.line([(px, ny), (px + pw - 1, ny)], fill=OUTLINE)
    for i, ln in enumerate(_mp_wrap(d, msg, pw, F1)[:3]):
        d.text((px, ny + 3 + i * 10), ln, font=F1, fill=TEXT)
    bw2 = pw - 2
    if primary[1]:
        button(d, (px, 154, bw2, 24), primary[0], fill=SUCCESS, tc=on_fill(SUCCESS))
    else:
        button(d, (px, 154, bw2, 24), primary[0], fill=SURFACE, tc=MUTED)
    button(d, (px, 182, bw2, 22), secondary[0], fill=PANEL if secondary[1] else SURFACE,
           tc=TEXT if secondary[1] else MUTED)
    button(d, (px, 208, bw2, 22), "End game")
    return im


def micropoly_lobby():
    """Vepoly: the lobby. Four seats, each tapped round Player, Computer
    and Off; Short or Long, and how hard the computers bargain; Start. Below, the consoles in the room, one of
    them offering a game. Geometry from MicroPolyDraw.cpp."""
    im, d = blank(); topbar(d, "Vepoly")
    kinds = ["Player", "Computer", "Computer", "Off"]
    for c in range(4):
        x, y, w, h = 10 + c * 76, 38, 70, 48
        off = kinds[c] == "Off"
        button(d, (x, y, w, h), "", fill=SURFACE if off else PANEL)
        if off:
            d.ellipse([x + w // 2 - 10, y + 7, x + w // 2 + 10, y + 27], outline=MUTED)
        else:
            _mp_token(d, x + w // 2, y + 17, 10, c)
        _mp_text_c(d, kinds[c], x + w // 2, y + 38, F1, MUTED if off else TEXT)
    button(d, (10, 94, 96, 26), "15 rounds", fill=ACCENT, tc=on_fill(ACCENT))
    button(d, (112, 94, 96, 26), "To the end")
    button(d, (214, 94, 96, 26), "Deals: Fair")
    button(d, (10, 128, 300, 30), "Start Vepoly", fill=SUCCESS, tc=on_fill(SUCCESS))
    note = "Choices travel by Bluetooth. Anyone near hears them."
    d.text(((W - d.textlength(note, font=F1)) / 2, 164), note, font=F1, fill=MUTED)
    button(d, (10, 176, 300, 28), "A4F2 invites you", fill=SUCCESS, tc=on_fill(SUCCESS))
    button(d, (10, 207, 300, 28), "Play 7E09 nearby", fill=SURFACE)
    return im

GOAL_W = 52   # LevelGoal::ROW_W: six dots of 7px, 9 apart


def level_dots(d, x, cy, goal):
    """LevelGoal::draw(): six dots from x, `goal` of them full -- or "Top
    level" where goal is None, at the highest level."""
    if goal is None:
        d.text((x, cy - 5), "Top level", font=F1, fill=TEXT)
        return
    for i in range(6):
        cx = x + 3 + i * 9
        d.ellipse([cx - 3, cy - 3, cx + 3, cy + 3], fill=SUCCESS if i < goal else MUTED)
        if i >= goal:
            d.ellipse([cx - 2, cy - 2, cx + 2, cy + 2], fill=BG)


def goal_words(goal, level, otherwise="Tap the answer"):
    """LevelGoal::words(), or what the screen says at the highest level."""
    if goal is None:
        return otherwise
    return "%d more to Level %d" % (6 - goal, int(str(level).split()[-1]) + 1)


def goal_column(d, x, y, w, goal, level):
    """LevelGoal::column(): the words down the space beside a picture."""
    line, rows = "", []
    for word in ("Level up!" if goal == 6 else goal_words(goal, level)).split():
        trial = (line + " " + word).strip()
        if line and d.textlength(trial, font=F2) > w:
            rows.append(line)
            trial = word
        line = trial
    for i, row in enumerate(rows + [line]):
        d.text((x, y + i * 18), row, font=F2, fill=TEXT)


def flags_country(goal=3):
    im, d = blank(); topbar(d, "Guess the Flag")
    d.text((8, 32), "3/5", font=F2, fill=TEXT)
    d.text((W - 8 - d.textlength("+2", font=F2), 32), "+2", font=F2, fill=GOLD)
    button(d, (132, 31, 56, 16), "Level 1", f=F1)
    level_dots(d, 193, 39, goal)
    goal_column(d, 249, 56, W - 4 - 249, goal, 1)
    d.rectangle([78, 50, 242, 174], fill=WHITE, outline=OUTLINE)
    f = art("mnf_flag_br")
    if f: im.paste(f.resize((160, 120), Image.NEAREST), (80, 52), f.resize((160, 120), Image.NEAREST))
    q = "Which country?"
    d.text((W / 2 - d.textlength(q, font=F2) / 2, 174), q, font=F2, fill=TEXT)
    for i, (lab, ok) in enumerate([("Brazil", True), ("Argentina", 0), ("Portugal", 0), ("Colombia", 0)]):
        button(d, (6 + (i % 2) * 158, 190 + (i // 2) * 25, 150, 23), lab,
               SUCCESS if ok else PANEL, ink_for(SUCCESS) if ok else TEXT)
    return im


def flags_capital(answered=False, goal=4):
    im, d = blank(); topbar(d, "Guess the Flag")
    d.text((8, 32), "4/5", font=F2, fill=TEXT)
    d.text((W - 8 - d.textlength("+3", font=F2), 32), "+3", font=F2, fill=GOLD)
    button(d, (132, 31, 56, 16), "Level 1", f=F1)
    level_dots(d, 193, 39, goal)
    goal_column(d, 249, 56, W - 4 - 249, goal, 1)
    d.rectangle([78, 50, 242, 174], fill=WHITE, outline=OUTLINE)
    f = art("mnf_flag_br")
    if f: im.paste(f.resize((160, 120), Image.NEAREST), (80, 52), f.resize((160, 120), Image.NEAREST))
    q = "Bonus! Capital of Brazil?"
    d.text((W / 2 - d.textlength(q, font=F2) / 2, 174), q, font=F2, fill=GOLD)
    for i, lab in enumerate(["Brasilia", "Buenos Aires", "Lisbon", "Bogota"]):
        ok = answered and i == 0
        button(d, (6 + (i % 2) * 158, 190 + (i // 2) * 25, 150, 23), lab,
               SUCCESS if ok else None, ink_for(SUCCESS) if ok else None)
    return im


# The Countries game was removed, and with it the djaiss/mapsicon country
# outlines -- there is no mnf_map_* artwork in the library any more, so the
# two screens that used it are gone rather than rendering blank.


# At level 1 all three ask about the nine famous states (StateData.cpp's tier 1)
# and offer nothing else, so every wrong answer below is one of the nine: the
# capital of another state, never another town in Texas.


def states(answered=True, goal=4):
    """US States on its side, StatesGame.cpp's layoutFor(): the state large on
    y 72, the question on y 112, and what was right in the question's place
    once it is answered."""
    im, d = blank(); topbar(d, "US States")
    d.text((8, 32), "3/6" if answered else "2/5", font=F2, fill=TEXT)
    button(d, (132, 31, 56, 16), "Level 1", f=F1)
    level_dots(d, 193, 39, goal)
    g = goal_words(goal, 1)
    d.text((W / 2 - d.textlength(g, font=F2) / 2, 127), g, font=F2, fill=MUTED)
    d.text((W / 2, 72), "Texas", font=F4, fill=read_on((90, 170, 255), BG), anchor="mm")
    q = "Yes! Austin" if answered else "What is its capital?"
    d.text((W / 2 - d.textlength(q, font=F2) / 2, 105), q, font=F2,
           fill=read_on(SUCCESS, BG) if answered else TEXT)
    for i, lab in enumerate(["Austin", "Sacramento", "Boston", "Honolulu"]):
        button(d, (6 + (i % 2) * 158, 150 + (i // 2) * 40, 150, 36), lab,
               SUCCESS if i == 0 else PANEL, ink_for(SUCCESS) if i == 0 else TEXT)
    return im


def _state_header(d, title, score, capitals, goal, dots_y, words_x):
    """State Flags' and State Maps' counters: states named out of states asked,
    the level and how far the next one is, and in gold how many capitals were
    right as well."""
    topbar(d, title)
    d.text((8, 32), score, font=F2, fill=TEXT)
    d.text((W - 8 - d.textlength(capitals, font=F2), 32), capitals, font=F2, fill=GOLD)
    button(d, (132, 31, 56, 16), "Level 1", f=F1)
    level_dots(d, 193, dots_y, goal)
    goal_column(d, words_x, 56, W - 4 - words_x, goal, 1)


def _which_state(d, answers, y=169, top=186, tall=25):
    """The question and the four answers under a picture, on its side: the same
    layoutFor() numbers in StateFlagGame.cpp and StateMapGame.cpp, and Flags'.
    A flag reaches further down than a map, so its question and its answers
    are lower and the answers less tall."""
    q = "Which state?"
    d.text((W / 2 - d.textlength(q, font=F2) / 2, y), q, font=F2, fill=TEXT)
    for i, lab in enumerate(answers):
        button(d, (6 + (i % 2) * 158, top + (i // 2) * (tall + 2), 150, tall), lab,
               SUCCESS if i == 0 else PANEL, ink_for(SUCCESS) if i == 0 else TEXT)


def stateflags(score="2/6", goal=3):
    im, d = blank(); _state_header(d, "State Flags", score, "+1", goal, 39, 247)
    d.rectangle([78, 50, 241, 173], fill=WHITE, outline=OUTLINE)
    f = art("mnf_state_flag_ca")
    if f:
        f2 = f.resize((f.width * 2, f.height * 2), Image.NEAREST)
        im.paste(f2, (80 + (160 - f2.width) // 2, 52 + (120 - f2.height) // 2), f2)
    _which_state(d, ["California", "Texas", "Alaska", "New York"], y=174, top=190, tall=23)
    return im


def statemaps(score="4/6", goal=4):
    """The outline is painted in one blue on the theme's own ground, inside a
    frame: StateMapGame::render()."""
    im, d = blank(); _state_header(d, "State Maps", score, "+2", goal, 39, 215)
    d.rectangle([110, 50, 209, 149], fill=BG, outline=OUTLINE)
    m = tinted("mnf_state_map_fl", (36, 132, 204))
    if m: im.paste(m, (112 + (96 - m.width) // 2, 52 + (96 - m.height) // 2), m)
    _which_state(d, ["Florida", "Washington", "Hawaii", "Illinois"])
    return im


# --- the tracing games ------------------------------------------------------
#
# Trace and Cursive share LetterTracer, so they share one mock-up chrome and
# one way of reading glyph data. Every still draws the REAL letterform from the
# real table -- these were hand-placed points once and drifted the moment the
# layout changed, which is the whole argument for deriving them.
#
# The arrows and the printed words are RESTATED here, not approximated: the
# placement below is LetterTracerArrows.cpp's, candidate for candidate, and the
# spelling is LetterTracerWords.cpp's. If either changes, change this too, or
# the pictures will show arrows the device does not draw.

# The same screens held upright, and for each hand, are LetterTracerLayout.h's
# landscapeFor() and portraitFor(), restated in _tracer_layout(). tracing_on()
# chooses one for the drawing below it.


def _tracer_layout(hand, tall=False):
    """LetterTracerLayout.h: landscapeFor() and portraitFor()."""
    left, both = hand == "left", hand == "both"
    if tall:
        row, tabs = (4 if left else 38 if both else 72), (4 if left or both else 130)
        w = 52 if both else 51
        return dict(draw=(6, 114, 228, 156), caption=(tabs, 86, 52 if both else 106, 19), bar=(282, 140),
                    tabs=(tabs, 184 if both else tabs + 55, 34, w), row=[(row + 56 * i, 296, 52, 22) for i in range(3)],
                    copy=(116 if left else 60 if both else 4, 34, 120, 76), hand=hand, tall=True)
    if both:
        return dict(draw=(60, 52, 200, 156), caption=(60, 31, 200, 19), bar=(220, 120), tabs=(4, None, 52, 52),
                    row=[(4, 168, 52, 22), (264, 52, 52, 22), (264, 78, 52, 22)], copy=None, hand=hand, tall=False)
    col, canvas = (4, 59) if left else (264, 87)
    return dict(draw=(canvas, 52, 174, 156), caption=(canvas, 31, 174, 19), bar=(220, 120), tabs=(col, None, 44, 52),
                row=[(col, y, 52, 22) for y in (152, 178, 204)], copy=(236 if left else 2, 46, 82, 160), hand=hand, tall=False)


_TL = _tracer_layout("right")


@contextmanager
def tracing_on(hand, tall=False):
    global _TL
    was, _TL = _TL, _tracer_layout(hand, tall)
    try:
        yield
    finally:
        _TL = was


def _tracer_tab(d, box, label, on=False):
    x, y, w, h = box
    d.rounded_rectangle([x, y, x + w, y + h], 4, fill=WARN if on else PANEL, outline=OUTLINE)
    d.text((x + w / 2 - d.textlength(label, font=F1) / 2, y + 7), label, font=F1, fill=PANEL if on else TEXT)


def _tracer_chrome(d, title, tabs, active, copies=False):
    """The buttons and the caption. `copies`: Both, sideways, while somebody
    traces: the buttons have given way."""
    x, x2, y0, w = _TL["tabs"]
    if not copies:
        for i, label in enumerate(tabs):
            two = x2 is not None
            _tracer_tab(d, (x2 if two and i % 2 else x, y0 + (i // 2 if two else i) * 26, w, 22), label, i == active)
        for label, box in zip(("Prev", "Again", "Next"), _TL["row"]):
            _tracer_tab(d, box, label)
        if _TL["hand"] == "both" and not _TL["tall"]:
            _tracer_tab(d, (264, 168, 52, 22), "")
            _hand(d, 282, 180, False, 2, TEXT)
            _hand(d, 298, 180, True, 2, TEXT)
    cx, cy, cw, _ = _TL["caption"]
    d.text((cx + cw / 2 - d.textlength(title, font=F2) / 2, cy + 2), title, font=F2, fill=TEXT)


def _hand(d, cx, cy, right, s, col):
    """LetterTracerCopy.cpp's drawHand()."""
    for x, top, w, h in ((-18, -4, 37, 36), (-18, -34, 8, 42), (-8, -40, 8, 48), (2, -36, 8, 44), (11, -26, 8, 34)):
        x0, y0 = cx + (x if right else -x - w) * s / 10, cy + top * s / 10
        w, h = w * s / 10, h * s / 10
        d.rounded_rectangle([x0, y0, x0 + w, y0 + h], max(1, min(w, h) * 10 / 24), fill=col)
    for i in range(9):
        x, y, r = cx + (1 if right else -1) * (-14 - 2 * i) * s / 10, cy + (20 - 2 * i) * s / 10, 5 * s / 10
        d.ellipse([x - r, y - r, x + r, y + r], fill=col)


def trace_hand(tall=False):
    """The question a player answers once: LetterTracer::drawQuestion()."""
    im, d = blank(PW, PH) if tall else blank()
    w = PW if tall else W
    topbar(d, "Trace", w=w)
    d.text((w / 2, 49 if tall else 53), "Which hand do you use?", font=F2, fill=TEXT, anchor="mm")
    for i, name in enumerate(("Left hand", "Right hand", "Both sides")):
        x, y, cw, ch = (8, 68 + i * 82, 224, 74) if tall else (8 + i * 104, 76, 96, 140)
        d.rounded_rectangle([x, y, x + cw, y + ch], 8, fill=PANEL, outline=OUTLINE)
        cx, cy = (x + 58, y + 40) if tall else (x + cw / 2, y + 62)
        if i < 2:
            _hand(d, cx + (-5 if i == 0 else 5), cy, i == 1, 8 if tall else 10, WARN)
        else:
            _hand(d, cx - 22, cy, False, 6, WARN)
            _hand(d, cx + 22, cy, True, 6, WARN)
        d.text((x + 162, cy - 3) if tall else (cx, y + ch - 18), name, font=F2, fill=TEXT, anchor="mm")
    return im


def _tracer_copy(im, box, paths, ways, active, inked, spacing, words):
    """LetterTracer::drawCopy(): the letter again, where the hand is not."""
    import math as _m
    PAD, INSET = 9, 4
    x, y, w, h = box
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([x, y, x + w, y + h], 6, fill=PANEL, outline=OUTLINE)
    dots = [p for way in ways for p in way]
    x0, x1 = min(p[0] for p in dots), max(p[0] for p in dots)
    y0, y1 = min(p[1] for p in dots), max(p[1] for p in dots)
    high = min(0.8, (h - 2 * PAD) / max(1, y1 - y0))
    wide = (w - 2 * PAD) / max(1, x1 - x0)
    part = words and not (active == len(ways) - 1 and inked >= len(ways[active])) and wide < min(high, 0.7)
    k = min(high, 0.7) if part else min(high, wide)
    # The part of a word that is up is the one the strokes before led to.
    half = (w - 2 * PAD) / (2 * k)
    mid = x0 + half if part else (x0 + x1) / 2

    def run(si, n):
        way = ways[si]
        a = max(0, n - 1)
        return way[a:min(len(way), a + (5 if words else 4))]

    if part:
        for si in range(active + 1):
            for n in range((len(ways[si]) if si < active else inked) + 1):
                r = run(si, n)
                if r and (min(r[0][0], r[-1][0]) < mid - half or max(r[0][0], r[-1][0]) > mid + half):
                    mid = max(x0 + half, min(x1 - half, r[0][0] + half / 3))
    m = lambda p: (w / 2 + (p[0] - mid) * k, h / 2 + (p[1] - (y0 + y1) / 2) * k)
    inner = Image.new("RGB", (w, h), PANEL)
    e = ImageDraw.Draw(inner)
    hands = {"left": [(12, False)], "right": [(12, True)], "both": [(12, False), (28, True)]}[_TL["hand"]]
    if _TL["copy"]:
        for hx, right in hands:
            _hand(e, hx, h - 12, right, 2, MUTED)
    for p in paths:
        e.line([m(q) for q in p], fill=MUTED, width=2)
    for si, way in enumerate(ways):
        done = way if si < active else way[:inked] if si == active else []
        if len(done) > 1:
            e.line([m(q) for q in done], fill=SUCCESS, width=3)
    r = run(active, inked) if inked < len(ways[active]) else []
    if r:
        q = [m(v) for v in r]
        if len(q) > 1:
            e.line(q, fill=WARN, width=3)
            (ax, ay), (bx, by) = q[-2], q[-1]
            L = _m.dist(q[-2], q[-1]) or 1
            ux, uy = (bx - ax) / L, (by - ay) / L
            e.polygon([(bx + ux * 6, by + uy * 6), (bx - ux * 2 - uy * 5, by - uy * 2 + ux * 5),
                       (bx - ux * 2 + uy * 5, by - uy * 2 - ux * 5)], fill=WARN)
        e.ellipse([q[0][0] - 4, q[0][1] - 4, q[0][0] + 4, q[0][1] + 4], fill=WARN)
    im.paste(inner.crop((INSET, INSET, w - INSET, h - INSET)), (x + INSET, y + INSET))


def _box_scale(coord_w, coord_h):
    dx, dy, dw, dh = _TL["draw"]
    return min(dw / coord_w, dh / coord_h)


def _box_map(coord_w, coord_h):
    """LetterTracer's mapping: ONE scale for both axes, box letterboxed.

    Restated here rather than approximated, because getting it wrong is
    invisible on this sheet and obvious on the panel -- which is exactly what
    happened when x scaled by DRAW_W/200 and y by DRAW_H/200.
    """
    dx, dy, dw, dh = _TL["draw"]
    k = _box_scale(coord_w, coord_h)
    ox = dx + int((dw - int(coord_w * k)) / 2)
    oy = dy + int((dh - int(coord_h * k)) / 2)
    return lambda x, y: (ox + x * k, oy + y * k)


def _glyph_table(source):
    """Every glyph in a table, as (label, [stroke, ...]) in raw table units.

    Strokes in the order the glyph LISTS them, which is not always s0, s1:
    print 'a' is its bowl (a_s1) before its stem (a_s0).
    """
    import re as _re
    src = (ROOT / "src" / "games" / source).read_text(encoding="utf-8")
    arrays = {m.group(1): [int(v) for v in m.group(2).replace(" ", "").split(",") if v]
              for m in _re.finditer(r"static const int16_t (\w+)\[\] = \{([^}]*)\}", src)}
    lists = {}
    for m in _re.finditer(r"static const \w+::Stroke (\w+)_strokes\[\] = \{(.*?)\};", src):
        refs = _re.findall(r"\{(\w+),\s*(\d+)\}", m.group(2))
        lists[m.group(1)] = [[(arrays[r][i], arrays[r][i + 1])
                              for i in range(0, len(arrays[r]), 2)] for r, _ in refs]
    return [(label, tag, lists[tag]) for label, tag in
            _re.findall(r"\{'(.)', (\w+)_strokes, \d+\}", src)]


def _glyph_strokes(source, tag, coord_w=200, coord_h=200):
    """Strokes of one glyph from a data table, in canvas pixels."""
    m2p = _box_map(coord_w, coord_h)
    for _, t, strokes in _glyph_table(source):
        if t == tag:
            return [[m2p(x, y) for x, y in s] for s in strokes]
    raise AssertionError("%s not found in %s" % (tag, source))


def _trace_words():
    """TraceGame.cpp's printed word list, read from the source."""
    import re as _re
    src = (ROOT / "src" / "games" / "TraceGame.cpp").read_text(encoding="utf-8")
    block = _re.search(r"TRACE_WORDS\[\] = \{(.*?)\};", src, _re.S).group(1)
    return _re.findall(r'"([a-z]+)"', block)


def _spell(word):
    """A printed word laid out as LetterTracerWords.cpp lays it out.

    Returns strokes in canvas pixels. The scale is the one the WHOLE set is
    drawn at, from its widest word, capped at a lone letter's scale.
    """
    MIN_W, GAP, MARGIN = 36, 26, 10
    dw, dh = 200, 156                      # WORD_FRAME_W, WORD_FRAME_H
    m2p = _box_map(dw, dh)
    lower = {label: strokes for label, _, strokes in _glyph_table("TraceGlyphData.cpp")[26:52]}

    def extent(strokes):
        xs = [x for s in strokes for x, _ in s]
        ys = [y for s in strokes for _, y in s]
        return min(xs), max(xs), min(ys), max(ys)

    def width(w):
        return sum(max(MIN_W, extent(lower[c])[1] - extent(lower[c])[0]) for c in w) \
            + GAP * (len(w) - 1)

    top = min(extent(s)[2] for s in lower.values())
    bottom = max(extent(s)[3] for s in lower.values())
    widest = max(width(w) for w in _trace_words())
    scale = min(dw / 200, dh / 200, (dw - 2 * MARGIN) / widest, dh / (bottom - top))
    word_top = int((dh - (bottom - top) * scale) / 2 - top * scale)
    left = (dw - width(word) * scale) / 2
    out, pen = [], 0
    for c in word:
        x0, x1, _, _ = extent(lower[c])
        pad = (max(MIN_W, x1 - x0) - (x1 - x0)) // 2
        for s in lower[c]:
            out.append([m2p(int(left + (pen + pad + x - x0) * scale + 0.5),
                            int(word_top + y * scale + 0.5)) for x, y in s])
        pen += max(MIN_W, x1 - x0) + GAP
    return out


def _resample(pts, step):
    import math as _m
    out, carry = [pts[0]], 0.0
    for a, b in zip(pts, pts[1:]):
        seg = _m.dist(a, b)
        if seg <= 0:
            continue
        pos = step - carry
        while pos <= seg:
            t = pos / seg
            out.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
            pos += step
        carry = seg - (pos - step)
    if _m.dist(out[-1], pts[-1]) > 0.5:
        out.append(pts[-1])
    return out


def _plan_arrows(paths, ways, turns):
    """Where LetterTracerArrows.cpp puts every arrow for one glyph.

    `paths` are the raw strokes in pixels, `ways` the resampled dots the
    clearance is measured against. Same constants, same candidate order, same
    preference: outside, least slide, nearer stand-off, first clear wins.
    """
    import math as _m
    LEN, HEAD, HALF = 16, 5, 4
    OFFS, BACK, OUT = (9, 12, 15), 3, 7
    CLEAR, RING, LABEL_R, REACH = 5, 6, 4, 10.0
    SLIDES = (0, 6, 12, 18, 24, 30)
    dx, dy, dw, dh = _TL["draw"]
    bx0, bx1, by0, by1 = dx - 2, dx + dw + 2, dy + 3, _TL["bar"][0] - 7

    def seg2(p, a, b):
        abx, aby = b[0] - a[0], b[1] - a[1]
        l2 = abx * abx + aby * aby
        t = 0 if l2 == 0 else max(0, min(1, ((p[0] - a[0]) * abx + (p[1] - a[1]) * aby) / l2))
        ex, ey = p[0] - a[0] - abx * t, p[1] - a[1] - aby * t
        return ex * ex + ey * ey

    segs = [(w[i], w[i + 1] if i + 1 < len(w) else w[i]) for w in ways for i in range(len(w))]
    rings = [w[0] for w in ways]
    allp = [p for w in ways for p in w]
    cx = (min(p[0] for p in allp) + max(p[0] for p in allp)) / 2
    cy = (min(p[1] for p in allp) + max(p[1] for p in allp)) / 2
    placed = []

    def point_at(s, dist):
        walked = 0.0
        for a, b in zip(s, s[1:]):
            L = _m.dist(a, b)
            if L > 0 and walked + L >= dist:
                t = (dist - walked) / L
                return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t), True
            walked += L
        return s[-1], False

    def measure(c):
        tail, tip, ux, uy, nx, ny, label = c
        shaft = [(tail[0] + ux * t, tail[1] + uy * t) for t in range(0, LEN, 3)]
        hx, hy = tip[0] - ux * HEAD, tip[1] - uy * HEAD
        shaft += [tip, (hx + nx * HALF, hy + ny * HALF), (hx - nx * HALF, hy - ny * HALF)]
        pts = [(q, 0) for q in shaft] + ([(label, LABEL_R)] if label else [])
        if any(not (bx0 <= q[0] <= bx1 and by0 <= q[1] <= by1) for q in shaft):
            return -1e9
        if label and not (bx0 <= label[0] - 3 and label[0] + 3 <= bx1 and
                          by0 <= label[1] - 4 and label[1] + 4 <= by1):
            return -1e9
        worst = 1e9
        for q, pad in pts:
            for r in rings:
                worst = min(worst, _m.dist(q, r) - RING - 1 - pad)
            for o in placed:
                worst = min(worst, _m.sqrt(seg2(q, o["tail"], o["tip"])) - HALF - 2 - pad)
                if o["label"]:
                    worst = min(worst, _m.dist(q, o["label"]) - LABEL_R - 2 - pad)
            worst = min(worst, _m.sqrt(min(seg2(q, a, b) for a, b in segs)) - pad)
        return worst

    def place(si, arc, numbered):
        s = paths[si]
        cands = []
        for slide in SLIDES:
            p, _ = point_at(s, arc + slide)
            q, reached = point_at(s, arc + slide + REACH)
            if slide and not reached:
                break
            L = _m.dist(p, q)
            if L < 0.5:
                continue
            ux, uy = (q[0] - p[0]) / L, (q[1] - p[1]) / L
            for off in OFFS:
                for side in (1, -1):
                    nx, ny = -uy * side, ux * side
                    tail = (p[0] + ux * 2 + nx * off, p[1] + uy * 2 + ny * off)
                    tip = (tail[0] + ux * LEN, tail[1] + uy * LEN)
                    label = ((tail[0] - ux * BACK + nx * OUT, tail[1] - uy * BACK + ny * OUT)
                             if numbered else None)
                    mid = ((tail[0] + tip[0]) / 2, (tail[1] + tip[1]) / 2)
                    outside = _m.dist(mid, (cx, cy)) > _m.dist(p, (cx, cy))
                    cands.append((outside, (tail, tip, ux, uy, nx, ny, label)))
        chosen = None
        for want in (True, False):
            for outside, c in cands:
                if outside == want and measure(c) >= CLEAR:
                    chosen = c
                    break
            if chosen:
                break
        if chosen is None and cands:
            score, c = max((measure(c), c) for _, c in cands)
            chosen = c if score >= 2 else None
        if chosen:
            placed.append(dict(stroke=si, tail=chosen[0], tip=chosen[1],
                               label=chosen[6], numbered=numbered))

    for si, s in enumerate(paths):
        total = sum(_m.dist(a, b) for a, b in zip(s, s[1:]))
        if len(s) < 2 or total < 12:
            continue
        place(si, 0.0, True)
        if not turns:
            continue
        arc = 0.0
        for i in range(1, len(s) - 1):
            a = (s[i][0] - s[i - 1][0], s[i][1] - s[i - 1][1])
            b = (s[i + 1][0] - s[i][0], s[i + 1][1] - s[i][1])
            la, lb = _m.hypot(*a), _m.hypot(*b)
            arc += la
            if la < 0.5 or lb < 0.5:
                continue
            if (a[0] * b[0] + a[1] * b[1]) / (la * lb) < -0.2:
                place(si, arc, False)
    return placed


def _draw_arrow(d, a, col):
    """One arrow: shaft, head, and the stroke number for a numbered one."""
    import math as _m
    if True:
        (tx, ty), (px, py) = a["tail"], a["tip"]
        L = _m.dist((tx, ty), (px, py))
        ux, uy = (px - tx) / L, (py - ty) / L
        hx, hy = px - ux * 5, py - uy * 5
        d.line([(tx, ty), (hx, hy)], fill=col, width=2)
        d.polygon([(px, py), (hx - uy * 4, hy + ux * 4), (hx + uy * 4, hy - ux * 4)],
                  fill=col)
        if a["numbered"]:
            n = str(a["stroke"] + 1)
            lx, ly = a["label"]
            d.text((lx - d.textlength(n, font=F1) / 2, ly - 5), n, font=F1, fill=col)


def _draw_arrows(d, arrows):
    """LetterTracer::drawArrows(): the plan for the letter, all of it muted."""
    for a in arrows:
        _draw_arrow(d, a, MUTED)


def _guide(d, ways, active, inked):
    """The one arrow that moves: LetterTracer::updateGuide(), restated.

    Beside the dot being aimed at, pointing where the stroke goes next, on
    whichever side of the line is clearer -- and not drawn at all when neither
    side is, because an arrow over the dots is what this replaced.
    """
    import math as _m
    OFF, LEN, HEAD, HALF, CLEAR = 8, 16, 5, 4, 3
    way = ways[active]
    if inked + 1 >= len(way):
        return
    p, q = way[inked], way[inked + 1]
    L = _m.dist(p, q)
    if L < 0.5:
        return
    ux, uy = (q[0] - p[0]) / L, (q[1] - p[1]) / L

    def seg2(pt, a, b):
        abx, aby = b[0] - a[0], b[1] - a[1]
        l2 = abx * abx + aby * aby
        t = 0 if l2 == 0 else max(0, min(1, ((pt[0] - a[0]) * abx + (pt[1] - a[1]) * aby) / l2))
        ex, ey = pt[0] - a[0] - abx * t, pt[1] - a[1] - aby * t
        return ex * ex + ey * ey

    segs = [(w[i], w[i + 1] if i + 1 < len(w) else w[i]) for w in ways for i in range(len(w))]
    dx, dy, dw, _ = _TL["draw"]
    best, chosen = -1e9, None
    for side in (1, -1):
        nx, ny = -uy * side, ux * side
        tail = (p[0] + nx * OFF, p[1] + ny * OFF)
        tip = (tail[0] + ux * LEN, tail[1] + uy * LEN)
        worst = 1e9
        for t in range(0, LEN + 1, 4):
            pt = (tail[0] + ux * t, tail[1] + uy * t)
            if not (dx - 2 <= pt[0] <= dx + dw + 2 and dy + 3 <= pt[1] <= _TL["bar"][0] - 7):
                worst = -1e9
                break
            worst = min(worst, _m.sqrt(min(seg2(pt, a, b) for a, b in segs)))
        if worst > best:
            best, chosen = worst, dict(tail=tail, tip=tip, numbered=False, stroke=active)
    if chosen and best >= CLEAR:
        _draw_arrow(d, chosen, WARN)


def _tracer_canvas(im, paths, spacing, fraction, turns, active=0, dot=2, words=False, copies=False,
                   ball=None, done=None):
    """The ghost, the traced part, the dots, the arrows, the start ring, the
    progress bar and the copy of the letter.

    Strokes before `active` are finished, `fraction` of the active one is
    traced, and the rest are waiting. `ball`: where the ball that shows the
    way is, before anybody has traced. `done`: the words of the badge on a
    finished letter. `copies` as in _tracer_chrome().
    """
    d = ImageDraw.Draw(im)
    ways = [_resample(pts, spacing) for pts in paths]
    r = dot
    if done:
        active, fraction = len(ways) - 1, 1.0
    aimed = 0 if ball else len(ways[active]) if done else max(1, int(len(ways[active]) * fraction))
    for pts in paths:
        d.line(pts, fill=OUTLINE, width=1)
    arrows = _plan_arrows(paths, ways, turns)
    inked_total = 0
    for si, way in enumerate(ways):
        inked = len(way) if si < active else aimed if si == active else 0
        inked_total += inked
        for i in range(1, inked):
            d.line([way[i - 1], way[i]], fill=SUCCESS, width=2)
        for i, (x, y) in enumerate(way):
            if i < inked:
                d.ellipse([x - r, y - r, x + r, y + r], fill=SUCCESS)
            elif si == active and i == inked:
                d.ellipse([x - 3, y - 3, x + 3, y + 3], fill=WARN)
            else:
                d.ellipse([x - r, y - r, x + r, y + r], fill=MUTED)
    _draw_arrows(d, arrows)
    if not done:
        _guide(d, ways, active, aimed)
        hx, hy = ways[active][0]
        d.ellipse([hx - 6, hy - 6, hx + 6, hy + 6], outline=WARN, width=2)
    if ball:
        x, y = ball
        d.ellipse([x - 6, y - 6, x + 6, y + 6], fill=WARN)
        d.ellipse([x - 3, y - 3, x + 3, y + 3], fill=TEXT)
    dx, dy, dw, dh = _TL["draw"]
    barY, barW = _TL["bar"]
    barX = dx + (dw - barW) // 2
    d.rounded_rectangle([barX, barY, barX + barW, barY + 10], 4, fill=PANEL, outline=OUTLINE)
    fill = int(barW * inked_total / max(1, sum(len(w) for w in ways)))
    if fill > 0:
        d.rounded_rectangle([barX, barY, barX + fill, barY + 10], 4, fill=SUCCESS)
    if done:
        x, y = dx + (dw - 156) // 2, dy + dh + 5
        d.rounded_rectangle([x, y, x + 156, y + 21], 6, fill=SUCCESS, outline=OUTLINE)
        d.text((x + 78, y + 10), done, font=F2, fill=ink_for(SUCCESS), anchor="mm")
    boxes = [_TL["copy"]] if _TL["copy"] else [(4, 52, 52, 138), (264, 52, 52, 138)] if copies else []
    for box in boxes:
        _tracer_copy(im, box, paths, ways, active, aimed, spacing, words)


TRACE_TABS = ["ABC", "abc", "123", "Words"]


def trace(fraction=0.45, active=1, tall=False, hand="right", copies=False, **more):
    """An A, its second line on the way down."""
    with tracing_on(hand, tall):
        im, d = blank(PW, PH) if tall else blank()
        topbar(d, "Trace", w=PW if tall else W)
        _tracer_chrome(d, "A", TRACE_TABS, 0, copies)
        _tracer_canvas(im, _glyph_strokes("TraceGlyphData.cpp", "A"), 20 * _box_scale(200, 200), fraction, True,
                       active=active, copies=copies, **more)
    return im


def trace_both():
    return trace(hand="both", copies=True)


def trace_tall():
    return trace(tall=True)


def trace_hand_tall():
    return trace_hand(True)


def trace_lower():
    """A left hand's: the buttons on the left, the copy on the right."""
    with tracing_on("left"):
        im, d = blank(); topbar(d, "Trace")
        _tracer_chrome(d, "g", TRACE_TABS, 1)
        _tracer_canvas(im, _glyph_strokes("TraceGlyphData.cpp", "g"), 20 * _box_scale(200, 200), 0.8, True)
    return im


def trace_words(tall=False):
    """Trace's Words tab: 'cat' spelled out of the abc letters, c done."""
    with tracing_on("right", tall):
        im, d = blank(PW, PH) if tall else blank()
        topbar(d, "Trace", w=PW if tall else W)
        _tracer_chrome(d, "cat", TRACE_TABS, 3)
        _tracer_canvas(im, _spell("cat"), 14 * _box_scale(200, 156), 0.5, False, active=1, words=True)
    return im


def _cursive_box():
    import re as _re
    hdr = (ROOT / "src" / "games" / "CursiveGlyphData.h").read_text(encoding="utf-8")
    return tuple(int(_re.search(r"CURSIVE_COORD_%s = (\d+)" % c, hdr).group(1)) for c in "WH")


def cursive(fraction=0.45, **more):
    """Cursive: the word 'dog' part traced, with the target behind it.

    A word rather than a letter, because Trace already contributes letter
    stills and joining up is what this game adds. The strokes come from the
    real table in src/games/CursiveGlyphData.cpp, so the picture cannot drift
    from the letterforms the device draws.
    """
    im, d = blank(); topbar(d, "Cursive")
    _tracer_chrome(d, "dog", ["ABC", "abc", "Words"], 2)
    box = _cursive_box()
    _tracer_canvas(im, _glyph_strokes("CursiveGlyphData.cpp", "W_DOG", *box),
                   14 * _box_scale(*box), fraction, False, dot=1, words=True, **more)
    return im


def _likho_strokes(tag):
    """One glyph's strokes from LikhoGlyphData.cpp, in the table's own units."""
    import re as _re
    src = (ROOT / "src" / "games" / "LikhoGlyphData.cpp").read_text(encoding="utf-8")
    names = _re.search(r"Stroke %s\[\] = \{(.*?)\};" % tag, src).group(1)
    out = []
    for name in _re.findall(r"\{(\w+), \d+\}", names):
        v = [int(n) for n in _re.search(r"int16_t %s\[\] = \{([^}]*)\}" % name, src).group(1).split(",")]
        out.append(list(zip(v[::2], v[1::2])))
    return out


def _likho_ways(tag):
    """The same strokes in canvas pixels, and how far apart their dots are."""
    import re as _re
    hdr = (ROOT / "src" / "games" / "LikhoGlyphData.h").read_text(encoding="utf-8")
    n = lambda what: int(_re.search(r"%s = (\d+)" % what, hdr).group(1))
    box = n("LIKHO_COORD_W"), n("LIKHO_COORD_H")
    m2p = _box_map(*box)
    return [[m2p(x, y) for x, y in s] for s in _likho_strokes(tag)], n("LIKHO_SPACING") * _box_scale(*box)


def likho(fraction=0.45, active=0, tag="C1", caption="ka", tab=0, **more):
    """Likho: ka, the first letter of Hindi, on its way. The tabs are pictures,
    LetterTracer::drawTabPicture()."""
    im, d = blank(); topbar(d, "Likho")
    _tracer_chrome(d, caption, [""] * 4, tab)
    x, _, y0, w = _TL["tabs"]
    for i, name in enumerate(("VOWEL", "MATRA", "ROW", "WORD")):
        cx, cy = x + w / 2, y0 + i * 26 + 11
        for s in _likho_strokes("TAB_" + name):
            d.line([(cx + px / 10, cy + py / 10) for px, py in s], fill=PANEL if i == tab else TEXT, width=1)
    paths, spacing = _likho_ways(tag)
    # The device also tries a number with no arrow where none fits; a letter
    # that needs one cannot be shown here, because this does not place it.
    if len(_plan_arrows(paths, [_resample(p, spacing) for p in paths], False)) != len(paths):
        raise AssertionError("%s has a stroke this mock-up cannot number" % tag)
    _tracer_canvas(im, paths, spacing, fraction, False, active=active, **more)
    return im


def _likho_box(d, x, y, w, h, label, fill, line, ink, f=None):
    f = f or F2
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 4, fill=fill, outline=line)
    if label:
        d.text((x + w / 2, y + h / 2), label, font=f, fill=ink, anchor="mm")


def _likho_screen(boxes, tags, heading, tint, under=0):
    """One of the barakhadi's own two screens, LikhoRowScreens.cpp: glyphs at one
    scale, each in the middle of its box."""
    im, d = blank(); topbar(d, "Likho")
    x, _, y0, w = _TL["tabs"]
    for i, name in enumerate(("VOWEL", "MATRA", "ROW", "WORD")):
        _likho_box(d, x, y0 + i * 26, w, 22, "", WARN if i == 2 else PANEL, OUTLINE, TEXT)
        for s in _likho_strokes("TAB_" + name):
            d.line([(x + w / 2 + px / 10, y0 + i * 26 + 11 + py / 10) for px, py in s],
                   fill=PANEL if i == 2 else TEXT, width=1)
    d.text((131, 40), heading, font=F2, fill=TEXT, anchor="mm")
    glyphs = [_likho_strokes(t) for t in tags]
    ends = lambda g, a: [p[a] for s in g for p in s]
    wide = max(max(ends(g, 0)) - min(ends(g, 0)) for g in glyphs)
    top, foot = min(min(ends(g, 1)) for g in glyphs), max(max(ends(g, 1)) for g in glyphs)
    for (bx, by, bw, bh), g, (fill, line, ink) in zip(boxes, glyphs, tint):
        _likho_box(d, bx, by, bw, bh, "", fill, line, ink)
        bh -= under
        k = min((bw - 10) / wide, (bh - 10) / (foot - top))
        mid = (min(ends(g, 0)) + max(ends(g, 0))) / 2
        for s in g:
            at = [(bx + bw / 2 + (px - mid) * k, by + bh / 2 + (py - (top + foot) / 2) * k) for px, py in s]
            if len(at) == 1:
                d.ellipse([at[0][0] - 1, at[0][1] - 1, at[0][0] + 1, at[0][1] + 1], fill=ink)
            else:
                d.line(at, fill=ink, width=2, joint="curve")
    return im, d


def _likho_rows():
    """(first sign, how many, the letter) of each row, from LIKHO_ROWS."""
    import re as _re
    src = (ROOT / "src" / "games" / "LikhoGlyphData.cpp").read_text(encoding="utf-8")
    body = _re.search(r"LIKHO_ROWS\[\w*\] = \{(.*?)\};", src, _re.S).group(1)
    return [tuple(map(int, m)) for m in _re.findall(r"\{(\d+), (\d+), (\d+)\}", body)]


def likho_letters():
    """Likho: the letters of the barakhadi, two rows written, the third next."""
    rows = _likho_rows()
    boxes = [(4 + i % 8 * 32, 52 + i // 8 * 37, 30, 35) for i in range(len(rows))]
    tint = [(PANEL, SUCCESS, TEXT) if i < 2 else (WARN, OUTLINE, PANEL) if i == 2 else (PANEL, OUTLINE, TEXT)
            for i in range(len(rows))]
    im, d = _likho_screen(boxes, ["C%d" % (r[2] + 1) for r in rows], "Pick a letter", tint, 5)
    for x, y, w, h in boxes[:2]:
        d.rectangle([x + 6, y + h - 7, x + w - 7, y + h - 6], fill=SUCCESS)
    return im


def likho_row():
    """Likho: ka with every matra, the row just written."""
    first, count, _ = _likho_rows()[0]
    boxes = [(4 + i % 5 * 51, 52 + i // 5 * 47, 49, 45) for i in range(count)]
    im, d = _likho_screen(boxes, ["R%d" % (first + i + 1) for i in range(count)], "The whole row!",
                          [(PANEL, OUTLINE, SUCCESS)] * count)
    _likho_box(d, 4, 196, 254, 38, "", SUCCESS, OUTLINE, PANEL)
    d.text((112, 215), "Next letter", font=F2, fill=PANEL, anchor="mm")
    g = _likho_strokes("C%d" % (_likho_rows()[1][2] + 1))
    xs, ys = [p[0] for s in g for p in s], [p[1] for s in g for p in s]
    k = 28 / max(max(xs) - min(xs), max(ys) - min(ys))
    for s in g:
        d.line([(176 + (px - (min(xs) + max(xs)) / 2) * k, 215 + (py - (min(ys) + max(ys)) / 2) * k) for px, py in s],
               fill=PANEL, width=2, joint="curve")
    x = _TL["tabs"][0]
    _likho_box(d, x, 168, 52, 22, "Letters", PANEL, OUTLINE, TEXT, F1)
    _likho_box(d, x, 194, 52, 22, "Again", PANEL, OUTLINE, TEXT, F1)
    return im


SKIN, SKIN_D, NAIL = (255, 182, 176), (156, 154, 152), (255, 220, 208)
FLEN = [34, 46, 52, 46, 36]


def hand(d, x0, raised, mirror):
    d.rounded_rectangle([x0 - 4, 146, x0 + 4 * 26 + 22 + 4, 182], 8, fill=SKIN, outline=OUTLINE)
    for i in range(5):
        up = raised[i]
        top = 152 - (FLEN[(4 - i) if mirror else i] if up else 12)
        x = x0 + i * 26
        d.rounded_rectangle([x, top, x + 22, 156], 9, fill=SKIN if up else SKIN_D, outline=OUTLINE)
        if up:
            d.rounded_rectangle([x + 5, top + 5, x + 17, top + 13], 3, fill=NAIL)
    d.text((x0 + 2 * 26 + 11 - 12, 163), "Left" if not mirror else "Right", font=F2, fill=(150, 90, 88))


def _fingers_header(d, level, tally, goal):
    """FingerCountGame's header row: the level muted on the left, the tally
    on the right, then the prompt (font 4, centred on 62) and the hint
    (font 2, centred on 87)."""
    d.text((8, 32), "Level %d" % level, font=F2, fill=MUTED)
    level_dots(d, 8 + d.textlength("Level %d" % level, font=F2) + 7, 41, goal)
    d.text((W - 8 - d.textlength(tally, font=F2), 32), tally, font=F2, fill=TEXT)


def fingers_count(answered=True):
    """Level 3, any fingers: five up, scattered, answered right."""
    im, d = blank(); topbar(d, "Finger Counting")
    _fingers_header(d, 3, "5/6" if answered else "4/5", 4 if answered else 3)
    q = "How many fingers?"
    d.text((W / 2 - d.textlength(q, font=F4) / 2, 53), q, font=F4, fill=TEXT)
    h = "Yes! 5 - tap for next" if answered else "Count them, then tap the number"
    d.text((W / 2 - d.textlength(h, font=F2) / 2, 80), h, font=F2,
           fill=SUCCESS if answered else MUTED)
    hand(d, 22, [True, True, False, True, False], False)
    hand(d, 172, [False, True, True, False, False], True)
    for i, v in enumerate([4, 6, 5, 7]):
        button(d, (12 + i * 76, 196, 68, 34), str(v),
               SUCCESS if v == 5 else PANEL, ink_for(SUCCESS) if v == 5 else TEXT, F4)
    return im


def fingers_show(left=(True, True, True, False, False),
                 right=(False, False, True, False, False), done=False):
    """Level 2, a hand and more: "Show me 7", the count said as it goes,
    and Done to answer."""
    im, d = blank(); topbar(d, "Finger Counting")
    up = sum(left) + sum(right)
    _fingers_header(d, 2, "6/7" if done else "5/6", 3 if done else 2)
    q = "Show me 7 fingers"
    d.text((W / 2 - d.textlength(q, font=F4) / 2, 53), q, font=F4, fill=TEXT)
    h = "Yes! 7 - tap for next" if done else "Up: %d, then tap Done" % up
    d.text((W / 2 - d.textlength(h, font=F2) / 2, 80), h, font=F2,
           fill=SUCCESS if done or up == 7 else MUTED)
    hand(d, 22, list(left), False)
    hand(d, 172, list(right), True)
    button(d, (88, 196, 144, 34), "Done", SUCCESS if done else PANEL,
           ink_for(SUCCESS) if done else TEXT, F4)
    return im


def cinnamon(lit=(False, True, False, False), status="Watch", score=4):
    """Cinnamon Says -- and it honours the theme now.

    It used to force Ui::Theme::Light for the whole of each render half, so
    this mock hard-coded a white ground and a black ring to match. Both are
    palette colours again: the ring is Ui::text(), the unlit outline is
    Ui::outline(), and the four pad hues stay fixed because they are the
    game rather than decoration.
    """
    im, d = blank()
    topbar(d, "Cinnamon Says")
    d.text((10, 34), "Score %d" % score, font=F2, fill=TEXT)
    level_dots(d, 10 + d.textlength("Score %d" % score, font=F2) + 12, 42, 2 if status == "Correct!" else 1)
    d.text((W - 10 - d.textlength("Best 9", font=F2), 34), "Best 9", font=F2, fill=TEXT)
    d.text((W / 2 - d.textlength(status, font=F2) / 2, 52), status, font=F2, fill=TEXT)
    cols_lit = [(248, 0, 0), (0, 130, 255), (0, 230, 60), (255, 240, 0)]
    cols_dim = [(96, 0, 0), (0, 0, 70), (0, 70, 0), (128, 110, 0)]
    for i in range(4):
        x, y = 30 + (i % 2) * 150, 74 + (i // 2) * 66
        d.rounded_rectangle([x + 2, y + 3, x + 114, y + 57], 8, fill=SURFACE)
        d.rounded_rectangle([x, y, x + 112, y + 54], 8,
                            fill=cols_lit[i] if lit[i] else cols_dim[i])
        if lit[i]:
            d.rounded_rectangle([x - 3, y - 3, x + 115, y + 57], 11, outline=TEXT, width=2)
        else:
            d.rounded_rectangle([x, y, x + 112, y + 54], 8, outline=OUTLINE)
    return im


def page_label(per_page):
    """"1/N" for a launcher mock-up showing the first page.

    N is derived as the launcher derives it: the games, then empty slots to
    the end of the games' last page, then the system apps on pages of their
    own (LauncherApp::slotCount()).
    """
    games, systems = launcher_order()
    slots = -(-len(games) // per_page) * per_page + len(systems)
    return "1/%d" % (-(-slots // per_page))


# --- launcher tile artwork -------------------------------------------------
#
# Ported from src/ui/LauncherIcons.cpp, which is the authority. Until this
# existed every launcher mock-up drew a plain blue circle in each tile, so all
# three pictures of the product -- the README gallery, the installer page and
# the theme sheets -- showed a launcher that does not exist. The device draws
# cards, coins, a tricolour, a sudoku grid. A mock-up that lies is worse than a
# missing one, and this one was on the front page.
#
# The palette, the stroke weights and the 36px box are the C++ file's, not new
# choices here. Ui::rgb() values, copied rather than re-derived:
ICON_SNOW  = (247, 250, 253)   # the silhouette; every icon's main mass
ICON_INK   = (26, 34, 48)      # detail drawn on top of snow
ICON_STEEL = (158, 172, 188)   # the second, quieter solid
ICON_AMBER = (255, 196, 64)
ICON_CORAL = (255, 110, 100)
ICON_SKY   = (96, 190, 255)
ICON_RADIUS = 4                # every rounded corner in the icon set


def _ih(d, x, y, w, c):
    """A horizontal stroke. Two pixels, never one -- rule 4 in the C++ file: a
    single-pixel line breaks up on this panel and reads as an artefact."""
    d.rectangle([x, y, x + w - 1, y + 1], fill=c)


def _iv(d, x, y, h, c):
    d.rectangle([x, y, x + 1, y + h - 1], fill=c)


def _idiag(d, x0, y0, x1, y1, c):
    """A diagonal with body, drawn as a bundle of offset lines."""
    for t in (-1, 0, 1):
        d.line([(x0, y0 + t), (x1, y1 + t)], fill=c)
        d.line([(x0 + t, y0), (x1 + t, y1)], fill=c)


def _iplate(d, cx, cy, w, h, c):
    """The workhorse silhouette: a rounded slab centred on (cx, cy)."""
    d.rounded_rectangle([cx - w // 2, cy - h // 2, cx - w // 2 + w - 1,
                         cy - h // 2 + h - 1], ICON_RADIUS, fill=c)


def _irr(d, x, y, w, h, rad, c):
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], rad, fill=c)


def _idisc(d, cx, cy, r, c):
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=c)


def _iring(d, cx, cy, r, c):
    """A two-pixel ring, so circles match the stroke weight of everything else."""
    for rr in (r, r - 1):
        d.ellipse([cx - rr, cy - rr, cx + rr, cy + rr], outline=c)


ICON_STAR = ((0, -100), (22, -31), (95, -31), (36, 12), (59, 81),
             (0, 38), (-59, 81), (-36, 12), (-95, -31), (-22, -31))


def _istar(d, cx, cy, r, c):
    """fillStar(): STAR_XY scaled, truncating as the C++ does."""
    d.polygon([(cx + int(x * r / 100), cy + int(y * r / 100)) for x, y in ICON_STAR], fill=c)


def _idie(d, x, y, size, face, body):
    """dieFace(): a die on the usual 3x3 grid, bit 8 = top-left."""
    _irr(d, x, y, size, size, ICON_RADIUS, body)
    step = size // 4
    for cell in range(9):
        if face & (1 << (8 - cell)):
            _idisc(d, x + step + (cell % 3) * step, y + step + (cell // 3) * step, 2, ICON_INK)


def launcher_icon(d, icon, cx, cy, fill):
    """Draw one launcher icon centred on (cx, cy), as the device draws it."""
    if icon == "Memory":
        # One card face-down, one turned over.
        _irr(d, cx - 17, cy - 13, 16, 26, ICON_RADIUS, ICON_STEEL)
        _idiag(d, cx - 14, cy - 7, cx - 5, cy + 6, ICON_SNOW)
        _irr(d, cx + 1, cy - 15, 16, 26, ICON_RADIUS, ICON_SNOW)
        _idisc(d, cx + 9, cy - 2, 5, ICON_CORAL)
    elif icon == "Money":
        # Gold behind silver, milled rims, no denominations.
        _idisc(d, cx - 7, cy - 6, 11, ICON_AMBER)
        _iring(d, cx - 7, cy - 6, 7, shade(ICON_AMBER, 65))
        _idisc(d, cx + 6, cy + 6, 11, ICON_SNOW)
        _iring(d, cx + 6, cy + 6, 7, ICON_STEEL)
    elif icon == "Flag":
        # A tricolour, so it cannot be taken for the star field State Flags uses.
        _iv(d, cx - 15, cy - 16, 33, ICON_STEEL)            # flagPole()
        d.rectangle([cx - 13, cy - 15, cx - 5, cy + 3], fill=ICON_SKY)
        d.rectangle([cx - 4, cy - 15, cx + 4, cy + 3], fill=ICON_SNOW)
        d.rectangle([cx + 5, cy - 15, cx + 13, cy + 3], fill=ICON_CORAL)
    elif icon == "Microku":
        # One empty square left to solve.
        _iplate(d, cx, cy, 34, 34, ICON_SNOW)
        for i, (ox, oy) in enumerate(((-8, -8), (8, -8), (-8, 8), (8, 8))):
            if i == 2:
                continue
            _irr(d, cx + ox - 6, cy + oy - 6, 13, 13, 2,
                 ICON_AMBER if i == 1 else ICON_INK)
        _iv(d, cx - 1, cy - 15, 30, ICON_STEEL)
        _ih(d, cx - 15, cy - 1, 30, ICON_STEEL)
    elif icon == "NumberLine":
        _ih(d, cx - 17, cy + 6, 34, ICON_SNOW)
        for t in range(5):
            _iv(d, cx - 16 + t * 8, cy + 1, 6, ICON_SNOW)
        d.polygon([(cx + 8, cy + 2), (cx + 2, cy - 8), (cx + 14, cy - 8)],
                  fill=ICON_AMBER)
    elif icon == "GreWords":
        _irr(d, cx - 10, cy - 9, 26, 24, ICON_RADIUS, ICON_STEEL)
        _irr(d, cx - 16, cy - 15, 26, 24, ICON_RADIUS, ICON_SNOW)
        d.text((cx - 3, cy - 3), "Aa", font=F2, fill=ICON_INK, anchor="mm")
    elif icon == "Trace":
        # The letter, plus the guide dots the game makes a player follow.
        d.text((cx - 6, cy - 1), "A", font=F4, fill=ICON_SNOW, anchor="mm")
        for dy in range(0, 16, 5):
            _idisc(d, cx + 12, cy - 13 + dy, 2, ICON_AMBER)
    elif icon == "Counting":
        # A countable group, three over two, rather than a scatter.
        for i in range(3):
            _idisc(d, cx - 12 + i * 12, cy - 8, 5, ICON_SNOW)
        for i in range(2):
            _idisc(d, cx - 6 + i * 12, cy + 6, 5,
                   ICON_AMBER if i == 1 else ICON_SNOW)
    elif icon == "Mosaic":
        # Four tiles in four hues on a round snow plate (colour exemption).
        _idisc(d, cx, cy, 17, ICON_SNOW)
        for k, c in enumerate((ICON_SKY, ICON_AMBER, ICON_CORAL, (88, 220, 158))):
            x = cx + 1 if k % 2 else cx - 11
            y = cy + 1 if k // 2 else cy - 11
            _irr(d, x, y, 10, 10, 2, c)
    elif icon == "Crossword":
        # One word across, two down through it, the shared square in amber.
        for r, c in ((1, 0), (1, 1), (1, 2), (1, 3), (0, 2), (2, 2), (3, 2), (2, 0), (3, 0)):
            _irr(d, cx - 17 + c * 9, cy - 17 + r * 9, 7, 7, 2,
                 ICON_AMBER if (r, c) == (1, 2) else ICON_SNOW)
    elif icon == "TicTacToe":
        # A grid that has been played in. An empty lattice was Whack.
        _iplate(d, cx, cy, 34, 34, ICON_SNOW)
        _iv(d, cx - 6, cy - 15, 30, ICON_INK)
        _iv(d, cx + 5, cy - 15, 30, ICON_INK)
        _ih(d, cx - 15, cy - 6, 30, ICON_INK)
        _ih(d, cx - 15, cy + 5, 30, ICON_INK)
        _idiag(d, cx - 13, cy - 13, cx - 9, cy - 9, ICON_CORAL)
        _idiag(d, cx - 9, cy - 13, cx - 13, cy - 9, ICON_CORAL)
        _iring(d, cx, cy, 4, ICON_INK)
    elif icon == "Backgammon":
        # Two points of the board, one each way, and a checker on one.
        d.polygon([(cx - 16, cy - 18), (cx - 2, cy - 18), (cx - 9, cy + 10)], fill=ICON_SNOW)
        d.polygon([(cx + 2, cy + 18), (cx + 16, cy + 18), (cx + 9, cy - 10)], fill=ICON_SNOW)
        d.ellipse([cx + 4, cy + 6, cx + 14, cy + 16], fill=ICON_AMBER, outline=ICON_INK)
    elif icon == "Sequence":
        # Calendar: a page with a coral band, two rings and today in amber.
        _iplate(d, cx, cy + 1, 34, 30, ICON_SNOW)
        d.rectangle([cx - 17, cy - 14, cx + 16, cy - 7], fill=ICON_CORAL)
        _iv(d, cx - 10, cy - 18, 7, ICON_STEEL)
        _iv(d, cx + 8, cy - 18, 7, ICON_STEEL)
        for row in range(2):
            for col in range(4):
                c = ICON_AMBER if (row, col) == (1, 2) else ICON_INK
                x, y = cx - 13 + col * 7, cy - 2 + row * 7
                d.rectangle([x, y, x + 4, y + 4], fill=c)
    elif icon == "Chess":
        # A corner of the board and a piece on it.
        for row in range(4):
            for col in range(4):
                if (row + col) % 2:
                    x, y = cx - 16 + col * 8, cy - 16 + row * 8
                    d.rectangle([x, y, x + 7, y + 7], fill=ICON_SNOW)
        d.rectangle([cx - 16, cy - 16, cx + 15, cy + 15], outline=ICON_INK)
        d.ellipse([cx - 3, cy - 3, cx + 11, cy + 11], fill=ICON_AMBER, outline=ICON_INK)
    elif icon == "Cinnamon":
        # Four pads, the lit one ringed.
        _idisc(d, cx - 9, cy - 9, 7, shade(ICON_CORAL, 55))
        _idisc(d, cx + 9, cy - 9, 7, shade(ICON_SKY, 55))
        _idisc(d, cx - 9, cy + 9, 7, shade((88, 220, 158), 55))
        _idisc(d, cx + 9, cy + 9, 7, ICON_AMBER)
        _iring(d, cx + 9, cy + 9, 9, ICON_SNOW)
    elif icon == "Circuits":
        # A loop of wire, a lit bulb at the top, a cell at the bottom.
        for k in range(3):
            d.rounded_rectangle([cx - 17 + k, cy - 9 + k, cx + 16 - k, cy + 14 - k],
                                max(1, ICON_RADIUS - k), outline=ICON_SNOW)
        d.rectangle([cx - 2, cy + 11, cx + 1, cy + 15], fill=fill)
        d.rectangle([cx - 4, cy + 8, cx - 3, cy + 18], fill=ICON_SNOW)
        d.rectangle([cx + 2, cy + 10, cx + 4, cy + 16], fill=ICON_SNOW)
        _idisc(d, cx, cy - 8, 9, fill)
        _idisc(d, cx, cy - 8, 7, ICON_AMBER)
    elif icon == "CoinFlip":
        # A coin face on, and one edge on behind it.
        _idisc(d, cx + 4, cy - 1, 14, ICON_AMBER)
        _iring(d, cx + 4, cy - 1, 10, shade(ICON_AMBER, 65))
        _irr(d, cx - 16, cy - 9, 8, 18, ICON_RADIUS, shade(ICON_AMBER, 130))
    elif icon == "Botany":
        # A seedling with its first flower, in a mound of soil.
        _irr(d, cx - 15, cy + 9, 30, 9, ICON_RADIUS, ICON_STEEL)
        _iv(d, cx - 1, cy - 9, 18, ICON_SNOW)
        d.polygon([(cx, cy + 4), (cx - 16, cy - 6), (cx - 6, cy - 6)], fill=ICON_SNOW)
        d.polygon([(cx, cy + 4), (cx - 16, cy - 6), (cx - 12, cy + 3)], fill=ICON_SNOW)
        d.polygon([(cx, cy + 8), (cx + 16, cy - 1), (cx + 6, cy - 1)], fill=ICON_SNOW)
        d.polygon([(cx, cy + 8), (cx + 16, cy - 1), (cx + 12, cy + 7)], fill=ICON_SNOW)
        _idisc(d, cx, cy - 12, 6, ICON_AMBER)
        _idisc(d, cx, cy - 12, 2, ICON_INK)
    elif icon == "ColorMix":
        _idisc(d, cx - 8, cy - 6, 10, ICON_CORAL)
        _idisc(d, cx + 8, cy - 6, 10, ICON_SKY)
        _idisc(d, cx, cy + 7, 10, ICON_AMBER)
    elif icon == "Space":
        # A ringed planet and one star.
        _idisc(d, cx, cy, 12, ICON_SNOW)
        ct, st = math.cos(math.radians(-20)), math.sin(math.radians(-20))
        ringed = [(int(cx + 18 * math.cos(a) * ct - 6 * math.sin(a) * st),
                   int(cy + 18 * math.cos(a) * st + 6 * math.sin(a) * ct))
                  for a in (k * math.pi / 12 for k in range(25))]
        for down in (0, 1):
            d.line([(x, y + down) for x, y in ringed], fill=ICON_STEEL)
        star = [(cx - 13 + r * math.sin(k * math.pi / 5), cy - 13 - r * math.cos(k * math.pi / 5))
                for k in range(10) for r in ((4, 1.7)[k % 2],)]
        d.polygon(star, fill=ICON_AMBER)
    elif icon == "Math":
        # Plus over minus.
        _iplate(d, cx, cy, 34, 32, ICON_SNOW)
        _ih(d, cx - 12, cy - 9, 12, ICON_INK)
        _iv(d, cx - 7, cy - 14, 12, ICON_INK)
        _ih(d, cx, cy + 7, 12, ICON_INK)
    elif icon == "MixBag":
        # A drawstring bag, one of everything coming out of it.
        d.polygon([(cx - 11, cy - 2), (cx + 11, cy - 2), (cx + 16, cy + 12), (cx - 16, cy + 12)], fill=ICON_SNOW)
        _irr(d, cx - 16, cy + 4, 33, 14, 6, ICON_SNOW)
        _irr(d, cx - 12, cy - 4, 25, 5, 2, ICON_STEEL)
        _idisc(d, cx - 9, cy - 12, 5, ICON_CORAL)
        _irr(d, cx - 1, cy - 18, 9, 11, 2, ICON_AMBER)
        d.polygon([(cx + 9, cy - 7), (cx + 17, cy - 7), (cx + 13, cy - 15)], fill=ICON_SKY)
        for x, y in ((-5, 6), (-4, 5), (-3, 4), (-2, 4), (-1, 4), (0, 4), (1, 4), (2, 5), (3, 6),
                     (3, 7), (2, 8), (1, 9), (0, 10), (0, 11), (0, 14)):
            d.rectangle([cx + x, cy + y, cx + x + 1, cy + y + 1], fill=ICON_INK)
    elif icon == "Animals":
        # A paw print: four toes over a pad, all snow (LauncherIcons.cpp).
        for dx, dy, r in ((-14, -2, 4), (-6, -12, 5), (6, -12, 5), (14, -2, 4)):
            _idisc(d, cx + dx, cy + dy, r, ICON_SNOW)
        _idisc(d, cx, cy + 7, 8, ICON_SNOW)
        _idisc(d, cx - 6, cy + 9, 6, ICON_SNOW)
        _idisc(d, cx + 6, cy + 9, 6, ICON_SNOW)
    elif icon == "States":
        # A capital star on its map pin.
        _idisc(d, cx, cy - 3, 14, ICON_SNOW)
        d.polygon([(cx - 7, cy + 7), (cx + 7, cy + 7), (cx, cy + 17)], fill=ICON_SNOW)
        _istar(d, cx, cy - 3, 11, ICON_AMBER)
    elif icon == "WhackAMole":
        # A mole in its hole, and the mallet over it.
        _idisc(d, cx - 2, cy - 2, 12, ICON_SNOW)
        _idisc(d, cx - 6, cy - 5, 2, ICON_INK)
        _idisc(d, cx + 3, cy - 5, 2, ICON_INK)
        _idisc(d, cx - 2, cy + 1, 3, ICON_CORAL)
        _irr(d, cx - 18, cy + 5, 36, 12, ICON_RADIUS, ICON_INK)
        _irr(d, cx + 6, cy - 18, 12, 7, 3, ICON_STEEL)
        _iv(d, cx + 10, cy - 12, 8, ICON_STEEL)
    elif icon == "MicroPoly":
        # A little house on its lot and a gold coin beside it.
        d.polygon([(cx - 18, cy - 1), (cx + 6, cy - 1), (cx - 6, cy - 16)], fill=ICON_SNOW)
        d.rectangle([cx - 15, cy - 1, cx + 2, cy + 15], fill=ICON_SNOW)
        d.rectangle([cx - 9, cy + 6, cx - 4, cy + 15], fill=ICON_INK)
        _idisc(d, cx + 11, cy + 10, 7, ICON_AMBER)
        d.ellipse([cx + 4, cy + 3, cx + 18, cy + 17], outline=ICON_INK)
        _iv(d, cx + 10, cy + 6, 9, ICON_INK)
    elif icon == "BodySystems":
        # A heart with its beat drawn across it (LauncherIcons.cpp).
        _idisc(d, cx - 7, cy - 5, 8, ICON_CORAL)
        _idisc(d, cx + 7, cy - 5, 8, ICON_CORAL)
        d.polygon([(cx - 14, cy), (cx + 14, cy), (cx, cy + 15)], fill=ICON_CORAL)
        beat = [(-18, 1), (-8, 1), (-4, -7), (2, 8), (6, 1), (18, 1)]
        for (x0, y0), (x1, y1) in zip(beat, beat[1:]):
            for k in range(3):
                d.line([(cx + x0, cy + y0 + k), (cx + x1, cy + y1 + k)], fill=ICON_SNOW)
    elif icon == "Cursive":
        # A joined-up i on a writing line, its dot in amber.
        path = [(-16, 15), (-11, 12), (-7, 9), (-2, 6), (2, 2), (6, -2), (7, -1),
                (4, 4), (1, 9), (1, 14), (6, 15), (11, 13), (16, 10)]
        d.line([(cx - 18, cy + 18), (cx + 17, cy + 18)], fill=ICON_INK)
        for (x0, y0), (x1, y1) in zip(path, path[1:]):
            d.line([(cx + x0, cy + y0), (cx + x1, cy + y1)], fill=ICON_SNOW)
            d.line([(cx + x0 + 1, cy + y0), (cx + x1 + 1, cy + y1)], fill=ICON_SNOW)
        _idisc(d, cx + 12, cy - 13, 3, ICON_AMBER)
    elif icon == "Likho":
        # Hindi's ka under its line, the line in the accent.
        ka = [(-4, -4), (-7, -5), (-11, -3), (-13, 1), (-12, 4), (-10, 5), (-6, 6), (-3, 5), (0, 2),
              (0, 0), (3, -3), (6, -5), (8, -5), (11, -3), (12, -1), (12, 2), (7, 8)]
        d.line([(cx + x + 1, cy + y + 2) for x, y in ka], fill=ICON_SNOW, width=3)
        d.rectangle([cx, cy - 10, cx + 2, cy + 15], fill=ICON_SNOW)
        d.rectangle([cx - 16, cy - 13, cx + 17, cy - 11], fill=ICON_AMBER)
    elif icon == "HumanBody":
        # A whole figure with a heart on its chest.
        _idisc(d, cx, cy - 13, 5, ICON_SNOW)
        _irr(d, cx - 7, cy - 7, 14, 16, ICON_RADIUS, ICON_SNOW)
        _irr(d, cx - 14, cy - 6, 5, 14, 2, ICON_SNOW)
        _irr(d, cx + 9, cy - 6, 5, 14, 2, ICON_SNOW)
        _irr(d, cx - 6, cy + 7, 5, 11, 2, ICON_SNOW)
        _irr(d, cx + 1, cy + 7, 5, 11, 2, ICON_SNOW)
        _idisc(d, cx, cy - 2, 2, ICON_CORAL)
        _idisc(d, cx + 4, cy - 2, 2, ICON_CORAL)
        d.polygon([(cx - 2, cy - 1), (cx + 6, cy - 1), (cx + 2, cy + 4)], fill=ICON_CORAL)
    elif icon == "Settings":
        gear_icon(d, (cx - 17, cy - 17, 34, 34), ICON_SNOW, fill)
    elif icon == "WiFi":
        for r in (16, 10):
            d.arc([cx - r, cy + 9 - r, cx + r, cy + 9 + r], 180, 360, fill=ICON_SNOW, width=2)
        _idisc(d, cx, cy + 9, 4, ICON_SNOW)
    elif icon == "Profiles":
        _idisc(d, cx - 7, cy - 6, 6, ICON_SNOW)
        _idisc(d, cx - 7, cy + 8, 10, ICON_SNOW)
        d.rectangle([cx - 18, cy + 9, cx + 4, cy + 18], fill=fill)
        _idisc(d, cx + 8, cy - 4, 5, ICON_AMBER)
        _idisc(d, cx + 8, cy + 8, 9, ICON_AMBER)
        d.rectangle([cx, cy + 9, cx + 17, cy + 17], fill=fill)
    elif icon == "Scores":
        for b in range(3):
            bar = 10 + b * 8
            _irr(d, cx - 16 + b * 11, cy + 14 - bar, 10, bar, 3, ICON_AMBER if b == 2 else ICON_SNOW)
    elif icon == "Progress":
        d.polygon([(cx - 17, cy + 14), (cx + 17, cy + 14), (cx, cy - 5)], fill=ICON_SNOW)
        d.rectangle([cx - 1, cy - 16, cx + 1, cy - 4], fill=ICON_STEEL)
        d.polygon([(cx + 2, cy - 16), (cx + 2, cy - 6), (cx + 14, cy - 11)], fill=ICON_AMBER)
        for i in range(4):
            x, y = cx - 10 + i * 4 - (i & 1) * 2, cy + 10 - i * 4
            d.rectangle([x, y, x + 2, y + 2], fill=ICON_INK)
    elif icon == "About":
        _idisc(d, cx, cy, 17, ICON_SNOW)
        d.text((cx - d.textlength("i", font=F4) / 2, cy - 10), "i", font=F4, fill=ICON_INK)
    elif icon == "SystemInfo":
        _iplate(d, cx, cy - 2, 36, 26, ICON_SNOW)
        d.rectangle([cx - 4, cy + 11, cx + 3, cy + 14], fill=ICON_STEEL)
        _irr(d, cx - 11, cy + 14, 22, 4, 2, ICON_STEEL)
        _ih(d, cx - 14, cy - 2, 6, ICON_CORAL)
        for a, b in (((-8, -2), (-5, -9)), ((-5, -9), (-1, 5)), ((-1, 5), (3, -2))):
            _idiag(d, cx + a[0], cy + a[1], cx + b[0], cy + b[1], ICON_CORAL)
        _ih(d, cx + 3, cy - 2, 11, ICON_CORAL)
    elif icon == "Space":
        _idisc(d, cx, cy, 12, ICON_SNOW)
        ct, st = math.cos(math.radians(-20)), math.sin(math.radians(-20))
        band = []
        for i in range(25):
            ex, ey = math.cos(i * math.pi / 12) * 18, math.sin(i * math.pi / 12) * 6
            band.append((int(cx + ex * ct - ey * st), int(cy + ex * st + ey * ct)))
        for k in (0, 1):
            d.line([(x, y + k) for x, y in band], fill=ICON_STEEL)
        _istar(d, cx - 13, cy - 13, 4, ICON_AMBER)
    elif icon == "Spanish":
        # A speech bubble holding an n with its tilde.
        _irr(d, cx - 17, cy - 16, 34, 26, ICON_RADIUS + 2, ICON_SNOW)
        d.polygon([(cx - 10, cy + 8), (cx - 1, cy + 8), (cx - 13, cy + 17)], fill=ICON_SNOW)
        d.text((cx, cy + 1), "n", font=F4, fill=ICON_INK, anchor="mm")
        for k in (0, 1):
            d.line([(cx - 7, cy - 7 + k), (cx - 4, cy - 11 + k), (cx + 3, cy - 7 + k),
                    (cx + 6, cy - 11 + k)], fill=ICON_AMBER)
    elif icon == "StateFlag":
        _iv(d, cx - 15, cy - 16, 33, ICON_STEEL)
        d.rectangle([cx - 13, cy - 15, cx + 13, cy + 3], fill=ICON_SKY)
        _istar(d, cx - 5, cy - 9, 6, ICON_SNOW)
        _istar(d, cx + 7, cy - 2, 5, ICON_SNOW)
    elif icon == "StateMap":
        for tri in (((-17, -12), (6, -15), (2, 2)), ((-17, -12), (2, 2), (-10, 11)),
                    ((2, 2), (17, -5), (8, 16)), ((-10, 11), (2, 2), (8, 16))):
            d.polygon([(cx + x, cy + y) for x, y in tri], fill=ICON_SNOW)
    elif icon == "Time":
        _idisc(d, cx, cy, 17, ICON_SNOW)
        for dx, dy in ((0, -13), (13, 0), (0, 13), (-13, 0)):
            _idisc(d, cx + dx, cy + dy, 2, ICON_INK)
        _iv(d, cx, cy - 10, 11, ICON_INK)
        _idiag(d, cx, cy, cx + 8, cy + 5, ICON_CORAL)
        _idisc(d, cx, cy, 2, ICON_INK)
    elif icon == "Dice":
        _idie(d, cx - 2, cy - 17, 19, 0b100000001, ICON_STEEL)
        _idie(d, cx - 17, cy - 3, 21, 0b101010101, ICON_SNOW)
    elif icon == "Nearby":
        for x in (cx - 17, cx + 8):
            d.rounded_rectangle([x, cy - 8, x + 9, cy + 8], 2, outline=WHITE)
            d.rectangle([x + 2, cy - 6, x + 7, cy + 2], fill=(120, 200, 255))
        for r in (2, 4, 6):
            d.ellipse([cx - r, cy + 2 - r, cx + r, cy + 2 + r], outline=(255, 226, 90))
    elif icon == "Expansions":
        # A memory card, its corner cut, and a game with a face coming off it.
        _irr(d, cx - 17, cy - 17, 26, 32, ICON_RADIUS, ICON_SNOW)
        d.polygon([(cx, cy - 17), (cx + 8, cy - 17), (cx + 8, cy - 9)], fill=fill)
        for i in range(3):
            d.rectangle([cx - 13 + i * 5, cy - 13, cx - 11 + i * 5, cy - 8], fill=ICON_INK)
        _irr(d, cx - 4, cy - 4, 22, 22, ICON_RADIUS, fill)
        _irr(d, cx - 2, cy - 2, 20, 20, ICON_RADIUS, ICON_AMBER)
        for x, y, w, h in ((2, 3, 3, 4), (11, 3, 3, 4), (2, 9, 2, 2), (3, 10, 2, 3), (4, 11, 8, 3),
                           (11, 10, 2, 3), (12, 9, 2, 2)):
            d.rectangle([cx + x, cy + y, cx + x + w - 1, cy + y + h - 1], fill=ICON_INK)
    else:
        # Loud, rather than a circle. A silent placeholder is exactly how every
        # launcher still came to show art the device never draws. If a game
        # reaches the front page whose icon is not ported yet, that stops a
        # build rather than quietly shipping a picture that is wrong.
        raise SystemExit(
            "gen_screens.py: launcher icon %r is not ported from "
            "src/ui/LauncherIcons.cpp yet, and it is on the launcher front "
            "page. Add it to launcher_icon()." % icon)


def _rail_key(title):
    """LetterRail::keyOf(): the capital a title is filed under, '#' else."""
    c = title[:1].upper()
    return c if "A" <= c <= "Z" else "#"


def launcher_order():
    """The launcher's order (appVisibleAt()): the games by title A to Z,
    case aside and '#' last, then the system apps by title."""
    from app_registry_parser import playable_apps, system_apps
    key = lambda t: (_rail_key(t) == "#", _rail_key(t), t.upper())
    games = sorted(playable_apps(), key=lambda a: key(a.title))
    systems = sorted(system_apps(), key=lambda a: key(a.title))
    return games, systems


def rail_letters():
    """The rail's stops: the search's magnifier, '?' (LetterRail::SEARCH),
    one per first letter there is, then the system apps' computer, '*'
    (LetterRail::SYSTEM)."""
    games, systems = launcher_order()
    out = ["?"]
    for a in games:
        k = _rail_key(a.title)
        if not out or out[-1] != k:
            out.append(k)
    if systems:
        out.append("*")
    return out


def front_page_tiles(count):
    """The first `count` launcher tiles, read from the registry and put in
    the launcher's own order: page 1 is the start of the alphabet."""
    games, _ = launcher_order()
    return [(a.title, a.subtitle, a.icon) for a in games[:count]]


def draw_rail(d, w, h, tall, lit=None):
    """The A-Z rail (AppRuntimeLauncherRail.cpp over ui/LetterRail.h): a box a
    stop down the right of the grid, in as many columns as keep them at
    MIN_PITCH, the stops on page 1 lit. Returns its width,
    which the grid leaves free."""
    letters = rail_letters()
    header_h = 78 if tall else 48
    top, bottom = header_h + 8, h - 32 - 8
    area_h = bottom - top
    cell_w = max(15, min(28, min(w, h) // 18))
    n = len(letters)
    cols = 1
    while cols < 4 and area_h // (-(-n // cols)) < 13:
        cols += 1
    rows = -(-n // cols)
    pitch = min(40, area_h // rows)
    rail_w = cols * cell_w
    x0 = w - 8 - rail_w
    y0 = top + (area_h - pitch * rows) // 2
    lit = lit or set()
    for i, k in enumerate(letters):
        x = x0 + (i // rows) * cell_w + 1
        y = y0 + (i % rows) * pitch + 1
        bw, bh = cell_w - 2, max(12, pitch - 2)
        fill = ACCENT if k in lit else SURFACE
        # The tiles' corners, held to a third of the stop's short side.
        d.rounded_rectangle([x, y, x + bw - 1, y + bh - 1], min(RADIUS, min(bw, bh) // 3),
                            fill=fill, outline=OUTLINE)
        ink = on_fill(fill) if k in lit else TEXT
        if k == "?":
            side = min(bw, bh) - 4
            r = side // 3
            cx, cy = x + bw // 2 - side // 2 + r, y + bh // 2 - side // 2 + r
            d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=ink)
            a, b = r * 7 // 10 + 1, side - r - 1
            d.line([(cx + a, cy + a), (cx + b, cy + b)], fill=ink)
            continue
        if k == "*":
            side = min(bw, bh) - 4
            sx, sy = x + (bw - side) // 2, y + (bh - side) // 2
            sh = side * 2 // 3
            d.rectangle([sx, sy, sx + side - 1, sy + sh - 1], outline=ink)
            d.rectangle([sx + side // 2 - 1, sy + sh, sx + side // 2, sy + side - 2], fill=ink)
            d.line([(sx + side // 4, sy + side - 1), (sx + side * 3 // 4, sy + side - 1)], fill=ink)
            continue
        f = F2 if bh >= 18 and bw >= 14 else F1
        tw = d.textlength(k, font=f)
        d.text((x + bw / 2 - tw / 2, y + bh / 2 - (8 if f is F2 else 5)), k, font=f, fill=ink)
    return rail_w


def _two_lines(d, text, fnt, room):
    """splitIntoTwoLines() in AppRuntimeLauncherTiles.cpp: the text whole on
    one line, or broken at a space into two that fit, keeping the first as
    long as it can be; else one line cut to fit and ending in a full stop."""
    if d.textlength(text, font=fnt) <= room:
        return [text]
    words = text.split(" ")
    for i in range(len(words) - 1, 0, -1):
        first, second = " ".join(words[:i]), " ".join(words[i:])
        if d.textlength(first, font=fnt) <= room:
            if d.textlength(second, font=fnt) <= room:
                return [first, second]
            break
    t = text
    while d.textlength(t, font=fnt) > room and len(t) > 2:
        t = t[:-1]
    return [t[:-1] + "."]


def launcher_grid(d, w, h, tall, cols, rows, fills, tiles=None, lit=None):
    """Tiles as LauncherLayout::tileRect() places them, beside the rail, with
    page 1's letters lit on it -- or the `tiles` given, with `lit` lit."""
    tiles = tiles if tiles is not None else front_page_tiles(cols * rows)
    lit = lit if lit is not None else {_rail_key(t) for t, _, _ in tiles}
    rail_w = draw_rail(d, w, h, tall, lit)
    gap, header_h, footer_h = 8, 78 if tall else 48, 32
    tile_w = (w - (rail_w + gap // 2) - gap * (cols + 1)) // cols
    tile_h = (h - header_h - footer_h - gap * (rows + 1)) // rows
    for slot, (title, sub, icon) in enumerate(tiles):
        col, row = slot % cols, slot // cols
        x = gap + col * (tile_w + gap)
        y = header_h + gap + row * (tile_h + gap)
        fill = fills(slot, col, row)
        d.rounded_rectangle([x + 2, y + 3, x + tile_w + 1, y + tile_h + 2], 6, fill=SHADOW)
        d.rounded_rectangle([x, y, x + tile_w - 1, y + tile_h - 1], 6, fill=fill)
        d.line([(x + 4, y + 1), (x + tile_w - 5, y + 1)], fill=shade(fill, 138))
        if tall:
            launcher_icon(d, icon, x + tile_w // 2, y + int(tile_h * 0.3125), fill)
            room = tile_w - 6
            # drawTileContents(): the title one subtitle line (10px) above
            # 0.708 of the tile, the subtitle on two lines ending at 0.906 of
            # it, or one centred in that block.
            t = title
            while d.textlength(t, font=F2) > room and len(t) > 2:
                t = t[:-1]
            d.text((x + tile_w / 2 - d.textlength(t, font=F2) / 2, y + int(tile_h * 0.708) - 17), t,
                   font=F2, fill=on_fill(fill))
            lines = _two_lines(d, sub, F1, room)
            base = int(tile_h * 0.906)
            tops = [base - 14, base - 4] if len(lines) == 2 else [base - 9]
            for line, top in zip(lines, tops):
                d.text((x + tile_w / 2 - d.textlength(line, font=F1) / 2, y + top), line,
                       font=F1, fill=on_fill_soft(fill))
        else:
            mid = y + tile_h // 2
            launcher_icon(d, icon, x + int(tile_w * 0.18), mid, fill)
            tx = x + int(tile_w * 0.34)
            room = tile_w - int(tile_w * 0.34) - 4
            # drawTileContents(): the title, 4px, then the subtitle's two
            # lines as one block on the tile's middle; one line sits in the
            # middle of the two.
            t = title
            while d.textlength(t, font=F2) > room and len(t) > 2:
                t = t[:-1]
            d.text((tx, mid - 19), t, font=F2, fill=on_fill(fill))
            lines = _two_lines(d, sub, F1, room)
            tops = [mid + 1, mid + 11] if len(lines) == 2 else [mid + 6]
            for line, top in zip(lines, tops):
                d.text((tx, top), line, font=F1, fill=on_fill_soft(fill))
        if title in _left_out_titles():
            # Ui::GreyRenderer: a game this board does without keeps its tile,
            # in black, white and grey.
            box = (x, y, x + tile_w, y + tile_h)
            d._image.paste(d._image.crop(box).convert("L").convert("RGB"), box)
    return cols * rows


def _left_out_titles():
    """The titles of the games no ESP32 image carries (platformio.ini)."""
    import console_games
    out = set(console_games.esp32_left_out())
    return {a.title for a in launcher_order()[0] if a.id in out}


def on_fill(fill):
    """Ui::onFill(): black or white, whichever can be read on this fill.

    Restated here because the launcher tiles are the reason it exists: their
    labels were a fixed white over a palette colour, which is unreadable on
    half the themes. A mock-up that kept drawing them white would be showing
    something the device no longer does.
    """
    def lin(c):
        c /= 255.0
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    r, g, b = (lin(c) for c in fill[:3])
    return (0, 0, 0) if 0.2126 * r + 0.7152 * g + 0.0722 * b > 0.179 else (255, 255, 255)


def ink_for(ground):
    """Ui::inkFor(): the theme's text where it reads on this ground at
    4.5:1, else its bar text, else black or white (on_fill) -- and on the bar
    its own ink first, which is the title's beside a sign. A right answer's
    button takes its ink this way, so a deep green on a light theme gets
    white words and a bright one on a dark theme black."""
    def lum(c):
        def lin(v):
            v /= 255.0
            return v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4
        r, g, b = (lin(x) for x in c[:3])
        return 0.2126 * r + 0.7152 * g + 0.0722 * b

    def ratio(a, b):
        hi, lo = max(lum(a), lum(b)), min(lum(a), lum(b))
        return (hi + 0.05) / (lo + 0.05)
    on_bar = ground == BAR and ground not in (SURFACE, BG)
    for ink in (BAR_TEXT, TEXT) if on_bar else (TEXT, BAR_TEXT):
        if ratio(ink, ground) >= 4.5:
            return ink
    return on_fill(ground)


def read_on(colour, ground):
    """Ui::readOn(): words in a status colour -- itself where it reads on this
    ground at 4.5:1, else a quarter at a time towards ink_for() until it does."""
    from check_contrast import ratio
    ink = ink_for(ground)
    for pct in (0, 25, 50, 75):
        c = tuple(int(a + (b - a) * pct / 100) for a, b in zip(colour[:3], ink))
        if ratio(c, ground[:3]) >= 4.5:
            return c
    return ink


def key_fill(colour):
    """Ui::goFill() and Ui::stopFill(): the panel, 60% of the way to `colour`."""
    return tuple(int(a + (b - a) * 60 / 100) for a, b in zip(PANEL[:3], colour[:3]))


def on_fill_soft(fill):
    """Ui::onFillSoft(): 88% towards that ink, or the ink itself when the fill
    is too mid-tone to allow the step."""
    ink = on_fill(fill)
    soft = tuple(int(f + (i - f) * 88 / 100) for f, i in zip(fill[:3], ink))

    def lum(c):
        def lin(v):
            v /= 255.0
            return v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4
        r, g, b = (lin(x) for x in c)
        return 0.2126 * r + 0.7152 * g + 0.0722 * b
    a, b_ = lum(soft), lum(fill[:3])
    hi, lo = max(a, b_), min(a, b_)
    return soft if (hi + 0.05) / (lo + 0.05) >= 4.5 else ink


def name_button(d, name, box, caption=False, pad=5):
    """The player's name in the launcher's header, as the button that opens the
    player picker: the box HeaderLayout::layout() gives it and
    LauncherApp::drawName()'s drawing. Returns its box."""
    x, y, w, h = box
    r = min(RADIUS, CONTROL_H // 3)
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], r, fill=MUTED)
    d.rounded_rectangle([x + 1, y + 1, x + w - 2, y + h - 2], max(0, r - 1), fill=PANEL)
    ink, cy = ink_for(PANEL), y + h // 2
    d.text((x + pad, cy - (4 if caption else 8)), name, font=F1 if caption else F2, fill=ink)
    return box


# src/ui/HeaderLayout.h, line for line: the narrow signs in rank order, then
# the check, which ends the upper row.
HEADER_SIGNS = ["bluetooth", "card", "wifi", "gear", "search", "phone", "rotation", "padlock", "speaker"]


def header_layout(w, tall, signs, time_w, batt_w, name_text_w, name_caption_w, id_w, left_end, name_x,
                  check=True, name_most_w=99):
    """HeaderLayout::layout(): every box in the launcher's header from what is
    there and how wide the time, the battery, the name and the ID are."""
    CELL, EDGE, GAP, LEAST = 15, 8, 9, 6
    top, bottom, up_cy, low_cy = (31, 78, 42, 63) if tall else (0, 48, 13, 35)
    lst = [n for n in HEADER_SIGNS if n in signs]
    allc = len(lst) + (1 if check else 0)
    # No battery: HeaderLayout's detail::spread() -- the time and the check end
    # the upper row, the split is where the rows are nearest in width (a tie
    # gives the lower row the extra sign), the wider row packed, the narrower
    # spread to the same ends unless it has fewer than three things.
    spread_rows = time_w > 0 and batt_w <= 0
    up = (allc + 1) // 2
    cols = up
    wide_w = max(time_w, batt_w)

    def row_w(ws, gap):
        return sum(ws) + gap * (len(ws) - 1) if ws else 0

    def place_row(ws, gap, span):
        right = w - EDGE
        if len(ws) >= 3 and span > row_w(ws, gap):
            free = span - sum(ws)
            base, extra = divmod(free, len(ws) - 1)
            xs, x = [], right - span
            for i, wd in enumerate(ws):
                xs.append(x); x += wd + base + (1 if i < extra else 0)
            return xs
        xs, x = [], right - row_w(ws, gap)
        for wd in ws:
            xs.append(x); x += wd + gap
        return xs

    def spread(gap):
        n = len(lst)
        def rows(k):
            return [CELL] * k + [time_w] + ([CELL] if check else []), [CELL] * (n - k)
        k = min(range(n + 1), key=lambda k: (abs(row_w(rows(k)[0], gap) - row_w(rows(k)[1], gap)), k))
        u, d = rows(k)
        span = max(row_w(u, gap), row_w(d, gap))
        return k, place_row(u, gap, span), place_row(d, gap, span), w - EDGE - span

    def columns(narrow, wide, gap):
        xs, wide_x, cur = [], None, w - EDGE
        for j in range(narrow):
            if j == 1 and wide > 0:
                wide_x = cur - wide; cur = wide_x - gap
            xs.append(cur - CELL); cur = xs[-1] - gap
        if narrow <= 1 and wide > 0:
            wide_x = cur - wide; cur = wide_x - gap
        return xs, wide_x, cur + gap

    def left_part(name_w, beside):
        end = name_x + name_w + ((5 + id_w) if id_w and beside else 0)
        upper = left_end
        if id_w and not beside:
            upper = max(upper, name_x + id_w)
        return max(end, upper)

    room = lambda le, left: left >= le + 7
    beside = bool(id_w) and w >= 480 and room(left_part(name_most_w + 10, True), columns(5, 39, LEAST)[2])
    found = None
    for caption, pad in ((False, 5), (True, 5), (True, 2)):
        name_w = (name_caption_w if caption else name_text_w) + 2 * pad
        for g in range(GAP, LEAST - 1, -1):
            xs, wide_x, left = columns(cols, wide_w, g)
            if spread_rows:
                left = spread(g)[3]
            if room(left_part(name_w, beside), left):
                found = (g, caption, pad, name_w, xs, wide_x, left)
                break
        if found:
            break
    if not found:
        xs, wide_x, left = columns(cols, wide_w, LEAST)
        if spread_rows:
            left = spread(LEAST)[3]
        found = (LEAST, True, 2, max(6, left - 7 - name_x), xs, wide_x, left)
    gap, caption, pad, name_w, xs, wide_x, left = found
    from_list = up - 1 if check else up
    up_row = lst[:from_list] + (["check"] if check else [])
    down_row = lst[from_list:]
    at = {}
    for i, n in enumerate(up_row):
        at[n] = (xs[len(up_row) - 1 - i], up_cy - CELL // 2, CELL, CELL)
    for i, n in enumerate(down_row):
        at[n] = (xs[len(down_row) - 1 - i], low_cy - CELL // 2, CELL, CELL)
    mid = (up_cy + low_cy) // 2
    time = (wide_x + (wide_w - time_w) // 2, up_cy - 8, time_w, 16) if time_w else None
    if spread_rows:
        k, ux, dx, left = spread(gap)
        at = {n: (ux[i], up_cy - CELL // 2, CELL, CELL) for i, n in enumerate(lst[:k])}
        time = (ux[k], up_cy - 8, time_w, 16)
        if check:
            at["check"] = (ux[k + 1], up_cy - CELL // 2, CELL, CELL)
        for i, n in enumerate(lst[k:]):
            at[n] = (dx[i], low_cy - CELL // 2, CELL, CELL)
    batt = (wide_x + (wide_w - batt_w) // 2, (low_cy if time_w else mid) - CELL // 2, batt_w, CELL) if batt_w else None
    name = (name_x, low_cy - CONTROL_H // 2, name_w, CONTROL_H)
    ident = None
    if id_w:
        ident = (name_x + name_w + 5, low_cy - 7, id_w, 15) if beside else (name_x, up_cy - 7, id_w, 15)
    le = left_part(name_w, beside)
    x = (le + left - 1) // 2
    x = max(x, left - 12, le + 3)
    x = min(x, left - 4)
    return dict(signs=at, time=time, battery=batt, name=name, caption=caption, pad=pad, id=ident,
                line=(x, top + 5, bottom - 5), up_cy=up_cy, low_cy=low_cy, gap=gap, left=left)


def launcher_header(d, w, tall, name="Ava", beacon=False, admin=False, battery=True, tag="0BE1",
                    card=None, phone=False, rotate=False, search=False, time="12:41A"):
    """The launcher's header, from HeaderLayout's own rule (issue 207): the
    brand and the name's button at the left, then a thin line, then straight
    columns of signs from the right edge, the time over the battery second
    from the right. Ava is a player, so by default there is no gear. `card` is
    for a console that takes game cards: True with one in, False with none.

    Returns the layout, with the signs' slots as "controls" and the name's
    button as "name"."""
    signs = {"wifi", "padlock", "speaker"} | ({"bluetooth"} if beacon else set()) | \
        ({"card"} if card is not None else set()) | ({"gear"} if admin else set()) | \
        ({"search"} if search else set()) | ({"phone"} if phone else set()) | ({"rotation"} if rotate else set())
    brand = 10 + _logo_mask("WORD")[0]
    copy_end = 10 + copyright_w(d)
    id_w = int(d.textlength(tag, font=F1)) + 8 if beacon else 0
    L = header_layout(w, tall, signs, int(d.textlength(time, font=F2)), 28 if battery else 0,
                      int(d.textlength(name, font=F2)), int(d.textlength(name, font=F1)), id_w,
                      0 if tall else brand, 8 if tall else max(brand, copy_end) + 5)
    _draw_logo(d, 10 + _logo_mask("WORD")[3], 16, TEXT, "WORD")
    if tall:
        copyright(d, w - 8 - copyright_w(d), 13, MUTED)
        d.line([(8, 30), (w - 8, 30)], fill=shade(SURFACE, 150))
    else:
        copyright(d, 10, 34, MUTED)
    L["name"] = name_button(d, name, L["name"], L["caption"], L["pad"])
    lx, y0, y1 = L["line"]
    d.line([(lx, y0), (lx, y1 - 1)], fill=OUTLINE)
    at = L["signs"]
    cx = lambda r: r[0] + r[2] // 2
    cy = lambda r: r[1] + r[3] // 2
    if "check" in at:
        sync_badge(d, cx(at["check"]), cy(at["check"]))
    if L["time"]:
        t = L["time"]
        d.text((t[0] + t[2] - d.textlength(time, font=F2), cy(t) - 8), time, font=F2, fill=TEXT)
    if L["battery"]:
        battery_badge(d, cx(L["battery"]), cy(L["battery"]))
    wifi_badge(d, cx(at["wifi"]), cy(at["wifi"]))
    if "card" in at:
        sign(d, "card in" if card else "no card", cx(at["card"]), cy(at["card"]), SURFACE)
    if "bluetooth" in at:
        ble_badge(d, cx(at["bluetooth"]), cy(at["bluetooth"]), SURFACE)
    if L["id"]:
        x, y, iw, ih = L["id"]
        d.rounded_rectangle([x, y, x + iw - 1, y + ih - 1], min(RADIUS, CONTROL_H // 3), outline=MUTED)
        d.text((x + (iw - d.textlength(tag, font=F1)) / 2, y + 4), tag, font=F1, fill=ink_for(SURFACE))
    controls = {}
    for what in ("padlock", "speaker", "gear", "phone", "rotation"):
        if what in at:
            r = at[what]
            controls[what] = (r[0] - 1, r[1] - 1, CONTROL_H, CONTROL_H)
            slot_sign(d, what, controls[what], SURFACE)
    L["controls"] = controls
    return L


def launcher_wide():
    im, d = blank(); d.rectangle([0, 0, W - 1, 47], fill=SURFACE)
    d.line([(0, 0), (W, 0)], fill=shade(SURFACE, 145))
    d.line([(0, 47), (W, 47)], fill=shade(SURFACE, 60))
    launcher_header(d, W, tall=False)
    cols3 = [BLUE, GREEN, RED]
    per = launcher_grid(d, W, H, False, 2, 3, lambda s, c, r: cols3[s % 3])
    button(d, (8, 212, 74, 24), "Prev"); button(d, (W - 82, 212, 74, 24), "Next")
    d.text((W / 2 - 12, 217), page_label(per), font=F2, fill=TEXT)
    return im


def launcher_tall_dense():
    """The 3x3 portrait grid: LauncherLayout::grid() gives three portrait
    columns where each is at least MIN_DENSE_TILE_W wide beside the rail --
    the 4-inch board, whose 320x480 is drawn here, and the Android tablets'
    360- and 384-wide frames -- and 2x2 on a 240px panel."""
    w, h = 320, 480
    im = Image.new("RGB", (w, h), BG); d = ImageDraw.Draw(im)
    d.rectangle([0, 0, w - 1, 77], fill=SURFACE)
    launcher_header(d, w, tall=True, beacon=True)
    fills = (BLUE, GREEN, RED)
    # LauncherLayout::tileFillIndex(): diagonal on a three-column grid.
    per = launcher_grid(d, w, h, True, 3, 3, lambda s, c, r: fills[(c + r) % 3])
    button(d, (8, h - 28, 74, 24), "Prev"); button(d, (w - 82, h - 28, 74, 24), "Next")
    d.text((w / 2 - 12, h - 23), page_label(per), font=F2, fill=TEXT)
    return im


def launcher_tall():
    im = Image.new("RGB", (240, 320), BG); d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 239, 77], fill=SURFACE)
    launcher_header(d, 240, tall=True, beacon=True)
    fills = (BLUE, GREEN, RED, BLUE)
    per = launcher_grid(d, 240, 320, True, 2, 2, lambda s, c, r: fills[s % 4])
    button(d, (8, 292, 74, 24), "Prev"); button(d, (158, 292, 74, 24), "Next")
    d.text((110, 297), page_label(per), font=F2, fill=TEXT)
    return im


TAB_DROP = 3


def ui_tab(d, r, label, active, page=None, f=F2):
    """Ui::drawTab: the selected tab in the page's colour with a bar of the
    accent under its top edge, the others lower in the panel colour; three
    outlined sides with their corners, open at the foot; a pixel of ground
    either side; square on the square themes."""
    page = BG if page is None else page
    x0, y0, w0, h0 = r
    top = y0 if active else y0 + TAB_DROP
    h = h0 if active else h0 - TAB_DROP
    x, w = x0 + 1, w0 - 2
    fill = page if active else PANEL
    rad = RADIUS and 6
    d.rounded_rectangle([x, top, x + w - 1, top + h + rad], rad, fill=fill, outline=OUTLINE)
    d.rectangle([x + 1, top + h - 1, x + w - 2, top + h + rad], fill=fill)
    d.rectangle([x, top + h, x + w - 1, top + h + rad + 1], fill=BG)
    if active:
        inset = 1 if rad == 0 else 4
        d.rectangle([x + inset, top + 1, x + w - 1 - inset, top + 2], fill=ACCENT)
    if d.textlength(label, font=f) > w - 8:
        f = F1
    d.text((x + w / 2 - d.textlength(label, font=f) / 2, top + h / 2 - f.size / 2 + (1 if active else 0)),
           label, font=f, fill=TEXT if active else MUTED)


def ui_tab_baseline(d, y, x0, x1, active_r):
    """Ui::drawTabBaseline: the rule, open under the selected tab."""
    d.line([(x0, y), (active_r[0] + 1, y)], fill=OUTLINE)
    d.line([(active_r[0] + active_r[2] - 2, y), (x1, y)], fill=OUTLINE)


def tabs(d, active_device):
    """Two tabs, as Ui::drawTab draws them."""
    rects = [(4, 32, 152, 28), (160, 32, 152, 28)]
    for i, lab in enumerate(("Device / Wi-Fi", "Games")):
        ui_tab(d, rects[i], lab, (i == 0) == active_device)
    ui_tab_baseline(d, 60, 4, 316, rects[0 if active_device else 1])


SETTINGS_TABS = ("Device", "Nearby", "Power", "Sound", "Admin")


def settings_tabs(d, active_index):
    """Five tabs, each SCREEN_WIDTH/5 wide, the last taking the remainder --
    SettingsApp::tabRect() -- drawn by Ui::drawTab, baseline at 52."""
    each = 320 // len(SETTINGS_TABS)
    rects = []
    for i, lab in enumerate(SETTINGS_TABS):
        x = i * each
        w = (320 - x) if i == len(SETTINGS_TABS) - 1 else each
        rects.append((x, 30, w, 22))
        ui_tab(d, rects[-1], lab, i == active_index)
    ui_tab_baseline(d, 52, 0, 319, rects[active_index])


def settings_device(position="Landscape"):
    """`position` is one of the four names Ui::orientationName() returns. The
    still is always drawn upright: a picture of the 180 positions turned over
    would show the same pixels and say nothing the label does not."""
    im, d = blank(); topbar(d, "Settings")
    settings_tabs(d, 0)
    # Four rows of 30px from y=58, under the tab baseline; the second is three
    # to a row (gridThird()), and in the third the letter search has two.
    # The theme, the screen position and the language are split buttons --
    # left half back, right half forward -- and say so with chevrons. See
    # Ui::orientationName() for the other three positions.
    button(d, (8, 58, 144, 30), "< Dark >")
    button(d, (164, 58, 144, 30), "< %s >" % position)
    button(d, (8, 92, 96, 30), "Network", ACCENT, on_fill(ACCENT))
    button(d, (112, 92, 96, 30), "< English >")
    button(d, (216, 92, 96, 30), "Light: On")
    button(d, (8, 126, 96, 30), "Sync: 6h")
    button(d, (112, 126, 200, 30), "Letter search: On")
    # Every board leaves games out, so Reset shares its row with the button
    # that shows or hides them; a console that plays every game has no such
    # button, and there Reset has the row.
    button(d, (8, 160, 96, 30), "Reset device", shade(ERROR, 70), on_fill(shade(ERROR, 70)))
    button(d, (112, 160, 200, 30), "Unplayable games: Dimmed")
    d.text((8, 194), "Brightness", font=F1, fill=MUTED)
    d.text((312 - d.textlength("80%", font=F1), 194), "80%", font=F1, fill=MUTED)
    settings_level(d, (8, 204, 304, 32), (80 - 25) / 75)
    return im


def level_button(d, r, more, fill=None, ink=None):
    """Ui::drawLevelButton(): a button whose sign is two strokes, 13 long
    and 3 thick (Ui::LEVEL_SIGN_LEN, LEVEL_SIGN_LINE), centred."""
    fill = PANEL if fill is None else fill
    ink = TEXT if ink is None else ink
    button(d, r, "", fill)
    x, y, w, h = r
    n = min(13, (min(w, h) - 8) | 1)
    cx, cy, half = x + w // 2, y + h // 2, n // 2
    d.rectangle([cx - half, cy - 1, cx - half + n - 1, cy + 1], fill=ink)
    if more:
        d.rectangle([cx - 1, cy - half, cx + 1, cy - half + n - 1], fill=ink)


def settings_level(d, r, frac):
    """Ui::drawLevel(): a minus at the left end, a plus at the right
    (Ui::LEVEL_BUTTON_W 40, 8 between), and Ui::drawSlider()'s bar between
    them -- track, filled portion, handle. The bar takes no touch (issue
    185)."""
    x, y, w, h = r
    level_button(d, (x, y, 40, h), False)
    level_button(d, (x + w - 40, y, 40, h), True)
    bar = (x + 48, y, w - 96, h)
    cy = bar[1] + bar[3] // 2
    pad, span = 11, bar[2] - 22
    fill = int(frac * span)
    d.rounded_rectangle([bar[0] + pad, cy - 4, bar[0] + pad + span, cy + 4], 4, fill=PANEL, outline=OUTLINE)
    # ACCENT, not a chosen blue -- Ui::drawSlider takes the theme's colour.
    # The mock once showed blue on all nine, which is how the slider's own
    # hard-coded blue survived the pass that fixed the buttons.
    d.rounded_rectangle([bar[0] + pad, cy - 4, bar[0] + pad + fill, cy + 4], 4, fill=ACCENT)
    hx = bar[0] + pad + fill
    d.ellipse([hx - 10, cy - 10, hx + 10, cy + 10], fill=SURFACE, outline=OUTLINE)
    d.ellipse([hx - 6, cy - 6, hx + 6, cy + 6], fill=ACCENT)


def settings_device_180():
    """The Device tab with the screen turned half a turn -- the position a
    case that holds the board the other way up wants. It is also the widest
    label the button ever carries, so this is the still that shows whether it
    fits its 144px cell. PIL's metrics are not TFT_eSPI's: the measurement
    that counts is in Ui::orientationName()'s comment, not here."""
    return settings_device("Landscape 180")


def settings_nearby():
    """Settings, the Nearby tab: SettingsApp::renderNearbyTab(), on the same
    grid as Device."""
    im, d = blank(); topbar(d, "Settings")
    settings_tabs(d, 1)
    button(d, (8, 58, 144, 30), "Beacon: On")
    button(d, (164, 58, 144, 30), "Nearby play: On")
    button(d, (8, 92, 304, 30), "Who is playing what: On")
    button(d, (8, 126, 144, 30), "Find alert: Ring")
    button(d, (164, 126, 144, 30), "Who is here", ACCENT, on_fill(ACCENT))
    for i, line in enumerate(("Beacon lets consoles in the room see this one.",
                              "Turn it off and everything on this page is off.",
                              "This console is 7E09.")):
        d.text((8, 164 + i * 16), line, font=F1, fill=MUTED)
    return im


def settings_power():
    """Settings tab: what happens when nobody is touching the device. The left
    column is the delays and the lock; the right column, rows 1-3, is the
    chosen saver playing in a box with its name along the foot
    (saverStyleRect() / saverPreviewArea() / saverNameRect())."""
    im, d = blank(); topbar(d, "Settings")
    settings_tabs(d, 2)
    button(d, (8, 58, 304, 30), "When idle: Saver then sleep")
    button(d, (8, 92, 144, 30), "Idle after: 5m")
    button(d, (8, 126, 144, 30), "Sleep after: 1m")
    button(d, (8, 160, 144, 30), "Hold unlock: On")
    box = (164, 92, 144, 98)
    d.rounded_rectangle([box[0], box[1], box[0] + box[2] - 1, box[1] + box[3] - 1], RADIUS,
                        fill=(0, 0, 0), outline=OUTLINE)
    name = (box[0] + 3, box[1] + box[3] - 3 - 18, box[2] - 6, 18)
    area = (box[0] + 3, box[1] + 3, box[2] - 6, name[1] - 1 - (box[1] + 3))
    per_h = 6 * 0.68 + 3 * 0.05 + 2 * 0.22 + 0.08 + 0.70
    pch = min(area[3] * 2 // 5, int((area[2] - 16) / per_h))
    ck = flip_clock(d, area[0] + area[2] // 2, area[1] + area[3] - 3 - pch, area[2] - 16,
                    area[3] * 2 // 5, (16, 42, 7), (0, 0, 0), SAVER_CARD, SAVER_INK, SAVER_DIM)
    court_top = area[1] + 4
    rally = rally_colour(1)
    d.rectangle([area[0] + 2, court_top + 10, area[0] + 4, court_top + 19], fill=(226, 228, 236))
    d.rectangle([area[0] + area[2] - 5, court_top + 20, area[0] + area[2] - 3, court_top + 29],
                fill=(226, 228, 236))
    for y in range(court_top + 1, area[1] + area[3] - 1, 5):
        d.rectangle([area[0] + area[2] // 2, y, area[0] + area[2] // 2, y + 1], fill=(70, 74, 86))
    d.rectangle([area[0] + 40, court_top + 16, area[0] + 42, court_top + 18], fill=rally)
    d.rectangle([name[0], name[1], name[0] + name[2] - 1, name[1] + name[3] - 1], fill=(28, 30, 38))
    label = "< Pong + clock >"
    d.text((name[0] + name[2] / 2 - d.textlength(label, font=F2) / 2, name[1] + 1), label,
           font=F2, fill=(236, 236, 242))
    d.text((8, 196), "Saver at 300s, screen off at 360s.", font=F1, fill=MUTED)
    d.text((8, 212), "A touch lights the screen; hold to go back.",
           font=F1, fill=MUTED)
    return im


def rally_colour(i):
    return [(80, 180, 255), (80, 240, 160), (255, 226, 90),
            (255, 160, 60), (255, 96, 96), (220, 120, 255)][i % 6]


# ---- ClockArt: figures and the flip clock --------------------------------
# The same strokes as src/ui/ClockArt.cpp, on its 60 x 100 grid.
CLOCK_FIGURES = {
    0: [("A", 30, 50, 30, 50, 0, 360)],
    1: [("M", 14, 22), ("L", 36, 0), ("L", 36, 100)],
    2: [("A", 30, 29, 29, 29, 185, 400), ("L", 0, 100), ("L", 60, 100)],
    3: [("A", 30, 25, 27, 25, 205, 450), ("A", 30, 75, 30, 25, 270, 515)],
    4: [("M", 46, 100), ("L", 46, 0), ("L", 0, 70), ("L", 60, 70)],
    5: [("M", 56, 0), ("L", 9, 0), ("L", 4, 45), ("A", 30, 69, 30, 31, 222, 500)],
    6: [("A", 30, 70, 30, 30, 0, 360), ("A", 62, 70, 62, 70, 180, 253)],
    7: [("M", 0, 0), ("L", 60, 0), ("L", 20, 100)],
    8: [("A", 30, 24, 25, 24, 0, 360), ("A", 30, 74, 30, 26, 0, 360)],
}


def clock_digit(d, x, y, w, h, digit, ink):
    """ClockArt::drawDigit: the centre line stroked with a broad nib --
    full weight upright, two thirds across."""
    if digit is None or digit < 0:
        return
    turned = digit == 9
    strokes = CLOCK_FIGURES[6 if turned else digit]
    weight = max(2.0, min(w * 0.24, h * 0.13))
    x0, y0 = x + weight / 2, y + weight / 2
    sx, sy = (w - weight) / 60.0, (h - weight) / 100.0
    pos = [0.0, 0.0]

    def place(gx, gy):
        if turned:
            gx, gy = 60 - gx, 100 - gy
        return x0 + gx * sx, y0 + gy * sy

    def seg(a, b):
        dx, dy = b[0] - a[0], b[1] - a[1]
        ln = math.hypot(dx, dy)
        up = abs(dy) / ln if ln else 1.0
        r = weight * (0.66 + 0.34 * up) / 2
        if ln:
            nx, ny = -dy / ln * r, dx / ln * r
            d.polygon([(a[0] + nx, a[1] + ny), (a[0] - nx, a[1] - ny),
                       (b[0] - nx, b[1] - ny), (b[0] + nx, b[1] + ny)], fill=ink)
        d.ellipse([b[0] - r, b[1] - r, b[0] + r, b[1] + r], fill=ink)

    for st in strokes:
        if st[0] == "M":
            pos = list(place(st[1], st[2]))
            seg(pos, pos)
        elif st[0] == "L":
            nxt = place(st[1], st[2])
            seg(pos, nxt)
            pos = list(nxt)
        else:
            _, cx, cy, rx, ry, a0, a1 = st
            n = max(10, int(abs(a1 - a0) / 360 * 6.2832 * max(rx * sx, ry * sy) / max(1.5, weight * 0.6)))
            for i in range(n + 1):
                t = math.radians(a0 + (a1 - a0) * i / n)
                nxt = place(cx + rx * math.cos(t), cy + ry * math.sin(t))
                if i:
                    seg(pos, nxt)
                pos = list(nxt)


def clock_figure_paths(digit):
    """A figure's centre lines as point lists, from CLOCK_FIGURES."""
    turned = digit == 9
    strokes = CLOCK_FIGURES[6 if turned else digit]
    paths, cur = [], []
    for st in strokes:
        if st[0] == "M":
            if len(cur) > 1:
                paths.append(cur)
            cur = [(st[1], st[2])]
        elif st[0] == "L":
            cur.append((st[1], st[2]))
        else:
            if len(cur) > 1:
                paths.append(cur)
            _, cx, cy, rx, ry, a0, a1 = st
            n = 40
            cur = [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
                    cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
            paths.append(cur)
            cur = [cur[-1]]
    if len(cur) > 1:
        paths.append(cur)
    if turned:
        paths = [[(60 - x, 100 - y) for x, y in pth] for pth in paths]
    return paths


def clock_digit_line(d, x, y, w, h, digit, ink, weight):
    """ClockArt::drawGlyph with a line weight: the figure as ONE even line."""
    sx, sy = (w - weight) / 60.0, (h - weight) / 100.0
    r = weight / 2
    for pth in clock_figure_paths(digit):
        pts = [(x + r + px * sx, y + r + py * sy) for px, py in pth]
        d.line(pts, fill=ink, width=max(1, int(round(weight))))
        for qx, qy in pts:
            d.ellipse([qx - r, qy - r, qx + r, qy + r], fill=ink)


def flip_clock(d, cx, y, width, max_h, hms, ground, card, ink, dim):
    """ClockArt::FlipClock, DRAWN IN LINES like the mark: one outlined card
    per digit, HH:MM:SS with the hours' leading zero, a pair 0.05 apart, a
    colon of 0.22 between pairs, a short notch in from each side at the
    hinge, each figure one even line; a small outlined AM/PM card -- the
    whole group centred on cx. `card` is unused: a line card is the ground
    inside an outline. Returns the group's box."""
    hour24, minute, second = hms
    per_h = 6 * 0.68 + 3 * 0.05 + 2 * 0.22 + 0.08 + 0.70
    card_h = min(max_h, int(width / per_h))
    card_w = card_h * 68 // 100
    pair_gap = max(1, card_h * 5 // 100)
    colon = max(6, card_h * 22 // 100)
    pair_w = 2 * card_w + pair_gap
    total = 3 * pair_w + 2 * colon
    small_h = max(12, card_h * 42 // 100)
    small_w = card_h * 70 // 100
    small_gap = max(3, card_h * 8 // 100)
    x0 = cx - (total + small_gap + small_w) // 2
    hour12 = hour24 % 12 or 12
    digits = [hour12 // 10, hour12 % 10, minute // 10, minute % 10, second // 10, second % 10]
    t = max(1, int(card_h * 0.045 + 0.5))
    rad = max(2, card_h * 16 // 100)
    hinge = y + card_h // 2
    dh = card_h * 54 // 100
    dw = dh * 58 // 100
    top = y + (card_h - dh) // 2
    lw = max(1.4, card_h * 0.065)
    for i, digit in enumerate(digits):
        pair, unit = divmod(i, 2)
        x = x0 + pair * (pair_w + colon) + unit * (card_w + pair_gap)
        d.rounded_rectangle([x, y, x + card_w - 1, y + card_h - 1], rad, outline=ink, width=t)
        clock_digit_line(d, x + (card_w - dw) // 2, top, dw, dh, digit, ink, lw)
        notch = max(2, card_w * 9 // 100)
        d.rectangle([x + t, hinge - t // 2, x + t + notch - 1, hinge - t // 2 + t - 1], fill=ink)
        d.rectangle([x + card_w - t - notch, hinge - t // 2, x + card_w - t - 1, hinge - t // 2 + t - 1],
                    fill=ink)
        if unit == 1 and pair < 2:
            dot = max(2, card_h * 9 // 100)
            gx = x + card_w + (colon - dot) // 2
            for fy in (card_h // 3, card_h * 2 // 3):
                d.ellipse([gx, y + fy - dot // 2, gx + dot, y + fy - dot // 2 + dot], fill=ink)
    sx = x0 + total + small_gap
    d.rounded_rectangle([sx, y, sx + small_w - 1, y + small_h - 1], max(2, small_h * 16 // 100),
                        outline=ink, width=t)
    word = "PM" if hour24 >= 12 else "AM"
    d.text((sx + small_w / 2 - d.textlength(word, font=F1) / 2, y + small_h / 2 - 6), word,
           font=F1, fill=ink)
    return (x0, y, sx + small_w - x0, card_h)


def wakelock(w=W, h=H):
    """The unlock screen the saver and panel sleep hand you, from lockLayout()
    in AppRuntimeLock.cpp: top down the mark, the clock, "Locked" (and the
    hint on a panel 300 or more tall), the button and its bar, the footer 8px
    from the bottom -- the gap above the mark and between each the same. The
    mark is the largest that leaves gaps of 6 or more; the clock is no wider
    than twice it, never under 150. The battery is top right.

    The mock cannot prove the device: PIL has its own font metrics and clips
    nothing, where TFT_eSPI drops characters at the viewport edge.
    """
    im = Image.new("RGB", (w, h), BG); d = ImageDraw.Draw(im)
    W, H = w, h
    tall = H >= 300
    text_max = W - 16
    footer_y = H - 8 - 8
    bw = min(200, W - 48)
    bh = 58 if tall else 40
    locked_h = 26 + (16 if tall else 0)
    button_h = bh + 18
    per_h = 6 * 0.68 + 3 * 0.05 + 2 * 0.22 + 0.08 + 0.70
    for mark in ("BADGE", "BADGE_MID", "WORD"):
        mw, mh = _logo_mask(mark)[0], _logo_mask(mark)[1]
        clock_w = max(150, min(mw * 2, W - 40, 300))
        ch = clock_w * 100 // 540
        gap = (H - 8 - (mh + ch + locked_h + button_h + 8)) // 5
        if gap >= 6:
            break
    gap = max(6, gap)
    y = gap
    _draw_logo(d, W // 2, y + mh // 2, TEXT, mark)
    y += mh + gap
    flip_clock(d, W // 2, y, clock_w, 80, (16, 42, 7), BG, PANEL, TEXT, MUTED)
    y += int(clock_w / per_h) + gap
    batt_w = battery_width()
    battery_badge(d, W - 10 - batt_w // 2, 16, bg=BG)
    glyph, gg = 24, 8
    locked_w = d.textlength("Locked", font=F4)
    group_x = W / 2 - (glyph + gg + locked_w) / 2
    lock_icon(d, (int(group_x), y, glyph, glyph), MUTED, BG)
    d.text((group_x + glyph + gg, y), "Locked", font=F4, fill=TEXT)
    if tall:
        centered_fitted(d, "Press and hold the button", W / 2, y + 28, text_max, F1, MUTED)
    y += locked_h + gap
    btn = ((W - bw) // 2, y, bw, bh)
    button(d, btn, "Hold to unlock", fill=ACCENT, tc=on_fill(ACCENT))
    bar_y = y + bh + 8
    d.rounded_rectangle([btn[0], bar_y, btn[0] + bw - 1, bar_y + 9], 4, outline=OUTLINE)
    d.rectangle([btn[0] + 2, bar_y + 2, btn[0] + 2 + (bw - 4) * 62 // 100, bar_y + 7], fill=SUCCESS)
    footer = next((t for t in ("Nothing under here can be touched yet",
                               "Nothing under here can be touched",
                               "Nothing below can be touched",
                               "Nothing below is live")
                   if d.textlength(t, font=F1) <= text_max),
                  "Nothing below is live")
    d.text((W / 2 - d.textlength(footer, font=F1) / 2, footer_y), footer, font=F1, fill=MUTED)
    return im


def wakelock_tall():
    """The same screen on the portrait panel, where the footer is tightest."""
    return wakelock(240, 320)


def settings_sound(sound_set=None):
    """Settings tab: the mute switch and the volume, with the two test buttons.

    With `sound_set`, as Linux and Android draw it: "Say hello" beside the
    mute switch, and soundSetRow() under the volume -- the set before, its
    name, which plays a sample, and the one after.

    Geometry from muteRect() / volumeRect() / testCueRect() / testVoiceRect(). This tab does NOT use the shared four-row grid -- it has
    a caption line and two footnotes, which does
    not fit a 34px pitch -- so it measures its own bands, each from the one
    above, and this reproduces that arithmetic rather than restating its
    output:

        rowH  = gridRowHeight()  = (240 - 36 - 8 - 58) // 4 - 4  = 30
        mute  = 58, rowH
        track = mute.bottom + 4 + 12 (the caption), 32
        tests = track.bottom + 4, rowH
        foot  = tests.bottom + 8, then +16

    The literals that were here once -- 58 / 104 / 148 -- came from a comment
    describing a pitch of ~45 and had drifted. Because this file had copied
    them, the picture and the panel were never compared to each other, which
    is how the caption came to be printed across the bottom of the mute button
    on every console without anything noticing.
    """
    im, d = blank(); topbar(d, "Settings")
    settings_tabs(d, 3)
    h = (240 - 36 - 8 - 58) // 4 - 4          # gridRowHeight()
    mute_y = 58
    track_y = mute_y + h + 4 + 12              # SOUND_GAP + SOUND_CAPTION_H
    tests_y = track_y + 32 + 4
    if sound_set:
        button(d, (8, mute_y, 144, h), "Sound: On")
        button(d, (164, mute_y, 144, h), "Say hello", ACCENT, on_fill(ACCENT))
    else:
        button(d, (8, mute_y, 304, h), "Sound: On")
    d.text((8, track_y - 12), "Volume", font=F1, fill=MUTED)
    d.text((312 - d.textlength("70%", font=F1), track_y - 12), "70%",
           font=F1, fill=MUTED)
    settings_level(d, (8, track_y, 304, 32), 70 / 85)   # value / AUDIO_VOLUME_MAX
    if sound_set:                               # SOUND_STEP_W 44, SETTINGS_GAP 12
        button(d, (8, tests_y, 44, h), "<")
        button(d, (64, tests_y, 192, h), "Sound set: " + sound_set, ACCENT, on_fill(ACCENT))
        button(d, (268, tests_y, 44, h), ">")
    else:
        button(d, (8, tests_y, 144, h), "Test sound", ACCENT, on_fill(ACCENT))
        button(d, (164, tests_y, 144, h), "Say hello", ACCENT, on_fill(ACCENT))
    foot = tests_y + h + 8
    d.text((8, foot), "Volume is capped for young ears.", font=F1, fill=MUTED)
    d.text((8, foot + 16), "Every sound is made by the device, not a file.",
           font=F1, fill=MUTED)
    return im


def settings_sound_sets():
    """The Sound tab of a console that carries more than one set of sounds."""
    return settings_sound("Bubbles")


def settings_admin():
    """Settings tab: the PIN that guards this screen, setting up again, the
    tour, and touch calibration.

    Geometry follows the rects at the top of SettingsPin.cpp. The Recalibrate
    row is drawn because this mock-up stands for the resistive boards; a
    capacitive panel has nothing to fit and the firmware puts a line of text
    there instead."""
    im, d = blank(); topbar(d, "Settings")
    settings_tabs(d, 4)
    button(d, (8, 58, 304, 30), "Change admin PIN")
    d.text((8, 93), "The PIN guards the admin profile. It", font=F1, fill=MUTED)
    d.text((8, 105), "is still 0000 -- change it.", font=F1, fill=MUTED)
    d.text((8, 120), "Admin profile: Admin", font=F1, fill=MUTED)
    button(d, (8, 140, 148, 30), "Set up again")
    button(d, (164, 140, 148, 30), "Take the tour")
    button(d, (8, 176, 304, 30), "Recalibrate touch")
    lab = "The PIN is entered twice, and must match."
    d.text((160 - d.textlength(lab, font=F1) / 2, 220), lab, font=F1, fill=MUTED)
    return im


def _pin_pad(d, heading, filled):
    """Mirrors the shared 3x4 PIN pad: rows 0-2 are 1-9, row 3 is DEL / 0 / OK.

    Geometry follows pinKeyRect(): derived from the panel size so every row
    lands above the bottom edge."""
    lab_w = d.textlength(heading, font=F2)
    d.text((160 - lab_w / 2, 38), heading, font=F2, fill=TEXT)

    # Four dots, filled from the left as digits arrive. Masked, never digits.
    pitch = 26
    x0 = 160 - (pitch * 3) // 2
    for i in range(4):
        cx = x0 + i * pitch
        fill = SUCCESS if i < filled else PANEL
        d.ellipse([cx - 7, 74 - 7, cx + 7, 74 + 7], fill=fill, outline=OUTLINE)

    top, bottom = 92, 240 - 6
    pitch_y = (bottom - top) // 4
    key_h = pitch_y - 5
    key_w = min(70, (320 - 40) // 3 - 8)
    pitch_x = key_w + 8
    left = (320 - (pitch_x * 2 + key_w)) // 2

    for row in range(4):
        for col in range(3):
            x = left + col * pitch_x
            y = top + row * pitch_y
            if row < 3:
                lab, fill = str(row * 3 + col + 1), PANEL
            elif col == 0:
                lab, fill = "DEL", key_fill(ERROR)
            elif col == 1:
                lab, fill = "0", PANEL
            else:
                lab, fill = "OK", key_fill(SUCCESS)
            d.rounded_rectangle([x, y, x + key_w, y + key_h], 4,
                                fill=fill, outline=OUTLINE)
            d.text((x + key_w / 2 - d.textlength(lab, font=F2) / 2,
                    y + key_h / 2 - 7), lab, font=F2, fill=ink_for(fill))


def settings_pin():
    """Setting a new admin PIN: entered twice, saved only if both match."""
    im, d = blank(); topbar(d, "Settings")
    button(d, (6, 6, 52, 22), "Back", f=F1)
    _pin_pad(d, "Enter new PIN", 2)
    return im


def profiles_pin():
    """The PIN asked for on the way into the admin profile."""
    im, d = blank()
    button(d, (6, 6, 52, 22), "Back", f=F1)
    _pin_pad(d, "Enter Admin PIN", 3)
    return im


def profiles_look(given=True):
    """Profiles -> a player -> Theme and saver (ProfileLook.cpp): a caption, a
    < name > row each for the theme and the saver, and the saver running in a
    box under them, no wider than a panel's shape. The administrator gives
    one or leaves the console's, which is muted and says so."""
    im, d = blank()
    lab = "Ada"
    d.text((W / 2 - d.textlength(lab, font=F4) / 2, 8), lab, font=F4, fill=TEXT)
    button(d, (W - 72, 4, 64, 24), _say("Back"), f=F2)
    margin, arrow, row_h, cap_y, pitch, cap_to_row = 8, 40, 28, 40, 44, 10
    rows = ((_say("Theme"), "Dark") if not given else (_say("Theme"), "Ocean"),
            (_say("Screen saver"), _say("Flip clock")))
    for i, (cap, name) in enumerate(rows):
        if not given:
            cap = _say("Theme: the console's") if i == 0 else _say("Screen saver: the console's")
        cy = cap_y + i * pitch
        _centred(d, cap, W // 2, cy + 4, F1, MUTED)
        y = cy + cap_to_row
        button(d, (margin, y, arrow, row_h), "<")
        button(d, (W - margin - arrow, y, arrow, row_h), ">")
        r = (margin + arrow + 4, y, W - 2 * (margin + arrow + 4), row_h)
        d.rectangle([r[0], r[1], r[0] + r[2] - 1, r[1] + r[3] - 1], fill=SURFACE, outline=OUTLINE)
        _centred(d, name, r[0] + r[2] // 2, r[1] + r[3] // 2, F2, TEXT if given else MUTED)
    top = cap_y + pitch + cap_to_row + row_h + 10
    bh = H - margin - top
    bw = min(W - 2 * margin, bh * 4 // 3)
    bx = (W - bw) // 2
    d.rectangle([bx, top, bx + bw - 1, top + bh - 1], fill=(0, 0, 0))
    flip_clock(d, W // 2, top + bh // 2 - 14, bw - 24, bh // 2, (11, 20, 7), (0, 0, 0),
               SAVER_CARD, SAVER_INK, SAVER_DIM)
    return im


def profiles_look_console():
    """The same screen for a player left on the console's theme and saver."""
    return profiles_look(False)


def profiles_games(rows=(("Slide", 1), ("Odd One", 1), ("Shape Arith", 1),
                         ("Fingers", 0), ("Calendar", 1)), where="4/5"):
    """Per-player game visibility: Profiles -> Edit -> Games.

    This lived in a Settings tab once and the mock-up went on depicting that
    long after Settings stopped having one -- Settings holds Device, Power and
    Admin. Visibility is per player, so it belongs with the player. Geometry
    follows ProfileApp::gameCheckRect() and gamesBackRect()."""
    im, d = blank()
    lab = "Ada"
    d.text((W / 2 - d.textlength(lab, font=F4) / 2, 8), lab, font=F4, fill=TEXT)
    # gamesBackRect() is top-right, clear of the centred name and the hint.
    button(d, (W - 72, 4, 64, 24), "Back", f=F2)
    hint = "Tap to show or hide from launcher"
    d.text((W / 2 - d.textlength(hint, font=F1) / 2, 30), hint, font=F1, fill=MUTED)

    for i, (lab, on) in enumerate(rows):
        y = 62 + i * 29
        d.rounded_rectangle([8, y, 311, y + 26], 4, fill=SURFACE, outline=OUTLINE)
        d.rounded_rectangle([12, y + 6, 27, y + 21], 3, fill=SUCCESS if on else PANEL, outline=OUTLINE)
        if on: d.text((17, y + 9), "v", font=F1, fill=(0, 0, 0))
        d.text((36, y + 7), lab, font=F2, fill=TEXT)
    button(d, (8, 210, 92, 25), "Prev"); button(d, (212, 210, 92, 25), "Next")
    d.text((W / 2 - 10, 215), where, font=F2, fill=TEXT)
    return im


def network_time():
    im, d = blank(); topbar(d, "Wi-Fi")
    d.text((14, 34), "WI-FI", font=F1, fill=MUTED)
    d.line([(52, 41), (306, 41)], fill=OUTLINE)
    d.text((14, 44), "DextersLab", font=F2, fill=TEXT)
    wifi_badge(d, 296, 54, 3, BG)
    button(d, (14, 64, 140, 30), "Scan Wi-Fi", ACCENT, on_fill(ACCENT))
    button(d, (166, 64, 140, 30), "Forget")
    d.text((14, 102), "TIME", font=F1, fill=MUTED)
    d.line([(48, 109), (306, 109)], fill=OUTLINE)
    stamp = "Tue Aug 11 2026  12:41A"
    d.text((14, 114), stamp, font=F2, fill=TEXT)
    sync_badge(d, int(14 + d.textlength(stamp, font=F2) + 12), 122, True, BG)
    button(d, (14, 132, 140, 30), "Auto time: On", GREEN, WHITE)
    button(d, (166, 132, 140, 30), "US Central")
    button(d, (14, 172, 140, 30), "Sync now", GREEN, WHITE)
    button(d, (166, 172, 140, 30), "Back")
    d.text((W / 2 - d.textlength("Tap the zone to change it", font=F1) / 2, 210),
           "Tap the zone to change it", font=F1, fill=MUTED)
    return im


def timezone_picker():
    im, d = blank(); topbar(d, "Wi-Fi")
    d.text((8, 34), "Choose your time zone", font=F2, fill=TEXT)
    zones = ["UTC", "US Eastern", "US Central", "US Mountain", "US Arizona"]
    for i, z in enumerate(zones):
        y = 54 + i * 28
        sel = (z == "US Central")
        d.rounded_rectangle([8, y, 311, y + 25], 4, fill=ACCENT if sel else SURFACE, outline=OUTLINE)
        d.text((18, y + 6), z, font=F2, fill=WHITE if sel else TEXT)
    button(d, (8, 208, 90, 26), "Prev")
    button(d, (106, 208, 108, 26), "Cancel")
    button(d, (222, 208, 90, 26), "Next")
    return im


def _logo_mask(name="BADGE"):
    """One generated mark, read out of src/ui/LogoMask.cpp.

    Read rather than re-rasterised from the SVG: the point of a mock-up is to
    show what the firmware draws, and what the firmware draws is this table.
    `name` is BADGE, WORD or WORD_SMALL -- the same three Ui::Logo offers.
    """
    import re as _re
    src = (ROOT / "src" / "ui" / "LogoMask.cpp").read_text(encoding="utf-8")
    hdr = (ROOT / "src" / "ui" / "LogoMask.h").read_text(encoding="utf-8")
    w = int(_re.search(r"%s_WIDTH = (\d+)" % name, hdr).group(1))
    h = int(_re.search(r"%s_HEIGHT = (\d+)" % name, hdr).group(1))
    centre = int(_re.search(r"%s_CENTRE = (\d+)" % name, hdr).group(1))
    body = _re.search(r"%s_BITS\[[^\]]*\]\[[^\]]*\] = \{(.*?)\n\};" % name,
                      src, _re.S).group(1)
    rows = [[int(v, 16) for v in _re.findall(r"0x([0-9A-Fa-f]{2})", line)]
            for line in _re.findall(r"\{([^{}]*0x[^{}]*)\}", body)]
    assert len(rows) == h, "%s has %d rows, header says %d" % (name, len(rows), h)
    return w, h, rows, centre


def _draw_logo(d, cx, cy, colour, name="BADGE"):
    """Ui::drawLogo(): the ink of the mask, as horizontal runs.

    `cx` is the mark's OPTICAL centre, as in the firmware -- the trade mark
    sign hangs off the right, so centring the bitmap would sit the mark left
    of where it belongs.
    """
    w, h, rows, centre = _logo_mask(name)
    x0, y0 = cx - centre, cy - h // 2
    for y, row in enumerate(rows):
        run = None
        for x in range(w + 1):
            on = x < w and (row[x >> 3] >> (7 - (x & 7))) & 1
            if on and run is None:
                run = x
            elif not on and run is not None:
                d.rectangle([x0 + run, y0 + y, x0 + x - 1, y0 + y], fill=colour)
                run = None
    return w, h


SAVER_CARD, SAVER_INK, SAVER_DIM = (36, 38, 46), (242, 236, 222), (128, 132, 146)


def screensaver():
    """Mirrors BrainoApp::renderScreenSaver() in its default style, Pong +
    clock: the MARK at the top in a 60% shade of the rally colour, the flip
    clock along the bottom as far in from that edge as the mark is from the
    top, the battery in the top right corner, and a net between."""
    im = Image.new("RGB", (W, H), (0, 0, 0)); d = ImageDraw.Draw(im)
    rally = (255, 160, 60)
    mid_x = W // 2
    batt_w = battery_width()
    edge = max(6, H // 30)
    mark = "BADGE_MID" if H < 300 else "BADGE"
    mw, mh = _logo_mask(mark)[0], _logo_mask(mark)[1]
    clock_w = min(260, W - 2 * (batt_w + 22))
    per_h = 6 * 0.68 + 3 * 0.05 + 2 * 0.22 + 0.08 + 0.70
    ch = min(36, int(clock_w / per_h))
    ck = flip_clock(d, mid_x, H - edge - ch, clock_w, 36, (16, 42, 7), (0, 0, 0), SAVER_CARD,
                    SAVER_INK, SAVER_DIM)
    for y in range(0, H, 14):
        behind_mark = y + 8 > edge and y < edge + mh
        behind_clock = y + 8 > ck[1] and y < ck[1] + ck[3]
        if not behind_mark and not behind_clock:
            d.rectangle([mid_x - 1, y, mid_x, y + 8], fill=(40, 40, 40))
    _draw_logo(d, mid_x, edge + mh // 2, tuple(c * 60 // 100 for c in rally), mark)
    battery_badge(d, W - 10 - batt_w // 2, 14, 72, BG)
    d.rounded_rectangle([7, 70, 13, 110], 3, fill=rally)
    d.rounded_rectangle([307, 120, 313, 160], 3, fill=rally)
    d.rounded_rectangle([230, 130, 242, 142], 2, fill=rally)
    d.rounded_rectangle([233, 133, 239, 139], 1, fill=WHITE)
    return im


def screensaver_flip():
    """The Flip clock saver (engine/Savers.cpp): the whole mark at the top,
    the line flip clock under it, the date at the foot, with the same gap
    above, between and below; the battery in the corner."""
    im = Image.new("RGB", (W, H), (0, 0, 0)); d = ImageDraw.Draw(im)
    mark = "BADGE" if H >= 300 else "BADGE_MID"
    mw, mh, _, _ = _logo_mask(mark)
    width = max(150, min(W - 48, mw * 275 // 100))
    per_h = 6 * 0.68 + 3 * 0.05 + 2 * 0.22 + 0.08 + 0.70
    card_h = min(H // 3, int(width / per_h))
    gap = max(6, (H - mh - card_h - 16) // 4)
    dim = (110, 116, 130)
    _draw_logo(d, W // 2, gap + mh // 2, dim, mark)
    top = gap + mh + gap
    flip_clock(d, W // 2, top, width, H // 3, (16, 42, 7), (0, 0, 0), SAVER_CARD, SAVER_INK, SAVER_DIM)
    date = "Mon Nov 30 2026"
    d.text((W / 2 - d.textlength(date, font=F2) / 2, top + card_h + gap), date, font=F2, fill=dim)
    battery_badge(d, W - 10 - battery_width() // 2, 13, 72, BG)
    return im


# ---- Go --------------------------------------------------------------------
# Geometry from src/games/GoDrawArt.h and GoLayout.cpp: BX, BY, STEP and MARGIN for the 9x9
# board, and the panel rectangles derived from the board's box.
GO_BX, GO_BY, GO_STEP, GO_MARGIN = 5, 34, 23, 9
GO_BOX = 8 * GO_STEP + 2 * GO_MARGIN
GO_PX = GO_BX + GO_BOX + 4
GO_PW = W - GO_PX - 4
GO_WOOD, GO_GRID = (196, 152, 88), (92, 66, 34)
GO_BLACK, GO_BLACK_EDGE = (38, 38, 48), (96, 96, 112)
GO_WHITE, GO_WHITE_EDGE = (244, 241, 232), (150, 145, 132)
GO_HI, GO_MARK = (120, 230, 255), (247, 61, 82)


def _go_xy(r, c):
    return GO_BX + GO_MARGIN + c * GO_STEP, GO_BY + GO_MARGIN + r * GO_STEP


def _go_stone(d, x, y, rad, black, faded=False):
    fill = GO_BLACK if black else GO_WHITE
    edge = GO_BLACK_EDGE if black else GO_WHITE_EDGE
    if faded:
        fill = tuple((a + b) // 2 for a, b in zip(fill, GO_WOOD))
        edge = tuple((a + b) // 2 for a, b in zip(edge, GO_WOOD))
    else:
        d.ellipse([x - rad + 1, y - rad + 2, x + rad + 1, y + rad + 2],
                  fill=tuple(v * 55 // 100 for v in GO_WOOD))
    d.ellipse([x - rad, y - rad, x + rad, y + rad], fill=fill, outline=edge)
    if not faded:
        hr = max(1, rad // 4)
        hx, hy = x - rad // 3, y - rad // 3
        d.ellipse([hx - hr, hy - hr, hx + hr, hy + hr],
                  fill=shade(fill, 160) if black else (255, 255, 255))


def go(played=False):
    """Go, 9x9, against the computer under Area rules: a white stone in atari,
    Black's ghost on the point that takes it, and the panel saying so.

    The board is drawn as the device draws it -- wood, the grid, the five
    star points, stones at 46% of a step -- and every rectangle in the panel
    is the one GoLayout.cpp derives from the board's box."""
    im, d = blank(); topbar(d, "Go")
    d.rectangle([GO_BX, GO_BY, GO_BX + GO_BOX - 1, GO_BY + GO_BOX - 1], fill=GO_WOOD)
    for i in range(9):
        x0, y = _go_xy(i, 0); x1, _ = _go_xy(i, 8)
        d.line([(x0, y), (x1, y)], fill=GO_GRID)
        x, y0 = _go_xy(0, i); _, y1 = _go_xy(8, i)
        d.line([(x, y0), (x, y1)], fill=GO_GRID)
    for r, c in ((2, 2), (2, 6), (6, 2), (6, 6), (4, 4)):
        x, y = _go_xy(r, c)
        d.ellipse([x - 2, y - 2, x + 2, y + 2], fill=GO_GRID)
    black = [(2, 2), (2, 3), (3, 1), (4, 1), (5, 2), (6, 3), (6, 5), (5, 6), (4, 6),
             (3, 6), (2, 5), (1, 6)]
    white = [(3, 2), (4, 2), (4, 3), (5, 3), (5, 4), (3, 4), (2, 6), (1, 4), (6, 6)]
    if played:                                 # H7 played, the white stone taken
        black.append((2, 7))
        white.remove((2, 6))
    rad = GO_STEP * 46 // 100
    for r, c in black:
        _go_stone(d, *_go_xy(r, c), rad, True)
    for r, c in white:
        _go_stone(d, *_go_xy(r, c), rad, False)
    x, y = _go_xy(2, 7) if played else _go_xy(1, 6)   # the last move
    d.ellipse([x - rad // 2, y - rad // 2, x + rad // 2, y + rad // 2], outline=GO_MARK)
    if not played:
        x, y = _go_xy(2, 7)   # the ghost
        mixed = tuple((a + b) // 2 for a, b in zip(GO_BLACK, GO_WOOD))
        d.ellipse([x - rad, y - rad, x + rad, y + rad], fill=mixed, outline=GO_HI)
        for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            d.line([(x + dx * (rad + 1), y + dy * (rad + 1)), (x + dx * (rad + 4), y + dy * (rad + 4))],
                   fill=GO_HI)

    px, pw = GO_PX, GO_PW
    d.rounded_rectangle([px, 34, px + pw - 1, 55], 6, fill=SURFACE, outline=OUTLINE)
    _go_stone(d, px + 12, 45, 8, not played)
    d.text((px + 28, 45), "White" if played else "Your turn", font=F2, fill=TEXT, anchor="lm")
    d.text((px, 60), "Captured", font=F1, fill=MUTED)
    _go_stone(d, px + 10, 82, 8, True)
    d.text((px + 24, 82), "4" if played else "3", font=F4, fill=TEXT, anchor="lm")
    _go_stone(d, px + 58, 82, 8, False)
    d.text((px + 72, 82), "1", font=F4, fill=TEXT, anchor="lm")
    d.rounded_rectangle([px, 96, px + pw - 1, 129], 6, fill=SURFACE, outline=OUTLINE)
    d.text((px + 6, 101), "Thinking..." if played else "Tap again to play", font=F1, fill=MUTED)
    d.text((px + 6, 112), "You took 1" if played else "H7 takes 1", font=F2, fill=SUCCESS)
    button(d, (px, 136, pw, 26), "Pass")
    button(d, (px, 166, pw, 24), "Undo")
    button(d, (px, 194, pw, 26), "End game")
    return im


def go_lobby():
    """Go's lobby: the Rules and Level chips, then one console, the computer,
    and a console in the room offering a game. The Board chip appears only
    on a panel wide enough for 19x19, which the 2.8-inch is not."""
    im, d = blank(); topbar(d, "Go")
    chips = [("Rules", "Capture 1"), ("Level", "Easy")]
    cw = (W - 16 - 5) // 2
    for i, (label, value) in enumerate(chips):
        x = 8 + i * (cw + 5)
        d.rounded_rectangle([x, 36, x + cw - 1, 61], 6, fill=SURFACE, outline=OUTLINE)
        d.text((x + 7, 39), label, font=F1, fill=MUTED)
        d.text((x + 7, 48), value, font=F2, fill=TEXT)
        d.polygon([(x + cw - 16, 47), (x + cw - 8, 47), (x + cw - 12, 53)], fill=MUTED)
    rows = [("Pass and play", PANEL, TEXT), ("Play the computer", PANEL, TEXT),
            ("A4F2 invites you: Capture 1", SUCCESS, ink_for(SUCCESS)),
            ("B1C3 is asking 7E09", None, None)]
    for r, (label, fill, ink) in enumerate(rows):
        if fill is None:
            plain_row(d, (8, 70 + r * 36, W - 16, 31), label)
        else:
            button(d, (8, 70 + r * 36, W - 16, 31), label, fill=fill, tc=ink)
    d.text((W // 2, H - 4), "Moves travel by Bluetooth. Anyone near hears them.",
           font=F1, fill=MUTED, anchor="ms")
    return im


def chess_lobby():
    """Chess's lobby: the Level and colour chips, then one console, the
    computer, and whichever peers fit.

    Geometry from ChessGame::lobbyChipRect() and lobbyRowRect(): chips at
    TOP_BAR_H + 6, 26 tall, two across the width with a 6px gap; rows start 8
    below them at 30 tall on a 36 pitch. How many rows there are is MEASURED on
    the device -- lobbyRowCount() stops above the footnote -- which on a 240
    panel is four, so two peers are offered and the rest are not. The Nearby
    app remains the place that lists everything in range.
    """
    im, d = blank(); topbar(d, "Chess")
    chips = [("Level", "Easy"), ("You play", "White")]
    cw = (W - 20 - 6) // 2
    for i, (label, value) in enumerate(chips):
        x = 10 + i * (cw + 6)
        d.rounded_rectangle([x, 36, x + cw - 1, 61], 6, fill=SURFACE, outline=OUTLINE)
        d.text((x + 7, 39), label, font=F1, fill=MUTED)
        d.text((x + 7, 48), value, font=F2, fill=TEXT)
        d.polygon([(x + cw - 16, 47), (x + cw - 8, 47), (x + cw - 12, 53)], fill=MUTED)
    rows = [("Pass and play", PANEL, TEXT), ("Play the computer", PANEL, TEXT),
            ("A4F2 invites you", SUCCESS, ink_for(SUCCESS)), ("Play B1C3", SURFACE, TEXT)]
    for r, (label, fill, ink) in enumerate(rows):
        button(d, (10, 70 + r * 36, W - 20, 30), label, fill=fill, tc=ink)
    d.text((W // 2, H - 6), "Moves travel by Bluetooth. Anyone near hears them.",
           font=F1, fill=MUTED, anchor="ms")
    return im


SCREENS = [
    ("launcher-wide", launcher_wide, "Home screen, Wide layout"),
    ("launcher-tall", launcher_tall, "Home screen, Tall layout"),
    ("launcher-tall-dense", launcher_tall_dense, "Home screen, Tall layout on the 4-inch board"),
    ("flags-country", flags_country, "Flags: name the country"),
    ("flags-capital", flags_capital, "Flags: capital-city bonus"),
    ("states", states, "US States: name the capital"),
    ("stateflags", stateflags, "State Flags: name the state"),
    ("statemaps", statemaps, "State Maps: name the outline"),
    ("trace", trace, "Trace: uppercase and digits"),
    ("trace-lower", trace_lower, "Trace: lowercase letters"),
    ("trace-words", trace_words, "Trace: printed words"),
    ("trace-hand", trace_hand, "Trace: which hand do you use?"),
    ("trace-both", trace_both, "Trace, both sides: a copy beside either hand"),
    ("trace-tall", trace_tall, "Trace held upright"),
    ("trace-hand-tall", trace_hand_tall, "Trace held upright: which hand do you use?"),
    ("fingers-count", fingers_count, "Finger Counting: count them"),
    ("fingers-show", fingers_show, "Finger Counting: show me N"),
    ("cinnamon", cinnamon, "Cinnamon Says"),
    ("settings-device", settings_device, "Settings: device"),
    ("settings-device-180", settings_device_180, "Settings: the screen turned half a turn"),
    ("settings-nearby", settings_nearby, "Settings: other consoles nearby"),
    ("settings-power", settings_power, "Settings: power and sleep"),
    ("settings-sound", settings_sound, "Settings: sound and volume"),
    ("settings-admin", settings_admin, "Settings: the admin PIN"),
    ("settings-pin", settings_pin, "Settings: setting a new admin PIN"),
    ("profiles-pin", profiles_pin, "Profiles: the admin PIN prompt"),
    ("profiles-games", profiles_games, "Profiles: which games a player sees"),
    ("profiles-look", profiles_look, "Profiles: a player's own theme and screen saver"),
    ("profiles-look-console", profiles_look_console,
     "Profiles: a player left on the console's theme and screen saver"),
    ("network-time", network_time, "Network & Time"),
    ("timezone", timezone_picker, "Time zone picker"),
    ("screensaver", screensaver, "Pong screen saver"),
    ("wakelock-tall", wakelock_tall, "Hold to unlock, Tall layout"),
    ("wakelock", wakelock, "Hold to unlock, after the saver or sleep"),
    ("screensaver-flip", screensaver_flip, "The Flip clock screen saver"),
]


# ------------------------------------------------------- remaining 23 games
# Geometry below is taken from each game's own Rect helpers in src/games/.

def tictactoe(marks=None, status="X turn"):
    im, d = blank(); topbar(d, "Tic-Tac-Toe")
    d.text((10, 36), status, font=F2, fill=TEXT)
    bx, by, bw = 76, 68, 168
    cell = bw // 3
    d.rectangle([bx, by, bx + bw, by + bw], outline=OUTLINE)
    for i in range(1, 3):
        d.line([(bx + i * cell, by), (bx + i * cell, by + bw)], fill=OUTLINE)
        d.line([(bx, by + i * cell), (bx + bw, by + i * cell)], fill=OUTLINE)
    marks = {0: "X", 4: "O", 8: "X", 2: "O"} if marks is None else marks
    for k, mk in marks.items():
        cx = bx + (k % 3) * cell + cell // 2
        cy = by + (k // 3) * cell + cell // 2
        col = (110, 200, 255) if mk == "X" else (255, 170, 90)
        if mk == "X":
            d.line([(cx - 16, cy - 16), (cx + 16, cy + 16)], fill=col, width=4)
            d.line([(cx + 16, cy - 16), (cx - 16, cy + 16)], fill=col, width=4)
        else:
            d.ellipse([cx - 17, cy - 17, cx + 17, cy + 17], outline=col, width=4)
    return im


# Mancala. Geometry is MancalaGame.cpp's constant block, rect for rect: the
# pits are PIT_X0 + col * (PIT_W + PIT_GAP), two rows at TOP_Y and BOTTOM_Y,
# the stores either side, the two message lines in the gap between the rows.
# The tray, the hollows and the beads are board art, fixed in every theme
# like Go's wood, so their colours are the C++ file's and not the palette's.
MANCALA_WOOD_FRAME, MANCALA_WOOD, MANCALA_SHEEN = (84, 50, 24), (140, 88, 46), (176, 120, 70)
MANCALA_HOLLOW, MANCALA_SHADE, MANCALA_RIM = (74, 42, 20), (52, 29, 12), (196, 140, 84)
MANCALA_CREAM, MANCALA_GOLD, MANCALA_GLOW = (252, 240, 216), (255, 206, 96), (120, 230, 255)
MANCALA_BEADS = [((222, 52, 72), (255, 176, 184)), ((44, 124, 232), (176, 212, 255)),
                 ((40, 180, 104), (176, 240, 196)), ((248, 182, 40), (255, 238, 168)),
                 ((156, 96, 226), (220, 196, 255))]


def _mancala_pit_rect(slot):
    bottom = slot < 6
    col = slot if bottom else 12 - slot
    return (53 + col * 36, 172 if bottom else 80, 34, 50)


def _mancala_bead(d, x, y, i):
    body, light = MANCALA_BEADS[i % 5]
    d.ellipse([x - 4, y - 4, x + 4, y + 4], fill=body)
    d.ellipse([x - 2, y - 2, x, y], fill=light)


def _mancala_hollow(d, r, ring=None):
    x, y, w, h = r
    if ring is not None:
        d.rounded_rectangle([x - 2, y - 2, x + w + 1, y + h + 1], 12, outline=ring, width=2)
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 10, fill=MANCALA_HOLLOW, outline=MANCALA_RIM)
    d.line([(x + 6, y + 2), (x + w - 7, y + 2)], fill=MANCALA_SHADE)
    d.rectangle([x + 5, y + 3, x + w - 6, y + 4], fill=MANCALA_SHADE)


def mancala(seeds=None, turn="Your turn", event="Last seed in the store: go again!",
            last=2, landed=None, two_player=False, hard=False, tally=(3, 1)):
    """Mancala against the computer, one move in: the bottom row is the
    player's, sown counter-clockwise into the store on the right. The gold
    ring is the pit the last move came from; a cyan one follows each seed
    while a move is being sown."""
    im, d = blank(); topbar(d, "Mancala")
    seeds = [4, 4, 0, 5, 5, 5, 1, 4, 4, 4, 4, 4, 4, 0] if seeds is None else seeds
    button(d, (6, 34, 52, 26), "New", ACCENT, on_fill(ACCENT))
    button(d, (62, 34, 84, 26), "2 players" if two_player else "1 player", SURFACE, TEXT)
    if not two_player:
        button(d, (150, 34, 56, 26), "Hard" if hard else "Easy", SURFACE, TEXT)
        d.text((314, 47), "Won %d  Lost %d" % tally, font=F1, fill=TEXT, anchor="rm")
    d.rounded_rectangle([4, 63, 4 + 312 - 1, 63 + 175 - 1], 14, fill=MANCALA_WOOD_FRAME)
    d.rounded_rectangle([6, 65, 6 + 308 - 1, 65 + 171 - 1], 12, fill=MANCALA_WOOD)
    d.line([(18, 65), (6 + 308 - 13, 65)], fill=MANCALA_SHEEN)
    for slot in range(14):
        n = seeds[slot]
        ring = MANCALA_GLOW if slot == landed else (MANCALA_GOLD if slot == last else None)
        if slot in (6, 13):
            r = (274 if slot == 6 else 10, 80, 36, 142)
            _mancala_hollow(d, r, ring)
            x, y, w, h = r
            mine = slot == 6
            who = ("P1" if mine else "P2") if two_player else ("You" if mine else "CPU")
            d.text((x + w // 2, y + 8), who, font=F1,
                   fill=MANCALA_GOLD if mine else MANCALA_CREAM, anchor="mt")
            for i in range(min(n, 21)):
                _mancala_bead(d, x + 8 + (i % 3) * 10, y + 26 + (i // 3) * 10, i)
            d.text((x + w // 2, y + h - 18), str(n), font=F4, fill=MANCALA_CREAM, anchor="mm")
            continue
        x, y, w, h = _mancala_pit_rect(slot)
        _mancala_hollow(d, (x, y, w, h), ring)
        if n <= 12:
            rows = (n + 2) // 3
            top = y + 3 + (h - rows * 10) // 2 + 5
            for i in range(n):
                in_row = min(3, n - (i // 3) * 3)
                left = x + w // 2 - (in_row - 1) * 5
                _mancala_bead(d, left + (i % 3) * 10, top + (i // 3) * 10, i)
        else:
            d.text((x + w // 2, y + h // 2 + 2), str(n), font=F4, fill=MANCALA_CREAM, anchor="mm")
        ly = y + h + 3 if slot < 6 else y - 3 - 11
        d.text((x + w // 2, ly + 2), str(n), font=F1, fill=MANCALA_CREAM, anchor="mt")
    d.text((160, 136), turn, font=F2, fill=MANCALA_CREAM, anchor="mt")
    d.text((160, 158), event, font=F1, fill=MANCALA_GOLD, anchor="mt")
    return im


def mancala_lobby():
    """Mancala's Nearby lobby: the mode button reads Nearby, then one row a
    console. Geometry from MancalaLayout.h: lobbyRowRect() is 308 wide at x 6,
    30 tall on a 36 pitch from y 70; a row that takes no press is flat, with
    no outline and no shadow."""
    im, d = blank(); topbar(d, "Mancala")
    button(d, (62, 34, 84, 26), "Nearby", SURFACE, TEXT)
    rows = [("A4F2 invites you", SUCCESS, on_fill(SUCCESS)), ("Play B1C3", PANEL, TEXT),
            ("7E09 is playing 3C2D", None, None)]
    for r, (label, fill, ink) in enumerate(rows):
        box = (6, 70 + r * 36, 308, 30)
        if fill is None:
            plain_row(d, box, label)
        else:
            button(d, box, label, fill=fill, tc=ink)
    d.text((W // 2, H - 6), "Moves travel by Bluetooth. Anyone near hears them.",
           font=F1, fill=MUTED, anchor="ms")
    return im



def memory(faces=None, pairs="Moves 3"):
    # The full board (levels 6-8), which keeps a best; below it the second
    # line names the level instead. Header text as MemoryGame draws it.
    im, d = blank(); topbar(d, "Memory Match")
    d.text((8, 32), pairs, font=F2, fill=TEXT)
    d.text((8, 48), "Best 18", font=F1, fill=TEXT)
    level_dots(d, W - 66, 40, 2)
    # MemoryGame::cardRect() for the 4x6 board: 41px cells, 4px gaps,
    # centred below GRID_TOP (the top bar plus 30).
    cols, rows, cell, gap = 6, 4, 41, 4
    gw = cols * cell + (cols - 1) * gap
    gh = rows * cell + (rows - 1) * gap
    sx, sy = (W - gw) // 2, 58 + (H - 58 - 4 - gh) // 2
    faces = {2: "A", 3: "A", 9: "F"} if faces is None else faces
    for i in range(cols * rows):
        x = sx + (i % cols) * (cell + gap)
        y = sy + (i // cols) * (cell + gap)
        if i in faces:
            # CARD_FRONT 0x39EF, with the ink Ui::onFill() picks against it.
            d.rounded_rectangle([x, y, x + cell, y + cell], 4, fill=(57, 61, 123), outline=OUTLINE)
            d.text((x + cell / 2 - 4, y + cell / 2 - 7), faces[i], font=F2, fill=(255, 255, 255))
        else:
            d.rounded_rectangle([x, y, x + cell, y + cell], 4, fill=BLUE, outline=OUTLINE)
            d.ellipse([x + 15, y + 15, x + cell - 15, y + cell - 15], outline=(150, 200, 240))
    return im


# ----------------------------------------------- the four-button quiz screens
#
# Math, Multiplication, Space and Roman are one layout with three question
# panels, so the geometry lives here once and each screen passes what differs.
# The rects are the ones in the C++ -- MathGame's PANEL_*/BUTTON_TOP block
# (Multiplication's MultiplicationCourse.h Screen block is the same) and SpaceGame's
# questionRect()/noteRect() -- because a mock-up that approximates a rectangle
# is a mock-up that cannot show you the rectangle is wrong.
#
# What it still cannot show is an ERASE. Nothing here has a clear rectangle at
# all, so an overlap between a panel and the strip below it -- which is exactly
# the defect Math carried until 5.12 -- is invisible in this file by
# construction. See docs/RENDER_AUDIT.md.

QUIZ_BTN_TOP, QUIZ_BTN_H = 144, 38
# These games' answer buttons are the same blue, green and red in every theme
# (BLUE, GREEN and RED at the top of MathGame.cpp and its kin), with white on
# the blue and black on the other two. They were drawn here in the theme's
# tile, which put white on Classic's light grey: a button no console draws.
QUIZ_BLUE, QUIZ_GREEN, QUIZ_RED = BLUE, SUCCESS, ERROR
QUIZ_INK = (0, 0, 0)


def _quiz_wrap(d, text, max_w, f):
    lines, line = [], ""
    for word in text.split():
        candidate = word if not line else line + " " + word
        if line and d.textlength(candidate, font=f) > max_w:
            lines.append(line)
            line = word
        else:
            line = candidate
    if line:
        lines.append(line)
    return lines


def _quiz_buttons(d, answers, correct, big=True):
    """`big` mirrors which pair of fonts the screen drops between.

    Math and Roman answer with a number or a numeral and start at font 4;
    Space answers with a word like "Carbon dioxide" and starts at font 2. Both
    fall one step when the label does not measure, which is the firmware's own
    rule -- TFT_eSPI cuts an overlong string at the viewport edge with no mark,
    and nothing in this file can show you that.
    """
    big_f, small_f = (F4, F2) if big else (F2, F1)
    for i, a in enumerate(answers):
        r = (18 + (i % 2) * 152, QUIZ_BTN_TOP + (i // 2) * 46, 132, QUIZ_BTN_H)
        ok = (a == correct)
        f = big_f if d.textlength(a, font=big_f) <= r[2] - 10 else small_f
        button(d, r, a, QUIZ_GREEN if ok else QUIZ_BLUE, QUIZ_INK if ok else WHITE, f)


def _quiz_header(d, left, left_small, right, right_small, goal=None):
    d.text((10, 34), left, font=F2, fill=TEXT)
    level_dots(d, 10 + d.textlength(left, font=F2) + 7, 43, goal)
    d.text((10, 52), left_small, font=F1, fill=TEXT)
    d.text((W - 10 - d.textlength(right, font=F2), 34), right, font=F2, fill=TEXT)
    d.text((W - 10 - d.textlength(right_small, font=F1), 52), right_small, font=F1, fill=TEXT)


def _quiz_panel_text(d, rect, text, f, line_h):
    """Wrapped and centred in the panel, the way drawQuestion() does it."""
    x, y, w, h = rect
    d.rounded_rectangle([x, y, x + w, y + h], 8, fill=PANEL, outline=OUTLINE)
    lines = _quiz_wrap(d, text, w - 16, f)
    ty = y + (h - len(lines) * line_h) // 2
    for line in lines:
        d.text((x + (w - d.textlength(line, font=f)) / 2, ty), line, font=f, fill=TEXT)
        ty += line_h


def _quiz_strip(d, text, fill):
    """The strip between the panel and the buttons, PROMPT_Y..BUTTON_TOP, one
    line of font 2 centred in it. Before an answer it is the prompt in the
    warning colour -- or, on the first question of a level just reached, that
    level's name in the same colour; after one it is the verdict."""
    d.text((W / 2 - d.textlength(text, font=F2) / 2, 128), text, font=F2, fill=read_on(fill, BG))


# What MathGame draws in the strip once the right button has been pressed.
QUIZ_RIGHT = "Correct - tap for next"


def math_game(eq="? + 29 = 96", answers=("57", "125", "67", "77"), correct="67",
              header=("Level 12", "Correct 6  1:12", "Streak 3", "Best 9 / 2:05"),
              prompt="Tap the answer", answered=False, goal=None):
    """Math: the plain sum. Panel is PANEL_Y..PANEL_Y+PANEL_H, prompt below it.

    The still is level 12, a missing number with the gap in front, and its
    wrong buttons are that level's own mistakes: 125 is the sign shown done
    (96 + 29), 57 and 77 are ten either side. `prompt` is the strip before an
    answer -- "Level 4: Cross ten" on the first question of a level just
    reached -- and `answered` puts the verdict there instead."""
    im, d = blank(); topbar(d, "Math")
    _quiz_header(d, *header, goal)
    if prompt == "Tap the answer":
        prompt = goal_words(goal, header[0])
    d.rounded_rectangle([26, 70, 294, 126], 8, fill=PANEL, outline=OUTLINE)
    d.text((W / 2 - d.textlength(eq, font=F4) / 2, 88), eq, font=F4, fill=TEXT)
    _quiz_strip(d, QUIZ_RIGHT if answered else prompt, SUCCESS if answered else WARN)
    _quiz_buttons(d, list(answers), correct)
    return im


def math_words(question="Nia has 21 shells and gives 8 away. How many are left?",
               answers=("23", "13", "27", "12"), correct="13",
               header=("Level 7", "Correct 11  2:40", "Streak 4", "Best 14 / 3:02"),
               answered=False, goal=3):
    """Math: the same sum as a word problem, wrapped into the same panel.

    Stories begin at level 4. This one is level 7, ones taken across a ten,
    and 27 is the mistake that level always offers: the smaller digit taken
    from the larger (8 - 1) and the borrowed ten never paid back."""
    im, d = blank(); topbar(d, "Math")
    _quiz_header(d, *header, goal)
    _quiz_panel_text(d, (26, 70, 268, 56), question, F2, 18)
    _quiz_strip(d, QUIZ_RIGHT if answered else goal_words(goal, header[0]), SUCCESS if answered else WARN)
    _quiz_buttons(d, list(answers), correct)
    return im


def notice_box(d, r, text):
    """Ui::drawNoticeBox: a notice in the title's place in the top bar, or
    where a screen without one puts it (src/ui/NoticePlace.h). The warning fill, the bell, and the words
    on one line or broken at a space onto two -- font 2 in the header's two
    rows, font 1 in the bar and the pager row."""
    x, y, w, h = r
    ink = on_fill(WARN)
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], radius=4, fill=WARN)
    cx, cy = x + 12, y + h // 2
    d.ellipse([cx - 5, cy - 6, cx + 5, cy + 4], fill=ink)
    d.rectangle([cx - 6, cy + 2, cx + 6, cy + 3], fill=ink)
    d.rectangle([cx - 1, cy + 5, cx + 1, cy + 6], fill=ink)
    font, half = (F2, 8) if h >= 34 else (F1, 5)
    tw = w - 30

    def width(s):
        # Font 1 advances exactly 6px a letter on the device and less here, so
        # it is counted, or the line would break where the panel's does not.
        return d.textlength(s, font=font) if font is F2 else 6 * len(s)

    lines = [text]
    if width(text) > tw:
        words = text.split(" ")
        for i in range(len(words) - 1, 0, -1):
            first = " ".join(words[:i])
            if width(first) <= tw:
                lines = [first, " ".join(words[i:])]
                break
    fh = 16 if font is F2 else 8
    ys = [cy - fh // 2] if len(lines) == 1 else [cy - half - fh // 2, cy + half + 1 - fh // 2]
    for line, ly in zip(lines, ys):
        d.text((x + 24, ly), line, font=font, fill=ink)


def launcher_nearby():
    """The launcher on a 480x320 panel in landscape (the 4-inch board; the
    Portal+ lays out at 640x360), as the administrator sees it with the beacon on and three
    consoles just come into range: this console's tag at the head of the top
    row, and ONE notice for all of them between Prev and Next, in the page
    number's place (NoticePlace::launcher(): the header's empty space is under
    120 wide here)."""
    w, h = 480, 320
    im = Image.new("RGB", (w, h), BG); d = ImageDraw.Draw(im)
    d.rectangle([0, 0, w - 1, 47], fill=SURFACE)
    d.line([(0, 47), (w, 47)], fill=shade(SURFACE, 60))
    launcher_header(d, w, tall=False, name="Admin", beacon=True, admin=True, tag="906E")
    cols3 = [BLUE, GREEN, RED]
    launcher_grid(d, w, h, False, 2, 3, lambda s, c, r: cols3[s % 3])
    button(d, (8, h - 28, 74, 24), "Prev"); button(d, (w - 82, h - 28, 74, 24), "Next")
    notice_box(d, (88, h - 30, w - 176, 28), "F343, 6417 and A53E are nearby")
    return im


def notice():
    """A notice, on Math: in the top bar, where the title was, over none of
    the controls and nothing of the game, which is the point of it being
    there. The words are the battery warning's own, and the battery is at a
    level that raises it."""
    im = math_game()
    topbar(ImageDraw.Draw(im), "Math", notice="Battery low - time to charge", battery=12)
    return im


def carry_on(title="Math"):
    """The runtime's question on the way back into a game that was left.

    The geometry is CarryOnScreen.cpp's layoutFor() on the 320x240 game canvas:
    210 rows under the top bar, the headline a sixth of the way down them, the
    sentence 4 under the headline's 30, and the two buttons 8 below the middle,
    each (320 - 2 * 18 - 20) / 2 wide and 46 high. Carry on is the filled one."""
    im, d = blank(); topbar(d, title)
    below = H - 30
    head_y = 30 + below // 6
    button_y = 30 + below // 2 + 8
    bw = (W - 2 * 18 - 20) // 2
    head = "Carry on?"
    d.text((W / 2 - d.textlength(head, font=F4) / 2, head_y + 5), head, font=F4, fill=TEXT)
    line = "Your game is where you left it."
    d.text((W / 2 - d.textlength(line, font=F2) / 2, head_y + 34), line, font=F2, fill=MUTED)
    button(d, (18, button_y, bw, 46), "Carry on", fill=ACCENT, tc=on_fill(ACCENT))
    button(d, (18 + bw + 20, button_y, bw, 46), "New game")
    return im


def compatibility(title="Trace", needs=(("Drawing with a finger", False), ("A fast screen", True)),
                  plays=("A touchscreen console", "A Raspberry Pi connected to a TV,",
                         "driven by a phone")):
    """What a dimmed tile opens, as the RG40XX V shows it: that the game is
    not played here, a table of what it needs with a heading over each column
    and this console's answer to each, and where the game does play
    (CompatibilityScreen.cpp).

    The geometry is that file's on the 320x240 game canvas: 4 under the top
    bar, then half a gap, the sentence, half a gap, the headings and a row for
    each need 20 high with their lines, a gap and the consoles a 16-row line
    each, or two for a long name, parted at its comma (`plays` is the lines); the gap is Compatibility::layout()'s, and OK is 120 by 36 centred
    above the bottom."""
    im, d = blank(); topbar(d, title)
    by, step, row = H - 8 - 3 - 36, 16, 20
    lines, rows = 2 + len(plays), 1 + len(needs)
    gap = min(10, max(0, (by - 4 - 34 - lines * step - rows * row) // 2))
    centre = lambda text, y, ink: d.text((W / 2 - d.textlength(text, font=F2) / 2, y), text, font=F2, fill=ink)
    y = 34 + gap // 2
    centre("%s cannot be played on this console." % title, y, TEXT)
    y += step + gap // 2
    d.text((14, y + 2), "This game needs", font=F2, fill=MUTED)
    head = "This console has it"
    d.text((W - 14 - d.textlength(head, font=F2), y + 2), head, font=F2, fill=MUTED)
    y += row
    d.rectangle((14, y - 2, W - 15, y - 1), fill=OUTLINE)
    word_x = W - 14 - max(d.textlength(word, font=F2) for word in ("Yes", "No"))
    for label, given in needs:
        ink = SUCCESS if given else ERROR
        x, mid = word_x - 14, y + row // 2
        d.text((14, y + 2), label, font=F2, fill=TEXT)
        d.text((word_x, y + 2), "Yes" if given else "No", font=F2, fill=ink)
        for a, b in ((((x + 1, mid), (x + 3, mid + 3)), ((x + 3, mid + 3), (x + 7, mid - 4))) if given else
                     (((x + 1, mid - 4), (x + 7, mid + 4)), ((x + 7, mid - 4), (x + 1, mid + 4)))):
            d.line((a, b), fill=ink, width=3)
        y += row
        d.line((14, y - 1, W - 15, y - 1), fill=OUTLINE)
    y += gap
    for line, colour in [("You can play it on:", MUTED)] + [(p, TEXT) for p in plays]:
        centre(line, y, colour)
        y += step
    button(d, ((W - 120) // 2, by, 120, 36), "OK", fill=ACCENT, tc=on_fill(ACCENT))
    return im


def expansions(games=(("Tap Square", True), ("Runaway", False), ("Spinner", None),
                      ("Keeper", True), ("Duel", True))):
    """Expansions: what the card that is in brought, and whether each game
    plays on this console (wasm/ExpansionsApp.cpp). Pressing a row opens the
    Compatibility screen for that game.

    The geometry is that file's constants on the live panel: rows from 6
    under the top bar, 37 high with 4 between, 8 in from each side, as many
    as fit above the pager (four on a 240px panel); the pager 74 by 26, 8 in
    from the bottom corners, with the page between. The titles are the
    examples in wasm/; which ones play is illustrative, and None is a game
    waiting for the administrator to give it to somebody. Who signed it stands
    under the name for the administrator, and no game is signed today
    (wasm/CardSign.h)."""
    im, d = blank(); topbar(d, "Expansions")
    margin, list_y, row_h, gap, pager_h, pager_w = 8, 30 + 6, 37, 4, 26, 74
    per_page = max(1, (H - list_y - pager_h - 2 * margin + gap) // (row_h + gap))
    for row, (title, plays) in enumerate(games[:per_page]):
        x, y, w = margin, list_y + row * (row_h + gap), W - 2 * margin
        d.rounded_rectangle([x, y, x + w - 1, y + row_h - 1], RADIUS, fill=PANEL, outline=OUTLINE)
        cy = y + row_h // 4 + 1 - F2.size / 2 - 1
        d.text((x + 8, cy), title, font=F2, fill=TEXT)
        d.text((x + 8, y + 3 * row_h // 4 - F2.size / 2 - 1), "Not signed by Braino", font=F2,
               fill=read_on(MUTED, PANEL))
        word, ink = {True: ("Plays here", SUCCESS), False: ("Not here", ERROR),
                     None: ("Waiting", WARN)}[plays]
        d.text((x + w - 8 - d.textlength(word, font=F2), cy), word, font=F2,
               fill=read_on(ink, PANEL))
    pages = (len(games) + per_page - 1) // per_page
    if pages > 1:
        py = H - margin - pager_h
        button(d, (margin, py, pager_w, pager_h), "Prev", SURFACE, MUTED)
        button(d, (W - margin - pager_w, py, pager_w, pager_h), "Next")
        where = "1/%d" % pages
        d.text((W / 2 - d.textlength(where, font=F2) / 2, py + pager_h / 2 - F2.size / 2 - 1),
               where, font=F2, fill=MUTED)
    return im


def _unsigned():
    """What is asked before such a game is given: the words in CardSign.h."""
    source = (ROOT / "src" / "wasm" / "CardSign.h").read_text(encoding="utf-8")
    said = source[source.index("warning()"):]
    return "".join(re.findall(r'"([^"]*)"', said[:said.index(";")]))


def give_card_game(w=W, h=H):
    """A tick in Profiles for a game from a card that Braino has not signed:
    the question before it is given (ProfileGive.cpp). Its name, the words of
    wasm/CardSign.h a third of the way down the room, and two buttons 34 high,
    8 from the edges and each other."""
    im, d = blank(w, h)
    _centred(d, "Tap Square", w // 2, 21, F4, TEXT)
    lines = _quiz_wrap(d, _unsigned(), w - 16, F2)
    by = h - 8 - 34
    y = 42 + max(0, (by - 8 - 42 - 18 * len(lines)) // 3)
    for line in lines:
        _centred(d, line, w // 2, y + 8, F2, TEXT)
        y += 18
    bw = (w - 24) // 2
    button(d, (8, by, bw, 34), "Not now", fill=ACCENT, tc=on_fill(ACCENT))
    button(d, (16 + bw, by, bw, 34), "Give it", fill=PANEL, tc=TEXT)
    return im


def card_no_picture(words="Picture not found"):
    """A game from a card whose picture could not be had: the console fills the
    picture's place itself (wasm/NoPicture.h) and the game goes on. The quiz
    round it is an example; the place is that file's geometry: the ground and
    an outline, the torn picture half as large as the place's shorter side, 48
    at the most, and the words 4 under it in font 2, all centred."""
    im, d = blank(); topbar(d, "Birds")
    d.rectangle([0, 30, W, H], fill=(0, 0, 0))
    x, y, w, h = 70, 40, 180, 108
    d.rectangle([x, y, x + w - 1, y + h - 1], fill=PANEL, outline=MUTED)
    air, line_h = 4, 16
    s = min(48, h // 2, h - 2 * air - line_h - air)
    top = y + (h - s - line_h - air) // 2
    sx, tall = x + (w - s) // 2, s * 3 // 4
    st, ln = top + (s - tall) // 2, s // 16 + 1
    d.rectangle([sx, st, sx + s - 1, st + tall - 1], fill=MUTED)
    foot = st + tall - ln - 1
    d.polygon([(sx + ln, foot), (sx + s // 5, st + tall // 2), (sx + s * 3 // 8 - 1, foot)], fill=PANEL)
    d.polygon([(sx + s * 5 // 8, foot), (sx + s * 4 // 5, st + tall * 3 // 5), (sx + s - 1 - ln, foot)], fill=PANEL)
    sun, cx, cy = s // 12 + 1, sx + s * 3 // 4, st + tall // 4 + 1
    d.ellipse([cx - sun, cy - sun, cx + sun, cy + sun], fill=PANEL)
    gap, turn = s // 9 + 1, s // 7 + 1
    at = sx + s // 2 - gap // 2 + turn // 2
    for row in range(tall):
        third = row * 3 // tall
        step = (row * 3 - third * tall) * turn // tall
        left = at - turn + step if third & 1 else at - step
        d.line([left, st + row, left + gap - 1, st + row], fill=PANEL)
    d.text((x + w / 2 - d.textlength(words, font=F2) / 2, top + s + air), words, font=F2, fill=TEXT)
    for i, name in enumerate(("Robin", "Heron", "Swift", "Finch")):
        button(d, (12 + (i % 2) * 150, 160 + (i // 2) * 38, 146, 32), name)
    return im


def game_splash(app=None, progress=0.4):
    """The card a game opens with (SplashScreen.cpp's layoutFor()) on the
    320x240 game canvas: the top bar, then -- with one gap above, between and
    below -- the launcher icon doubled on a 44*2 tile of fill tileFill(index
    % 3), the title at font 4, the subtitle at font 2 six under it, the bar
    and "Tap to start". Everything on it is the game's AppMetadata."""
    if app is None:
        from app_registry_parser import playable_apps
        app = next(a for a in playable_apps() if a.id == "chess")
    im, d = blank(); topbar(d, app.title)
    scale, tile = 2, 88
    text_h = 26 + 6 + 16 + 6 + 8 + 16
    gap = max(4, (H - 30 - tile - text_h) // 6)
    cx = (W // 2) // scale * scale
    ty = 30 + gap
    fill = (BLUE, GREEN, RED)[app.index % 3]
    d.rounded_rectangle([cx - tile // 2, ty, cx + tile // 2 - 1, ty + tile - 1], tile // 8, fill=fill)
    icon = Image.new("RGBA", (44, 44), (0, 0, 0, 0))
    launcher_icon(ImageDraw.Draw(icon), app.icon, 22, 22, fill)
    icon = icon.resize((88, 88), Image.LANCZOS)
    im.paste(icon, (cx - 44, ty + tile // 2 - 44), icon)
    y = ty + tile + gap
    for text, big, small, ink, h in ((app.title, F4, F2, TEXT, 26 + 6),
                                     (app.subtitle, F2, F1, MUTED, 16 + gap)):
        font = big if d.textlength(text, font=big) <= W - 16 else small
        d.text((cx - d.textlength(text, font=font) / 2, y), text, font=font, fill=ink)
        y += h
    bw = min(200, W - 80)
    bx = (W - bw) // 2
    d.rounded_rectangle([bx, y, bx + bw - 1, y + 5], 3, fill=SURFACE, outline=OUTLINE)
    d.rounded_rectangle([bx, y, bx + max(6, int(bw * progress)) - 1, y + 5], 3, fill=ACCENT)
    y += 6 + gap
    # drawHintRow(): the game's own version, a dot, then the hint, centred
    # as one row (issue 191); the hint alone for a card game that says none.
    hint, said = "Tap to start", "Version %d" % app.version
    vw, hw = int(d.textlength(said, font=F1)) + 12 if app.version else 0, int(d.textlength(hint, font=F1))
    x0 = int(cx - (vw + hw) // 2)
    if app.version:
        d.text((x0, y), said, font=F1, fill=MUTED)
        dot_x, dot_y = x0 + vw - 6, y + 8 // 2 - 1
        d.ellipse([dot_x - 1, dot_y - 1, dot_x + 1, dot_y + 1], fill=MUTED)
    d.text((x0 + vw, y), hint, font=F1, fill=MUTED)
    y += 8 + gap
    # drawFooter(): the small wordmark, a drawn five-row TM level with its
    # top, a drawn copyright sign and the holder, as one centred muted row.
    mw, mh, _, centre = _logo_mask("WORD_SMALL")
    holder = COPYRIGHT_SHORT[4:] if COPYRIGHT_SHORT.startswith("(C) ") else COPYRIGHT_SHORT
    hw = int(d.textlength(holder, font=F1))
    x0 = int(cx - (mw + 1 + 9 + 8 + 7 + 3 + hw) // 2)
    _draw_logo(d, x0 + centre, y + mh // 2, MUTED, "WORD_SMALL")
    _draw_bits(d, x0 + mw + 1, y + 1, SPLASH_TM, MUTED)
    text_y = y + (mh - 8) // 2 + 1
    copy_x = x0 + mw + 1 + 9 + 8
    _draw_bits(d, copy_x, text_y, SPLASH_COPY, MUTED)
    d.text((copy_x + 7 + 3, text_y - 1), holder, font=F1, fill=MUTED)
    return im


# SplashScreen.cpp's TM_BITS and COPY_BITS, as rows of pixels.
SPLASH_TM = ["111.1...1", ".1..11.11", ".1..1.1.1", ".1..1...1", ".1..1...1"]
SPLASH_COPY = ["..111..", ".1...1.", "1.111.1", "1.1...1", "1.111.1", ".1...1.", "..111.."]


def _holder():
    return COPYRIGHT_SHORT[4:] if COPYRIGHT_SHORT.startswith("(C) ") else COPYRIGHT_SHORT


def copyright_w(d):
    """Ui::copyrightWidth(): the drawn sign, a gap of 3, the holder."""
    return 7 + 3 + int(d.textlength(_holder(), font=F1))


def copyright(d, x, y, fill):
    """Ui::drawCopyright(): the seven-row copyright sign, then the holder in
    font 1, the line's text top at `y` (the sign one pixel lower, as PIL sets
    font 1 a pixel above the panel)."""
    _draw_bits(d, x, y + 1, SPLASH_COPY, fill)
    d.text((x + 7 + 3, y), _holder(), font=F1, fill=fill)


def _draw_bits(d, x, y, rows, colour):
    for j, row in enumerate(rows):
        for i, c in enumerate(row):
            if c == "1":
                d.point((x + i, y + j), fill=colour)


def space():
    """Space: a question, unanswered."""
    im, d = blank(); topbar(d, "Space Quiz")
    _quiz_header(d, "Level 2", "Correct 7", "Streak 3", "Best 11", 3)
    _quiz_panel_text(d, (20, 66, 280, 58), "Where is the ozone layer?", F2, 18)
    p = goal_words(3, 2)
    d.text((W / 2 - d.textlength(p, font=F2) / 2, 126), p, font=F2, fill=WARN)
    _quiz_buttons(d, ["Stratosphere", "Troposphere", "Mesosphere", "Exosphere"],
                  "Stratosphere", big=False)
    return im


def space_answered():
    """Space: the fact, which is the whole reason the screen exists.

    Two lines of font 1 at y=125 and y=135, which is noteRect() exactly -- it
    ends one row above the first button.
    """
    im, d = blank(); topbar(d, "Space Quiz")
    _quiz_header(d, "Level 2", "Correct 8", "Streak 4", "Best 11", 4)
    _quiz_panel_text(d, (20, 66, 280, 58), "Where is the ozone layer?", F2, 18)
    fact = "Ozone up there soaks up the Sun's ultraviolet light before it reaches us."
    for i, line in enumerate(_quiz_wrap(d, fact, 292, F1)[:2]):
        d.text((W / 2 - d.textlength(line, font=F1) / 2, 125 + i * 10), line,
               font=F1, fill=SUCCESS)
    _quiz_buttons(d, ["Stratosphere", "Troposphere", "Mesosphere", "Exosphere"],
                  "Stratosphere", big=False)
    return im


def _botany_plant(d, panel, part):
    """BotanyGame::drawPlant(), coordinate for coordinate: sky over soil, a
    flower on a stem, two leaves, three roots, and the arrow at `part`
    (0 flower, 1 leaf, 2 stem, 3 root)."""
    px, py, pw, ph = panel
    sx, sy = px + 6, py + (ph - 50) // 2
    gy, cx = sy + 30, sx + 18
    d.rectangle([sx, sy, sx + 49, gy - 1], fill=(178, 220, 244))
    d.rectangle([sx, gy, sx + 49, sy + 49], fill=(122, 78, 40))
    root = (238, 220, 178)
    for k in (0, 1):
        d.line([(cx + k, gy), (cx - 8 + k, gy + 15)], fill=root)
        d.line([(cx + k, gy), (cx + k, gy + 18)], fill=root)
        d.line([(cx + k, gy), (cx + 8 + k, gy + 14)], fill=root)
    green = (40, 150, 60)
    d.rectangle([cx - 1, sy + 9, cx + 1, gy - 1], fill=green)
    d.polygon([(cx, sy + 21), (cx - 13, sy + 13), (cx - 5, sy + 15)], fill=green)
    d.polygon([(cx, sy + 21), (cx - 13, sy + 13), (cx - 9, sy + 21)], fill=green)
    d.polygon([(cx, sy + 25), (cx + 14, sy + 18), (cx + 6, sy + 18)], fill=green)
    d.polygon([(cx, sy + 25), (cx + 14, sy + 18), (cx + 10, sy + 25)], fill=green)
    _idisc(d, cx, sy + 7, 6, (226, 60, 110))
    _idisc(d, cx, sy + 7, 2, (250, 210, 40))
    hx = cx + (7, 15, 3, 7)[part]
    hy = sy + (7, 18, 27, 40)[part]
    tail = sx + 50 - 2
    d.polygon([(hx - 1, hy), (hx + 7, hy - 6), (hx + 7, hy + 6)], fill=(255, 255, 255))
    d.rectangle([hx + 6, hy - 2, tail, hy + 2], fill=(255, 255, 255))
    d.polygon([(hx + 1, hy), (hx + 6, hy - 4), (hx + 6, hy + 4)], fill=(0, 0, 0))
    d.rectangle([hx + 6, hy - 1, tail - 1, hy + 1], fill=(0, 0, 0))


def _botany_buttons(d, answers, correct, chosen):
    """Space's four rects; the right answer green, a wrong pick red, once
    answered (correct is None before)."""
    for i, a in enumerate(answers):
        r = (18 + (i % 2) * 152, QUIZ_BTN_TOP + (i // 2) * 46, 132, QUIZ_BTN_H)
        fill, ink = QUIZ_BLUE, WHITE
        if correct is not None and a == correct:
            fill, ink = QUIZ_GREEN, QUIZ_INK
        elif chosen is not None and a == chosen:
            fill, ink = QUIZ_RED, QUIZ_INK
        f = F2 if d.textlength(a, font=F2) <= r[2] - 10 else F1
        button(d, r, a, fill, ink, f)


def _botany_screen(question, answers, header, part=None, correct=None, chosen=None,
                   fact=None, goal=2):
    """Botany: BotanyGame.cpp's rects, which are Space's. A picture question
    puts the plant at the left of the panel and wraps the question in the
    210px beside it (pictureTextW())."""
    im, d = blank(); topbar(d, "Botany")
    _quiz_header(d, *header, goal)
    panel = (20, 66, 280, 58)
    if part is None:
        _quiz_panel_text(d, panel, question, F2, 18)
    else:
        x, y, w, h = panel
        d.rounded_rectangle([x, y, x + w, y + h], 8, fill=PANEL, outline=OUTLINE)
        _botany_plant(d, panel, part)
        tx, tw = x + 6 + 50 + 6, 210
        lines = _quiz_wrap(d, question, tw, F2)
        ty = y + (h - len(lines) * 18) // 2
        for line in lines:
            d.text((tx + (tw + 8) / 2 - d.textlength(line, font=F2) / 2, ty), line,
                   font=F2, fill=TEXT)
            ty += 18
    if fact is None:
        _quiz_strip(d, goal_words(goal, header[0]), WARN)
    else:
        col = SUCCESS if chosen is None or chosen == correct else ERROR
        for i, line in enumerate(_quiz_wrap(d, fact, 292, F1)[:2]):
            d.text((W / 2 - d.textlength(line, font=F1) / 2, 125 + i * 10), line,
                   font=F1, fill=col)
    _botany_buttons(d, answers, correct, chosen)
    return im


BOTANY_PICTURE = ("What is the arrow pointing at?", ["Stem", "Leaf", "Root", "Flower"])


def botany(answered=False):
    """Botany: level 1, the drawn plant with the arrow at its leaf."""
    q, answers = BOTANY_PICTURE
    if not answered:
        return _botany_screen(q, answers, ("Level 1", "Correct 5", "Streak 2", "Best 9"), part=1)
    return _botany_screen(q, answers, ("Level 1", "Correct 6", "Streak 3", "Best 9"), part=1, goal=3,
                          correct="Leaf",
                          fact="Leaves catch sunlight and use it to make the plant's food.")


BOTANY_EAT = ("Which part of a potato do we eat?",
              ["The root", "The seeds", "The stem", "The leaves"])


def botany_eat(answered=True):
    """Botany: level 14, answered with the mistake nearly everybody makes --
    the potato is offered as a root on purpose, and the fact says why not."""
    q, answers = BOTANY_EAT
    header = ("Level 14", "Correct 7", "Streak 0" if answered else "Streak 4", "Best 9")
    if not answered:
        return _botany_screen(q, answers, header, goal=4)
    return _botany_screen(q, answers, header, goal=2, correct="The stem", chosen="The root",
                          fact="A potato is a swollen underground stem: its eyes sprout new shoots.")

# --- Human Body ---------------------------------------------------------------
# HumanBodyGame.cpp's canvas, restated: the body in a column on the left
# (FIG_*), the quiz narrowed to the right of it (QUIZ_X, QUIZ_W), the figure
# read from the generated mask in src/games/HumanBodyArt.cpp (its left half,
# mirrored), and every lit part (drawPart()) at the same coordinates.

HB_FIG = (6, 34, 84, 202)
HB_RX, HB_RW = 96, 218
HB_LIT = (255, 125, 0)   # 0xFBE0


def _hb_mask():
    """HumanBodyArt::MASK, read back: (width, height, rows of bools)."""
    src = (ROOT / "src" / "games" / "HumanBodyArt.cpp").read_text(encoding="utf-8")
    head = (ROOT / "src" / "games" / "HumanBodyArt.h").read_text(encoding="utf-8")
    w = int(re.search(r"constexpr uint8_t W = (\d+);", head).group(1))
    rows = []
    for m in re.finditer(r"\{(0x[0-9A-F]{2}(?:, 0x[0-9A-F]{2})*)\},", src):
        bits = "".join(format(int(v, 16), "08b") for v in m.group(1).split(", "))[: w // 2]
        rows.append([c == "1" for c in bits + bits[::-1]])
    return w, len(rows), rows


def _hb_parts():
    """HumanBodyArt::ORGANS, BONES and BITS, read back: name -> (x, y, rows,
    mirror); and the joints, name -> (x, y, r)."""
    src = (ROOT / "src" / "games" / "HumanBodyArt.cpp").read_text(encoding="utf-8")
    head = (ROOT / "src" / "games" / "HumanBodyArt.h").read_text(encoding="utf-8")
    table = re.findall(r"\{(\d+), (\d+), (\d+), (\d+), (\d+), (true|false)\},\s+// (\w+)", src)
    blob = src[src.index("BITS[] = {"):]
    data = [int(v, 16) for v in re.findall(r"0x([0-9A-F]{2})", blob[:blob.index("};")])]
    out = {}
    for x, y, w, h, off, mirror, name in table:
        x, y, w, h, off = int(x), int(y), int(w), int(h), int(off)
        stride = (w + 7) // 8
        rows = [[(data[off + r * stride + c // 8] >> (7 - c % 8)) & 1 for c in range(w)]
                for r in range(h)]
        out[name] = (x, y, rows, mirror == "true")
    joints = {n.lower(): tuple(int(v) for v in (x, y, r)) for n, x, y, r in
              re.findall(r"constexpr Joint JOINT_(\w+) = \{(\d+), (\d+), (\d+)\};", head)}
    return out, joints


HB_W, HB_H, HB_MASK = _hb_mask()
HB_PARTS, HB_JOINTS = _hb_parts()
HB_OX = HB_FIG[0] + (HB_FIG[2] - HB_W) // 2
HB_OY = HB_FIG[1] + (HB_FIG[3] - HB_H) // 2
HB_MIRROR = HB_W - 1


def _hb_mix(a, b, pct):
    return tuple(int(x + (y - x) * pct / 100) for x, y in zip(a, b))


def _hb_body(d, grow, colour):
    """drawBody(): the mask's rows, grown by `grow` each way (square), as runs."""
    for y in range(-grow, HB_H + grow):
        row = [False] * (HB_W + 4)
        for yy in range(y - grow, y + grow + 1):
            if 0 <= yy < HB_H:
                for x in range(HB_W):
                    if HB_MASK[yy][x]:
                        for g in range(-grow, grow + 1):
                            row[x + g + 2] = True
        start = None
        for i, on in enumerate(row + [False]):
            if on and start is None:
                start = i
            elif not on and start is not None:
                d.line([(HB_OX + start - 2, HB_OY + y), (HB_OX + i - 3, HB_OY + y)], fill=colour)
                start = None


def _hb_art(d, name, colour):
    """drawArt(), as a board draws it: the part's mask, and a mirrored one again
    about the figure's middle."""
    ox, oy, rows, mirror = HB_PARTS[name]
    for yy, row in enumerate(rows):
        for xx, on in enumerate(row):
            if on:
                d.point((HB_OX + ox + xx, HB_OY + oy + yy), fill=colour)
                if mirror:
                    d.point((HB_OX + HB_MIRROR - (ox + xx), HB_OY + oy + yy), fill=colour)


HB_SKELETON = ["shoulder_blade", "spine", "ribs", "breastbone", "collarbone", "pelvis", "skull",
               "jawbone", "humerus", "forearm", "hand", "femur", "shin", "fibula", "kneecap", "foot"]


def _hb_figure(d, part=None, skeleton=False):
    """drawFigure(): the column, the outline, the body, the skeleton, the lit part."""
    x, y, w, h = HB_FIG
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 8, fill=PANEL)
    body = _hb_mix(PANEL, TEXT, 22)
    skin = part == "skin"

    def R(px, py, pw, ph, r, c):
        d.rounded_rectangle([HB_OX + px, HB_OY + py, HB_OX + px + pw - 1, HB_OY + py + ph - 1], r, fill=c)

    def C(px, py, r, c):
        d.ellipse([HB_OX + px - r, HB_OY + py - r, HB_OX + px + r, HB_OY + py + r], fill=c)

    _hb_body(d, 2 if skin else 1, HB_LIT if skin else MUTED)
    _hb_body(d, 0, body)
    bone = _hb_mix(PANEL, TEXT, 70)
    if skeleton:
        for b in HB_SKELETON:
            _hb_art(d, b, bone)
    if part == "spinal_cord":   # inside the spine: the vertebrae, then the cord
        _hb_art(d, "spine", bone)
    if part in HB_JOINTS:
        jx, jy, jr = HB_JOINTS[part]
        C(jx, jy, jr, HB_LIT)
        C(HB_MIRROR - jx, jy, jr, HB_LIT)
    elif part in HB_PARTS:
        _hb_art(d, part, HB_LIT)


def _humanbody_screen(question, answers, correct, chosen, header, part, strip, strip_col,
                      skeleton=False, goal=None):
    im, d = blank(); topbar(d, "Human Body")
    _hb_figure(d, part, skeleton)
    l, ls, r, rs = header
    d.text((HB_RX + 2, 34), l, font=F2, fill=TEXT)
    level_dots(d, HB_RX + 2 + d.textlength(l, font=F2) + 7, 43, goal)
    d.text((HB_RX + 2, 52), ls, font=F1, fill=TEXT)
    right = HB_RX + HB_RW - 2
    d.text((right - d.textlength(r, font=F2), 34), r, font=F2, fill=TEXT)
    d.text((right - d.textlength(rs, font=F1), 52), rs, font=F1, fill=TEXT)
    _quiz_panel_text(d, (HB_RX, 64, HB_RW, 56), question, F2, 18)
    cx = HB_RX + HB_RW / 2
    if correct is None:
        strip = goal_words(goal, l, strip)
        d.text((cx - d.textlength(strip, font=F2) / 2, 125), strip, font=F2, fill=MUTED)
    else:
        lines = _quiz_wrap(d, strip, HB_RW, F1)[:2]
        top = 121 + (24 - (len(lines) - 1) * 10 - 8) // 2
        for i, line in enumerate(lines):
            d.text((cx - d.textlength(line, font=F1) / 2, top + i * 10), line, font=F1, fill=strip_col)
    for i, a in enumerate(answers):
        rect = (HB_RX + (i % 2) * 112, 146 + (i // 2) * 46, 106, 38)
        fill = ACCENT
        if correct is not None and a == correct:
            fill = SUCCESS
        elif chosen is not None and a == chosen:
            fill = ERROR
        ink = on_fill(fill)
        f = F2 if d.textlength(a, font=F2) <= rect[2] - 10 else F1
        button(d, rect, a, fill, ink, f)
    return im


def humanbody(answered=False):
    """Human Body: where is it? The heart lit on the body (level 3)."""
    answers = ["Lungs", "Heart", "Liver", "Windpipe"]
    q = "Which organ is lit up on the body?"
    if not answered:
        return _humanbody_screen(q, answers, None, None, ("Level 3", "Correct 6", "Streak 2", "Best 14"),
                                 "heart", "Tap the answer", MUTED, goal=3)
    return _humanbody_screen(q, answers, "Heart", None, ("Level 3", "Correct 7", "Streak 3", "Best 14"),
                             "heart", "Your heart is a muscle that pumps blood all round your body.",
                             SUCCESS, goal=4)


def humanbody_bones(answered=False):
    """Human Body: the skeleton inside the body, one bone lit (level 4)."""
    answers = ["Femur", "Pelvis", "Hand bones", "Kneecap"]
    q = "Which bone is lit up on the body?"
    if not answered:
        return _humanbody_screen(q, answers, None, None, ("Level 4", "Correct 11", "Streak 5", "Best 21"),
                                 "femur", "Tap the answer", MUTED, skeleton=True, goal=1)
    return _humanbody_screen(q, answers, "Femur", None, ("Level 4", "Correct 12", "Streak 6", "Best 21"),
                             "femur", "Your femur, in your thigh, is the longest bone in your body.",
                             SUCCESS, skeleton=True, goal=2)


def humanbody_steps(answered=True):
    """Human Body: put the steps in order, answered wrongly -- the body
    lights the answer's part and the strip gives the whole journey (level 9)."""
    answers = ["Food pipe", "Large intestine", "Small intestine", "Mouth"]
    q = "On food's journey, what comes after the stomach?"
    if not answered:
        return _humanbody_screen(q, answers, None, None, ("Level 9", "Correct 9", "Streak 4", "Best 21"),
                                 None, "Tap the answer", MUTED, goal=4)
    return _humanbody_screen(q, answers, "Small intestine", "Large intestine",
                             ("Level 9", "Correct 9", "Streak 0", "Best 21"), "intestines",
                             "Mouth, food pipe, stomach, small intestine, large intestine.", ERROR, goal=2)

# --------------------------------------------------------------- Body Systems
#
# Mirrors src/games/BodySystemsLayout.h and BodySystemsDraw.cpp: one layout
# for each way up, the body in the column on the left with room either side
# for the lettered places, and the quiz beside it.

BS_COL_W = 116
BS_NAMES = ["BONES", "MUSCLES", "BREATHING", "BLOOD", "DIGESTION", "NERVES", "SENSES", "WATER",
            "DEFENCES", "HORMONES"]
BS_FINE = 4                 # how much finer than the picture the lines are drawn, then smoothed


def _bs_565(v):
    return ((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31)


def _bs_tables():
    """BodySystemsScene.cpp's own lines, ways and colours, read back."""
    src = re.sub(r"//[^\n]*", "", (ROOT / "src" / "games" / "BodySystemsScene.cpp").read_text(encoding="utf-8"))

    def body(name):
        at = src.index(name)
        return src[at:src.index("};", at)].split("= {", 1)[1]
    pairs = lambda name: [(int(x) / 2, int(y)) for x, y in re.findall(r"\{(\d+), (\d+)\}", body(name))]
    points, ways = pairs("TUBE_POINTS[]"), pairs("ROUTE_POINTS[]")
    tubes = []
    for m in re.finditer(r"\{(\d+), (\d+), (\d+), (\d+), (true|false), (true|false), BC::(\w+), ([^}]*)\}",
                         body(" TUBES[]")):
        first, count, r0, r1 = (int(v) for v in m.groups()[:4])
        tubes.append((points[first:first + count], r0 / 10, r1 / 10, m[5] == "true", m[6] == "true", m[7],
                      re.findall(r"BC::(\w+)", m[8])))
    routes = [(ways[int(f):int(f) + int(n)], int(t)) for f, n, t in
              re.findall(r"\{(\d+), (\d+), (\d+)\}", body(" ROUTES["))]
    dots = [(int(x) / 2, int(y), int(r) / 10, m == "true") for x, y, r, m in
            re.findall(r"\{(\d+), (\d+), (\d+), (true|false)\}", body(" DOTS[]"))]
    looks = [(_bs_565(int(h, 16)), [o.lower() for o in re.findall(r"ORGAN_(\w+)", o)], int(a), int(n), int(d))
             for h, o, a, n, d in re.findall(r"\{(0x\w+), (.*?),\s+(\d+), (\d+), (\d+)\}", body(" LOOKS["), re.S)]
    layers = re.findall(r"BC::(\w+)", body(" LAYERS["))
    assert len(looks) == len(routes) == len(layers) == len(BS_NAMES) and len(tubes) > 30, "read BodySystemsScene.cpp again"
    return tubes, routes, dots, looks, layers


BS_TUBES, BS_ROUTES, BS_DOTS, BS_LOOKS, BS_LAYERS = _bs_tables()
BS_BACK = _bs_565(0x647F)


def _bs_layout(tall):
    if tall:
        return dict(w=PW, h=PH, col=(4, 108, BS_COL_W, 188), head=(6, 33, 228), ask=(6, 53, 230, 53),
                    row=(126, 109, 110, 41, 47), foot=(6, 298, 230, 19))
    return dict(w=W, h=H, col=(4, 34, BS_COL_W, 202), head=(126, 33, 190), ask=(126, 53, 192, 54),
                row=(126, 109, 190, 23, 27), foot=(126, 217, 190, 19))


class _BsFigure:
    """The figure's drawing functions, moved to this column for a while."""

    def __init__(self, col):
        self.at = (col[0] + (col[2] - HB_W) // 2, col[1] + (col[3] - HB_H) // 2)

    def __enter__(self):
        global HB_OX, HB_OY
        self.kept = HB_OX, HB_OY
        HB_OX, HB_OY = self.at
        return self.at

    def __exit__(self, *_):
        global HB_OX, HB_OY
        HB_OX, HB_OY = self.kept


def _bs_curve(points):
    """Curve::through(): a smooth line in short straight pieces."""
    def blend(a, b, c, d, t):
        return 0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3)
    out, n = [], len(points)
    for i in range(n - 1):
        four = [points[min(n - 1, max(0, i + k))] for k in (-1, 0, 1, 2)]
        out += [tuple(blend(*(q[axis] for q in four), k / 5) for axis in (0, 1)) for k in range(5)]
    return out + [points[-1]]


def _bs_at(points, gone):
    """Curve::at(): the place `gone` pixels along, and the piece that is on."""
    for i, ((x0, y0), (x1, y1)) in enumerate(zip(points, points[1:])):
        length = math.hypot(x1 - x0, y1 - y0)
        if length and gone <= length:
            return x0 + (x1 - x0) * gone / length, y0 + (y1 - y0) * gone / length, i
        gone -= length
    return (*points[-1], len(points) - 1)


def _bs_strokes(d, pieces, colour):
    """Round-ended strokes (x0, y0, x1, y1, radius) on the figure, smooth."""
    x0 = min(min(p[0], p[2]) - p[4] for p in pieces) - 1
    y0 = min(min(p[1], p[3]) - p[4] for p in pieces) - 1
    x1 = max(max(p[0], p[2]) + p[4] for p in pieces) + 2
    y1 = max(max(p[1], p[3]) + p[4] for p in pieces) + 2
    left, top = math.floor(x0), math.floor(y0)
    w, h = math.ceil(x1) - left, math.ceil(y1) - top
    mask = Image.new("L", (w * BS_FINE, h * BS_FINE), 0)
    m = ImageDraw.Draw(mask)
    for ax, ay, bx, by, r in pieces:
        ax, ay, bx, by = ((v + 0.5 - o) * BS_FINE for v, o in ((ax, left), (ay, top), (bx, left), (by, top)))
        r *= BS_FINE
        if (ax, ay) != (bx, by):
            nx, ny = (ay - by), (bx - ax)
            k = r / math.hypot(nx, ny)
            m.polygon([(ax + nx * k, ay + ny * k), (bx + nx * k, by + ny * k),
                       (bx - nx * k, by - ny * k), (ax - nx * k, ay - ny * k)], fill=255)
        for x, y in ((ax, ay), (bx, by)):
            m.ellipse([x - r, y - r, x + r, y + r], fill=255)
    mask = mask.resize((w, h), Image.BOX)
    d._image.paste(colour, (HB_OX + left, HB_OY + top), mask)


def _bs_disc(d, x, y, r, colour):
    _bs_strokes(d, [(x, y, x, y, r)], colour)


def _bs_flesh():
    return _hb_mix(PANEL, TEXT, 14)


def _bs_body(d, col, skin=None):
    x, y, w, h = col
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 8, fill=PANEL)
    _hb_body(d, 2 if skin else 1, skin or MUTED)
    _hb_body(d, 0, _bs_flesh())


def _bs_system(d, name, strong=100):
    """drawSystem(): its bones or organs, its lines with a dark edge, its glands."""
    hue, organs, first, count, depth = BS_LOOKS[BS_NAMES.index(name)]
    ground = _bs_flesh()
    shade = lambda c, deep: _hb_mix(ground, c, deep * strong // 100)
    for part in HB_SKELETON if name == "BONES" else organs:
        _hb_art(d, part, shade(hue, depth))
    for edge in (True, False) if strong >= 60 else (False,):
        grow = 0.5 if edge else 0
        for points, r0, r1, mirror, vein, whose, seen in BS_TUBES:
            if name not in seen:
                continue
            c = BS_BACK if vein else BS_LOOKS[BS_NAMES.index(whose)][0]
            deep = 60 if whose != name else depth if name == "MUSCLES" else 100
            line = _bs_curve(points)
            n = len(line) - 1
            for side in (0, 1) if mirror else (0,):
                at = [(HB_MIRROR - x if side else x, y) for x, y in line]
                _bs_strokes(d, [(*at[i], *at[i + 1], r0 + (r1 - r0) * (i + 0.5) / n + grow) for i in range(n)],
                            _hb_mix(ground, (0, 0, 0), 40) if edge else shade(c, deep))
        for x, y, r, mirror in BS_DOTS[first:first + count]:
            for px in (x, HB_MIRROR - x) if mirror else (x,):
                _bs_disc(d, px, y, r + grow, _hb_mix(ground, (0, 0, 0), 40) if edge else shade(hue, 100))


def _bs_traveller(d, name, x, y, back=False):
    """drawTraveller(): a disc with a rim and the sign of what it is."""
    core = BS_BACK if back else BS_LOOKS[BS_NAMES.index(name)][0]
    _bs_disc(d, x, y, 4.8, on_fill(_bs_flesh()))
    _bs_disc(d, x, y, 3.8, core)
    ink = on_fill(core)
    if name == "BLOOD":
        _bs_disc(d, x, y, 1.7, _hb_mix(core, (0, 0, 0), 45))
        return
    signs = {"BREATHING": [(-1.3, .9, -1.3, .9, 1.1), (1.5, .5, 1.5, .5, .8), (.2, -1.6, .2, -1.6, .9)],
             "DIGESTION": [(-.8, .6, .8, .6, 1.7), (0, -1, .9, -2.5, .4)],
             "NERVES": [(1, -2.3, -1.1, .2, .5), (-1.1, .2, 1.1, -.1, .5), (1.1, -.1, -1, 2.4, .5)]}
    _bs_strokes(d, [(x + a, y + b, x + c, y + e, r) for a, b, c, e, r in signs[name]], ink)


def _bs_round(d, name, gone):
    """What travels in a system, `gone` pixels along its way."""
    points, turn = BS_ROUTES[BS_NAMES.index(name)]
    x, y, piece = _bs_at(_bs_curve(points), gone)
    _bs_traveller(d, name, x, y, piece < turn * 5)


def _bs_scene(d, col, level, at):
    """paintBody() of a level's opening: `at` is how far what travels has
    gone; on level 12 each system is lit in turn, and which one is said."""
    one = {5: "BLOOD", 7: "NERVES"}.get(level)
    if one:
        _bs_body(d, col)
        _bs_system(d, one)
        _bs_round(d, one, at)
        return None
    lamp = "BLOOD"
    _bs_body(d, col)
    for name in BS_LAYERS:
        if name != lamp:
            _bs_system(d, name, 42)
    _bs_system(d, lamp)
    for name in ("BLOOD", "NERVES", "DIGESTION", "BREATHING"):
        _bs_round(d, name, at)
    return lamp


def _bs_lines(d, text, x, y, w, f, step, ink, most):
    for i, line in enumerate(_quiz_wrap(d, text, w, f)[:most]):
        d.text((x, y + i * step), line, font=f, fill=ink)


def _bs_opening(tall, level, name, intro, at=60):
    L = _bs_layout(tall)
    im, d = blank(L["w"], L["h"])
    topbar(d, "Body Systems", w=L["w"], clock=False)
    with _BsFigure(L["col"]):
        lamp = _bs_scene(d, L["col"], level, at)
    if lamp:
        x, y = (6, 299) if tall else (126, 178)
        d.ellipse([x, y + 1, x + 14, y + 15], fill=TEXT)
        d.ellipse([x + 2, y + 3, x + 12, y + 13], fill=BS_LOOKS[BS_NAMES.index(lamp)][0])
        d.text((x + 20, y), "Heart and blood", font=F2, fill=TEXT)
    if tall:
        d.text((8, 36), "Level %d" % level, font=F2, fill=MUTED)
        d.text((8, 54), name, font=F4, fill=TEXT)
        _bs_lines(d, intro, 126, 108, 112, F2, 17, TEXT, 8)
        button(d, (126, 260, 110, 34), "Start", ACCENT, on_fill(ACCENT))
    else:
        d.text((126, 38), "Level %d" % level, font=F2, fill=MUTED)
        d.text((126, 58), name, font=F4, fill=TEXT)
        _bs_lines(d, intro, 126, 94, 192, F2, 17, TEXT, 5)
        button(d, (126, 200, 190, 34), "Start", ACCENT, on_fill(ACCENT))
    return im, d


def _bs_head(d, L, level, goal, streak):
    x, y, w = L["head"]
    left = "Level %d" % level
    d.text((x, y), left, font=F2, fill=TEXT)
    level_dots(d, x + d.textlength(left, font=F2) + 7, y + 9, goal)
    right = "Streak %d" % streak
    d.text((x + w - d.textlength(right, font=F2), y), right, font=F2, fill=TEXT)


def _bs_ask(d, L, text, right=None):
    """The question, or once it is answered the fact with its mark."""
    x, y, w, h = L["ask"]
    lines = _quiz_wrap(d, text, w - (24 if right is not None else 8), F2)[:3]
    top = y + (h - len(lines) * 17) // 2
    if right is not None:
        c = SUCCESS if right else ERROR
        d.rectangle([x, y + 2, x + 2, y + h - 3], fill=c)
        mx, my = x + 11, y + h // 2
        if right:
            d.line([(mx - 4, my), (mx - 1, my + 4), (mx + 5, my - 4)], fill=c, width=2)
        else:
            d.line([(mx - 4, my - 4), (mx + 4, my + 4)], fill=c, width=2)
            d.line([(mx - 4, my + 4), (mx + 4, my - 4)], fill=c, width=2)
    for i, line in enumerate(lines):
        d.text((x + (22 if right is not None else 3), top + i * 17), line, font=F2, fill=TEXT)


def _bs_rows(d, L, rows):
    """The four answers: (words, state), a state a number tapped, "right",
    "wrong" or None."""
    x, y, w, h, step = L["row"]
    for i, (words, state) in enumerate(rows):
        r = (x, y + i * step, w, h)
        fill = SUCCESS if state == "right" or isinstance(state, int) else ERROR if state == "wrong" else ACCENT
        ink = on_fill(fill)
        room = 14 if state is not None else 0       # BodySystemsLayout::MARK_ROOM
        lines = _quiz_wrap(d, words, w - 12 - room, F2)[:2]
        button(d, r, "", fill, ink)
        cx = x + (w + room) // 2
        for k, line in enumerate(lines):
            d.text((cx - d.textlength(line, font=F2) / 2, r[1] + h / 2 - len(lines) * 8 + k * 16), line,
                   font=F2, fill=ink)
        mx, my = x + 11, r[1] + h // 2
        if state is not None:
            d.ellipse([mx - 7, my - 7, mx + 7, my + 7], fill=TEXT)
        if isinstance(state, int):
            d.text((mx - 3, my - 8), str(state), font=F2, fill=BG)
        elif state == "right":
            d.line([(mx - 4, my), (mx - 1, my + 3), (mx + 4, my - 3)], fill=BG, width=2)
        elif state == "wrong":
            d.line([(mx - 3, my - 3), (mx + 3, my + 3)], fill=BG, width=2)
            d.line([(mx - 3, my + 3), (mx + 3, my - 3)], fill=BG, width=2)


def _bs_pins(spots):
    """BodySystemsLayout::pins(): where the four letters stand beside the
    body, in its pixels: down the figure, one side and then the other."""
    order = sorted(range(4), key=lambda i: spots[i][1])
    side = {i: k % 2 for k, i in enumerate(order)}
    if spots[order[0]][0] > spots[order[1]][0]:
        side = {i: 1 - s for i, s in side.items()}
    out, last = {}, [-99, -99]
    for i in order:
        s = side[i]
        y = max(spots[i][1] - 9, last[s] + 22, -4)
        last[s] = y
        out[i] = (-17 if s == 0 else 79, y)
    return out


def _bs_map(d, L, spots, arts, hue, states):
    pins = _bs_pins(spots)
    letters = {i: "ABCD"[k] for k, i in enumerate(sorted(range(4), key=lambda i: spots[i][1]))}
    with _BsFigure(L["col"]) as (ox, oy):
        _bs_body(d, L["col"])
        _bs_system(d, "NERVES", 60)
        for a in arts:
            _hb_art(d, a, hue)
        for i in range(4):
            px, py = pins[i]
            x0 = px + 18 if px < 0 else px
            for wide, dot, c in ((1.0, 3.1, BG), (0.5, 2.1, TEXT)):
                _bs_strokes(d, [(x0, py + 9, *spots[i], wide), (*spots[i], *spots[i], dot)], c)
        _bs_traveller(d, "NERVES", *(spots[1] if states[1] else (15, 72)))
        for i in range(4):
            px, py = pins[i]
            fill = {None: ACCENT, "right": SUCCESS, "wrong": ERROR}[states[i]]
            r = (ox + px, oy + py, 18, 18)
            button(d, r, "", fill)
            t = letters[i]
            d.text((r[0] + 9 - d.textlength(t, font=F2) / 2, r[1] + 1), t, font=F2, fill=on_fill(fill))


def _bs_journey(d, L, steps, found=False):
    x, y = L["row"][:2]
    for i, name in enumerate(steps):
        last = i == len(steps) - 1
        c = SUCCESS if found or not last else ACCENT
        d.ellipse([x + 1, y + 3 + i * 17, x + 15, y + 17 + i * 17], fill=c)
        t = str(i + 1)
        d.text((x + 8 - d.textlength(t, font=F1) / 2, y + 6 + i * 17), t, font=F1, fill=on_fill(c))
        d.text((x + 20, y + 2 + i * 17), "?" if last and not found else name, font=F2, fill=TEXT)


def _bs_foot(d, L, hint=None):
    x, y, w, h = L["foot"]
    if hint is None:
        button(d, (x, y, w, h), "Next", PANEL)
    else:
        d.text((x + (w - d.textlength(hint, font=F2)) / 2, y + 1), hint, font=F2, fill=MUTED)


def bodysystems_open(tall=False, level=5, at=60):
    """Body Systems: a level opens with its system drawn over the body."""
    name, intro = {
        5: ("Heart and blood", "Your heart sends blood to your lungs, and then all round your body."),
        7: ("Nerves", "A touch sends a message to your brain, and your brain sends one back."),
        12: ("All together", "Running, eating or being ill: your systems always work as a team."),
    }[level]
    return _bs_opening(tall, level, name, intro, at)[0]


def bodysystems(tall=False, stage=1):
    """Body Systems: put the blood's way in order (level 5)."""
    L = _bs_layout(tall)
    im, d = blank(L["w"], L["h"])
    topbar(d, "Body Systems", w=L["w"], clock=False)
    _bs_head(d, L, 5, 3 if stage < 4 else 4, 2 if stage < 4 else 3)
    with _BsFigure(L["col"]):
        _bs_body(d, L["col"])
        _bs_system(d, "BLOOD")
        if stage == 4:              # never while the way is being put in order
            _bs_round(d, "BLOOD", 300)
    names = ["Lungs", "Heart, left side", "Blood veins", "Heart, right side"]
    rank = [3, 4, 1, 2]
    _bs_ask(d, L, "Blood leaves your toes. Follow it round."
            if stage < 4 else "One trip round takes a minute or less when you rest.", None if stage < 4 else True)
    _bs_rows(d, L, [(n, r if r <= stage else None) for n, r in zip(names, rank)])
    _bs_foot(d, L, "Tap them in order" if stage < 4 else None)
    return im


def bodysystems_next(tall=False, stage=0):
    """Body Systems: tap the body where the message goes next (level 7)."""
    L = _bs_layout(tall)
    im, d = blank(L["w"], L["h"])
    topbar(d, "Body Systems", w=L["w"], clock=False)
    _bs_head(d, L, 7, 1 + (stage > 0), 5 + (stage > 0))
    spots = [(20, 57), (40, 42), (40, 8), (31, 128)]
    _bs_ask(d, L, "A feather touches your fingertip." if not stage else
            "You feel the touch when the message reaches your brain.", True if stage else None)
    _bs_map(d, L, spots, ["spinal_cord"], BS_LOOKS[5][0],
            [None, "right" if stage else None, None, None])
    _bs_journey(d, L, ["Fingertip", "Arm nerve", "Spinal cord"], bool(stage))
    _bs_foot(d, L, None if stage else "Tap where it goes next")
    return im


def bodysystems_message():
    return bodysystems_next()


def bodysystems_team(tall=False, stage=1):
    """Body Systems: which systems do this between them (level 12)."""
    L = _bs_layout(tall)
    im, d = blank(L["w"], L["h"])
    topbar(d, "Body Systems", w=L["w"], clock=False)
    _bs_head(d, L, 12, None, 4)
    with _BsFigure(L["col"]):
        _bs_body(d, L["col"])
        for name in BS_LAYERS:
            _bs_system(d, name, 58)
        for name in ("BLOOD", "NERVES", "DIGESTION", "BREATHING"):
            _bs_round(d, name, 60)
    _bs_ask(d, L, "Tap two that bring oxygen to your legs.")
    _bs_rows(d, L, [("Digestion", "wrong" if stage > 1 else None), ("Lungs and breath", "right" if stage else None),
                    ("Heart and blood", None), ("Bones", None)])
    _bs_foot(d, L, "1 more to find")
    return im


ANIMALS_ANSWERS = ["Fish", "Mammal", "Bird", "Reptile"]


def mixbag(kind="space", answered=None, score=7, misses=2, clock="1:24", level=1, goal=3):
    """Mix Bag: MixBagDraw.cpp's layoutFor() on the landscape canvas, one
    question of each kind of picture. `answered` is the button pressed,
    `level` Mix Bag's own and `goal` its dots."""
    import math
    ask, icon, _, text, subject, answers, right, fact = MIXBAG_ASKED[kind]
    im, d = blank(); topbar(d, "Mix Bag")
    title = ask
    d.text((10, 34), title, font=F2, fill=TEXT)
    dots = 10 + d.textlength(title, font=F2) + 8
    d.text((dots, 32), "Level %d" % level, font=F1, fill=MUTED)
    level_dots(d, dots, 47, goal)
    # Right: the score over the five misses, and in Timed the clock beside them.
    line = "Correct %d" % score
    d.text((310 - d.textlength(line, font=F1), 33), line, font=F1, fill=TEXT)
    _mixbag_misses(d, 253, 43, misses)
    if clock:
        d.text((242 - d.textlength(clock, font=F2), 34), clock, font=F2, fill=TEXT)
    px, py, pw, ph = 8, 54, 304, 86
    d.rounded_rectangle([px - 1, py - 1, px + pw, py + ph], 9, fill=PANEL, outline=OUTLINE)
    wide = kind in ("counting", "colormix")
    beside = kind in ("flags", "time", "fractions")
    tx, tw = (px + 6, pw - 12) if wide else (px + 98, pw - 104) if beside else (px + 64, pw - 70)
    if beside:
        cx, cy = px + 48, py + ph // 2
        if kind == "flags":
            d.rectangle([cx - 42, cy - 32, cx + 41, cy + 31], outline=OUTLINE)
            f = art("mnf_flag_br")
            if f: im.paste(f, (cx - 40, cy - 30), f)
        elif kind == "time":
            _mixbag_clock(d, cx, cy, 38, 4 * 60 + 30)
        else:
            _idisc(d, cx, cy, 38, WHITE)
            d.pieslice([cx - 38, cy - 38, cx + 38, cy + 38], -90, 180, fill=ACCENT)
            d.ellipse([cx - 38, cy - 38, cx + 38, cy + 38], outline=(0, 0, 0))
            for k in range(4):
                a = -math.pi / 2 + k * math.pi / 2
                d.line([(cx, cy), (cx + 38 * math.cos(a), cy + 38 * math.sin(a))], fill=(0, 0, 0))
    elif not wide:
        ix, iy = px + 8, py + (ph - 48) // 2
        d.rounded_rectangle([ix, iy, ix + 47, iy + 47], 6, fill=BLUE)
        launcher_icon(d, icon, ix + 24, iy + 24, BLUE)
    lines = _quiz_wrap(d, text, tw, F2)
    sub_f = F4 if subject and d.textlength(subject, font=F4) <= tw else F2
    sub_h = (26 if sub_f is F4 else 16) if subject else 0
    top = py + 3 if wide else py + 3 + max(0, (64 - 16 * len(lines) - sub_h) // 2)
    for i, line in enumerate(lines):
        d.text((tx + (tw - d.textlength(line, font=F2)) / 2, top + i * 16 - 1), line, font=F2, fill=TEXT)
    if subject:
        d.text((tx + (tw - d.textlength(subject, font=sub_f)) / 2, top + 16 * len(lines)), subject,
               font=sub_f, fill=TEXT)
    if kind == "counting":
        # Four full blocks of ten and three over: MixBagDraw's Blocks.
        step, pitch = 27, 9
        n, left = 5, 43
        x0 = px + (pw - n * step) // 2
        for b in range(n):
            here = min(10, left); left -= here
            d.rounded_rectangle([x0 + b * step + 1, py + 21, x0 + b * step + step - 4, py + 66], 4,
                                fill=SURFACE)
            for k in range(here):
                _idisc(d, x0 + b * step + 8 + (k % 2) * pitch, py + 26 + (k // 2) * pitch, 3, ACCENT)
    if kind == "colormix":
        for x, c, name in ((px + 70, (225, 30, 30), "red"), (px + 164, (250, 220, 30), "yellow")):
            d.rounded_rectangle([x, py + 24, x + 65, py + 53], 6, fill=c, outline=OUTLINE)
            d.text((x + 33 - d.textlength(name, font=F1) / 2, py + 56), name, font=F1, fill=TEXT)
        d.text((px + 146, py + 26), "+", font=F4, fill=TEXT)
    if answered is None:
        note, ink = ["Tap the answer"], MUTED
    elif fact:
        note, ink = _quiz_wrap(d, fact, tw, F1)[:2], TEXT
    elif answered == right:
        note, ink = ["Correct!"], TEXT
    else:
        note, ink = ["It was %s" % right], TEXT
    ny = py + ph - 21 + (0 if len(note) == 2 else 8)
    for i, line in enumerate(note):
        d.text((tx + (tw - d.textlength(line, font=F1)) / 2, ny + i * 10 - 1), line, font=F1, fill=ink)
    for i, a in enumerate(answers):
        r = (8 + (i % 2) * 155, 144 + (i // 2) * 46, 149, 38)
        fill = ACCENT
        if answered is not None:
            fill = SUCCESS if a == right else ERROR if a == answered else SURFACE
        ink = on_fill(fill) if fill != SURFACE else MUTED
        button(d, r, "", fill, ink, F2)
        left = 11 if fill in (SUCCESS, ERROR) else 0
        d.text((r[0] + left + (r[2] - left - d.textlength(a, font=F2)) / 2, r[1] + 10), a, font=F2, fill=ink)
        if fill == SUCCESS:
            _mixbag_tick(d, r[0] + 9, r[1] + 19, ink)
        elif fill == ERROR:
            _mixbag_cross(d, r[0] + 9, r[1] + 19, 9, ink)
    return im


def _mixbag_cross(d, cx, cy, size, ink):
    """MixBagLayout::drawCross()."""
    for dy in range(-(size // 2), size // 2 + 1):
        for dx in (abs(dy), abs(dy) - 1 if dy else 1):
            d.point([(cx - dx, cy + dy), (cx + dx, cy + dy)], fill=ink)


def _mixbag_tick(d, cx, cy, ink):
    """Ui::drawTick()."""
    for k in range(2):
        d.line([(cx - 3, cy + k), (cx - 1, cy + 2 + k), (cx + 3, cy - 2 + k)], fill=ink)


def _mixbag_misses(d, x, y, used, step=12):
    """The five wrong answers a game has: a used one is a solid square with a
    cross cut in it, one still left an empty square."""
    for i in range(5):
        x0 = x + i * step
        if i < used:
            d.rectangle([x0, y, x0 + 8, y + 8], fill=ERROR)
            _mixbag_cross(d, x0 + 4, y + 4, 5, on_fill(ERROR))
        else:
            d.rectangle([x0, y, x0 + 8, y + 8], outline=MUTED)


def _mixbag_way(d, x, y, timed):
    """MixBagDraw.cpp's drawWay(), 74 by 66: a question over four answers, the
    right one ticked, and Timed's stopwatch."""
    d.rounded_rectangle([x, y, x + 73, y + 31], 5, fill=SURFACE)
    d.text((x + (18 if timed else 37), y + 16), "?", font=F4, fill=TEXT, anchor="mm")
    for i in range(4):
        x0, y0 = x + (i % 2) * 39, y + 36 + (i // 2) * 16
        fill = SUCCESS if i == 1 else ACCENT
        d.rounded_rectangle([x0, y0, x0 + 34, y0 + 12], 3, fill=fill)
        if i == 1:
            _mixbag_tick(d, x0 + 17, y0 + 6, on_fill(fill))
    if timed:
        wx, wy, rim = x + 53, y + 17, read_on(WARN, SURFACE)
        d.rectangle([wx - 2, wy - 17, wx + 2, wy - 13], fill=rim)
        _idisc(d, wx, wy, 13, rim)
        _idisc(d, wx, wy, 10, (236, 243, 250))
        d.rectangle([wx - 1, wy - 8, wx, wy], fill=(0, 0, 0))
        d.rectangle([wx, wy - 1, wx + 6, wy], fill=(0, 0, 0))


def mixbag_modes(level=4, last=0):
    """Mix Bag opens on the two ways to play, each a Ui::ModeCard."""
    im, d = blank(); topbar(d, "Mix Bag")
    head = "How do you want to play?"
    d.text((W / 2, 47), head, font=F2, fill=TEXT, anchor="mm")
    for i, (name, line) in enumerate((("Practice", "No clock"), ("Timed", "Two minutes"))):
        x, y, w, h = 14 + i * 150, 64, 142, 152
        edge = ACCENT if i == last else OUTLINE
        if i == last:
            d.rounded_rectangle([x - 2, y - 2, x + w + 1, y + h + 1], 10, fill=edge)
        else:
            d.rounded_rectangle([x + 2, y + 3, x + w + 1, y + h + 2], 8, fill=shade(BG, 45))
        d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 8, fill=PANEL, outline=edge)
        _mixbag_way(d, x + 34, y + 9, i == 1)
        cx = x + w / 2
        d.text((cx, 159), name, font=F4, fill=TEXT, anchor="mm")
        d.text((cx, 183), line, font=F2, fill=on_fill_soft(PANEL), anchor="mm")
        d.text((cx, 206), "Level %d" % level, font=F1, fill=TEXT, anchor="mm")
    d.text((W / 2, 228), "Five wrong answers end the game", font=F1, fill=MUTED, anchor="mm")
    return im


MIXBAG_RESULT = (("Numbers", 4, 4), ("Fractions", 1, 3), ("Time", 3, 3), ("Words", 2, 3),
                 ("Places", 1, 2), ("Living things", 2, 2), ("Science", 1, 2))


def mixbag_result(rows=MIXBAG_RESULT, why="Five wrong answers", best="Best 18"):
    """How it ended: right out of asked in each subject. A right answer is a
    solid cell with a tick, a wrong one an empty cell with a cross."""
    im, d = blank(); topbar(d, "Mix Bag")
    right = sum(r for _, r, _ in rows)
    d.text((10, 33), "%d right" % right, font=F4, fill=TEXT)
    d.text((310 - d.textlength(why, font=F1), 36), why, font=F1, fill=MUTED)
    d.text((310 - d.textlength(best, font=F2), 45), best, font=F2, fill=TEXT)
    bx, bw, pitch = 106, 142, 18
    most = max(a for _, _, a in rows)
    unit = min(28, bw // max(1, most))
    for i, (name, r, a) in enumerate(rows):
        y = 66 + i * pitch
        d.text((10, y - 1), name, font=F2, fill=TEXT if a else MUTED)
        if not a:
            d.text((bx, y + 3), "not asked", font=F1, fill=MUTED)
            continue
        for k in range(a):
            x0, x1, y1 = bx + k * unit, bx + (k + 1) * unit - 3, y + 14
            cx, cy = (x0 + x1) // 2, y + 7
            if unit < 14:       # too narrow for a mark: solid or empty says it
                d.rectangle([x0, y, x1, y1], fill=SUCCESS if k < r else None, outline=SUCCESS if k < r else ERROR)
                continue
            if k < r:
                d.rectangle([x0, y, x1, y1], fill=SUCCESS)
                for j in range(2):
                    d.line([(cx - 4, cy + j), (cx - 1, cy + 3 + j), (cx + 4, cy - 3 + j)], fill=on_fill(SUCCESS))
            else:
                d.rectangle([x0, y, x1, y1], outline=ERROR)
                _mixbag_cross(d, cx, cy, 7, ERROR)
        s = "%d of %d" % (r, a)
        d.text((310 - d.textlength(s, font=F2), y - 1), s, font=F2, fill=TEXT)
    _mixbag_foot(d, "Over time")
    return im


def _mixbag_foot(d, middle):
    """MixBagLayout::footRect(): three buttons in a row."""
    for i, name in enumerate(("Play again", middle, "Home")):
        button(d, (8 + i * 104, 199, 96, 36), name, SURFACE if i else ACCENT, TEXT if i else on_fill(ACCENT), F2)


MIXBAG_DAYS = (40, 55, 50, 62, 60, 71, 68, 75, 72, 80, 78, 84)


def mixbag_days():
    """The page behind the chart: a bar a day, its height the share right."""
    im, d = blank(); topbar(d, "Mix Bag")
    button(d, (8, 34, 44, 28), "<", SURFACE, TEXT, F2)
    button(d, (268, 34, 44, 28), ">", SURFACE, TEXT, F2)
    head, line = "All subjects", "69% right, 212 questions"
    d.text((160 - d.textlength(head, font=F4) / 2, 35), head, font=F4, fill=TEXT)
    d.text((160 - d.textlength(line, font=F2) / 2, 66), line, font=F2, fill=TEXT)
    x0, y0, w, h = 34, 88, 276, 93
    for pct in (0, 50, 100):
        y = y0 + h - h * pct // 100
        d.line([(x0, y), (x0 + w - 1, y)], fill=OUTLINE)
        d.text((x0 - 4 - d.textlength(str(pct), font=F1), y - 6), str(pct), font=F1, fill=MUTED)
    slot = w // len(MIXBAG_DAYS)
    for i, pct in enumerate(MIXBAG_DAYS):
        d.rectangle([x0 + i * slot + 1, y0 + h - h * pct // 100, x0 + i * slot + slot - 3, y0 + h - 1], fill=ACCENT)
    d.text((x0, y0 + h + 3), "Dec 9", font=F1, fill=MUTED)
    last = "Dec 22"
    d.text((x0 + slot * len(MIXBAG_DAYS) - d.textlength(last, font=F1), y0 + h + 3), last, font=F1, fill=MUTED)
    _mixbag_foot(d, "Results")
    return im


def _mixbag_clock(d, cx, cy, r, minutes):
    """MixBagDraw.cpp's clock: TimeGame's face, its proportions at this size."""
    import math
    _idisc(d, cx, cy, r + 3, SURFACE)
    _idisc(d, cx, cy, r, (248, 248, 240))
    ink = (24, 28, 32)
    for k in range(12):
        a = -math.pi / 2 + k * math.pi / 6
        d.line([(cx + math.cos(a) * (r - 6), cy + math.sin(a) * (r - 6)),
                (cx + math.cos(a) * (r - 2), cy + math.sin(a) * (r - 2))], fill=ink)
    inset = r * 30 // 43
    for dx, dy, s in ((0, -inset, "12"), (inset, 0, "3"), (0, inset, "6"), (-inset, 0, "9")):
        d.text((cx + dx - d.textlength(s, font=F1) / 2, cy + dy - 6), s, font=F1, fill=ink)
    h, m = divmod(minutes, 60)
    for a, n, c in ((-math.pi / 2 + (h + m / 60) * math.pi / 6, r * 20 // 43, ink),
                    (-math.pi / 2 + m * math.pi / 30, r * 32 // 43, (200, 40, 40))):
        for k in range(2):
            d.line([(cx + k, cy), (cx + k + math.cos(a) * n, cy + math.sin(a) * n)], fill=c)
    _idisc(d, cx, cy, 3, ink)


# quiz, launcher icon, level, question, large line, answers, the right one,
# the fact said after. The questions are the courses' own.
MIXBAG_ASKED = {
    "space": ("Space", "Space", 2, "Where is the ozone layer?", "",
              ["Stratosphere", "Troposphere", "Mesosphere", "Exosphere"], "Stratosphere",
              "Ozone up there soaks up the Sun's ultraviolet light before it reaches us."),
    "flags": ("Flags", "Flag", 1, "Which country's flag is this?", "",
              ["Argentina", "Brazil", "Italy", "Canada"], "Brazil", ""),
    "time": ("Time", "Time", 2, "Which time is shown?", "",
             ["5:30", "4:30", "6:20", "4:06"], "4:30", ""),
    "fractions": ("Fractions", "Fractions", 2, "What part is shaded?", "",
                  ["1/4", "3/4", "3/1", "2/4"], "3/4", ""),
    "counting": ("Counting", "Counting", 6, "How many dots?", "",
                 ["34", "43", "53", "42"], "43", ""),
    "colormix": ("Color Mix", "ColorMix", 1, "What do you get?", "",
                 ["green", "orange", "purple", "pink"], "orange", ""),
    "math": ("Math", "Math", 4, "Work it out", "8 + 7 = ?",
             ["14", "15", "16", "5"], "15", ""),
}


def mixbag_answered():
    """Mix Bag: the fact, after a right answer."""
    return mixbag("space", answered="Stratosphere", score=8, goal=4)


def mixbag_flag():
    """Mix Bag: a picture question."""
    return mixbag("flags")


def animals(answered=False):
    """Animals: AnimalsGame.cpp's rects, which are Space's. The still is level
    1's whale, with the mistake players make -- Fish -- offered first among
    the wrong ones; `answered` puts the group's fact in the strip, two lines
    of font 1 at noteRect(), as Space's does."""
    im, d = blank(); topbar(d, "Animals")
    _quiz_header(d, "Level 1", "Correct 9" if answered else "Correct 8",
                 "Streak 4" if answered else "Streak 3", "Best 12", 4 if answered else 3)
    _quiz_panel_text(d, (20, 66, 280, 58), "What kind of animal is a whale?", F2, 18)
    if answered:
        fact = "Mammals have hair or fur and feed their babies milk. Whales and bats are mammals."
        for i, line in enumerate(_quiz_wrap(d, fact, 292, F1)[:2]):
            d.text((W / 2 - d.textlength(line, font=F1) / 2, 125 + i * 10), line,
                   font=F1, fill=SUCCESS)
    else:
        p = goal_words(3, 1)
        d.text((W / 2 - d.textlength(p, font=F2) / 2, 126), p, font=F2, fill=WARN)
    _quiz_buttons(d, ANIMALS_ANSWERS, "Mammal", big=False)
    return im


def animals_answered():
    """Animals: the fact after an answer."""
    return animals(True)


def _spanish_screen(prompt, subject, answers, correct, chosen, header, strip, strip_col,
                    tip=None, goal=3):
    """Spanish: SpanishGame.cpp's rects, which are Space's. The prompt at font
    2 near the top of the panel and the word at font 4 under it; the strip is
    one line of font 2 before an answer and two of font 1 after one -- the
    pair, then the topic's tip. The marks over the letters are drawn here by
    the font, and on the panel by drawWord(); look at the PC build for those."""
    im, d = blank(); topbar(d, "Spanish")
    _quiz_header(d, *header, goal)
    d.rounded_rectangle([20, 66, 300, 124], 8, fill=PANEL, outline=OUTLINE)
    d.text((W / 2 - d.textlength(prompt, font=F2) / 2, 70), prompt, font=F2, fill=MUTED)
    d.text((W / 2 - d.textlength(subject, font=F4) / 2, 94), subject, font=F4, fill=TEXT)
    if tip is None:
        strip = goal_words(goal, header[0], strip)
        d.text((W / 2 - d.textlength(strip, font=F2) / 2, 126), strip, font=F2, fill=strip_col)
    else:
        d.text((W / 2 - d.textlength(strip, font=F1) / 2, 125), strip, font=F1, fill=strip_col)
        d.text((W / 2 - d.textlength(tip, font=F1) / 2, 135), tip, font=F1, fill=MUTED)
    for i, a in enumerate(answers):
        r = (18 + (i % 2) * 152, QUIZ_BTN_TOP + (i // 2) * 46, 132, QUIZ_BTN_H)
        fill = ACCENT
        if correct is not None and a == correct:
            fill = SUCCESS
        elif chosen is not None and a == chosen:
            fill = ERROR
        f = F2 if d.textlength(a, font=F2) <= r[2] - 12 else F1
        button(d, r, a, fill, on_fill(fill), f)
    return im


def spanish(answered=False):
    """Spanish: the Spanish word, pick what it means (level 4, Animals)."""
    answers = ["the cat", "the bird", "the duck", "the mouse"]
    if not answered:
        return _spanish_screen("What does this mean?", "el pájaro", answers, None, None,
                               ("Level 4", "Correct 9", "Streak 3", "Best 14"),
                               "Tap the answer", MUTED)
    return _spanish_screen("What does this mean?", "el pájaro", answers, "the bird", None,
                           ("Level 4", "Correct 10", "Streak 4", "Best 14"),
                           "el pájaro = the bird", SUCCESS,
                           "El and la both mean the. Learn them together.", goal=4)


def spanish_say(answered=True):
    """Spanish: the other way round, answered wrongly -- the pair still
    teaches the word (level 9, Days of the week)."""
    answers = ["martes", "jueves", "miércoles", "sábado"]
    if not answered:
        return _spanish_screen("Say it in Spanish:", "Wednesday", answers, None, None,
                               ("Level 9", "Correct 22", "Streak 5", "Best 31"),
                               "Tap the answer", MUTED)
    return _spanish_screen("Say it in Spanish:", "Wednesday", answers, "miércoles", "jueves",
                           ("Level 9", "Correct 22", "Streak 0", "Best 31"),
                           "miércoles = Wednesday", ERROR,
                           "Spanish days start with a small letter.", goal=1)


def _roman_screen(prompt, subject, answers, correct, level, key, rule, note, note_col,
                  note_big=False, goal=3):
    im, d = blank(); topbar(d, "Roman Numerals")
    head = "Level %d" % level
    d.text((10, 32), head, font=F2, fill=TEXT)
    level_dots(d, 10 + d.textlength(head, font=F2) + 7, 41, goal)
    if note_big:
        note = goal_words(goal, level, note)
    right = "Correct 12  Best 18"
    d.text((W - 10 - d.textlength(right, font=F2), 32), right, font=F2, fill=TEXT)
    # The key strip: the symbols in play, and the rule for this level. Both
    # belong to the LEVEL, which is why the firmware repaints them only when it
    # changes rather than once a question.
    d.text((W / 2 - d.textlength(key, font=F1) / 2, 50), key, font=F1, fill=TEXT)
    d.text((W / 2 - d.textlength(rule, font=F1) / 2, 61), rule, font=F1, fill=MUTED)
    d.rounded_rectangle([20, 74, 300, 124], 8, fill=PANEL, outline=OUTLINE)
    d.text((W / 2 - d.textlength(prompt, font=F2) / 2, 77), prompt, font=F2, fill=MUTED)
    d.text((W / 2 - d.textlength(subject, font=F4) / 2, 95), subject, font=F4, fill=TEXT)
    if note:
        # The prompt before an answer is font 2; the decomposition after one is
        # two lines of font 1. Same strip, different heights, which is why the
        # firmware clears it whole rather than trusting a glyph background.
        f = F2 if note_big else F1
        d.text((W / 2 - d.textlength(note, font=f) / 2, 125), note, font=f, fill=note_col)
    _quiz_buttons(d, answers, correct)
    return im


def roman(answered=True):
    """Roman Numerals: read one, answered, with the decomposition underneath."""
    if not answered:
        return _roman_screen("What number is this?", "XIV", ["14", "16", "15", "11"], None,
                             2, "I=1   V=5   X=10",
                             "A smaller sign BEFORE a bigger one is taken away.",
                             "Tap the answer", WARN, note_big=True)
    return _roman_screen("What number is this?", "XIV", ["14", "16", "15", "11"], "14",
                         2, "I=1   V=5   X=10",
                         "A smaller sign BEFORE a bigger one is taken away.",
                         "XIV = X + IV = 10 + 4 = 14", SUCCESS, goal=4)


def roman_write():
    """Roman Numerals: the other direction, unanswered.

    XXXXIV is on a button on purpose: the wrong answers here are the mistakes a
    young player actually makes, not four numbers picked at random.
    """
    return _roman_screen("Write this in Roman numerals", "44",
                         ["XLIV", "XXXXIV", "LIV", "XLVI"], None,
                         3, "I=1   V=5   X=10   L=50",
                         "XL is 10 before 50 = 40. LX is 50 and 10 = 60.",
                         "Tap the answer", WARN, note_big=True)


# --- Sign ABC ----------------------------------------------------------------
#
# Geometry restated from SignDraw.cpp's constants, which derive it from the
# hand size: a 2x hand card at the left (8,54,144,180), letter keys 72x71 in a
# 2x2 from (160,84), in a Find question four 74x98 hand cards along the bottom
# at y=136, and on the Lessons screen two rows of four 70x58 tiles from y=60,
# 82 apart. The hands are the real map-n-flag artwork, tinted in the theme's
# ink on its panel the way Ui::drawCountryImageTintedScaled() paints them.

F_SIGN_BIG = font(44, True)


def _sign_chrome(d, header, chip=True):
    topbar(d, "Sign ABC")
    d.text((8, 33), header, font=F2, fill=TEXT)
    if chip:
        button(d, (248, 31, 64, 18), "Lessons")


def _sign_card(im, d, rect, letter, scale):
    x, y, w, h = rect
    d.rectangle([x, y, x + w - 1, y + h - 1], fill=PANEL, outline=OUTLINE)
    hand = tinted("mnf_asl_%s" % letter.lower(), TEXT)
    if hand:
        hand = hand.resize((hand.width * scale, hand.height * scale), Image.NEAREST)
        im.paste(hand, (x + (w - hand.width) // 2, y + (h - hand.height) // 2), hand)


def _sign_letter(d, letter, cx, cy):
    d.text((cx - d.textlength(letter, font=F_SIGN_BIG) / 2, cy - 26), letter,
           font=F_SIGN_BIG, fill=TEXT)


def _sign_centred(d, text, cx, cy, col, f=F2):
    d.text((cx - d.textlength(text, font=f) / 2, cy - f.size / 2 - 1), text, font=f, fill=col)


def _sign_key(i):
    return (160 + (i % 2) * 80, 84 + (i // 2) * 79, 72, 71)


def signs_lessons():
    """Sign ABC: the course. Two lessons passed, the third is next."""
    im, d = blank(); _sign_chrome(d, "2 of 7 lessons done", chip=False)
    passed = 2
    for i in range(8):
        x, y = 8 + (i % 4) * 78, 60 + (i // 4) * 82
        if i == 7:
            label, status, is_open = "Practice", "all you know", True
            fill, ink = PANEL, TEXT
        else:
            label = " ".join(chr(65 + c) for c in range(i * 4, min(26, i * 4 + 4)))
            done, nxt = i < passed, i == passed
            status = "done" if done else "next" if nxt else "locked"
            is_open = i <= passed
            fill = SUCCESS if done else ACCENT if nxt else PANEL
            ink = (0, 0, 0) if done else (255, 255, 255) if nxt else MUTED
        button(d, (x, y, 70, 58), label, fill, ink)
        _sign_centred(d, status, x + 35, y + 58 + 9, TEXT if is_open else MUTED, F1)
    return im


def signs_teach(letter="J", lesson=3):
    """Sign ABC: a lesson teaching its new hands before any question. The
    note under the letter is the firmware's: J and Z say they move."""
    first = (lesson - 1) * 4
    last = min(25, first + 3)
    im, d = blank(); _sign_chrome(d, "Lesson %d: %s to %s" % (lesson, chr(65 + first), chr(65 + last)))
    _sign_card(im, d, (8, 54, 144, 180), letter, 2)
    _sign_letter(d, letter, 236, 82)
    index = ord(letter) - 65 - first
    moves = letter in "JZ"
    notes = (("This one moves:", ACCENT), ("draw it in the air", ACCENT)) if moves else             (("Make it with", TEXT), ("your own hand", TEXT))
    _sign_centred(d, "New hand %d of %d" % (index + 1, last - first + 1), 236, 118, MUTED)
    for (text, col), y in zip(notes, (136, 152)):
        _sign_centred(d, text, 236, y, col)
    button(d, _sign_key(2), "< Back", tc=MUTED if index == 0 else TEXT)
    is_last = index == last - first
    button(d, _sign_key(3), "Quiz me" if is_last else "Next >",
           ACCENT if is_last else PANEL, (255, 255, 255) if is_last else TEXT)
    return im


def signs_quiz(letter="M", options="NMAP", chosen="N", header="Lesson 4 quiz: 3 of 6"):
    """Sign ABC: the lesson's quiz, which letter is this hand? The still is
    answered wrongly, so the right one is lit and the prompt says which it
    was; chosen=None draws the question before any answer."""
    im, d = blank(); _sign_chrome(d, header)
    _sign_card(im, d, (8, 54, 144, 180), letter, 2)
    if chosen is None:
        _sign_centred(d, "Which letter?", 236, 66, TEXT)
    elif chosen == letter:
        _sign_centred(d, "Yes! That's %s" % letter, 236, 66, SUCCESS)
    else:
        _sign_centred(d, "That's %s" % letter, 236, 66, WARN)
    for i, lab in enumerate(options):
        state = 0 if chosen is None else 1 if lab == letter else 2 if lab == chosen else 0
        fill = SUCCESS if state == 1 else ERROR if state == 2 else PANEL
        button(d, _sign_key(i), lab, fill, (0, 0, 0) if state else TEXT, F_SIGN_BIG)
    return im


def signs_find():
    """Sign ABC: the other way round, which hand is this letter?"""
    im, d = blank(); _sign_chrome(d, "Lesson 6 quiz: 4 of 6")
    _sign_centred(d, "Which hand is this letter?", W // 2, 66, TEXT)
    _sign_letter(d, "V", W // 2, 105)
    for i, letter in enumerate("KVRU"):
        _sign_card(im, d, (6 + i * 78, 136, 74, 98), letter, 1)
    return im


def signs_result():
    """Sign ABC: a lesson passed, the next one open."""
    im, d = blank(); _sign_chrome(d, "Lesson 3")
    _sign_centred(d, "Well done!", W // 2, 84, SUCCESS, F4)
    _sign_centred(d, "6 of 6 right", W // 2, 116, TEXT)
    _sign_centred(d, "Lesson 4 is open", W // 2, 140, MUTED)
    button(d, (20, 166, 132, 54), "Next lesson", ACCENT, (255, 255, 255))
    button(d, (168, 166, 132, 54), "Lessons")
    return im


# ------------------------------------------------------------- Shape & Color
#
# The point tables are the ones in ShapeColorGame.cpp, as hundredths of the
# radius. Restated rather than shared because this file cannot include a C
# header -- if you change one, change both.

SHAPE_POLYS = {
    "star": [(0, -100), (22, -31), (95, -31), (36, 12), (59, 81),
             (0, 38), (-59, 81), (-36, 12), (-95, -31), (-22, -31)],
    "pinwheel": [(0, -100), (26, -26), (100, 0), (26, 26),
                 (0, 100), (-26, 26), (-100, 0), (-26, -26)],
    "cross": [(-33, -100), (33, -100), (33, -33), (100, -33), (100, 33), (33, 33),
              (33, 100), (-33, 100), (-33, 33), (-100, 33), (-100, -33), (-33, -33)],
    "arrow": [(-90, -40), (20, -40), (20, -90), (100, 0), (20, 90), (20, 40), (-90, 40)],
    "trapezium": [(-55, -60), (55, -60), (100, 60), (-100, 60)],
}


def _regular(n, xs=100, ys=100, flat_bottom=True):
    start = -math.pi / 2 + (math.pi / n if (n % 2 == 0 and flat_bottom) else 0)
    return [(math.cos(start + i * 2 * math.pi / n) * xs,
             math.sin(start + i * 2 * math.pi / n) * ys) for i in range(n)]


SHAPE_POLYS["kite"] = [(0, -100), (62, -30), (0, 100), (-62, -30)]
SHAPE_POLYS["pentagon"] = _regular(5)
SHAPE_POLYS["hexagon"] = _regular(6)
SHAPE_POLYS["heptagon"] = _regular(7)
SHAPE_POLYS["octagon"] = _regular(8)
SHAPE_POLYS["diamond"] = _regular(4, 76, 100, False)
SHAPE_POLYS["oval"] = _regular(20, 100, 58)


def _shape(d, name, cx, cy, size, col, filled):
    if name == "circle":
        box = [cx - size, cy - size, cx + size, cy + size]
        d.ellipse(box, fill=col if filled else None, outline=col, width=2)
        return
    if name in ("square", "rectangle"):
        hw = size
        hh = size if name == "square" else size * 6 // 10
        box = [cx - hw, cy - hh, cx + hw, cy + hh]
        d.rounded_rectangle(box, 3, fill=col if filled else None, outline=col, width=2)
        return
    if name == "triangle":
        pts = [(cx, cy - size), (cx + size, cy + size), (cx - size, cy + size)]
    else:
        pts = [(cx + x * size / 100, cy + y * size / 100) for x, y in SHAPE_POLYS[name]]
    d.polygon(pts, fill=col if filled else None, outline=col)


def _shape_screen(level, names, order, matched, stats):
    im, d = blank(); topbar(d, "Shape & Color")
    head = "Tap a shape, then its matching outline"
    d.text((W / 2 - d.textlength(head, font=F2) / 2, 34), head, font=F2, fill=TEXT)
    x = W - 8 - d.textlength(stats, font=F1)
    d.text((x, 50), stats, font=F1, fill=TEXT)
    level_dots(d, x - 7 - GOAL_W, 54, 2)
    tight = level == 6   # Concave or convex: ShapesCourse::LEVELS
    cols = [(225, 60, 80), (42, 117, 213), (39, 157, 112), (244, 188, 48)]
    for i, (label, shape, concave) in enumerate(names):
        r = (16, 64 + i * 43, 136, 38)
        done = i in matched
        d.rounded_rectangle([r[0], r[1], r[0] + r[2], r[1] + r[3]], 6, fill=PANEL,
                            outline=(45, 154, 96) if done else OUTLINE)
        if not done:
            _shape(d, shape, r[0] + (22 if tight else 24), r[1] + r[3] // 2,
                   11 if tight else 13, cols[i], True)
            d.text((r[0] + (38 if tight else 42), r[1] + 14), label, font=F1, fill=TEXT)
            if tight:
                tag = "concave" if concave else "convex"
                d.text((r[0] + r[2] - 5 - d.textlength(tag, font=F1), r[1] + 14),
                       tag, font=F1, fill=MUTED)
        else:
            d.text((r[0] + (38 if tight else 42), r[1] + 12), "matched", font=F2, fill=TEXT)
        t = (168, 64 + i * 43, 136, 38)
        j = order[i]
        d.rounded_rectangle([t[0], t[1], t[0] + t[2], t[1] + t[3]], 6, fill=SURFACE,
                            outline=(214, 214, 214))
        _shape(d, names[j][1], t[0] + 28, t[1] + t[3] // 2, 13,
               cols[j] if j in matched else (100, 104, 112), j in matched)
        d.text((t[0] + 54, t[1] + 12), "target", font=F2, fill=MUTED)
    return im


def shapes():
    """Shape & Color, level 1: colour and shape together."""
    return _shape_screen(
        1,
        [("red circle", "circle", False), ("blue square", "square", False),
         ("green triangle", "triangle", False), ("yellow star", "star", True)],
        [1, 0, 3, 2], {0}, "Level 1   Taps 3   Best 8")


def shapes_concave():
    """Shape & Color, level 6: two concave, two convex, and the word on the row.

    The shapes are from ShapesCourse.h's level 6 pool, four of each kind."""
    return _shape_screen(
        6,
        [("cross", "cross", True), ("hexagon", "hexagon", False),
         ("pinwheel", "pinwheel", True), ("kite", "kite", False)],
        [2, 3, 0, 1], set(), "Level 6   Taps 0   Best 8")



# MultiplicationCourse.h's Screen block: the operator stands at a fixed x,
# the left number right-aligned OP_GAP before it and the rest left-aligned
# OP_GAP after, so the sign does not move from one question to the next.
MULT_OP_X, MULT_OP_GAP = 142, 12
MULT_DIVIDE_BAR_STEP = 3        # MultiplicationGame.cpp: the bar, three times


def multiply(left="56", op="divide", right="8 = ?",
             answers=("6", "7", "9", "8"), correct="7",
             header=("Level 10", "Score 6", "Streak 3", "Best 9"),
             prompt="Tap the answer", answered=False, goal=3):
    """Multiplication: one question, in the same panel and strip as Math.

    The still is level 10, a division. Font 4 has no division sign, so the
    game draws its colon and lays its minus over it three times, 3px apart;
    this does the same with this file's font, which is not the panel's, so
    the sign here is a likeness and not evidence. `op` is "times" for a
    product or a missing number ("? x 7 = 56")."""
    im, d = blank(); topbar(d, "Multiplication")
    _quiz_header(d, *header, goal)
    if prompt == "Tap the answer":
        prompt = goal_words(goal, header[0])
    d.rounded_rectangle([26, 70, 294, 126], 8, fill=PANEL, outline=OUTLINE)
    y = 88
    d.text((MULT_OP_X - MULT_OP_GAP - d.textlength(left, font=F4), y), left, font=F4, fill=TEXT)
    d.text((MULT_OP_X + MULT_OP_GAP, y), right, font=F4, fill=TEXT)
    if op == "times":
        d.text((MULT_OP_X - d.textlength("x", font=F4) / 2, y), "x", font=F4, fill=TEXT)
    else:
        d.text((MULT_OP_X - d.textlength(":", font=F4) / 2, y), ":", font=F4, fill=TEXT)
        for dx in (-MULT_DIVIDE_BAR_STEP, 0, MULT_DIVIDE_BAR_STEP):
            d.text((MULT_OP_X + dx - d.textlength("-", font=F4) / 2, y), "-", font=F4, fill=TEXT)
    _quiz_strip(d, QUIZ_RIGHT if answered else prompt, SUCCESS if answered else WARN)
    _quiz_buttons(d, list(answers), correct)
    return im


def time_game(answered=False):
    """Time.

    The geometry here is taken from TimeGame::drawClock() and answerRect(),
    not approximated, and that matters more than it sounds: this mock-up used
    to draw the dial at cy=100 r=42 and omit the question label entirely, so
    the collision between the clock face and "Which time is shown?" -- which
    was real on every board and severe on the 4-inch -- was invisible in every
    generated screen. A mock-up that leaves out the element being overlapped
    cannot show an overlap.
    """
    im, d = blank(); topbar(d, "Time")
    d.text((10, 35), "Level 1", font=F2, fill=TEXT)
    d.text((10, 52), "Score 1" if answered else "Score 0", font=F2, fill=TEXT)
    level_dots(d, 10, 76, int(answered))
    d.text((W - 10 - d.textlength("Streak 0", font=F2), 35), "Streak 0", font=F2, fill=TEXT)
    d.text((W - 10 - d.textlength("Best 1", font=F2), 52), "Best 1", font=F2, fill=TEXT)

    import math
    cx, cy, r = W // 2, 86, 43
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=WHITE, outline=OUTLINE)
    for h in range(12):
        a = math.radians(h * 30 - 90)
        d.line([(cx + math.cos(a) * (r - 8), cy + math.sin(a) * (r - 8)),
                (cx + math.cos(a) * (r - 3), cy + math.sin(a) * (r - 3))],
               fill=(30, 30, 40))
    for label, off in (("12", (0, -32)), ("3", (32, 0)), ("6", (0, 32)), ("9", (-32, 0))):
        tw = d.textlength(label, font=F2)
        d.text((cx + off[0] - tw / 2, cy + off[1] - 8), label, font=F2, fill=(30, 30, 40))
    # 6:00 -- hour hand down, minute hand up.
    d.line([(cx, cy), (cx, cy + 22)], fill=(30, 30, 40), width=3)
    d.line([(cx, cy), (cx, cy - 32)], fill=(200, 60, 60), width=2)
    d.ellipse([cx - 4, cy - 4, cx + 4, cy + 4], fill=(30, 30, 40))

    q = "Which time is shown?"
    d.text((W / 2 - d.textlength(q, font=F2) / 2, 136), q, font=F2, fill=TEXT)

    if not answered:
        g = goal_words(0, 1)
        d.text((W / 2 - d.textlength(g, font=F2) / 2, 221), g, font=F2, fill=MUTED)

    # Level 1's options: the hour either side, and the hands read the wrong
    # way round (TimeCourse::swapped(): 6:00 so read is 12:30).
    for i, a in enumerate(["6:00", "12:30", "7:00", "5:00"]):
        r2 = (18 + (i % 2) * 152, 152 + (i // 2) * 34, 132, 30)
        ok = answered and a == "6:00"
        button(d, r2, a, SUCCESS if ok else PANEL, ink_for(SUCCESS) if ok else TEXT)
    return im


def whack(moles=None, score="Score 12", clock="0:18"):
    im, d = blank(); topbar(d, "Whack A Mole")
    d.text((10, 36), score, font=F2, fill=TEXT)
    d.text((W - 10 - d.textlength(clock, font=F2), 36), clock, font=F2, fill=TEXT)
    GRID, CELL = 9, 20
    gx, gy = (W - GRID * CELL) // 2, 58
    d.rectangle([gx, gy, gx + GRID * CELL, gy + GRID * CELL], outline=OUTLINE)
    for i in range(1, GRID):
        d.line([(gx + i * CELL, gy), (gx + i * CELL, gy + GRID * CELL)], fill=(48, 52, 62))
        d.line([(gx, gy + i * CELL), (gx + GRID * CELL, gy + i * CELL)], fill=(48, 52, 62))
    for (r, c) in ([(2, 3), (5, 6), (7, 1)] if moles is None else moles):
        x, y = gx + c * CELL, gy + r * CELL
        d.ellipse([x + 3, y + 3, x + CELL - 3, y + CELL - 3], fill=(255, 246, 178), outline=(120, 110, 60))
        d.ellipse([x + 7, y + 8, x + 9, y + 10], fill=(60, 50, 20))
        d.ellipse([x + 12, y + 8, x + 14, y + 10], fill=(60, 50, 20))
    return im


def microku(grid=None, selected=None):
    im, d = blank(); topbar(d, "Microku")
    size, cell = 4, 32
    gs = size * cell
    sx, sy = (W - gs) // 2, 58
    if grid is None:
        grid = [[1, 0, 3, 0], [0, 4, 0, 2], [2, 0, 4, 0], [0, 3, 0, 1]]
    for r in range(size):
        for c in range(size):
            x, y = sx + c * cell, sy + r * cell
            d.rectangle([x, y, x + cell, y + cell],
                        fill=PANEL if (r, c) == selected else SURFACE, outline=OUTLINE)
            if grid[r][c]:
                d.text((x + cell / 2 - 4, y + cell / 2 - 7), str(grid[r][c]), font=F2, fill=TEXT)
    for i in range(0, size + 1, 2):
        d.line([(sx + i * cell, sy), (sx + i * cell, sy + gs)], fill=TEXT, width=2)
        d.line([(sx, sy + i * cell), (sx + gs, sy + i * cell)], fill=TEXT, width=2)
    w, gap = 46, 12
    for v in range(1, 5):
        button(d, (8 + (v - 1) * (w + gap), 205, w, 30), str(v))
    return im


# CountingGame.cpp's screen, top to bottom. The panel ends two rows above the
# strip and the strip two rows above the buttons, both derived there from the
# button row, and every picture is centred on the panel's middle.
CNT_PROMPT_CY, CNT_PROMPT_W = 45, W - 32
CNT_PANEL = (18, 76, 284, 90)
CNT_STRIP_CY = 177
CNT_CX, CNT_CY = 18 + 284 // 2, 76 + 90 // 2
# Its five dot colours, RGB565 as the panel expands them; and the ring round
# a dot is TFT_DARKGREY, a constant there rather than a theme role.
CNT_DOTS_565 = (0xE8E4, 0x24BD, 0x05D1, 0xFEC0, 0xAA9F)
CNT_DOT_EDGE = (123, 125, 123)


def _cnt_dot(d, x, y, r, fill):
    d.ellipse([x - r, y - r, x + r, y + r], fill=fill, outline=CNT_DOT_EDGE)


def _cnt_picture(d, picture, shown):
    """drawPicture(): the row, the ten-frame, the twenty-frame and the rods.
    Empty slots of a frame are rings in the outline colour, and each five is
    one colour, so seven on a ten-frame also reads as three short of ten."""
    dots = [_palette_rgb(v) for v in CNT_DOTS_565]
    if picture == "row":
        x0 = CNT_CX - (shown - 1) * 39 // 2
        for i in range(shown):
            _cnt_dot(d, x0 + i * 39, CNT_CY, 10, dots[i % 5])
    elif picture in ("fives", "tens"):
        cols, pitch, gap, pitch_y, r = (5, 39, 0, 30, 10) if picture == "fives" else (10, 24, 10, 26, 9)
        width = (cols - 1) * pitch + (gap if cols > 5 else 0)
        x0, y0 = CNT_CX - width // 2, CNT_CY - pitch_y // 2
        for i in range(cols * 2):
            col = i % cols
            x = x0 + col * pitch + (gap if col >= 5 else 0)
            y = y0 + (i // cols) * pitch_y
            if i < shown:
                _cnt_dot(d, x, y, r, dots[(i // 5) % 5])
            else:
                d.ellipse([x - r, y - r, x + r, y + r], outline=OUTLINE)
    elif picture == "rods":
        tens, ones = divmod(shown, 10)
        rod_w, rod_h, rod_pitch, dot_pitch = 12, 10 * 7 + 4, 16, 7
        ones_cols, ones_pitch, ones_gap, ones_r = 3, 14, 18, 5
        width = (tens - 1) * rod_pitch + rod_w
        if ones:
            width += ones_gap + (min(ones, ones_cols) - 1) * ones_pitch + 2 * ones_r
        x0, top = CNT_CX - width // 2, CNT_CY - rod_h // 2
        for t in range(tens):
            x = x0 + t * rod_pitch
            d.rounded_rectangle([x, top, x + rod_w - 1, top + rod_h - 1], 3, outline=OUTLINE)
            for k in range(10):
                cy = top + 2 + dot_pitch // 2 + k * dot_pitch
                d.ellipse([x + rod_w // 2 - 3, cy - 3, x + rod_w // 2 + 3, cy + 3], fill=dots[1])
        rows = (ones + ones_cols - 1) // ones_cols
        ox = x0 + (tens - 1) * rod_pitch + rod_w + ones_gap + ones_r
        oy = CNT_CY - (rows - 1) * ones_pitch // 2
        for i in range(ones):
            _cnt_dot(d, ox + (i % ones_cols) * ones_pitch, oy + (i // ones_cols) * ones_pitch,
                     ones_r, dots[0])


def counting(picture="rods", shown=43, ask="How many dots?",
             answers=("34", "42", "43", "53"), correct="43",
             stats="Score 9/11   Streak 4   Best 7", level_line=None, answered=False, level=6, goal=3):
    """Counting: the question line, the stats, one picture, four buttons in a row.

    The still is level 6, tens and ones: four rods of ten and three loose
    dots, and its wrong buttons are that level's mistakes -- the digits the
    wrong way round, one ten out, one out. `level_line` is the first
    question of a level just reached: the level's name takes the question
    line in the accent colour, and the question moves to the strip under the
    panel until it is answered."""
    im, d = blank(); topbar(d, "Counting")
    top = level_line or ask
    f = F4 if d.textlength(top, font=F4) <= CNT_PROMPT_W else F2
    d.text((W / 2 - d.textlength(top, font=f) / 2, CNT_PROMPT_CY - (13 if f is F4 else 8)),
           top, font=f, fill=ACCENT if level_line else TEXT)
    level_dots(d, 6, 67, goal)
    d.text((W - 8 - d.textlength(stats, font=F1), 63), stats, font=F1, fill=MUTED)
    x, y, w, h = CNT_PANEL
    d.rounded_rectangle([x, y, x + w, y + h], 8, fill=PANEL, outline=OUTLINE)
    _cnt_picture(d, picture, shown)
    strip, ink = (QUIZ_RIGHT, SUCCESS) if answered else ((ask, TEXT) if level_line else ("", TEXT))
    if not strip and goal is not None:
        strip, ink = goal_words(goal, level), MUTED
    if strip:
        d.text((W / 2 - d.textlength(strip, font=F2) / 2, CNT_STRIP_CY - 8), strip, font=F2, fill=ink)
    for i, v in enumerate(answers):
        ok = v == correct
        button(d, (15 + i * 76, 188, 62, 40), v,
               QUIZ_GREEN if ok else QUIZ_BLUE, QUIZ_INK if ok else WHITE, F4)
    return im


# MoneyArt.h's ART, as RGB: every coin and note of the six currencies in its
# colour in circulation, index-aligned with MoneyCourse.h's denominations.
# A coin is (body, centre or None, holed); a note is its colour.
_COPPER, _BRONZE, _BRASS = (184, 104, 64), (170, 112, 72), (214, 176, 86)
_STEEL, _ALU, _PALE = (196, 202, 208), (214, 218, 222), (226, 196, 120)
MONEY_CURRENCIES = [
    # code, name, sign, decimals, minor, denoms, first note, art
    ("USD", "US Dollar", "$", 2, "c", [1, 5, 10, 25, 50, 100, 500, 1000, 2000, 5000, 10000], 5,
     [(_COPPER, None, False), (_STEEL, None, False), (_STEEL, None, False), (_STEEL, None, False),
      (_STEEL, None, False), (150, 172, 140), (176, 160, 196), (226, 176, 120), (170, 196, 160),
      (210, 160, 176), (130, 190, 200)]),
    ("EUR", "Euro", "€", 2, "c", [1, 2, 5, 10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000], 8,
     [(_COPPER, None, False)] * 3 + [(_BRASS, None, False)] * 3 +
     [(_BRASS, _STEEL, False), (_STEEL, _BRASS, False), (170, 172, 176), (214, 98, 92), (96, 140, 206),
      (236, 150, 72), (110, 178, 120), (220, 184, 96)]),
    ("JPY", "Japanese Yen", "¥", 0, "", [1, 5, 10, 50, 100, 500, 1000, 5000, 10000], 6,
     [(_ALU, None, False), (_BRASS, None, True), (_BRONZE, None, False), (_STEEL, None, True),
      (_STEEL, None, False), (_BRASS, _PALE, False), (100, 150, 206), (176, 140, 190), (176, 140, 100)]),
    ("GBP", "British Pound", "£", 2, "p", [1, 2, 5, 10, 20, 50, 100, 200, 500, 1000, 2000, 5000], 8,
     [(_COPPER, None, False)] * 2 + [(_STEEL, None, False)] * 4 +
     [(_BRASS, _STEEL, False), (_STEEL, _BRASS, False), (96, 176, 170), (232, 150, 76), (150, 110, 180),
      (210, 90, 90)]),
    ("CNY", "Chinese Yuan", "¥", 2, "", [10, 50, 100, 500, 1000, 2000, 5000, 10000], 3,
     [(_ALU, None, False), (_BRASS, None, False), (_STEEL, None, False), (160, 110, 170), (80, 110, 160),
      (170, 120, 90), (90, 150, 110), (214, 90, 96)]),
    ("INR", "Indian Rupee", "₹", 0, "", [1, 2, 5, 10, 20, 50, 100, 200, 500], 5,
     [(_STEEL, None, False), (_STEEL, None, False), (_BRASS, None, False), (_BRASS, _STEEL, False),
      (_BRASS, _STEEL, False), (110, 200, 220), (176, 160, 210), (236, 196, 80), (170, 170, 162)]),
]
COIN_OUTLINE = (8, 8, 24)


def _money_font(size):
    """The signs are drawn on the device (ClockArt's stroked figures); here a
    font that has all five stands in for them."""
    return system_font(("arialbd.ttf", "arial.ttf", "seguisym.ttf"), size)


def _ink_on(c):
    return (20, 20, 28) if 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2] > 120 else (245, 245, 245)


def _shade(c, k):
    return tuple(min(255, int(v * k)) for v in c)


def money_amount(cur, v):
    """MoneyCourse::amountText with its sign: '35c', '$6.45', '¥1,765'."""
    code, _, sign, dec, minor, _, _, _ = MONEY_CURRENCIES[cur]
    if dec == 2:
        if v < 100 and minor:
            return "%d%s" % (v, minor)
        return "%s%d.%02d" % (sign, v // 100, v % 100)
    return "%s%s" % (sign, "{:,}".format(v))


def money_piece_text(cur, i):
    """MoneyCourse::pieceText: what is written on a piece."""
    _, _, _, dec, minor, denoms, _, _ = MONEY_CURRENCIES[cur]
    v = denoms[i]
    if dec == 2 and v >= 100:
        return "%d" % (v // 100)
    if dec == 2 and not minor:
        return "0.%d" % (v // 10)
    if dec == 2:
        return "%d%s" % (v, minor)
    return "%d" % v


def money_coin(d, cx, cy, cur, i, r=12):
    """MoneyDraw.cpp's drawCoin: the metal, a centre for a two-tone coin or a
    line inside the rim, the edge, the value; a holed coin has its value
    under the hole."""
    body, centre, hole = MONEY_CURRENCIES[cur][7][i]
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=body)
    if centre:
        c = int(r * 0.66)
        d.ellipse([cx - c, cy - c, cx + c, cy + c], fill=centre)
    elif r > 8:
        d.ellipse([cx - r + 3, cy - r + 3, cx + r - 3, cy + r - 3], outline=_shade(body, 0.75))
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=COIN_OUTLINE)
    label = money_piece_text(cur, i)
    ink = _ink_on(centre or body)
    if hole:
        h = max(2, r // 4)
        d.ellipse([cx - h, cy - r // 4 - h, cx + h, cy - r // 4 + h], fill=SURFACE)
        d.text((cx - d.textlength(label, font=F1) / 2, cy + r // 2 - 5), label, font=F1, fill=ink)
        return
    f = F2 if d.textlength(label, font=F2) <= 2 * r - 4 else F1
    d.text((cx - d.textlength(label, font=f) / 2, cy - f.size / 2 - 1), label, font=f, fill=ink)


def money_note(d, x, y, w, h, cur, i):
    """MoneyDraw.cpp's drawNote: a plain card in the note's colour, a frame
    inside, a blank oval, the value."""
    fill = MONEY_CURRENCIES[cur][7][i]
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 3, fill=fill, outline=COIN_OUTLINE)
    if h > 14:
        d.rounded_rectangle([x + 2, y + 2, x + w - 3, y + h - 3], 2, outline=_shade(fill, 0.75))
    ow = 9 if w >= 50 else 6
    if h - 10 > 4:
        ox = x + w - ow - 5
        d.rounded_rectangle([ox, y + 5, ox + ow - 1, y + h - 6], ow // 2,
                            fill=tuple(v + (255 - v) // 3 for v in fill), outline=_shade(fill, 0.75))
    label = money_piece_text(cur, i)
    f = F2 if h >= 24 and d.textlength(label, font=F2) <= w - ow - 12 else F1
    d.text((x + 5, y + h / 2 - f.size / 2 - 1), label, font=f, fill=_ink_on(fill))


def money_header(d, cur, level=4, score="Score 40", streak="Streak 4", best="Best 7", goal=3):
    """The score header, and the money in play as a chip between."""
    d.text((8, 35), "Level %d" % level, font=F2, fill=TEXT)
    level_dots(d, 8 + d.textlength("Level %d" % level, font=F2) + 7, 43, goal)
    d.text((8, 51), score, font=F1, fill=TEXT)
    d.text((W - 8 - d.textlength(streak, font=F2), 35), streak, font=F2, fill=TEXT)
    d.text((W - 8 - d.textlength(best, font=F1), 51), best, font=F1, fill=TEXT)
    button(d, ((W - 64) // 2, 33, 64, 20), "")
    code, _, sign = MONEY_CURRENCIES[cur][:3]
    sf = _money_font(12)
    tw = d.textlength(sign, font=sf) + 4 + d.textlength(code, font=F2)
    x = (W - tw) / 2
    d.text((x, 36), sign, font=sf, fill=TEXT)
    d.text((x + d.textlength(sign, font=sf) + 4, 35), code, font=F2, fill=TEXT)


def money_pile(d, cur, pieces, box=(18, 78, 284, 70)):
    """MoneyGame::drawPile at the landscape total box's own size: the notes in
    a row over the coins, a pile with notes centred down the box."""
    px, py, pw, ph = box
    d.rounded_rectangle([px, py, px + pw - 1, py + ph - 1], 6, fill=SURFACE, outline=OUTLINE)
    first = MONEY_CURRENCIES[cur][6]
    notes = [i for i in pieces if i >= first]
    coins = [i for i in pieces if i < first]
    height = (28 + (6 if coins else 0) if notes else 0) + (24 if coins else 0)
    y = py + (ph - height) // 2 if notes else py + 2
    for k, i in enumerate(notes):
        money_note(d, px + 6 + k * 68, y, 62, 28, cur, i)
    if notes:
        y += 28 + 6
    for k, i in enumerate(coins):
        money_coin(d, px + 18 + (k % 8) * 34, y + 12 + (k // 8) * 30, cur, i)


def money_answers(d, cur, amounts, right):
    for i, a in enumerate(amounts):
        r = (18 + (i % 2) * 152, 160 + (i // 2) * 36, 132, 30)   # optionRect
        label = money_amount(cur, a)
        ok = a == right
        button(d, r, label, QUIZ_GREEN if ok else QUIZ_BLUE, QUIZ_INK if ok else WHITE, _money_font(14))


def money(cur=0, level=4, pieces=(6, 5, 3, 2, 2), amounts=(645, 145, 655, 25), right=645, goal=3):
    """Money, as the course asks on the dollar's level 4: a five-dollar and a
    one-dollar note over a quarter and two dimes, $6.45. The wrong amounts are
    the course's slips: the five missed, a dime counted twice, every piece
    counted as five cents."""
    im, d = blank(); topbar(d, "Money")
    money_header(d, cur, level, goal=goal)
    q = "How much is this?"
    d.text((160 - d.textlength(q, font=F1) / 2, 62 - F1.size / 2 - 1), q, font=F1, fill=MUTED)
    money_pile(d, cur, list(pieces))
    money_answers(d, cur, amounts, right)
    return im


def money_rupee():
    """The rupee's level 4: 500, 100 and 50 notes over a twenty and two tens,
    690 rupees."""
    return money(5, 4, (8, 6, 5, 4, 3, 3), (690, 190, 700, 60), 690)


def money_picker():
    """The first time Money is opened: which money the player uses, each with
    one of its notes behind one of its coins."""
    im, d = blank(); topbar(d, "Money")
    q = "Which money do you use?"
    d.text((W / 2 - d.textlength(q, font=F2) / 2, 44 - F2.size / 2 - 1), q, font=F2, fill=TEXT)
    for i, cur in enumerate(MONEY_CURRENCIES):
        code, name, sign, _, _, denoms, first, art = cur
        x, y = 12 + (i % 2) * 152, 62 + (i // 2) * 56
        button(d, (x, y, 144, 48), "")
        mid = y + 24
        money_note(d, x + 8, mid - 13, 30, 18, i, first + (len(denoms) - first) // 2)
        body, centre, _ = art[first - 1]
        cx, cy = x + 36, mid + 5
        d.ellipse([cx - 11, cy - 11, cx + 11, cy + 11], fill=body)
        if centre:
            d.ellipse([cx - 7, cy - 7, cx + 7, cy + 7], fill=centre)
        d.ellipse([cx - 11, cy - 11, cx + 11, cy + 11], outline=COIN_OUTLINE)
        sf = _money_font(12)
        d.text((cx - d.textlength(sign, font=sf) / 2, cy - 8), sign, font=sf, fill=_ink_on(centre or body))
        d.text((x + 54, mid - 14), name, font=F2, fill=TEXT)
        d.text((x + 54, mid + 6), code, font=F1, fill=MUTED)
    return im


def fractions(goal=3):
    """Fractions, level 1: name the pie. Geometry from FractionGame.cpp: the
    header, the line on y=72 in font 1, the pie at (160, 126) radius 38 with
    its slices from twelve o'clock, buttons at (18 + col*152, 172 + row*34,
    132, 30). The wrong answers are FractionsCourse's for 3/4: the empty
    slice counted (1/4), one slice out (2/4), one slice too many cut (3/5)."""
    im, d = blank(); topbar(d, "Fractions")
    d.text((8, 35), "Level 1", font=F2, fill=TEXT)
    level_dots(d, 8 + d.textlength("Level 1", font=F2) + 7, 43, goal)
    d.text((8, 51), "Score 3", font=F1, fill=TEXT)
    g = goal_words(goal, 1)
    d.text((W / 2 - d.textlength(g, font=F1) / 2, 51), g, font=F1, fill=MUTED)
    for txt, y, f in (("Streak 3", 35, F2), ("Best 5", 51, F1)):
        d.text((W - 8 - d.textlength(txt, font=f), y), txt, font=f, fill=TEXT)
    q = "Pick the matching fraction"
    d.text((W / 2 - d.textlength(q, font=F1) / 2, 68), q, font=F1, fill=MUTED)
    cx, cy, r = W // 2, 126, 38
    d.ellipse([cx - r - 3, cy - r - 3, cx + r + 3, cy + r + 3], fill=SURFACE)
    d.pieslice([cx - r, cy - r, cx + r, cy + r], -90, 180, fill=(255, 216, 0), outline=(8, 8, 24))
    d.pieslice([cx - r, cy - r, cx + r, cy + r], 180, 270, fill=(56, 60, 120), outline=(8, 8, 24))
    for a in (-90, 0, 90, 180):
        import math
        d.line([(cx, cy), (cx + r * math.cos(math.radians(a)), cy + r * math.sin(math.radians(a)))],
               fill=(8, 8, 24))
    for i, a in enumerate(["3/4", "1/4", "2/4", "3/5"]):
        rr = (18 + (i % 2) * 152, 172 + (i // 2) * 34, 132, 30)
        button(d, rr, a, QUIZ_GREEN if a == "3/4" else QUIZ_BLUE, QUIZ_INK if a == "3/4" else WHITE)
    return im


def fractions_pies(goal=3):
    """Fractions, level 1: find the pie. FractionGame::drawPieOptions(): the
    fraction in its label at (96, 83, 128, 30), and four pies of radius 17,
    each in a box two pixels outside its place at (34 + col*152,
    120 + row*48, 100, 42). The boxes are the d-pad's stops."""
    im, d = blank(); topbar(d, "Fractions")
    d.text((8, 35), "Level 1", font=F2, fill=TEXT)
    level_dots(d, 8 + d.textlength("Level 1", font=F2) + 7, 43, goal)
    d.text((8, 51), "Score 3", font=F1, fill=TEXT)
    g = goal_words(goal, 1)
    d.text((W / 2 - d.textlength(g, font=F1) / 2, 51), g, font=F1, fill=MUTED)
    for txt, y, f in (("Streak 3", 35, F2), ("Best 5", 51, F1)):
        d.text((W - 8 - d.textlength(txt, font=f), y), txt, font=f, fill=TEXT)
    q = "Pick the matching pie"
    d.text((W / 2 - d.textlength(q, font=F1) / 2, 68), q, font=F1, fill=MUTED)
    d.rounded_rectangle([96, 83, 223, 112], radius=6, fill=PANEL, outline=OUTLINE)
    d.text((W / 2 - d.textlength("2/4", font=F4) / 2, 98 - F4.size / 2 - 1), "2/4", font=F4, fill=TEXT)
    for i, (n, parts) in enumerate(((1, 4), (2, 4), (3, 4), (2, 3))):
        x, y, r = 34 + (i % 2) * 152, 120 + (i // 2) * 48, 17
        d.rounded_rectangle([x - 2, y - 2, x + 101, y + 43], radius=6, fill=PANEL, outline=OUTLINE)
        cx, cy = x + 50, y + 21
        d.ellipse([cx - r - 3, cy - r - 3, cx + r + 3, cy + r + 3], fill=SURFACE)
        for s in range(parts):
            d.pieslice([cx - r, cy - r, cx + r, cy + r], -90 + s * 360 / parts, -90 + (s + 1) * 360 / parts,
                       fill=(255, 216, 0) if s < n else (56, 60, 120), outline=(8, 8, 24))
    return im


def maze_levels():
    """The real maze grids, read from src/games/MazeData.cpp.

    Transcribing a level by hand is how a mock-up ends up showing a maze the
    firmware has never drawn. The old version invented ten floating wall
    segments that crossed each other into plus shapes -- a shape no MazeData
    level contains, and not how the game draws walls in the first place.
    """
    text = (ROOT / "src" / "games" / "MazeData.cpp").read_text(encoding="utf-8")
    body = text[text.index("MAZES[][ROWS]"):]
    if "FALLBACK_MAZE" in body:
        body = body[:body.index("FALLBACK_MAZE")]
    rows = re.findall(r'"([#SE.]+)"', body)
    return [rows[i:i + 8] for i in range(0, len(rows) - 7, 8)]


def maze(player=None, moves=0):
    im, d = blank(); topbar(d, "Maze")
    # MazeGame draws the board as filled CELLS -- white path, dark wall, green
    # exit, each cell outlined -- not as thin wall segments over a dark board.
    COLS, ROWS, CELL = 12, 8, 22
    MX, MY = (W - COLS * CELL) // 2, 30 + 28      # MAZE_X, TOP_BAR_HEIGHT + 28
    WALL_C, PATH_C = (74, 73, 74), (255, 255, 255)
    EXIT_C, PLAYER_C, GRID_C = (0, 186, 140), (237, 28, 33), (210, 210, 210)

    label = "Drag the red dot to the green exit"   # drawLabel(Rect{12,32,296,16}, 2)
    d.text((12 + 296 / 2 - d.textlength(label, font=F2) / 2, 40 - F2.size / 2 - 1),
           label, font=F2, fill=TEXT)
    # drawHud()'s band, between the label line and the maze.
    d.rectangle([0, 48, W - 1, 57], fill=BG)
    hud = "Level 4/%d  Moves %d  Best 46" % (len(maze_levels()), moves)
    d.text((W / 2 - d.textlength(hud, font=F1) / 2, 52 - F1.size / 2 - 1), hud,
           font=F1, fill=TEXT)

    levels = maze_levels()
    grid = levels[3]
    for r, row in enumerate(grid):
        for c, cell in enumerate(row):
            x, y = MX + c * CELL, MY + r * CELL
            fill = WALL_C if cell == "#" else EXIT_C if cell == "E" else PATH_C
            d.rectangle([x, y, x + CELL - 1, y + CELL - 1], fill=fill, outline=GRID_C)

    if player is None:                             # drawPlayer, radius 8, at S
        player = next((r, row.index("S")) for r, row in enumerate(grid) if "S" in row)
    r, c = player
    px, py = MX + c * CELL + CELL // 2, MY + r * CELL + CELL // 2
    d.ellipse([px - 8, py - 8, px + 8, py + 8], fill=PLAYER_C, outline=(0, 0, 0))
    return im


def sorting(done=((0, 1),), nxt="Next: 4"):
    im, d = blank(); topbar(d, "Sorting")
    q = "Tap smallest to largest"
    d.text((W / 2 - d.textlength(q, font=F2) / 2, 38), q, font=F2, fill=MUTED)
    vals = [[7, 2, 9], [4, 11, 6]]
    for r in range(2):
        for c in range(3):
            rr = (24 + c * 92, 82 + r * 58, 76, 44)
            ok = (r, c) in done
            button(d, rr, str(vals[r][c]), SUCCESS if ok else PANEL,
                   (0, 0, 0) if ok else TEXT, F4)
    d.text((W / 2 - d.textlength(nxt, font=F2) / 2, 208), nxt, font=F2, fill=MUTED)
    return im


def colormix(answered=True):
    """Color Mix, level 1: red and yellow.

    Geometry from ColorMixGame.cpp: the header on y=35, the line on
    (10, 52, 300, 18), swatches at (56, 78, 60, 44) and (204, 78, 60, 44)
    with their names 12px under, buttons at (26 + col*148, 148 + row*44,
    120, 34) filled with their own colour, and once answered a ring round
    the right one. Fills are ColorMixCourse's SWATCHES. The wrong buttons
    are mixes that share a colour with this one, as the course builds them.
    """
    sw = {"red": (225, 30, 30), "yellow": (250, 220, 30), "orange": (250, 140, 20),
          "pink": (250, 170, 190), "green": (40, 170, 60), "purple": (130, 40, 170)}
    im, d = blank(); topbar(d, "Color Mix")
    d.text((10, 35), "Level 1", font=F2, fill=TEXT)
    level_dots(d, 10 + d.textlength("Level 1", font=F2) + 7, 43, 3 if answered else 2)
    tally = "3/4  Best 3" if answered else "2/3  Best 3"
    d.text((W - 8 - d.textlength(tally, font=F2), 35), tally, font=F2, fill=TEXT)
    q = "Correct!" if answered else "What do you get?"
    d.text((W / 2 - d.textlength(q, font=F2) / 2, 53), q, font=F2,
           fill=SUCCESS if answered else TEXT)
    for (x, name) in ((56, "red"), (204, "yellow")):
        d.rounded_rectangle([x, 78, x + 59, 121], 6, fill=sw[name], outline=OUTLINE)
        d.text((x + 30 - d.textlength(name, font=F1) / 2, 130), name, font=F1, fill=TEXT)
    d.text((W / 2 - d.textlength("+", font=F4) / 2, 88), "+", font=F4, fill=TEXT)
    for i, lab in enumerate(["orange", "pink", "green", "purple"]):
        x, y = 26 + (i % 2) * 148, 148 + (i // 2) * 44
        fill = sw[lab]
        ink = (0, 0, 0) if sum(fill) > 380 else (255, 255, 255)
        d.rounded_rectangle([x, y, x + 119, y + 33], 6, fill=fill, outline=OUTLINE)
        d.text((x + 60 - d.textlength(lab, font=F2) / 2, y + 9), lab, font=F2, fill=ink)
        if answered and lab == "orange":
            for k in (2, 3):
                d.rounded_rectangle([x - k, y - k, x + 119 + k, y + 33 + k], 6 + k,
                                    outline=SUCCESS)
    return im


def _circuit_part(d, across, cx, cy, part, glow=0, wire=None, ground=None):
    """One part on its edge, as CircuitsDraw.cpp's drawPart() draws it: `a`
    runs along the edge from its middle and `b` across it."""
    wire = TEXT if wire is None else wire
    ground = BG if ground is None else ground

    def box(a0, a1, b0, b1, col):
        if across:
            d.rectangle([cx + a0, cy + b0, cx + a1, cy + b1], fill=col)
        else:
            d.rectangle([cx + b0, cy + a0, cx + b1, cy + a1], fill=col)

    def pt(a, b):
        return (cx + a, cy + b) if across else (cx + b, cy + a)

    if part == "wire":
        box(-14, 14, -1, 1, wire)
    elif part == "bulb":
        box(-14, -9, -1, 1, wire); box(9, 14, -1, 1, wire)
        fill = ((255, 252, 0), (160, 116, 0))[2 - glow] if glow else ground
        d.ellipse([cx - 8, cy - 8, cx + 8, cy + 8], fill=fill, outline=TEXT)
        ink = (0, 0, 0) if glow else TEXT
        d.line([pt(-4, 2), pt(-2, -3), pt(0, 2), pt(2, -3), pt(4, 2)], fill=ink)
        if glow == 2:
            for sa in (-1, 1):
                for sb in (-1, 1):
                    d.line([pt(sa * 8, sb * 8), pt(sa * 10, sb * 10)], fill=fill)
    elif part == "cell":
        box(-14, -5, -1, 1, wire); box(5, 14, -1, 1, wire)
        box(-4, -3, -9, 9, TEXT); box(2, 4, -5, 5, TEXT)
        d.line([pt(-11, -8), pt(-7, -8)], fill=TEXT)
        d.line([pt(-9, -10), pt(-9, -6)], fill=TEXT)


def circuits(parts=("bulb", "bulb"), powered=True, selected=1):
    """Circuits, level 7 (Two paths): a bulb on each of two paths, powered.

    Geometry from CircuitsLayout.h: junctions at (24 + col*64, 96 + row*52),
    a part's box 30 along its edge and 26 across, sockets drawn as a filled
    and outlined box, the tray at (244, 76 + i*33, 72, 29) and Power at
    (244, 208, 72, 28); the header on y=35 and the goal line on
    (6, 52, 308, 18). The puzzle is CircuitsCourse.h's third PARALLEL
    picture. `parts` is what the two sockets hold (None for empty), which is
    how tools/gen_gameplay.py plays it; a path is live when it is powered
    and has a bulb on it.
    """
    live_col = (255, 164, 0)
    im, d = blank(); topbar(d, "Circuits")
    solved = powered and all(p == "bulb" for p in parts)
    d.text((8, 35), "Level 7: Two paths", font=F2, fill=TEXT)
    level_dots(d, 8 + d.textlength("Level 7: Two paths", font=F2) + 7, 43, 4 if solved else 3)
    tally = "5/6  Best 4" if solved else "4/5  Best 4"
    d.text((W - 8 - d.textlength(tally, font=F2), 35), tally, font=F2, fill=TEXT)
    if not powered:
        line, col = "Light two bulbs, both bright.", TEXT
    elif solved:
        line, col = "Each path gets the whole voltage.", SUCCESS
    else:
        line, col = "Not enough bulbs are lit.", ERROR
    d.text((W / 2 - d.textlength(line, font=F2) / 2, 53), line, font=F2, fill=col)

    nx = lambda c: 24 + c * 64
    ny = lambda r: 96 + r * 52
    on = [powered and p == "bulb" for p in parts]
    any_on = any(on)
    # row, col, across?, what it is (a socket by its number), live
    edges = [[0, 0, True, "wire", any_on], [0, 1, True, "wire", any_on], [0, 2, True, "wire", on[1]],
             [0, 0, False, "cell", any_on], [0, 2, False, 0, on[0]], [0, 3, False, 1, on[1]],
             [1, 0, False, "wire", any_on], [1, 2, False, "wire", on[0]],
             [1, 3, False, "wire", on[1]],
             [2, 0, True, "wire", any_on], [2, 1, True, "wire", any_on], [2, 2, True, "wire", on[1]]]
    hot = set()
    for r, c, across, what, live in edges:
        cx, cy = (nx(c) + 32, ny(r)) if across else (nx(c), ny(r) + 26)
        half = 30 if across else 24
        wire = live_col if live else TEXT
        ends = [(r, c), (r, c + 1)] if across else [(r, c), (r + 1, c)]
        if live:
            hot.update(ends)

        def bar(a0, a1):
            if across:
                d.rectangle([cx + a0, cy - 1, cx + a1, cy + 1], fill=wire)
            else:
                d.rectangle([cx - 1, cy + a0, cx + 1, cy + a1], fill=wire)

        if what == "wire":
            bar(-half, half)
            continue
        bar(-half, -15 if what == "cell" else -16); bar(15, half)
        if what == "cell":
            _circuit_part(d, across, cx, cy, "cell", wire=wire)
            continue
        part = parts[what]
        d.rounded_rectangle([cx - 13, cy - 15, cx + 12, cy + 14], 4, fill=SURFACE, outline=OUTLINE)
        if part:
            _circuit_part(d, across, cx, cy, part, glow=2 if live else 0, wire=wire,
                          ground=SURFACE)
        else:
            for a in (-8, 8):       # an empty socket's two contacts
                d.ellipse([cx - 2, cy + a - 2, cx + 2, cy + a + 2], fill=MUTED)
    for r in range(3):
        for c in range(4):
            if (r, c) == (1, 1):       # nothing meets there in this puzzle
                continue
            col = live_col if (r, c) in hot else TEXT
            d.rectangle([nx(c) - 1, ny(r) - 1, nx(c) + 1, ny(r) + 1], fill=col)

    for i, (part, name) in enumerate((("wire", "Wire"), ("bulb", "Bulb"))):
        x, y = 244, 76 + i * 33
        picked = i == selected
        fill = PANEL if picked else SURFACE
        d.rounded_rectangle([x, y, x + 71, y + 28], 4, fill=fill,
                            outline=ACCENT if picked else OUTLINE)
        if picked:
            d.rounded_rectangle([x + 1, y + 1, x + 70, y + 27], 4, outline=ACCENT)
        _circuit_part(d, True, x + 16, y + 14, part, ground=fill)
        d.text((x + 34, y + 11), name, font=F1, fill=TEXT)
    fill = SUCCESS if powered else ACCENT
    ink = (0, 0, 0) if sum(fill) > 380 else (255, 255, 255)
    d.rounded_rectangle([244, 208, 315, 235], 6, fill=fill, outline=OUTLINE)
    lab = "ON" if powered else "Power"
    d.text((280 - d.textlength(lab, font=F2) / 2, 214), lab, font=F2, fill=ink)
    return im


# Word Search, level 5 (Both slants): a fixed 7x8 puzzle, drawn with the
# geometry of WordSearchDraw.cpp. Rows of the grid, then each word's first
# cell, direction (row step, column step) and length.
_WS_GRID = ("CGROKSYM",
            "LTUOAWRO",
            "OFJKBAYT",
            "UKZYEIQH",
            "DXWBVTNS",
            "GJLEMONF",
            "ZPLANTKC")
_WS_WORDS = (("BEAR", (4, 3), (-1, 1)), ("CLOUD", (0, 0), (1, 0)),
             ("LEMON", (5, 2), (0, 1)), ("MOTH", (0, 7), (1, 0)),
             ("PLANT", (6, 1), (0, 1)), ("ROBIN", (0, 2), (1, 1)))


def _ws_scratch(im, boxes, word, strokes):
    """A found word's picture, rubbed free in each of its own boxes in turn
    (WordSearchPictures.cpp); so many strokes in all, None for every one."""
    import word_pictures as wp
    pic = wp.picture(wp.pictures()[word], boxes[0][2], boxes[0][3], TEXT, SURFACE)
    for i, (x, y, _, _) in enumerate(boxes):
        wp.scratch(im, (x, y), pic, wp.STROKES if strokes is None else strokes - i * wp.STROKES)


def _ws_cells(word):
    w, (r, c), (dr, dc) = next(x for x in _WS_WORDS if x[0] == word)
    return [(r + dr * k, c + dc * k) for k in range(len(w))]


def wordsearch(found=("CLOUD", "PLANT"), line=((0, 2), (2, 4)), done=False, tall=False,
               scratch=None, to_go=4, finds=None, check=False):
    """Word Search, level 5: CLOUD and PLANT found, ROBIN being dragged.

    Geometry from WordSearchDraw.cpp's layoutFor(). Landscape: the grid's area
    (6, 36, 232, 198), the level at (244, 34), its name at (244, 52), the words
    from (244, 66) every 17px, Hint at (244, 206, 70, 28). Portrait (240x320):
    the grid's area (6, 36, 228, 180), the level at (6, 218), its name at
    (64, 222), the words in two columns of four from (6, 238), 80px apart,
    Hint at (166, 276, 68, 28). A cell is min(28, area.h/rows, area.w/cols),
    the grid centred in its area, each cell a box a pixel in from its
    neighbours. `line` is the two ends held (None for none), which is how
    tools/gen_gameplay.py plays it; `scratch` is (word, strokes), a
    found word's picture rubbed free that far, None for all of it. `to_go` is how many right
    puzzles the next level is off (drawGoal()): in landscape under the level's
    name, with the list 21px lower; upright beside it. `finds` is Word Search
    with no list: the words found, newest first. In place of the list, how many
    of the hidden words are found and a line for each, filled in the order they
    are found; Check and Done in place of Hint (WordSearchNoList.cpp). With
    `done`, the missed words on their lines too, and lit in the grid.
    """
    w, h = (PW, PH) if tall else (W, H)
    im, d = blank(w, h); topbar(d, "Word Search", w=w)
    if tall:
        area, level, name = (6, 36, w - 12, 180), (6, 218), (64, 222)
        words_x, words_y, word_w, per_col, hint = 6, 238, 80, 4, (w - 74, 276, 68, 28)
    else:
        area, level, name = (6, 36, 232, 198), (244, 34), (244, 52)
        words_x, words_y, word_w, per_col, hint = 244, 66 + 21, w - 250, 8, (244, 206, w - 250, 28)
    rows, cols = len(_WS_GRID), len(_WS_GRID[0])
    s = min(28, area[3] // rows, area[2] // cols)
    gx, gy = area[0] + (area[2] - s * cols) // 2, area[1] + (area[3] - s * rows) // 2
    lit = set()
    if line is not None:
        (r1, c1), (r2, c2) = line
        n = max(abs(r2 - r1), abs(c2 - c1))
        dr, dc = (r2 > r1) - (r2 < r1), (c2 > c1) - (c2 < c1)
        lit = {(r1 + dr * k, c1 + dc * k) for k in range(n + 1)}
    green = {cell for wd in found for cell in _ws_cells(wd)}
    missed = [wd for wd, _, _ in _WS_WORDS if wd not in found] if finds is not None and done else []
    amber = {cell for wd in missed for cell in _ws_cells(wd)}
    for r in range(rows):
        for c in range(cols):
            fill = (ACCENT if (r, c) in lit else SUCCESS if (r, c) in green else
                    WARN if (r, c) in amber else SURFACE)
            ink = TEXT if fill == SURFACE else on_fill(fill)
            x, y = gx + c * s + 1, gy + r * s + 1
            d.rectangle([x, y, x + s - 3, y + s - 3], fill=fill,
                        outline=OUTLINE if fill == SURFACE else fill)
            d.text((x + (s - 2) / 2, y + (s - 2) / 2 + 1), _WS_GRID[r][c], font=F2, fill=ink, anchor="mm")
    if scratch is not None:
        _ws_scratch(im, [(gx + c * s + 1, gy + r * s + 1, s - 2, s - 2) for r, c in _ws_cells(scratch[0])], *scratch)
    d.text((level[0] + 2, level[1]), "Level 5", font=F2, fill=TEXT)
    d.text((name[0] + 2, name[1] + 2), "All found!" if done and finds is None
           else "Both slants", font=F1, fill=SUCCESS if done and finds is None else MUTED)
    gx0, gy0 = (134, 221) if tall else (244, 66 if finds is None else 64)
    for i in range(6):
        cx, cy = gx0 + 5 + i * 9, gy0 + (6 if tall else 5)
        d.ellipse([cx - 3, cy - 3, cx + 3, cy + 3], fill=SUCCESS if i < 6 - to_go else MUTED)
        if i >= 6 - to_go:
            d.ellipse([cx - 2, cy - 2, cx + 2, cy + 2], fill=BG)
    if tall or finds is None:
        d.text((gx0 + 58, gy0 + 3) if tall else (gx0 + 2, gy0 + 11), "%d to go" % to_go, font=F1, fill=TEXT)
    if finds is not None:
        # WordSearchLayout.h's layoutForNoList() and linesFor().
        check_r = (166, 242, 68, 28) if tall else (244, 185, w - 250, 23)
        hint = hint if tall else (244, 212, w - 250, 23)
        hidden = [wd for wd in reversed(finds) if wd in found]
        extra = [wd for wd in finds if wd not in found]
        top = 241 if tall else 80
        d.line([words_x + 2, top - 3, words_x + (157 if tall else 67), top - 3], fill=OUTLINE)
        pitch = 16 if tall else min(17, (check_r[1] - top - 14) // len(_WS_WORDS))
        rows = 8 if tall else (check_r[1] - top - 14) // pitch
        count = "%d of %d" % (len(hidden), len(_WS_WORDS))
        d.text((words_x + 2, top + 7), count, font=F2, fill=TEXT, anchor="lm")
        d.text((words_x + 6 + d.textlength(count, font=F2), top + 7), "+%d" % len(extra) if extra else "words",
               font=F2 if extra else F1, fill=MUTED, anchor="lm")
        for i in range(rows):
            x = words_x + (i // per_col) * word_w
            y = top + 14 + (i % per_col) * pitch
            wd = (hidden + missed)[i] if i < len(hidden + missed) else None
            if wd is not None:
                if wd in missed:
                    d.rectangle([x, y, x + d.textlength(wd, font=F2) + 3, y + pitch - 2], fill=WARN)
                d.text((x + 2, y + pitch // 2 + 1), wd, font=F2, fill=on_fill(WARN) if wd in missed else TEXT, anchor="lm")
            elif i < len(_WS_WORDS):
                d.line([x + 2, y + pitch - 4, x + 51, y + pitch - 4], fill=MUTED)
            elif i - len(_WS_WORDS) < len(extra):
                d.text((x + 2, y + pitch // 2 + 1), "+" + extra[i - len(_WS_WORDS)], font=F2, fill=MUTED, anchor="lm")
        if done:
            d.text((check_r[0] + 2, check_r[1] + 8), "You found %d" % len(finds), font=F1, fill=TEXT)
        else:
            button(d, check_r, "Check", fill=ACCENT if check else SURFACE, tc=on_fill(ACCENT) if check else MUTED)
        button(d, hint, "Next" if done else "Done")
        return im
    for i, (wd, _, _) in enumerate(_WS_WORDS):
        x = words_x + (i // per_col) * word_w
        y = words_y + (i % per_col) * 17
        got = wd in found
        d.text((x + 2, y + 8), wd, font=F2, fill=MUTED if got else TEXT, anchor="lm")
        if got:
            d.rectangle([x + 1, y + 8, x + 1 + d.textlength(wd, font=F2) + 1, y + 9], fill=SUCCESS)
    button(d, hint, "Hint")
    return im


def wordsearch_no_list(tall=False):
    """No list: two of six found, and PLAN, which nobody hid."""
    return wordsearch(found=("CLOUD", "PLANT"), line=None, finds=("PLAN", "PLANT", "CLOUD"), to_go=2, tall=tall)


def wordsearch_no_list_over(tall=False):
    """No list, after Done: what was missed is lit, and stays until Next."""
    return wordsearch(found=("BEAR", "CLOUD", "PLANT", "ROBIN"), line=None, done=True, to_go=4,
                      finds=("BEAR", "ROBIN", "PLAN", "PLANT", "CLOUD"), tall=tall)


def wordsearch_tall():
    """Word Search, upright: the grid on top, the words in two columns below."""
    return wordsearch(tall=True)


# Word Search for two players passing the console (WordSearchTwoDraw.cpp): the
# same grid with four words in it. Player 1 is a disc in the accent, player 2
# a square in WordSearchTurns.h's secondColour().
_WS2_GRID = ("CGTOKSYA",
             "LTUOAWRO",
             "OFJKBAYE",
             "UKZYEPQH",
             "DXWBVTUS",
             "GJLEMONF",
             "ZPLANTKC")
_WS2_WORDS = (("BEAR", (4, 3), (-1, 1)), ("CLOUD", (0, 0), (1, 0)),
              ("LEMON", (5, 2), (0, 1)), ("PLANT", (6, 1), (0, 1)))
_WS2_SHAPE = 21


def _ws2_colour(player):
    def gap(a, b):
        return sum(abs((x >> n) - (y >> n)) * m for x, y, n, m in zip(a, b, (3, 2, 3), (8, 4, 8)))
    if player == 0:
        return ACCENT
    if gap(ACCENT, WARN) >= 200 or gap(ACCENT, TEXT) <= gap(ACCENT, WARN):
        return WARN
    return TEXT


def _ws2_shape(d, player, box, colour, ink=None):
    """WordSearchGame::drawBadge(): a player's shape, with its number if ink."""
    x, y, w = box
    cx, cy = x + w // 2, y + w // 2
    if player == 0:
        d.ellipse([cx - w // 2, cy - w // 2, cx + w // 2, cy + w // 2], fill=colour)
    else:
        d.rectangle([x + 1, y + 1, x + w - 2, y + w - 2], fill=colour)
    if ink is not None:
        d.text((cx + 1, cy + 1), str(player + 1), font=F2, fill=ink, anchor="mm")


def _ws2_line(a, b):
    n = max(abs(b[0] - a[0]), abs(b[1] - a[1]))
    dr, dc = (b[0] > a[0]) - (b[0] < a[0]), (b[1] > a[1]) - (b[1] < a[1])
    return [(a[0] + dr * k, a[1] + dc * k) for k in range(n + 1)]


def wordsearch_two(owner=None, turn=1, held=((4, 3), (1, 6)), wrong=None, given=(),
                   say="Press Check, or change it", about=None, check=True, tall=False):
    """Word Search for two: player 1 has CLOUD, player 2 is holding BEAR.

    Geometry from WordSearchLayout.h's layoutForTwo(). `owner` is whose each
    found word is, `held` the ends of the line being marked, `wrong` those of
    a line just judged and `given` the words it gave away.
    """
    owner = {"CLOUD": 0} if owner is None else owner
    about = turn if about is None else about
    w, h = (PW, PH) if tall else (W, H)
    im, d = blank(w, h); topbar(d, "Word Search", w=w)
    if tall:
        area, message = (6, 52, w - 12, 166), (6, 32, w - 12, 18)
        chips = ((6, 222, 111, 27), (w - 117, 222, 111, 27))
        words_x, words_y, word_w, per_col = 6, 254, 78, 2
        hint, check_r = (w - 74, 254, 68, 26), (w - 74, 285, 68, 28)
    else:
        area, message = (6, 52, 232, 184), (6, 32, 232, 18)
        chips = ((244, 34, w - 250, 27), (244, 65, w - 250, 27))
        words_x, words_y, word_w, per_col = 244, 97, w - 250, 4
        hint, check_r = (244, 169, w - 250, 28), (244, 203, w - 250, 28)
    cells = {wd: [(r + dr * k, c + dc * k) for k in range(len(wd))] for wd, (r, c), (dr, dc) in _WS2_WORDS}
    rows, cols = len(_WS2_GRID), len(_WS2_GRID[0])
    s = min(28, area[3] // rows, area[2] // cols)
    gx, gy = area[0] + (area[2] - s * cols) // 2, area[1] + (area[3] - s * rows) // 2
    lit = set(_ws2_line(*held)) if held else set()
    red = set(_ws2_line(*wrong)) - {c for wd in given for c in cells[wd]} if wrong else set()
    n = s - 2
    for r in range(rows):
        for c in range(cols):
            x, y = gx + c * s + 1, gy + r * s + 1
            here = {owner[wd] for wd in owner if (r, c) in cells[wd]}
            is_held = (r, c) in lit
            if is_held:
                here = {turn}
            fill = ERROR if (r, c) in red else SURFACE
            d.rectangle([x, y, x + n - 1, y + n - 1], fill=fill,
                        outline=TEXT if is_held else OUTLINE if fill == SURFACE else fill)
            ground = fill
            if fill == SURFACE and 1 in here:
                ground, i = _ws2_colour(1), 3 if is_held else 2
                d.rectangle([x + i, y + i, x + n - 1 - i, y + n - 1 - i], fill=ground)
            if fill == SURFACE and 0 in here:
                ground, i = _ws2_colour(0), n // 2 - (2 if is_held or 1 in here else 1)
                d.ellipse([x + n // 2 - i, y + n // 2 - i, x + n // 2 + i, y + n // 2 + i], fill=ground)
            d.text((x + n / 2, y + n / 2 + 1), _WS2_GRID[r][c], font=F2, anchor="mm",
                   fill=TEXT if ground == SURFACE else on_fill(ground))
            if (r, c) in red and given:
                d.line([(x + 2, y + 2), (x + n - 3, y + n - 3)], fill=on_fill(fill))
                d.line([(x + 3, y + 2), (x + n - 2, y + n - 3)], fill=on_fill(fill))
    _ws2_shape(d, about, (message[0] + 1, message[1] + 2, 13), _ws2_colour(about))
    d.text((message[0] + 20, message[1] + 1), say, font=F2, fill=TEXT)
    for p, (x, y, cw, ch) in enumerate(chips):
        colour = _ws2_colour(p)
        fill = colour if p == turn else PANEL
        ink = on_fill(colour) if p == turn else TEXT
        d.rectangle([x, y, x + cw - 1, y + ch - 1], fill=fill)
        _ws2_shape(d, p, (x + 5, y + (ch - _WS2_SHAPE) // 2, _WS2_SHAPE), ink if p == turn else colour,
                   on_fill(ink) if p == turn else on_fill(colour))
        d.text((x + cw - 20, y + ch // 2 + 1), str(sum(o == p for o in owner.values())), font=F4,
               fill=ink, anchor="mm")
    for i, (wd, _, _) in enumerate(_WS2_WORDS):
        x, cy = words_x + (i // per_col) * word_w, words_y + (i % per_col) * 17 + 8
        d.text((x + 14, cy), wd, font=F2, fill=MUTED if wd in owner else TEXT, anchor="lm")
        if wd in owner:
            colour = _ws2_colour(owner[wd])
            _ws2_shape(d, owner[wd], (x, cy - 4, 9), colour)
            d.rectangle([x + 13, cy, x + 14 + d.textlength(wd, font=F2), cy + 1], fill=colour)
    button(d, hint, "Hint")
    colour = _ws2_colour(turn)
    button(d, check_r, "Check", fill=colour if check else SURFACE, tc=on_fill(colour) if check else MUTED)
    return im


def wordsearch_two_miss(tall=False):
    """Player 2 took PLANT and a letter too many: the word is player 1's."""
    return wordsearch_two({"CLOUD": 0, "BEAR": 1, "PLANT": 0}, turn=1, held=None, wrong=((6, 1), (6, 6)),
                          given=("PLANT",), say="Extra letters! Player 1 scores", about=0, check=False,
                          tall=tall)


def wordsearch_picture():
    """ROBIN has just been found, and there is a robin in each of its boxes."""
    return wordsearch(found=("CLOUD", "PLANT", "ROBIN"), line=None, scratch=("ROBIN", None))


def _mode_card(d, card, name, line, level, last, picture, large=False):
    """One way to play a game: Ui::drawModeCard() (src/ui/ModeCards.cpp).
    `card` and `picture` are (x, y, w, h); the words go under the picture of
    a tall card and beside that of a wide one."""
    x, y, w, h = card
    if last:
        d.rounded_rectangle([x - 2, y - 2, x + w + 1, y + h + 1], 8, fill=ACCENT)
    else:
        d.rounded_rectangle([x + 2, y + 3, x + w + 1, y + h + 2], 6, fill=_ws_mix(BG, (0, 0, 0), 45))
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 6, fill=PANEL)
    d.line([x + 4, y + 1, x + w - 5, y + 1], fill=tuple(min(255, c * 138 // 100) for c in PANEL))
    d.line([x + 4, y + h - 2, x + w - 5, y + h - 2], fill=tuple(c * 68 // 100 for c in PANEL))
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 6, outline=ACCENT if last else OUTLINE)
    tall = h > w
    px, py, pw, ph = picture
    rx, ry = (x + 5, py + ph + 4) if tall else (px + pw + 9, y + 4)
    rw, rh = x + w - 5 - rx, y + h - 4 - ry
    name_f, line_f, name_h, step = (F4, F2, 26, 18) if large else (F2, F1, 16, 10)
    words, lines = line.split(), [""]
    for word in words:
        more = (lines[-1] + " " + word).strip()
        if d.textlength(more, font=line_f) > rw and lines[-1]:
            lines.append(word)
        else:
            lines[-1] = more
    total = name_h + 2 + len(lines) * step + 13
    top = ry + 3 if tall else ry + max(0, (rh - total) // 2)
    foot = ry + rh - 6
    note = min(foot, top + name_h + 2 + 2 * step + 6) if tall else foot
    cx, anchor = (rx + rw // 2, "mm") if tall else (rx, "lm")
    d.text((cx, top + name_h // 2), name, font=name_f, fill=TEXT, anchor=anchor)
    for i, text in enumerate(lines):
        d.text((cx, top + name_h + 2 + i * step + step // 2), text, font=line_f, fill=on_fill_soft(PANEL), anchor=anchor)
    if level:
        d.text((cx, note), "Level %d" % level, font=F1, fill=TEXT, anchor=anchor)


def _ws_mix(a, b, percent):
    return tuple(a[i] + (b[i] - a[i]) * percent // 100 for i in range(3))


def wordsearch_choose(tall=False, last=0):
    """The way in (WordSearchStart.cpp): the name in letter boxes, a card for
    each way of playing with a picture of it, and the one played last marked."""
    w, h = (PW, PH) if tall else (W, H)
    im, d = blank(w, h); topbar(d, "Word Search", w=w)
    (cx0, cy0, cw, ch), dx, dy, box, title, title_y = (
        ((8, 63, 224, 77), 0, 85, 16, 19, 36) if tall else ((5, 61, 98, 149), 106, 0, 15, 20, 35))
    x = (w - 10 * title - title // 2) // 2
    for i, ch_ in enumerate("WORDSEARCH"):
        fill = SUCCESS if i < 4 else ACCENT
        x += title // 2 if i == 4 else 0
        d.rectangle([x, title_y, x + title - 2, title_y + title - 2], fill=fill)
        d.text((x + title / 2, title_y + title / 2), ch_, font=F2, fill=on_fill(fill), anchor="mm")
        x += title
    grid, cat, sun, fox = "CATSRFEUKOBNDXIW", 0x0007, 0x0888, 0x2220
    ways = (("Word list", "Find each word", 5), ("No list", "Find all you can", 2), ("2 players", "Take turns", 0))
    for way, (name, line, level) in enumerate(ways):
        card = (cx0 + way * dx, cy0 + way * dy, cw, ch)
        pw, ph = 4 * box + 29, 4 * box - 1
        px, py = ((card[0] + 9, card[1] + (ch - ph) // 2) if tall else (card[0] + (cw - pw) // 2, card[1] + 9))
        _mode_card(d, card, name, line, level, way == last, (px, py, pw, ph), large=tall)
        for i, letter in enumerate(grid):
            bx, by, bit = px + i % 4 * box, py + i // 4 * box, 1 << i
            fill = SUCCESS if way == 0 and cat & bit else SURFACE
            if way == 2 and sun & bit:
                fill = _ws2_colour(1)
            if way == 2 and fox & bit:
                d.rectangle([bx, by, bx + box - 2, by + box - 2], fill=SURFACE)
                fill = _ws2_colour(0)
                r = box // 2 - 1
                d.ellipse([bx + box // 2 - 1 - r, by + box // 2 - 1 - r, bx + box // 2 - 1 + r, by + box // 2 - 1 + r], fill=fill)
            else:
                d.rectangle([bx, by, bx + box - 2, by + box - 2], fill=fill)
            d.text((bx + box / 2, by + box / 2), letter, font=F2, fill=TEXT if fill == SURFACE else on_fill(fill), anchor="mm")
        x, step = px + 4 * box + 5, ph // 3
        for i, word in enumerate(("CAT", "SUN", "FOX")):
            y = py + step // 2 + i * step
            if way == 0:
                d.text((x, y), word, font=F2, fill=on_fill_soft(PANEL) if i == 0 else TEXT, anchor="lm")
                if i == 0:
                    d.rectangle([x - 1, y, x + 22, y + 1], fill=SUCCESS)
            elif way == 1:
                d.line([x, y + 5, x + 23, y + 5], fill=TEXT)
        if way == 1:
            gx, gy, glass = px + box * 3 // 2, py + box * 5 // 2 - 6, (236, 243, 250)
            d.line([gx + 9, gy + 9, gx + 22, gy + 22], fill=WARN, width=6)
            d.ellipse([gx - 15, gy - 15, gx + 15, gy + 15], fill=WARN)
            d.ellipse([gx - 12, gy - 12, gx + 12, gy + 12], fill=glass)
            d.text((gx + 1, gy + 1), "O", font=F4, fill=(0, 0, 0), anchor="mm")
        if way == 2:
            for p in range(2):
                qx, qy, colour = x + 12, py + 4 + p * ph // 2, _ws2_colour(p)
                d.ellipse([qx - 5, qy, qx + 5, qy + 10], fill=colour)
                d.pieslice([qx - 9, qy + 12, qx + 9, qy + 30], 180, 360, fill=colour)
    if not tall:
        ground = _ws_mix(BG, SURFACE, 60)
        for i, letter in enumerate("QKTREEXMBZPLUMVWJDS"):
            x = (w - 19 * 15) // 2 + i * 15
            d.rectangle([x, 220, x + 13, 233], fill=ground)
            d.text((x + 7, 227), letter, font=F1, fill=_ws_mix(ground, MUTED, 55), anchor="mm")
    return im


def wordsearch_result(scores=(3, 1), won=(1, 0), tall=False):
    """Two players' puzzle over (drawResult())."""
    w, h = (PW, PH) if tall else (W, H)
    im, d = blank(w, h); topbar(d, "Word Search", w=w)
    boxes = ((20, 84, w - 40, 78), (20, 170, w - 40, 78)) if tall else ((20, 80, 136, 96), (164, 80, 136, 96))
    winner = None if scores[0] == scores[1] else int(scores[1] > scores[0])
    d.text((w / 2, 58 if tall else 56), "A draw!" if winner is None else "Player %d wins!" % (winner + 1),
           font=F4, fill=TEXT, anchor="mm")
    for i, (x, y, bw, bh) in enumerate(boxes):
        colour = _ws2_colour(i)
        fill, ink = (colour, on_fill(colour)) if winner == i else (PANEL, TEXT)
        d.rounded_rectangle([x, y, x + bw - 1, y + bh - 1], 8, fill=fill)
        cx, cy = x + bw // 2, y + bh * 2 // 5
        _ws2_shape(d, i, (cx - 14 - _WS2_SHAPE, cy - _WS2_SHAPE // 2, _WS2_SHAPE),
                   ink if winner == i else colour, on_fill(ink) if winner == i else on_fill(colour))
        d.text((cx + 14, cy), str(scores[i]), font=F4, fill=ink, anchor="mm")
        d.text((cx, y + bh - 16), "Puzzles won: %d" % won[i], font=F2, fill=ink, anchor="mm")
    y, bw = (268 if tall else 192), (w - 48) // 2
    button(d, (20, y, bw, 32), "Play again")
    button(d, (w - 20 - bw, y, bw, 32), "Menu")
    return im


# Crossword, level 5 (Five words): a fixed 5x5 puzzle, as CrosswordCourse.h
# would cross it. Each word, its first square and its direction, in the order
# the game reads its clues: across first, top to bottom, left to right.
_XW_WORDS = (("TIGER", (0, 0), "A", "A big cat with stripes."),
             ("EAR", (4, 2), "A", "You hear with it."),
             ("TRAIN", (0, 0), "D", "It runs on tracks."),
             ("GRAPE", (0, 2), "D", "A small fruit on a vine."),
             ("RIVER", (0, 4), "D", "Water that flows."))


def _xw_cells(word):
    w, (r, c), dr, _ = next(x for x in _XW_WORDS if x[0] == word)
    return [(r + k, c) if dr == "D" else (r, c + k) for k in range(len(w))]


def crossword(solved=("TIGER", "TRAIN"), sel="GRAPE", typed="R", tiles="PRESAL", wrong=False):
    """Crossword, level 5: TIGER and TRAIN in, GRAPE being spelled.

    Geometry from CrosswordDraw.cpp. The grid's area (6, 34, 200, 150), a
    square min(30, area.h/rows, area.w/cols), the grid centred in it and each
    square a box a pixel in from its neighbours, its letter in font 4 when
    the box is 26px or more. The panel at x 210, 104 wide: the level at y 34,
    its name at 52, the dots at 68, the clue box (210, 74, 104, 74) -- "Across word" or "Down
    word" in font 1, then the clue in font 2 -- and Hint (210, 152, 104, 28).
    The tiles along y 188, 46 tall, each pitch min(34, 252 / count) and 3px
    apart, centred in x 6..258; Erase at (262, 188, 52, 46). `typed` is what
    the player has put into the chosen word's open squares, in order, and a
    tile it came from is an empty slot. `sel` None is the finished puzzle.
    """
    im, d = blank(); topbar(d, "Crossword")
    grid = {}
    for wd, *_ in _XW_WORDS:
        for k, cell in enumerate(_xw_cells(wd)):
            grid[cell] = wd[k]
    locked = {cell for wd in solved for cell in _xw_cells(wd)}
    shown = {cell: grid[cell] for cell in locked}
    sel_cells = _xw_cells(sel) if sel else []
    open_cells = [cell for cell in sel_cells if cell not in locked]
    for cell, ch in zip(open_cells, typed):
        shown[cell] = ch
    nxt = open_cells[len(typed)] if len(typed) < len(open_cells) else None

    rows, cols = 5, 5
    area = (6, 34, 200, 150)
    s = min(30, area[3] // rows, area[2] // cols)
    gx, gy = area[0] + (area[2] - s * cols) // 2, area[1] + (area[3] - s * rows) // 2
    for (r, c), ch in grid.items():
        if wrong and (r, c) in open_cells:
            fill = ERROR
        elif (r, c) in locked:
            fill = SUCCESS
        elif (r, c) == nxt:
            fill = ACCENT
        elif (r, c) in sel_cells:
            fill = WARN
        else:
            fill = SURFACE
        ink = TEXT if fill == SURFACE else on_fill(fill)
        x, y = gx + c * s + 1, gy + r * s + 1
        d.rectangle([x, y, x + s - 3, y + s - 3], fill=fill, outline=OUTLINE if fill == SURFACE else fill)
        if (r, c) in shown:
            d.text((x + (s - 2) / 2, y + (s - 2) / 2 + 1), shown[(r, c)], font=F4 if s - 2 >= 26 else F2,
                   fill=ink, anchor="mm")

    d.text((212, 34), "Level 5", font=F2, fill=TEXT)
    d.text((212, 54), "Five words", font=F1, fill=MUTED)
    level_dots(d, 212, 68, 2)
    d.rectangle([210, 74, 313, 147], fill=SURFACE, outline=OUTLINE)
    if sel is None:
        d.text((214, 78), "All done!", font=F2, fill=SUCCESS)
    else:
        _, _, way, clue = next(x for x in _XW_WORDS if x[0] == sel)
        d.text((214, 77), "Across word" if way == "A" else "Down word", font=F1, fill=MUTED)
        lines, line = [], ""
        for word in clue.split():
            trial = (line + " " + word).strip()
            if d.textlength(trial, font=F2) > 96 and line:
                lines.append(line)
                line = word
            else:
                line = trial
        lines.append(line)
        for i, ln in enumerate(lines[:3]):
            d.text((214, 90 + i * 16), ln, font=F2, fill=TEXT)
    button(d, (210, 152, 104, 28), "Hint")

    used, left = set(), list(typed)
    for i, t in enumerate(tiles):
        if t in left:
            left.remove(t)
            used.add(i)
    if sel is not None and tiles:
        pitch = min(34, 252 // len(tiles))
        x0 = 6 + (252 - pitch * len(tiles)) // 2
        for i, t in enumerate(tiles):
            x = x0 + i * pitch
            box = [x, 188, x + pitch - 4, 233]
            if i in used:
                d.rounded_rectangle(box, 4, fill=BG, outline=OUTLINE)
            else:
                d.rounded_rectangle(box, 4, fill=PANEL, outline=OUTLINE)
                d.text((x + (pitch - 3) / 2, 188 + 23), t, font=F4, fill=TEXT, anchor="mm")
    button(d, (262, 188, 52, 46), "Erase")
    return im


def slide(layout=None, moves=14):
    im, d = blank(); topbar(d, "Slide Puzzle")
    d.text((10, 36), "Moves %d" % moves, font=F2, fill=TEXT)
    size, cell = 3, 48
    grid = size * cell
    sx, sy = (W - grid) // 2, 68
    layout = [1, 2, 3, 4, 5, 6, 7, 0, 8] if layout is None else layout
    for i, v in enumerate(layout):
        x, y = sx + (i % size) * cell, sy + (i // size) * cell
        if v == 0:
            d.rectangle([x, y, x + cell, y + cell], fill=BG, outline=OUTLINE)
            continue
        d.rounded_rectangle([x + 2, y + 2, x + cell - 2, y + cell - 2], 5, fill=BLUE, outline=OUTLINE)
        d.text((x + cell / 2 - 6, y + cell / 2 - 9), str(v), font=F4, fill=WHITE)
    d.text((W / 2 - d.textlength("Slide tiles into order", font=F2) / 2, 218),
           "Slide tiles into order", font=F2, fill=MUTED)
    return im


def oddone(picked=False, score="Right 5", practice=False):
    """Odd One Out, level 7 (Ignore the rest): the circles come in two
    colours, split four and five so neither is alone, and the odd card is
    the one square. Geometry from OddOneOutGame.cpp: nine cards at
    (36 + col*86, 70 + row*50, 66, 40), radius 13, the header on y=35, the
    line at (8, 52, 304, 16) in font 1, and once answered a ring 2-3px
    outside the odd card and, on that line, the reaction time in
    microseconds with the visit's fastest right answer. Right of the header,
    wrong answers in a row out of the five that end the run; under the grid
    (TARGET_LINE, centred on y=226), the nearest other player still ahead.

    practice=True is the same grid in Practice (OddOneOutModes.cpp): the
    tally and "Practice" in the header, no time anywhere, and under the grid
    "No clock: take your time" or, once answered, Next at (110, 215, 100,
    21)."""
    im, d = blank(); topbar(d, "Odd One Out")
    d.text((10, 35), "Level 7  " + score, font=F2, fill=TEXT)
    level_dots(d, 10 + d.textlength("Level 7  " + score, font=F2) + 7, 43, 4 if picked else 3)
    if practice:
        d.text((W - 8 - d.textlength("Practice", font=F2), 35), "Practice", font=F2, fill=MUTED)
        if picked:
            button(d, (110, 215, 100, 21), "Next", SUCCESS, on_fill(SUCCESS))
        else:
            hint = "No clock: take your time"
            d.text((W / 2 - d.textlength(hint, font=F2) / 2, 226 - F2.size / 2 - 1), hint,
                   font=F2, fill=MUTED)
    else:
        wrong = "Wrong 0 of 5" if picked else "Wrong 1 of 5"
        d.text((W - 8 - d.textlength(wrong, font=F2), 35), wrong, font=F2, fill=TEXT)
        beat = "To beat: Mia, 9 right, avg 912480 us"
        d.text((W / 2 - d.textlength(beat, font=F2) / 2, 226 - F2.size / 2 - 1), beat,
               font=F2, fill=TEXT)
    if picked and practice:
        q, ink = "Right! Tap Next when you are ready", SUCCESS
    elif picked:
        q, ink = "Reaction 842560 us   Fastest 612480 us", TEXT
    else:
        q, ink = "Tap the one that is different", MUTED
    d.text((W / 2 - d.textlength(q, font=F1) / 2, 56), q, font=F1, fill=ink)
    blue, green = (90, 178, 255), (50, 255, 128)
    second = {0, 2, 5, 7}
    for i in range(9):
        r = (36 + (i % 3) * 86, 70 + (i // 3) * 50, 66, 40)
        d.rounded_rectangle([r[0], r[1], r[0] + r[2], r[1] + r[3]], 6, fill=SURFACE,
                            outline=OUTLINE)
        if picked and i == 4:
            for k in (2, 3):
                d.rounded_rectangle([r[0] - k, r[1] - k, r[0] + r[2] + k, r[1] + r[3] + k],
                                    6 + k, outline=SUCCESS)
        cx, cy = r[0] + r[2] // 2, r[1] + r[3] // 2
        col = green if i in second else blue
        if i == 4:
            d.rectangle([cx - 12, cy - 12, cx + 12, cy + 12], fill=col, outline=OUTLINE)
        else:
            d.ellipse([cx - 13, cy - 13, cx + 13, cy + 13], fill=col, outline=OUTLINE)
    return im


def oddone_choose(last="Timed"):
    """Odd One Out's first screen: the two modes. Geometry from
    OddOneOutModes.cpp: the question centred on y=56 in font 2, two cards
    (20|164, 76, 136, 118), the name on y+28 in font 4, two lines on y+62 and
    y+82, and on the one chosen last an accent fill and "Last time" on
    y+104 in font 1."""
    im, d = blank(); topbar(d, "Odd One Out")

    def centre(x, y, text, f, ink):
        d.text((x - d.textlength(text, font=f) / 2, y - f.size / 2 - 1), text, font=f, fill=ink)

    centre(W / 2, 56, "How do you want to play?", F2, TEXT)
    cards = [("Timed", "Race the clock", "Beat your fastest"),
             ("Practice", "No clock", "Next when ready")]
    for i, (name, l1, l2) in enumerate(cards):
        x, y, w, h = (20 if i == 0 else 164), 76, 136, 118
        fill = ACCENT if name == last else PANEL
        d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 8, fill=fill, outline=OUTLINE)
        ink = on_fill(fill)
        cx = x + w / 2
        centre(cx, y + 28, name, F4, ink)
        centre(cx, y + 62, l1, F2, ink)
        centre(cx, y + 82, l2, F2, ink)
        if name == last:
            centre(cx, y + 104, "Last time", F1, on_fill_soft(fill))
    return im


def oddone_chart(you_ms=843, fastest_ms=612):
    """Timed, a right answer, once the ring has had its 300 ms: the chart
    over the middle of the grid. Geometry from OddOneOutModes.cpp: the panel
    (40, 92, 240, 96) with its outline a pixel outside, the heading centred
    on y=108, the rows centred on y=136 and y=164, labels at x=52, bars from
    x=120 at most 96 long and 16 high, the seconds 6px after the bar. The
    heading says the gap (OddOneTimes::chartHeading(), in the tenths the
    bars show); the longer bar past the shorter is the gap in the warning
    colour, with a line in the text colour from 2px above the first bar to
    2px below the second where it starts. Default: 0.2 s behind."""
    im = oddone(True, "Right 6")
    d = ImageDraw.Draw(im)
    x, y, w, h = 40, 92, 240, 96
    d.rounded_rectangle([x - 1, y - 1, x + w, y + h], 9, outline=OUTLINE)
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 8, fill=PANEL)

    def tenths(ms):
        return max(1, (ms + 50) // 100)

    def secs(t):
        return "%d.%d s" % (t // 10, t % 10)

    gap = tenths(you_ms) - tenths(fastest_ms)
    if gap < 0:
        head, ink = "New fastest! %s faster" % secs(-gap), SUCCESS
    elif gap == 0:
        head, ink = ("New fastest, only just!", SUCCESS) if you_ms < fastest_ms \
            else ("Same as your fastest!", TEXT)
    else:
        head, ink = "%s behind your fastest" % secs(gap), TEXT
    d.text((x + w / 2 - d.textlength(head, font=F2) / 2, 108 - F2.size / 2 - 1), head,
           font=F2, fill=ink)
    longest = max(you_ms, fastest_ms)

    def width(ms):
        return 96 if ms >= longest else max(4, 96 * ms // longest)

    you_w, fast_w = width(you_ms), width(fastest_ms)
    for cy, label, ms, bw, other, colour in ((136, "You", you_ms, you_w, fast_w, ACCENT),
                                             (164, "Fastest", fastest_ms, fast_w, you_w, SUCCESS)):
        d.text((52, cy - F2.size / 2 - 1), label, font=F2, fill=TEXT)
        d.rectangle([120, cy - 8, 120 + bw - 1, cy + 7], fill=colour)
        if bw > other:
            d.rectangle([120 + other, cy - 8, 120 + bw - 1, cy + 7], fill=WARN)
        d.text((120 + bw + 6, cy - F2.size / 2 - 1), secs(tenths(ms)), font=F2, fill=TEXT)
    if you_w != fast_w:
        gx = 120 + min(you_w, fast_w)
        d.line([(gx, 136 - 8 - 2), (gx, 164 + 8 + 1)], fill=TEXT)
    return im


def oddone_marked(shape="circle"):
    """Odd One Out, level 6 (Close colours) in the Colour-safe theme: nine
    cards of one shape, one of them a shade lighter, and that one with a hole
    in its middle as well, because its colour is all it differs by
    (OddOneCourse::holeDrawn()). Geometry from drawItem() in
    OddOneOutGame.cpp: a hole of radius 4 (MARK_R) in the card's own ground
    with an outline, on the middle of the shape, which for a triangle is a
    third of the way in from its base."""
    from check_contrast import parse_palettes
    kept = {name: globals()[name] for name in THEME_NAMES}
    apply_theme(next(p for p in parse_palettes() if p["name"] == "Colour-safe"))
    try:
        im, d = blank(); topbar(d, "Odd One Out")
        d.text((10, 35), "Level 6  Right 5", font=F2, fill=TEXT)
        level_dots(d, 10 + d.textlength("Level 6  Right 5", font=F2) + 7, 43, 3)
        wrong = "Wrong 1 of 5"
        d.text((W - 8 - d.textlength(wrong, font=F2), 35), wrong, font=F2, fill=TEXT)
        q = "Tap the one that is different"
        d.text((W / 2 - d.textlength(q, font=F1) / 2, 56), q, font=F1, fill=MUTED)
        plain = _palette_rgb(0x5D9F)
        # shade(0x5D9F, lighter, SHADE_STEP): 40 in the hundred towards white.
        lighter = _palette_rgb(((11 + 20 * 40 // 100) << 11) | ((44 + 19 * 40 // 100) << 5) | 31)
        for i in range(9):
            x, y, w, h = 36 + (i % 3) * 86, 70 + (i // 3) * 50, 66, 40
            d.rounded_rectangle([x, y, x + w, y + h], 6, fill=SURFACE, outline=OUTLINE)
            cx, cy, size, hole = x + w // 2, y + h // 2, 13, y + h // 2
            col = lighter if i == 5 else plain
            if shape == "circle":
                d.ellipse([cx - size, cy - size, cx + size, cy + size], fill=col, outline=OUTLINE)
            elif shape == "square":
                d.rounded_rectangle([cx - size, cy - size, cx + size - 1, cy + size - 1], 3,
                                    fill=col, outline=OUTLINE)
            else:
                up = 1 if shape == "triangle" else -1
                d.polygon([(cx, cy - up * size), (cx - size, cy + up * size),
                           (cx + size, cy + up * size)], fill=col, outline=OUTLINE)
                hole = cy + up * (size // 3)
            if i == 5:
                d.ellipse([cx - 4, hole - 4, cx + 4, hole + 4], fill=SURFACE, outline=OUTLINE)
        return im
    finally:
        globals().update(kept)


def oddone_practice():
    """Practice, answered: no time anywhere, and Next under the grid."""
    return oddone(True, "Right 5 of 6", practice=True)


def oddone_over():
    """Odd One Out once five wrong in a row end a run. Geometry from
    OddOneOutGame::renderOver(): the reason on y=44 and the run on y=62 in
    font 2, the place on y=86 in font 4, the ranking from y=112 every 15px
    (rank at 24, name at 48, right answers right-aligned to 196, average to
    296), and the two buttons (24|164, 208, 132, 28)."""
    im, d = blank(); topbar(d, "Odd One Out")
    yellow = (255, 216, 0)

    def centre(y, text, f, ink):
        d.text((W / 2 - d.textlength(text, font=f) / 2, y - f.size / 2 - 1), text, font=f, fill=ink)

    centre(44, "Five wrong in a row", F2, ERROR)
    centre(62, "This run: 11 right, avg 804160 us", F2, TEXT)
    centre(86, "You placed 2nd of 4", F4, yellow)
    centre(106, "Your best run yet", F1, SUCCESS)
    rows = [("Mia", 12, 912480, False), ("You", 11, 804160, True),
            ("Sam", 9, 1021760, False), ("Ravi", 6, 0, False)]
    for i, (name, right, avg, you) in enumerate(rows):
        y = 112 + i * 15
        ink = yellow if you else TEXT
        d.text((24, y), f"{i + 1}.", font=F2, fill=ink)
        d.text((48, y), name, font=F2, fill=ink)
        r = f"{right} right"
        d.text((196 - d.textlength(r, font=F2), y), r, font=F2, fill=ink)
        a = f"{avg} us" if avg else "-"
        d.text((296 - d.textlength(a, font=F2), y), a, font=F2, fill=ink)
    button(d, (24, 208, 132, 28), "Play again", SUCCESS, ink_for(SUCCESS))
    button(d, (164, 208, 132, 28), "Home")
    return im


def shapearith(answered=True):
    """ObjectAddGame at level 2, a take-away just answered. Geometry from the
    game: panels (8|180, 50, 132, 110), shapes in rows of five at x + 18 +
    col * 24, y + 50 + row * 26, radius 10; the strip under the panels at 166;
    the level and the tally right-aligned in the header row."""
    im, d = blank(); topbar(d, "Shape Arith")
    d.text((8, 34), "5 take away 2 circles", font=F2, fill=TEXT)
    dots = W - 8 - GOAL_W
    d.text((dots - 7 - d.textlength("Level 2", font=F2), 34), "Level 2", font=F2, fill=TEXT)
    level_dots(d, dots, 42, 3 if answered else 2)
    tally = "3/6" if answered else "2/5"
    d.text((160 - d.textlength(tally, font=F2) / 2, 59), tally, font=F2, fill=TEXT)

    def cell(p, i):
        return p[0] + 18 + (i % 5) * 24, p[1] + 50 + (i // 5) * 26

    lp = (8, 50, 132, 110)
    d.rounded_rectangle([lp[0], lp[1], lp[0] + lp[2], lp[1] + lp[3]], 6, fill=PANEL, outline=OUTLINE)
    d.text((lp[0] + lp[2] / 2 - d.textlength("left", font=F1) / 2, lp[1] + 7),
           "left", font=F1, fill=MUTED)
    for i in range(3):
        cx, cy = cell(lp, i)
        d.ellipse([cx - 10, cy - 10, cx + 10, cy + 10], fill=(110, 190, 255), outline=OUTLINE)
    d.line([(148, 106), (172, 106)], fill=(249, 158, 158), width=2)
    d.polygon([(172, 106), (164, 101), (164, 111)], fill=(249, 158, 158))
    rp = (180, 50, 132, 110)
    d.rounded_rectangle([rp[0], rp[1], rp[0] + rp[2], rp[1] + rp[3]], 6, fill=PANEL, outline=OUTLINE)
    d.text((rp[0] + rp[2] / 2 - d.textlength("take away", font=F1) / 2, rp[1] + 7),
           "take away", font=F1, fill=MUTED)
    for i in range(2):
        cx, cy = cell(rp, i)
        d.ellipse([cx - 10, cy - 10, cx + 10, cy + 10], fill=(249, 158, 158), outline=OUTLINE)
    msg = "Correct - tap for next" if answered else "How many are left?"
    d.text((W / 2 - d.textlength(msg, font=F1) / 2, 165), msg, font=F1,
           fill=SUCCESS if answered else MUTED)
    for i, v in enumerate(["2", "3", "4", "5"]):
        button(d, (15 + i * 76, 178, 62, 42), v,
               SUCCESS if v == "3" else PANEL, ink_for(SUCCESS) if v == "3" else TEXT, F4)
    return im


def calendar(goal=3):
    """Calendar, Days at level 2: across the join of the week.

    Geometry from SequenceGame.cpp: the track buttons, the tally and the
    level right of them, the prompt on y=70, the subject's box at
    (60, 84, 200, 52), the tiles at (8 + col*159, 152 + row*48, 152, 40).
    The wrong tiles are CalendarCourse's: the day on the other side, the day
    the question starts from, and one too far.
    """
    im, d = blank(); topbar(d, "Calendar")
    for m, lab in enumerate(["Days", "Months"]):
        r = (8 + m * 124, 32, 120, 26)
        button(d, r, lab, BLUE if m == 0 else PANEL, WHITE if m == 0 else TEXT)
    d.text((W - 8 - d.textlength("4/5", font=F2), 33), "4/5", font=F2, fill=TEXT)
    d.text((W - 8 - d.textlength("Level 2", font=F1), 50), "Level 2", font=F1, fill=TEXT)
    q = "What comes AFTER:"
    d.text((W / 2 - d.textlength(q, font=F2) / 2, 62), q, font=F2, fill=TEXT)
    d.rounded_rectangle([60, 84, 259, 135], 8, fill=SURFACE, outline=BLUE)
    d.text((W / 2 - d.textlength("Sunday", font=F4) / 2, 97), "Sunday", font=F4, fill=TEXT)
    g = goal_words(goal, 2)
    x = (W - GOAL_W - 8 - d.textlength(g, font=F2)) / 2
    level_dots(d, x, 144, goal)
    d.text((x + GOAL_W + 8, 136), g, font=F2, fill=TEXT)
    for i, day in enumerate(["Saturday", "Monday", "Sunday", "Tuesday"]):
        r = (8 + (i % 2) * 159, 152 + (i // 2) * 48, 152, 40)
        button(d, r, day, SUCCESS if day == "Monday" else PANEL,
               (0, 0, 0) if day == "Monday" else TEXT)
    return im


def numberline(answered=True):
    """Number Line, level 2: the question first, then the frog checks it.

    Geometry from NumberLineGame.cpp: header at y=34, the question centred on
    y=62 in font 4, the note on y=90, the line at y=162 from x=22 over 276px,
    the frog 14px above it, buttons at (14 + i*74, 194, 64, 38). The options
    are NumberLineCourse's for 6 + 3: the start counted as a hop (8), the
    frog sent the wrong way and the hop count read off (both 3), one past.
    """
    im, d = blank(); topbar(d, "Number Line")
    d.text((8, 34), "Level 2", font=F2, fill=TEXT)
    level_dots(d, 8 + d.textlength("Level 2", font=F2) + 7, 42, 4 if answered else 3)
    d.text((W - 8 - d.textlength("4/5", font=F2), 34), "4/5", font=F2, fill=TEXT)
    q = "6 + 3 = 9" if answered else "6 + 3 = ?"
    d.text((W / 2 - d.textlength(q, font=F4) / 2, 49), q, font=F4,
           fill=SUCCESS if answered else TEXT)
    note = "Correct!" if answered else "Where will the frog land?"
    d.text((W / 2 - d.textlength(note, font=F2) / 2, 82), note, font=F2,
           fill=SUCCESS if answered else MUTED)
    y = 162

    def nx(n):
        return 22 + n * 276 // 10

    if answered:
        for k in range(3):
            d.arc([nx(6 + k), y - 20, nx(7 + k), y + 20], 180, 360, fill=(255, 200, 0), width=2)
    d.line([(18, y), (302, y)], fill=TEXT, width=1)
    for n in range(11):
        x = nx(n)
        d.line([(x, y - 6), (x, y + 6)], fill=TEXT)
        d.text((x - d.textlength(str(n), font=F1) / 2, y + 9), str(n), font=F1, fill=TEXT)
    at = 9 if answered else 6
    fx, fy = nx(at), y - 14
    d.ellipse([fx - 9, fy - 9, fx + 9, fy + 9], fill=(80, 230, 80), outline=TEXT)
    d.text((fx - d.textlength(str(at), font=F1) / 2, fy - 4), str(at), font=F1, fill=(0, 0, 0))
    for i, v in enumerate(["8", "9", "3", "10"]):
        ok = answered and v == "9"
        button(d, (14 + i * 74, 194, 64, 38), v,
               SUCCESS if ok else (36, 132, 204), ink_for(SUCCESS) if ok else (255, 255, 255), F4)
    return im


SI_TAB_LABELS = ["Board", "Memory", "Network", "BLE", "Batt", "App", "Traffic"]
# SystemInfoApp::TAB_SHORT_LABELS: what a strip narrower than the full
# labels' 280px draws instead (portrait, 240px).
SI_TAB_SHORT_LABELS = ["Board", "Mem", "Net", "BLE", "Batt", "App", "Traffic"]


def _si_tabs(d, active):
    """Mirrors SystemInfoApp: a 24px strip at TOP_BAR_HEIGHT+2 on the ground,
    the width shared out by what each label needs at font 1 (six pixels a
    character plus ten), as SystemInfoApp::tabRect() does."""
    labels = SI_TAB_LABELS
    weights = [6 * len(s) + 10 for s in labels]
    total = sum(weights)
    y = 32
    d.rectangle([0, y, W - 1, y + 24], fill=BG)
    rects, before = [], 0
    for i, lab in enumerate(labels):
        x = W * before // total
        before += weights[i]
        nx = W if i == len(labels) - 1 else W * before // total
        rects.append((x, y, nx - x, 24))
        ui_tab(d, rects[-1], lab, i == active, page=SURFACE)
    ui_tab_baseline(d, y + 24, 0, W, rects[active])


def _si_rows(d, rows, top=66, right=300, value_x=160):
    """RowList geometry: labels at x+6, values at max(92, w/2), 16px rows.

    `right` narrows the value column the way RowList does when it is drawing a
    scroll bar, so a mock-up of an overflowing list is not wider than the real
    one. Kind "a" is an Action chip: 22px of row holding an 18px button, drawn
    from the label column like RowList::draw() does."""
    y = top
    for kind, label, value, colour in rows:
        if kind == "s":
            d.text((6, y), label, font=F2, fill=MUTED)
            # RowList: the rule starts where the heading ends, 54px at least.
            rule_x = 6 + max(54, int(d.textlength(label, font=F2)) + 8)
            d.line([(rule_x, y + 8), (right, y + 8)], fill=OUTLINE)
            y += 18
        elif kind == "a":
            button(d, (6, y, min(150, right - 6), 18), label, PANEL, TEXT, F1)
            y += 22
        else:
            d.text((6, y), label, font=F1, fill=MUTED)
            d.text((value_x, y), value, font=F1, fill=colour or TEXT)
            y += 16
    return y


def _scrollbar(d, rect, total_h, offset=0):
    """RowList::drawScrollBar geometry: 6px wide, 2px in from the right edge."""
    x, y, w, h = rect
    if total_h <= h:
        return
    track = (x + w - 6 - 2, y + 3, 6, h - 6)
    d.rounded_rectangle([track[0], track[1], track[0] + track[2], track[1] + track[3]],
                        3, fill=PANEL, outline=OUTLINE)
    thumb_h = max(18, int(track[3] * h / total_h))
    travel = max(1, track[3] - thumb_h)
    thumb_y = track[1] + int(offset * travel / max(1, total_h - h))
    d.rounded_rectangle([track[0] + 1, thumb_y + 1,
                         track[0] + track[2] - 1, thumb_y + thumb_h - 1],
                        2, fill=(88, 164, 224))


def systeminfo_ble():
    im, d = blank(); topbar(d, "System Info")
    _si_tabs(d, 3)
    _si_rows(d, [
        ("s", "Beacon", "", None),
        ("r", "Status", "Advertising", SUCCESS),
        ("r", "Mode", "BLE Advertise Only", None),
        ("s", "On Air", "", None),
        ("r", "Name", "Braino-A4F2", None),
        ("r", "Family ID", "Braino", None),
        ("r", "Device ID", "A4F2", None),
        ("s", "Mfr Data", "", None),
        ("r", "Company", "0xffff unassigned", None),
        ("r", "Family", "Braino (BR)", None),
        ("r", "Nearby play", "Sharing", WARN),
        ("r", "Game index", "12 Maze", None),
        ("r", "Best score", "7", None),
        ("s", "Privacy", "", None),
        ("r", "Player name", "Not Broadcast", SUCCESS),
        ("r", "Wi-Fi SSID", "Not Broadcast", SUCCESS),
        ("r", "Open game", "Broadcast", WARN),
        ("r", "Best score", "Broadcast", WARN),
    ])
    d.rounded_rectangle([306, 63, 312, 236], 3, fill=PANEL, outline=OUTLINE)
    d.rounded_rectangle([307, 66, 311, 130], 2, fill=(88, 164, 224))
    return im


def systeminfo_battery():
    """SystemInfoPower.cpp, on a handheld that has a current sensor."""
    im, d = blank(); topbar(d, "System Info")
    _si_tabs(d, 4)
    _si_rows(d, [
        ("s", "Now", "", None),
        ("r", "Measured by", "Battery current sensor", None),
        ("r", "Battery", "62%  3.84 V", None),
        ("r", "Draw", "640 mA", None),
        ("r", "On charger", "No", None),
        ("s", "Result", "", None),
        ("r", "On battery", "2:14 h", None),
        ("r", "Most drain", "Awake full WL (71%)", WARN),
        ("s", "States", "", None),
        ("r", "Awake full WL", "640 mA  21.0%/h  1:32 h", None),
        ("r", "Asleep W", "210 mA  7.5%/h  0:42 h", None),
    ])
    return im


def systeminfo_traffic():
    """SystemInfoTraffic.cpp: the last 31 days of requests, newest first.

    The value column is RowList::setValueColumn(96) -- labels here are times
    and short names, values are host names -- and the list is scrolled to the
    requests, as an owner who opened the tab to read them would have it. Times,
    counts and versions are illustrative; the servers and paths are the
    firmware's own."""
    im, d = blank(); topbar(d, "System Info")
    _si_tabs(d, 6)
    _si_rows(d, [
        ("s", "Last 31 days", "", None),
        ("r", "Showing", "1-6 of 6, newest first", MUTED),
        ("r", "12-02 09:14", "Clock: time received, 48 B", None),
        ("r", " x3 to 15:14", "SNTP client", MUTED),
        ("r", "12-02 08:02", "Update: newest 5.15.0, 200, 98 B", None),
        ("r", "", "iamankushpandit.github.io", MUTED),
        ("r", "12-02 08:01", "Clock: time received, 48 B", None),
        ("r", "", "pool.ntp.org", MUTED),
        ("r", "12-02 08:01", "Time zone: UTC-5:00, 200, 6 B", None),
        ("r", "", "ip-api.com", MUTED),
        ("r", "12-01 18:40", "Clock: no answer", WARN),
        ("r", "", "time.google.com", MUTED),
    ], right=294, value_x=96)
    _scrollbar(d, (0, 63, W, 240 - 63), 560, 150)
    return im


def systeminfo_memory():
    im, d = blank(); topbar(d, "System Info")
    _si_tabs(d, 1)
    y = _si_rows(d, [
        ("s", "Heap", "", None),
        ("r", "Used", "63.4 KB / 320 KB", None),
    ])
    d.rounded_rectangle([6, y, 300, y + 8], 3, fill=PANEL, outline=OUTLINE)
    d.rounded_rectangle([7, y + 1, 66, y + 7], 2, fill=SUCCESS)
    y += 12
    _si_rows(d, [
        ("r", "Free", "256.6 KB", None),
        ("r", "Min free", "124.7 KB", None),
        ("r", "Largest", "110.2 KB", None),
        ("r", "Fragmented", "13%", SUCCESS),
    ], top=y)
    y += 64
    d.rounded_rectangle([6, y, 300, y + 8], 3, fill=PANEL, outline=OUTLINE)
    d.rounded_rectangle([7, y + 1, 45, y + 7], 2, fill=SUCCESS)
    _si_rows(d, [
        ("s", "CPU", "", None),
        ("r", "Loop load", "18% (3/17 ms)", None),
        ("r", "Worst frame", "31 ms", None),
    ], top=y + 14)
    return im


def nearby():
    """Nearby: the anonymous peer list.

    Geometry from NearbyApp: a full-width toggle at y=TOP_BAR_HEIGHT+6 with
    30px height, then the RowList below it."""
    im, d = blank(); topbar(d, "Nearby")
    button(d, (8, 36, 304, 30), "Sharing: On", SUCCESS, (12, 20, 14))
    rows = [
        ("s", "You", "", None),
        ("r", "Your tag", "A4F2", None),
        ("r", "Listening", "Yes", SUCCESS),
        # A NAMED peer: the label is the heading and the tag stays as a row,
        # because the tag is what travels and is the only way to spot a label
        # sitting on the wrong device.
        ("s", "RAVI", "", None),
        ("r", "Tag", "7C1B", MUTED),
        ("r", "Distance", "Near", MUTED),
        ("r", "Playing", "Maze", None),
        ("r", "Their best", "9 lvl", WARN),
        ("r", "Your best", "7 lvl", None),
        ("r", "", "They are ahead of you", WARN),
        ("a", "Poke 7C1B", "", None),
        # Find sits beside Poke on every peer, named or not, and is not
        # admin-gated -- a young player who has lost the console is exactly who needs
        # it. Poke nudges somebody holding their device; Find rings until the
        # device is picked up.
        ("a", "Find RAVI", "", None),
        ("a", "Rename 7C1B", "", None),
        # An IDLE peer, deliberately: this one is at its launcher with no game
        # open, and it still gets a Poke chip. The chip was originally added
        # after an early `continue` on this path, so a console sitting at its
        # launcher -- the state you most often want to nudge somebody out of --
        # was the one kind of peer that could not be poked. Keeping an idle
        # peer in the mock-up is what makes that regression visible again.
        ("s", "B930", "", None),
        ("r", "Distance", "Far", MUTED),
        ("r", "Playing", "Choosing a game", MUTED),
        ("a", "Poke B930", "", None),
        ("a", "Find B930", "", None),
        ("a", "Name B930", "", None),
    ]
    content = (0, 72, W, H - 72)
    # The value column narrows when a scroll bar is present, as RowList does.
    _si_rows(d, rows, top=76, right=288)
    # Two peers already overflow the panel, which is what the bar is for.
    total = 12 + sum(18 if k == "s" else 22 if k == "a" else 16 for k, _, _, _ in rows)
    _scrollbar(d, content, total)
    return im


def about_intro():
    """About, page one: the mark, the version, and what is on the device.

    THIS PAGE HAD NO MOCK-UP UNTIL THE MARK WAS DRAWN ON IT WRONG. The three
    other About pages had one each; this one -- the first page anybody sees --
    did not, so when the product name became artwork there was nothing to look
    at, and a wordmark whose bottom rows were painted over by the copyright
    line beneath it shipped. The lines below are the real y positions from
    AboutGame::renderIntro(), so the collision would have been visible here.
    """
    import re as _re
    import console_games
    esp32 = console_games.by_key()["esp32"]
    version = _firmware_version()
    board = _re.search(r'BOARD_NAME=\\"([^"\\]+)',
                       (ROOT / "platformio.ini").read_text(encoding="utf-8")).group(1)
    im, d = blank(); topbar(d, "About")
    d.rounded_rectangle([10, 38, 309, 195], 6, fill=SURFACE, outline=OUTLINE)
    _draw_logo(d, 14 + _logo_mask("WORD_SMALL")[3],
               48 + _logo_mask("WORD_SMALL")[1] // 2, TEXT, "WORD_SMALL")
    for y, text, font, colour in (
            (70, "%s, 2026" % COPYRIGHT_SHORT, F1, MUTED),
            (84, "Educational games for %s." % board, F1, MUTED),
            # AboutApp drops "Version " rather than cut the version short.
            (102, ("Version %s" % version
                   if d.textlength("Version %s" % version, font=F2) <= W - 28
                   else version), F2, TEXT),
            (126, "%d of %d games play on this console." % (esp32["played"], esp32["total"]),
             F2, TEXT),
            (142, "Dimmed on the home screen: press one to see why.", F1, MUTED),
            (156, "195 flags and 50 US states, stored.", F1, MUTED),
            (170, "Two-console play: experimental.", F1, MUTED),
            (184, "Up to 5 players, plus a Guest.", F1, MUTED)):
        d.text((14, y), text, font=font, fill=colour)
    button(d, (12, 206, 92, 28), "Prev")
    button(d, (216, 206, 92, 28), "Next")
    d.text((W / 2 - 14, 212), "1/10", font=F2, fill=MUTED)
    return im


def about_password():
    """About: where the Wi-Fi password lives, said on the device."""
    im, d = blank(); topbar(d, "About")
    d.rounded_rectangle([10, 38, 309, 195], 6, fill=SURFACE, outline=OUTLINE)
    d.text((14, 44), "The Wi-Fi password", font=F2, fill=TEXT)
    for y, text, colour in ((70, "Kept in this device's memory", TEXT),
                            (84, "as plain text, not encrypted.", TEXT),
                            (102, "Anyone holding the device with", MUTED),
                            (116, "a USB cable can read it. Over", MUTED),
                            (130, "the air, nobody can.", MUTED),
                            (148, "This is how nearly every ESP32", MUTED),
                            (162, "device works, open source or", MUTED),
                            (176, "not. It is not specific to us.", MUTED)):
        d.text((14, y), text, font=F1, fill=colour)
    button(d, (12, 206, 92, 28), "Prev")
    button(d, (216, 206, 92, 28), "Next")
    d.text((W / 2 - 14, 212), "8/12", font=F2, fill=MUTED)
    return im


def about_warranty():
    """About: what the owner is accepting by using it."""
    im, d = blank(); topbar(d, "About")
    d.rounded_rectangle([10, 38, 309, 195], 6, fill=SURFACE, outline=OUTLINE)
    d.text((14, 44), "Use it knowing this", font=F2, fill=TEXT)
    for y, text, colour in ((70, "Use a network you would not", TEXT),
                            (84, "mind sharing: a phone hotspot,", TEXT),
                            (98, "or a guest network.", TEXT),
                            (112, "This console is provided as is,", MUTED),
                            (126, "with no warranty and no", MUTED),
                            (140, "responsibility accepted for any", MUTED),
                            (154, "loss or damage. Using it means", MUTED),
                            (168, "accepting that, and the risk", MUTED),
                            (182, "described here.", MUTED)):
        d.text((14, y), text, font=F1, fill=colour)
    button(d, (12, 206, 92, 28), "Prev")
    button(d, (216, 206, 92, 28), "Next")
    d.text((W / 2 - 14, 212), "9/12", font=F2, fill=MUTED)
    return im


def about_credits():
    """About: whose artwork the games draw, and the privacy lines under it.

    The rows are AboutApp::renderCredits()'s, at its y less 4 (PIL draws a
    font-1 line from its cell's top, the panel from its baseline box). Human
    Body's line is the CC BY 4.0 attribution its drawings ask for wherever
    they are shown."""
    im, d = blank(); topbar(d, "About")
    d.rounded_rectangle([10, 38, 309, 195], 6, fill=SURFACE, outline=OUTLINE)
    d.text((14, 44), "Artwork credits", font=F2, fill=TEXT)
    for y, text, colour in ((70, "Flags: lipis/flag-icons (MIT).", MUTED),
                            (84, "State flags: fonttools/region-flags.", MUTED),
                            (98, "State outlines: Natural Earth.", MUTED),
                            (112, "Capitals: mledoze/countries (ODbL).", MUTED),
                            (126, "Human Body: DBCLS (CC BY 4.0), modified.", MUTED),
                            (140, "No accounts. No tracking.", TEXT),
                            (154, "See \"What the radios do\".", TEXT),
                            (168, "Scores and progress live in this", MUTED),
                            (182, "device's own memory.", MUTED)):
        d.text((14, y), text, font=F1, fill=colour)
    button(d, (12, 206, 92, 28), "Prev")
    button(d, (216, 206, 92, 28), "Next")
    d.text((W / 2 - 18, 212), "16/18", font=F2, fill=MUTED)   # as the PC build numbers it
    return im


def about_radios():
    im, d = blank(); topbar(d, "About")
    d.rounded_rectangle([10, 38, 309, 195], 6, fill=SURFACE, outline=OUTLINE)
    d.text((14, 44), "What the radios do", font=F2, fill=TEXT)
    d.text((14, 70), "Wi-Fi: clock every 6h, daily update check.", font=F1, fill=MUTED)
    d.text((14, 84), "Time-zone lookup at each start until picked.", font=F1, fill=MUTED)
    d.text((14, 100), "Now: connected", font=F1, fill=TEXT)
    d.text((14, 120), "Bluetooth beacon", font=F2, fill=TEXT)
    d.text((14, 146), "Now: broadcasting Braino-A4F2", font=F1, fill=WARN)
    d.text((14, 162), "Nearby on: game + best score.", font=F1, fill=WARN)
    d.text((14, 176), "No name, no profile, no location.", font=F1, fill=MUTED)
    button(d, (12, 206, 92, 28), "Prev")
    button(d, (216, 206, 92, 28), "Next")
    d.text((W / 2 - 14, 212), "7/9", font=F2, fill=MUTED)
    return im


def about_phones():
    """About: phones in the room, the page after the radios on a console
    that serves phones a page (an HDMI socket: a Raspberry Pi, the RG40XX V).
    No ESP32 board has it. Whether the page is up, how many phones have it
    open and the code a phone types to be the remote are read on the device;
    these are illustrative. Drawn as the administrator sees it, with New
    code; the y positions are AboutApp::renderPhones()'s, font 2 drawn 4px
    higher for PIL's ascent as in every About mock-up."""
    im, d = blank(); topbar(d, "About")
    d.rounded_rectangle([10, 38, 309, 195], 6, fill=SURFACE, outline=OUTLINE)
    d.text((14, 44), "Phones in the room", font=F2, fill=TEXT)
    for y, text, colour in ((68, "Phones on the same Wi-Fi can be its", MUTED),
                            (82, "remote, and play group games.", MUTED),
                            (100, "Now: the page is up, 2 phones", TEXT),
                            (150, "Nothing leaves this network for it. The code,", MUTED),
                            (164, "a phone and a group-game name are never stored;", MUTED),
                            (178, "what a phone types into a screen is kept.", MUTED)):
        d.text((14, y), text, font=F1, fill=colour)
    d.text((14, 120), "Remote code: 1234", font=F2, fill=TEXT)
    button(d, (210, 118, 96, 28), "New code")
    button(d, (12, 206, 92, 28), "Prev")
    button(d, (216, 206, 92, 28), "Next")
    d.text((W / 2 - 14, 212), "8/14", font=F2, fill=MUTED)
    return im


def about_cards():
    """About: games from a card, the page before the radios in a build that
    runs them (GUME_CARD_GAMES: every ESP32 board, the RG40XX V, the Pi).

    The y positions are AboutApp::renderCards(): the heading at 48 (drawn at
    44 here, like every About mock-up, for PIL's font-2 ascent), then font-1
    paragraphs from 74, 14 a line and 4 between paragraphs. The count is read
    from the shelf on the device; this one is illustrative, and as the
    administrator sees it (anybody else is told how many were given to
    players, since only those are read for them). The counter is
    the E32R28T-1's: 56 games make eight game pages, the BOOT key a controls
    page, and the phones page is stepped over. On a board a card game stops
    the Wi-Fi station while it is open (SleepPower::stationRestsForCardGames()),
    so the paragraph on what it cannot reach says so in its own two lines."""
    im, d = blank(); topbar(d, "About")
    d.rounded_rectangle([10, 38, 309, 195], 6, fill=SURFACE, outline=OUTLINE)
    d.text((14, 44), "Games from a card", font=F2, fill=TEXT)
    for y, text, colour in ((74, "Somebody else's program, run shut in.", MUTED),
                            (88, "Only the administrator finds new ones.", MUTED),
                            (106, "Now: 5 from a card, 1 waiting, 5 not signed", TEXT),
                            (124, "It cannot reach the internet, the settings", MUTED),
                            (138, "or a player's name; Wi-Fi is off while it runs.", MUTED),
                            (156, "Its scores stay on its own card.", MUTED),
                            (170, "With Nearby on, it can send moves.", MUTED)):
        d.text((14, y), text, font=F1, fill=colour)
    button(d, (12, 206, 92, 28), "Prev")
    button(d, (216, 206, 92, 28), "Next")
    d.text((W / 2 - 14, 212), "11/18", font=F2, fill=MUTED)
    return im


def about_traffic():
    """About: the traffic log, the page after the radios. The count is read
    from the log on the device; this one is illustrative."""
    im, d = blank(); topbar(d, "About")
    d.rounded_rectangle([10, 38, 309, 195], 6, fill=SURFACE, outline=OUTLINE)
    d.text((14, 44), "What it asked the internet", font=F2, fill=TEXT)
    for y, text, colour in ((70, "Each time query, time-zone", MUTED),
                            (84, "lookup and update check of the", MUTED),
                            (98, "last 31 days is kept here.", MUTED),
                            (116, "Now: 41 requests kept", TEXT),
                            (134, "It is never sent. It keeps no IP", MUTED),
                            (148, "address, network name or place.", MUTED),
                            (168, "An administrator can read it in", MUTED),
                            (182, "System Info, on the Traffic tab.", MUTED)):
        d.text((14, y), text, font=F1, fill=colour)
    button(d, (12, 206, 92, 28), "Prev")
    button(d, (216, 206, 92, 28), "Next")
    d.text((W / 2 - 14, 212), "8/13", font=F2, fill=MUTED)
    return im


def about_build():
    im, d = blank(); topbar(d, "About")
    d.rounded_rectangle([10, 38, 309, 195], 6, fill=SURFACE, outline=OUTLINE)
    d.text((14, 44), "This build", font=F2, fill=TEXT)
    d.text((14, 70), "Which firmware is on this device.", font=F1, fill=MUTED)
    d.text((14, 92), "Branch", font=F1, fill=TEXT)
    d.text((14, 104), "dev", font=F2, fill=MUTED)
    d.text((14, 130), "Commit", font=F1, fill=TEXT)
    d.text((14, 142), "403b280", font=F2, fill=MUTED)
    d.text((14, 168), "Built", font=F1, fill=TEXT)
    d.text((14, 182), "Aug 26 2026 14:28", font=F1, fill=MUTED)
    button(d, (12, 206, 92, 28), "Prev")
    button(d, (216, 206, 92, 28), "Next")
    d.text((W / 2 - 14, 212), "9/10", font=F2, fill=MUTED)
    return im


def about_updates():
    """About: is there a newer firmware, and where to get it.

    Drawn in the state that matters -- an update IS available -- because that
    is the state the page exists for and the one nobody sees while developing.
    The version numbers are illustrative; everything on the real page is read
    from the device and from BRAINO_UPDATE_PAGE_URL, which is compiled in.
    """
    im, d = blank(); topbar(d, "About")
    d.rounded_rectangle([10, 38, 309, 195], 6, fill=SURFACE, outline=OUTLINE)
    d.text((14, 44), "Updates", font=F2, fill=TEXT)
    d.text((14, 70), "Braino does not update itself.", font=F1, fill=MUTED)
    d.text((14, 90), "Installed", font=F1, fill=TEXT)
    d.text((14, 102), "5.7.0", font=F2, fill=MUTED)
    d.text((14, 128), "Latest available", font=F1, fill=TEXT)
    d.text((14, 140), "5.8.0", font=F2, fill=WARN)
    d.text((14, 166), "Get it from", font=F1, fill=TEXT)
    d.text((14, 180), "iamankushpandit.github.io/Gume", font=F1, fill=MUTED)
    button(d, (12, 206, 92, 28), "Prev")
    button(d, (216, 206, 92, 28), "Next", PANEL, MUTED)  # last page: disabled
    d.text((W / 2 - 14, 212), "10/10", font=F2, fill=MUTED)
    return im


def percent(goal=3):
    im, d = blank(); topbar(d, "Percent")
    q = "What percent?"   # PercentCircleGame: font 4, centred on x=160, y=60
    d.text((160 - d.textlength(q, font=F4) / 2, 48), q, font=F4, fill=MUTED)

    # Draw circle at (96, 139) with radius 62
    cx, cy, r = 96, 139, 62

    # Draw the circle background and outline
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(81, 113, 147), outline=BLUE)

    # Draw shaded portion (60%)
    import math
    for angle in range(-90, -90 + 216, 3):  # 60% of 360 = 216 degrees
        rad = math.radians(angle)
        x = cx + int(r * math.cos(rad))
        y = cy + int(r * math.sin(rad))
        next_angle = angle + 3
        next_rad = math.radians(next_angle)
        next_x = cx + int(r * math.cos(next_rad))
        next_y = cy + int(r * math.sin(next_rad))
        d.polygon([
            (cx, cy),
            (x, y),
            (next_x, next_y)
        ], fill=(255, 202, 84))

    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=BLUE, width=2)

    # Draw spokes every 10%
    for i in range(10):
        angle = -90 + i * 36
        rad = math.radians(angle)
        x = cx + int(r * math.cos(rad))
        y = cy + int(r * math.sin(rad))
        d.line([(cx, cy), (x, y)], fill=(100, 150, 200), width=1)

    # Level 2's options for 60%: the empty part (40%), a ten either side.
    for i, pct in enumerate(["40%", "50%", "60%", "70%"]):
        rr = (164 + (i % 2) * 76, 96 + (i // 2) * 44, 70, 38)
        button(d, rr, pct, SUCCESS if pct == "60%" else PANEL,
               on_fill(SUCCESS) if pct == "60%" else TEXT)

    # Score line
    d.text((8, 226), "Level 2  Score 15  Streak 2", font=F1, fill=TEXT)
    level_dots(d, W - 10 - GOAL_W, 230, goal)
    words = goal_words(goal, 2)
    d.text((241 - d.textlength(words, font=F2) / 2, 198), words, font=F2, fill=MUTED)

    return im


def percent_make():
    """Percent, the round where the player shades the circle themselves.

    Drawn part way to the target on purpose: OK is the same colour here as it
    is on the right amount. It used to turn green the moment the shading
    matched, which told the player the answer before they had given one.
    Rects are PercentCircleGame's own minusRect/valueRect/plusRect/okRect."""
    import math
    im, d = blank(); topbar(d, "Percent")
    q = "Shade 70%"
    d.text((160 - d.textlength(q, font=F4) / 2, 48), q, font=F4, fill=MUTED)

    cx, cy, r = 96, 139, 62
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(81, 113, 147), outline=BLUE)
    for angle in range(-90, -90 + 162, 3):  # 45% of 360 = 162 degrees
        a, b = math.radians(angle), math.radians(angle + 3)
        d.polygon([(cx, cy),
                   (cx + int(r * math.cos(a)), cy + int(r * math.sin(a))),
                   (cx + int(r * math.cos(b)), cy + int(r * math.sin(b)))],
                  fill=(255, 202, 84))
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=BLUE, width=2)
    for i in range(10):
        a = math.radians(-90 + i * 36)
        d.line([(cx, cy), (cx + int(r * math.cos(a)), cy + int(r * math.sin(a)))],
               fill=(100, 150, 200), width=1)

    button(d, (164, 152, 34, 34), "-")
    d.rounded_rectangle([200, 152, 237, 185], 4, fill=PANEL, outline=OUTLINE)
    v = "?"     # from Fives on the circle is read, not this box
    d.text((219 - d.textlength(v, font=F1) / 2, 164), v, font=F1, fill=TEXT)
    button(d, (240, 152, 34, 34), "+")
    button(d, (276, 152, 34, 34), "OK", ACCENT, on_fill(ACCENT))

    d.text((8, 226), "Level 3  Score 7  Streak 5", font=F1, fill=TEXT)
    level_dots(d, W - 10 - GOAL_W, 230, 5)
    words = goal_words(5, 3)
    d.text((241 - d.textlength(words, font=F2) / 2, 198), words, font=F2, fill=MUTED)
    return im


def grewords(answered=True, progress="142 / 250"):
    """GRE Words, Quiz tab: the word, four glosses, one right."""
    im, d = blank(); topbar(d, "GRE Words")
    for i, (lab, x) in enumerate([("Study", 0), ("Quiz", 160)]):
        active = (i == 1)
        top = 30 if active else 34
        h = 22 if active else 18
        fillc = SURFACE if active else PANEL
        d.rounded_rectangle([x, top, x + 159, top + h], 4, fill=fillc, outline=OUTLINE)
        d.text((x + 80 - d.textlength(lab, font=F2) / 2, top + h / 2 - 6), lab,
               font=F2, fill=TEXT if active else MUTED)
    d.line([(0, 52), (319, 52)], fill=OUTLINE)

    word = "laconic"
    d.text((W / 2 - d.textlength(word, font=F4) / 2, 60), word, font=F4, fill=TEXT)

    opts = ["using very few words", "eager to argue or fight",
            "lasting a very short time", "showing great attention to detail"]
    for i, o in enumerate(opts):
        y = 88 + i * 34
        fillc = SUCCESS if answered and i == 0 else PANEL
        ink = (0, 0, 0) if answered and i == 0 else TEXT
        d.rounded_rectangle([10, y, 309, y + 30], 5, fill=fillc, outline=OUTLINE)
        d.text((18, y + 15 - 5), o, font=F1, fill=ink)

    d.text((8, 226), "40 pts  x4", font=F1, fill=MUTED)
    d.text((312 - d.textlength(progress, font=F1), 226), progress, font=F1, fill=MUTED)
    return im


def grewords_study():
    """GRE Words, Study tab: the card flipped to its meaning."""
    im, d = blank(); topbar(d, "GRE Words")
    for i, (lab, x) in enumerate([("Study", 0), ("Quiz", 160)]):
        active = (i == 0)
        top = 30 if active else 34
        h = 22 if active else 18
        fillc = SURFACE if active else PANEL
        d.rounded_rectangle([x, top, x + 159, top + h], 4, fill=fillc, outline=OUTLINE)
        d.text((x + 80 - d.textlength(lab, font=F2) / 2, top + h / 2 - 6), lab,
               font=F2, fill=TEXT if active else MUTED)
    d.line([(0, 52), (319, 52)], fill=OUTLINE)

    d.rounded_rectangle([12, 58, 307, 187], 8, fill=SURFACE, outline=OUTLINE)
    d.text((160 - d.textlength("laconic", font=F2) / 2, 70), "laconic", font=F2, fill=TEXT)
    d.text((22, 94), "using very few words", font=F1, fill=SUCCESS)
    d.text((22, 140), "His laconic reply was a single word.", font=F1, fill=MUTED)

    button(d, (12, 192, 92, 30), "Knew it", GREEN, WHITE)
    button(d, (114, 192, 92, 30), "Didn't", (178, 58, 58), WHITE)
    button(d, (216, 192, 92, 30), "Next")
    d.text((8, 226), "40 pts  x4", font=F1, fill=MUTED)
    return im


# Scores, on its side and upright: ScoresApp.cpp and ScoresLayout.h, where
# everything comes off the panel's own width. The rows are games that keep a
# score, in the order the screen lists them, with the names and units their
# listings give (AppScoreInfo in GameListings.cpp).

SCORES_TABS = ("Mine", "Device", "Practice")


def scores_tabs(d, active_index):
    """ScoresApp::tabRect(): each tab as wide as its label and 16px, 6px
    between them, the rule under them at 52. Gives back where they end."""
    rects, x = [], 8
    for lab in SCORES_TABS:
        rects.append((x, 34, round(d.textlength(lab, font=F2)) + 16, 18))
        x += rects[-1][2] + 6
    for i, lab in enumerate(SCORES_TABS):
        ui_tab(d, rects[i], lab, i == active_index)
    end = rects[-1][0] + rects[-1][2]
    ui_tab_baseline(d, 52, 8, end, rects[active_index])
    return end


def scores_tab_row_note(d, text, tabs_end, w, try_large=True):
    """ScoresApp::drawTabRowNote: right-aligned on the tab row, in the room
    from 8px past the last tab to w - 8, at font 2 if it fits, else font 1,
    else not at all. The name used to be at y = 60 and the headings at
    y = 64, inside row 0, which covered them on the panel."""
    room = w - 8 - (tabs_end + 8)
    for f, ok in ((F2, try_large), (F1, True)):
        if ok and d.textlength(text, font=f) <= room:
            d.text((w - 8 - d.textlength(text, font=f), 34 + 9 - (7 if f is F2 else 5)),
                   text, font=f, fill=TEXT if try_large else MUTED)
            return


def scores_rows(d, rows, w=W, h=H):
    """ScoresApp::rowRect() and ScoresLayout::columns(): five rows between the
    tabs and the buttons, never closer than 30px, and the numbers off the
    row's own right edge. The second goes where a row cannot hold two beside a
    name, as on a panel 240px wide. A row is the name, the best, what stands
    second and its ink; "lower is better" goes in the gap where it is so."""
    pitch = max(30, ((h - 32) - 56 - 4) // 5)
    row_w = w - 16
    second_right = 8 + row_w - 6
    show_second = row_w - 68 * 2 - 14 >= 96
    first_right = second_right - 68 if show_second else second_right
    for i, (name, best, second, ink, lower) in enumerate(rows):
        y = 56 + i * pitch
        mid = y + (pitch - 2) // 2
        d.rounded_rectangle([8, y, 8 + row_w - 1, y + pitch - 3], 4, fill=SURFACE, outline=OUTLINE)
        name = fitted_text(d, name, first_right - 68 - 16 - 6, F2)
        d.text((16, mid - 6), name, font=F2, fill=TEXT)
        best_x = first_right - d.textlength(best, font=F2)
        d.text((best_x, mid - 6), best, font=F2, fill=read_on(SUCCESS, SURFACE))
        if show_second:
            d.text((second_right - d.textlength(second, font=F2), mid - 6), second, font=F2, fill=ink)
        for note in ("lower is better", "lower wins") if lower else ():
            note_w = d.textlength(note, font=F1)
            if note_w <= best_x - 6 - (16 + d.textlength(name, font=F2) + 6):
                d.text((best_x - 6 - note_w, mid - 5), note, font=F1, fill=MUTED)
                break


def scores_buttons(d, w=W, h=H):
    """ScoresApp::prevRect(), switchRect() and nextRect() on the first page of
    several, so Prev is greyed (Ui::drawPagerButton)."""
    side, middle, y = round(w * 0.275), round(w * 0.35), h - 32
    button(d, (8, y, side, 26), "Prev", SURFACE, MUTED)
    button(d, ((w - middle) // 2, y, middle, 26), fitted_text(d, "Profiles", middle - 12, F2),
           ACCENT, on_fill(ACCENT))
    button(d, (w - 8 - side, y, side, 26), "Next")


def scores_mine():
    """Scores, Mine: this player's best and worst in each game, and the
    player's name at the end of the tab row."""
    im, d = blank(); topbar(d, "Scores")
    scores_tab_row_note(d, "Ava", scores_tabs(d, 0), W)
    scores_rows(d, [("Memory", "14moves", "22moves", MUTED, True),
                    ("Math", "120pts", "80pts", MUTED, False),
                    ("Multiply", "250pts", "240pts", MUTED, False),
                    ("Maze", "9lvl", "7lvl", MUTED, False),
                    ("Space", "26pts", "11pts", MUTED, False)])
    scores_buttons(d)
    return im


def scores_device():
    """Scores, Device: the best on this console in each game and who holds it,
    in the warning colour where it is the player looking, here Priya."""
    im, d = blank(); topbar(d, "Scores")
    scores_tabs(d, 1)
    mine = read_on(WARN, SURFACE)
    scores_rows(d, [("Memory", "12moves", "Liam", MUTED, False),
                    ("Math", "150pts", "Kai", MUTED, False),
                    ("Multiply", "250pts", "Priya", mine, False),
                    ("Maze", "12lvl", "Ava", MUTED, False),
                    ("Space", "31pts", "Priya", mine, False)])
    scores_buttons(d)
    return im


# Progress (src/games/ProgressApp.cpp), over ProgressLayout.h's rectangles at
# 320x240. One made-up player; the words and the suggestion are ones
# PlayInsight's rules can say.
PROGRESS_NOTE = "Only for the administrator. This never leaves this console."
PROGRESS_WHY = "Play it together this week. It shows Fractions as a picture."


def _progress_lines(d, words, room):
    lines = [""]
    for word in words.split():
        longer = (lines[-1] + " " + word).strip()
        if lines[-1] and d.textlength(longer, font=F2) > room:
            lines.append(word)
        else:
            lines[-1] = longer
    return lines


def _progress_foot(d):
    note = _progress_lines(d, PROGRESS_NOTE, W - 16)
    foot = H - 2 - 16 * len(note)
    for i, line in enumerate(note):
        d.text((8, foot + i * 16), line, font=F2, fill=MUTED)
    return foot


def _progress_tip(d, bottom, game):
    """The game to play, whose name is a button, and why."""
    d.rounded_rectangle([8, 51, W - 9, bottom], RADIUS, fill=PANEL, outline=ACCENT)
    lines = _progress_lines(d, PROGRESS_WHY, W - 36)
    big = 28
    y = 51 + (bottom - 50 - big - 16 * len(lines)) // 2
    d.rounded_rectangle([18, y, 34 + d.textlength(game, font=F4), y + big - 2], RADIUS, fill=SURFACE, outline=ACCENT)
    d.text((26, y + big // 2), game, font=F4, fill=read_on(ACCENT, SURFACE), anchor="lm")
    for i, line in enumerate(lines):
        d.text((18, y + big + i * 16), line, font=F2, fill=TEXT)


def progress_player():
    """Progress, a player: the one thing to do, and a word for each subject."""
    im, d = blank(); topbar(d, "Progress")
    button(d, (8, 33, 40, 17), "<")
    button(d, (W - 48, 33, 40, 17), ">")
    button(d, (W - 82, 33, 28, 17), "?")
    d.text((W // 2, 41), "Ava", font=F2, fill=TEXT, anchor="mm")
    foot = _progress_foot(d)
    top = foot - 2 - 5 * 17
    for i, (name, way, word) in enumerate((("Numbers", -1, "Stuck here"), ("Words", 0, "About the same"),
                                           ("World and science", 1, "Getting better"),
                                           ("Puzzles", None, "Not enough yet"),
                                           ("Board games", 1, "Getting better"))):
        y = top + i * 17
        d.rounded_rectangle([8, y, W - 9, y + 15], RADIUS, fill=SURFACE, outline=OUTLINE)
        d.text((13, y + 7), name, font=F2, fill=TEXT, anchor="lm")
        ink = read_on(ACCENT if way == -1 else SUCCESS if way == 1 else MUTED, SURFACE)
        d.text((W - 13, y + 7), word, font=F2, fill=ink, anchor="rm")
        x, cy = W - 28 - int(d.textlength(word, font=F2)), y + 7
        if way:
            d.polygon([(x, cy + 4 * way), (x + 10, cy + 4 * way), (x + 5, cy - 5 * way)], fill=ink)
        elif way == 0:
            d.rectangle([x, cy - 1, x + 10, cy + 1], fill=ink)
    _progress_tip(d, top - 3, "Percent")
    return im


def progress_subject():
    """Progress, a subject: what to do, what goes well and what is hard."""
    im, d = blank(); topbar(d, "Progress")
    button(d, (8, 33, 60, 17), "Back")
    d.text((W // 2, 41), "Numbers", font=F2, fill=TEXT, anchor="mm")
    _progress_foot(d)
    top = 51 + 110 + 2                       # TIP_MOST
    foot = H - 2 - 32
    top = min(top, foot - 2 - 3 * 17)
    _progress_tip(d, top - 3, "Percent")
    for i, (label, what) in enumerate((("Goes well", "Counting, 28 of 30"),
                                       ("Stuck here", "Fractions, Level 4 (26 of 48)"),
                                       ("Last 4 weeks", "84 of 120"))):
        d.text((13, top + i * 17 + 7), label, font=F2, fill=MUTED, anchor="lm")
        d.text((W - 13, top + i * 17 + 7), what, font=F2, fill=TEXT, anchor="rm")
    return im


def _tdiv(a, b):
    """C++'s integer division, which truncates towards zero."""
    q = abs(a) // abs(b)
    return q if (a >= 0) == (b > 0) else -q


# PlayerBubbles.h, restated line for line: the picker's geometry (issue 187,
# one axis, the mark first). Keep in step with that header -- the mock-ups are
# only worth anything while they draw what the firmware draws.
PB_SIGN, PB_FOOT_H, PB_SIDE, PB_NAME_H, PB_DISPLAY_H, PB_ABOVE = 18, 34, 6, 16, 26, 7
PB_RING, PB_RING_W = 3, 2
PB_CLEAR = PB_RING + PB_RING_W + 3
PB_FINGER, PB_STOP_AIR = 28, 4
PB_SMALL_SHORT, PB_BOARD_SHORT, PB_SMALL_D, PB_LEAST_D = 240, 320, 42, 32
PB_TWO_SIGNS = 2 * PB_SIGN + 4


def _pb_name_gap(r):
    return PB_RING + PB_RING_W + 3 + r // 30


def _pb_least_row_gap(d):
    return max(d // 5, 6)


def _pb_lr(r):
    return max(7, min(12, r // 3))


def _pb_block(d):
    return PB_ABOVE + d + _pb_name_gap(d // 2) + PB_NAME_H


def _pb_pitch(d, look, w, cols):
    lr = _pb_lr(d // 2)
    p = d * 3 // 2
    most = (w - 2 * PB_SIDE) // cols
    p = max(p, min(look["widest"] + 12, most))
    r0 = d // 2
    p = max(p, r0 + 1 + r0 // 30 + PB_RING + PB_RING_W + (r0 + PB_CLEAR + r0 // 30 + lr) * 90 // 100 + lr + 1)
    if look["pencils"]:
        own = PB_CLEAR + PB_STOP_AIR
        grow = 1 + d // 60
        p = max(p, d + own + (own * 3 + 1) // 2 + 2 * lr + grow)
        r, dy = d // 2, (d // 2 + PB_CLEAR + lr + PB_STOP_AIR) * 35 // 100
        big, edge = r + 1 + r // 30, 0
        while (edge + 1) ** 2 + dy * dy <= big * big:
            edge += 1
        p = max(p, 2 * (edge + 2 + PB_FINGER))
    return p


def _pb_reach(d, look, pitch):
    r = d // 2
    lr = _pb_lr(r)
    reach = r + 1 + r // 30 + PB_RING + PB_RING_W
    reach = max(reach, min(look["widest"], pitch - 2) // 2)
    reach = max(reach, (r + PB_CLEAR + r // 30 + lr) * 90 // 100 + lr)
    if look["pencils"]:
        reach = max(reach, r + PB_CLEAR + 2 * (lr + PB_STOP_AIR))
    return reach


def _pb_largest(rows, d0, look, w, room):
    cols, n = max(rows), len(rows)
    for d in range(d0, PB_LEAST_D - 1, -2):
        pitch = _pb_pitch(d, look, w, cols)
        across = 2 * _pb_reach(d, look, pitch) + (cols - 1) * pitch + 2 * PB_SIDE <= w
        down = n * _pb_block(d) + (n - 1) * _pb_least_row_gap(d) <= room
        if across and down:
            return d
    return 0


def _pb_frame_as(w, h, signs_w, compact):
    short = min(w, h)
    f = {"small": short <= PB_SMALL_SHORT, "compact": compact, "zoom": 1.0}
    if f["small"]:
        mw, mh, _, centre = _logo_mask("WORD")
        f.update(mark="WORD", markW=mw, markH=mh)
    elif short <= PB_BOARD_SHORT:
        mw, mh, _, centre = _logo_mask("WORD_BIG")
        f.update(mark="WORD_BIG", markW=mw, markH=mh)
    else:
        ww, wh, _, wc = _logo_mask("WORD")
        mh = (short + 4) // 8
        while mh > wh and mh * ww * 10 > w * 6 * wh:
            mh -= 1
        zoom = mh / wh
        f.update(mark="WORD", markW=int(ww * zoom + 0.5), markH=mh, zoom=zoom)
        centre = int(wc * zoom + 0.5)
    x = w // 2 - centre
    if compact:
        most = w - 8 - signs_w - 8 - f["markW"]
        if x > most:
            x = 8 if most < 8 else most
        f.update(markTop=8, signsY=8 + _tdiv(f["markH"] - PB_SIGN, 2), headH=PB_NAME_H)
        f["headY"] = 8 + f["markH"] + 5
    else:
        air = (short * 5 + 50) // 100
        top = air if air >= 6 + PB_SIGN + 6 else 6 + PB_SIGN + 6
        f.update(markTop=top, signsY=6, headH=PB_DISPLAY_H,
                 headY=top + f["markH"] + (f["markH"] * 35 + 50) // 100)
    f["markX"] = x
    return f


def _pb_foot(w, h, look):
    left = 10 + look["batteryW"] + 8
    right = w - 94 - 8 if look["done"] else w - 8
    x = (w - look["copyW"]) // 2
    if x >= left and x + look["copyW"] <= right:
        return h - 22, h - PB_FOOT_H
    y = h - PB_FOOT_H - 12
    return y, y - 6


def _pb_group_in(f, w, h, look):
    _, above = _pb_foot(w, h, look)
    free_top = f["headY"] + f["headH"] + 2 + (5 if f["compact"] else 10)
    room = above - free_top
    n = max(1, min(6, look["count"]))
    lying = w > h
    if n <= (4 if lying else 3):
        pref = [n]
    else:
        pref = [(n + 1) // 2, n // 2]
    alt = []
    if lying and n == 4:
        alt = [2, 2]
    elif not lying and n >= 3:
        alt = [2 if n - k >= 2 else 1 for k in range(0, n, 2)]
    d0 = PB_SMALL_D if f["small"] else min(f["markH"] * 8 // 5, h // 4)
    d0 &= ~1
    d_pref = _pb_largest(pref, d0, look, w, room)
    d_alt = _pb_largest(alt, d0, look, w, room) if alt else 0
    rows = alt if d_alt * 5 > d_pref * 6 else pref
    d = d_alt if rows is alt else d_pref
    fitted = d > 0
    d = d or PB_LEAST_D
    cols = max(rows)
    lr = _pb_lr(d // 2)
    pitch = _pb_pitch(d, look, w, cols)
    if look["pencils"] and cols > 1:
        own = PB_CLEAR + PB_STOP_AIR
        twice = d + 3 * own + 2 * lr + 1 + d // 60
        spare = _tdiv(w - 2 * PB_SIDE - 2 * _pb_reach(d, look, twice), cols - 1)
        pitch = max(pitch, min(twice, spare))
    gap = d // 2
    if len(rows) > 1:
        slack = _tdiv(room - len(rows) * _pb_block(d), len(rows) - 1)
        if slack < gap:
            gap = max(slack, _pb_least_row_gap(d))
    total = len(rows) * _pb_block(d) + (len(rows) - 1) * gap
    spare = room - total
    top = free_top + (_tdiv(spare, 2) if lying else _tdiv(spare * 2, 5)) + PB_ABOVE + d // 2
    return {"fitted": fitted, "rows": rows, "d": d, "r": d // 2, "lr": lr, "pr": lr + PB_STOP_AIR,
            "pitch": pitch, "pitchY": _pb_block(d) + gap, "top": top,
            "freeTop": free_top, "freeBottom": above}


def _pb_look(count=6, pencils=False, done=False, widest=60, copy_w=100, battery_w=32,
             signs_w=PB_TWO_SIGNS):
    return {"count": count, "pencils": pencils, "done": done, "widest": widest,
            "copyW": copy_w, "batteryW": battery_w, "signsW": signs_w}


def _pb_frame(w, h, signs_w=PB_TWO_SIGNS):
    if min(w, h) <= PB_SMALL_SHORT:
        return _pb_frame_as(w, h, signs_w, True)
    large = _pb_frame_as(w, h, signs_w, False)
    g = _pb_group_in(large, w, h, _pb_look(pencils=True, done=True, signs_w=signs_w))
    return large if g["fitted"] and g["d"] >= PB_SMALL_D else _pb_frame_as(w, h, signs_w, True)


def _pb_group(w, h, look):
    return _pb_group_in(_pb_frame(w, h, look["signsW"]), w, h, look)


def _bubble_place(i, w, h, look, in_use=False):
    """PlayerBubbles::place(), as a dict: the bubble (cx, cy, r), its pencil
    (px, py, pr), the administrator's sign (lx, ly, lr), name_y and its cell."""
    g = _pb_group(w, h, look)
    k, row = i, 0
    while row < len(g["rows"]) - 1 and k >= g["rows"][row]:
        k -= g["rows"][row]
        row += 1
    cnt = g["rows"][row] or 1
    r = g["r"]
    cx = w // 2 - (cnt - 1) * g["pitch"] // 2 + k * g["pitch"]
    cy = g["top"] + row * g["pitchY"]
    clear = r + PB_CLEAR
    ld = clear + r // 30 + g["lr"]
    return {"cx": cx, "cy": cy, "r": r + 1 + r // 30 if in_use else r,
            "px": cx + clear + g["pr"], "py": cy + (clear + g["pr"]) * 35 // 100, "pr": g["pr"],
            "lx": cx - ld * 90 // 100, "ly": cy - ld * 43 // 100, "lr": g["lr"],
            "name_y": cy + r + _pb_name_gap(r),
            "cell": (cx - g["pitch"] // 2 + 1, cy - r - PB_ABOVE + 1, g["pitch"] - 2,
                     _pb_block(g["d"]))}


def _picker_mark(d, w, h):
    """ProfileApp::drawMark(): the mark centred at the top, with air above it
    on a larger panel and the signs beside it on a small board."""
    f = _pb_frame(w, h)
    if f["zoom"] == 1.0:
        _draw_logo(d, f["markX"] + _logo_mask(f["mark"])[3], f["markTop"] + f["markH"] // 2,
                   TEXT, f["mark"])
    else:                     # a tablet draws the artwork; the mock-up its mask, enlarged
        mw, mh, rows, _ = _logo_mask(f["mark"])
        z = f["zoom"]
        for y, row in enumerate(rows):
            for x in range(mw):
                if (row[x >> 3] >> (7 - (x & 7))) & 1:
                    x0, y0 = f["markX"] + x * z, f["markTop"] + y * z
                    d.rectangle([x0, y0, x0 + z - 1, y0 + z - 1], fill=TEXT)
    return f


def picker_controls(d, w, h=None):
    """The picker's own padlock and speaker, small in the top right corner:
    LauncherLayout::pickerLockRect()/pickerSpeakerRect(). It has no top bar,
    so without these it had no Lock at all."""
    y = _pb_frame(w, h if h is not None else H)["signsY"]
    speaker_x = w - 8 - CONTROL_H
    slot_sign(d, "padlock", (speaker_x - 4 - CONTROL_H, y, CONTROL_H, CONTROL_H), BG)
    slot_sign(d, "speaker", (speaker_x, y, CONTROL_H, CONTROL_H), BG)


def _bubble_hues():
    """PlayerBubbles.h's HUES, read from it."""
    text = (ROOT / "src/games/PlayerBubbles.h").read_text(encoding="utf-8")
    row = re.search(r"HUES\[PLACES - 1\] = \{([^}]*)\}", text).group(1)
    out = []
    for v in (int(h, 16) for h in row.split(",")):
        out.append(((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31))
    return out


def _bubble_tones(hue):
    """PlayerBubbles::tones(): a shade seen on the ground, and its letter."""
    def lum(c):
        v = [x / 255 for x in c]
        v = [x / 12.92 if x <= 0.03928 else ((x + 0.055) / 1.055) ** 2.4 for x in v]
        return 0.2126 * v[0] + 0.7152 * v[1] + 0.0722 * v[2]

    def ratio(a, b):
        a, b = sorted((lum(a), lum(b)))
        return (b + 0.05) / (a + 0.05)

    white, black, seen = (255, 255, 255), (0, 0, 0), None
    for k in range(17):
        for to in (white, black):
            c = tuple(int(h + (t - h) * k / 16) for h, t in zip(hue, to))
            if ratio(c, BG) < 3:
                continue
            if ratio(c, white) >= 4.5:
                return c, white
            seen = seen or c
    return seen, black if ratio(seen, black) > ratio(seen, white) else white


def _picker_look(d, names, active):
    """ProfileApp::lookOf(): what the picker shows, measured."""
    admin = active == names[0]
    shown = list(names) + ["Guest"] + (["Add Player"] if admin and len(names) < 5 else [])
    return _pb_look(count=len(shown), pencils=admin, done=admin,
                    widest=max(int(d.textlength(n, font=F2)) + 1 for n in shown),
                    copy_w=copyright_w(d), battery_w=battery_width(100))


def _picker(w, h, names, active):
    """ProfileApp::renderPick(): `names` are the players, the administrator
    first; Guest and Add Player follow them. The pencils and Add Player are
    the administrator's (issue 188), so a player's picker has neither."""
    im, d = blank(w, h)
    admin = active == names[0]
    look = _picker_look(d, names, active)

    def disc(cx, cy, r, fill, outline=None):
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=fill, outline=outline)

    f = _picker_mark(d, w, h)
    picker_controls(d, w, h)
    asked = "Choose your profile"
    if not f["compact"] and d.textlength(asked, font=F4) <= w - 16:
        d.text((w / 2 - d.textlength(asked, font=F4) / 2, f["headY"]), asked, font=F4, fill=TEXT)
    else:
        d.text((w / 2 - d.textlength(asked, font=F2) / 2,
                f["headY"] + (f["headH"] - PB_NAME_H) // 2), asked, font=F2, fill=TEXT)
    hues = _bubble_hues()
    for i, who in enumerate(list(names) + ["Guest"]):
        used = who == active
        p = _bubble_place(i, w, h, look, used)
        cx, cy, r = p["cx"], p["cy"], p["r"]
        fill, ink = _bubble_tones(MUTED if who == "Guest" else hues[i])
        if used:
            disc(cx, cy, r + PB_RING + PB_RING_W - 1, fill)
            disc(cx, cy, r + PB_RING - 1, BG)
        disc(cx, cy, r, fill)
        d.text((cx, cy), who[0], font=F4, fill=ink, anchor="mm")
        for along in (0, 1) if used else (0,):
            d.text((cx + along - d.textlength(who, font=F2) / 2, p["name_y"]), who, font=F2,
                   fill=TEXT)
        if who == "Guest":
            continue
        big = "" if p["lr"] < 10 else ", 25"
        if i == 0:
            # Ui::drawAdminSign(), 15 rows on a small panel and 25 on a larger.
            sign(d, "administrator" + big, p["lx"], p["ly"], BG, TEXT)
        if admin:
            # Ui::drawEditSign(), bare on the ground.
            sign(d, "edit" + big, p["px"], p["py"], BG, TEXT)
    if admin and len(names) < 5:
        p = _bubble_place(len(names) + 1, w, h, look)
        cx, cy, r = p["cx"], p["cy"], p["r"]
        disc(cx, cy, r, BG, MUTED)
        arm, thick = r * 2 // 5, max(1, r // 16)
        d.rectangle([cx - arm, cy - thick, cx + arm, cy + thick], fill=TEXT)
        d.rectangle([cx - thick, cy - arm, cx + thick, cy + arm], fill=TEXT)
        d.text((cx - d.textlength("Add Player", font=F2) / 2, p["name_y"]), "Add Player",
               font=F2, fill=TEXT)
    if admin:                           # Done is the administrator's alone
        button(d, (w - 94, h - 30, 86, 25), "Done")
    battery_badge(d, 10 + battery_width(100) // 2, h - 18)
    copy_y, _ = _pb_foot(w, h, look)
    copyright(d, (w - look["copyW"]) // 2, copy_y, MUTED)
    return im


def profiles_pick():
    """The picker as a player sees it: the bubbles alone."""
    return _picker(W, H, ("Sam", "Ada", "Leo", "Mia"), "Ada")


def profiles_admin():
    """The picker in the administrator's session: a pencil beside each player
    and Add Player, the first of them asking for the PIN."""
    return _picker(W, H, ("Sam", "Ada", "Leo", "Mia"), "Sam")


def profiles_guest():
    """ProfileApp::renderGuestNote()."""
    im, d = blank(W, H)
    f = _picker_mark(d, W, H)
    # PlayerBubbles::note(), for a sentence of one line.
    room = H - 8 - f["headY"]
    rest = 26 + (20 - 4) + 32
    r = max(12, min(f["markH"], _tdiv(room - rest - 24, 2)))
    gap = max(8, min(24, _tdiv(room - 2 * r - rest, 4)))
    spare = max(0, room - (2 * r + rest + 3 * gap))
    y0 = f["headY"] + (_tdiv(spare * 2, 5) if H > W else _tdiv(spare, 2))
    cy, heading = y0 + r, y0 + 2 * r + gap
    words = heading + 26 + gap
    ok = (W // 2 - 50, words + 16 + gap, 100, 32)
    fill, ink = _bubble_tones(MUTED)
    d.ellipse([W // 2 - r, cy - r, W // 2 + r, cy + r], fill=fill)
    d.text((W // 2, cy), "G", font=F4, fill=ink, anchor="mm")
    d.text((W // 2 - d.textlength("Playing as Guest", font=F4) / 2, heading), "Playing as Guest",
           font=F4, fill=TEXT)
    note = "Guest's scores are not saved."
    d.text((W // 2 - d.textlength(note, font=F2) / 2, words), note, font=F2, fill=TEXT)
    button(d, ok, "OK", GREEN, on_fill(GREEN))
    return im


# ---------------------------------------------------------------- keypad
# Mirrors Ui::Keypad exactly: ragged QWERTY rows (10/10/9/7) centred, a
# four-key action row (Shift, Space, DEL, OK), and the whole block ANCHORED TO THE BOTTOM above the
# caller's reserved footer. Keep this in step with src/ui/Keypad.cpp -- a
# mock-up of a keyboard that is not the keyboard is worse than no mock-up.
KP_KEYS = ["1234567890", "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM", "^ <>"]
KP_FOOTER_BUTTON = 34


def _keypad(d, screen_w=None, screen_h=None, reserve=KP_FOOTER_BUTTON, lower=False):
    sw = screen_w if screen_w is not None else W
    sh = screen_h if screen_h is not None else H
    tall = sh > sw
    gap = 2 if tall else 4
    key_w = (sw - 16 - 9 * gap) // 10
    key_h = 36 if tall else 26
    pitch = 40 if tall else 29
    y0 = sh - reserve - (4 * pitch + key_h)
    for r, row in enumerate(KP_KEYS):
        y = y0 + r * pitch
        if r == 4:
            unit = key_w + gap
            widths = [2 * unit - gap, 4 * unit - gap, 2 * unit - gap, 2 * unit - gap]
            x = (sw - (10 * unit - gap)) // 2
            for c, ch in enumerate(row):
                label = {"<": "DEL", ">": "OK", " ": "SPACE", "^": "ABC" if lower else "abc"}[ch]
                fill = (150, 60, 60) if ch == "<" else GREEN if ch == ">" else PANEL
                tc = WHITE if ch in "<>" else TEXT
                button(d, (x, y, widths[c], key_h), label, fill, tc, F1)
                x += widths[c] + gap
            continue
        n = len(row)
        x0 = (sw - (n * key_w + (n - 1) * gap)) // 2
        for c, ch in enumerate(row):
            label = ch.lower() if lower else ch
            button(d, (x0 + c * (key_w + gap), y, key_w, key_h), label, PANEL, TEXT, F2)
    return y0


def search(query="CH", found=("Chess", "Word Search"), count=2):
    """The launcher's search, typing (SearchScreen.cpp's layoutFor()): the
    field 4 under the top bar and 24 high with the count at its right-hand
    end, the matches as 24-high buttons 4 under it -- as many columns of at
    least 96 as fit -- and Ui::Keypad anchored to the bottom above
    FOOTER_NONE (6)."""
    im, d = blank(); topbar(d, "Search")
    d.rounded_rectangle([8, 34, W - 9, 57], 4, fill=SURFACE, outline=OUTLINE)
    d.text((16, 38), query, font=F2, fill=TEXT)
    n = str(count)
    d.text((W - 16 - d.textlength(n, font=F2), 38), n, font=F2, fill=MUTED)
    cols = (W - 16 + 4) // (96 + 4)
    chip_w = (W - 16 - (cols - 1) * 4) // cols
    for i, name in enumerate(found[:cols]):
        x = 8 + i * (chip_w + 4)
        d.rounded_rectangle([x, 62, x + chip_w - 1, 85], 4, fill=SURFACE, outline=OUTLINE)
        d.text((x + chip_w / 2 - d.textlength(name, font=F2) / 2, 66), name, font=F2, fill=TEXT)
    _keypad(d, reserve=6)
    return im


def profiles_rename():
    """Name entry, reached from Add Player or from Edit -> Rename.

    Geometry follows ProfileApp: the centred title at y=8, the field at
    ((W - fieldW) / 2, 28, fieldW, 30) with fieldW = min(240, W - 40), the
    QWERTY pad from Ui::Keypad (anchored to the bottom above FOOTER_BUTTON),
    and the Cancel button from renameCancelRect()."""
    im, d = blank()
    lab = "New player"
    d.text((W / 2 - d.textlength(lab, font=F2) / 2, 8), lab, font=F2, fill=TEXT)
    field_w = min(240, W - 40)
    fx = (W - field_w) // 2
    d.rounded_rectangle([fx, 28, fx + field_w, 58], 4, fill=SURFACE, outline=OUTLINE)
    draft = "Ada"
    d.text((W / 2 - d.textlength(draft, font=F4) / 2, 34), draft, font=F4, fill=TEXT)
    # Cancel centred at the bottom of the screen (y=H-30), keyboard shifted up.
    btn_w = 52
    bx = (W - btn_w) // 2
    button(d, (bx, H - 30, btn_w, 22), "Cancel", f=F1)
    _keypad(d, lower=True)
    return im


NEARBY_NAMES = ("Fox", "Owl", "Bear", "Panda", "Tiger", "Otter", "Robin", "Whale", "Zebra",
                "Kitchen", "Bedroom", "School")   # engine/PeerNames.h


def nearby_pick(w=W, h=H, taken=("Owl",)):
    """The first page a nearby console is named on: the ready-made names
    (NearbyApp::renderPick(), over src/ui/NamePad.h). One that another console
    has is an outline and no button."""
    im, d = blank(w, h)
    lab = "Name for A4F2"
    d.text((w / 2 - d.textlength(lab, font=F2) / 2, 6), lab, font=F2, fill=MUTED)
    foot = h - 36
    cw, ch = (w - 28) // 3, min(40, (foot - 8 - 32 - 18) // 4)
    for i, name in enumerate(NEARBY_NAMES):
        r = (8 + i % 3 * (cw + 6), 32 + i // 3 * (ch + 6), cw, ch)
        if name not in taken:
            button(d, r, name)
            continue
        d.rounded_rectangle([r[0], r[1], r[0] + cw - 1, r[1] + ch - 1], 6, outline=OUTLINE)
        d.text((r[0] + cw / 2 - d.textlength(name, font=F2) / 2, r[1] + ch / 2 - 9), name, font=F2, fill=MUTED)
    button(d, (8, foot, w - 102, 28), "Type a name", ACCENT, on_fill(ACCENT))
    button(d, (w - 88, foot, 80, 28), "Cancel")
    return im


def nearby_pick_tall():
    return nearby_pick(PW, PH)


def nearby_name(w=W, h=H, draft="Ravi", digits=False):
    """The second page: the keyboard laid out for a d-pad
    (NearbyApp::renderType()). Geometry is src/ui/NamePad.h's keyBox(). The
    label never reaches the radio."""
    im, d = blank(w, h)
    lab = "Name for A4F2"
    d.text((w / 2 - d.textlength(lab, font=F2) / 2, 6), lab, font=F2, fill=MUTED)
    field_w = min(240, w - 40)
    fx = (w - field_w) // 2
    d.rounded_rectangle([fx, 28, fx + field_w - 1, 57], 4, fill=SURFACE, outline=OUTLINE)
    d.text((w / 2 - d.textlength(draft, font=F4) / 2, 34), draft, font=F4, fill=TEXT)
    gap = 2 if h > w else 4
    down = gap + 2 if h > w else gap
    unit = (w - 16 + gap) // 10
    kh = min(44, (h - 6 - 66 - 3 * down) // 4)
    x0 = (w - (10 * unit - gap)) // 2
    rows = (list("1234567890" if digits else "qwertyuiop"), list("asdfghjkl") + ["DEL"],
            ["ABC"] + list("zxcvbnm") + ["OK"], ["qwe" if digits else "123", "SPACE", "Cancel"])
    for r, row in enumerate(rows):
        halves = [2] * 10 if r < 2 else [3] + [2] * 7 + [3] if r == 2 else [4, 11, 5]
        y, at = h - 6 - (4 - r) * kh - (3 - r) * down, 0
        for label, wide in zip(row, halves):
            x, right = x0 + at * unit // 2, x0 + (at + wide) * unit // 2 - gap
            at += wide
            fill = key_fill(ERROR) if label == "DEL" else key_fill(SUCCESS) if label == "OK" else PANEL
            f = F1 if label in ("DEL", "ABC") else F2
            button(d, (x, y, right - x, kh), "", fill)
            d.text((x + (right - x) / 2, y + kh / 2), label, font=f, fill=ink_for(fill), anchor="mm")
    return im


def nearby_name_tall():
    return nearby_name(PW, PH)


# ------------------------------------------------- keyboard attached
# Mirrors ui/TypingPanel: on the Attaky Core with its clip-on keyboard found at
# boot, a text field leaves the on-screen keypad off. The field grows into the
# space and a hint says where to type; the bottom row is the keyboard button
# (which brings the keypad back), Cancel where it was, and OK. Keep in step
# with TypingPanel.cpp.
def _typing_toggle(d, r):
    button(d, r, "")
    x, y, w, h = r
    gx, gy = x + (w - 24) // 2, y + (h - 12) // 2
    d.rounded_rectangle([gx, gy, gx + 23, gy + 11], 2, outline=TEXT)
    for row in range(2):
        for col in range(5):
            kx, ky = gx + 3 + col * 4, gy + 2 + row * 3
            d.rectangle([kx, ky, kx + 1, ky + 1], fill=TEXT)
    d.rectangle([gx + 7, gy + 8, gx + 16, gy + 9], fill=TEXT)


def _typing_row(d, sw=None, sh=None):
    sw = W if sw is None else sw
    sh = H if sh is None else sh
    _typing_toggle(d, (8, sh - 30, 52, 22))
    button(d, (sw - 8 - 60, sh - 30, 60, 22), "OK", key_fill(SUCCESS), ink_for(key_fill(SUCCESS)), F2)


def _typing_hint(d, y, sw=None):
    sw = W if sw is None else sw
    lab = "Type on the keyboard"
    d.text((sw / 2 - d.textlength(lab, font=F2) / 2, y), lab, font=F2, fill=MUTED)


def _typing_field(sw, sh, top):
    """TypingPanel's fieldRect(): 44px tall, centred with its hint above the
    bottom row."""
    bottom = sh - 30 - 8
    block = 44 + 10 + 16
    y = max(top, top + (bottom - top - block) // 2)
    w = min(280, sw - 24)
    return ((sw - w) // 2, y, w, 44)


def profiles_rename_typing():
    """Name entry with the keyboard attached: no keypad, a larger field."""
    im, d = blank()
    lab = "New player"
    d.text((W / 2 - d.textlength(lab, font=F2) / 2, 8), lab, font=F2, fill=TEXT)
    fx, fy, fw, fh = _typing_field(W, H, 28)
    d.rounded_rectangle([fx, fy, fx + fw, fy + fh], 4, fill=SURFACE, outline=OUTLINE)
    draft = "Ada"
    d.text((W / 2 - d.textlength(draft, font=F4) / 2, fy + fh / 2 - 13), draft, font=F4, fill=TEXT)
    _typing_hint(d, fy + fh + 10)
    button(d, ((W - 52) // 2, H - 30, 52, 22), "Cancel", f=F1)
    _typing_row(d)
    return im


def profiles_pin_typing():
    """The admin PIN with the keyboard attached: larger dots, no pad."""
    im, d = blank()
    button(d, (6, 6, 52, 22), "Back", f=F1)
    lab = "Enter Admin PIN"
    d.text((W / 2 - d.textlength(lab, font=F2) / 2, 6), lab, font=F2, fill=TEXT)
    cy, r, pitch = H // 2 - 12, 12, 40
    x0 = W // 2 - (pitch * 3) // 2
    for i in range(4):
        cx = x0 + i * pitch
        d.ellipse([cx - r, cy - r, cx + r, cy + r],
                  fill=SUCCESS if i < 3 else PANEL, outline=OUTLINE)
    _typing_hint(d, cy + r + 14)
    _typing_row(d)
    return im


# Geometry below comes from DiceGame's and CoinFlipGame's own Rect helpers:
# the count buttons at (86 + i*52, 46, 44, 26), the action button at
# (85, 198, 150, 34), dice at 68px on a 14px gap, coin at r=34 centred on
# (160, 116). Change either game and change these to match.
DIE_PIPS = {
    1: (4,),
    2: (0, 8),
    3: (0, 4, 8),
    4: (0, 2, 6, 8),
    5: (0, 2, 4, 6, 8),
    6: (0, 2, 3, 5, 6, 8),
}


def dice(faces=(5, 3, 6)):
    im, d = blank(); topbar(d, "Dice")
    d.text((W / 2 - d.textlength("How many dice?", font=F1) / 2, 34),
           "How many dice?", font=F1, fill=MUTED)
    for i, label in enumerate("123"):
        on = label == "3"
        button(d, (86 + i * 52, 46, 44, 26), label,
               ACCENT if on else PANEL, on_fill(ACCENT) if on else TEXT)

    span = 3 * 68 + 2 * 14
    x0 = (W - span) // 2
    for i, face in enumerate(faces):
        x = x0 + i * 82
        d.rounded_rectangle([x, 88, x + 67, 155], 10, fill=WHITE, outline=OUTLINE)
        step = 68 // 4
        for cell in DIE_PIPS[face]:
            cx = x + step + (cell % 3) * step
            cy = 88 + step + (cell // 3) * step
            d.ellipse([cx - 6, cy - 6, cx + 6, cy + 6], fill=(0, 0, 0))

    total = "Total %d" % sum(faces)
    d.text((W / 2 - d.textlength(total, font=F4) / 2, 178 - 9), total, font=F4, fill=TEXT)
    button(d, (85, 198, 150, 34), "Roll", GREEN, WHITE, F4)
    return im


COIN_FACE, COIN_EDGE = (226, 182, 72), (150, 116, 34)


def coinflip(results="HTHTH", face="H", squash=1.0, verdict="Heads wins 3-2"):
    im, d = blank(); topbar(d, "Coin Flip")
    d.text((W / 2 - d.textlength("Best of how many?", font=F1) / 2, 34),
           "Best of how many?", font=F1, fill=MUTED)
    for i, label in enumerate("135"):
        on = label == "5"
        button(d, (86 + i * 52, 46, 44, 26), label,
               ACCENT if on else PANEL, on_fill(ACCENT) if on else TEXT)

    # The settled coin: full width, so it carries a readable face.
    hw = max(2, round(34 * squash))           # gen_gameplay spins it edge-on
    d.ellipse([160 - hw, 82, 160 + hw, 150], fill=COIN_FACE, outline=COIN_EDGE)
    if face and squash > .6:
        d.text((160 - d.textlength(face, font=F4) / 2, 116 - 9), face, font=F4, fill=COIN_EDGE)

    results = "HTHTH"
    px0 = (W - (len(results) - 1) * 28) // 2
    for i, side in enumerate(results):
        px = px0 + i * 28
        d.ellipse([px - 10, 156, px + 10, 176], fill=COIN_FACE, outline=COIN_EDGE)
        d.text((px - d.textlength(side, font=F1) / 2, 166 - 5), side, font=F1, fill=COIN_EDGE)

    d.text((W / 2 - d.textlength(verdict, font=F2) / 2, 187 - 7), verdict, font=F2, fill=TEXT)
    button(d, (85, 198, 150, 34), "Flip", GREEN, WHITE, F4)
    return im


# ---- Elements: the periodic table ---------------------------------------
# Geometry and data mirrored from src/games/ElementsGame.cpp and the same
# table the firmware compiles, so the mock-up cannot drift from the device.
from gen_elements import ELEMENTS as ELEM_ROWS, TIER1, category as elem_category, position as elem_position  # noqa: E402

E_X0, E_COL, E_CW = 7, 17, 16
E_Y0, E_ROW, E_CH, E_GAP = 84, 15, 14, 6
E_INK = (20, 26, 36)
E_CAT_COLORS = [
    (255, 122, 92), (255, 190, 84), (166, 182, 204), (126, 206, 194),
    (192, 164, 244), (126, 220, 146), (248, 226, 112), (134, 184, 255),
    (242, 154, 202), (214, 136, 154),
]


def _e_row_y(row):
    y = E_Y0 + (row - 1) * E_ROW
    return y if row <= 7 else y + E_GAP


def _e_cell(col, row):
    return E_X0 + (col - 1) * E_COL, _e_row_y(row)


def _e_tabs(d, active):
    for i, lab in enumerate(["Explore", "Quiz", "Level"]):
        third = W // 3
        x = i * third
        wid = (W - 2 * third) if i == 2 else third
        on = (i == active)
        top, h = (30, 22) if on else (34, 18)
        fill = SURFACE if on else PANEL
        d.rounded_rectangle([x, top, x + wid - 1, top + h], 4, fill=fill, outline=OUTLINE)
        d.text((x + wid / 2 - d.textlength(lab, font=F2) / 2, top + h / 2 - 6), lab,
               font=F2, fill=TEXT if on else MUTED)
    d.line([(0, 52), (319, 52)], fill=OUTLINE)


def _e_strip(d, text, ink=None):
    ink = TEXT if ink is None else ink
    d.rounded_rectangle([6, 56, W - 7, 82], 5, fill=SURFACE, outline=OUTLINE)
    font = F2 if d.textlength(text, font=F2) <= W - 24 else F1
    d.text((W / 2 - d.textlength(text, font=font) / 2, 69 - (7 if font is F2 else 5)),
           text, font=font, fill=ink)


def _e_mix(a, b, pct):
    """Ui::mix(): `pct` of the way from a to b."""
    return tuple(int(x + (y - x) * pct / 100) for x, y in zip(a[:3], b[:3]))


# The groups, from src/games/ElementGroups.h: index 0 is none, 1..10 the
# families (category + 1), 11..13 Gases, Liquids, Solids.
from gen_elements import GASES as ELEM_GASES, LIQUIDS as ELEM_LIQUIDS, shells as elem_shells, MASS as ELEM_MASS  # noqa: E402
E_GROUP_LABELS = ["Every group", "Alkali metals", "Alkaline earths", "Transition metals",
                  "Other metals", "Metalloids", "Nonmetals", "Halogens", "Noble gases",
                  "Rare earths", "Radioactive metals", "Gases", "Liquids", "Solids"]
E_GROUP_WORDS = {
    0: "Each color is a family. Tap here to light one up.",
    6: "Not metals. Air and every living thing.",
    11: "Like air: they float about and fill a room.",
}
E_PICK_ORDER = [11, 12, 13, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 0]


def _e_in_group(group, z, sym):
    if group == 0:
        return True
    if group <= 10:
        return elem_category(z, sym) == group - 1
    state = 11 if sym in ELEM_GASES else 12 if sym in ELEM_LIQUIDS else 13
    return state == group


def _e_mark(d, sym, x, y, w, h, ink):
    """A gas's folded corner or a liquid's pool (ElementMarks::covers)."""
    for j in range(h):
        for i in range(w):
            wave = (i + 0.5) * 3 / w % 1
            crest = 2 * wave if wave < 0.5 else 2 - 2 * wave
            if (sym in ELEM_GASES and i - j >= w - 5) or \
                    (sym in ELEM_LIQUIDS and h - j <= int(0.9 + 1.4 * crest + 0.5)):
                d.point((x + i, y + j), fill=ink)


def _e_mark_key(d):
    """The line under Explore's chart (ElementsGame::drawMarkKey)."""
    words = ("Gases", "Liquids")
    first = d.textlength(words[0], font=F1)
    x = int(W - (2 * 17 + 18 + first + d.textlength(words[1], font=F1))) // 2
    for sym, word in zip(("O", "Hg"), words):
        d.rectangle([x, 228, x + 12, 238], fill=_e_mix(BG, MUTED, 35))
        _e_mark(d, sym, x, 228, 13, 11, TEXT)
        d.text((x + 17, 228), word, font=F1, fill=MUTED)
        x += int(17 + first + 18)


def _e_lines(d):
    """The line round each family, in the gaps (ElementsGame::drawGutter)."""
    at = {elem_position(i + 1): elem_category(i + 1, row[0]) for i, row in enumerate(ELEM_ROWS)}
    for (col, row), own in at.items():
        near = lambda dx, dy: at.get((col + dx, row + dy)) if (row + dy > 7) == (row > 7) else None
        x, y = _e_cell(col, row)
        l, t, r, b = x - 1, y - 1, x + E_CW, y + E_CH
        for dx, dy, line in ((0, -1, (l, t, r, t)), (0, 1, (l, b, r, b)), (-1, 0, (l, t, l, b)), (1, 0, (r, t, r, b))):
            if near(dx, dy) != own:
                d.line(line, fill=TEXT)


def _e_table(d, selected=None, pending=None, correct=None, wrong=None, group=None, marks=False):
    """The 118-cell chart. With no group lit, anything above the Easy level is
    drawn dimmed, which is what the device does at the default Auto level on a
    fresh profile; with one, everything outside it is. `marks` is Explore's: the line round
    each family, and the gases' and the liquids' marks."""
    if marks:
        _e_lines(d)
    for i, (sym, name, _fact) in enumerate(ELEM_ROWS):
        z = i + 1
        col, row = elem_position(z)
        x, y = _e_cell(col, row)
        base = E_CAT_COLORS[elem_category(z, sym)]
        fill, ink = base, on_fill(base)
        dim = (not _e_in_group(group, z, sym)) if group else sym not in TIER1
        if dim:
            fill, ink = _e_mix(base, BG, 72), MUTED
        if sym == correct:
            fill, ink = SUCCESS, on_fill(SUCCESS)
        elif sym == wrong:
            fill, ink = ERROR, on_fill(ERROR)
        d.rectangle([x, y, x + E_CW - 1, y + E_CH - 1], fill=fill)
        if marks and sym != selected:
            _e_mark(d, sym, x, y, E_CW, E_CH, ink)
        if sym in (selected, pending):
            edge = WARN if sym == pending else TEXT
            d.rectangle([x - 1, y - 1, x + E_CW, y + E_CH], outline=edge, width=3)
        d.text((x + E_CW / 2 - d.textlength(sym, font=F1) / 2, y + E_CH / 2 - 5),
               sym, font=F1, fill=ink)
    if marks:
        _e_mark_key(d)
    for row in (6, 7):
        x, y = _e_cell(3, row)
        d.text((x + E_CW / 2 - 2, y + 2), "*", font=F1, fill=MUTED)


def _e_gap(d, group):
    """The panel in the chart's gap (ElementsGame::gapRect / drawGapPanel)."""
    ax, ay = _e_cell(3, 1)
    bx, by = _e_cell(12, 3)
    x, y = ax + 2, ay
    w, h = bx + E_CW - ax - 4, by + E_CH - ay - 2
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 4, fill=SURFACE, outline=OUTLINE)
    tx = x + 5
    title = "Groups" if group == 0 else E_GROUP_LABELS[group]
    if group:
        sw = E_CAT_COLORS[group - 1] if group <= 10 else ACCENT
        d.ellipse([tx, y + 6, tx + 8, y + 14], fill=sw)
        tx += 12
    font = F2 if d.textlength(title, font=F2) <= x + w - 4 - tx else F1
    d.text((tx, y + (3 if font is F2 else 6)), title, font=font, fill=TEXT)
    words = E_GROUP_WORDS[group].split()
    lines, cur = [], ""
    for word in words:
        trial = (cur + " " + word).strip()
        if d.textlength(trial, font=F1) <= w - 10:
            cur = trial
        else:
            lines.append(cur)
            cur = word
    lines.append(cur)
    for i, line in enumerate(lines[:2]):
        d.text((x + 5, y + 21 + i * 10), line, font=F1, fill=MUTED)


def elements():
    """Elements, Explore tab: the whole chart with Oxygen picked out, and the
    corner panel saying what Oxygen's colour means."""
    im, d = blank(); topbar(d, "Elements")
    _e_tabs(d, 0)
    _e_strip(d, "O  Oxygen  8  -  tap here")
    _e_table(d, selected="O", marks=True)
    _e_gap(d, 6)
    return im


def elements_groups():
    """Elements: the gases lit up, everything else dimmed."""
    im, d = blank(); topbar(d, "Elements")
    _e_tabs(d, 0)
    _e_strip(d, "Tap any square to explore", MUTED)
    _e_table(d, group=11, marks=True)
    _e_gap(d, 11)
    return im


def elements_picker():
    """Elements: the groups, as buttons in their own colours (pickRect)."""
    im, d = blank(); topbar(d, "Elements")
    cols, slots = 3, len(E_PICK_ORDER) + 1
    rows = (slots + cols - 1) // cols
    pitch = (H - 36 - 2) // rows
    col_w = (W - 12 - (cols - 1) * 4) // cols
    for slot in range(slots):
        c, r = slot % cols, slot // cols
        x, y, bw, bh = 6 + c * (col_w + 4), 36 + r * pitch, col_w, pitch - 4
        back = slot >= len(E_PICK_ORDER)
        g = 0 if back else E_PICK_ORDER[slot]
        label = "Back" if back else E_GROUP_LABELS[g]
        family = not back and 1 <= g <= 10
        fill = E_CAT_COLORS[g - 1] if family else PANEL
        ink = on_fill(fill) if family else TEXT
        current = (not back) and g == 11
        d.rounded_rectangle([x, y, x + bw - 1, y + bh - 1], 6, fill=fill,
                            outline=TEXT if current else OUTLINE, width=3 if current else 1)
        if d.textlength(label, font=F2) <= bw - 10:
            d.text((x + bw / 2 - d.textlength(label, font=F2) / 2, y + bh / 2 - 7), label,
                   font=F2, fill=ink)
        else:
            parts = label.split(" ")
            for i, part in enumerate(parts[:2]):
                d.text((x + bw / 2 - d.textlength(part, font=F1) / 2, y + bh / 2 - 10 + i * 10),
                       part, font=F1, fill=ink)
    return im


def _e_turn(shell, k, n, ms):
    """ElementAtom::electronTurn(), as a fraction of a turn."""
    period = 4000 + 1200 * shell
    t = ((ms % period) << 16) // period
    if shell & 1:
        t = (65536 - t) & 0xFFFF
    return ((t + (k << 16) // n + shell * 9362) & 0xFFFF) / 65536.0


def elements_card(ms=1000):
    """Elements: silver opened up -- what it is, and its atom: 47 protons and
    61 neutrons in the nucleus, 47 electrons on five shells (2, 8, 18, 18, 1),
    going round. `ms` is the moment the electrons are drawn at."""
    import math
    im, d = blank(); topbar(d, "Elements")
    z, sym = 47, "Ag"
    name, fact = ELEM_ROWS[z - 1][1], ELEM_ROWS[z - 1][2]
    fill = E_CAT_COLORS[elem_category(z, sym)]
    ink = on_fill(fill)
    d.rounded_rectangle([8, 36, 59, 87], 6, fill=fill)
    d.text((34 - d.textlength(sym, font=F4) / 2, 66 - 10), sym, font=F4, fill=ink)
    d.text((12, 39), str(z), font=F1, fill=ink)
    d.text((66, 38), name, font=F4, fill=TEXT)
    d.text((66, 66), "Transition metal", font=F1, fill=MUTED)
    d.text((66, 82), "It is a solid.", font=F1, fill=MUTED)
    shells = elem_shells(z)
    neutrons = ELEM_MASS[z - 1] - z
    for i, (text, dot) in enumerate([("%d protons" % z, WARN), ("%d neutrons" % neutrons, WARN),
                                     ("%d electrons" % z, ACCENT)]):
        y = 96 + i * 17
        d.ellipse([8, y + 4, 14, y + 10], fill=dot)
        d.text((18, y), text, font=F2, fill=TEXT)
    d.text((8, 148), "Shells: " + ", ".join(str(n) for n in shells), font=F1, fill=MUTED)
    words, lines, cur = fact.split(), [], ""
    for word in words:
        trial = (cur + " " + word).strip()
        if d.textlength(trial, font=F2) <= 176:
            cur = trial
        else:
            lines.append(cur)
            cur = word
    lines.append(cur)
    for i, line in enumerate(lines[:2]):
        d.text((8, 160 + i * 17), line, font=F2, fill=TEXT)

    cx, cy, nucleus, inner, outer = 252, 116, 15, 22, 62
    count = len(shells)
    radii = [inner + (outer - inner) * s // (count - 1) for s in range(count)]
    for r in radii:
        d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=MUTED)
    d.ellipse([cx - nucleus, cy - nucleus, cx + nucleus, cy + nucleus], fill=WARN)
    core = on_fill(WARN)
    for text, yy in (("%dp" % z, cy - 5), ("%dn" % neutrons, cy + 5)):
        d.text((cx - d.textlength(text, font=F1) / 2, yy - 5), text, font=F1, fill=core)
    for s, n in enumerate(shells):
        for k in range(n):
            a = _e_turn(s, k, n, ms) * 2 * math.pi
            ex, ey = cx + round(radii[s] * math.cos(a)), cy + round(radii[s] * math.sin(a))
            d.ellipse([ex - 2, ey - 2, ex + 2, ey + 2], fill=ACCENT)

    half = (W - 30) // 2
    d.rounded_rectangle([10, 198, 10 + half, 232], 6, fill=GREEN, outline=OUTLINE)
    d.text((10 + half / 2 - d.textlength("Quiz me", font=F2) / 2, 208), "Quiz me",
           font=F2, fill=WHITE)
    d.rounded_rectangle([W - 10 - half, 198, W - 10, 232], 6, fill=PANEL, outline=OUTLINE)
    d.text((W - 10 - half / 2 - d.textlength("Back", font=F2) / 2, 208), "Back",
           font=F2, fill=TEXT)
    return im


def elements_quiz():
    """Elements, Quiz tab: the one question shape answered on the chart."""
    im, d = blank(); topbar(d, "Elements")
    _e_tabs(d, 1)
    _e_strip(d, "Find Calcium in the table")
    _e_table(d, pending="Ca")
    hint = "tap it again to answer"
    d.text((W / 2 - d.textlength(hint, font=F1) / 2, 228), hint, font=F1, fill=WARN)
    return im


# ------------------------------------------------- portrait system screens
#
# CLAUDE.md requires every system app to work in BOTH orientations, and until
# now this generator rendered exactly one portrait screen -- launcher-tall --
# out of 73. Six of the seven system apps had no portrait mock-up at all, so
# "check the mock-ups in portrait" was not a thing anyone could do, and a
# portrait fault could only be found by flashing a board and looking at it.
#
# Each function below restates its screen's OWN layout arithmetic at 240x320,
# from the same constants the firmware uses, rather than re-imagining the
# screen at a new size. That is the whole value: where the firmware's numbers
# do not survive a 240px-wide panel, the mock-up shows it going wrong instead
# of quietly drawing something that looks fine.
#
# Two different layout strategies are being mirrored, and the difference is
# the point:
#
#   - Settings, About, Scores, System Info and Profiles read tft.width() /
#     tft.height() at render time and lay out against them. PW/PH below are
#     simply fed into their formulas.
#   - Wi-Fi does not. It maps a fixed 320x240 design onto the panel with
#     baseX()/baseY(), scaling each axis independently while text and badges
#     stay their authored pixel size -- so pw()/ph() here reproduce that
#     transform exactly, stretch and all.

PW, PH = 240, 320


def blank_tall():
    return blank(PW, PH)


# ---------------------------------------------------------------- Pencil Math
#
# Mirrors src/games/PencilMathLayout.h and PencilMathDraw.cpp: the same layout
# numbers, the same squares measured the same way (measureSheet()), and each
# box drawn as drawCell() draws it. A sheet here is written out by hand rather
# than built by PencilMathCourse.h -- this file cannot include a C header -- so
# the three sums below were checked against the host build's screenshots.

def _pencil_math_layout(tall):
    if tall:
        return dict(chip=(8, 32, 120, 24), hint=(PW - 74, 32, 66, 24), stars=PW - 80,
                    sheet=(8, 69, PW - 16, 139), strip=(8, 210, PW - 16, 36),
                    keys=(8, 250, 41, 31, 4), w=PW, h=PH)
    return dict(chip=(8, 32, 120, 24), hint=(W - 74, 32, 66, 24), stars=W - 82,
                sheet=(8, 60, 180, 138), strip=(8, 200, W - 16, H - 202),
                keys=(194, 60, 36, 31, 4), w=W, h=H)


def _pencil_math_key(l, digit, tall):
    kx, ky, kw, kh, gap = l["keys"]
    if tall:
        i = (digit + 9) % 10
        return (kx + (i % 5) * (kw + gap), ky + (i // 5) * (kh + gap), kw, kh)
    if digit == 0:
        return (kx, ky + 3 * (kh + gap), 3 * kw + 2 * gap, kh)
    return (kx + ((digit - 1) % 3) * (kw + gap), ky + (2 - (digit - 1) // 3) * (kh + gap), kw, kh)


def _pencil_math_star(d, cx, cy, colour):
    out = [(0, -7), (7, -2), (4, 6), (-4, 6), (-7, -2)]
    inn = [(2, -2), (3, 1), (0, 3), (-3, 1), (-2, -2)]
    pts = []
    for i in range(5):
        pts += [(cx + out[i][0], cy + out[i][1]), (cx + inn[i][0], cy + inn[i][1])]
    d.polygon(pts, fill=colour)


def _pencil_math_sign(d, ch, cx, cy, half, ink):
    if ch in "+-":
        d.rectangle([cx - half, cy - 1, cx + half, cy], fill=ink)
    if ch == "+":
        d.rectangle([cx - 1, cy - half, cx, cy + half], fill=ink)
    if ch == "x":
        for t in (0, 1):
            d.line([(cx - half + t, cy - half), (cx + half + t, cy + half)], fill=ink)
            d.line([(cx + half + t, cy - half), (cx - half + t, cy + half)], fill=ink)
    if ch == "/":
        d.rectangle([cx - half, cy - 1, cx + half, cy], fill=ink)
        d.ellipse([cx - 2, cy - half - 1, cx + 2, cy - half + 3], fill=ink)
        d.ellipse([cx - 2, cy + half - 3, cx + 2, cy + half + 1], fill=ink)


def _pencil_math_screen(sheet, label, stars, hint_label, strip, strip_col, tall=False):
    """One Pencil Math screen.

    `sheet`: rows (list of small flags), cols, fixed {(r, c): glyph}, rules
    {row: (from, to)}, written {(r, c): (digit, colour)}, corner {(r, c):
    (digit, colour)}, struck, tens (sets of (r, c)), active (r, c) or None,
    lit (set of (r, c)), bracket (r, c) or None.
    """
    l = _pencil_math_layout(tall)
    im, d = blank_tall() if tall else blank()
    w = l["w"]
    topbar(d, "Pencil", w=w)
    button(d, l["chip"], label, fill=BLUE, tc=on_fill(BLUE))
    button(d, l["hint"], hint_label, fill=ACCENT, tc=on_fill(ACCENT))
    count = str(stars)
    cy = l["chip"][1] + l["chip"][3] // 2
    tw = d.textlength(count, font=F2)
    d.text((l["stars"] - tw, cy - 7), count, font=F2, fill=TEXT)
    _pencil_math_star(d, l["stars"] - tw - 10, cy, WARN)
    chip = l["chip"]
    if tall:
        level_dots(d, chip[0] + 2, chip[1] + chip[3] + 8, 2)
    else:
        level_dots(d, chip[0] + chip[2] + 7, cy, 2)
    for digit in range(10):
        button(d, _pencil_math_key(l, digit, tall), str(digit), fill=ACCENT, tc=on_fill(ACCENT), f=F4)

    # measureSheet()
    rows, cols = sheet["rows"], sheet["cols"]
    sx, sy, sw, sh = l["sheet"]
    big = sum(1 for s in rows if not s)
    small = len(rows) - big
    b = min((sw - 1) // cols, (sh - 1) * 100 // (big * 100 + small * 55), 32)
    s = max(12, b * 55 // 100)
    while b > 12 and big * b + small * s > sh - 1:
        b -= 1
    total = big * b + small * s
    across = (sw - 1) // b
    px = sx + (sw - 1 - across * b) // 2
    ox = px + (across - cols) // 2 * b
    above = (sh - 1 - total) // 2 // b
    below = (sh - 1 - total - above * b) // b
    py = sy + (sh - 1 - total - (above + below) * b) // 2
    paper_h = total + (above + below) * b
    oy = py + above * b
    row_y = [oy]
    for small_row in rows:
        row_y.append(row_y[-1] + (s if small_row else b))

    d.rectangle([px, py, px + across * b, py + paper_h], fill=PANEL)
    for x in range(px, px + across * b + 1, b):
        d.line([(x, py), (x, py + paper_h)], fill=OUTLINE)
    y = py
    while y < oy:
        d.line([(px, y), (px + across * b, y)], fill=OUTLINE)
        y += b
    for y in row_y:
        d.line([(px, y), (px + across * b, y)], fill=OUTLINE)
    y = row_y[-1] + b
    while y <= py + paper_h:
        d.line([(px, y), (px + across * b, y)], fill=OUTLINE)
        y += b

    big_font = F4 if b >= 22 else F2
    for r in range(len(rows)):
        for c in range(cols):
            x0, y0, h0 = ox + c * b, row_y[r], row_y[r + 1] - row_y[r]
            rule = sheet["rules"].get(r)
            if rule and rule[0] <= c <= rule[1]:
                d.rectangle([x0, y0, x0 + b, y0 + 2], fill=TEXT)
            f = (F2 if h0 >= 16 else F1) if rows[r] else big_font
            mark = (r, c) in sheet["corner"] or (r, c) in sheet["tens"]
            dx = b // 7 if mark else 0
            mx, my = x0 + b // 2 + 1, y0 + h0 // 2 + 1

            def put(text, colour, font_, x_):
                d.text((x_ - d.textlength(text, font=font_) / 2, my - font_.size / 2 - 1), text,
                       font=font_, fill=colour)

            g = sheet["fixed"].get((r, c))
            struck = (r, c) in sheet["struck"]
            if g and g.isdigit():
                put(g, MUTED if struck else TEXT, f, mx + dx)
            elif g == "o":   # a 0 written in front of a shorter number
                put(str(0), MUTED, f, mx + dx)
            elif g == "r":
                put(g, TEXT, F2, mx)
            elif g:
                _pencil_math_sign(d, g, mx, my, b // 4, TEXT)
            if sheet.get("bracket") == (r, c):
                d.rectangle([x0, y0, x0 + 2, y0 + h0], fill=TEXT)
            if struck:
                for t in (0, 1):
                    d.line([(x0 + 5 + t, y0 + h0 - 5), (x0 + b - 5 + t, y0 + 5)], fill=ERROR)
            if (r, c) in sheet["written"]:
                digit, colour = sheet["written"][(r, c)]
                put(str(digit), colour, f, mx)
            mf = F2 if b >= 24 and not rows[r] else F1
            if (r, c) in sheet["corner"]:
                digit, colour = sheet["corner"][(r, c)]
                d.text((x0 + 3, y0 + 2), str(digit), font=mf, fill=colour)
            elif (r, c) in sheet["tens"]:
                d.text((x0 + 3, y0 + 2), "1", font=mf, fill=SUCCESS)
            ring = ACCENT if sheet.get("active") == (r, c) else (
                WARN if (r, c) in sheet.get("lit", ()) else None)
            if ring:
                d.rectangle([x0 + 2, y0 + 2, x0 + b - 2, y0 + h0 - 2], outline=ring)
                d.rectangle([x0 + 3, y0 + 3, x0 + b - 3, y0 + h0 - 3], outline=ring)

    x, y, sw_, sh_ = l["strip"]
    lines = _quiz_wrap(d, strip, sw_, F2)
    f = F2
    if len(lines) > 2:
        lines, f = _quiz_wrap(d, strip, sw_, F1), F1
    lh = 16 if f is F2 else 11
    ty = y + (sh_ - len(lines) * lh) // 2
    for i, line in enumerate(lines[:3]):
        d.text((x + sw_ / 2 - d.textlength(line, font=f) / 2, ty + i * lh), line, font=f,
               fill=strip_col)
    return im


# 405 - 366, borrowing across the 0: the hundreds lend to the tens, the tens
# (now 10) lend on to the ones as 9, then 15 - 6, 9 - 6, and 3 - 3 is not
# asked because 39 has no hundreds. Steps in order, as PencilMathAddSub.h has
# them: (row, col, digit, kind).
_PENCIL_MATH_SUB = [(0, 1, 3, "mark"), (0, 2, 9, "mark"), (3, 3, 9, "answer"), (3, 2, 3, "answer")]
_PENCIL_MATH_SUB_WORDS = [
    "5 is less than 6 and the tens are 0. Borrow from the hundreds: the 4 becomes?",
    "The 0 took a ten and lends one on. What does it become?",
    "Ones: 15 - 6",
    "Tens: 9 - 6",
]
_PENCIL_MATH_SUB_LIT = [{(1, 1), (1, 3)}, {(1, 2)}, {(1, 3), (2, 3)}, {(0, 2), (2, 2)}]


def pencil_math_sub_sheet(done, active=True, lit=False):
    sheet = dict(rows=[True, False, False, False], cols=4,
                 fixed={(1, 1): "4", (1, 2): "0", (1, 3): "5", (2, 0): "-",
                        (2, 1): "3", (2, 2): "6", (2, 3): "6"},
                 rules={3: (0, 3)}, written={}, corner={}, struck=set(), tens=set(),
                 lit=set(), active=None, bracket=None)
    for i, (r, c, digit, kind) in enumerate(_PENCIL_MATH_SUB[:done]):
        sheet["written"][(r, c)] = (digit, SUCCESS if kind == "mark" else TEXT)
    if done >= 1:
        sheet["struck"].add((1, 1))
    if done >= 2:
        sheet["struck"].add((1, 2))
        sheet["tens"].add((1, 3))
    if active and done < len(_PENCIL_MATH_SUB):
        sheet["active"] = _PENCIL_MATH_SUB[done][:2]
        if lit:
            sheet["lit"] = _PENCIL_MATH_SUB_LIT[done]
    return sheet


def pencil_math(done=2, tall=False):
    """Pencil Math: a borrow across a 0, half worked, with Hint pressed.

    The 4 and the 0 are struck through and rewritten above as 3 and 9, the
    ones carry the small 1 they took, and the tens' box is up next with its
    sources lit -- the state the method is about."""
    if done >= len(_PENCIL_MATH_SUB):
        return _pencil_math_screen(pencil_math_sub_sheet(done), "Take away L6", 4, "Hint",
                               "Right! A star. 405 - 366 = 39. Tap for the next.", SUCCESS, tall)
    return _pencil_math_screen(pencil_math_sub_sheet(done, lit=True), "Take away L6", 3, "Hint",
                           _PENCIL_MATH_SUB_WORDS[done], TEXT, tall)


def pencil_math_tall():
    """Pencil Math, upright: the paper on top, the words, the pad along the
    bottom where a thumb is."""
    return pencil_math(2, tall=True)


def pencil_math_times():
    """Pencil Math: long multiplication finished, 24 x 36 = 864.

    The ones' line (24 x 6 = 144, carrying 2 over the tens and 1 over the 0
    written in front of 24), the 0 under the ones, the tens' line (24 x 3 =
    72, written as 720), and the two added."""
    sheet = dict(rows=[True, True, False, False, True, False, False, False], cols=4,
                 fixed={(2, 1): "o", (2, 2): "2", (2, 3): "4", (3, 0): "x", (3, 2): "3", (3, 3): "6",
                        (6, 0): "+"},
                 rules={4: (0, 3), 7: (0, 3)},
                 written={(1, 2): (2, SUCCESS), (1, 1): (1, SUCCESS), (0, 2): (1, SUCCESS),
                          (5, 1): (1, TEXT), (5, 2): (4, TEXT), (5, 3): (4, TEXT),
                          (6, 1): (7, TEXT), (6, 2): (2, TEXT), (6, 3): (0, TEXT),
                          (7, 1): (8, TEXT), (7, 2): (6, TEXT), (7, 3): (4, TEXT)},
                 corner={}, struck=set(), tens=set(), lit=set(), active=None, bracket=None)
    return _pencil_math_screen(sheet, "Times L6", 5, "Hint",
                           "Right! A star. 24 x 36 = 864. Tap for the next.", SUCCESS)


def pw(x):
    """WifiApp::baseX -- the design's 320 mapped onto the panel's width."""
    return int(x * PW / 320)


def ph(y):
    """WifiApp::baseY -- the design's 240 mapped onto the panel's height.
    Independent of pw() on purpose; that independence is the thing that pulls
    a fixed-size glyph away from the row it belongs to."""
    return int(y * PH / 240)


def prect(x, y, w, h):
    """WifiApp::baseRect."""
    return (pw(x), ph(y), pw(w), ph(h))


def wifi_tall():
    """Wi-Fi (Network & Time) in portrait -- WifiApp::renderIdle through
    baseX/baseY at 240x320.

    The Wi-Fi badge is placed off the MEASURED width of the SSID, which is the
    fix that goes with this commit. It used to be pinned at baseX(296), which
    left it adrift against the right-hand edge with the whole row empty
    between it and the network it describes -- visible in the landscape
    network-time.png too, and reported off the panel as a speaker icon
    hanging in air."""
    im, d = blank_tall()
    topbar(d, "Wi-Fi", w=PW)
    d.text((pw(14), ph(36)), "WI-FI", font=F1, fill=MUTED)
    d.line([(pw(52), ph(41)), (pw(306), ph(41))], fill=OUTLINE)
    ssid = "DextersLab"
    d.text((pw(14), ph(48)), ssid, font=F2, fill=TEXT)
    # Measured, clamped at the right so a long SSID cannot push it off-panel.
    badge_cx = min(int(pw(14) + d.textlength(ssid, font=F2) + 14), PW - 8 - 7)
    wifi_badge(d, badge_cx, ph(48) + 8, 3, BG)
    button(d, prect(14, 64, 140, 30), "Scan Wi-Fi", BLUE, WHITE)
    button(d, prect(166, 64, 140, 30), "Forget")
    d.text((pw(14), ph(102)), "TIME", font=F1, fill=MUTED)
    d.line([(pw(48), ph(109)), (pw(306), ph(109))], fill=OUTLINE)
    # The date drops off this row on a 240px panel: TFT_eSPI stops drawing at
    # the viewport edge, mid-word and unmarked. Shown here as the device shows
    # it rather than wrapped, because wrapping is not what the firmware does.
    stamp = "Tue Aug 11 2026  12:41A"
    d.text((pw(14), ph(114)), stamp, font=F2, fill=TEXT)
    sync_badge(d, int(pw(14) + d.textlength(stamp, font=F2) + 12), ph(122), True, BG)
    button(d, prect(14, 132, 140, 30), "Auto time: On", GREEN, WHITE)
    button(d, prect(166, 132, 140, 30), "US Central")
    button(d, prect(14, 172, 140, 30), "Sync now", GREEN, WHITE)
    button(d, prect(166, 172, 140, 30), "Back")
    hint = "Tap the zone to change it"
    d.text((PW / 2 - d.textlength(hint, font=F1) / 2, ph(210)), hint, font=F1, fill=MUTED)
    return im


WIFI_SYMBOL_ROWS = ["!@#$%^&*()", "-_=+[]{};:", "'\",.<>/?~\\"]


def _wifi_password_typing(tall):
    """WifiPassword.cpp with the clip-on keyboard typing (Attaky Core): the
    hint where the digit row was, the symbol page's three rows -- the keyboard
    has no symbol keys beyond , . # -- the keyboard button where CAPS was, and
    JOIN. Every rect is WifiApp::baseRect, so the same picture serves both
    orientations."""
    if tall:
        im, d = blank_tall(); sw, sh = PW, PH
        mx, my, mr = pw, ph, prect
    else:
        im, d = blank(); sw, sh = W, H
        mx, my, mr = (lambda x: x), (lambda y: y), (lambda x, y, w, h: (x, y, w, h))
    topbar(d, "Wi-Fi", w=sw)
    d.text((mx(8), my(36)), "< back   DextersLab", font=F2, fill=TEXT)
    fx, fy, fw, fh = mr(8, 54, 304, 34)
    d.rounded_rectangle([fx, fy, fx + fw, fy + fh], 4, fill=SURFACE, outline=OUTLINE)
    d.text((fx + 8, fy + fh / 2 - 8), "********", font=F2, fill=TEXT)
    sx, sy_, sw_, shh = mr(234, 59, 74, 24)
    button(d, (sx, sy_, sw_, shh), "")
    d.rounded_rectangle([sx + 6, sy_ + (shh - 14) // 2, sx + 20, sy_ + (shh - 14) // 2 + 14],
                        3, fill=SURFACE, outline=OUTLINE)
    d.text((sx + 26, sy_ + shh / 2 - 8), "Show", font=F2, fill=TEXT)
    _typing_hint(d, my(100), sw)
    for r, row in enumerate(WIFI_SYMBOL_ROWS, start=1):
        for c, ch in enumerate(row):
            button(d, mr(2 + c * 32, 96 + r * 28, 28, 24), ch, SURFACE, TEXT, F2)
    _typing_toggle(d, mr(2, 208, 52, 24))
    button(d, mr(246, 208, 72, 24), "JOIN", ACCENT, WHITE, F2)
    return im


def wifi_password_typing():
    return _wifi_password_typing(False)


def wifi_password_typing_tall():
    return _wifi_password_typing(True)


def scores_tall():
    """Scores, Mine, upright on a 2.8-inch board. The second column is
    dropped: a row 224px wide has no room for two numbers beside a name, so
    this shows the bests and no worsts. Both columns were at a typed-in x
    until the commit that added this image, off the edge of a 240px panel,
    which left every score cut in half or missing."""
    im, d = blank_tall()
    topbar(d, "Scores", w=PW)
    scores_tab_row_note(d, "Ava", scores_tabs(d, 0), PW)
    scores_rows(d, [("Memory", "18moves", "", MUTED, True),
                    ("Math", "24pts", "", MUTED, False),
                    ("Multiply", "31pts", "", MUTED, False),
                    ("Whack", "27pts", "", MUTED, False),
                    ("Maze", "9lvl", "", MUTED, False)], PW, PH)
    scores_buttons(d, PW, PH)
    return im


def _firmware_version():
    """FIRMWARE_VERSION as the E32R28T-1 the mock-ups show would report it:
    BRAINO_VERSION, "+", and that board's GUME_VERSION_TAG."""
    import re as _re
    version = _re.search(r'BRAINO_VERSION\s+"([^"]+)"',
                         (ROOT / "include" / "AppVersion.h").read_text(encoding="utf-8")).group(1)
    tag = _re.search(r'GUME_VERSION_TAG\s+"([^"]+)"',
                     (ROOT / "include" / "boards" / "e32r28t1.h").read_text(encoding="utf-8")).group(1)
    return "%s+%s" % (version, tag)


def about_tall():
    """About (intro page) in portrait -- AboutApp::panelRect, which is
    PANEL_TOP=38 down to FOOTER_H=44 off the bottom. The blocks are stacked as
    AboutApp::Flow stacks them: a gap under the one before, words wrapped to
    width - 28 with Captions stepping 14 and Text 20."""
    import console_games
    esp32 = console_games.by_key()["esp32"]
    im, d = blank_tall()
    topbar(d, "About", w=PW)
    panel = (10, 38, PW - 20, PH - 38 - 44)
    d.rounded_rectangle([panel[0], panel[1], panel[0] + panel[2], panel[1] + panel[3]],
                        6, fill=SURFACE, outline=OUTLINE)
    d.text((14, 48), PRODUCT, font=F2, fill=TEXT)
    foot = 64

    def para(text, gap, f=F1, fill=MUTED):
        nonlocal foot
        lines, step, cell = [""], (20 if f is F2 else 14), (16 if f is F2 else 8)
        for word in text.split():
            longer = (lines[-1] + " " + word).strip()
            if lines[-1] and d.textlength(longer, font=f) > PW - 28:
                lines.append(word)
            else:
                lines[-1] = longer
        y = foot + gap
        for n, one in enumerate(lines):
            d.text((14, y + n * step), one, font=f, fill=fill)
        foot = y + (len(lines) - 1) * step + cell

    para("%s, 2026" % COPYRIGHT_SHORT, 6)
    para("Educational games for E32R28T-1.", 6)
    version = "Version " + _firmware_version()
    # AboutApp drops "Version " rather than cut the version short.
    para(version if d.textlength(version, font=F2) <= PW - 28 else _firmware_version(),
         10, F2, TEXT)
    para("%d of %d games play on this console." % (esp32["played"], esp32["total"]), 8, F2, TEXT)
    para("Dimmed on the home screen: press one to see why.", 0)
    para("195 flags and 50 US states, stored.", 6)
    para("Two-console play: experimental.", 6)
    para("Up to 5 players, plus a Guest.", 6)
    button(d, (12, PH - 34, 92, 28), "Prev", SURFACE, MUTED)
    button(d, (PW - 104, PH - 34, 92, 28), "Next")
    d.text((PW / 2 - d.textlength("1/9", font=F2) / 2, PH - 28), "1/9", font=F2, fill=MUTED)
    return im


def systeminfo_tall():
    """System Info (Board tab) in portrait. SystemInfoApp::tabRect divides the
    live width by what each label needs, and on 240px the full labels do not
    fit, so it draws the short ones (TAB_SHORT_LABELS) -- the labels are
    fitted here because that is what the strip has room for, and the content
    below starts at TOP_BAR_HEIGHT + 2 + TAB_STRIP_H."""
    im, d = blank_tall()
    topbar(d, "System Info", w=PW)
    labels = SI_TAB_SHORT_LABELS
    strip_y, strip_h = 32, 28
    needs = [6 * len(s) + 10 for s in labels]
    for i, lab in enumerate(labels):
        x = PW * sum(needs[:i]) // sum(needs)
        bw = (PW - x) if i == len(labels) - 1 else PW * sum(needs[:i + 1]) // sum(needs) - x
        active = (i == 0)
        d.rounded_rectangle([x, strip_y, x + bw - 1, strip_y + strip_h - 1], 4,
                            fill=SURFACE if active else PANEL, outline=OUTLINE)
        s = lab
        while s and d.textlength(s, font=F1) > bw - 6:
            s = s[:-1]
        d.text((x + bw / 2 - d.textlength(s, font=F1) / 2, strip_y + strip_h / 2 - 5), s,
               font=F1, fill=TEXT if active else MUTED)
    top = strip_y + strip_h
    d.line([(0, top), (PW - 1, top)], fill=OUTLINE)
    rows = [("Board", "E32R28T-1"), ("Panel", "ILI9341 320x240"), ("Touch", "XPT2046"),
            ("Device", "R28T-9F3A2C71"), ("Speaker", "GPIO26 (DAC2)"),
            ("RGB LED", "22 / 16 / 17"), ("Battery", "GPIO34, 2.0:1"),
            ("SD slot", "not wired"), ("Flash", "4 MB")]
    for i, (k, v) in enumerate(rows):
        y = top + 8 + i * 22
        d.text((10, y), k, font=F2, fill=MUTED)
        # Values right-aligned to the panel edge, which is how RowList lays a
        # value column out -- against the live width, not a landscape constant.
        d.text((PW - 10 - d.textlength(v, font=F2), y), v, font=F2, fill=TEXT)
    return im


def profiles_tall():
    """Profiles (the picker) in portrait, with every place taken."""
    return _picker(PW, PH, ("Admin", "Ava", "Ben", "Cora", "Dev"), "Ava")


PORTRAIT_SCREENS = [
    ("wifi-tall", wifi_tall, "Network & Time, Tall layout"),
    ("scores-tall", scores_tall, "Scores: this player, Tall layout"),
    ("about-tall", about_tall, "About: the intro page, Tall layout"),
    ("systeminfo-tall", systeminfo_tall, "System Info: board, Tall layout"),
    ("profiles-tall", profiles_tall, "Profiles: choose your profile, Tall layout"),
    ("pencilmath-tall", pencil_math_tall, "Pencil Math, Tall layout"),
    ("wordsearch-tall", wordsearch_tall, "Word Search, Tall layout"),
]



# --- Mosaic -------------------------------------------------------------------
#
# Geometry from src/games/MosaicArt.h and colours from MosaicDraw.cpp, restated
# number for number: a change to either needs the same change here, or the
# stills show a table the device does not draw. The five tile hues are fixed
# (they are the game); everything else is a palette role, so the theme sheets
# show the table in every theme.

MO_HUES = [(38, 118, 236), (255, 196, 32), (236, 66, 82), (22, 182, 122), (152, 86, 226)]
MO_TOKEN = -2   # a floor slot holding the start token


def _mo_mix(a, b, pct):
    return tuple(int(x + (y - x) * pct / 100) for x, y in zip(a[:3], b[:3]))


def _mo_wall_colour(r, col):
    return (col + 5 - r) % 5


def _mo_motif(d, cx, cy, s, c, ink):
    u = s // 5
    if c == 0:
        d.polygon([(cx - u - 1, cy), (cx, cy - u - 1), (cx + u + 1, cy), (cx, cy + u + 1)], fill=ink)
    elif c == 1:
        d.ellipse([cx - u, cy - u, cx + u, cy + u], fill=ink)
        for dx, dy in ((0, -u - 2), (0, u + 2), (-u - 2, 0), (u + 2, 0)):
            d.point((cx + dx, cy + dy), fill=ink)
    elif c == 2:
        d.rectangle([cx - u - 1, cy - 1, cx + u + 1, cy + 1], fill=ink)
        d.rectangle([cx - 1, cy - u - 1, cx + 1, cy + u + 1], fill=ink)
    elif c == 3:
        d.ellipse([cx - u - 1, cy - u - 1, cx + u + 1, cy + u + 1], outline=ink, width=2)
    else:
        for dx, dy in ((-u - 1, -u - 1), (u, -u - 1), (-u - 1, u), (u, u)):
            d.rectangle([cx + dx, cy + dy, cx + dx + 1, cy + dy + 1], fill=ink)


def _mo_motif_ink(c):
    return (214, 104, 0) if c == 1 else _mo_mix(MO_HUES[c], (255, 255, 255), 62)


def _mo_tile(d, x, y, s, c, motif=True):
    """MosaicArt::drawTile()."""
    base = MO_HUES[c]
    dark = _mo_mix(base, (0, 0, 0), 42)
    light = _mo_mix(base, (255, 255, 255), 48)
    if s < 12:
        d.rectangle([x, y, x + s - 1, y + s - 1], fill=base)
        d.line([(x, y), (x + s - 1, y)], fill=light)
        d.line([(x, y + s - 1), (x + s - 1, y + s - 1)], fill=dark)
        return
    d.rounded_rectangle([x, y, x + s - 1, y + s - 1], 3, fill=base, outline=dark)
    d.line([(x + 3, y + 1), (x + s - 4, y + 1)], fill=light)
    d.line([(x + 1, y + 3), (x + 1, y + s - 5)], fill=light)
    d.line([(x + 3, y + s - 2), (x + s - 4, y + s - 2)], fill=_mo_mix(base, (0, 0, 0), 18))
    if motif:
        _mo_motif(d, x + s // 2, y + s // 2, s, c, _mo_motif_ink(c))


def _mo_token(d, x, y, s):
    ivory = (250, 242, 222)
    if s < 12:
        d.rectangle([x, y, x + s - 1, y + s - 1], fill=ivory)
        d.rectangle([x + s // 2 - 1, y + s // 2 - 1, x + s // 2, y + s // 2], fill=(232, 150, 0))
        return
    d.rounded_rectangle([x, y, x + s - 1, y + s - 1], 3, fill=ivory)
    cx, cy, r = x + s / 2, y + s / 2 + 1, s / 2 - 2
    pts = []
    for i in range(10):
        a = math.pi / 2 + i * math.pi / 5
        rr = r if i % 2 == 0 else r * 0.45
        pts.append((cx + rr * math.cos(a), cy - rr * math.sin(a)))
    d.polygon(pts, fill=(240, 160, 0))


def _mo_ghost(d, x, y, s, c, ground):
    base = MO_HUES[c]
    if s < 12:
        d.rectangle([x, y, x + s - 1, y + s - 1], fill=_mo_mix(base, ground, 70))
        return
    d.rounded_rectangle([x, y, x + s - 1, y + s - 1], 3, fill=_mo_mix(base, ground, 74))
    _mo_motif(d, x + s // 2, y + s // 2, s, c, _mo_mix(base, ground, 48))


def _mo_slot(d, x, y, s, ground):
    d.rounded_rectangle([x, y, x + s - 1, y + s - 1], 3, fill=ground)
    d.line([(x + 3, y), (x + s - 4, y)], fill=_mo_mix(ground, (0, 0, 0), 30))


def _mo_button(d, r, label, face):
    x, y, w, h = r
    d.rounded_rectangle([x + 2, y + 3, x + w + 1, y + h + 2], 6, fill=_mo_mix(BG, (0, 0, 0), 40))
    edge = OUTLINE if face in (SURFACE, PANEL, BG) else _mo_mix(face, (0, 0, 0), 35)
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 6, fill=face, outline=edge)
    d.line([(x + 6, y + 2), (x + w - 7, y + 2)], fill=_mo_mix(face, (255, 255, 255), 40))
    d.text((x + w / 2, y + h / 2 + 1), label, font=F2, fill=on_fill(face), anchor="mm")


def _mo_head(d, r, fill):
    x, y, w, h = r
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 6, fill=fill)
    d.rectangle([x, y + h // 2, x + w - 1, y + h - 1], fill=fill)


def mosaic(plates=None, middle=None, token=True, sel=(2, 0), me=None, them=None,
           status=("Round 2", "2 blue: tap a row"), my_turn=True, names=("You", "Computer"),
           glow=None, remote=False):
    """Mosaic in play: two blue picked up from the third plate, the rows that
    can take them outlined with the tiles they would get shown faded."""
    im, d = blank(); topbar(d, "Mosaic")
    plates = [[4, 4, 2, 0], [3, 1, 1, 3], [0, 2, 0, 4], [], [1, 3, 4, 2]] if plates is None else plates
    middle = {1: 2, 3: 1, 4: 3} if middle is None else middle
    if me is None:
        me = dict(score=14, rows=[(3, 1), (None, 0), (1, 2), (4, 1), (2, 3)],
                  wall=[{0, 1}, {2, 3}, {2}, set(), {0}], floor=[2])
    if them is None:
        them = dict(score=11, rows=[(None, 0), (2, 1), (None, 0), (3, 2), (1, 4)],
                    wall=[{2}, {0, 1}, {3}, {4}, set()], floor=[0, 0])
    face, rim = SURFACE, OUTLINE
    # ---- the plates
    for i in range(5):
        cx, cy = 27 + i * 48, 57
        d.ellipse([cx + 1 - 23, cy + 1 - 23, cx + 1 + 23, cy + 1 + 23], fill=_mo_mix(BG, (0, 0, 0), 35))
        d.ellipse([cx - 23, cy - 23, cx + 23, cy + 23], fill=rim)
        d.ellipse([cx - 21, cy - 21, cx + 21, cy + 21], fill=face)
        d.ellipse([cx - 19, cy - 19, cx + 19, cy + 19], outline=_mo_mix(face, rim, 30))
        tiles = plates[i]
        if not tiles:
            for c, (dx, dy) in enumerate(((0, -6), (6, -2), (4, 5), (-4, 5), (-6, -2))):
                d.ellipse([cx + dx - 2, cy + dy - 2, cx + dx + 2, cy + dy + 2],
                          fill=_mo_mix(MO_HUES[c], face, 55))
        for k, t in enumerate(tiles):
            if t is None:
                continue
            x, y = cx - 15 + (k % 2) * 16, cy - 15 + (k // 2) * 16
            _mo_tile(d, x, y, 14, t)
            if sel and sel[0] == i and sel[1] == t:
                d.rounded_rectangle([x - 2, y - 2, x + 15, y + 15], 4, outline=TEXT)
                d.rounded_rectangle([x - 1, y - 1, x + 14, y + 14], 4, outline=BG)
    # ---- the middle
    mx, my = 247, 33
    d.rounded_rectangle([mx, my, mx + 71, my + 47], 5, fill=SURFACE)
    d.rounded_rectangle([mx + 1, my + 1, mx + 70, my + 46], 5, outline=OUTLINE)
    dot = _mo_mix(SURFACE, OUTLINE, 60)
    for slot in range(6):
        x, y = mx + 3 + (slot % 3) * 23, my + 3 + (slot // 3) * 23
        if slot == 5:
            if token:
                _mo_token(d, x, y, 20)
            else:
                d.ellipse([x + 8, y + 8, x + 12, y + 12], fill=dot)
            continue
        n = middle.get(slot, 0)
        if not n:
            d.ellipse([x + 8, y + 8, x + 12, y + 12], fill=dot)
            continue
        _mo_tile(d, x, y, 20, slot, motif=False)
        dk = _mo_mix(MO_HUES[slot], (0, 0, 0), 42)
        d.ellipse([x + 4, y + 4, x + 16, y + 16], fill=dk)
        d.text((x + 10, y + 11), str(n), font=F2, fill=(255, 255, 255), anchor="mm")
        if sel and sel[0] == 5 and sel[1] == slot:
            d.rounded_rectangle([x - 2, y - 2, x + 21, y + 21], 4, outline=TEXT)
    # ---- the large board
    d.rounded_rectangle([2, 84, 199, 237], 6, fill=PANEL)
    head = ACCENT if my_turn else SURFACE
    _mo_head(d, (2, 84, 198, 18), head)
    d.text((10, 94), names[0], font=F2, fill=on_fill(head), anchor="lm")
    d.text((192, 94), "%d pts" % me["score"], font=F2, fill=on_fill(head), anchor="rm")
    ground = _mo_mix(PANEL, TEXT, 10)
    take = 0
    if sel:
        take = (middle.get(sel[1], 0) if sel[0] == 5 else plates[sel[0]].count(sel[1]))
    for r in range(5):
        ry = 106 + r * 18
        rx = 98 - (r + 1) * 18
        colour, n = me["rows"][r]
        cap = r + 1
        ok = bool(sel) and n < cap and (colour is None or colour == sel[1]) \
            and ((sel[1] + r) % 5) not in me["wall"][r]
        if ok:
            d.rectangle([rx, ry - 1, rx + (r + 1) * 18 + 1, ry + 16], outline=TEXT)
        preview = min(take, cap - n) if ok else 0
        for i in range(cap):
            x = rx + 2 + i * 18
            from_right = cap - 1 - i
            if from_right < n:
                _mo_tile(d, x, ry, 16, colour)
            elif from_right < n + preview:
                d.rounded_rectangle([x, ry, x + 15, ry + 15], 3, fill=_mo_mix(MO_HUES[sel[1]], PANEL, 45))
                d.rounded_rectangle([x + 1, ry + 1, x + 14, ry + 14], 3, outline=MO_HUES[sel[1]])
            else:
                _mo_slot(d, x, ry, 16, ground)
        arrow = SUCCESS if n == cap else _mo_mix(PANEL, MUTED, 60)
        d.polygon([(100, ry + 4), (100, ry + 12), (104, ry + 8)], fill=arrow)
    wall_ground = _mo_mix(PANEL, BG, 55)
    d.rounded_rectangle([104, 104, 195, 195], 4, fill=wall_ground)
    for r in range(5):
        for col in range(5):
            x, y = 106 + col * 18, 106 + r * 18
            c = _mo_wall_colour(r, col)
            if col in me["wall"][r]:
                _mo_tile(d, x, y, 16, c)
            else:
                _mo_ghost(d, x, y, 16, c, wall_ground)
    if glow and glow[0] == 0:
        x, y = 106 + glow[2] * 18, 106 + glow[1] * 18
        d.rounded_rectangle([x - 2, y - 2, x + 17, y + 17], 4, outline=WARN)
        d.rounded_rectangle([x - 1, y - 1, x + 16, y + 16], 4, outline=(255, 255, 255))
    if sel:
        d.rectangle([6, 198, 133, 227], outline=TEXT)
    floor_ground = _mo_mix(ground, ERROR, 18)
    costs = [1, 1, 2, 2, 2, 3, 3]
    for k in range(7):
        x = 8 + k * 18
        t = me["floor"][k] if k < len(me["floor"]) else None
        if t == MO_TOKEN:
            _mo_token(d, x, 200, 16)
        elif t is not None:
            _mo_tile(d, x, 200, 16, t)
        else:
            _mo_slot(d, x, 200, 16, floor_ground)
        d.text((x + 8, 222), "-%d" % costs[k], font=F1,
               fill=ERROR if k < len(me["floor"]) else MUTED, anchor="mm")
    cost = sum(costs[:len(me["floor"])])
    d.text((167, 203), "Floor", font=F1, fill=MUTED, anchor="mm")
    d.text((167, 219), ("-%d" % cost) if cost else "0", font=F4, fill=ERROR if cost else MUTED, anchor="mm")
    # ---- the small board
    sx, sy, sw, sh = 204, 84, 114, 92
    d.rounded_rectangle([sx, sy, sx + sw - 1, sy + sh - 1], 6, fill=PANEL)
    shead = SURFACE if my_turn else ACCENT
    _mo_head(d, (sx, sy, sw, 16), shead)
    d.text((sx + 6, sy + 9), names[1], font=F1, fill=on_fill(shead), anchor="lm")
    d.text((sx + sw - 6, sy + 9), str(them["score"]), font=F2, fill=on_fill(shead), anchor="rm")
    d.rectangle([264, 103, 314, 153], fill=wall_ground)
    for r in range(5):
        y = 104 + r * 10
        colour, n = them["rows"][r]
        for i in range(r + 1):
            x = 261 - (r + 1) * 10 + i * 10
            if r - i < n:
                _mo_tile(d, x, y, 8, colour)
            else:
                d.rectangle([x, y, x + 7, y + 7], fill=ground)
        for col in range(5):
            x = 265 + col * 10
            c = _mo_wall_colour(r, col)
            if col in them["wall"][r]:
                _mo_tile(d, x, y, 8, c)
            else:
                _mo_ghost(d, x, y, 8, c, wall_ground)
    for k in range(7):
        x = sx + 6 + k * 10
        t = them["floor"][k] if k < len(them["floor"]) else None
        if t == MO_TOKEN:
            _mo_token(d, x, 158, 8)
        elif t is not None:
            _mo_tile(d, x, 158, 8, t)
        else:
            d.rectangle([x, 158, x + 7, 165], fill=floor_ground)
    tc = sum(costs[:len(them["floor"])])
    if tc:
        d.text((sx + sw - 6, 163), "-%d" % tc, font=F1, fill=ERROR, anchor="rm")
    # ---- the status box
    bx, by, bw, bh = 204, 180, 114, 58
    d.rounded_rectangle([bx, by, bx + bw - 1, by + bh - 1], 6, fill=SURFACE)
    seg = (bw - 12) // 5
    for c in range(5):
        d.rectangle([bx + 6 + c * seg, by + 4, bx + 6 + c * seg + seg - 2, by + 6], fill=MO_HUES[c])
    d.text((bx + bw / 2, by + 15), status[0], font=F1, fill=MUTED, anchor="mm")
    if remote:
        # MosaicGame::drawStatus() in a nearby game: one line, End game below.
        d.text((bx + bw / 2, by + 29), status[1], font=F2, fill=TEXT, anchor="mm")
        _mo_button(d, (bx + 8, by + bh - 23, bw - 16, 19), "End game", PANEL)
        return im
    words, lines, line = status[1].split(), [], ""
    for w in words:
        trial = (line + " " + w).strip()
        if d.textlength(trial, font=F2) > bw - 10 and line:
            lines.append(line)
            line = w
        else:
            line = trial
    lines.append(line)
    top = by + 24 + (8 if len(lines) == 1 else 0)
    for i, ln in enumerate(lines[:2]):
        d.text((bx + bw / 2, top + i * 15 + 7), ln, font=F2, fill=TEXT, anchor="mm")
    return im


def mosaic_tiling():
    """The end of a round: the third row's yellow has just gone to the wall,
    ringed for a moment while the points are told in the status box."""
    return mosaic(plates=[[], [], [], [], []], middle={}, token=False, sel=None, my_turn=False,
                  me=dict(score=19, rows=[(None, 0), (None, 0), (None, 0), (4, 1), (2, 3)],
                          wall=[{0, 1, 3}, {2, 3}, {2, 3}, set(), {0}], floor=[MO_TOKEN, 2]),
                  them=dict(score=13, rows=[(None, 0), (None, 0), (None, 0), (3, 2), (1, 4)],
                            wall=[{2, 4}, {0, 1}, {3}, {4}, set()], floor=[0, 0]),
                  status=("Round 2 done", "You +4"), glow=(0, 2, 3))


def mosaic_lobby():
    """Mosaic's lobby: the wall nearly finished, two ways to play and the rules."""
    im, d = blank(); topbar(d, "Mosaic")
    hx, hy = 28, 44
    d.rounded_rectangle([hx - 7, hy - 7, hx + 108 + 6, hy + 108 + 6], 8, fill=PANEL)
    d.rounded_rectangle([hx - 6, hy - 6, hx + 108 + 5, hy + 108 + 5], 7, outline=OUTLINE)
    for r in range(5):
        for col in range(5):
            x, y = hx + col * 22, hy + r * 22
            c = _mo_wall_colour(r, col)
            if (r, col) in ((1, 3), (3, 1)):
                _mo_ghost(d, x, y, 20, c, PANEL)
            else:
                _mo_tile(d, x, y, 20, c)
    cx = hx + 54
    d.text((cx, 174), "Mosaic", font=F4, fill=TEXT, anchor="mm")
    d.text((cx, 194), "Pick tiles. Build a wall.", font=F1, fill=MUTED, anchor="mm")
    d.text((cx, 210), "Your best: 54", font=F2, fill=WARN, anchor="mm")
    # MosaicArt.h: LOBBY_CPU, LOBBY_TWO, LOBBY_HELP, lobbyRow(), LOBBY_NOTE.
    _mo_button(d, (168, 36, 140, 30), "Play the computer", MO_HUES[0])
    _mo_button(d, (168, 70, 140, 30), "Two players here", MO_HUES[3])
    _mo_button(d, (168, 104, 140, 26), "How to play", SURFACE)
    _mo_button(d, (168, 138, 140, 28), "A4F2 invites you", SUCCESS)
    _mo_button(d, (168, 170, 140, 28), "Play B1C3 nearby", MO_HUES[4])
    d.text((240, 207), "Moves go by Bluetooth. Anyone", font=F1, fill=MUTED, anchor="mm")
    d.text((240, 217), "near hears them.", font=F1, fill=MUTED, anchor="mm")
    for i in range(20):
        _mo_tile(d, 4 + i * 16, 226, 12, i % 5)
    return im


def mosaic_nearby():
    """Mosaic against another console: its board small on the right, its turn
    lit, and End game along the foot of the status box."""
    return mosaic(sel=None, my_turn=False, names=("You", "A4F2"),
                  status=("Round 2", "Waiting for A4F2"), remote=True)


def mosaic_result():
    """The end of a game: the wall points, the three bonuses and the total."""
    im, d = blank(); topbar(d, "Mosaic")
    for x, y, c in ((4, 36, 0), (6, 70, 1), (3, 108, 2), (7, 146, 3), (4, 186, 4), (5, 218, 0),
                    (302, 34, 2), (300, 72, 3), (304, 110, 4), (301, 150, 0), (303, 188, 1),
                    (300, 222, 2)):
        _mo_tile(d, x, y, 13, c)
    kx, ky, kw, kh = 24, 40, 272, 194
    d.rounded_rectangle([kx + 2, ky + 3, kx + kw + 1, ky + kh + 2], 10, fill=_mo_mix(BG, (0, 0, 0), 40))
    d.rounded_rectangle([kx, ky, kx + kw - 1, ky + kh - 1], 10, fill=PANEL)
    d.rounded_rectangle([kx + 1, ky + 1, kx + kw - 2, ky + kh - 2], 9, outline=ACCENT)
    seg = (kw - 40) // 5
    for c in range(5):
        d.rectangle([kx + 20 + c * seg, ky + 6, kx + 20 + c * seg + seg - 3, ky + 9], fill=MO_HUES[c])
    d.text((kx + kw / 2, ky + 28), "You win!", font=F4, fill=SUCCESS, anchor="mm")
    cols = (kx + 178, kx + 238)
    y = ky + 48
    for p, name in enumerate(("You", "Computer")):
        d.text((cols[p], y), name, font=F2, fill=SUCCESS if p == 0 else MUTED, anchor="mm")
    values = [(48, 41), (4, 2), (7, 0), (10, 0)]
    for row, label in enumerate(("Wall", "Full rows  x2", "Full columns  x7", "Every colour  x10")):
        y += 15
        d.text((kx + 14, y), label, font=F2, fill=MUTED, anchor="lm")
        for p in range(2):
            v = values[row][p]
            d.text((cols[p], y), str(v) if row == 0 else "+%d" % v, font=F2, fill=TEXT, anchor="mm")
    y += 10
    d.line([(kx + 14, y), (kx + kw - 15, y)], fill=OUTLINE)
    y += 10
    d.text((kx + 14, y), "Total", font=F2, fill=TEXT, anchor="lm")
    d.text((cols[0], y), "69", font=F2, fill=SUCCESS, anchor="mm")
    d.text((cols[1], y), "43", font=F2, fill=TEXT, anchor="mm")
    d.text((kx + kw / 2, y + 17), "New best score!", font=F1, fill=WARN, anchor="mm")
    _mo_button(d, (kx + 16, ky + kh - 40, 116, 30), "Play again", SUCCESS)
    _mo_button(d, (kx + kw - 132, ky + kh - 40, 116, 30), "Menu", SURFACE)
    return im


# ---------------------------------------------------------------- first-time setup
#
# Mirrors src/engine/Setup*.cpp: the strip, the progress bar, the words, the
# cells counted up from the footer and the footer itself, at the live panel
# size, so one function draws a step in both orientations. The tour's pages are
# drawn over this file's own launcher and player picker with the ring round the
# rect the screen lays the control out in, as SetupTour.cpp does it.
#
# The words are the firmware's. _say() looks each one up in the source and
# stops the run when it is not there, so a question reworded on the device
# cannot keep its old wording here.

_SETUP_SOURCE = None
SETUP_STEPS = 14        # with a network set up, so the time zone is asked
SETUP_MARGIN, SETUP_FOOTER_UP, SETUP_BODY_TOP = 8, 32, 43


def _say(text):
    global _SETUP_SOURCE
    if _SETUP_SOURCE is None:
        _SETUP_SOURCE = "".join(
            (ROOT / "src" / "engine" / n).read_text(encoding="utf-8")
            for n in ("SetupScreen.cpp", "SetupDraw.cpp", "SetupSteps.cpp", "SetupEntry.cpp",
                      "SetupPlayers.cpp", "SetupTour.cpp", "GameSubjects.cpp",
                      "Savers.cpp", "../games/ProfileLook.cpp")) + '"%s"' % _unsigned()
    if '"%s"' % text not in _SETUP_SOURCE:
        raise SystemExit("gen_screens.py: the setup no longer says \"%s\"" % text)
    return text


def _fit_font(d, text, room):
    return F2 if d.textlength(text, font=F2) <= room else F1


def _centred(d, text, cx, cy, f, fill):
    d.text((cx - d.textlength(text, font=f) / 2, cy - f.size / 2 - 1), text, font=f, fill=fill)


def _setup_footer(w):
    """SetupScreen::footer(): (x, width) of each of the four, which share the
    row out as SetupFooter.h has them, by the width of the panel's letters."""
    room = w - 2 * SETUP_MARGIN - 3 * 6
    need = [sum(panel_width(ord(c), 2) for c in t) + 12 for t in ("Back", "Leave setup", "Skip", "Next")]
    even = room // 4
    while True:
        long = [n for n in need if n > even]
        rest = (room - sum(long)) // (4 - len(long))
        if rest >= even:
            break
        even = rest
    wide = [max(n, even) for n in need]
    wide[1] += room - sum(wide)
    out, x = {}, SETUP_MARGIN
    for name, n in zip(("back", "leave", "skip", "next"), wide):
        out[name] = (x, n)
        x += n + 6
    return out


def _setup_grid(w, h, rows, row, cols=1, col=0):
    """SetupScreen::gridRect(): rows of 30 counted up from the footer."""
    cw = (w - 16 - (cols - 1) * 8) // cols
    bottom = h - SETUP_FOOTER_UP - 8
    return (8 + col * (cw + 8), bottom - 30 - (rows - 1 - row) * 36, cw, 30)


def _setup_list(w, i, cols):
    cw = (w - 16 - (cols - 1) * 8) // cols
    return (8 + (i % cols) * (cw + 8), SETUP_BODY_TOP + 20 + (i // cols) * 27, cw, 23)


def _setup_list_rows(h):
    """SetupScreen::listRows() with a pager under the list."""
    return (h - SETUP_FOOTER_UP - 8 - (SETUP_BODY_TOP + 20) - 27 + 4) // 27


def _setup_strip(d, w, title):
    d.rectangle([0, 0, w - 1, 29], fill=SURFACE)
    d.line([(0, 29), (w, 29)], fill=OUTLINE)
    d.text((8, 15 - 7), title, font=F2, fill=TEXT)
    slot_sign(d, "padlock", (w - 8 - 2 * CONTROL_H - 8, 6, CONTROL_H, CONTROL_H), SURFACE)
    slot_sign(d, "speaker", (w - 8 - CONTROL_H, 6, CONTROL_H, CONTROL_H), SURFACE)


def _setup_frame(w, h, title, at, leave=True, back=True, forward="Next", skip=False, waits=False,
                 steps=SETUP_STEPS):
    """The strip, the progress bar and the footer, round an empty body. With
    `waits` there is nothing yet for Next to keep, and it is dimmed. `steps`
    is one more with Nearby play on: the consoles are named."""
    im, d = blank(w, h)
    _setup_strip(d, w, _say(title))
    if at:
        span = w - 16
        for i in range(steps):
            x0, x1 = 8 + span * i // steps, 8 + span * (i + 1) // steps - 3
            d.rectangle([x0, 34, x1 - 1, 37], fill=ACCENT if i < at else OUTLINE)
    at, y = _setup_footer(w), h - SETUP_FOOTER_UP

    def put(place, words, fill, ink):
        x, n = place
        button(d, (x, y, n, 26), "", fill)
        _centred(d, _say(words), x + n // 2, y + 13, F2, ink)
    if back:
        put(at["back"], "Back", PANEL, TEXT)
    if leave:
        put(at["leave"], "Leave setup", PANEL, TEXT)
    if skip:
        put(at["skip"], "Skip", PANEL, TEXT)
    if forward:
        # grown(): Start and Finish may need some of Skip's place, empty there.
        x, n = at["next"]
        more = max(0, sum(panel_width(ord(c), 2) for c in forward) + 12 - n)
        put((x - more, n + more), forward, SURFACE if waits else ACCENT, MUTED if waits else on_fill(ACCENT))
    return im, d


def _setup_words(d, w, bottom, headline, paragraphs=(), mark=False, literal=False):
    """SetupScreen::drawWords(): the mark where it leaves the words their
    size, the question in font 4 where it fits, the rest at one size."""
    y, room = SETUP_BODY_TOP, w - 16
    for p in paragraphs:
        _say(p)
    if not literal:
        _say(headline)
    need = sum(len(_quiz_wrap(d, p, room, F2)) * 18 + 6 for p in paragraphs) - 6
    mark_h = _logo_mask("BADGE_MID")[1] if mark else 0
    if mark and y + mark_h + 6 + 28 + need <= bottom:
        _draw_logo(d, w // 2, y + mark_h // 2, ACCENT, "BADGE_MID")
        y += mark_h + 6
    if d.textlength(headline, font=F4) <= room and bottom - y >= 46:
        d.text((8, y), headline, font=F4, fill=TEXT)
        y += 28
    else:
        for line in _quiz_wrap(d, headline, room, F2)[:2]:
            d.text((8, y), line, font=F2, fill=TEXT)
            y += 18
    f, pitch = (F2, 18) if y + need <= bottom else (F1, 11)
    for p in paragraphs:
        for line in _quiz_wrap(d, p, room, f):
            if y + pitch > bottom + 3:
                break
            d.text((8, y), line, font=f, fill=MUTED)
            y += pitch
        y += 6


def _setup_button(d, r, label, style="plain"):
    fill, ink = {"plain": (PANEL, TEXT), "chosen": (ACCENT, on_fill(ACCENT)),
                 "stop": ((150, 60, 60), WHITE), "off": (SURFACE, MUTED)}[style]
    if label in ("-", "+"):          # a level's, drawn as Settings' are
        level_button(d, r, label == "+", fill, ink)
        return
    button(d, r, "", fill)
    _centred(d, label, r[0] + r[2] // 2, r[1] + r[3] // 2, _fit_font(d, label, r[2] - 12), ink)


def _setup_row(d, r, label, side="", tick=None):
    x, y, w, h = r
    button(d, r, "")
    cy, left = y + h // 2, x + 8
    if tick is not None:
        box = SUCCESS if tick else SURFACE
        d.rounded_rectangle([x + 5, cy - 7, x + 18, cy + 6], 3, fill=box, outline=OUTLINE)
        if tick:
            d.line([(x + 8, cy), (x + 11, cy + 3), (x + 16, cy - 4)], fill=on_fill(box), width=2)
        left = x + 26
    right = x + w - 8
    if side:
        sw = d.textlength(side, font=F1)
        d.text((right - sw, cy - 5), side, font=F1, fill=MUTED)
        right -= sw + 8
    f = _fit_font(d, label, right - left)
    d.text((left, cy - f.size / 2 - 1), label, font=f, fill=TEXT)


def _setup_pager(d, w, h, page, pages):
    y = h - SETUP_FOOTER_UP - 8 - 23
    _setup_button(d, (8, y, 62, 23), "<", "plain" if page > 1 else "off")
    _setup_button(d, (w - 70, y, 62, 23), ">", "plain" if page < pages else "off")
    _centred(d, "%d/%d" % (page, pages), w // 2, y + 11, F2, TEXT)


def _setup_slider(d, r, value):
    """Ui::drawSlider() between the - and the +."""
    x, y, w, h = r
    cy, knob = y + h // 2, x + 8 + int((w - 16) * value)
    d.rounded_rectangle([x, cy - 2, x + w - 1, cy + 2], 2, fill=SURFACE, outline=OUTLINE)
    d.rounded_rectangle([x, cy - 2, knob, cy + 2], 2, fill=ACCENT)
    d.ellipse([knob - 8, cy - 8, knob + 8, cy + 8], fill=PANEL, outline=OUTLINE)
    d.ellipse([knob - 5, cy - 5, knob + 5, cy + 5], fill=ACCENT)


def _setup_ends(d, row, left, right, style="plain"):
    x, y, w, h = row
    _setup_button(d, (x, y, 40, h), left, style)
    _setup_button(d, (x + w - 40, y, 40, h), right, style)
    return (x + 48, y, w - 96, h)


def setup_welcome(w=W, h=H):
    im, d = _setup_frame(w, h, "Welcome", 1, back=False, forward="Start")
    _setup_words(d, w, h - 40, "Let's set it up",
                 ["A few questions about the screen, a PIN, Wi-Fi, the players and their games. "
                  "Any of them but the PIN can be skipped."], mark=True)
    return im


def setup_orientation(w=W, h=H):
    im, d = _setup_frame(w, h, "Which way up", 2, skip=True)
    _setup_words(d, w, _setup_grid(w, h, 2, 0)[1], "Which way up?",
                 ["Hold the console the way it will be used, and press the one that puts these "
                  "words the right way up."])
    for i, label in enumerate(("Landscape", "Portrait", "Landscape 180", "Portrait 180")):
        _setup_button(d, _setup_grid(w, h, 2, i // 2, 2, i % 2), label,
                      "chosen" if i == (1 if h > w else 0) else "plain")
    return im


def setup_name(w=W, h=H):
    """The name has been changed to Sam."""
    im, d = _setup_frame(w, h, "Administrator", 3, skip=True)
    field = _setup_grid(w, h, 2, 0)
    _setup_words(d, w, field[1], "Who looks after it?",
                 ["The administrator sets up players and games and changes the settings. This is "
                  "the name on that profile."])
    _centred(d, "Sam", w // 2, field[1] + 15, F2, TEXT)
    _setup_button(d, _setup_grid(w, h, 2, 1), _say("Change the name"))
    return im


def setup_keys(w=W, h=H):
    """A name being typed: the field over the keyboard, and no progress bar."""
    im, d = _setup_frame(w, h, "Name", 0, leave=False, back=False, forward=None)
    top = _keypad(d, w, h, lower=True)
    room = top - 33 - 4
    fh, fw = min(30, room), w - 16 if w < 256 else 240
    fx, fy = (w - fw) // 2, 33 + (room - fh) // 2
    d.rounded_rectangle([fx, fy, fx + fw - 1, fy + fh - 1], 4, fill=SURFACE, outline=ACCENT)
    _centred(d, "Sam_", w // 2, fy + fh // 2, F2, TEXT)
    x, n = _setup_footer(w)["back"]
    button(d, (x, h - 28, n, 22), "Back")
    return im


def setup_pin(w=W, h=H):
    """No Skip: the one step that has to be answered (SetupFlow::answeredBy())."""
    im, d = _setup_frame(w, h, "Administrator", 4)
    _setup_words(d, w, _setup_grid(w, h, 1, 0)[1], "Lock the settings",
                 ["Four digits, asked for before the settings or a player's games can be changed. "
                  "It is 0000 now, the same as on every new console."])
    _setup_button(d, _setup_grid(w, h, 1, 0), _say("Choose a PIN"))
    return im


def setup_pad(w=W, h=H, title="New PIN", headline="Choose four digits", typed=2, gate=False):
    """padArea() and dotsArea() in SetupEntry.cpp. Back leads out of it, but
    from the gate, where there is nothing behind it: only Leave setup does."""
    im, d = _setup_frame(w, h, title, 4, leave=gate, back=not gate, forward=None)
    bx, by, bw, bh = 8, SETUP_BODY_TOP, w - 16, h - 40 - SETUP_BODY_TOP
    if bw > bh:
        px, py, pw, ph = bx + bw - bw // 2, by, bw // 2, bh
        ax, ay, aw = bx, by + bh - 48, px - bx - 12
    else:
        px, py, pw, ph = bx, by + bh // 3, bw, bh - bh // 3
        ax, ay, aw = bx, py - 24 - 6, bw
    for i, line in enumerate(_quiz_wrap(d, _say(headline), px - 20 if bw > bh else bw, F2)):
        d.text((8, by + i * 18), line, font=F2, fill=TEXT)
    for i in range(4):
        cx, cy = ax + aw // 2 - 42 + i * 28, ay + 12
        d.ellipse([cx - 7, cy - 7, cx + 7, cy + 7], fill=ACCENT if i < typed else BG, outline=OUTLINE)
    kw, kh = (pw - 12) // 3, (ph - 18) // 4
    for i, key in enumerate(("1", "2", "3", "4", "5", "6", "7", "8", "9", "DEL", "0", "OK")):
        _setup_button(d, (px + (i % 3) * (kw + 6), py + (i // 3) * (kh + 6), kw, kh), key,
                      "stop" if key == "DEL" else "chosen" if key == "OK" else "plain")
    return im


def setup_pin_again(w=W, h=H):
    return setup_pad(w, h, "Once more", "The same four again", 0)


def setup_gate(w=W, h=H):
    """A first run that was interrupted, once a PIN has been chosen."""
    return setup_pad(w, h, "Carry on setting up", "The administrator's PIN", 0, gate=True)


def setup_leave(w=W, h=H):
    """Leave setup asks first. It ends the whole setup; Skip passes one step."""
    im, d = _setup_frame(w, h, "Leave setup", 4, leave=False, forward=None)
    row = _setup_grid(w, h, 1, 0, 2, 0)
    _setup_words(d, w, row[1], "Leave setup?",
                 ["The console works as it is. The administrator's PIN stays 0000, the same as "
                  "every new console's. Set up again is in Settings, on the Admin tab."])
    _setup_button(d, row, _say("Leave setup"))
    _setup_button(d, _setup_grid(w, h, 1, 0, 2, 1), _say("Carry on"), "chosen")
    return im


def setup_keep_pin(w=W, h=H):
    im, d = _setup_frame(w, h, "Administrator", 4, leave=False, forward=None)
    row = _setup_grid(w, h, 1, 0, 2, 0)
    _setup_words(d, w, row[1], "Keep 0000?",
                 ["Every new console starts with 0000, so anyone can open the settings and the "
                  "players' games with it."])
    _setup_button(d, row, _say("Keep 0000"))
    _setup_button(d, _setup_grid(w, h, 1, 0, 2, 1), _say("Choose a PIN"), "chosen")
    return im


def setup_wifi(w=W, h=H):
    """No network yet: Next is dimmed until one is set up."""
    im, d = _setup_frame(w, h, "Wi-Fi", 5, skip=True, waits=True)
    field = _setup_grid(w, h, 2, 0)
    _setup_words(d, w, field[1], "Join Wi-Fi?",
                 ["It is optional, and every game works without it. It sets the clock, and shows "
                  "when there is a newer version."])
    _centred(d, _say("No network yet"), w // 2, field[1] + 15, F2, TEXT)
    _setup_button(d, _setup_grid(w, h, 2, 1), _say("Choose a network"))
    return im


def setup_timezone(w=W, h=H):
    im, d = _setup_frame(w, h, "Time zone", 6, skip=True)
    d.text((8, SETUP_BODY_TOP), _say("Which time zone is it in?"), font=F2, fill=TEXT)
    source = (ROOT / "src" / "hal" / "BoardNetwork.cpp").read_text(encoding="utf-8")
    names = ["Automatic"] + re.findall(r'^\s*\{(?:Lang::key\()?"([^"]+)"\)?,\s*"', source, re.M)
    cols = 1 if w < 280 else 2
    per = _setup_list_rows(h) * cols
    for i, name in enumerate(names[:per]):
        _setup_button(d, _setup_list(w, i, cols), name, "chosen" if i == 0 else "plain")
    _setup_pager(d, w, h, 1, -(-len(names) // per))
    return im


# Where both sliders stand on a new console: 37 of the sound's 75 and, over the
# 25 it never goes below, 37 of the brightness's 75 (src/hal/StartLevels.h).
SETUP_MEDIUM = 37 / 75


def setup_sound(w=W, h=H):
    im, d = _setup_frame(w, h, "Sound", 7, skip=True)
    _setup_words(d, w, _setup_grid(w, h, 2, 0)[1], "How loud?")
    for i, label in enumerate(("On", "Mute", "Test")):
        _setup_button(d, _setup_grid(w, h, 2, 0, 3, i), _say(label), "chosen" if i == 0 else "plain")
    _setup_slider(d, _setup_ends(d, _setup_grid(w, h, 2, 1), "-", "+"), SETUP_MEDIUM)
    return im


def setup_look(w=W, h=H):
    im, d = _setup_frame(w, h, "Screen", 8, skip=True)
    _setup_words(d, w, _setup_grid(w, h, 3, 0)[1], "Light and colours")
    _setup_slider(d, _setup_ends(d, _setup_grid(w, h, 3, 0), "-", "+"), SETUP_MEDIUM)
    r = _setup_ends(d, _setup_grid(w, h, 3, 1), "<", ">")
    _centred(d, "Dark", r[0] + r[2] // 2, r[1] + 15, F2, TEXT)
    r = _setup_ends(d, _setup_grid(w, h, 3, 2), "<", ">")
    _centred(d, "%s: %s" % (_say("Saver"), _say("Pong + clock")), r[0] + r[2] // 2, r[1] + 15, F2, TEXT)
    return im


def setup_players(w=W, h=H):
    """Ada and Leo have been added."""
    im, d = _setup_frame(w, h, "Players", 9, skip=True)
    d.text((8, SETUP_BODY_TOP), _say("Who will play?"), font=F2, fill=TEXT)
    for i, (name, side) in enumerate((("Sam", _say("Administrator")), ("Ada", ""), ("Leo", ""))):
        _setup_row(d, _setup_list(w, i, 1), name, side)
    _setup_button(d, _setup_list(w, 3, 1), _say("Add a player"), "chosen")
    return im


def setup_player(w=W, h=H):
    im, d = _setup_frame(w, h, "Players", 9, leave=False, forward=None)
    _setup_words(d, w, _setup_grid(w, h, 1, 0)[1], "Ada", literal=True)
    _setup_row(d, _setup_grid(w, h, 2, 0), _say("Theme: the console's"), "Dark")
    _setup_button(d, _setup_grid(w, h, 2, 1, 2, 0), _say("Rename"))
    _setup_button(d, _setup_grid(w, h, 2, 1, 2, 1), _say("Remove"), "stop")
    return im


def setup_games_for(w=W, h=H):
    """Ada's games have been chosen."""
    im, d = _setup_frame(w, h, "Games", 10, skip=True)
    d.text((8, SETUP_BODY_TOP), _say("Choose games for a player"), font=F2, fill=TEXT)
    total = len(launcher_order()[0])
    for i, (name, shown) in enumerate((("Sam", total), ("Ada", sum(_setup_shown())), ("Leo", total))):
        _setup_row(d, _setup_list(w, i, 1), name, "%d of %d" % (shown, total))
    return im


def _setup_subjects():
    """Each subject's name and how many games it has, from GameSubjects.cpp."""
    source = (ROOT / "src" / "engine" / "GameSubjects.cpp").read_text(encoding="utf-8")
    counts = {}
    for subject in re.findall(r'\{"[a-z0-9-]+",\s*Subject::(\w+)\}', source):
        counts[subject] = counts.get(subject, 0) + 1
    names = re.findall(r'case Subject::(\w+):\s*return Lang::key\("([^"]+)"\);', source)
    if not counts or len(names) != len(counts):
        raise SystemExit("gen_screens.py: cannot read the subjects out of GameSubjects.cpp")
    return [(name, counts[key]) for key, name in names]


def _setup_shown():
    """How many of each subject the player in the pictures sees."""
    return [n if i in (0, 1) else 5 if i == 3 else 0 for i, (_, n) in enumerate(_setup_subjects())]


def setup_games(w=W, h=H):
    """One player's games, a set at a time: all of them shown, some or none."""
    im, d = _setup_frame(w, h, "Games", 10, leave=False, forward=None)
    d.text((8, SETUP_BODY_TOP), "Games for Ada", font=F2, fill=TEXT)
    subjects = _setup_subjects()
    shown = _setup_shown()
    cells = [(_say("All games"), sum(shown), sum(n for _, n in subjects))]
    cells += [(name, shown[i], n) for i, (name, n) in enumerate(subjects)]
    cells.append((_say("Scores and other apps"), 1, 4))
    for i, (name, on, total) in enumerate(cells):
        x, y, cw, ch = _setup_grid(w, h, 4, i // 2, 2, i % 2)
        fill = GREEN if on == total else _mo_mix(PANEL, GREEN, 45) if on else PANEL
        button(d, (x, y, cw, ch), "", fill)
        ink = on_fill(fill)
        f = _fit_font(d, name, cw - 8)
        _centred(d, name, x + cw // 2, y + 10, f, ink)
        _centred(d, "%d of %d" % (on, total), x + cw // 2, y + ch - 8, F1, ink)
    _setup_button(d, _setup_grid(w, h, 4, 3, 2, 1), _say("One by one"))
    return im


def setup_game_list(w=W, h=H):
    im, d = _setup_frame(w, h, "Games", 10, leave=False, forward=None)
    d.text((8, SETUP_BODY_TOP), "Games for Ada: tick to show", font=F2, fill=TEXT)
    games, systems = launcher_order()
    cols = 1 if w < 280 else 2
    per = _setup_list_rows(h) * cols
    for i, app in enumerate(games[:per]):
        _setup_row(d, _setup_list(w, i, cols), app.title, tick=i % 3 != 2)
    _setup_pager(d, w, h, 1, -(-(len(games) + 4) // per))
    return im


def setup_give(w=W, h=H):
    """One by one: the same question as Profiles asks (give_card_game())."""
    im, d = _setup_frame(w, h, "Games", 10, leave=False, forward=None)
    row = _setup_grid(w, h, 1, 0, 2, 0)
    _setup_words(d, w, row[1], "Tap Square", [_unsigned()], literal=True)
    _setup_button(d, row, _say("Not now"), "chosen")
    _setup_button(d, _setup_grid(w, h, 1, 0, 2, 1), _say("Give it"))
    return im


def setup_nearby(w=W, h=H):
    im, d = _setup_frame(w, h, "Nearby play", 11, skip=True)
    row = _setup_grid(w, h, 1, 0, 2, 0)
    _setup_words(d, w, row[1], "Play with others?",
                 ["This uses Bluetooth, and stays off unless you switch it on. Consoles in the "
                  "same room can then play board games together.",
                  "Anyone in range can see which game is open and the best score in it. No name "
                  "is ever sent."])
    _setup_button(d, row, _say("Off"), "chosen")
    _setup_button(d, _setup_grid(w, h, 1, 0, 2, 1), _say("On"))
    return im


def setup_name_nearby(w=W, h=H, heard=2):
    """Nearby play was switched on: name the consoles in the room through
    Nearby's own screen, or skip. Next is dimmed until one has a name."""
    im, d = _setup_frame(w, h, "Name consoles", 12, skip=True, waits=True, steps=SETUP_STEPS + 1)
    field = _setup_grid(w, h, 2, 0)
    _setup_words(d, w, field[1], "Name the consoles nearby?",
                 ["Give each console in the room a name of your own. Names stay on this "
                  "console and are never sent.",
                  "A console is heard once Nearby play is on there too. Wait for one, or skip. "
                  "Home comes back here."])
    said = (_say("Listening. No console heard yet.") if heard == 0
            else _say("Heard: %u. Named: %u.").replace("%u", str(heard), 1).replace("%u", "0", 1))
    _centred(d, said, w // 2, field[1] + 15, _fit_font(d, said, field[2]), TEXT)
    _setup_button(d, _setup_grid(w, h, 2, 1), _say("Name them"), "off" if heard == 0 else "plain")
    return im


def setup_name_nearby_waiting(w=W, h=H):
    return setup_name_nearby(w, h, heard=0)


def setup_privacy(w=W, h=H):
    im, d = _setup_frame(w, h, "Privacy", 12)
    _setup_words(d, w, h - 40, "What stays here",
                 ["Names, scores and levels stay on this console. No accounts, no ads, no tracking.",
                  "Wi-Fi gets the time, the time zone and the newest version number. It never "
                  "sends a name.",
                  "Bluetooth is off."])
    return im


def setup_finish(w=W, h=H):
    im, d = _setup_frame(w, h, "Finished", 14, leave=False, forward="Finish")
    _setup_words(d, w, h - 40, "All set",
                 ["Next, choose a profile. Set up again and the tour are in "
                  "Settings, on the Admin tab."], mark=True)
    return im


# --- the tour: a screen, a ring and a card

def _tour_ring(d, r, w, h):
    x0, y0 = max(0, r[0] - 4), max(0, r[1] - 4)
    x1, y1 = min(w, r[0] + r[2] + 4) - 1, min(h, r[1] + r[3] + 4) - 1
    for i in range(4):
        d.rectangle([x0 + i, y0 + i, x1 - i, y1 - i], outline=BG if i in (0, 3) else TEXT)


def _tour_card_top(h, header, ring_top, ring_bottom, ch):
    """TourCard::top(): where a card of this height is clear of the ring."""
    foot, below, above = h - 8 - ch, ring_bottom + 3, ring_top - 3 - ch
    if foot - 3 >= ring_bottom or foot + ch + 3 <= ring_top:
        return foot
    if 0 < below and below + ch < h:
        return below
    if above >= header:
        return header
    if 0 < above and above + ch < h:
        return above
    return foot if h - ring_bottom >= ring_top else header


def _tour_card(d, w, h, target, words, first=False):
    """SetupScreen::tourCard() and tourButton()."""
    header = 78 if h > w else 48
    sideways = target[3] > h // 2 and target[0] > w // 2
    cw = target[0] - 4 - 4 - 8 if sideways else w - 16
    lines = _quiz_wrap(d, _say(words), cw - 16, F2)
    ch = 8 + len(lines) * 18 + 4 + 24 + 8
    y = header if sideways else _tour_card_top(h, header, target[1] - 4, target[1] + target[3] + 4, ch)
    d.rectangle([5, y - 3, 8 + cw + 2, y + ch + 2], fill=BG)
    d.rounded_rectangle([8, y, 8 + cw - 1, y + ch - 1], 6, fill=SURFACE, outline=ACCENT)
    for i, line in enumerate(lines):
        d.text((16, y + 8 + i * 18), line, font=F2, fill=TEXT)
    _tour_buttons(d, (8, y, cw, ch), first)


def _tour_buttons(d, card, first=False):
    x, y, cw, ch = card
    inner = cw - 16
    side = 70 if inner >= 220 else min(56, (inner - 12 - 60) // 2)
    by, mid = y + ch - 32, min(90, inner - 2 * side - 12)
    if not first:
        _setup_button(d, (x + 8, by, side, 24), _say("Back"))
    _setup_button(d, (x + (cw - mid) // 2, by, mid, 24), _say("End tour"))
    _setup_button(d, (x + cw - 8 - side, by, side, 24), _say("Next"), "chosen")


def _tour_launcher(w, h):
    """The administrator's launcher. Returns the rects the pages point at,
    from LauncherLayout's numbers as launcher_header() and launcher_grid()
    draw them."""
    im, d = blank(w, h)
    tall = h > w
    header = 78 if tall else 48
    d.rectangle([0, 0, w - 1, header - 1], fill=SURFACE)
    places = launcher_header(d, w, tall, name="Sam", admin=True)
    lock, speaker, gear = (places["controls"][n] for n in ("padlock", "speaker", "gear"))
    cols, rows = (2, 2) if tall else (2, 3)
    fills = (BLUE, GREEN, RED, BLUE) if tall else (BLUE, GREEN, RED)
    per = launcher_grid(d, w, h, tall, cols, rows, lambda s, c, r: fills[s % len(fills)])
    button(d, (8, h - 28, 74, 24), "Prev")
    button(d, (w - 82, h - 28, 74, 24), "Next")
    label = page_label(per)
    _centred(d, label, w // 2, h - 16, F2, TEXT)
    letters = len(rail_letters())
    cell = max(15, min(28, min(w, h) // 18))
    area = h - 32 - 8 - (header + 8)
    stacks = 1
    while stacks < 4 and area // (-(-letters // stacks)) < 13:
        stacks += 1
    rail_w = stacks * cell
    n = -(-letters // stacks)
    pitch = min(40, area // n)
    tile_w = (w - (rail_w + 4) - 8 * (cols + 1)) // cols
    tile_h = (h - header - 32 - 8 * (rows + 1)) // rows
    return im, d, {
        "tile": (8, header + 8, tile_w, tile_h),
        "rail": (w - 8 - rail_w, header + 8 + (area - pitch * n) // 2, rail_w, pitch * n),
        "name": places["name"],
        "lock": (lock[0], lock[1], speaker[0] + CONTROL_H - lock[0], CONTROL_H),
        "gear": gear,
    }


def _tour_on_launcher(w, h, what, words, first=False):
    im, d, rects = _tour_launcher(w, h)
    _tour_ring(d, rects[what], w, h)
    if what == "rail":
        _tour_ring(d, (8, h - 28, 74, 24), w, h)
        _tour_ring(d, (w - 82, h - 28, 74, 24), w, h)
    _tour_card(d, w, h, rects[what], words, first)
    return im


def setup_tour_tiles(w=W, h=H):
    """What a board says: the games its image leaves out are dimmed there. A
    console that plays every game says the first two sentences only."""
    return _tour_on_launcher(w, h, "tile", "Every game has a tile. Press one to play it. A dimmed one "
                                           "cannot be played here: press it to see why.")


def setup_tour_pages(w=W, h=H):
    return _tour_on_launcher(w, h, "rail", "Prev and Next turn the page. A letter on the right goes "
                                           "straight to the games that begin with it.")


def setup_tour_name(w=W, h=H):
    return _tour_on_launcher(w, h, "name", "This is the profile in use. Press the name to choose "
                             "another.")


def setup_tour_lock(w=W, h=H):
    return _tour_on_launcher(w, h, "lock", "The padlock turns the screen off and locks it. The "
                                           "speaker beside it mutes the sound.")


def setup_tour_gear(w=W, h=H):
    return _tour_on_launcher(w, h, "gear", "The gear opens Settings. Only the administrator sees it.")


def setup_tour_home(w=W, h=H):
    im, d = blank(w, h)
    topbar(d, launcher_order()[0][0].title, w=w)
    home = (0, 0, 32, 30)
    _tour_ring(d, home, w, h)
    _tour_card(d, w, h, home, "Home leaves a game, and the game waits for you to come back. The "
                              "BOOT button does the same.")
    return im


def _tour_picker(w, h, what, words):
    """profiles_pick() and profiles_tall() with this console's players."""
    names = ("Sam", "Ada", "Leo")
    im = _picker(w, h, names, "Sam")
    d = ImageDraw.Draw(im)
    p = _bubble_place(0, w, h, _picker_look(d, names, "Sam"), True)
    target = p["cell"] if what == "slot" else \
        (p["px"] - p["pr"], p["py"] - p["pr"], 2 * p["pr"] + 1, 2 * p["pr"] + 1)
    _tour_ring(d, target, w, h)
    _tour_card(d, w, h, target, words)
    return im


def setup_tour_picker(w=W, h=H):
    return _tour_picker(w, h, "slot", "The console starts by asking for your profile. The "
                                      "administrator's asks for the PIN.")


def setup_tour_edit(w=W, h=H):
    return _tour_picker(w, h, "edit", "The pencil renames a player, removes one, and opens their "
                                      "list of games.")


def setup_tour_games(w=W, h=H):
    im, d = blank(w, h)
    d.text((w / 2 - d.textlength("Ada", font=F4) / 2, 8), "Ada", font=F4, fill=TEXT)
    button(d, (w - 72, 4, 64, 24), "Back")
    hint = "Tap to show or hide from launcher"
    d.text((w / 2 - d.textlength(hint, font=F1) / 2, 34), hint, font=F1, fill=MUTED)
    for i, app in enumerate(launcher_order()[0][:min(8, (h - 92) // 29)]):
        y, on = 62 + i * 29, i % 3 != 2
        d.rounded_rectangle([8, y, w - 9, y + 26], 4, fill=SURFACE, outline=OUTLINE)
        d.rounded_rectangle([12, y + 6, 27, y + 21], 3, fill=SUCCESS if on else PANEL, outline=OUTLINE)
        if on:
            d.text((17, y + 9), "v", font=F1, fill=(0, 0, 0))
        d.text((36, y + 7), app.title, font=F2, fill=TEXT)
    row = (8, 62, w - 16, 27)
    _tour_ring(d, row, w, h)
    _tour_card(d, w, h, row, "A player sees the games that are ticked here. Only the administrator "
                             "can change the ticks. A card's games start unticked.")
    return im


def setup_tour_cards(w=W, h=H):
    """The page about games from a card (SetupTour.cpp, TourPage::Cards): the
    administrator's launcher on the page Expansions is on -- the system apps
    start a page of their own -- with the ring round its tile. Every board
    takes card games, so the boards' tour has this page; the PC build and
    Android do not. The registry parser leaves out what is behind
    GUME_CARD_GAMES, so Expansions is put back here from AppRegistry.cpp's
    systemApp() line; `wasm` is never a tile."""
    im, d = blank(w, h)
    tall = h > w
    header = 78 if tall else 48
    d.rectangle([0, 0, w - 1, header - 1], fill=SURFACE)
    launcher_header(d, w, tall, name="Sam", admin=True)
    games, systems = launcher_order()
    key = lambda t: (_rail_key(t) == "#", _rail_key(t), t.upper())
    tiled = [(a.title, a.subtitle, a.icon) for a in systems]
    tiled.append(("Expansions", "Games from a card.", "Expansions"))
    tiled.sort(key=lambda t: key(t[0]))
    cols, rows = (2, 2) if tall else (2, 3)
    per = cols * rows
    fills = (BLUE, GREEN, RED, BLUE) if tall else (BLUE, GREEN, RED)
    shown = tiled[:per]
    launcher_grid(d, w, h, tall, cols, rows, lambda s, c, r: fills[s % len(fills)],
                  tiles=shown, lit={"*"})
    button(d, (8, h - 28, 74, 24), "Prev")
    button(d, (w - 82, h - 28, 74, 24), "Next")
    first = -(-len(games) // per)
    total = first + -(-len(tiled) // per)
    _centred(d, "%d/%d" % (first + 1, total), w // 2, h - 16, F2, TEXT)
    _, _, rects = _tour_launcher(w, h)
    tile = rects["tile"]
    at = [t[0] for t in shown].index("Expansions")
    target = (8 + (at % cols) * (tile[2] + 8), tile[1] + (at // cols) * (tile[3] + 8), tile[2], tile[3])
    _tour_ring(d, target, w, h)
    _tour_card(d, w, h, target, "Expansions lists what a card brought. Its games have a card on their "
                                "tile.")
    return im


def setup_tour_apps(w=W, h=H):
    im, d = blank(w, h)
    _setup_strip(d, w, _say("Tour"))
    d.text((8, 36), _say("After the games in the launcher:"), font=F2, fill=TEXT)
    from app_registry_parser import system_apps
    apps = list(system_apps())      # in the registry's order, as the firmware lists them
    narrow, rows = w < 280, -(-len(apps) // 2)
    card_y = h - 24 - 16
    pitch = min(56, (card_y - 36 - 20) // rows)
    for i, app in enumerate(apps):
        x, y = 8 + (i % 2) * ((w - 8) // 2), 56 + (i // 2) * pitch
        fill = (BLUE, GREEN, RED)[i % 3]
        d.rounded_rectangle([x, y, x + 37, y + 33], 4, fill=fill)
        launcher_icon(d, app.icon, x + 19, y + 17, fill)
        d.text((x + 44, y + (9 if narrow else 1)), app.title,
               font=_fit_font(d, app.title, (w - 8) // 2 - 46), fill=TEXT)
        d.text((x if narrow else x + 44, y + (38 if narrow else 20)), app.subtitle, font=F1, fill=MUTED)
    _tour_buttons(d, (0, card_y, w, 40))
    return im


SETUP_SCREENS = [
    ("setup-welcome", setup_welcome, "First-time setup: welcome"),
    ("setup-orientation", setup_orientation, "First-time setup: which way up"),
    ("setup-name", setup_name, "First-time setup: the administrator's name"),
    ("setup-keys", setup_keys, "First-time setup: a name being typed"),
    ("setup-pin", setup_pin, "First-time setup: the administrator's PIN"),
    ("setup-pad", setup_pad, "First-time setup: choosing four digits"),
    ("setup-pin-again", setup_pin_again, "First-time setup: the same four again"),
    ("setup-keep-pin", setup_keep_pin, "First-time setup: keeping 0000 is a choice"),
    ("setup-leave", setup_leave, "First-time setup: leaving the whole setup asks first"),
    ("setup-wifi", setup_wifi, "First-time setup: Wi-Fi, if you want it"),
    ("setup-timezone", setup_timezone, "First-time setup: the time zone"),
    ("setup-sound", setup_sound, "First-time setup: sound and volume"),
    ("setup-look", setup_look, "First-time setup: brightness, theme and saver"),
    ("setup-players", setup_players, "First-time setup: who will play"),
    ("setup-player", setup_player, "First-time setup: one player"),
    ("setup-games-for", setup_games_for, "First-time setup: whose games"),
    ("setup-games", setup_games, "First-time setup: a player's games, a set at a time"),
    ("setup-game-list", setup_game_list, "First-time setup: a player's games, one by one"),
    ("setup-give", setup_give, "First-time setup: a game from a card that Braino has not signed"),
    ("setup-nearby", setup_nearby, "First-time setup: nearby play"),
    ("setup-name-nearby", setup_name_nearby, "First-time setup: naming the consoles nearby"),
    ("setup-name-nearby-waiting", setup_name_nearby_waiting,
     "First-time setup: naming the consoles nearby, none heard yet"),
    ("setup-privacy", setup_privacy, "First-time setup: what stays on the console"),
    ("setup-tour-tiles", setup_tour_tiles, "The tour: a tile"),
    ("setup-tour-pages", setup_tour_pages, "The tour: the pages and the letters"),
    ("setup-tour-name", setup_tour_name, "The tour: the profile in use"),
    ("setup-tour-lock", setup_tour_lock, "The tour: the padlock and the speaker"),
    ("setup-tour-gear", setup_tour_gear, "The tour: the gear"),
    ("setup-tour-home", setup_tour_home, "The tour: Home"),
    ("setup-tour-picker", setup_tour_picker, "The tour: the player picker"),
    ("setup-tour-edit", setup_tour_edit, "The tour: Edit"),
    ("setup-tour-games", setup_tour_games, "The tour: a player's list of games"),
    ("setup-tour-cards", setup_tour_cards, "The tour: Expansions and games from a card"),
    ("setup-tour-apps", setup_tour_apps, "The tour: the apps that are not games"),
    ("setup-finish", setup_finish, "First-time setup: finished"),
    ("setup-gate", setup_gate, "First-time setup: carrying on behind the PIN"),
]


def _setup_tall(fn):
    return lambda: fn(PW, PH)


SETUP_TALL_SCREENS = [(name, _setup_tall(fn), what) for name, fn, what in [
    ("setup-welcome-tall", setup_welcome, "First-time setup: welcome, Tall layout"),
    ("setup-orientation-tall", setup_orientation, "First-time setup: which way up, Tall layout"),
    ("setup-name-tall", setup_name, "First-time setup: the administrator's name, Tall layout"),
    ("setup-keys-tall", setup_keys, "First-time setup: a name being typed, Tall layout"),
    ("setup-pin-tall", setup_pin, "First-time setup: the administrator's PIN, Tall layout"),
    ("setup-pad-tall", setup_pad, "First-time setup: choosing four digits, Tall layout"),
    ("setup-pin-again-tall", setup_pin_again, "First-time setup: the same four again, Tall layout"),
    ("setup-keep-pin-tall", setup_keep_pin, "First-time setup: keeping 0000 is a choice, Tall layout"),
    ("setup-leave-tall", setup_leave, "First-time setup: leaving the whole setup asks first, Tall layout"),
    ("setup-wifi-tall", setup_wifi, "First-time setup: Wi-Fi, if you want it, Tall layout"),
    ("setup-timezone-tall", setup_timezone, "First-time setup: the time zone, Tall layout"),
    ("setup-sound-tall", setup_sound, "First-time setup: sound and volume, Tall layout"),
    ("setup-look-tall", setup_look, "First-time setup: brightness, theme and saver, Tall layout"),
    ("setup-players-tall", setup_players, "First-time setup: who will play, Tall layout"),
    ("setup-player-tall", setup_player, "First-time setup: one player, Tall layout"),
    ("setup-games-for-tall", setup_games_for, "First-time setup: whose games, Tall layout"),
    ("setup-games-tall", setup_games, "First-time setup: a player's games, a set at a time, Tall layout"),
    ("setup-game-list-tall", setup_game_list, "First-time setup: a player's games, one by one, Tall layout"),
    ("setup-give-tall", setup_give, "First-time setup: a game from a card that Braino has not signed, Tall layout"),
    ("give-card-game-tall", give_card_game, "Profiles: a game from a card that Braino has not signed, Tall layout"),
    ("setup-nearby-tall", setup_nearby, "First-time setup: nearby play, Tall layout"),
    ("setup-name-nearby-tall", setup_name_nearby,
     "First-time setup: naming the consoles nearby, Tall layout"),
    ("setup-name-nearby-waiting-tall", setup_name_nearby_waiting,
     "First-time setup: naming the consoles nearby, none heard yet, Tall layout"),
    ("setup-privacy-tall", setup_privacy, "First-time setup: what stays on the console, Tall layout"),
    ("setup-tour-tiles-tall", setup_tour_tiles, "The tour: a tile, Tall layout"),
    ("setup-tour-pages-tall", setup_tour_pages, "The tour: the pages and the letters, Tall layout"),
    ("setup-tour-name-tall", setup_tour_name, "The tour: the profile in use, Tall layout"),
    ("setup-tour-lock-tall", setup_tour_lock, "The tour: the padlock and the speaker, Tall layout"),
    ("setup-tour-gear-tall", setup_tour_gear, "The tour: the gear, Tall layout"),
    ("setup-tour-home-tall", setup_tour_home, "The tour: Home, Tall layout"),
    ("setup-tour-picker-tall", setup_tour_picker, "The tour: the player picker, Tall layout"),
    ("setup-tour-edit-tall", setup_tour_edit, "The tour: Edit, Tall layout"),
    ("setup-tour-games-tall", setup_tour_games, "The tour: a player's list of games, Tall layout"),
    ("setup-tour-cards-tall", setup_tour_cards, "The tour: Expansions and games from a card, Tall layout"),
    ("setup-tour-apps-tall", setup_tour_apps, "The tour: the apps that are not games, Tall layout"),
    ("setup-finish-tall", setup_finish, "First-time setup: finished, Tall layout"),
    ("setup-gate-tall", setup_gate, "First-time setup: carrying on behind the PIN, Tall layout"),
]]


EXTRA_SCREENS = [
    ("settings-sound-sets", settings_sound_sets,
     "Settings: the set of sounds, on Linux and Android"),
    ("scores-mine", scores_mine, "Scores: this player"),
    ("scores-device", scores_device, "Scores: device best"),
    ("progress-player", progress_player, "Progress: one thing to do, and a word for each subject"),
    ("progress-subject", progress_subject, "Progress: a subject"),
    ("profiles", profiles_pick, "Profiles: choose your profile"),
    ("profiles-admin", profiles_admin, "Profiles: the administrator's picker, with the pencils"),
    ("profiles-guest", profiles_guest, "Profiles: what playing as Guest means"),
    ("profiles-rename", profiles_rename, "Profiles: the name entry for Add / Rename"),
    ("nearby", nearby, "Nearby: who else is playing"),
    ("nearby-pick", nearby_pick, "Nearby: a ready-made name for a console, in one press"),
    ("nearby-pick-tall", nearby_pick_tall, "Nearby: a ready-made name, Tall layout"),
    ("nearby-name", nearby_name, "Nearby: typing a name, on a keyboard made for a d-pad"),
    ("nearby-name-tall", nearby_name_tall, "Nearby: typing a name, Tall layout"),
    ("profiles-rename-typing", profiles_rename_typing, "Profiles: the name entry with a keyboard attached"),
    ("profiles-pin-typing", profiles_pin_typing, "Profiles: the admin PIN with a keyboard attached"),
    ("wifi-password-typing", wifi_password_typing, "Wi-Fi: the password with a keyboard attached"),
    ("wifi-password-typing-tall", wifi_password_typing_tall, "Wi-Fi: the password with a keyboard attached, Tall layout"),
    ("systeminfo-ble", systeminfo_ble, "System Info: what BLE is broadcasting"),
    ("systeminfo-memory", systeminfo_memory, "System Info: heap and CPU"),
    ("systeminfo-battery", systeminfo_battery, "System Info: where the battery went"),
    ("systeminfo-traffic", systeminfo_traffic, "System Info: every request to the internet, kept a month"),
    ("about-traffic", about_traffic, "About: what it asked the internet"),
    ("about-intro", about_intro, "About: the mark, the version, what is inside"),
    ("about-radios", about_radios, "About: what the radios do"),
    ("about-phones", about_phones, "About: phones in the room, where they can join"),
    ("about-cards", about_cards, "About: games from a card, and what one can reach"),
    ("about-password", about_password, "About: where the Wi-Fi password lives"),
    ("about-warranty", about_warranty, "About: no warranty, and the risk accepted"),
    ("about-credits", about_credits, "About: artwork credits"),
    ("about-build", about_build, "About: which build is on the device"),
    ("about-updates", about_updates, "About: whether a newer firmware exists"),
    ("tictactoe", tictactoe, "Tic-Tac-Toe"),
    ("memory", memory, "Memory Match"),
    ("math", math_game, "Math"),
    ("math-words", math_words, "Math: a word problem"),
    ("carry-on", carry_on, "Carry on? -- the question on the way back into a game"),
    ("compatibility", compatibility, "Compatibility -- why this console does not play a game"),
    ("card-no-picture", card_no_picture, "A game from a card -- a picture that could not be had"),
    ("expansions", expansions, "Expansions -- what the card brought, whether each plays here and who signed it"),
    ("give-card-game", give_card_game, "Profiles: asked before a game from a card that Braino has not signed is given"),
    ("search", search, "Search -- type a few letters, open a game from what is found"),
    ("game-splash", game_splash, "A game's splash: its icon, title and subtitle as it opens"),
    ("notice", notice, "A notice: in the title's place in the top bar, over nothing else"),
    ("launcher-nearby", launcher_nearby, "Home screen on a 480x320 panel: this console's tag, and one notice for the consoles that came into range"),
    ("multiply", multiply, "Multiplication"),
    ("time", time_game, "Time"),
    ("whack", whack, "Whack A Mole"),
    ("microku", microku, "Microku"),
    ("shapes", shapes, "Shape & Color"),
    ("shapes-concave", shapes_concave, "Shape & Color: concave against convex"),
    ("counting", counting, "Counting"),
    ("money", money, "Money"),
    ("money-picker", money_picker, "Money: which money the player uses, asked first"),
    ("money-rupee", money_rupee, "Money: rupee notes and coins"),
    ("fractions", fractions, "Fractions"),
    ("fractions-pies", fractions_pies, "Fractions: find the pie, each in a box of its own"),
    ("maze", maze, "Maze"),
    ("sorting", sorting, "Sorting"),
    ("colormix", colormix, "Color Mix"),
    ("slide", slide, "Slide Puzzle"),
    ("oddone", oddone, "Odd One Out"),
    ("oddone-over", oddone_over, "Odd One: the run is over, ranked"),
    ("oddone-choose", oddone_choose, "Odd One: Timed or Practice"),
    ("oddone-chart", oddone_chart, "Odd One: this answer against the fastest"),
    ("oddone-practice", oddone_practice, "Odd One: Practice, answered"),
    ("oddone-marked", oddone_marked, "Odd One: a colour round in Colour-safe, its odd card with a hole"),
    ("shapearith", shapearith, "Shape Arith"),
    ("calendar", calendar, "Calendar"),
    ("numberline", numberline, "Number Line"),
    ("percent", percent, "Percent: read the circle"),
    ("percent-make", percent_make, "Percent: shade the circle"),
    ("grewords", grewords, "GRE Words: pick the meaning"),
    ("grewords-study", grewords_study, "GRE Words: study card"),
    ("dice", dice, "Dice: three dice thrown"),
    ("coinflip", coinflip, "Coin Flip: best of five"),
    ("elements", elements, "Elements: the periodic table"),
    ("elements-card", elements_card, "Elements: one element up close"),
    ("elements-groups", elements_groups, "Elements: the gases lit up"),
    ("elements-picker", elements_picker, "Elements: the groups to light up"),
    ("elements-quiz", elements_quiz, "Elements: find it in the table"),
    ("space", space, "Space: the solar system and the air above us"),
    ("space-answered", space_answered, "Space: the fact after an answer"),
    ("roman", roman, "Roman Numerals: read the numeral"),
    ("roman-write", roman_write, "Roman Numerals: write the number"),
    ("pencilmath", pencil_math, "Pencil Math: a borrow across a 0"),
    ("pencilmath-times", pencil_math_times, "Pencil Math: long multiplication"),
    ("signs", signs_lessons, "Sign ABC: seven lessons, each opened by passing the last"),
    ("signs-teach", signs_teach, "Sign ABC: a lesson shows each new hand first"),
    ("signs-quiz", signs_quiz, "Sign ABC: the lesson quiz, which letter is this hand?"),
    ("signs-find", signs_find, "Sign ABC: the lesson quiz, which hand is this letter?"),
    ("signs-result", signs_result, "Sign ABC: a lesson passed, the next one open"),
    ("circuits", circuits, "Circuits: two bulbs, a path each, powered"),
    ("wordsearch", wordsearch, "Word Search: two words found, one line being dragged"),
    ("wordsearch-picture", wordsearch_picture, "Word Search: ROBIN is found, and there is a robin in each of its boxes"),
    ("wordsearch-choose", wordsearch_choose, "Word Search: with the list, without it, or two players"),
    ("wordsearch-no-list", wordsearch_no_list, "Word Search with no list: two of six words found, and one nobody hid"),
    ("wordsearch-no-list-over", wordsearch_no_list_over, "Word Search with no list: the missed words are lit"),
    ("wordsearch-two", wordsearch_two, "Word Search, two players: player 2 is marking BEAR"),
    ("wordsearch-two-miss", wordsearch_two_miss, "Word Search, two players: a letter too many"),
    ("wordsearch-two-result", wordsearch_result, "Word Search, two players: the result"),
    ("crossword", crossword, "Crossword: one word in, the next being spelled"),
    ("spanish", spanish, "Spanish: what does the word mean?"),
    ("spanish-say", spanish_say, "Spanish: say it in Spanish"),
    ("botany", botany, "Botany: what is the arrow pointing at?"),
    ("botany-eat", botany_eat, "Botany: which part of a potato do we eat?"),

    ("humanbody", humanbody, "Human Body: which organ is lit up?"),
    ("humanbody-bones", humanbody_bones, "Human Body: the skeleton, one bone lit"),
    ("humanbody-steps", humanbody_steps, "Human Body: food's journey, in order"),

    ("bodysystems", bodysystems, "Body Systems: the blood's way, put in order"),
    ("bodysystems-open", bodysystems_open, "Body Systems: a level opens with its system over the body"),
    ("bodysystems-next", bodysystems_message, "Body Systems: tap where the message goes next"),
    ("animals", animals, "Animals: what kind of animal is it?"),
    ("animals-answered", animals_answered, "Animals: the fact after an answer"),
    ("mixbag", mixbag, "Mix Bag: a question from the Space quiz"),
    ("mixbag-answered", mixbag_answered, "Mix Bag: the fact after an answer"),
    ("mixbag-flag", mixbag_flag, "Mix Bag: a question with a picture"),
    ("mixbag-modes", mixbag_modes, "Mix Bag: Practice or Timed"),
    ("mixbag-result", mixbag_result, "Mix Bag: right out of asked in each subject"),
    ("mixbag-days", mixbag_days, "Mix Bag: the last thirty days"),
    ("piano", piano, "Piano: one octave"),
    ("chess", chess, "Chess: legal moves ringed, captures beside the board"),
    ("seabattle", sea_battle, "Sea Battle: hunting the fleet, your sea beside it"),
    ("cursive", cursive, "Cursive: joined-up letters and easy words"),
    ("likho", likho, "Likho: the first letter of Hindi"),
    ("likho-letters", likho_letters, "Likho: pick a letter to write with every matra"),
    ("likho-row", likho_row, "Likho: ka with every matra, a whole row written"),
    ("ludo", ludo, "Ludo: a choice to make, the die beside the board"),
    ("ludo-lobby", ludo_lobby, "Ludo: who sits in each seat"),
    ("ludo-table", ludo_table, "Ludo: inviting consoles in the room"),
    ("backgammon", backgammon, "Backgammon: a checker picked up, where it can go"),
    ("backgammon-lobby", backgammon_lobby, "Backgammon: one console, the computer, or nearby"),
    ("mirabble", mirabble, "Mirabble: tiles laid, and what they will score"),
    ("mirabble-lobby", mirabble_lobby, "Mirabble: one console, the computer, or nearby"),
    ("micropoly", micropoly, "Vepoly: a street's card, Buy or Pass"),
    ("micropoly-lobby", micropoly_lobby, "Vepoly: four seats, Short or Long"),
    ("go", go, "Go: a ghost stone where the finger landed, the panel saying what it takes"),
    ("go-lobby", go_lobby, "Go: rules and level chips, one console, the computer, or nearby"),
    ("chess-lobby", chess_lobby, "Chess: level and colour chips, one console, the computer, or nearby"),
    ("mancala", mancala, "Mancala: the last seed in the store, so it is your turn again"),
    ("mancala-lobby", mancala_lobby, "Mancala: consoles in the room, one inviting you"),
    ("mosaic", mosaic, "Mosaic: tiles picked up, the rows that can take them lit"),
    ("mosaic-tiling", mosaic_tiling, "Mosaic: a full row moving to the wall"),
    ("mosaic-lobby", mosaic_lobby, "Mosaic: the computer, two players here, or a console nearby"),
    ("mosaic-nearby", mosaic_nearby, "Mosaic: against another console in the room"),
    ("mosaic-result", mosaic_result, "Mosaic: the wall, the bonuses and the total"),
]
SCREENS.extend(EXTRA_SCREENS)
SCREENS.extend(PORTRAIT_SCREENS)
SCREENS.extend(SETUP_SCREENS)
SCREENS.extend(SETUP_TALL_SCREENS)


# --- every screen, in every theme ------------------------------------------
#
# THE STILLS ABOVE ARE ALL DARK, AND EIGHT OTHER THEMES SHIP.
#
# Every mock-up in this file is drawn in the Dark palette, because that is what
# the constants at the top hold -- so the other eight were never looked at, and
# the faults they had were exactly the ones nobody sees in a screenshot: a Home
# button drawn white on Classic's white bar, a battery badge in a grey chosen
# for Dark sitting on Silver's silver and Pocket's green, secondary text at
# 1.2:1 on a teal desktop. tools/check_contrast.py measures the palette, but a
# ratio cannot tell you that a glyph is drawn in a colour the palette never
# chose.
#
# So: `python tools/gen_screens.py --themes` re-renders a representative set of
# screens in each of the palettes and writes one contact sheet per theme
# to docs/theme-sheets/. Look at them. They are the only place a chrome colour
# that ignores the theme shows up before the device does.

THEME_SHEET_SCREENS = (
    "launcher-wide",        # tiles, header, the badge row
    "launcher-tall",        # PORTRAIT: a different header and a 2x2 grid
    "launcher-tall-dense",  # PORTRAIT on the 4-inch board: the 3x3 grid
    "about-intro",          # a card of body text, the mark
    "about-cards",          # body text in two inks on the surface
    "expansions",           # rows on the panel fill; a yes, a no and a wait in colour
    # EVERY Settings tab, not just the first. They are four different layouts
    # -- toggles, a slider, a PIN pad -- and only Device was ever looked at.
    "settings-device",      # controls on a card
    "settings-power",       # rows that go inert, so two ink weights at once
    "settings-sound",       # a slider and its track
    "settings-admin",       # destructive actions, the error colour
    "settings-pin",         # a keypad and its dots
    "profiles-look-console", # muted "the console's" in boxes on the surface
    "setup-welcome",        # the mark and a strip of its own
    "setup-games",          # three states of one button, told apart by colour
    "setup-tour-gear",      # the tour's ring on the launcher header
    "setup-tour-apps",      # every app icon, on the three tile colours
    "systeminfo-memory",    # dense rows, meters, muted labels
    "scores-mine",          # a list with values
    "math",                 # a game: big text and answer buttons
    "pencilmath",           # a game drawn on squared paper in the theme's colours
    "trace",                # a game with its own canvas colours
    "wakelock",             # chrome on the bare ground
)


def _palette_rgb(value):
    """RGB565 as the panel expands it, which is what the eye sees."""
    r, g, b = (value >> 11) & 0x1F, (value >> 5) & 0x3F, value & 0x1F
    return ((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2))


# Every name apply_theme() sets, for a still drawn in a theme of its own to
# put back.
THEME_NAMES = ("BG", "SURFACE", "PANEL", "TEXT", "MUTED", "OUTLINE", "SUCCESS", "ERROR", "WARN",
               "BAR", "BAR_TEXT", "BLUE", "GREEN", "RED", "ACCENT", "RADIUS")


def apply_theme(palette):
    """Point every colour in this file at one row of Ui.cpp's PALETTES.

    Read from the firmware's own table rather than restated here -- the whole
    value of the sheet is that it shows what the device will draw.
    """
    global BG, SURFACE, PANEL, TEXT, MUTED, OUTLINE, SUCCESS, ERROR, WARN
    global BAR, BAR_TEXT, BLUE, GREEN, RED, ACCENT, RADIUS
    BG = _palette_rgb(palette["bg"])
    SURFACE = _palette_rgb(palette["surface"])
    PANEL = _palette_rgb(palette["panel"])
    TEXT = _palette_rgb(palette["text"])
    MUTED = _palette_rgb(palette["muted"])
    OUTLINE = _palette_rgb(palette["outline"])
    SUCCESS = _palette_rgb(palette["success"])
    ERROR = _palette_rgb(palette["error"])
    WARN = _palette_rgb(palette["warning"])
    BAR = _palette_rgb(palette["bar"])
    BAR_TEXT = _palette_rgb(palette["barText"])
    BLUE, GREEN, RED = (_palette_rgb(t) for t in palette["tile"])
    ACCENT = _palette_rgb(palette["accent"])
    RADIUS = palette["radius"]


def theme_sheets():
    """One contact sheet per theme, into docs/theme-sheets/."""
    sys.path.insert(0, str(Path(__file__).parent))
    from check_contrast import parse_palettes, CVD, CVD_SAFE_THEMES, simulate
    out = ROOT / "docs" / "theme-sheets"
    out.mkdir(parents=True, exist_ok=True)
    by_name = {name: fn for name, fn, _ in SCREENS}
    for palette in parse_palettes():
        apply_theme(palette)
        shots = []
        for name in THEME_SHEET_SCREENS:
            if name in by_name:
                shots.append((name, by_name[name]()))
        cols = 4
        cw = max(s.width for _, s in shots) + 10
        ch = max(s.height for _, s in shots) + 26
        rows = (len(shots) + cols - 1) // cols
        sheet = Image.new("RGB", (cols * cw + 10, rows * ch + 30), (26, 26, 30))
        draw = ImageDraw.Draw(sheet)
        draw.text((12, 8), "%s  --  %d screens" % (palette["name"], len(shots)),
                  font=F2, fill=(240, 240, 240))
        for i, (name, shot) in enumerate(shots):
            x, y = 10 + (i % cols) * cw, 30 + (i // cols) * ch
            draw.text((x, y), name, font=F1, fill=(170, 170, 175))
            sheet.paste(shot, (x, y + 14))
        path = out / ("%s.png" % palette["name"].lower().replace(" ", "-"))
        save_png(sheet, path)
        print("  %s" % path.name)
        # A theme that promises to work for colour-blind players is also
        # written as each of them sees it, through the same simulation
        # check_contrast.py measures with, so the promise can be LOOKED at:
        # are right and wrong, and the three tiles, still three things?
        if palette["name"] in CVD_SAFE_THEMES:
            for kind in CVD:
                cache = {}
                seen = sheet.copy()
                seen.putdata([cache[px] if px in cache
                              else cache.setdefault(px, simulate(px, kind))
                              for px in sheet.getdata()])
                sim_path = path.with_name("%s-%s.png" % (path.stem, kind))
                save_png(seen, sim_path)
                print("  %s" % sim_path.name)
    # No restore: this only ever runs as its own invocation, and leaving the
    # last theme in the globals cannot reach the ordinary stills.
    print("wrote %d theme sheets to %s" % (len(parse_palettes()), out))


# ---- The d-pad selector's ring, in every theme ---------------------------
#
# `python tools/gen_screens.py --rings` writes docs/theme-sheets/selector-rings.png:
# for every palette, the ring as engine/AppRuntimeSelector.cpp paints it on
# two launcher tiles holding art in the theme's own hues, a plain button, a primary (accent) button,
# the top bar's padlock, the launcher header's padlock and the button there
# with the player's name -- each beside the
# same control unselected. The colours come from RING_* below, which RESTATE
# src/ui/RingColour.h (pick(), keyline(), forControl(), forGlyph()); change
# both. test/host/ring_colour_test.cpp is what holds the floors; this is for
# looking at.

RING_FLOOR, RING_PREFER, RING_SOFT = 3.0, 4.5, 1.5
TFT_DARKGREY = 0x7BEF


def _ring_contrast(a, b):
    sys.path.insert(0, str(Path(__file__).parent))
    from check_contrast import ratio, rgb565_to_rgb
    return ratio(rgb565_to_rgb(a), rgb565_to_rgb(b))


def _ring_score(c, must, soft):
    worst = 21.0
    for m in must:
        worst = min(worst, _ring_contrast(c, m))
    for m in soft:
        worst = min(worst, _ring_contrast(c, m) * (RING_FLOOR / RING_SOFT))
    return worst


def _ring_mix(c, to, step):
    out = 0
    for shift, mask in ((11, 0x1F), (5, 0x3F), (0, 0x1F)):
        a, b = (c >> shift) & mask, (to >> shift) & mask
        out |= ((a + int((b - a) * step / 4)) & mask) << shift   # C++ truncates the quotient towards zero
    return out


def _ring_best(cands, must, soft):
    best, score = cands[0], -1.0
    for c in cands:
        sc = _ring_score(c, must, soft)
        if sc > score:
            best, score = c, sc
    return best, score


def ring_pick(p, must, soft):
    hues = [p["accent"], p["warning"], p["success"], p["error"]]
    for c in hues:
        if _ring_score(c, must, soft) >= RING_PREFER:
            return c
    theme = hues + [p["text"], p["barText"], p["bg"]]
    ring, sc = _ring_best(theme, must, soft)
    if sc >= RING_FLOOR:
        return ring
    steps = [_ring_mix(c, to, k) for c in hues for k in (1, 2, 3) for to in (0xFFFF, 0x0000)]
    step, step_sc = _ring_best(steps, must, soft)
    if step_sc >= RING_FLOOR:
        return step
    bw, bw_sc = _ring_best([0xFFFF, 0x0000], must, soft)
    if bw_sc >= sc and bw_sc >= step_sc:
        return bw
    return ring if sc >= step_sc else step


def ring_keyline(p, ring, fill, ring_on_fill):
    def key_score(k):
        to_ring = _ring_contrast(k, ring)
        return to_ring if ring_on_fill else min(to_ring, _ring_contrast(k, fill))
    best, sc = p["bg"], -1.0
    for k in (p["bg"], p["text"]):
        if key_score(k) > sc:
            best, sc = k, key_score(k)
    if sc >= RING_FLOOR:
        return best
    for k in (0x0000, 0xFFFF):
        if key_score(k) > sc:
            best, sc = k, key_score(k)
    return best


def ring_for_control(p, fill, outline):
    ring = ring_pick(p, [fill, p["bg"], p["surface"]], [outline])
    if _ring_score(ring, [fill, p["bg"], p["surface"]], []) < RING_FLOOR:
        ring = ring_pick(p, [p["bg"], p["surface"]], [outline])
    on_fill = _ring_contrast(ring, fill) >= RING_FLOOR
    return ring, ring_keyline(p, ring, fill, on_fill)


def ring_for_glyph(p, ground, ink):
    return ring_pick(p, [ground], [ink])


def _ring_on_control(d, r, radius, ring, key):
    """AppRuntimeSelector.cpp's Inside ring: the outline and the row in, then
    the keyline two pixels in."""
    x, y, w, h = r
    for off, col in ((0, ring), (1, ring), (2, key)):
        d.rounded_rectangle([x + off, y + off, x + w - 1 - off, y + h - 1 - off],
                            max(0, radius - off), outline=_palette_rgb(col))


def _ring_around(d, r, ring, radius=4):
    """Round a header glyph, in the gap the header leaves: square in a square
    theme, corners of 4 plus the gap in a rounded one (headerTarget()). The
    player's name is a button, and its ring takes the button's own corners."""
    x, y, w, h = r
    for off in (1, 2):
        d.rounded_rectangle([x - off, y - off, x + w - 1 + off, y + h - 1 + off],
                            (radius + off) if RADIUS > 0 else 0, outline=_palette_rgb(ring))


def _ring_button(d, r, fill565, outline565, label, primary):
    x, y, w, h = r
    fill = _palette_rgb(fill565)
    d.rounded_rectangle([x + 2, y + 3, x + w + 1, y + h + 2], RADIUS, fill=shade(BG, 45))
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], RADIUS, fill=fill)
    d.line([(x + 4, y + 1), (x + w - 5, y + 1)], fill=shade(fill, 138))
    d.line([(x + 4, y + h - 2), (x + w - 5, y + h - 2)], fill=shade(fill, 68))
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], RADIUS, outline=_palette_rgb(outline565))
    ink = on_fill(fill) if primary else TEXT
    tw = d.textlength(label, font=F2)
    d.text((x + (w - tw) / 2, y + h / 2 - F2.size / 2 - 1), label, font=F2, fill=ink)



def ring_sheet():
    """docs/theme-sheets/selector-rings.png: see the block comment above."""
    sys.path.insert(0, str(Path(__file__).parent))
    from check_contrast import parse_palettes
    palettes = parse_palettes()
    row_h, row_w = 84, 1420
    scale = 2
    sheet = Image.new("RGB", (row_w, 30 + row_h * len(palettes)), (26, 26, 30))
    sd = ImageDraw.Draw(sheet)
    sd.text((10, 8), "The d-pad selector's ring in every theme -- each control "
            "unselected, then selected", font=F2, fill=(240, 240, 240))
    for i, p in enumerate(palettes):
        apply_theme(p)
        img = Image.new("RGB", (row_w // scale, (row_h - 4) // scale), BG)
        d = ImageDraw.Draw(img)
        d.text((4, 2), p["name"], font=F1, fill=TEXT)
        x = 4
        # Two tiles (the fill that shares the ring's colour family is the
        # interesting one), a plain button, a primary button.
        controls = [
            ("tile", p["tile"][0], TFT_DARKGREY, "Math"),
            ("tile", p["tile"][2], TFT_DARKGREY, "Money"),
            ("button", p["panel"], p["outline"], "Next"),
            ("primary", p["accent"], p["outline"], "Join"),
        ]
        y = 13
        for kind, fill, outline, label in controls:
            for selected in (False, True):
                if kind == "tile":
                    r = (x, y, 46, 24)
                    _ring_tile_small(d, r, fill, label)
                else:
                    r = (x, y + 2, 44, 20)
                    _ring_button(d, r, fill, outline, label, kind == "primary")
                if selected:
                    ring, key = ring_for_control(p, fill, outline)
                    _ring_on_control(d, r, RADIUS, ring, key)
                x += r[2] + 8
            x += 4
        # The top bar's padlock, then the launcher header's.
        for ground, ink in ((p["bar"], p["barText"]), (p["surface"], p["text"])):
            for selected in (False, True):
                d.rectangle([x, y - 2, x + 30, y + 26], fill=_palette_rgb(ground))
                gr = (x + 6, y + 3, CONTROL_H, CONTROL_H)
                slot_sign(d, "padlock", gr, _palette_rgb(ground), _palette_rgb(ink))
                if selected:
                    _ring_around(d, gr, ring_for_glyph(p, ground, ink))
                x += 34
            x += 4
        # The button with the player's name, in the launcher's header.
        for selected in (False, True):
            d.rectangle([x, y - 2, x + 56, y + 26], fill=SURFACE)
            box = name_button(d, "Ava", (x + 6, y + 3, 60, CONTROL_H))
            if selected:
                _ring_around(d, box, ring_for_glyph(p, p["surface"], p["muted"]), min(RADIUS, CONTROL_H // 3))
            x += 60
        big = img.resize((img.width * scale, img.height * scale), Image.NEAREST)
        sheet.paste(big, (0, 30 + i * row_h))
    out = ROOT / "docs" / "theme-sheets" / "selector-rings.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    save_png(sheet, out)
    print("wrote %s" % out)


def _ring_tile_small(d, r, fill565, label):
    """A launcher tile at the size the sheet has room for: the fill, the
    bevel, the dark-grey outline and a label in onFill() ink. The icon is
    stood in for by two blocks in the theme's own hues, which is the case the
    ring has to survive: art drawn in the colour the ring may come out."""
    x, y, w, h = r
    fill = _palette_rgb(fill565)
    d.rounded_rectangle([x + 2, y + 3, x + w + 1, y + h + 2], RADIUS, fill=shade(BG, 45))
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], RADIUS, fill=fill)
    d.line([(x + 4, y + 1), (x + w - 5, y + 1)], fill=shade(fill, 138))
    d.line([(x + 4, y + h - 2), (x + w - 5, y + h - 2)], fill=shade(fill, 68))
    d.rounded_rectangle([x, y, x + w - 1, y + h - 1], RADIUS, outline=_palette_rgb(TFT_DARKGREY))
    d.rectangle([x + 5, y + 4, x + 14, y + 12], fill=WARN)
    d.rectangle([x + 16, y + 4, x + 25, y + 12], fill=ACCENT)
    d.rectangle([x + 27, y + 4, x + 36, y + 12], fill=TEXT)
    tw = d.textlength(label, font=F1)
    d.text((x + (w - tw) / 2, y + h - 11), label, font=F1, fill=on_fill(fill))


def main() -> None:
    if "--themes" in sys.argv:
        theme_sheets()
        return
    if "--rings" in sys.argv:
        ring_sheet()
        return
    OUT.mkdir(parents=True, exist_ok=True)
    print("map-n-flag: %s" % MNF_TOOLS.parent)
    if PIL.__version__ != MADE_WITH_PILLOW:
        print("WARNING: Pillow %s; the pictures were made with %s, and a different "
              "Pillow can change bytes that look the same" % (PIL.__version__, MADE_WITH_PILLOW))
    for name, fn, _desc in SCREENS:
        img = fn()
        save_png(img.resize((img.width * 2, img.height * 2), Image.NEAREST), OUT / f"{name}.png")
        print(f"  {name}.png  {img.width}x{img.height}")
    print(f"wrote {len(SCREENS)} screens to {OUT}")


if __name__ == "__main__":
    main()
