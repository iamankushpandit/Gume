#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Generate the GitHub Pages site, including the web installer.

The page is *derived*, for the same reason the About app is: a hand-written
copy of the game list fell six games behind once already, and a landing page is
even easier to forget than a screen you look at while holding the device. So
nothing here is typed twice -- the version comes from AppVersion.h, the games
and their blurbs from the playable app registry, what each game builds and the
build figures from README.md, the board name and the firmware environments
from platformio.ini.

    python tools/gen_site.py [--out DIR] [--repo URL]

Writes, into DIR (default `site/_build`, which is not committed):

    index.html                             the page, from site/index.template.html
    privacy.html, learning.html            PRIVACY.md and docs/RESEARCH.md,
                                           rendered by tools/doc_pages.py into
                                           site/doc.template.html
    featured.html                          the Featured page, from
                                           site/featured.template.html and
                                           site/featured.json
    featured/*.jpg                         a copy of site/featured -- the dated
                                           screenshots that back each entry
    experimental.html, android.html        builds waiting for a tester, and
                                           Braino on two Android devices
    gamemaker.html                         the game maker's page, only while
                                           PUBLISH_GAME_MAKER in
                                           tools/release_ready.py is on
    firmware/<board>/<env>/manifest.json   an esp-web-tools manifest per build
    screens/*.png                          the stills the page shows, copied
                                           from docs/screens
    gameplay/*.gif                         the same stills played, from
                                           docs/gameplay (tools/gen_gameplay.py)
    assets/*                               what those pages show out of
                                           site/assets -- the photos, the
                                           hero video and the posters

The .bin files each manifest points at are *not* produced here -- CI builds
them with `pio run` and drops them next to their manifest. Run this locally to
check the page renders; the flash button will 404 until the binaries exist.

build() is all of it, and check_docs.py calls it too, without the pictures:
what is checked is what is published, never a copy of the list of pages.
"""

import argparse
import datetime
import hashlib
import json
import os
import re
import shutil
import sys
import urllib.parse

from app_registry_parser import playable_apps
import console_games
import doc_pages
import guide
import release_ready
import site_card_games

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO_URL = "https://github.com/iamankushpandit/Gume"

# Where tools/fetch_release_firmware.py leaves the binaries it pulled from
# published GitHub releases. Absent on a plain local run, which is fine -- the
# page then offers only the version in this tree, exactly as it always did.
RELEASE_CACHE = os.path.join(ROOT, "site", "_releases")

# Offsets are the standard Arduino-ESP32 layout, and match what `pio run
# -t upload` sends. partitions.csv moves the partition *contents*, not these.
PARTS = (
    ("bootloader.bin", 0x1000),
    ("partitions.bin", 0x8000),
    ("boot_app0.bin",  0xE000),
    ("firmware.bin",   0x10000),
)

# Where each chip family's ROM reads the bootloader from. ONLY the bootloader
# moves; the other three offsets are the same on every target.
#
# This existed as a single 0x1000 until 5.9.1, which meant the manifest handed
# esp-web-tools an ESP32 layout for the ESP32-S3 board. The S3 ROM reads 0x0,
# found the 0xFF the manifest left there, and looped on "invalid header: 0xff".
# Every part downloaded and verified, the progress bar completed, and the board
# was dead -- so the page reported a successful install of a firmware that
# could never boot, for as long as that board was offered.
#
# Keyed by the `chip` in BOARD_DETAILS, which is also the chipFamily
# esp-web-tools is given, so the two cannot disagree.
BOOTLOADER_OFFSET = {
    "ESP32":    0x1000,
    "ESP32-S2": 0x1000,
    "ESP32-S3": 0x0,
    "ESP32-C3": 0x0,
}


def parts_for(chip):
    """The manifest's parts list for one chip family."""
    if chip not in BOOTLOADER_OFFSET:
        die("board chip %r has no bootloader offset. Add it to "
            "BOOTLOADER_OFFSET -- defaulting to 0x1000 is how the S3 board "
            "shipped an image that verified and could not boot." % chip)
    offset = BOOTLOADER_OFFSET[chip]
    return tuple((name, offset if name == "bootloader.bin" else stock)
                 for name, stock in PARTS)

# One entry per PlatformIO environment offered on the page. `label` is what the
# picker shows; `note` is the sentence under it, and has to be honest about
# what the diagnostic builds do -- they replace the games entirely.
# Only the console is offered here.
#
# The bringup and wifidiag environments still exist, and CI still builds them --
# they are how you tell a wiring fault from a software one on a fresh board.
# They are not on this page. Everyone arriving at it wants the games, and a
# picker whose other two entries erase the console and replace it with a serial
# test is a trap for exactly the audience least able to recover from it.
# Diagnostics belong with the people who build from source; README covers them.
#
# The Install button's code, from the unpkg CDN, at ONE EXACT VERSION.
#
# This script runs on the installer page with Web Serial in its hands: it is
# what decides which bytes are written to a visitor's board. The templates
# used to ask for `esp-web-tools@10`, which is "whatever the newest 10.x is
# today" -- so a release published to npm, by its maintainers or by somebody
# holding their token, reached every visitor on their next page load with
# nobody here having looked at it. An exact version moves only when this line
# does. It is here rather than in the templates because both pages load it,
# and check_docs.py refuses a version number typed into a template.
#
# Raising it: read the release notes, change the number, and flash a board
# from a locally generated page. Not covered by the pin: unpkg rewrites the
# script's own imports to version RANGES of its dependencies, and a `?module`
# script cannot carry a subresource-integrity hash. Serving a reviewed copy
# from site/assets/ would close both.
INSTALLER_SCRIPT = ("https://unpkg.com/esp-web-tools@10.5.2"
                    "/dist/web/install-button.js?module")

# Adding an entry here is a commitment that .github/workflows/pages.yml builds
# that environment -- check_docs.py enforces it, because a manifest pointing at
# binaries CI never produced fails halfway through erasing somebody's board.
VARIANTS = (
    {
        "env": "app",
        "label": "Braino! (the games)",
        "name": "Braino!",
        "note": "The full console: {games}, profiles, scores, settings, "
                "Wi-Fi clock and the BLE beacon.",
    },
    {
        "env": "app_esp32_2432s028_inv",
        "label": "Braino! (the games) -- ESP32-2432S028 dual-USB, inverted panel",
        "name": "Braino!",
        "note": "For a dual-USB 2.8 inch CYD whose colours look wrong under the "
                "other builds: {games}, profiles, scores, settings, Wi-Fi "
                "clock and the BLE beacon. No sound -- its touch clock is a DAC pad.",
    },
    {
        "env": "app_esp32_2432s028_st7789",
        "label": "Braino! (the games) -- ESP32-2432S028 dual-USB, ST7789 panel",
        "name": "Braino!",
        "note": "For a dual-USB 2.8 inch CYD (the CYD2USB) that draws washed-out "
                "colours under the inverted-panel build: {count} games, profiles, "
                "scores, settings, Wi-Fi clock and the BLE beacon.",
    },
    {
        "env": "app_e32r32p",
        "label": "Braino! (the games) -- E32R32P (3.2 inch ST7789P3)",
        "name": "Braino!",
        "note": "The full console on the 3.2 inch LCDWIKI board: {games}, profiles, "
                "scores, settings, Wi-Fi clock and the BLE beacon. Touch shares the display "
                "bus on this board, and the panel is BGR -- flashing it with a 2.8 inch "
                "firmware gives wrong colours and dead touch.",
    },
    {
        "env": "app_e32r40t",
        "label": "Braino! (the games) -- E32R40T (4 inch ST7796)",
        "name": "Braino!",
        "note": "The full console on a 4 inch screen: {games}, profiles, scores, settings, "
                "Wi-Fi clock and the BLE beacon. The bigger panel is the point -- games are "
                "scaled up with larger text, for players who want a plainer, easier screen to "
                "read. Sound works, and the card slot takes games from a card.",
    },
    {
        "env": "app_fnk0104b",
        "label": "Braino! (the games) -- Freenove FNK0104B (ESP32-S3, capacitive touch)",
        "name": "Braino!",
        "note": "The full console for the Freenove 2.8 inch ESP32-S3 display: {games}, profiles, scores, settings, "
                "Wi-Fi clock and the BLE beacon. Sound works. The status LED "
                "and the card slot are new in 5.17 and have not been tried on this board yet.",
    },
    {
        "env": "app_attaky_core",
        "label": "Braino! (the games) -- Attaky Core (ESP32-S3, capacitive touch)",
        "name": "Braino!",
        "note": "The full console for the Attaky Core, as built into the Cyber Deck Plus: {games}, "
                "profiles, scores, settings, Wi-Fi clock and the BLE beacon. Touch, the gamepad on every "
                "screen, and the keyboard in every text field; the battery badge reads the Power module. "
                "The same image runs on Attaky's other Core builds; the SD slot and the speaker need "
                "the Media I/O module.",
    },
)

# The pin map, screen rotation and touch controller are compile-time constants,
# so a build is only meaningful on the board it was compiled for -- the picker
# offers one firmware per supported board.
#
# The board LIST is not written here. It is read out of platformio.ini's
# [board_*] sections by boards(), because "supported" and "offered on the page"
# have to be the same set: a board someone can build is a board someone should
# be able to flash from the browser, and a hand-kept list here is exactly how
# the two drift. What cannot be derived -- the human label and the chip family
# the flasher needs -- is looked up below, and a board missing an entry stops
# the site from generating rather than being quietly dropped.
BOARD_DETAILS = {
    "e32r28t1": {
        "label": "2.8-inch, resistive touch, one USB-C port -- E32R28T-1 / ESP32-32E (ILI9341 + XPT2046)",
        "chip": "ESP32",
        # The listing the maintainer bought and runs Braino on. A plain
        # link: no affiliate code, and the page says it is not sponsored.
        "buy": "https://www.amazon.com/dp/B0D92C9MMH",
        "shop": "Hosyond 2.8-inch ESP32 display",
        "extra": "Battery and speaker sockets",
    },
    "esp32_2432s028_inv": {
        "label": "2.8-inch, resistive touch, USB-C plus micro-USB, no battery (USB power) -- ESP32-2432S028 CYD, inverted panel (ILI9341 + XPT2046)",
        "chip": "ESP32",
        # The listing the maintainer bought and runs Braino on. A plain
        # link: no affiliate code, and the page says it is not sponsored.
        "buy": "https://www.amazon.com/dp/B0FCY1GNXT",
        "shop": "ESP32-2432S028R, the classic CYD (two-pack)",
        "extra": "No battery socket, runs on USB power; speaker socket",
    },
    "esp32_2432s028_st7789": {
        "label": "2.8-inch, resistive touch, USB-C plus micro-USB, no battery (USB power) -- ESP32-2432S028 CYD, ST7789 panel (ST7789 + XPT2046)",
        "chip": "ESP32",
        # The listing the reporter of issue 200 named for the ST7789 glass. A
        # plain link: no affiliate code, and the page says it is not sponsored.
        "buy": "https://www.amazon.com/dp/B0CKYVPWX9",
        "shop": "ESP32-2432S028 dual-USB, ST7789 panel (the CYD2USB)",
        "extra": "No battery socket, runs on USB power; speaker socket",
    },
    "e32r32p": {
        "label": "3.2-inch, resistive touch, one USB-C port -- E32R32P / ESP32-32E (ST7789P3 + XPT2046)",
        "chip": "ESP32",
        # The listing the maintainer bought and runs Braino on. A plain
        # link: no affiliate code, and the page says it is not sponsored.
        "buy": "https://www.amazon.com/dp/B0DRFZ2FP9",
        "shop": "Hosyond 3.2-inch ESP32 display",
        "extra": "Battery and speaker sockets",
    },
    "e32r40t": {
        "label": "4-inch, resistive touch, one USB-C port -- E32R40T / ESP32-32E (ST7796 + XPT2046)",
        "chip": "ESP32",
        # The listing the maintainer bought and runs Braino on. A plain
        # link: no affiliate code, and the page says it is not sponsored.
        "buy": "https://www.amazon.com/dp/B0FGJJ24S1",
        "shop": "Hosyond 4-inch ESP32 display",
        "extra": "The biggest screen, 480 by 320; speaker socket",
        # The one board the Get started tab recommends.
        "recommend": "The biggest screen: 480 by 320, exactly twice the pixels of the 2.8-inch boards, so it is the easiest to read and to tap.",
        # What the maintainer pairs it with. Kept beside the recommendation so
        # that recommending a different board cannot leave this one's kit behind.
        "kit": [
            {"what": "Battery",
             "name": "MakerFocus 3.7 V 3000 mAh LiPo, 1.25 mm plug (four in the pack)",
             "buy": "https://www.amazon.com/dp/B08T6GT7DV"},
            {"what": "Speaker",
             "name": "3 W, 4 ohm speaker, 1.25 mm plug (ten in the pack)",
             "buy": "https://www.amazon.com/dp/B0FM3QN15Q"},
        ],
    },
    "fnk0104b": {
        "label": "2.8-inch, capacitive touch, one USB-C port -- Freenove FNK0104B / LCDWIKI ES3C28P, ESP32-S3 (ILI9341 + FT6336U)",
        "chip": "ESP32-S3",
        # The listing the maintainer bought and runs Braino on. A plain
        # link: no affiliate code, and the page says it is not sponsored.
        "buy": "https://www.amazon.com/dp/B0FSQF6FKN",
        "shop": "Freenove ESP32-S3 CYD, 2.8-inch",
        "extra": "Touch that works like a phone's; ESP32-S3 chip",
    },
    "attaky_core": {
        "label": "2.0-inch, capacitive touch, one USB-C port -- Attaky Core 1.0 in a Cyber Deck Plus, ESP32-S3 (ST7789 + FT6636)",
        "chip": "ESP32-S3",
        # NOT LIKE THE OTHERS, AND NOT READY FOR main. The Get started tab
        # says every board here is one the maintainer bought and runs Braino
        # on. Neither half was true of this one when the port was written: it
        # was written from documents, before a device was on the bench.
        # Before this reaches main, the disclosure paragraph in
        # site/index.template.html has to be true of it, or the board waits
        # until it is. A plain link, no affiliate code.
        "buy": "https://shop.attaky.com/products/attaky-cyber-deck-plus",
        "shop": "Attaky Cyber Deck Plus",
        "extra": "A handheld in a case, battery included; a gamepad, and a keyboard that types names and the Wi-Fi password",
    },
}

SCREEN_CAPTIONS = {
    "about-intro": "About: the mark, the version and what is inside",
    "about-tall": "About: the intro page, Tall layout",
    "profiles-tall": "Profiles: choose your profile, Tall layout",
    "scores-tall": "Scores: this player, Tall layout",
    "systeminfo-tall": "System Info: board, Tall layout",
    "wifi-tall": "Network & Time, Tall layout",
    "about-radios": "About: what the radios do",
    "about-password": "About: where the Wi-Fi password is kept",
    "about-warranty": "About: no warranty, and the risk you accept",
    "about-build": "About: which build is on the device",
    "about-updates": "About: whether a newer firmware exists, and where to get it",
    "calendar": "Calendar",
    "cinnamon": "Cinnamon Says",
    "colormix": "Color Mix",
    "counting": "Counting",
    "elements": "Elements: the periodic table",
    "elements-card": "Elements: one element up close",
    "elements-quiz": "Elements: find it in the table",
    "space": "Space: the solar system and the air above us",
    "space-answered": "Space: the fact after an answer",
    "roman": "Roman Numerals: read the numeral",
    "roman-write": "Roman Numerals: write the number",
    "pencilmath": "Pencil Math: a borrow across a 0",
    "pencilmath-times": "Pencil Math: long multiplication",
    "pencilmath-tall": "Pencil Math, Tall layout",
    "circuits": "Circuits: two bulbs, a path each, powered",
    "wordsearch": "Word Search: two words found, one line being dragged",
    "wordsearch-tall": "Word Search, Tall layout",
    "wordsearch-picture": "Word Search: ROBIN is found, and there is a robin in each of its boxes",
    "wordsearch-choose": "Word Search: with the list, without it, or two players",
    "wordsearch-no-list": "Word Search with no list: two of six words found, and one nobody hid",
    "wordsearch-no-list-over": "Word Search with no list: the missed words are lit",
    "wordsearch-two": "Word Search, two players: a line waiting for Check",
    "wordsearch-two-miss": "Word Search, two players: a letter too many",
    "wordsearch-two-result": "Word Search, two players: the result",
    "spanish": "Spanish: what does the word mean?",
    "spanish-say": "Spanish: say it in Spanish",
    "botany": "Botany: what is the arrow pointing at?",
    "botany-eat": "Botany: which part of a potato do we eat?",

    "humanbody": "Human Body: which organ is lit up?",
    "humanbody-bones": "Human Body: the skeleton, one bone lit",
    "humanbody-steps": "Human Body: food's journey, in order",

    "bodysystems": "Body Systems: the blood's way, put in order",
    "bodysystems-open": "Body Systems: a level opens with its system over the body",
    "bodysystems-next": "Body Systems: tap where the message goes next",

    "animals": "Animals: what kind of animal is it?",
    "animals-answered": "Animals: the fact after an answer",
    "mixbag": "Mix Bag: a question from the Space quiz",
    "mixbag-answered": "Mix Bag: the fact after an answer",
    "mixbag-flag": "Mix Bag: a question with a picture",
    "mixbag-modes": "Mix Bag: Practice or Timed",
    "mixbag-result": "Mix Bag: right out of asked in each subject",
    "mixbag-days": "Mix Bag: the last thirty days",
    "piano": "Piano: one octave, tap a key",
    "chess": "Chess: tap a piece to see its moves",
    "chess-lobby": "Chess: two levels, either colour, three ways to play",
    "seabattle": "Sea Battle: hunt the hidden fleet",
    "ludo": "Ludo: race home, against friends or the computer",
    "ludo-lobby": "Ludo: pick who sits in each seat",
    "ludo-table": "Ludo: invite up to three consoles nearby",
    "backgammon": "Backgammon: race your checkers home and off",
    "backgammon-lobby": "Backgammon: one console, the computer, or nearby",
    "mirabble": "Mirabble: lay tiles, see the score, then play",
    "mirabble-lobby": "Mirabble: one console, the computer, or nearby",
    "go": "Go: surround to capture, on 9x9 or 19x19",
    "go-lobby": "Go: five rule sets, two levels, three ways to play",
    "cursive": "Cursive: trace joined-up letters and words",
    "likho": "Likho: trace the letters of Hindi",
    "fingers-count": "Fingers: count them",
    "fingers-show": "Fingers: show me N",
    "flags-capital": "Flags: capital bonus",
    "flags-country": "Flags: name the country",
    "fractions": "Fractions",
    "grewords": "GRE Words: quiz",
    "grewords-study": "GRE Words: study",
    "launcher-tall": "Launcher: Tall layout",
    "launcher-tall-dense": "Launcher: Tall layout on the 4-inch board",
    "launcher-wide": "Launcher: Wide layout",
    "math": "Math",
    "math-words": "Math: a word problem",
    "carry-on": "Carry on? A game left by mistake is still there",
    "notice": "A notice takes the title's place, and covers nothing else",
    "launcher-nearby": "Launcher: this console's tag, and consoles nearby",
    "maze": "Maze",
    "memory": "Memory",
    "microku": "Microku",
    "money": "Money",
    "multiply": "Multiply",
    "network-time": "Wi-Fi and clock",
    "numberline": "Number Line",
    "nearby": "Nearby",
    "nearby-name": "Nearby: typing a name for a console",
    "nearby-pick": "Nearby: a ready-made name for a console",
    "oddone": "Odd One",
    "oddone-over": "Odd One: the run is over, ranked",
    "percent": "Percent Circle",
    "percent-make": "Percent: shade the circle",
    "profiles": "Profiles",
    "scores-device": "Scores: device best",
    "progress-player": "Progress: a player, and one suggestion",
    "progress-subject": "Progress: a subject's games",
    "scores-mine": "Scores: this player",
    "profiles-rename": "Profiles: add or rename a player",
    "screensaver": "Screen saver",
    "wakelock": "Hold to unlock",
    "wakelock-tall": "Hold to unlock, Tall layout",
    "settings-device": "Settings: device",
    "settings-device-180": "Settings: the screen turned half a turn",
    "profiles-games": "Profiles: per-player games",
    "settings-nearby": "Settings: other consoles nearby",
    "settings-power": "Settings: power",
    "settings-sound": "Settings: sound and volume",
    "shapearith": "Shape Arith",
    "shapes": "Shapes",
    "shapes-concave": "Shapes: concave against convex",
    "slide": "Slide",
    "sorting": "Sorting",
    "stateflags": "State Flags",
    "statemaps": "State Maps",
    "states": "US States",
    "systeminfo-ble": "System Info: BLE",
    "systeminfo-memory": "System Info: memory",
    "tictactoe": "Tic-Tac-Toe",
    "time": "Time",
    "timezone": "Time zone picker",
    "trace": "Trace: uppercase and digits",
    "trace-lower": "Trace: lowercase",
    "trace-words": "Trace: printed words",
    "whack": "Whack",
}

# The stills the page shows, and the whole of them.
#
# There were ninety-one: a wall of them at the top, three on every game card,
# three on every system screen. They were honest and they were exhausting --
# a reader deciding whether to buy a twelve-dollar board does not need to see
# the Settings sound tab. These six are the ones that answer a question
# somebody actually arrives with: what does it look like, what does it teach
# that nothing else does, is it colourful, is it serious, do two of them
# really play each other, is it any fun. The rest still exist, are still
# generated by gen_screens.py, and still appear in the README gallery, which
# is where a reader who wants all of them should be.
HERO_STILLS = (
    "launcher-wide", "trace", "flags-country",
    "elements", "chess", "cinnamon",
)

# Stills a Home chapter shows in its figure, named in the template itself as
# screens/<name>.png. They are copied like the others, and
# validate_site_screens() holds the template and this list to each other: a
# figure naming a still that is not copied is a broken image on the page.
# tv/ and phone/ are the PC build's pictures (tools/gen_tv_screens.py).
CHAPTER_STILLS = ("phone/games", "tv/bluff", "tv/draw", "tv/games", "tv/more",
                  "tv/names", "tv/pin-drop", "tv/quiz", "tv/race", "tv/spell")

# The Games tab shows every playable game with one still and what it builds.
# A catalog id names its still in docs/screens/ except for these; check_docs.py
# reads the same table, so "does every game have a screenshot" and "which one
# does the page show" cannot disagree.
GAME_STILL_ALIASES = {
    "shapecolor": "shapes",
    "sort": "sorting",
    "fingers": "fingers-count",
    "flags": "flags-country",
}


def game_still(game_id):
    return GAME_STILL_ALIASES.get(game_id, game_id)


def read(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as handle:
        return handle.read()


def die(message):
    sys.stderr.write("gen_site.py: %s\n" % message)
    raise SystemExit(1)


def find(pattern, text, what, flags=0):
    match = re.search(pattern, text, flags)
    if not match:
        die("could not read %s -- the generator needs updating" % what)
    return match


def version():
    return find(r'BRAINO_VERSION\s+"([^"]+)"',
                read("include", "AppVersion.h"), "the version").group(1)


def card_tag(version):
    """The tag of the RG40XX V card release for this version.

    release.yml's `publish` job makes it, in the run of the v* tag, once every
    image is built and every test has passed; card-image.yml only builds the
    card, and refuses a tag that names a version. It is a release of its own
    so the page can link to the image for the version it offers rather than to
    whatever release is newest.
    """
    return "card-rg40xxv-v" + version


def pi_card_tag(version):
    """The tag of the Raspberry Pi card release for this version: both boards'
    images, built by pi-image.yml and published by release.yml's `publish`
    job, as the RG40XX V's is."""
    return "card-rpi-v" + version


def boards():
    """Every supported board, read out of platformio.ini's [board_*] sections.

    A board is supported when it has a section and an environment building the
    games firmware for it. Both are facts about platformio.ini, so both are
    read from it -- the page cannot offer a board that does not build, and
    cannot omit one that does.
    """
    ini = read("platformio.ini")
    offered = {entry["env"] for entry in VARIANTS}
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import envs as env_kinds                 # the one list of environments

    found = []
    for section in re.findall(r"^\[board_(\w+)\]", ini, re.M):
        body = re.search(r"^\[board_%s\](.*?)(?=^\[|\Z)" % re.escape(section),
                         ini, re.M | re.S).group(1)
        name = find(r'BOARD_NAME=\\"([^\\"]+)\\"', body,
                    "BOARD_NAME in [board_%s]" % section).group(1)

        envs = tuple(env for env in re.findall(
            r"^\[env:(\w+)\](?:(?!^\[).)*?\$\{board_%s\.build_flags\}"
            % re.escape(section), ini, re.M | re.S) if env in offered)
        # An `experimental` environment (tools/envs.py) is built by CI and
        # never on the page. A board whose every image is experimental is not
        # in the picker, the buying table or latest.txt; it keeps its
        # BOARD_DETAILS and VARIANTS entry, so publishing it is one word in
        # platformio.ini.
        published = tuple(env for env in envs if env_kinds.published(env, ini))
        if envs and not published:
            print("not offering board %s: its images are experimental" % section)
            continue
        envs = published
        if not envs:
            die("platformio.ini declares [board_%s] but no environment builds "
                "the games firmware for it, so the site cannot offer it. A "
                "board that can be supported must be flashable from the page "
                "-- see docs/PORTING.md." % section)

        details = BOARD_DETAILS.get(section)
        if not details:
            die("board '%s' has no BOARD_DETAILS entry in tools/gen_site.py, "
                "so the picker has no label for it. Add one." % section)

        found.append({"id": section, "name": name, "envs": envs, **details})

    if not found:
        die("platformio.ini declares no [board_*] section")
    return found


def games():
    """(title, blurb) for every playable game, in launcher order."""
    apps = playable_apps()
    if not apps:
        die("parsed no playable apps out of AppRegistry.cpp")
    return [(app.title, app.blurb) for app in apps]


def build_figures():
    """The flash and RAM lines from README's headline table.

    They cannot be derived without running a build, and check_docs.py already
    fails if README and CLAUDE.md disagree, so README is the one source.
    """
    readme = guide.text()
    flash = find(r"\|\s*Flash\s*\|\s*([^|]+?)\s*\|", readme, "the flash figure")
    ram = find(r"\|\s*RAM\s*\|\s*([^|]+?)\s*\|", readme, "the RAM figure")

    def tidy(text):
        text = text.replace("**", "").replace(" bytes", "")
        return re.sub(r"\s+", " ", text).strip()

    return tidy(flash.group(1)), tidy(ram.group(1))


def escape(text):
    return (text.replace("&", "&amp;").replace("<", "&lt;")
                .replace(">", "&gt;").replace('"', "&quot;"))


def screen_file(name):
    return "screens/%s.png" % name


def available_screen_names():
    """The stills in docs/screens/, and the PC build's pictures in its tv/
    and phone/ folders (tools/gen_tv_screens.py) named with their folder:
    tv/race."""
    directory = os.path.join(ROOT, "docs", "screens")
    names = set()
    for folder in ("", "tv", "phone"):
        where = os.path.join(directory, folder)
        if not os.path.isdir(where):
            continue
        names |= {
            (folder + "/" if folder else "") + name[:-4]
            for name in os.listdir(where)
            if name.endswith(".png") and os.path.isfile(os.path.join(where, name))
        }
    return names


GAMEPLAY_DIR = os.path.join(ROOT, "docs", "gameplay")


def gameplay_file(name):
    return "gameplay/%s.gif" % name


def available_gameplay_names():
    if not os.path.isdir(GAMEPLAY_DIR):
        return set()
    return {n[:-4] for n in os.listdir(GAMEPLAY_DIR) if n.endswith(".gif")}


def still_media(name, alt, loading, size=""):
    """A still, played: the game's animation from docs/gameplay/ where there is
    one, and its still for a reader whose system asks for reduced motion."""
    img = '<img src="%s" alt="%s" loading="%s"%s>'
    if name not in available_gameplay_names():
        return img % (screen_file(name), escape(alt), loading, size)
    return ('<picture><source srcset="%s" media="(prefers-reduced-motion: reduce)">'
            + img + '</picture>') % (screen_file(name), gameplay_file(name),
                                     escape(alt), loading, size)


def still_figure(name, class_name="still", loading="eager"):
    caption = SCREEN_CAPTIONS.get(name, name.replace("-", " ").title())
    return '<figure class="%s">%s<figcaption>%s</figcaption></figure>' % (
        class_name, still_media(name, caption, loading), escape(caption))


def render_game_wall(apps):
    """Every playable game as its own name, in launcher order, each a link to
    its card below. Derived from AppRegistry, so it cannot fall behind the
    firmware."""
    return "\n".join(
        '    <a href="#game-%s">%s</a>' % (escape(app.id), escape(app.title))
        for app in apps)


def render_not_played(kinds):
    """Which games each kind of console does not play, and why, from
    tools/console_games.py: the image leaving a game out, or the console not
    giving what the game needs. The Games tab carries it, so that tab never
    again says the same games are on every device."""
    everything = [k for k in kinds if not k["left_out"] and not k["dimmed"]]
    rest = [k for k in kinds if k["left_out"] or k["dimmed"]]
    total = kinds[0]["total"]
    names = console_games.spoken(k["name"] for k in everything)
    lines = ['  <div class="where" id="not-played">',
             '    <h3>Where a game is not played</h3>']
    if everything:
        plural = len(everything) > 1 or everything[0]["plural"]
        lines.append("    <p>%s %s all %d.</p>" % (escape(names[0].upper() + names[1:]),
                                                  "play" if plural else "plays", total))
    lines.append('    <ul>')
    for k in rest:
        parts = []
        if k["left_out"]:
            parts.append("%s %s left out of the image, for room"
                         % (escape(console_games.spoken(k["left_out"])),
                            "is" if len(k["left_out"]) == 1 else "are"))
        if k["dimmed"]:
            one = len(k["dimmed"]) == 1
            parts.append("%s %s shown dimmed, because %s %s %s"
                         % (escape(console_games.spoken(k["dimmed"])),
                            "is" if one else "are", "it" if one else "they",
                            "needs" if one else "need",
                            escape(console_games.spoken(k["lacks"], "or"))))
        lines.append('      <li><b>%s</b> %s %d: %s.</li>'
                     % (escape(k["name"][0].upper() + k["name"][1:]),
                        "play" if k["plural"] else "plays", k["played"], "; ".join(parts)))
    lines += ['    </ul>',
              '    <p>A game a device does not play keeps its tile, dimmed, and pressing it says why.</p>',
              '  </div>']
    return "\n".join(lines)


def count_word(number):
    """A count as running text says it: a word up to ten, then figures."""
    words = ("none", "one", "two", "three", "four", "five", "six", "seven",
             "eight", "nine", "ten")
    return words[number] if number < len(words) else str(number)


def console_tokens(kinds):
    """{{PLAYED_<KEY>}}, {{DIMMED_<KEY>}} and {{LEFT_OUT_<KEY>}} for each kind
    of console, and {{ELSEWHERE_<KEY>}}, the kinds that play every game its
    image leaves out, so no count or list of games or consoles on the page is
    typed. {{LEFT_OUT_COUNT_<KEY>}} is how many it leaves out, as a word."""
    tokens = []
    for k in kinds:
        key = k["key"].upper()
        tokens.append(("{{PLAYED_%s}}" % key, str(k["played"])))
        tokens.append(("{{DIMMED_%s}}" % key, escape(console_games.spoken(k["dimmed"]))))
        tokens.append(("{{LEFT_OUT_%s}}" % key, escape(console_games.spoken(k["left_out"]))))
        tokens.append(("{{LEFT_OUT_COUNT_%s}}" % key, count_word(len(k["left_out"]))))
        elsewhere = [other["name"] for other in kinds
                     if not set(k["left_out"]) & set(other["left_out"] + other["dimmed"])]
        # "Android tablets and the PC build" is one kind and two names.
        tokens.append(("{{ELSEWHERE_%s}}" % key, escape(console_games.spoken(
            name for kind in elsewhere for name in kind.split(" and ")))))
    return tokens


def inline_markdown(text):
    """The handful of inline Markdown the README's game tables use, as HTML."""
    html = escape(text)
    html = re.sub(r"`([^`]+)`", r"<code>\1</code>", html)
    html = re.sub(r"\*\*(.+?)\*\*", r"<strong>\1</strong>", html)
    html = re.sub(r"\*(.+?)\*", r"<em>\1</em>", html)
    return html.replace(" -- ", " &mdash; ")


def readme_game_groups():
    """[(heading, [(title, what_it_builds)])] from README's "The games" tables.

    README is where each game's "What it builds" is written, once; the page
    reads it rather than keeping a second copy that would drift from it.
    """
    readme = guide.text()
    section = find(r"^## The games\n(.*?)(?=^## )", readme,
                   "README's '## The games' section", re.M | re.S).group(1)
    groups = []
    for match in re.finditer(r"^### (.+?)\n(.*?)(?=^### |\Z)", section,
                             re.M | re.S):
        rows = []
        for line in match.group(2).splitlines():
            if not line.startswith("| **"):
                continue
            cells = [cell.strip() for cell in line.strip().strip("|").split("|")]
            if len(cells) != 3:
                die("README game row has %d cells, expected 3: %s"
                    % (len(cells), line[:60]))
            title = find(r"^\*\*(.+?)\*\*$", cells[0],
                         "the game name in README row %r" % cells[0]).group(1)
            rows.append((title, cells[2]))
        if rows:
            groups.append((match.group(1).strip(), rows))
    if not groups:
        die("parsed no game tables out of README's '## The games' section")
    return groups


def game_card_groups(apps=None):
    """[(heading, [(app, what_it_builds)])]: every playable game exactly once,
    grouped and ordered as README's tables group them."""
    apps = apps if apps is not None else playable_apps()
    by_title = {app.title: app for app in apps}
    seen = set()
    groups = []
    for heading, rows in readme_game_groups():
        cards = []
        for title, builds in rows:
            app = by_title.get(title)
            if app is None:
                die("README's game tables name '%s', which is not a playable "
                    "game title in AppRegistry" % title)
            if app.id in seen:
                die("README's game tables name '%s' twice" % title)
            seen.add(app.id)
            cards.append((app, builds))
        groups.append((heading, cards))
    missing = [app.title for app in apps if app.id not in seen]
    if missing:
        die("README's game tables have no row for: %s -- the Games tab takes "
            "each game's 'What it builds' from there" % ", ".join(missing))
    return groups


def game_card_stills(apps=None):
    return [game_still(app.id)
            for _, cards in game_card_groups(apps) for app, _ in cards]


# A few words more on a game's own card, for a game with something in it that
# its blurb does not say. The home page speaks of Braino as a whole and never
# of one game, so this is where such a thing is told.
GAME_NOTES = {
    "wordsearch": "A word found is scratched away letter by letter, and there is a "
                  "picture under every one: LEG is three legs, ROBIN is five robins. "
                  "Play with a list, with no list, or two players taking turns.",
    "elements": "A line goes round each family, a gas has a folded corner, and the two "
                "liquids wave along the foot of their squares. Tap one to read where "
                "you have met it, and to watch its electrons go round.",
}


def render_game_cards(apps):
    strangers = set(GAME_NOTES) - {app.id for app in apps}
    if strangers:
        die("GAME_NOTES names no such game: %s" % ", ".join(sorted(strangers)))
    out = []
    for heading, cards in game_card_groups(apps):
        out.append('  <h3 class="game-group">%s</h3>' % escape(heading))
        out.append('  <div class="game-grid">')
        for app, builds in cards:
            out.append(
                '    <article class="game" id="game-%s">\n'
                '      %s\n'
                '      <div class="text">\n'
                '        <h4>%s <small>Version %d</small></h4>\n'
                '        <p class="blurb">%s</p>\n'
                '%s'
                '        <p class="builds"><span>What it builds</span>%s</p>\n'
                '      </div>\n'
                '    </article>' % (
                    escape(app.id),
                    still_media(game_still(app.id), "%s being played" % app.title,
                                "lazy", ' width="640" height="480"'),
                    escape(app.title), app.version, escape(app.blurb),
                    '        <p class="more">%s</p>\n' % escape(GAME_NOTES[app.id])
                    if app.id in GAME_NOTES else "",
                    inline_markdown(builds)))
        out.append('  </div>')
    return "\n".join(out)


def board_facts(board):
    """Screen, touch, USB and the installer name, read out of the picker label.

    Read rather than restated, so the Get started table cannot describe a
    board differently from the dropdown the reader then has to choose from.
    """
    head, _, model = board["label"].partition(" -- ")
    parts = [p.strip() for p in head.split(",")]
    size = re.match(r"([\d.]+)-inch", parts[0])
    if not size or len(parts) < 3 or not model:
        die("BOARD_DETAILS label for '%s' is not 'N-inch, touch, USB -- model': %r"
            % (board["id"], board["label"]))
    for field in ("buy", "shop", "extra"):
        if not board.get(field):
            die("board '%s' has no '%s' in BOARD_DETAILS, so the Get started "
                "tab cannot say what it is or where to buy it" % (board["id"], field))
    return {
        "size": size.group(1),
        "touch": parts[1].replace(" touch", ""),
        "usb": parts[2].replace(" port", ""),
        "model": model.split(" (")[0],
    }


def buy_order(boards):
    """The recommended board first, then biggest screen to smallest."""
    return sorted(boards, key=lambda b: (not b.get("recommend"),
                                         -float(board_facts(b)["size"])))


# Whose shop a listing's address goes to. The word "Amazon" was typed beside
# every address, and the one to Attaky's shop said it too.
SHOPS = {"www.amazon.com": "Amazon", "shop.attaky.com": "Attaky"}


def shop_link(url):
    """A link to a listing, named after the shop its address goes to."""
    shop = SHOPS.get(urllib.parse.urlsplit(url).netloc)
    if shop is None:
        die("SHOPS does not say whose shop %s goes to" % url)
    return '<a href="%s" rel="nofollow noopener">%s</a>' % (escape(url), escape(shop))


def render_buy_pick(boards):
    """The one board the Get started tab recommends, with what to pair it with."""
    picks = [b for b in boards if b.get("recommend")]
    if len(picks) != 1:
        die("exactly one board in BOARD_DETAILS must carry 'recommend'; found %d"
            % len(picks))
    b = picks[0]
    f = board_facts(b)
    kit = ""
    if b.get("kit"):
        kit = ('      <p class="pairs">Pair it with &mdash; both optional:</p>\n'
               '      <ul class="kit">\n%s\n      </ul>\n' % "\n".join(
                   '        <li><b>%s</b> %s &middot; %s</li>'
                   % (escape(k["what"]), escape(k["name"]), shop_link(k["buy"]))
                   for k in b["kit"]))
    return (
        '  <div class="pickcard">\n'
        '    <p class="size">%s&Prime;</p>\n'
        '    <div>\n'
        '      <p class="flag">Recommended</p>\n'
        '      <h3>%s</h3>\n'
        '      <p>%s</p>\n'
        '      <p class="pick">In the installer: <b>%s</b></p>\n'
        '      <a class="btn btn-solid" href="%s" rel="nofollow noopener">See the board</a>\n'
        '%s'
        '    </div>\n'
        '  </div>' % (f["size"], escape(b["shop"]), escape(b["recommend"]),
                      escape(f["model"]), escape(b["buy"]), kit))


def render_buy_table(boards):
    """Every supported board as one row of the comparison table."""
    rows = []
    for b in buy_order(boards):
        f = board_facts(b)
        rows.append(
            '      <tr%s><td>%s&Prime;</td><td>%s</td><td>%s</td><td>%s</td>'
            '<td>%s</td><td class="model">%s</td>'
            '<td>%s</td></tr>' % (
                ' class="rec"' if b.get("recommend") else "",
                f["size"], escape(b["shop"]), escape(f["touch"]), escape(f["usb"]),
                escape(b["extra"]), escape(f["model"]), shop_link(b["buy"])))
    return "\n".join(rows)


def render_still_wall():
    return "\n".join(
        "    " + still_figure(name, "wall-still", "eager")
        for name in HERO_STILLS
    )


def validate_site_screens(apps=None):
    """Every still the page shows must exist, and every game must have a card.

    The page shows six stills on Home and one per playable game on the Games
    tab. game_card_stills() dies when a game has no row in README's game
    tables, so a new game that was never written up fails here -- which
    check_docs.py calls -- rather than in CI after the push. A still on disk
    that the page does not show is fine: the alternate screens of a game, the
    system screens and the Tall layouts live in the README gallery.
    """
    cards = set(game_card_stills(apps))
    missing = (set(HERO_STILLS) | set(CHAPTER_STILLS) | cards) - available_screen_names()
    if missing:
        die("site references missing screen still(s): %s" % ", ".join(sorted(missing)))

    # The template names its chapter stills literally; the rest are filled in.
    named = set(re.findall(r"screens/((?:tv/|phone/)?[A-Za-z0-9_-]+)\.png", read("site", "index.template.html")))
    if named != set(CHAPTER_STILLS):
        die("index.template.html names screens/ still(s) %s but CHAPTER_STILLS is %s -- "
            "keep the two the same, or the page shows an image that is not published"
            % (", ".join(sorted(named)) or "none", ", ".join(sorted(CHAPTER_STILLS)) or "empty"))

    # Every game card plays, and nothing in docs/gameplay goes unshown. A game
    # added without a sequence would sit still among the rest, which move.
    shown = set(HERO_STILLS) | cards
    played = available_gameplay_names()
    silent = cards - played
    if silent:
        die("no animation for game still(s) %s -- add a sequence to "
            "tools/gen_gameplay.py and run it" % ", ".join(sorted(silent)))
    unused = played - shown
    if unused:
        die("docs/gameplay/ has animation(s) the site does not show: %s -- "
            "remove them, or the sequence in tools/gen_gameplay.py"
            % ", ".join(sorted(unused)))


ASSET_DIR = os.path.join(ROOT, "site", "assets")

# The website's visit counter: the site code of the GoatCounter account, the
# `<code>` in https://<code>.goatcounter.com. It counts page views and clicks
# on the download and install links -- on the website, never on the console,
# whose outbound flows are a closed list (CLAUDE.md, "No data collection").
#
# Empty means no counter: no script is emitted and the Privacy tab says the
# page makes no request beyond GitHub Pages and unpkg. Setting it turns on the
# script on every page and the Privacy sentences that describe it, together,
# so the page cannot carry a counter it does not admit to, or admit to one it
# does not carry.
GOATCOUNTER_CODE = "braino"

# Counters run beside GoatCounter for a while, to compare what each one shows.
# Each is the site's own public id from that service's dashboard, and empty
# means that one is off. They are for the website only, like GoatCounter.
#   UMAMI_ID          the website id, cloud.umami.is > the site > Edit
#   CLOUDFLARE_TOKEN  the token in Web Analytics' snippet. It counts visits
#                     and load times, and has no way to count a click
UMAMI_ID = "5ab0f974-e51a-4411-b6b6-409760c682f1"
UMAMI_ERRORS_UNTIL = "2027-01-10"
CLOUDFLARE_TOKEN = "a591207ddcbb4c1aa8bfdd4282262b18"


def other_counters():
    """The names of the counters that are on beside GoatCounter. One that is
    on and that PRIVACY.md does not name stops the build."""
    found = []
    for name, value, shape in (
            ("Umami", UMAMI_ID, r"[0-9a-f]{8}(-[0-9a-f]{4}){3}-[0-9a-f]{12}"),
            ("Cloudflare Web Analytics", CLOUDFLARE_TOKEN, r"[0-9a-f]{32}")):
        if not value:
            continue
        if not re.fullmatch(shape, value):
            die("the %s id %r is not one" % (name, value))
        if name not in read("PRIVACY.md"):
            die("%s is on, and PRIVACY.md does not name it" % name)
        found.append(name)
    return found


def counter_names():
    """GoatCounter and whatever runs beside it, as a sentence lists them."""
    names = ["GoatCounter"] + other_counters()
    return names[0] if len(names) == 1 else ", ".join(names[:-1]) + " and " + names[-1]


def goatcounter_code():
    code = GOATCOUNTER_CODE.strip()
    if code and not re.fullmatch(r"[a-z0-9][a-z0-9-]*", code):
        die("GOATCOUNTER_CODE %r is not a GoatCounter site code "
            "(lower-case letters, digits and hyphens)" % code)
    return code


# The header every page shares. Its rules live once, in site/nav.css, and each
# template says {{NAV_CSS}} where they go. They were copied into seven pages
# once, the copies drifted to three different breakpoints, and at 1024px the
# nine links pushed Star on GitHub past the edge of the page.
NAV_TEMPLATES = ("index", "featured", "doc", "experimental", "android", "gamemaker")
# Nothing in the header may be fixed wider than the narrowest phone the site
# is checked at; the media query conditions themselves are not lengths of
# anything, and a pill's border-radius is not a width.
NAV_MAX_PX = 320
# What keeps the one-row layout from pushing anything off the page: the mark
# and Star never shrink, and the links may shrink and wrap between them.
NAV_REQUIRED = ((".nav .mark", "flex:none"), (".nav a.star", "flex:none"),
                (".nav ul", "min-width:0"), (".nav ul", "flex-wrap:wrap"))


# The game maker is on the site only while a release carries its installers.
# PUBLISH_GAME_MAKER in tools/release_ready.py is the one switch for both.
# While it is off its page is not written, the header has no link to it, what
# a template says between <!--MAKER--> and <!--/MAKER--> is left out, its
# installers have no address and its pictures are not copied. The template,
# the pictures and the words stay in the repository, so turning the switch on
# brings all of it back. validate_game_maker() holds a build to it, and
# check_docs.py builds the site both ways.
GAME_MAKER_PAGE = "gamemaker.html"
GAME_MAKER_NAMED = re.compile(r"game(?:[\s-]|&nbsp;)*maker", re.I)


def game_maker_on():
    return release_ready.PUBLISH_GAME_MAKER


def apply_game_maker(page):
    """Keep what a template says of the game maker, or leave it out."""
    if game_maker_on():
        return re.sub(r"[ \t]*<!--/?MAKER-->\n|<!--/?MAKER-->", "", page)
    return re.sub(r"[ \t]*<!--MAKER-->\n.*?<!--/MAKER-->\n|<!--MAKER-->.*?<!--/MAKER-->",
                  "", page, flags=re.S)


def published_templates():
    """{name: text} of every template the site is made from just now."""
    return {name: apply_game_maker(read("site", "%s.template.html" % name))
            for name in NAV_TEMPLATES
            if game_maker_on() or name + ".html" != GAME_MAKER_PAGE}


def nav_css_rules():
    """site/nav.css without its comments, the licence notice included."""
    return re.sub(r"/\*.*?\*/", "", read("site", "nav.css"), flags=re.S).strip()


def header_selectors(style):
    """The selectors in a page's own CSS that reach the site header, which is
    <nav class="nav">: the class wherever it stands in a selector, and the
    element, unless a class of its own (nav.wall) says it is another <nav>.

    It used to look for ".nav" after a space, a comma or a brace that closes,
    so a rule that came first inside a @media block was not seen, and nor was
    one written against the element. check_docs.py tries it on both kinds.
    """
    found = []
    for prelude in re.findall(r"([^{};]+)\{", re.sub(r"/\*.*?\*/", "", style, flags=re.S)):
        if prelude.strip().startswith("@"):
            continue
        for selector in prelude.split(","):
            if re.search(r"\.nav(?![\w-])|(?<![\w.#=\"'-])nav(?![\w-]|\.[\w-])", selector):
                found.append(selector.strip())
    return found


def header_room(style):
    """The rules in one <style> that leave room above a link's target. The
    header's heights are site/nav.css's to know: a page that kept a number of
    its own kept the one for a header of one row."""
    return re.findall(r"scroll-(?:margin|padding)[\w-]*\s*:[^;}]*",
                      re.sub(r"/\*.*?\*/", "", style, flags=re.S))


def growing_grids(style):
    """The one-column grids in one <style> that grow to the longest word in
    them, past the edge of a phone. minmax(0,1fr) is the one that does not."""
    return re.findall(r"grid-template(?:-columns)?\s*:\s*(?:none\s*/\s*)?1fr\s*(?=[;}])",
                      re.sub(r"/\*.*?\*/", "", style, flags=re.S))


def validate_nav_css():
    """One copy of the header's rules, and none of them able to overflow; and
    no page that a long word can widen past the window."""
    for name in NAV_TEMPLATES:
        path = "site/%s.template.html" % name
        text = read("site", "%s.template.html" % name)
        if text.count("{{NAV_CSS}}") != 1:
            die("%s must say {{NAV_CSS}} exactly once, inside its <style>, so "
                "it gets the header every other page has" % path)
        for style in re.findall(r"<style[^>]*>(.*?)</style>", text, flags=re.S):
            for selector in header_selectors(style):
                die("%s styles the header itself (%s) -- put it in site/nav.css, "
                    "which every page shares" % (path, selector))
            for rule in header_room(style):
                die("%s leaves room for the header itself (%s) -- site/nav.css does "
                    "that once for every page, at each height the header has"
                    % (path, rule))
            for rule in growing_grids(style):
                die("%s has a one-column grid of a bare 1fr (%s), which grows to the "
                    "longest word in it, past the edge of a phone -- write "
                    "minmax(0,1fr)" % (path, rule))
    rules = nav_css_rules()
    flat = re.sub(r"@media[^{]*\{", "{", rules)
    for prop, value in re.findall(r"([\w-]+)\s*:\s*([^;{}]+)", flat):
        if prop == "border-radius":
            continue
        for number in re.findall(r"(\d+(?:\.\d+)?)px", value):
            if float(number) > NAV_MAX_PX:
                die("site/nav.css sets %s:%s -- nothing in the header may be "
                    "fixed wider than %dpx, the narrowest phone"
                    % (prop, value.strip(), NAV_MAX_PX))
    if not re.search(r"(?:^|\})\s*html\s*\{[^}]*scroll-padding-top", flat):
        die("site/nav.css leaves no room above a link's target (html needs "
            "scroll-padding-top), so every heading a link goes to is behind the header")
    if not re.search(r"(?:^|\})\s*body\s*\{[^}]*overflow-wrap\s*:\s*(?:break-word|anywhere)", flat):
        die("site/nav.css lets a word too long for its line widen the page (body "
            "needs overflow-wrap:break-word), so a phone's page slides sideways")
    base = rules.split("@media", 1)[0]
    for selector, declaration in NAV_REQUIRED:
        match = re.search(r"(?:^|\})\s*%s\s*\{([^}]*)\}" % re.escape(selector), base)
        if not match or declaration not in match.group(1).replace(" ", ""):
            die("site/nav.css: %s needs %s, or the one-row header can push "
                "Star on GitHub off the page" % (selector, declaration))


# An address that was a page once, and the page it leads to now.
MOVED = {"cardgames.html": "index.html"}
MOVED_PAGE = ('<!doctype html>\n<html lang="en">\n<meta charset="utf-8">\n<title>Braino!</title>\n'
              '<meta name="robots" content="noindex">\n<link rel="canonical" href="{target}">\n'
              '<meta http-equiv="refresh" content="0; url={target}">\n'
              '<a href="{target}">Braino!</a>\n</html>\n')

# The header's links, once, for every page: (label, page, section). A link to
# a section of the home page names it; on the home page itself that section is
# a tab, and the link is written as one (id tab-<tab>, aria-controls
# panel-<tab>), because the tab script finds its tabs by those. The links were
# typed into each template once, and the copies drifted: the Android page had
# no Learning design, sent Privacy to the home page's tab and marked
# Experimental as the page it was on.
NAV_LINKS = (
    ("Home", "index.html", "top", "home"),
    ("Get started", "index.html", "start", "start"),
    ("Install", "index.html", "flash", "install"),
    ("Games", "index.html", "games", "games"),
    ("Game maker", "gamemaker.html", None, None),
    ("Privacy", "privacy.html", None, None),
    ("Learning design", "learning.html", None, None),
    ("How it works", "design.html", None, None),
    ("Community", "index.html", "community", "community"),
    ("Featured", "featured.html", None, None),
    ("Experimental", "experimental.html", None, None),
)
# Every page the header is written into, as its file name. A page whose name
# is not a link's (android.html) marks no link as the current one.
NAV_PAGES = ("index.html", "featured.html", "experimental.html", "android.html",
             "gamemaker.html", "privacy.html", "learning.html",
             "design.html")


def render_nav(page):
    """The <nav> for one page, from NAV_LINKS. The home page's Privacy is its
    tab, which says what the website itself loads; every other page links to
    the policy."""
    if page not in NAV_PAGES:
        die("render_nav: %r is not one of the site's pages (NAV_PAGES)" % page)
    home = page == "index.html"
    items = []
    for label, target, section, tab in NAV_LINKS:
        if target == GAME_MAKER_PAGE and not game_maker_on():
            continue
        if home and label == "Privacy":
            target, section, tab = "index.html", "privacy", "privacy"
        if home and section:
            items.append('    <li><a id="tab-%s" href="#%s" aria-controls="panel-%s">%s</a></li>'
                         % (tab, section, tab, label))
            continue
        href = "%s#%s" % (target, section) if section else target
        current = ' aria-current="page"' if target == page and not section else ""
        items.append('    <li><a href="%s"%s>%s</a></li>' % (href, current, label))
    mark = "#top" if home else "index.html"
    sections = ' aria-label="Sections"' if home else ""
    return ('<nav class="nav" aria-label="Page">\n'
            '  <a class="mark" href="%s"><img src="assets/braino-mark.svg" alt="" '
            'aria-hidden="true">Braino!<sup>&trade;</sup></a>\n'
            '  <ul%s>\n%s\n  </ul>\n'
            '  <a class="star" href="{{REPO}}">Star on GitHub</a>\n'
            '</nav>' % (mark, sections, "\n".join(items)))


def validate_nav_markup():
    """Every template says {{NAV}} where its header goes and writes none of
    its own, and every template carries the visit counter: the header and the
    counter are the same on every page, or a page can drift again."""
    for name in NAV_TEMPLATES:
        path = "site/%s.template.html" % name
        text = read("site", "%s.template.html" % name)
        if text.count("{{NAV}}") != 1:
            die("%s must say {{NAV}} exactly once, where its header goes, so "
                "its links are the ones every other page has (NAV_LINKS)" % path)
        if re.search(r"""<nav\b[^>]*\bclass=["']nav["']""", text):
            die("%s writes a header <nav> of its own -- the header comes from "
                "render_nav(), for {{NAV}}" % path)
        head = text.split("</head>", 1)[0]
        if text.count("{{COUNTER_SCRIPT}}") != 1 or "{{COUNTER_SCRIPT}}" not in head:
            die("%s must say {{COUNTER_SCRIPT}} exactly once, in its <head>: "
                "GOATCOUNTER_CODE counts every page or none" % path)
    links = {target for _label, target, section, _tab in NAV_LINKS if not section}
    for page in NAV_PAGES:
        if page != "index.html" and page != "android.html" and page not in links:
            die("%s is one of NAV_PAGES and has no link of its own in NAV_LINKS"
                % page)


def counter_script():
    """The GoatCounter tag for <head>, or nothing while no code is set."""
    code = goatcounter_code()
    if not code:
        return ""
    tags = ['<script data-goatcounter="https://%s.goatcounter.com/count" '
            'async src="//gc.zgo.at/count.js"></script>' % code]
    other_counters()
    if UMAMI_ID:
        tags.append('<script defer src="https://cloud.umami.is/script.js" '
                    'data-website-id="%s" data-domains="iamankushpandit.github.io" '
                    'data-exclude-hash="true" data-errors="true"></script>' % UMAMI_ID)
        # Umami hears of the page's own script errors until this day, to find a
        # browser the installer fails on. The tag is deferred, so it reads its
        # attributes after this line has run.
        tags.append("<script>if (Date.now() >= Date.parse('%s')) { "
                    "document.querySelector('script[data-website-id]').removeAttribute('data-errors'); }"
                    "</script>" % UMAMI_ERRORS_UNTIL)
    if CLOUDFLARE_TOKEN:
        tags.append('<script type="module" src="https://static.cloudflareinsights.com/beacon.min.js" '
                    'data-cf-beacon=\'{"token": "%s"}\'></script>' % CLOUDFLARE_TOKEN)
    tags.append(ALSO_COUNT)
    return "\n".join(tags)


# What every page counts besides visits, on the website only: each link and
# button pressed (a link that asks for a star under click-star-<where>, any
# other link to the repository under click-repo-<where>; whether a star was
# given only GitHub knows), each choice made in a list,
# which headings are read (read-<page>-<part>), and how long the page is in use
# (time-<page>-10s, -1m, -3m, -10m), what was being read when it was left
# (left-), and that something was copied or printed, never what. The home page
# adds the message before an install (ask-shown-, ask-closed-), a browser that
# cannot install (install-unsupported) and how an install ended
# (install-result-). GoatCounter and Umami get the same names. The
# named download, install and tab counts stay as they are: GoatCounter's own
# script takes those, and Umami is told them from here. Nothing typed is read,
# nothing is stored in the browser, and no visitor is given a number here. The
# services tell visits apart on their own servers; PRIVACY.md says how.
# It listens as the click leaves the page, not as it enters: the message before
# an install stops the first click, and only the one that goes on is counted.
ALSO_COUNT = r"""<script>
(function () {
  function whenLoaded(tell) {
    var ready = window.umami && window.goatcounter && window.goatcounter.count;
    if (ready || document.readyState === 'complete') { tell(); }
    else { window.addEventListener('load', tell, { once: true }); }
  }
  /* Umami cuts a name at fifty characters; keep the end, which tells two apart. */
  function short(name) { return name.length <= 50 ? name : name.slice(0, 37) + '~' + name.slice(-12); }
  window.alsoCount = function (name) {
    whenLoaded(function () {
      if (window.umami && window.umami.track) { 
        window.umami.track(short(name), { link: name, kind: name.split('-')[0], place: place() });
      }
    });
  };
  function count(name) {
    whenLoaded(function () {
      if (window.goatcounter && window.goatcounter.count) {
        window.goatcounter.count({ path: name, title: '', event: true });
      }
    });
    window.alsoCount(name);
  }
  window.countBoth = count;
  function slug(text) {
    return (text || '').toLowerCase().replace(/[^a-z0-9]+/g, '-').replace(/^-+|-+$/g, '').slice(0, 40).replace(/-$/, '');
  }
  var file = location.pathname.split('/').pop().replace(/\.html$/, '');
  /* The tab that is open on the home page, or the page itself. */
  function place() {
    if (file && file !== 'index') { return slug(file); }
    var panel = document.querySelector('[role="tabpanel"]:not([hidden])');
    return panel ? panel.id.replace('panel-', '') : 'home';
  }
  function where(node) {
    var box = node.closest('dialog');
    if (box) { return { ask: 'before-install', done: 'after-install' }[box.id] || slug(box.id); }
    if (node.closest('nav.nav')) { return 'header'; }
    if (node.closest('footer')) { return 'footer'; }
    return place();
  }
  /* The path, not the target: a video takes its own button's picture out of
   * the page before the click gets here. */
  function pressed(event) {
    var node = event.composedPath().filter(function (n) {
      return n.matches && n.matches('a[href],button,summary');
    })[0];
    if (!node) { return; }
    var named = node.getAttribute('data-goatcounter-click') || node.getAttribute('data-count');
    if (named) { window.alsoCount(named); return; }
    if (node.getAttribute('data-name')) { count(node.getAttribute('data-name')); return; }
    if (node.getAttribute('data-yt')) {
      count('video-' + place() + '-' + slug(node.getAttribute('aria-label')).replace(/^play-(the-)?/, ''));
      return;
    }
    if (node.getAttribute('role') === 'tab') { return; }
    if (/^https:\/\/github\.com\/[^\/]+\/Gume\/?$/.test(node.href || '')) {
      count((/\bstar\b/i.test(node.textContent + ' ' + node.getAttribute('aria-label')) ? 'click-star-' : 'click-repo-') + where(node));
      return;
    }
    var picture = node.querySelector('img');
    var label = slug(node.textContent) || slug(node.getAttribute('aria-label')) || slug(node.title) ||
      slug(picture && picture.alt);
    var card = node.closest('article[id]');
    if (label) { count('click-' + where(node) + '-' + (card ? slug(card.id) + '-' : '') + label); }
  }
  document.addEventListener('click', pressed);
  document.addEventListener('auxclick', function (event) { if (event.button === 1) { pressed(event); } });
  document.addEventListener('copy', function () {
    var at = (getSelection() || {}).anchorNode;
    at = at && (at.nodeType === 1 ? at : at.parentElement);
    if (at) { count('copy-' + place() + (at.closest('pre,code') ? '-command' : '-text')); }
  });
  addEventListener('beforeprint', function () { count('print-' + place()); });
  document.addEventListener('change', function (event) {
    var box = event.target;
    if (box.nodeName === 'SELECT' && box.id) { count('choose-' + slug(box.id) + '-' + slug(box.value)); }
  });

  /* Once a second, while the page is in view and somebody has moved, pressed
   * or scrolled in the last minute: add the second to the page and to the
   * heading being read, and count each mark once as it is passed. */
  var MARKS = { 10: '10s', 60: '1m', 180: '3m', 600: '10m' };
  var spent = {};
  /* A long scroll through every heading may not use up the month's allowance. */
  var HEADINGS = 12;
  var headings = 0;
  var lastRead = '';
  addEventListener('pagehide', function () { if (lastRead) { count('left-' + lastRead); } });
  var active = Date.now();
  ['scroll', 'pointermove', 'pointerdown', 'keydown', 'touchstart'].forEach(function (kind) {
    addEventListener(kind, function () { active = Date.now(); }, { passive: true, capture: true });
  });
  function add(name, last) {
    spent[name] = (spent[name] || 0) + 1;
    if (MARKS[spent[name]] && spent[name] <= last) { count(name + '-' + MARKS[spent[name]]); }
  }
  setInterval(function () {
    var watching = document.activeElement && document.activeElement.nodeName === 'IFRAME';
    if (document.visibilityState !== 'visible' || (!watching && Date.now() - active > 60000)) { return; }
    add('time-' + place(), 600);
    if (document.querySelector('dialog[open]')) { return; }
    var reading = null;
    document.querySelectorAll('h1,h2').forEach(function (head) {
      if (head.offsetParent && !head.closest('dialog') && head.getBoundingClientRect().top < innerHeight * 0.6) { reading = head; }
    });
    if (reading) {
      var part = reading.closest('section[id]');
      lastRead = place() + '-' + (part ? part.id : slug(reading.innerText));
      if (!spent['read-' + lastRead] && ++headings > HEADINGS) { return; }
      add('read-' + lastRead, 60);
    }
  }, 1000);
})();
</script>"""


def counter_privacy_intro():
    """The Privacy intro's sentence about the website's own counter."""
    if not goatcounter_code():
        return ""
    return (" This website, not the console, counts visits, what is clicked, which "
            "parts are read and for how long, with %s. It sets no cookies and does "
            "not ask who you are." % counter_names())


def counter_page_requests():
    """The "This page" card's account of what the page loads."""
    if not goatcounter_code():
        return ("Those two are the only requests this page makes on load "
                "&mdash; no analytics, no ad trackers, no cookies, no fonts "
                "from anybody else.")
    return ("Besides those two, this website counts visits, the tabs, links and "
            "buttons that are pressed, which parts are read and for how long, with "
            "%s. There are no ad trackers, no cookies and no fonts from anybody else."
            % counter_names())


# What a click on a download or install link is counted as. One scheme on
# every page and for every platform, so the counts read side by side:
#
#     <install|download>-<channel>-<target>[-<file>]
#
#   channel  how it reaches a console: `firmware` (an ESP32 board, from the
#            installer), `card` (a whole card: the RG40XX V, the Raspberry
#            Pi), `cardgames` (the card games' zip), `experimental` (a build
#            on the Experimental page), `poster`, `gamemaker` (the game
#            maker, for a computer rather than a console).
#   target   the board, spelt as its release asset is: rg40xxv, rpizerow,
#            rpizero2w; an ESP32 board's id and environment, filled in by the
#            page's script for the board chosen, `unset` until it has; an
#            Experimental build's id; `rpi` for the Pi release both boards
#            share; `all` for the one zip every console takes; for the game
#            maker, the computer it installs on (windows, fydeos -- which is
#            ChromeOS too). A Pi board is also its
#            architecture -- rpizerow is the 32-bit (armhf) image, rpizero2w
#            the 64-bit (arm64) one -- so per board is per architecture. Were
#            one board ever offered both, the architecture goes after the
#            board (rpizero2w-armhf), never instead of it.
#   file     what the link fetches: img, sha256, update, updater (the file
#            that puts an update on a card), writecard, release,
#            zip, pdf, exe, sh, or a firmware part's file name.
#
# The version follows the name after an `@`: install-firmware-e32r28t1-app@5.16.0.
# It used to be the event's title alone, so that a link kept one count across
# releases, but GoatCounter keeps the first title it sees for a name: every
# install after 5.16.0 still read 5.14.0 (issue 341). Each release is now a
# row of its own, an older release installed from the picker is told apart,
# and one board's count over all releases is the sum of its rows. The title
# still carries the version, for whoever reads a single row.
#
# validate_counted_links() refuses a page with a download or install link
# that carries no such name, and check_docs.py runs it over the templates.
COUNT_CHANNELS = ("firmware", "card", "cardgames", "experimental", "poster", "gamemaker")
COUNT_NAME = re.compile(r"(install|download)-(%s)(-[a-z0-9][a-z0-9_.]*)+"
                        r"(@[0-9][0-9A-Za-z.+-]*)?"
                        % "|".join(COUNT_CHANNELS))

# The Raspberry Pi boards with an image of their own, and what each image is
# built for (host/<board>/configs/braino_<board>_defconfig).
PI_BOARDS = (("rpizerow", "armhf"), ("rpizero2w", "arm64"))


def count_click(name, version=None):
    """The attributes that make GoatCounter count a click on a link or a
    button as the event `name`, with `@<version>` after it when the link
    belongs to a release. Inert while no counter is set."""
    if "@" in name or not COUNT_NAME.fullmatch(name):
        die("%r is not a count name: <install|download>-<channel>-<target>"
            "[-<file>], channel one of %s; the version is passed on its own"
            % (name, ", ".join(COUNT_CHANNELS)))
    if version:
        name += "@" + version
        if not COUNT_NAME.fullmatch(name):
            die("%r is not a version a count name can carry" % version)
    attrs = ' data-goatcounter-click="%s"' % escape(name)
    if version:
        attrs += ' data-goatcounter-title="%s"' % escape(version)
    return attrs


def download_links(repo, release):
    """Every download link the pages' own text carries, by the key a
    template names it with: `<a {{DOWNLOAD:card-rg40xxv-img}}>`. The key is
    the event name without its `download-`, so the name, the address and the
    version are written once, here, and a template says only where the link
    goes in a sentence. Each value is (href, version), the version None for
    a link that belongs to no release."""
    card, pi, tag = card_tag(release), pi_card_tag(release), "v" + release

    def asset(release_tag, name):
        return "%s/releases/download/%s/%s" % (repo, release_tag, name)

    links = {
        "card-rg40xxv-img": (asset(card, "braino-rg40xxv.img.gz"), card),
        "card-rg40xxv-sha256": (asset(card, "braino-rg40xxv.sha256"), card),
        "card-rg40xxv-writecard": (asset(card, "write-card.ps1"), card),
        "card-rg40xxv-updater": (asset(card, "Update-Braino-Card.cmd"), card),
        "card-rpi-updater": (asset(pi, "Update-Braino-Card.cmd"), pi),
        "card-rg40xxv-release": ("%s/releases/tag/%s" % (repo, card), card),
        "card-rpi-release": ("%s/releases/tag/%s" % (repo, pi), pi),
        "cardgames-all-zip": (asset(tag, "braino-%s-card-games.zip" % release), tag),
        # Attaky's own firmware site, which installs Braino on the deck.
        "firmware-attaky-fwstore": (
            "https://fwstore.attaky.com/en/normol_index/firmware_details/75", None),
        "poster-devices-pdf": ("assets/braino-poster-A2-devices.pdf", None),
        "poster-makers-pdf": ("assets/braino-poster-A2-makers.pdf", None),
    }
    # The game maker's installers, on the release (game-maker-installer.yml)
    # only while its switch is on.
    if game_maker_on():
        for key, name in (("windows-exe", "windows-x64.exe"),
                          ("windows-sha256", "windows-x64.exe.sha256"),
                          ("fydeos-sh", "fydeos.sh"),
                          ("fydeos-sha256", "fydeos.sh.sha256")):
            links["gamemaker-" + key] = (
                asset(tag, "braino-%s-game-maker-%s" % (release, name)), tag)
    for board, _arch in PI_BOARDS:
        links["card-%s-img" % board] = (asset(pi, "braino-%s.img.gz" % board), pi)
        links["card-%s-sha256" % board] = (asset(pi, "braino-%s.sha256" % board), pi)
        links["card-%s-update" % board] = (asset(pi, "braino-%s-update.zip" % board), pi)
    # Every release-bound link is counted under the release's own version,
    # whichever tag its file sits under: the card tags are that version too.
    return {key: (href, release if tag_of else None)
            for key, (href, tag_of) in links.items()}


DOWNLOAD_PLACEHOLDER = re.compile(r"\{\{DOWNLOAD:([a-z0-9_.-]+)\}\}")


def expand_downloads(page, links):
    """Fill every {{DOWNLOAD:<key>}} with its href and count attributes."""
    def fill(match):
        key = match.group(1)
        if key not in links:
            die("a template asks for download link %r, which download_links() "
                "does not define" % key)
        href, version = links[key]
        return 'href="%s"%s' % (escape(href), count_click("download-" + key, version))
    page = DOWNLOAD_PLACEHOLDER.sub(fill, page)
    if "{{DOWNLOAD" in page:
        die("a {{DOWNLOAD:...}} placeholder is malformed: the key is lower-case "
            "letters, digits, dots, underscores and hyphens")
    return page


def validate_download_keys(templates, links):
    """Both directions, as for the assets: a key no template uses is a link
    nobody can click, and one a template uses that is not defined fails in
    expand_downloads()."""
    used = set()
    for text in templates:
        used |= set(DOWNLOAD_PLACEHOLDER.findall(text))
    unused = set(links) - used
    if unused:
        die("download_links() defines link(s) no template uses: %s -- use them "
            "or remove them" % ", ".join(sorted(unused)))


# What makes a link a download link: it fetches a release's asset or opens a
# release, it carries the `download` attribute, or it names a file of a kind
# a visitor takes away. An install link is esp-web-tools' activate button.
DOWNLOAD_HREF = re.compile(r"/releases/(download|tag)/|/releases/latest\b")
DOWNLOAD_SUFFIXES = (".bin", ".gz", ".zip", ".sha256", ".ps1", ".cmd", ".pdf",
                     ".img", ".wasm", ".xz", ".tar", ".elf", ".exe", ".sh")


def uncounted_links(html):
    """Every download or install link in `html` without a count name in the
    scheme above, as one line each. It reads rendered pages and templates
    alike, and the links a page's script builds: those carry data-count,
    because GoatCounter binds data-goatcounter-click once, on load."""
    problems = []
    for match in re.finditer(r"<(a|button)\b([^>]*)>", html):
        kind, attrs = match.group(1), match.group(2)
        href = re.search(r'\bhref="([^"]*)"', attrs)
        href = href.group(1) if href else ""
        path = href.split("#", 1)[0].split("?", 1)[0].lower()
        if kind == "button":
            wanted = "install" if 'slot="activate"' in attrs else None
        elif (re.search(r"\sdownload(?=[\s>='\"]|$)", attrs)
              or DOWNLOAD_HREF.search(href) or path.endswith(DOWNLOAD_SUFFIXES)):
            wanted = "download"
        else:
            wanted = None
        if not wanted:
            continue
        name = re.search(r'\bdata-(?:goatcounter-click|count)="([^"]*)"', attrs)
        line = html.count("\n", 0, match.start()) + 1
        where = "line %d, <%s %s>" % (line, kind, " ".join(attrs.split())[:90])
        if not name:
            problems.append("%s link with no count name: %s" % (wanted, where))
            continue
        value = name.group(1)
        if "'" in value:
            # Built by a script: only the part before the first join is
            # fixed text, and it must already say the action and channel.
            fixed = value.split("'", 1)[0]
            ok = re.fullmatch(r"(install|download)-(%s)-" % "|".join(COUNT_CHANNELS), fixed)
        else:
            ok = COUNT_NAME.fullmatch(value)
        if not ok or not value.startswith(wanted + "-"):
            problems.append("%s link counted as %r, which is not a %s-<channel>-"
                            "<target>[-<file>] name: %s" % (wanted, value, wanted, where))
    # The name a script gives a button is the one a click is counted as, so it
    # is held to the scheme too: what it starts with is all that is fixed.
    for match in re.finditer(r"setAttribute\(\s*'data-goatcounter-click'\s*,\s*('[^']*'|[^\s'])",
                             html):
        starts = match.group(1).strip("'")
        if not re.match(r"(install|download)-(%s)-" % "|".join(COUNT_CHANNELS), starts):
            problems.append("a script counts clicks as %s..., which does not start a "
                            "<install|download>-<channel>-<target> name: line %d"
                            % (match.group(1), html.count("\n", 0, match.start()) + 1))
    return problems


def refuse_uncounted(page_name, html):
    problems = uncounted_links(html)
    if problems:
        die("%s has download or install links GoatCounter cannot tell apart "
            "(see count_click()):\n  %s" % (page_name, "\n  ".join(problems)))


def validate_counted_links(repo=REPO_URL):
    """Every template, with its download links expanded, one Experimental card
    as the Pages build writes it, and the pages rendered from documents, all
    through uncounted_links(). build() looks at the finished pages; this names
    the line of the template, and shows a card when no build waits for one."""
    release = version()
    links = download_links(repo, release)
    templates = published_templates()
    validate_download_keys(templates.values(), links)
    for name, text in templates.items():
        refuse_uncounted("site/%s.template.html" % name, expand_downloads(text, links))
    sample = {"id": "sample", "run": 1, "issue": 1, "branch": "fix/sample",
              "added": "2026-01-01", "title": "A sample", "test": "Nothing."}
    for chip in sorted({detail["chip"] for detail in BOARD_DETAILS.values()}):
        card = experimental_card(sample, {"chip": chip, "label": "A board"},
                                 ("experimental/sample", release), repo)
        refuse_uncounted("an Experimental card (%s)" % chip, card)
    for name, source, _title, _description in doc_pages.PAGES:
        source = source.replace(os.sep, "/")
        try:
            _, body = doc_pages.render(doc_pages.read(source), source, repo)
        except doc_pages.DocError:
            continue                    # gen_site.py reports that one itself
        refuse_uncounted(name, body)


def referenced_assets(template):
    """Every assets/<file> the page asks for, by name.

    The photos, the hero video and the poster are the one part of this page
    that is *not* derived from the firmware -- so they are the one part that
    can rot with nothing noticing. A src that points at nothing is a broken
    image on the landing page; a file nobody points at is weight in every
    clone, forever. Both are caught below.
    """
    return set(re.findall(r"assets/([A-Za-z0-9._-]+)", template))


def available_assets():
    if not os.path.isdir(ASSET_DIR):
        return set()
    return {
        name for name in os.listdir(ASSET_DIR)
        if os.path.isfile(os.path.join(ASSET_DIR, name))
    }


def validate_assets():
    """Both directions, over every template at once: a picture only the
    Android page shows is not an orphan, and nor is one of the game maker's
    while its page is held back."""
    available = available_assets()
    referenced = set()
    for name in NAV_TEMPLATES:
        referenced |= referenced_assets(read("site", "%s.template.html" % name))
    # The posters' addresses are in download_links(), not in a template.
    for href, _title in download_links(REPO_URL, version()).values():
        referenced |= referenced_assets(href)
    missing = referenced - available
    if missing:
        die("the page references missing site/assets file(s): %s"
            % ", ".join(sorted(missing)))
    unused = available - referenced
    if unused:
        die("site/assets file(s) the page never references: %s -- reference "
            "them or delete them" % ", ".join(sorted(unused)))


def dead_links(pages):
    """Links from one page of the site to another, or to a place on one, that
    lead nowhere: `pages` is {file name: html}. A link to a page that is not
    on the site is a 404, which is what every link to the game maker's page
    would have been in a release that holds it back."""
    ids = {name: set(re.findall(r'\bid="([^"]+)"', html)) for name, html in pages.items()}
    problems = []
    for name, html in sorted(pages.items()):
        for href in re.findall(r'<a\b[^>]*?\shref="([^"]*)"', html):
            target, _, place = href.partition("#")
            target = target or name
            if not re.fullmatch(r"[\w-]+\.html", target):
                continue        # somewhere else, or a file
            if target not in pages:
                problems.append("%s links to %s, which is not on the site" % (name, target))
            elif place and place not in ids[target]:
                problems.append("%s links to %s#%s, and nothing there has that id"
                                % (name, target, place))
    return problems


def validate_game_maker(pages):
    """The finished pages say of the game maker what its switch says."""
    for name, html in sorted(pages.items()):
        if "MAKER-->" in html:
            die("%s has a <!--MAKER--> or <!--/MAKER--> without its other half" % name)
    if game_maker_on():
        for name, html in sorted(pages.items()):
            if 'href="%s"' % GAME_MAKER_PAGE not in html:
                die("%s has no link to %s, and PUBLISH_GAME_MAKER in "
                    "tools/release_ready.py is on" % (name, GAME_MAKER_PAGE))
        return
    for name, html in sorted(pages.items()):
        found = GAME_MAKER_NAMED.search(html)
        if found:
            die("%s names the game maker (\"%s\"), which is held back "
                "(PUBLISH_GAME_MAKER in tools/release_ready.py) -- put it "
                "between <!--MAKER--> and <!--/MAKER--> in its template"
                % (name, " ".join(html[max(0, found.start() - 40):found.end() + 20].split())))


# ---------------------------------------------------------------------------
# The Featured page.
#
# Coverage is the one part of the site that describes other people's pages,
# and other people's pages move, paywall, get edited and disappear. A list of
# links would rot into a list of claims. So every entry in site/featured.json is
# backed by three things that stay true after the original has gone: the date
# the piece was published, a screenshot of it taken on a stated date and kept
# in site/featured/, and the SHA-256 of that screenshot -- so that the image on
# the page is verifiably the one that was captured, not one swapped in later.
# A Wayback Machine copy is recorded where one could be made.
#
# Only coverage by people unconnected to the project goes in: the pages the
# project posts itself are not it being picked up. Both directions are checked, as with the stills and the assets: an entry
# whose screenshot is missing is a card with a hole in it, and a screenshot
# nobody references is weight in every clone. A checksum that does not match
# is the worst of the three, because it means the evidence was replaced.
# ---------------------------------------------------------------------------

FEATURED_INDEX = os.path.join(ROOT, "site", "featured.json")
FEATURED_DIR = os.path.join(ROOT, "site", "featured")
FEATURED_REQUIRED = ("id", "outlet", "title", "byline", "url", "published",
                     "archive", "screenshot", "captured", "sha256", "width",
                     "height")


def featured_entries():
    """Every featured entry, validated, newest first. die()s on the first fault.

    Validation lives here rather than in check_docs.py so that the Pages build
    and the local check cannot disagree about what a well-formed entry is --
    the same reason validate_site_screens() is the authority for the stills.
    """
    if not os.path.isfile(FEATURED_INDEX):
        die("site/featured.json is missing")
    with open(FEATURED_INDEX, encoding="utf-8") as handle:
        entries = json.load(handle)["entries"]

    seen = set()
    for entry in entries:
        missing = [key for key in FEATURED_REQUIRED if key not in entry]
        if missing:
            die("featured entry %r lacks %s" % (entry.get("id"), ", ".join(missing)))
        if entry["id"] in seen:
            die("featured entry id %r appears twice" % entry["id"])
        seen.add(entry["id"])
        if not re.fullmatch(r"[a-z0-9-]+", entry["id"]):
            die("featured entry id %r: lower-case letters, digits and hyphens only"
                % entry["id"])
        try:
            datetime.date.fromisoformat(entry["published"])
        except ValueError:
            die("featured entry %r: published %r is not an ISO date"
                % (entry["id"], entry["published"]))
        if not re.fullmatch(r"\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}Z", entry["captured"]):
            die("featured entry %r: captured %r is not an ISO UTC timestamp"
                % (entry["id"], entry["captured"]))
        if entry["captured"][:10] < entry["published"]:
            die("featured entry %r: captured before it was published" % entry["id"])
        if not entry["url"].startswith("https://"):
            die("featured entry %r: url must be https" % entry["id"])
        if entry["archive"] is not None and not entry["archive"].startswith(
                "https://web.archive.org/web/"):
            die("featured entry %r: archive must be a Wayback Machine URL or null"
                % entry["id"])
        if entry["screenshot"] != entry["id"] + ".jpg":
            die("featured entry %r: screenshot must be <id>.jpg" % entry["id"])
        path = os.path.join(FEATURED_DIR, entry["screenshot"])
        if not os.path.isfile(path):
            die("featured entry %r: site/featured/%s is missing"
                % (entry["id"], entry["screenshot"]))
        with open(path, "rb") as handle:
            digest = hashlib.sha256(handle.read()).hexdigest()
        if digest != entry["sha256"]:
            die("featured entry %r: site/featured/%s does not match its recorded "
                "SHA-256 -- the evidence was replaced; recapture it and record "
                "the new hash and date" % (entry["id"], entry["screenshot"]))

    on_disk = set()
    if os.path.isdir(FEATURED_DIR):
        on_disk = {name for name in os.listdir(FEATURED_DIR)
                   if os.path.isfile(os.path.join(FEATURED_DIR, name))}
    orphans = on_disk - {e["screenshot"] for e in entries}
    if orphans:
        die("site/featured file(s) no featured entry references: %s -- add the entry "
            "or delete them" % ", ".join(sorted(orphans)))

    return sorted(entries, key=lambda e: (e["published"], e["id"]), reverse=True)


def validate_featured():
    featured_entries()


def long_date(iso):
    d = datetime.date.fromisoformat(iso)
    return "%d %s %d" % (d.day, d.strftime("%B"), d.year)


def featured_card(entry):
    alt = ('    <p class="alt">%s</p>\n' % escape(entry["title_en"])
           if entry.get("title_en") else "")
    if entry["archive"]:
        archive = '<a href="%s" data-name="click-featured-%s-wayback">Wayback Machine copy</a>' % (
            escape(entry["archive"]), escape(entry["id"]))
    else:
        archive = '<span class="none">none yet</span>'
    captured = datetime.datetime.strptime(entry["captured"], "%Y-%m-%dT%H:%M:%SZ")
    return "\n".join([
        '  <article class="card" id="%s">' % escape(entry["id"]),
        '    <a class="shot" href="featured/%s" data-name="click-featured-%s-screenshot" aria-label="Screenshot of %s, full size">'
        % (escape(entry["screenshot"]), escape(entry["id"]), escape(entry["outlet"])),
        '      <img src="featured/%s" width="%d" height="%d" loading="lazy" alt="Screenshot of %s: %s">'
        % (escape(entry["screenshot"]), entry["width"], entry["height"],
           escape(entry["outlet"]), escape(entry["title"])),
        '    </a>',
        '    <div class="body">',
        '    <p class="outlet">%s</p>' % escape(entry["outlet"]),
        '    <h3><a href="%s" data-name="click-featured-%s-article">%s</a></h3>'
        % (escape(entry["url"]), escape(entry["id"]), escape(entry["title"])),
        alt + '    <p class="by">%s &middot; %s</p>'
        % (escape(entry["byline"]), long_date(entry["published"])),
        '    <dl>',
        '      <dt>Published</dt><dd><time datetime="%s">%s</time></dd>'
        % (entry["published"], long_date(entry["published"])),
        '      <dt>Screenshot</dt><dd><time datetime="%s">%s, %s UTC</time></dd>'
        % (entry["captured"], long_date(captured.date().isoformat()),
           captured.strftime("%H:%M")),
        '      <dt>SHA-256</dt><dd><code>%s</code></dd>' % entry["sha256"],
        '      <dt>Archive</dt><dd>%s</dd>' % archive,
        '      <dt>Original</dt><dd><a href="%s" data-name="click-featured-%s-article">%s</a></dd>'
        % (escape(entry["url"]), escape(entry["id"]), escape(re.sub(r"^https://(www\.)?", "", entry["url"]))),
        '    </dl>',
        '    </div>',
        '  </article>',
    ])


def render_featured_cards(entries):
    return "\n".join(featured_card(e) for e in entries)


# The pieces Home shows under "Picked up by": the articles and videos with
# the widest reach. Every entry is on featured.html; this is only the strip.
HOME_FEATURED = ("hackaday", "geekygadgets", "hacktuber", "fabscene", "dailydev", "cydhub")


def render_featured_teaser(entries):
    """The strip on the landing page: outlet, title and date, linking to the card."""
    return "\n".join(
        '    <a class="clip" href="featured.html#%s" data-name="click-home-featured-%s">'
        '<b>%s</b><span>%s</span><time datetime="%s">%s</time></a>'
        % (escape(e["id"]), escape(e["id"]), escape(e["outlet"]), escape(e.get("title_en") or e["title"]),
           e["published"], long_date(e["published"]))
        for e in entries)

# ---------------------------------------------------------------------------
# Experimental builds: a build that is not a release, offered from the page
# because the maintainer wants somebody holding a particular board to test it.
#
# site/experimental.json lists them. Each names the CI run and artifact the
# image comes from -- the build job attaches every product image to its run,
# packed by tools/pack_release.py -- and the Pages workflow downloads them
# into site/_experimental/<id>/ before this runs. The bytes offered are the
# bytes CI built, never a rebuild; the page cannot offer one the run did not
# produce, because the download fails first.
EXPERIMENTAL_INDEX = os.path.join(ROOT, "site", "experimental.json")
EXPERIMENTAL_CACHE = os.path.join(ROOT, "site", "_experimental")
EXPERIMENTAL_REQUIRED = ("id", "title", "board", "env", "chip", "label",
                         "issue", "branch", "run", "artifact", "added", "test")
# How long CI keeps an attached image: `retention-days` on ci.yml's "Attach
# ... to the run" step, which check_docs.py holds this to. Past it `gh run
# download` fails, and with it every Pages deploy, by design. So an entry is
# aged: check_docs.py warns from EXPERIMENTAL_WARN_DAYS and fails from the
# retention on. The age counts from `run_created`, the day the run was
# created (`gh api repos/<repo>/actions/runs/<run> --jq .created_at`), which
# an entry should carry; without it, from `added` less a margin, because an
# entry is written after its run -- the first one, two days after.
EXPERIMENTAL_RETENTION_DAYS = 30
EXPERIMENTAL_WARN_DAYS = 25
EXPERIMENTAL_ADDED_MARGIN_DAYS = 5


def utc_today():
    """Today in UTC, the calendar GitHub dates a run in."""
    return datetime.datetime.now(datetime.timezone.utc).date()
# pack_release.py names every part braino-<version>-<board>-<env>-<part>.bin.
# The version is read back out of the name so the manifest can say which
# source the image was built from; the merged image is not a part.
EXPERIMENTAL_PART = re.compile(
    r"^braino-(?P<version>.+?)-(?P<board>[a-z0-9_]+)-(?P<env>[a-z0-9_]+)"
    r"-(?P<part>bootloader|partitions|boot_app0|firmware)\.bin$")


def experimental_builds(supported):
    """Every experimental build, validated, newest first. die()s on a fault.

    Validation lives here, as it does for the Featured page, so the Pages
    build and check_docs.py cannot disagree about what a well-formed entry
    is.

    An entry carries its own `chip` and `label`, because the board it is for
    may not be in this tree yet: the first experimental build was a NEW
    board, on a branch, and the page is published from main, which did not
    have it. When the tree does know the board, the entry's chip and label
    have to agree with BOARD_DETAILS and its env has to be one the installer
    offers -- the same board described two ways is how an image ends up
    mislabelled. The run and artifact are what CI attached the build to.
    """
    if not os.path.isfile(EXPERIMENTAL_INDEX):
        die("site/experimental.json is missing")
    with open(EXPERIMENTAL_INDEX, encoding="utf-8") as handle:
        builds = json.load(handle)["builds"]
    by_id = {target["id"]: target for target in supported}

    seen = set()
    for build in builds:
        missing = [key for key in EXPERIMENTAL_REQUIRED if key not in build]
        if missing:
            die("experimental build %r lacks %s" % (build.get("id"), ", ".join(missing)))
        if build["id"] in seen:
            die("experimental build id %r appears twice" % build["id"])
        seen.add(build["id"])
        if not re.fullmatch(r"[a-z0-9-]+", build["id"]):
            die("experimental build id %r: lower-case letters, digits and hyphens only"
                % build["id"])
        if not re.fullmatch(r"[a-z0-9_]+", build["board"]):
            die("experimental build %r: board %r is not a [board_*] section id"
                % (build["id"], build["board"]))
        if not re.fullmatch(r"[a-z0-9_]+", build["env"]):
            die("experimental build %r: env %r is not an environment name"
                % (build["id"], build["env"]))
        if build["chip"] not in BOOTLOADER_OFFSET:
            die("experimental build %r: chip %r has no bootloader offset -- "
                "one of %s" % (build["id"], build["chip"],
                               ", ".join(sorted(BOOTLOADER_OFFSET))))
        if not build["label"].strip():
            die("experimental build %r: say which board it is for (label)"
                % build["id"])
        known = by_id.get(build["board"])
        if known:
            if build["env"] not in known["envs"]:
                die("experimental build %r: env %r is not one the installer "
                    "offers for board %r" % (build["id"], build["env"], build["board"]))
            if build["chip"] != known["chip"]:
                die("experimental build %r: chip %r disagrees with BOARD_DETAILS "
                    "(%r)" % (build["id"], build["chip"], known["chip"]))
            if build["label"] != known["label"]:
                die("experimental build %r: label disagrees with BOARD_DETAILS "
                    "for board %r -- copy it" % (build["id"], build["board"]))
        for key in ("issue", "run"):
            if not isinstance(build[key], int) or build[key] <= 0:
                die("experimental build %r: %s must be a positive integer"
                    % (build["id"], key))
        for key in ("added", "run_created"):
            if key not in build:
                continue
            try:
                datetime.date.fromisoformat(build[key])
            except (TypeError, ValueError):
                die("experimental build %r: %s %r is not an ISO date (YYYY-MM-DD)"
                    % (build["id"], key, build[key]))
            if datetime.date.fromisoformat(build[key]) > utc_today():
                die("experimental build %r: %s %s is in the future"
                    % (build["id"], key, build[key]))
        if not build["artifact"].startswith("braino-"):
            die("experimental build %r: artifact %r is not one CI attaches "
                "(braino-<env>)" % (build["id"], build["artifact"]))
        if not build["test"].strip():
            die("experimental build %r: say what to test" % build["id"])

    return sorted(builds, key=lambda b: (b["added"], b["id"]), reverse=True)


def validate_experimental():
    return experimental_builds(boards())


def experimental_age(build):
    """(days, what they count from) for one validated entry: how old its CI
    run's image is, or at least is, as far as the entry can say."""
    today = utc_today()
    if "run_created" in build:
        return (today - datetime.date.fromisoformat(build["run_created"])).days, \
            "run %d was created %s" % (build["run"], build["run_created"])
    start = datetime.date.fromisoformat(build["added"]) - \
        datetime.timedelta(days=EXPERIMENTAL_ADDED_MARGIN_DAYS)
    return (today - start).days, \
        "the entry has no run_created; added %s less %d days" % (
            build["added"], EXPERIMENTAL_ADDED_MARGIN_DAYS)


def publish_experimental(out, build, target):
    """Copy one experimental build's four parts into the site, and write its
    manifest. Returns (directory, version) or None when the download is not
    there.

    Locally the cache is normally absent and the card says so; in the Pages
    workflow the download step has already failed if it is, so a card without
    a button is never published. A build with some parts and not others is
    refused the same way a cached release is: a partial image fails after the
    board is already erased.
    """
    source = os.path.join(EXPERIMENTAL_CACHE, build["id"])
    if not os.path.isdir(source):
        return None
    found = {}
    version = None
    for name in os.listdir(source):
        match = EXPERIMENTAL_PART.match(name)
        if not match:
            continue
        if match.group("env") != build["env"]:
            die("experimental build %r: %s is a %s image, not %s -- the wrong "
                "artifact was downloaded" % (build["id"], name,
                                             match.group("env"), build["env"]))
        found[match.group("part") + ".bin"] = os.path.join(source, name)
        version = match.group("version")
    missing = [name for name, _ in PARTS if name not in found]
    if missing:
        die("experimental build %r: site/_experimental/%s lacks %s -- a build "
            "with a part missing fails after the board is erased, so it is not "
            "published" % (build["id"], build["id"], ", ".join(missing)))
    directory = "experimental/%s" % build["id"]
    dest = os.path.join(out, *directory.split("/"))
    os.makedirs(dest, exist_ok=True)
    for name, _offset in PARTS:
        shutil.copyfile(found[name], os.path.join(dest, name))
    manifest = manifest_for(target, {"name": "Braino! (experimental)"},
                            "%s, %s" % (version, build["branch"]))
    with open(os.path.join(dest, "manifest.json"), "w", encoding="utf-8") as handle:
        json.dump(manifest, handle, indent=2)
    return directory, version


def experimental_card(build, target, published, repo):
    run_url = "%s/actions/runs/%d" % (repo, build["run"])
    issue_url = "%s/issues/%d" % (repo, build["issue"])
    branch_url = "%s/tree/%s" % (repo, build["branch"])
    chip = target["chip"].lower().replace("-", "")
    lines = [
        '  <article class="card" id="%s">' % build["id"],
        '    <div class="body">',
        '      <p class="kicker">Not a release &middot; added %s</p>' % long_date(build["added"]),
        '      <h3>%s</h3>' % escape(build["title"]),
        '      <p class="board">For: %s</p>' % escape(target["label"]),
        '      <p class="test"><b>What to look at</b>%s</p>' % escape(build["test"]),
        '      <dl>',
        '        <dt>Asked for in</dt><dd><a href="%s">issue %d</a></dd>' % (issue_url, build["issue"]),
        '        <dt>Built from</dt><dd><a href="%s"><code>%s</code></a>, <a href="%s">CI run %d</a></dd>'
        % (branch_url, escape(build["branch"]), run_url, build["run"]),
    ]
    if published:
        directory, version = published
        lines.append('        <dt>Version</dt><dd><code>%s</code></dd>' % escape(version))
        lines.append('      </dl>')
        lines += [
            '      <div class="install">',
            '        <esp-web-install-button manifest="%s/manifest.json">' % directory,
            '          <button slot="activate" type="button"%s>Install this build</button>'
            % count_click("install-experimental-" + build["id"], version),
            '          <span slot="unsupported">This browser cannot reach a USB port. Open the page in desktop Chrome, Edge or Opera, or use the terminal route below.</span>',
            '          <span slot="not-allowed">Web Serial needs HTTPS. Open the page at iamankushpandit.github.io/Gume.</span>',
            '        </esp-web-install-button>',
            '      </div>',
            '      <details>',
            '        <summary>Use a terminal instead</summary>',
            '        <ul class="parts">',
        ]
        for name, _offset in PARTS:
            lines.append('          <li><a href="%s/%s" download%s>%s</a></li>'
                         % (directory, name,
                            count_click("download-experimental-%s-%s" % (build["id"], name), version),
                            name))
        lines.append('        </ul>')
        command = "esptool.py --chip %s --baud 460800 write_flash" % chip
        for name, offset in parts_for(target["chip"]):
            command += " 0x%x %s" % (offset, name)
        lines.append('        <pre>%s</pre>' % escape(command))
        lines.append('      </details>')
    else:
        lines.append('      </dl>')
        lines.append('      <p class="absent">This copy of the page was generated without the '
                     'image. The build is attached to <a href="%s">its CI run</a> '
                     'for anyone signed in to GitHub.</p>' % run_url)
    lines += ['    </div>', '  </article>']
    return "\n".join(lines)


def render_experimental_cards(out, builds, supported, repo):
    if not builds:
        return ('  <p class="none">Nothing to try right now. When a build is '
                'waiting for somebody with a particular board, it appears here '
                'and in the issue that asked for it. The <a href="index.html#flash">'
                'installer</a> has every release.</p>')
    cards = []
    for build in builds:
        # What the card and the manifest need from the board, from the entry
        # itself: the board may not be in this tree. See experimental_builds().
        target = {"id": build["board"], "chip": build["chip"], "label": build["label"]}
        cards.append(experimental_card(build, target,
                                       publish_experimental(out, build, target), repo))
    return '  <div class="cards">\n' + "\n".join(cards) + '\n  </div>'


def cached_releases():
    """What fetch_release_firmware.py pulled, newest first. [] if it never ran.

    Older versions are a recovery path, not the product: if the cache is not
    there -- a local run, or a GitHub outage during the Pages build -- the page
    still generates with the current firmware alone rather than failing.
    """
    index = os.path.join(RELEASE_CACHE, "index.json")
    if not os.path.exists(index):
        return []
    with open(index, encoding="utf-8") as handle:
        return json.load(handle).get("versions", [])


def publish_cached_version(out, entry, board, env, directory):
    """Copy one cached release's four parts into the site. None if incomplete.

    Returns the site-relative directory it wrote, so the caller can point a
    manifest at it. A version whose parts are not all present is not published
    at all -- a partially-written build is the one thing worse than no build,
    because it fails after the board is already being erased.
    """
    source = os.path.join(RELEASE_CACHE, entry["version"], board, env)
    if not all(os.path.exists(os.path.join(source, name)) for name, _ in PARTS):
        return None
    dest = os.path.join(out, *directory.split("/"))
    os.makedirs(dest, exist_ok=True)
    for name, _offset in PARTS:
        shutil.copyfile(os.path.join(source, name), os.path.join(dest, name))
    return directory


def manifest_for(board, variant, release):
    """One esp-web-tools manifest. Every manifest the page offers -- the
    current build, every older release, an experimental build -- comes from
    here, so this is the one place an install decides about the players.

    `new_install_prompt_erase` MUST stay True. esp-web-tools treats a board
    that does not answer Improv serial -- Braino does not -- as a new install,
    and erases the whole flash before writing unless this asks first
    (install-dialog.js, _renderDashboardNoImprov: "Default is to erase a
    device that does not support Improv Serial"). Erasing takes NVS with it:
    every player, score, level, game list, touch calibration and Wi-Fi
    network. With it True the installer shows an "Erase device" box, unticked,
    and an update keeps all of that -- which is what the page says it does.
    It was False until 5.16.0, and every update from the page wiped the board.
    """
    return {
        "name": variant["name"],
        "version": release,
        "new_install_prompt_erase": True,
        "builds": [{
            "chipFamily": board["chip"],
            "parts": [{"path": name, "offset": offset}
                      for name, offset in parts_for(board["chip"])],
        }],
    }


def write_update_manifest(out, supported, release):
    """Write firmware/latest.txt -- what a console reads to learn a newer
    firmware exists.

    One file, every board. It is deliberately NOT per board: a path naming the
    model would turn a version check into a model census in the access log, and
    the whole privacy argument for this feature is that every Braino in the
    world requests identical bytes and does the comparison itself. See
    include/UpdateChannel.h, which is the other half of this contract.

    Keys are BOARD_NAME exactly as compiled into the firmware, not the
    platformio section id, so the device matches on something it already knows
    about itself rather than carrying a second name for the same board.

    The `*` line is the fallback for a board with no line of its own. Both are
    written even though they currently carry the same version: the moment a
    board is added mid-cycle, or a release skips one, the per-board line is what
    stops that board being told about a build that does not exist for it.
    """
    firmware = os.path.join(out, "firmware")
    os.makedirs(firmware, exist_ok=True)

    # Second line of defence, below the CI check that keeps main released.
    #
    # An absent manifest is read by the firmware as "nothing to report", which
    # is the correct failure mode: a console that learns nothing is strictly
    # better off than one told to install a build that was never released.
    # This costs nothing when main is healthy and is the whole difference
    # between an embarrassing label and every owner being nagged.
    if "-" in release:
        print("NOT writing firmware/latest.txt: %s is a pre-release, and no "
              "console may be told to update to one." % release)
        return
    # A "+" is build metadata naming a device. An image reports one; nothing
    # published may carry one, and a console must never be told one.
    if "+" in release:
        die("%s carries a '+': a published version never names a device"
            % release)
    lines = [
        "# Braino update manifest. Generated by tools/gen_site.py -- do not",
        "# hand-edit. Format: '<key> <version>', '*' being the fallback.",
        "* %s" % release,
    ]
    for target in sorted(supported, key=lambda t: t["name"]):
        # Only published boards are here (boards() skips experimental ones),
        # and an experimental image never reads the `*` line either
        # (BoardUpdate.cpp), so its absence means "nothing to report".
        lines.append("%s %s" % (target["name"], release))
    with open(os.path.join(firmware, "latest.txt"), "w", encoding="utf-8") as handle:
        handle.write("\n".join(lines) + "\n")


def copy_pictures(out, catalog, pages):
    """The stills, their animations and the assets the finished pages show."""
    # Only the stills the page shows: the six on Home, the chapters' and one
    # per game on the Games tab. Publishing the rest of docs/screens would be
    # shipping images nothing links to.
    os.makedirs(os.path.join(out, "screens"))
    os.makedirs(os.path.join(out, "gameplay"))
    for name in sorted(set(HERO_STILLS) | set(CHAPTER_STILLS) | set(game_card_stills(catalog))):
        os.makedirs(os.path.dirname(os.path.join(out, "screens", "%s.png" % name)), exist_ok=True)
        shutil.copy(os.path.join(ROOT, "docs", "screens", "%s.png" % name),
                    os.path.join(out, "screens", "%s.png" % name))
        if name in available_gameplay_names():
            shutil.copy(os.path.join(GAMEPLAY_DIR, "%s.gif" % name),
                        os.path.join(out, "gameplay", "%s.gif" % name))
    # The photos, the hero video and the poster PDF. They are committed
    # rather than generated, so they are copied rather than built -- but
    # they are published from here so that nothing on the page has to
    # reach outside the Pages origin for an image. Only what a page shows:
    # the game maker's pictures wait in the repository with its page.
    shown = set()
    for html in pages.values():
        shown |= referenced_assets(html)
    os.makedirs(os.path.join(out, "assets"))
    # design.html's diagrams (tools/gen_design_art.py).
    shutil.copytree(os.path.join(ROOT, "docs", "design"), os.path.join(out, "design"))
    for name in sorted(shown & available_assets()):
        shutil.copy(os.path.join(ASSET_DIR, name), os.path.join(out, "assets", name))


def build(out, repo=REPO_URL, pictures=True):
    """Write the site into `out`, which is emptied first, and return its pages
    as {file name: html}. Without `pictures` the images, the video and the
    posters are left out: check_docs.py reads the pages and nothing else."""
    release = version()
    supported = boards()
    catalog = playable_apps()
    kinds = console_games.kinds()
    esp32 = next(k for k in kinds if k["key"] == "esp32")
    validate_site_screens(catalog)
    validate_nav_css()
    validate_nav_markup()
    validate_assets()
    flash, ram = build_figures()

    templates = published_templates()
    # Every download link's address and count name come from one table.
    links = download_links(repo, release)
    validate_download_keys(templates.values(), links)
    pages = {}

    def write_page(name, template, *values):
        """One page: its download links, its own values, what every page is
        given, and then what no page may go out with."""
        page = expand_downloads(template, links)
        # The header first and {{REPO}} last: the header carries one.
        for key, value in (("{{NAV}}", render_nav(name)),) + values + (
            ("{{VERSION}}", release),
            ("{{COUNTER_SCRIPT}}", counter_script()),
            ("{{COUNTER_PRIVACY}}", counter_privacy_intro()),
            ("{{BUILT}}", datetime.date.today().isoformat()),
            ("{{NAV_CSS}}", nav_css_rules()),
            ("{{REPO}}", repo),
        ):
            page = page.replace(key, value)
        # The colours that follow the reader and the depth behind them, on
        # every page alike.
        head, end = page.rsplit("</body>", 1)
        page = "%s<script>\n%s\n%s</script>\n</body>%s" % (
            head, read("site", "colours.js"), read("site", "depth.js"), end)
        # Any two braces, not only {{A_NAME}}: a {{DOWNLOAD:<key>}} on a page
        # whose links nobody filled in was not seen here, and would have been
        # published as a link with no address.
        left = re.findall(r"\{\{[^\n]{0,40}", page)
        if left:
            die("%s has placeholder(s) that were not filled: %s"
                % (name, "; ".join(sorted(set(left)))))
        refuse_uncounted(name, page)
        with open(os.path.join(out, name), "w", encoding="utf-8") as handle:
            handle.write(page)
        pages[name] = page

    if os.path.isdir(out):
        shutil.rmtree(out)
    os.makedirs(out)

    write_update_manifest(out, supported, release)

    variants = {entry["env"]: entry for entry in VARIANTS}
    older = cached_releases()
    builds = []
    for target in supported:
        for env in target["envs"]:
            if env not in variants:
                die("board %s offers env '%s', which is not in VARIANTS"
                    % (target["id"], env))
            variant = variants[env]
            directory = "firmware/%s/%s" % (target["id"], env)
            os.makedirs(os.path.join(out, *directory.split("/")))
            with open(os.path.join(out, *(directory.split("/") + ["manifest.json"])),
                      "w", encoding="utf-8") as handle:
                json.dump(manifest_for(target, variant, release), handle, indent=2)

            # The current firmware first, then every published release that has
            # a build for this exact board and environment.
            #
            # The page offered only the newest build until 5.5.0 shipped a
            # defect that made two boards untouchable, at which point the only
            # thing anyone could install was the broken one. A version list is
            # what makes a bad release recoverable by the people holding the
            # hardware rather than only by the maintainer.
            #
            # The current build is labelled "latest" and lives at the
            # unversioned path CI writes into; older ones are copies of the
            # bytes that were actually published under that tag, so an old
            # version cannot silently become a new build of old source.
            current = release
            versions = [{
                "version": current,
                # Say plainly when the newest build is not a release. Somebody
                # choosing a pre-release from a dropdown has decided to; a
                # console being told to update has not, which is why the
                # manifest above refuses outright while this merely labels.
                "label": "%s (%s)" % (current,
                                      "pre-release" if "-" in current else "latest"),
                "dir": directory,
                "manifest": directory + "/manifest.json",
            }]
            for entry in older:
                if entry["version"] == release:
                    continue  # same thing as `latest`; do not offer it twice
                if env not in entry["boards"].get(target["id"], []):
                    continue  # this board did not exist yet in that release
                sub = "%s/v/%s" % (directory, entry["version"])
                written = publish_cached_version(out, entry, target["id"], env, sub)
                if not written:
                    continue
                with open(os.path.join(out, *(sub.split("/") + ["manifest.json"])),
                          "w", encoding="utf-8") as handle:
                    json.dump(manifest_for(target, variant, entry["version"]),
                              handle, indent=2)
                versions.append({
                    "version": entry["version"],
                    "label": entry["version"],
                    "dir": sub,
                    "manifest": sub + "/manifest.json",
                })

            builds.append({
                "versions": versions,
                "board": target["id"],
                "env": env,
                # The page rebuilds the firmware dropdown from this list when a
                # board is chosen, so each build has to carry its own label.
                "label": variant["label"],
                # esptool needs the right chip, and the S3 board is not an
                # esp32. The manual instructions are generated per build for
                # that reason -- a single hard-coded command was wrong for it.
                # esptool spells it esp32s3, with no hyphen; BOARD_DETAILS
                # spells it ESP32-S3 for people to read. Getting this wrong
                # fails the same way the hard-coded command did.
                "chip": target["chip"].lower().replace("-", ""),
                "dir": directory,
                "manifest": directory + "/manifest.json",
                "note": variant["note"].format(
                    count=len(catalog),
                    games="%d of the %d games" % (esp32["played"], esp32["total"])),
                "parts": [name for name, _ in PARTS],
            })

    board_options = "\n".join(
        '          <option value="%s">%s</option>' % (t["id"], escape(t["label"]))
        for t in supported)
    # Deliberately empty: the page fills it from BUILDS for whichever board is
    # selected. Offering every firmware regardless of board and trusting the
    # reader to pair them is how somebody flashes the 2.8-inch build onto a
    # 4-inch board and gets a black screen that looks like a dead device.
    variant_options = ""
    game_wall = render_game_wall(catalog)
    game_cards = render_game_cards(catalog)
    buy_pick = render_buy_pick(supported)
    buy_table = render_buy_table(supported)
    still_wall = render_still_wall()

    featured = featured_entries()

    # Which boards' cards Braino cannot read, out of their profiles.
    try:
        unread_boards = site_card_games.render_unread_boards(supported)
    except site_card_games.CardGamesError as error:
        die(str(error))

    write_page(
        "index.html", templates["index"],
        # How many games: counted from the registry, never typed into the page.
        ("{{GAME_COUNT}}", str(len(catalog))),
        # And which of them each kind of console plays: tools/console_games.py.
        ("{{NOT_PLAYED}}", render_not_played(kinds)),
        *console_tokens(kinds),
        # Each card is a release of its own, made beside every v* release by
        # release.yml (CLAUDE.md, "Cutting a release"); the page's commands
        # name the release's files.
        ("{{CARD_TAG}}", card_tag(release)),
        ("{{PI_CARD_TAG}}", pi_card_tag(release)),
        ("{{CARD_BOARDS_UNREAD}}", unread_boards),
        ("{{PAGE_REQUESTS}}", counter_page_requests()),
        ("{{FLASH}}", escape(flash)),
        ("{{RAM}}", escape(ram)),
        ("{{BOARD_OPTIONS}}", board_options),
        ("{{VARIANT_OPTIONS}}", variant_options),
        ("{{STILL_WALL}}", still_wall),
        ("{{GAME_WALL}}", game_wall),
        ("{{GAME_CARDS}}", game_cards),
        ("{{BUY_PICK}}", buy_pick),
        ("{{BUY_TABLE}}", buy_table),
        ("{{INSTALLER_SCRIPT}}", escape(INSTALLER_SCRIPT)),
        ("{{BUILDS_JSON}}", json.dumps(builds, indent=2)),
        ("{{FEATURED_TEASER}}", render_featured_teaser(
            [e for e in featured if e["id"] in HOME_FEATURED])))

    # The Featured page: a second template over the same version, repo and date,
    # plus the entries. Its screenshots are copied beside it so that the
    # evidence is served from this origin and outlives the outlet.
    write_page("featured.html", templates["featured"],
               ("{{FEATURED_CARDS}}", render_featured_cards(featured)))
    if pictures:
        shutil.copytree(FEATURED_DIR, os.path.join(out, "featured"))

    # The privacy policy and the learning-design page: each is a document in
    # the repository (PRIVACY.md, docs/RESEARCH.md), rendered into one shared
    # shell, so the site cannot say something the document does not.
    for name, source, title, description in doc_pages.PAGES:
        source = source.replace(os.sep, "/")
        try:
            _, body = doc_pages.render(doc_pages.read(source), source, repo)
        except doc_pages.DocError as error:
            die("%s cannot be published as %s:\n%s" % (source, name, error))
        write_page(name, templates["doc"],
                   ("{{DOC_TITLE}}", escape(title)),
                   ("{{DOC_DESCRIPTION}}", escape(description)),
                   ("{{DOC_SOURCE}}", source),
                   ("{{DOC_BODY}}", body))

    # The Experimental page: builds that are not releases, each from the CI
    # run that built it, for the person who offered to test it. Rendering
    # also publishes each build's parts and manifest under experimental/<id>/
    # when the Pages workflow has downloaded them.
    experimental = experimental_builds(supported)
    write_page("experimental.html", templates["experimental"],
               ("{{INSTALLER_SCRIPT}}", escape(INSTALLER_SCRIPT)),
               ("{{EXPERIMENTAL_CARDS}}",
                render_experimental_cards(out, experimental, supported, repo)),
               ("{{GAME_COUNT}}", str(len(catalog))))

    # The Android story: Braino on the Portal+ and the Galaxy Tab A. It says
    # what runs there, not how it is put there.
    write_page("android.html", templates["android"])

    # The game maker's page: what it is and is not, how to install it on
    # Windows and how to use it, with pictures of its own page. The installers
    # it links to are the release's, so it is here only while there are any.
    if game_maker_on():
        write_page(GAME_MAKER_PAGE, templates["gamemaker"])

    dead = dead_links(pages)
    if dead:
        die("the site has link(s) to a place that is not there:\n  %s"
            % "\n  ".join(dead))
    validate_game_maker(pages)
    for name, target in MOVED.items():
        if name in pages or target not in pages:
            die("MOVED sends %s to %s: the first must be gone and the second a page"
                % (name, target))
        with open(os.path.join(out, name), "w", encoding="utf-8", newline="\n") as handle:
            handle.write(MOVED_PAGE.format(target=escape(target)))

    if pictures:
        copy_pictures(out, catalog, pages)
    # Jekyll would otherwise skip anything starting with an underscore.
    open(os.path.join(out, ".nojekyll"), "w").close()

    offered = sum(len(b["versions"]) for b in builds)
    print("Site written to %s -- %d games, %d build(s), %d installable "
          "version(s), %d featured entries, %d experimental build(s), v%s."
          % (out, len(catalog), len(builds), offered, len(featured),
             len(experimental), release))
    if experimental:
        fetched = [b["id"] for b in experimental
                   if os.path.isdir(os.path.join(EXPERIMENTAL_CACHE, b["id"]))]
        print("Experimental builds with their image present: %s."
              % (", ".join(fetched) if fetched else
                 "none -- the Pages workflow downloads them from CI"))
    if older:
        print("Older releases served from site/_releases: %s."
              % ", ".join(e["version"] for e in older))
    else:
        print("No older releases cached -- run tools/fetch_release_firmware.py "
              "to offer them.")
    print("Current firmware binaries are not included; CI adds them per manifest.")
    return pages


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", default=os.path.join(ROOT, "site", "_build"),
                        help="output directory (default: site/_build)")
    parser.add_argument("--repo", default=REPO_URL,
                        help="repository URL used in the footer links")
    args = parser.parse_args()
    build(args.out, args.repo)
    return 0


if __name__ == "__main__":
    sys.exit(main())
