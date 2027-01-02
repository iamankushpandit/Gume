# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""How wide a translation is on a board, and where it has to fit.

Reads the tables tools/gen_lang.py wrote (src/ui/LangStrings.cpp and
LangGlyphs.cpp), so it measures exactly the characters the panel will draw --
Hindi's shapes included -- and needs neither a font nor a compiler. The panel
driver's own letters are the two width tables below, copied from TFT_eSPI
2.5.43 (Fonts/Font16.c and Font32rle.c).

A limit is only stated where the source fixes one: a launcher tile, the top
bar, a button whose rectangle is written down. Everywhere else the PC build
says what it cut, with BRAINO_FIT_LOG=1 (host/CLAUDE.md).

Standard library only.
"""

import os
import re

import lang_catalog as catalog

FONT2 = (
    6, 3, 4, 9, 8, 9, 9, 3, 7, 7, 8, 6, 3, 6, 5, 7,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 3, 3, 6, 6, 6, 8,
    9, 8, 8, 8, 8, 8, 8, 8, 8, 4, 8, 8, 7, 10, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 10, 8, 8, 8, 4, 7, 4, 7, 9,
    4, 7, 7, 7, 7, 7, 6, 7, 7, 4, 5, 6, 4, 8, 7, 8,
    7, 8, 6, 6, 5, 7, 8, 8, 6, 7, 7, 5, 3, 5, 8, 6)
FONT4 = (
    5, 8, 8, 19, 14, 21, 17, 6, 8, 8, 12, 10, 7, 8, 7, 8,
    14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 7, 7, 14, 9, 14, 13,
    25, 16, 17, 18, 18, 16, 15, 19, 18, 6, 13, 17, 13, 21, 18, 19,
    16, 19, 17, 16, 14, 18, 15, 23, 15, 16, 16, 9, 13, 9, 12, 13,
    9, 14, 15, 13, 15, 14, 8, 15, 15, 6, 6, 12, 6, 22, 15, 15,
    15, 15, 8, 12, 7, 14, 12, 18, 13, 13, 12, 13, 13, 13, 15, 1)
PRIVATE = 0xE000
WRAP_LINE_MAX = 52      # Ui.h: a line's bytes and the one that ends it


def panel_width(code, font):
    if font == 1:
        return 6
    return (FONT2 if font == 2 else FONT4)[code - 32] if 32 <= code < 128 else 0


def _source(*path):
    with open(os.path.join(catalog.ROOT, *path), encoding="utf-8") as handle:
        return handle.read()


def _read(name):
    return _source("src", "ui", name)


def _numbers(text, name):
    body = re.search(r"\b%s\[[^\]]*\] = \{(.*?)\};" % name, text, re.S).group(1)
    return [int(n, 0) for n in re.findall(r"0x[0-9a-f]+|\d+", body)]


class Tables:
    """The generated strings and glyph widths."""

    def __init__(self):
        strings, glyphs = _read("LangStrings.cpp"), _read("LangGlyphs.cpp")
        self.digests = [re.search(r"Inputs: (\w+)", t).group(1) for t in (strings, glyphs)]
        self.hashes = _numbers(strings, "LANG_HASHES")
        self.codes = {c: i for i, c in enumerate(_numbers(glyphs, "LANG_CODES"))}
        self.glyphs = {}
        for font in (1, 2, 4):
            body = re.search(r"FONT_%d\[\] = \{(.*?)\n\};" % font, glyphs, re.S).group(1)
            self.glyphs[font] = [
                (int(m.group(1)), m.group(2)) for m in re.finditer(
                    r"\{\d+,\d+,\d+,-?\d+,-?\d+,(\d+),(0|'.')\}", body)]
        self.pages, self.pools = {}, {}
        for code, _ in catalog.LANGUAGES:
            self.pages[code] = _numbers(strings, "PAGE_%s" % code.upper())
            body = re.search(r"POOL_%s\[\] =\n(.*?)\n    ;" % code.upper(), strings, re.S).group(1)
            pool = []
            for line in body.split("\n"):
                literal = re.match(r'\s*("(?:\\.|[^"\\])*") // ', line).group(1)
                pool.append(self._bytes(literal)[:-1])
            self.pools[code] = dict(zip(self.hashes, pool))

    @staticmethod
    def _bytes(literal):
        out = bytearray()
        for m in re.finditer(r"\\([0-7]{3})|\\(.)|([^\\])", literal[1:-1]):
            out.append(int(m.group(1), 8) if m.group(1) else ord(m.group(2) or m.group(3)))
        return bytes(out)

    def decode(self, code, data):
        """The bytes as LangText::next() reads them."""
        out, i = [], 0
        while i < len(data):
            b = data[i]
            if b < 0x80:
                out.append(b)
                i += 1
            elif b < 0xC0:
                out.append(self.pages[code][b & 0x3F])
                i += 1
            elif b >= 0xF8:
                out.append(PRIVATE + ((b & 7) << 6 | data[i + 1] & 0x3F))
                i += 2
            else:
                n = 2 if b < 0xE0 else 3
                out.append(ord(data[i:i + n].decode("utf-8")))
                i += n
        return out

    def text(self, code, key):
        """A translation's characters, or the English's where it has none."""
        data = self.pools[code].get(catalog.hash_of(*key), b"")
        return self.decode(code, data) if data else [ord(c) for c in key[1]]

    def width(self, codes, font):
        total = 0
        for c in codes:
            if c < 0x80:
                total += panel_width(c, font)
                continue
            at = len(self.codes) + c - PRIVATE if c >= PRIVATE else self.codes[c]
            advance, alias = self.glyphs[font][at]
            total += panel_width(ord(alias[1]), font) if alias != "0" else advance
        return total

    def lines(self, codes, font, room):
        """How many lines of `room` pixels word wrapping needs."""
        count = 0
        for part in _split(codes, 10):
            line = []
            count += 1
            for word in _split(part, 32):
                longer = line + [32] + word if line else word
                if line and self.width(longer, font) > room:
                    count += 1
                    longer = word
                line = longer
        return count

    def wrapped(self, code, key, font, room):
        """How many lines Ui::wrapLines() makes of a string: as lines(), and
        a line ends too where its buffer is full. `code` None is the English."""
        data = b"" if code is None else self.pools[code].get(catalog.hash_of(*key), b"")
        read = (lambda b: self.decode(code, b)) if data else list
        count, line = 0, b""
        for word in (data or key[1].encode("ascii")).split():
            longer = line + b" " + word if line else word
            if line and (len(longer) >= WRAP_LINE_MAX or self.width(read(longer), font) > room):
                count += 1
                longer = word
            line = longer
        return count + (line != b"")


def _split(codes, at):
    out = [[]]
    for c in codes:
        if c == at:
            out.append([])
        else:
            out[-1].append(c)
    return out


# ---- where a string has to fit ---------------------------------------------

class Limit:
    """`font` and `room` pixels, on `lines` lines. The narrowest place it is
    drawn, on the smallest panel there is: 320x240, or 240x320 held upright."""

    def __init__(self, where, font, room, lines=1):
        self.where, self.font, self.room, self.lines = where, font, room, lines


# A button's, tab's or centred line's words are tried at font 2 and then at
# font 1 before they are cut, so font 1 is what has to fit. The widths are the
# labels': each control's own, less the 8 pixels drawButton() keeps clear.
#
# A third of the Settings screen, a half of it and the whole of it
# (SettingsPanels.cpp, gridThird(), gridCell() and gridWide()); and a line
# centred on a panel held upright.
THIRD, HALF, WIDE, UPRIGHT = 86, 132, 292, 240
SOUND_SET = 304 - 2 * (44 + 12) - 12       # SettingsApp::soundSetRect()

NAMED = {}


def named(where, font, room, *strings, lines=1):
    """A string, or (context, string) for one the source gives with trc()."""
    for s in strings:
        key = s if isinstance(s, tuple) else ("", s)
        NAMED.setdefault(key, []).append(Limit(where, font, room, lines))


named("a Prev or Next button", 1, 64, "Prev", "Next")
named("a PIN pad key", 1, 50, "DEL", "OK")
named("a Back button", 1, 58, "Back")
# ProfileDraw.cpp: centred on a panel 240 wide, beside NoticePlace::pinBack()
# and its shadow, 60 across. It is not cut there: it would go over the button.
named("the PIN pad's heading held upright", 2, UPRIGHT - 2 * 62, "Enter Admin PIN")
named("the Cancel under the keyboard", 1, 38, "Cancel")
# ui/NamePad.h: three to a row on a panel 240 wide, and the button under them.
named("a ready-made name for a console nearby", 1, 68, "Fox", "Owl", "Bear", "Panda", "Tiger", "Otter",
      "Robin", "Whale", "Zebra", "Kitchen", "Bedroom", "School")
named("the button under the ready-made names", 1, 126, "Type a name")
named("the last line of an About page", 1, WIDE,
      "Scores and progress live in this\ndevice's own memory.",
      "The check sends nothing about\nthis device -- not even its version.")
named("the Scores footer", 1, 76, "Profiles", "Back")
named("a Settings tab", 1, 54, "Device", "Nearby", "Power", "Sound", "Admin")
named("a Settings button", 1, HALF, "Network", "Test sound", "Say hello", "Auto", "Who is here")
# Beside Unplayable games, which is on every board.
named("a Settings button", 1, THIRD, "Reset device", "Tap to ERASE")
named("the Settings footnotes", 1, 304, "Settings locked. Only Admin can change.",
      "Erases scores, names, Wi-Fi and settings", "Volume is capped for young ears.",
      "Every sound is made by the device, not a file.",
      "Muted: no beeps, no cues, no startup voice.",
      "This board has no speaker or audio codec.",
      "The case LED still flashes for right and wrong.",
      "Beacon lets consoles in the room see this one.",
      "Turn it off and everything on this page is off.")
named("a line of Scores", 1, UPRIGHT, "Start a number game and pick Practice",
      "Switch to a player to keep it")
named("a line of Scores", 2, UPRIGHT, "No games played yet", "No practice yet",
      "Guests' practice is not kept", "Not practised yet")
# ProfileDraw.cpp: beside four of the header's controls on a panel 240 wide,
# and under a bubble three to a row on one 320 wide.
named("the player picker's heading", 2, 130, "Choose your profile")
named("the name under a bubble", 2, 100, "Add Player")
named("the note about Guest", 4, UPRIGHT, "Playing as Guest")
named("a line of a player's menu", 1, UPRIGHT,
      "Admin profile cannot be removed", "Only the admin can remove a player",
      "Removing also clears their scores", "Tap to show or hide from launcher",
      "Only the admin can change these")
named("touch calibration", 4, 312, "Touch Calibration", "Calibration timed out",
      "Calibration saved", "Calibration failed")
named("touch calibration", 2, 312, "Tap and hold the top-left target",
      "Tap and hold the right target", "Tap and hold the bottom target")
named("a Carry on? button", 1, 124, "Carry on", "New game", "Join", "Not now")
named("the Carry on? screen", 2, 300, "Carry on?")
# LetterTracerCopy.cpp: three cards 96 wide, and a line over them on a panel
# held upright.
named("a card of the question which hand", 2, 88, "Left hand", "Right hand", "Both sides")
named("the question which hand", 2, UPRIGHT, "Which hand do you use?")
named("the lock screen's button", 2, 190, "Hold to unlock", "Press OK to unlock")
# The first-time setup's first page and its last, where Next reads Start or
# Finish and has Skip's empty place to grow over (SetupFooter.h's grown()). The
# four buttons under every other step are in STRIPS.
named("the setup's Start or Finish held upright", 1, 70, "Start", "Finish")
# CompatibilityScreen.cpp, 14 in from each side: the two headings share a line
# with 8 between, a need stops 8 short of the mark beside the longest answer,
# and the consoles have a line each.
named("the Compatibility screen's first heading", 2, 134, "This game needs")
named("the Compatibility screen's second heading", 2, 150, "This console has it")
named("a need on the Compatibility screen", 2, 226, "Drawing with a finger",
      "Dragging with a finger", "Quick taps on the screen", "A keyboard to type on",
      "A colour screen", "A fast screen", "Other consoles nearby")
named("the Compatibility screen", 2, WIDE, "It was removed to optimize this console.",
      "It is now available on:", "You can play it on:", "Every kind of console",
      "A touchscreen console", "An Anbernic RG40XX V")
# This one may take a second line there.
named("the Compatibility screen", 2, WIDE,
      "A Raspberry Pi connected to a TV, driven by a phone", lines=2)
# The narrowest card of the tour, beside the letters: SetupTour.cpp's
# tourButton().
named("the tour's Back or Next", 1, 37, "Back", "Next")
named("the middle of the tour's card", 1, 48, "End tour")
# Expansions is in the registry only where games from a card are, which the
# parser leaves out, and its title is ExpansionsApp.h's.
named("a launcher tile", 2, 78, "Expansions")
named("a launcher tile held upright", 1, 85, "Games from a card.", lines=2)
# A game from a card that Braino has not signed: the question before it is
# given (ProfileGive.cpp, and the setup's, with room for five lines lying down
# and more upright), and what stays under its name in Expansions.
UNSIGNED = ("Not signed by Braino. Give it only if you trust where it came from. "
            "It may not run well on this console. You do this at your own risk.")
named("the question about a game not signed", 2, 304, UNSIGNED, lines=5)
named("the question about a game not signed, held upright", 2, UPRIGHT - 16, UNSIGNED, lines=7)
named("the answers under it, held upright", 2, (UPRIGHT - 24) // 2 - 8, "Not now", "Give it")
named("the line under a game in Expansions", 2, UPRIGHT - 32, "Signed by Braino", "Not signed by Braino",
      "Changed after it was signed")
named("the count on About's page about cards", 1, WIDE, "Now: %u from a card, %u waiting, %u not signed")
# Its narrowest place, the launcher's page number's on a panel 320 wide, less
# the bell (NoticePlace.h, Ui::drawNoticeBox()).
named("a notice", 1, 114, "Battery empty - plug in the charger", "Battery low - time to charge",
      "Press here for a tour.", "The game stopped answering.", "The game is too big for this console.",
      "The card was taken out.", "Reading the card...", "1 game from the card.", lines=2)

# A label made of two strings: (where, font, room, the format, what goes in).
COMPOSED = [
    ("a Settings button", 1, THIRD, "Light: %s", ("On", "Off")),
    ("a Settings button", 1, HALF, "Beacon: %s", ("On", "Off")),
    ("a Settings button", 1, HALF, "Nearby play: %s", ("On", "Off")),
    ("a Settings button", 1, WIDE, "Who is playing what: %s", ("On", "Off")),
    ("Settings' Letter search button, two thirds of a row", 1, 188, "Letter search: %s",
     ("On", "Off")),
    ("Settings' Unplayable games button, two thirds of a row", 1, 188, "Unplayable games: %s",
     ("Dimmed", "Hidden")),
    ("a Settings button", 1, WIDE, "When idle: %s",
     ("Saver then sleep", "Sleep only", "Saver only")),
    ("a Settings button", 1, HALF, "Sleep: %s", ("at idle", "never")),
    ("a Settings button", 1, HALF, "Hold unlock: %s", ("On", "Off")),
    ("a Settings button", 1, HALF, "Deep sleep: %s", ("On", "Off")),
    ("a Settings button", 1, HALF, "Sound: %s", ("On", "Muted")),   # shares its row with the next
    ("the set of sounds on the Sound tab", 1, SOUND_SET, "Sound set: %s",
     ("Smooth", "Wooden", "Arcade", "Bells", "Bubbles", "Strings", "Space", "Drums", "As the theme")),
    ("a Settings button", 1, HALF, "Find alert: %s", ("Ring", "Quiet")),
]

# Tabs, or buttons, that share a row out by what each needs: (where, font,
# room, what one keeps for its edges, the labels -- a string, or (context,
# string) as in named()). System Info's short set is the one a panel held
# upright falls back on. The setup's four are SetupFooter.h's, whose GAP is
# between them and whose AIR is in them, inside SetupDraw.cpp's MARGIN; Close
# has Leave setup's place when an administrator sets the console up again.
SETUP_ROW = UPRIGHT - 2 * 8 - 3 * 6
STRIPS = [
    ("the setup's buttons held upright", 1, SETUP_ROW, 12, ("Back", "Leave setup", "Skip", "Next")),
    ("the buttons of Set up again held upright", 1, SETUP_ROW, 12,
     ("Back", ("button", "Close"), "Skip", "Next")),
    ("System Info's tabs held upright", 1, UPRIGHT, 10,
     ("Board", "Mem", "Net", "BLE", "Batt", "App", "Traffic")),
    ("the Scores tabs held upright", 2, UPRIGHT - 8, 20, ("Mine", "Device", "Practice")),
]


# The launcher's letters beside its tiles, on the smallest panel: a column is
# LetterRail::columnWidth()'s 15 pixels and holds as many stops as the rows
# LauncherLayout::railArea() leaves have of LetterRail::MIN_PITCH.
RAIL_COLUMN, RAIL_PITCH = 15, 13
RAIL_ROWS = {"320x240": 144, "240x320": 194}


def rail_columns(tables, code, panel):
    """How many columns a language's letters take, the search and the system
    apps' stop with them. The tiles' widths below are beside two."""
    import app_registry_parser as registry
    if code is None:
        stops = {app.title[0].upper() for app in registry.playable_apps()}
    else:
        stops = {tables.text(code, ("sort", app.title))[3] for app in registry.playable_apps()}
    each = RAIL_ROWS[panel] // RAIL_PITCH
    return -(-(len(stops) + 2) // each)


# {a tile's name below: the panel it is on, and how many tiles share its row}
TILES = {"a launcher tile": ("320x240", 3), "a launcher tile held upright": ("240x320", 2)}


def tile_loses(tables, code, where):
    """What more than two columns of letters take from one tile."""
    if where not in TILES:
        return 0
    panel, tiles = TILES[where]
    return -(-max(0, rail_columns(tables, code, panel) - 2) * RAIL_COLUMN // tiles)


def limits():
    """{key: [Limit]} for every string whose place is known."""
    import app_registry_parser as registry
    out = {k: list(v) for k, v in NAMED.items()}

    def add(text, *where):
        if text:
            out.setdefault(("", text), []).append(Limit(*where))

    apps = registry.playable_apps()
    for app in apps + registry.system_apps():
        add(app.title, "a launcher tile", 2, 78)
        add(app.title, "the splash", 4, 300)
        add(app.subtitle, "a launcher tile held upright", 1, 85, 2)
        add(app.subtitle, "the splash", 2, 300)
    for subtitle in [app.subtitle for app in registry.system_apps()] + ["Games from a card."]:
        add(subtitle, "the tour's last page", 1, 112)
    for app in apps:
        add(app.screen_title or app.title, "the top bar", 2, 121)
        add(app.blurb, "About and Nearby", 1, 292)
    return out


def misfits(tables, code, keys):
    """[(key, limit, width, the English's width)] for what does not fit. A
    string whose English is cut there too is the screen's business, and is
    left out."""
    found = []
    lost = {where: tile_loses(tables, code, where) for where in TILES}
    for key, places in limits().items():
        if key not in keys:
            continue
        codes = tables.text(code, key)
        english = [ord(c) for c in key[1]]
        for limit in places:
            room = limit.room - lost.get(limit.where, 0)

            def bad(text, room=room, limit=limit):
                if limit.lines > 1:
                    return tables.lines(text, limit.font, room) > limit.lines
                return max(tables.width(p, limit.font) for p in _split(text, 10)) > room
            if bad(codes) and not bad(english):
                found.append((key, limit, tables.width(codes, limit.font),
                              tables.width(english, limit.font)))
    return found


def overruns(tables, code):
    """[(where, font's width, room, the words)] for composed labels and tab
    strips, held to the same terms as misfits()."""
    found = []

    def said(text):
        return tables.text(code, text if isinstance(text, tuple) else ("", text))

    for where, font, room, form, values in COMPOSED:
        for value in values:
            def width(one):
                halves = _split([0 if c == ord("%") else c for c in one(form)], 0)
                return (tables.width(halves[0], font) + tables.width(one(value), font)
                        + tables.width(halves[1][1:], font))
            plain = width(lambda t: [ord(c) for c in t])
            if width(said) > room >= plain:
                found.append((where, width(said), room, form % value))
    for where, font, room, edge, labels in STRIPS:
        wide = sum(tables.width(said(t), font) + edge for t in labels)
        if wide > room:
            found.append((where, wide, room, ", ".join(t[1] if isinstance(t, tuple) else t for t in labels)))
    return found


# ---- the tour's pages --------------------------------------------------------

# A page of the administrator's tour is a picture of a screen with a card of
# words on it, as tall as its words, so a page may have so many lines and no
# more before the card hides what it is about. TourCard.h's MOST_LINES says how
# many, held upright and not; here every sentence of SetupTour.cpp's
# pageWords() is held to them. The English is as well, and that is the one
# thing no other limit does: the page about games from a card was too long in
# every language, its own first.

def _tour_numbers():
    text = _source("src", "engine", "TourCard.h")
    size = {name: int(re.search(r"constexpr int16_t %s = (\d+);" % name, text).group(1))
            for name in ("EDGE", "PAD", "RING")}
    most = {page: (int(upright), int(wide)) for page, upright, wide in re.findall(
        r"\{SetupFlow::TourPage::(\w+),\s*(\d+),\s*(\d+)\}", text)}
    return size, most


def tour_pages():
    """{page: [its sentences, in English]}, as pageWords() has them."""
    text = catalog.without_comments(_source("src", "engine", "SetupTour.cpp"))
    body = re.search(r"\bpageWords\(TourPage page[^)]*\) \{(.*?)\n\}", text, re.S).group(1)
    pages = {}
    for page, said in re.findall(r"case TourPage::(\w+):(.*?)(?=\bcase\b|\bdefault:|\Z)", body, re.S):
        pages[page] = catalog.literals(said)
    return pages


def tour_overruns(tables):
    """[(language or None for the English, page, the English, lines, how many
    there is room for, the panel)]."""
    size, most = _tour_numbers()
    pages = tour_pages()
    if set(pages) != set(most) or not all(pages.values()):
        raise ValueError("SetupTour.cpp has words for the pages %s, and TourCard.h's MOST_LINES "
                         "is about %s" % (sorted(pages), sorted(most)))
    found = []
    for page, sentences in pages.items():
        for panel, width, allowed in zip(("240x320", "320x240"), (240, 320), most[page]):
            for english in sentences:
                for code in [None] + [code for code, _ in catalog.LANGUAGES]:
                    room = width - 2 * (size["EDGE"] + size["PAD"])
                    if page == "Pages":
                        # The one card that stops short of the letters, which
                        # stand LauncherLayout's gap from the edge.
                        room = (width - 8 - max(2, rail_columns(tables, code, panel)) * RAIL_COLUMN
                                - size["RING"] - 4 - size["EDGE"] - 2 * size["PAD"])
                    lines = tables.wrapped(code, ("", english), 2, room)
                    if lines > allowed:
                        found.append((code, page, english, lines, allowed, panel))
    return found
