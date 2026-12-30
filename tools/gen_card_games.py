#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The pictures on the site's page about games from a card (cardgames.html).

    python tools/gen_card_games.py

Writes into site/assets/:

    cards-play.gif     a card goes into a console, its game appears on the
                       home screen, and the game is played
    cards-play.png     its last frame, for readers who ask for reduced motion
    cards-home.png     the administrator's home screen, with the card's game
    cards-give.png     the administrator ticks the game in a player's list
    cards-list.png     Expansions, with what the card brought

The console's screens are tools/gen_screens.py's own -- the launcher, the
splash, Expansions, a player's games list -- with the two things it leaves
out because they exist only in an image that runs card games: the little card
on a card game's tile (src/wasm/SdMark.h), and the game.
The game is read off its source, wasm/tapsquare/tapsquare.c: same colours,
same places, same words. Change that file's screen and change this one.

The titles come from each shipped game's game.txt. As everywhere on the site,
no animation may show the number 13, in its text or its timing.

Watch the GIF after regenerating. Nothing else will say a square was tapped
beside itself.
"""

import os
import sys
from pathlib import Path
from types import SimpleNamespace

from PIL import Image, ImageDraw

import gen_gameplay as gg          # records every string gen_screens draws
import gen_screens as gs
import gen_site_anims as anim
import gif_timing
from pack_card_games import read_listing, samples

OUT = Path(anim.OUT)
GAME = next(read_listing(folder / "game.txt") for folder, _, ships in samples()
            if ships and folder.name == "tapsquare")
TILE = (GAME["title"], GAME["subtitle"], "Dice")   # WasmShelf gives every card game the die
LEFT_OUT = {"State Flags", "State Maps", "Mix Bag", "Body Systems"}   # dimmed on an ESP32 board

# The picture, in output pixels: the console on the left, the steps and the
# card on the right. The screen is the panel's 320x240, doubled.
SIZE = (960, 540)
SCREEN = (34, 30)
CASE = (14, 12, 694, 528)
STEPS = (("Put the", "card in"), ("Its game", "appears"), ("Play it",))


# ---------------------------------------------------------------- the console

def sd_mark(d, x, y, ink, ground):
    """SdMark::draw(), the card on a card game's tile."""
    w, h, cut = 9, 12, 3
    r, b = x + w - 1, y + h - 1
    d.polygon([(x, y), (r - cut, y), (r, y + cut), (r, b), (x, b)],
              fill=ink, outline=ink)
    for cx in range(x + 2, r - 1, 2):
        d.line([(cx, y + 2), (cx, y + 4)], fill=ground)


def contrast(a, b):
    lin = lambda v: v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4
    a, b = sorted((lin(a / 255) + .05, lin(b / 255) + .05))
    return b / a


def dim_tile(im, box, text_x):
    """A game this console does not play: its tile in greys alone, as
    src/ui/GreyRenderer.h draws it -- the icon brought towards the ground and
    the words in the faintest grey that reads there."""
    grey = im.crop(box).convert("L")
    w, h = grey.size
    px, under = grey.load(), grey.getpixel((w - 4, h // 2))
    ink = next(v for v in range(under, 256) if contrast(v, under) >= 4.5)
    for top, foot in ((2, h // 2), (h // 2, h - 2)):      # the title, the subtitle
        most = max(px[x, y] for y in range(top, foot) for x in range(text_x, w - 2))
        for y in range(top, foot):
            for x in range(2, w - 2):
                if x >= text_x:
                    px[x, y] = under + (px[x, y] - under) * (ink - under) // max(1, most - under)
                else:
                    px[x, y] = under + int((px[x, y] - under) * .65)
    im.paste(grey.convert("RGB"), box[:2])


def home_screen(card_in, game_here, note=None):
    """The administrator's home screen, on the page the card's game joins.
    Returns the picture and the middle of the game's tile."""
    w, h, cols, rows = gs.W, gs.H, 2, 3
    per = cols * rows
    games, systems = gs.launcher_order()
    tiles = [(a.title, a.subtitle, a.icon) for a in games]
    key = lambda t: (gs._rail_key(t[0]) == "#", gs._rail_key(t[0]), t[0].upper())
    with_card = sorted(tiles + [TILE], key=key)
    page = with_card.index(TILE) // per
    at = with_card.index(TILE) % per
    shown = with_card if game_here else tiles
    now = shown[page * per:(page + 1) * per]

    im, d = gs.blank()
    d.rectangle([0, 0, w - 1, 47], fill=gs.SURFACE)
    gs.launcher_header(d, w, False, name="Admin", admin=True, card=card_in)

    cycle = (gs.BLUE, gs.GREEN, gs.RED)
    fill = lambda s, c=0, r=0: gs.PANEL if now[s][0] in LEFT_OUT else cycle[s % 3]
    gs.launcher_grid(d, w, h, False, cols, rows, fill, tiles=now,
                     lit={gs._rail_key(t[0]) for t in now})
    rail_w = gs.draw_rail(ImageDraw.Draw(Image.new("RGB", (w, h))), w, h, False, set())
    tw = (w - (rail_w + 4) - 8 * (cols + 1)) // cols
    th = (h - 48 - 32 - 8 * (rows + 1)) // rows
    x, y = 8 + (at % cols) * (tw + 8), 56 + (at // cols) * (th + 8)
    for i, tile in enumerate(now):
        if tile[0] in LEFT_OUT:
            tx, ty = 8 + (i % cols) * (tw + 8), 56 + (i // cols) * (th + 8)
            dim_tile(im, (tx, ty, tx + tw, ty + th), int(tw * .34))
    if game_here:
        sd_mark(d, x + tw - 9 - 5, y + 5, gs.on_fill(fill(at)), fill(at))

    gs.button(d, (8, h - 28, 74, 24), "Prev")
    gs.button(d, (w - 82, h - 28, 74, 24), "Next")
    # Expansions is a system app too in an image that runs card games.
    pages = -(-len(shown) // per) + -(-(len(systems) + 1) // per)
    label = "%d/%d" % (page + 1, pages)
    if note:   # in the page number's place, between Prev and Next (NoticePlace.h)
        gs.notice_box(d, (88, h - 30, w - 176, 28), note)
    else:
        d.text((w / 2 - d.textlength(label, font=gs.F2) / 2, h - 23), label, font=gs.F2, fill=gs.TEXT)
    return im, (x + tw // 2, y + th // 2)


def rgb565(v):
    return ((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31)


BG, PANEL, INK, MUTED, ACCENT, GOOD = map(rgb565, (0x1082, 0x2965, 0xFFFF, 0x9CF3, 0xFD20, 0x2E8B))
AREA_Y, AREA_H, HEADER_H = 30, 210, 24
SIDE = AREA_H // 4


def play_menu():
    """draw_card() in its MENU state. Returns the middle of Start too."""
    im, d = gs.blank()
    gs.topbar(d, GAME["title"])
    d.rectangle([0, AREA_Y, gs.W, gs.H], fill=BG)
    top = AREA_Y + AREA_H // 6
    for dy, words, font, ink in ((0, GAME["title"], gs.F2, INK),
                                 (24, "Tap the square as often as you can.", gs.F1, MUTED),
                                 (44, "Best 0", gs.F2, ACCENT)):
        gs._centred(d, words, gs.W // 2, top + dy + (8 if font is gs.F2 else 4), font, ink)
    x, y, w, h = gs.W // 4, AREA_Y + AREA_H - 36 - AREA_H // 8, gs.W // 2, 36
    d.rectangle([x, y, x + w - 1, y + h - 1], fill=ACCENT, outline=INK)
    gs._centred(d, "Start", x + w // 2, y + h // 2, gs.F2, (0, 0, 0))
    return im, (x + w // 2, y + h // 2)


def playing(score, seconds, square):
    im, d = gs.blank()
    gs.topbar(d, GAME["title"])
    d.rectangle([0, AREA_Y, gs.W, gs.H], fill=BG)
    d.rectangle([0, AREA_Y, gs.W, AREA_Y + HEADER_H - 1], fill=PANEL)
    d.text((6, AREA_Y + 4), "Score %d" % score, font=gs.F2, fill=INK)
    t = "Time %d" % seconds
    d.text((gs.W - 6 - d.textlength(t, font=gs.F2), AREA_Y + 4), t, font=gs.F2, fill=INK)
    x, y = square[0], AREA_Y + square[1]
    d.rectangle([x, y, x + SIDE - 1, y + SIDE - 1], fill=GOOD, outline=INK)
    return im, (x + SIDE // 2, y + SIDE // 2)


# ---------------------------------------------------------------- the picture

def card_art():
    """anim.sdcard(), lying down with its contacts towards the console."""
    c = anim.Canvas()
    anim.sdcard(c, (100, 100), w=112, h=148)
    c.rrect((56, 108, 144, 162), 6, anim.YELLOW)
    s = anim.S
    return c.image.crop((42 * s, 24 * s, 158 * s, 176 * s)).transpose(Image.ROTATE_90)


def compose(screen, step, card):
    """One frame. card: 0 is out on the right, 1 is in. step: the one lit,
    or None for all three (the last frame, which is also the still)."""
    c = anim.Canvas()
    s = anim.S
    art = compose.card = getattr(compose, "card", None) or card_art()
    x = anim.lerp(778, 584, card)
    c.image.paste(art, (round(x * s), round(398 * s)))
    c.rrect(CASE, 26, anim.over(anim.FG, anim.BG, .10), anim.over(anim.FG, anim.BG, .30), 2)
    c.rrect((SCREEN[0] - 5, SCREEN[1] - 5, SCREEN[0] + 645, SCREEN[1] + 485), 8, (0, 0, 0))
    y = 40
    for i, lines in enumerate(STEPS):
        lit = step is None or i == step
        c.circle((736, y + 20), 21, anim.YELLOW if lit else anim.LINE)
        c.text((736, y + 20), str(i + 1), 25, anim.INK if lit else anim.MUTED, True)
        for line in lines:
            c.text((768, y + 20), line, 39, anim.FG if lit else anim.fade(anim.FG, .34), True, anchor="lm")
            y += 45
        y += 28
    im = c.done()
    im.paste(screen.resize((640, 480), Image.NEAREST), SCREEN)
    return im


def story():
    """[(frame, milliseconds)]"""
    out = []
    add = lambda screen, step, card, ms: out.append((compose(screen, step, card), ms))

    empty, _ = home_screen(False, False)
    add(empty, 0, 0, 1000)
    for i in range(1, 13):
        add(empty, 0, anim.ease(i / 12), 60)
    add(empty, 0, 1, 400)
    add(home_screen(False, False, "Reading the card...")[0], 0, 1, 1000)
    here, tile = home_screen(True, True, "1 game from the card.")
    add(here, 1, 1, 1700)
    here, tile = home_screen(True, True)
    add(here, 1, 1, 700)

    def touch(before, after, xy, step, hold):
        add(gg.finger(before, xy, "hover"), step, 1, 180)
        add(gg.finger(before, xy, "press"), step, 1, 200)
        add(gg.finger(after, xy, "lift"), step, 1, 140)
        add(after, step, 1, hold)

    app = SimpleNamespace(title=GAME["title"], subtitle=GAME["subtitle"], icon=TILE[2], index=0,
                          version=int(GAME.get("version", 0)))
    touch(here, gs.game_splash(app, .05), tile, 2, 140)
    for k in (.3, .55, .8, 1):
        add(gs.game_splash(app, k), 2, 1, 260)
    menu, start = play_menu()
    add(menu, 2, 1, 1000)
    squares = [(214, 44), (40, 120), (150, 84), (250, 140), (92, 40), (176, 146), (60, 70), (226, 92)]
    clock = [20, 19, 19, 18, 17, 17, 16, 16]
    now, middle = playing(0, clock[0], squares[0])
    touch(menu, now, start, 2, 420)
    for hit in range(1, len(squares)):
        after, then = playing(hit, clock[hit], squares[hit])
        touch(now, after, middle, 2, 260)
        now, middle = after, then
    add(now, None, 1, 2600)
    return out


def write_gif(name, frames):
    images = [im for im, _ in frames]
    picks = images[::max(1, len(images) // 14)] + [images[-1]]
    # A row for the game's own colours, or its orange is rounded to the
    # yellow the rest of the picture is full of.
    strip = Image.new("RGB", (SIZE[0], SIZE[1] * len(picks) + 160))
    for i, ink in enumerate((ACCENT, GOOD, PANEL, MUTED)):
        strip.paste(ink, (240 * i, SIZE[1] * len(picks), 240 * (i + 1), strip.height))
    for i, im in enumerate(picks):
        strip.paste(im, (0, SIZE[1] * i))
    palette = strip.quantize(colors=160, method=Image.Quantize.MEDIANCUT)
    gif = [im.quantize(palette=palette, dither=Image.Dither.NONE) for im in images]
    gif, holds = gif_timing.prepare(gif, [ms for _, ms in frames])
    path = OUT / (name + ".gif")
    gif[0].save(path, save_all=True, append_images=gif[1:], loop=0, duration=holds,
                disposal=1, optimize=False)
    gif_timing.check(str(path))
    return path


def write_png(name, im):
    path = OUT / (name + ".png")
    im.quantize(colors=128, dither=Image.Dither.NONE).save(path, optimize=True)
    return path


def main():
    anim.W, anim.H = SIZE
    gg._DRAWN.clear()
    frames = story()
    drawn = set(gg._DRAWN) | set(anim.DRAWN)
    bad = sorted(t for t in drawn if any(f in t for f in gg.FORBIDDEN))
    if bad:
        sys.exit("gen_card_games.py: draws %s -- no animation may show 13" % ", ".join(map(repr, bad)))

    double = lambda im: im.resize((im.width * 2, im.height * 2), Image.NEAREST)
    listed = tuple((read_listing(f / "game.txt")["title"], True) for f, _, ships in samples() if ships)
    # The end of a player's list: the system apps a player may be given, then
    # what the card brought (AppRegistry.cpp, playerChoosableAt()).
    rows = (("About", 1), ("Nearby", 0), ("Expansions", 0), (GAME["title"], 1))
    paths = [write_gif("cards-play", frames), write_png("cards-play", frames[-1][0]),
             write_png("cards-home", double(home_screen(True, True)[0])),
             write_png("cards-list", double(gs.expansions(listed))),
             write_png("cards-give", double(gs.profiles_games(rows, "12/12")))]
    for p in paths:
        print("%-18s %5d KB" % (p.name, os.path.getsize(p) // 1024))


if __name__ == "__main__":
    main()
