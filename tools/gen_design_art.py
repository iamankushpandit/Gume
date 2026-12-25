#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The diagrams of docs/DESIGN.md, written to docs/design/*.svg.

One script, so that they share their colours, their type and their arrows.
Each has a ground of its own: GitHub shows the page on white or on black, and
the site on black.

    python tools/gen_design_art.py
"""

import os

from check_licenses import header_for

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "docs", "design")
W = 860
YELLOW, PINK, TEAL, BLUE, GREEN, ORANGE, GREY = (
    "#ffd60a", "#d8336e", "#0e8c86", "#3a47d5", "#1f8a4c", "#c2560c", "#3a3d46")


def esc(t):
    return t.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


class Art:
    def __init__(self, h, title):
        self.h, self.title, self.parts = h, title, []

    def text(self, x, y, t, size=16, fill="#fff", weight=400, anchor="middle"):
        self.parts.append('<text x="%g" y="%g" font-size="%g" fill="%s" font-weight="%d" text-anchor="%s">%s</text>'
                          % (x, y, size, fill, weight, anchor, esc(t)))

    def box(self, x, y, w, h, title, lines=(), fill=GREY, ink="#fff", size=17):
        self.parts.append('<rect x="%g" y="%g" width="%g" height="%g" rx="12" fill="%s"/>' % (x, y, w, h, fill))
        total = size + 19 * len(lines)
        top = y + (h - total) / 2 + size - 2
        self.text(x + w / 2, top, title, size, ink, 700)
        for i, line in enumerate(lines):
            self.text(x + w / 2, top + 20 + 19 * i, line, 14, ink)

    def band(self, y, h, label):
        self.parts.append('<rect x="16" y="%g" width="%g" height="%g" rx="16" fill="#191b22"/>' % (y, W - 32, h))
        self.text(32, y + 24, label, 14, "#aab0bd", 600, "start")

    def arrow(self, x1, y1, x2, y2, both=False, label=None):
        self.parts.append('<path d="M%g %g L%g %g" stroke="#cfd3dc" stroke-width="2.5" fill="none" marker-end="url(#a)"%s/>'
                          % (x1, y1, x2, y2, ' marker-start="url(#a)"' if both else ""))
        if label:
            self.text((x1 + x2) / 2, (y1 + y2) / 2 - 9, label, 14, "#ffe98a")

    def save(self, name):
        head = header_for(".svg").rstrip("\n")
        svg = ('%s\n<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" role="img" aria-label="%s" '
               'font-family="Segoe UI, Helvetica, Arial, sans-serif">\n<title>%s</title>\n'
               '<defs><marker id="a" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="7" markerHeight="7" '
               'orient="auto-start-reverse"><path d="M0 0 L10 5 L0 10 z" fill="#cfd3dc"/></marker></defs>\n'
               '<rect width="%d" height="%d" rx="18" fill="#0f1015"/>\n%s\n</svg>\n'
               % (head, W, self.h, esc(self.title), esc(self.title), W, self.h, "\n".join(self.parts)))
        os.makedirs(OUT, exist_ok=True)
        with open(os.path.join(OUT, name + ".svg"), "w", encoding="utf-8", newline="\n") as f:
            f.write(svg)


def row(art, y, h, items, fill, x0=32, gap=12, ink="#fff"):
    w = (W - 2 * x0 - gap * (len(items) - 1)) / len(items)
    for i, item in enumerate(items):
        title, lines = item[0], item[1:]
        art.box(x0 + i * (w + gap), y, w, h, title, lines, fill if isinstance(fill, str) else fill[i], ink)
    return w


def layers():
    a = Art(700, "The layers of Braino, from the games down to the devices")
    a.band(16, 122, "What a player sees")
    row(a, 50, 74, [("53 games", "write once, run anywhere"), ("System screens", "settings, profiles, scores"),
                    ("Games from a card", "WebAssembly, sandboxed")], PINK)
    a.arrow(W / 2, 140, W / 2, 162)
    a.box(32, 166, W - 64, 52, "AppContext: the only door a game has", (), YELLOW, "#14151a", 19)
    a.arrow(W / 2, 220, W / 2, 242)
    a.band(246, 122, "The engine, the same on every device")
    row(a, 280, 74, [("Runtime", "one loop, 20 ms"), ("Courses", "levels that follow you"),
                     ("Drawing", "320x240, scaled"), ("Nearby", "two consoles, one game")], BLUE)
    a.arrow(W / 2, 370, W / 2, 392)
    a.band(396, 104, "Interfaces: questions with one answer per platform")
    row(a, 430, 56, [("Screen",), ("Input",), ("Sound",), ("Power",), ("Storage",), ("Radio",), ("Art",)], TEAL, gap=8)
    a.arrow(W / 2, 502, W / 2, 524)
    a.band(528, 156, "The answers, and the devices they run on")
    row(a, 562, 108, [("ESP32", "Arduino, FreeRTOS", "touchscreen boards", "the Attaky deck"),
                      ("Linux", "SDL2, Buildroot", "Raspberry Pi on a TV", "Anbernic RG40XX V"),
                      ("Android", "NDK, experimental", "tablets", "Meta Portal+")], GREEN)
    a.save("layers")


def once():
    a = Art(520, "One source, three tool chains, five kinds of image")
    a.box(32, 170, 200, 180, "One source", ("C++17", "53 games", "one engine", "no #ifdef for", "a device"), YELLOW, "#14151a", 21)
    chains = [(60, "PlatformIO", "for ESP32"), (225, "Buildroot", "a whole small Linux"), (390, "CMake + NDK", "for Android")]
    for y, title, sub in chains:
        a.box(322, y, 190, 70, title, (sub,), BLUE)
        a.arrow(236, 260, 316, y + 35)
    outs = [(20, "ESP32 boards", "2.8, 3.2 and 4 inch", 95), (110, "Attaky deck", "keys and a keyboard", 95),
            (200, "Raspberry Pi", "32-bit and 64-bit, on a TV", 260), (290, "Anbernic RG40XX V", "a handheld", 260),
            (390, "Android", "tablets, experimental", 425)]
    for y, title, sub, frm in outs:
        a.box(612, y, 216, 70, title, (sub,), GREEN)
        a.arrow(516, frm, 606, y + 35)
    a.text(W / 2, 498, "A new game is written once and is on every one of them.", 17, "#ffe98a", 600)
    a.save("write-once")


def interfaces():
    rows = [("How big is the screen?", "the board's own", "the television says", "the tablet says"),
            ("Who draws the logo?", "a small picture", "sharp, from its outline", "sharp, from its outline"),
            ("Which keys are there?", "touch, or the deck's keys", "d-pad, remote, phone", "touch, or a phone"),
            ("May a phone join?", "no", "yes", "yes"),
            ("Can it switch off fully?", "no", "the handheld can", "no"),
            ("Where are the settings?", "in flash", "on the card", "in the app's folder")]
    a = Art(110 + 62 * len(rows) + 56, "The same question, answered once per platform")
    xs, ws = (32, 266, 466, 650), (222, 188, 172, 178)
    for x, w, t, c in zip(xs, ws, ("The engine asks", "ESP32", "Linux", "Android"), (YELLOW, GREEN, GREEN, GREEN)):
        a.box(x, 28, w, 46, t, (), c, "#14151a" if c == YELLOW else "#fff", 18)
    for i, r in enumerate(rows):
        y = 92 + 62 * i
        for j, (x, w) in enumerate(zip(xs, ws)):
            a.parts.append('<rect x="%g" y="%g" width="%g" height="50" rx="10" fill="%s"/>' % (x, y, w, "#2a2413" if j == 0 else "#1d2a24"))
            a.text(x + w / 2, y + 31, r[j], 15, "#ffe98a" if j == 0 else "#fff", 600 if j == 0 else 400)
    a.text(W / 2, 92 + 62 * len(rows) + 34, "A game never asks. It draws, and it is told where it was pressed.", 17, "#ffe98a", 600)
    a.save("interfaces")


def press():
    a = Art(470, "Every way to press something becomes one touch")
    ways = [("A finger", "on the glass", PINK), ("A d-pad or keys", "handheld, deck", PINK),
            ("A TV remote", "over HDMI", PINK), ("A phone", "in the browser", PINK)]
    for i, (t, s, c) in enumerate(ways):
        a.box(32, 24 + 92 * i, 190, 76, t, (s,), c)
    a.box(300, 162, 220, 124, "The selector", ("watches what is drawn:", "a filled box with an", "outline is a control"), BLUE)
    for i in (1, 2, 3):
        a.arrow(226, 62 + 92 * i, 294, 224 + (i - 2) * 22)
    a.box(588, 170, 240, 108, "One touch", ("x and y on a", "320x240 canvas"), YELLOW, "#14151a", 20)
    a.arrow(524, 224, 582, 224)
    a.arrow(226, 56, 640, 164)
    a.box(588, 340, 240, 76, "The game", ("does not know the difference",), GREEN)
    a.arrow(708, 282, 708, 334)
    a.text(300, 446, "Chess was written for a finger. It plays with a TV remote.", 17, "#ffe98a", 600)
    a.save("one-press")


def together():
    a = Art(560, "How the devices in a room work together")
    a.band(16, 176, "Play each other, over Bluetooth, with no pairing")
    a.box(40, 62, 200, 100, "Any console", ("a board, a deck,", "a handheld, a Pi"), GREEN)
    a.box(W - 240, 62, 200, 100, "Any other", ("they need not be", "the same kind"), GREEN)
    a.arrow(250, 112, W - 250, 112, True, "one move at a time, 31 bytes at most")
    a.text(W / 2, 142, "both check it, and both work out the same dice", 14, "#cfd3dc")
    a.band(208, 176, "Phones are controllers, over the room's own Wi-Fi")
    for i in range(3):
        a.box(40 + 104 * i, 254, 92, 100, "Phone", ("a browser", "is enough"), PINK, size=16)
    a.box(W - 300, 254, 260, 100, "Raspberry Pi or Anbernic", ("on the television;", "serves the page itself"), GREEN)
    a.arrow(356, 304, W - 310, 304, True, "presses, buzzes")
    a.band(400, 144, "One card, one game, every console that takes cards")
    a.box(40, 444, 190, 80, "microSD card", ("a folder with a game",), YELLOW, "#14151a")
    for i, t in enumerate(("Board", "Deck", "Anbernic", "Raspberry Pi")):
        a.box(330 + 124 * i, 444, 112, 80, t, ("the same file",), GREEN, size=16)
    a.arrow(236, 484, 322, 484)
    a.save("together")



def art():
    a = Art(560, "One picture, drawn as well as each device can")
    a.box(300, 24, 260, 70, "A game says: draw this", ("a chess knight, in this box",), YELLOW, "#14151a")
    a.arrow(W / 2, 98, W / 2, 122)
    a.box(250, 126, 360, 70, "PanelArt asks the platform first", ("can you draw it better than the small one?",), BLUE)
    a.arrow(300, 200, 190, 236, label="no")
    a.arrow(560, 200, 670, 236, label="yes")
    a.box(40, 240, 320, 108, "Boards: 4 MB of flash", ("a one-bit mask or a small palette,", "streamed row by row from flash,", "0 KB of RAM for the picture"), GREEN)
    a.box(500, 240, 320, 108, "Linux and Android: room to spare", ("the original outline, filled at the", "screen's own resolution,", "text from a real typeface"), GREEN)
    for x, n, label in ((130, 12, "12 x 12 dots"), (590, 0, "every pixel")):
        if n:
            for i in range(n):
                for j in range(n):
                    if (i - 5.5) ** 2 + (j - 5.5) ** 2 <= 34:
                        a.parts.append('<rect x="%g" y="%g" width="10.6" height="10.6" fill="#ffd60a"/>' % (x + 11 * i, 372 + 11 * j))
        else:
            a.parts.append('<circle cx="%g" cy="438" r="66" fill="#ffd60a"/>' % (x + 66))
        a.text(x + 66, 530, label, 15, "#cfd3dc")
    a.text(W / 2, 440, "same game,", 17, "#ffe98a", 600)
    a.text(W / 2, 464, "same line of code", 17, "#ffe98a", 600)
    a.save("pictures")


def card():
    a = Art(610, "How a game gets from the card to the screen")
    steps = [("Look", ("every ten seconds,", "on the home screen"), TEAL), ("Read game.txt", ("name, icon, what", "it needs"), TEAL),
             ("Check the file", ("SHA-256 against", "the approved one"), PINK), ("Show a tile", ("only to players it", "was given to"), BLUE)]
    for i, (t, l, c) in enumerate(steps):
        a.box(32 + 204 * i, 24, 184, 92, t, l, c)
        if i < 3:
            a.arrow(218 + 204 * i, 70, 232 + 204 * i, 70)
    a.arrow(736, 120, 736, 150)
    a.text(724, 142, "a press", 14, "#ffe98a", 400, "end")
    a.parts.append('<rect x="32" y="156" width="796" height="300" rx="16" fill="#191b22"/>')
    a.text(48, 182, "While it runs", 14, "#aab0bd", 600, "start")
    a.box(300, 200, 260, 92, "wasm3", ("runs the program, on a", "stack of its own"), YELLOW, "#14151a", 20)
    for i, (t, l) in enumerate((("Draw", ("in its own area",)), ("Controls", ("touch or keys",)), ("Sound", ("Braino's own cues",)),
                                ("Save", ("in its own folder",)), ("Nearby", ("another console",)))):
        a.box(48 + 154 * i, 344, 146, 92, t, l, GREEN)
        a.arrow(430 + (i - 2) * 44, 296, 121 + 154 * i, 338)
    a.box(600, 200, 212, 92, "A guard", ("three seconds a call,", "then home"), PINK)
    a.arrow(596, 246, 566, 246)
    a.box(48, 200, 212, 92, "No door to", ("the network, names,", "settings, other games"), GREY)
    a.box(32, 476, 796, 62, "The card is taken out", ("the game ends, its memory comes back, nothing stays behind",), TEAL)
    a.text(W / 2, 580, "Nothing is flashed. The same file runs on every console that takes cards.", 17, "#ffe98a", 600)
    a.save("card-game")


def memory():
    a = Art(400, "Two arenas: one block of memory for all screens, one for all games")
    a.text(230, 36, "The simple way: memory for each", 19, "#fff", 700)
    a.text(645, 36, "Braino's way: two shared places", 19, "#fff", 700)
    for i in range(24):
        a.parts.append('<rect x="%g" y="%g" width="58" height="34" rx="6" fill="%s"/>' % (40 + 64 * (i % 6), 60 + 42 * (i // 6), (PINK, BLUE, TEAL, ORANGE)[i % 4]))
    a.text(230, 252, "24 of about 60 drawn here: all of them", 15, "#cfd3dc")
    a.text(230, 272, "hold memory, even the ones that are closed", 15, "#cfd3dc")
    a.box(480, 60, 330, 74, "Arena for system screens", ("Settings, or Scores, or About",), BLUE)
    a.box(480, 154, 330, 74, "Arena for games", ("the one open, or left last",), PINK)
    a.text(645, 252, "each as big as its largest member;", 15, "#cfd3dc")
    a.text(645, 272, "opening one builds it in the same place", 15, "#cfd3dc")
    a.arrow(436, 144, 470, 144)
    a.box(200, 306, 460, 62, "Saves about 28 KB", ("which is what a game from a card runs in",), YELLOW, "#14151a", 20)
    a.save("memory")


def sound():
    a = Art(250, "A sound is worked out while it plays")
    parts = [("A cue", ("\"Coin\"",), YELLOW), ("A short script", ("note, slide, noise,", "voice-like tones"), BLUE),
             ("The synthesiser", ("one sample after", "another, on a task"), BLUE), ("The loudspeaker", ("codec, DAC or the", "PC's sound"), GREEN)]
    for i, (t, l, c) in enumerate(parts):
        a.box(32 + 204 * i, 40, 184, 96, t, l, c, "#14151a" if c == YELLOW else "#fff")
        if i < 3:
            a.arrow(218 + 204 * i, 88, 232 + 204 * i, 88)
    a.text(W / 2, 184, "No sound file anywhere: one second of recorded sound would be 32 KB,", 16, "#ffe98a", 600)
    a.text(W / 2, 208, "and the whole vocabulary is smaller than that.", 16, "#ffe98a", 600)
    a.save("sound")


def level():
    a = Art(270, "A level follows the player")
    for i in range(13):
        v = i - 6
        c = GREEN if v == 6 else PINK if v == -6 else "#2b2e38"
        a.parts.append('<rect x="%g" y="70" width="52" height="52" rx="8" fill="%s"/>' % (58 + 58 * i, c))
        a.text(84 + 58 * i, 102, ("+%d" % v) if v > 0 else str(v), 16, "#fff", 700)
    a.arrow(432, 56, 482, 56)
    a.text(494, 61, "right: one up", 15, "#cfd3dc", 400, "start")
    a.arrow(432, 142, 324, 142)
    a.text(312, 147, "wrong: two down", 15, "#cfd3dc", 400, "end")
    a.text(790, 158, "next level", 15, "#8fe0ae", 700, "end")
    a.text(70, 158, "one level down", 15, "#ff9cc0", 700, "start")
    a.text(W / 2, 214, "Two right in three keeps a player where they are: hard enough to learn, easy enough to go on.", 16, "#ffe98a", 600)
    a.save("level")


def privacy():
    a = Art(420, "Everything that leaves a console")
    a.box(32, 40, 300, 330, "Stays on the console", ("", "players and their names", "scores and levels", "what was typed", "the Wi-Fi password", "saves and settings"), TEAL, size=19)
    outs = [("What time is it?", "a time server"), ("Which time zone?", "until one is chosen"),
            ("Is there a newer version?", "once a day, says nothing about you"), ("The Bluetooth beacon", "off until it is switched on")]
    for i, (t, l) in enumerate(outs):
        a.box(520, 40 + 84 * i, 308, 70, t, (l,), BLUE)
        a.arrow(336, 205, 514, 75 + 84 * i)
    a.text(W / 2, 400, "Four, and the list is closed: a check reads the code for a fifth.", 17, "#ffe98a", 600)
    a.save("privacy")


if __name__ == "__main__":
    for draw in (layers, once, interfaces, press, together, art, card, memory, sound, level, privacy):
        draw()
    print("wrote 11 diagrams to docs/design/")
