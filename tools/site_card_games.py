# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What cardgames.html says that the tree already knows, for gen_site.py.

Three things on that page are read, never typed:

- the games to download, from every wasm/<id>/game.txt (the file that decides
  a game ships), through tools/pack_card_games.py, which packs them;
- which consoles take a card: a board's from its SdProfile in
  include/boards/, a Linux or Android console's from `cards =` in its
  profile. How the card goes in is words, below, and a console with none
  stops the site from generating;
- the example, which is wasm/hello/hello.c itself.
"""

import re
from html import escape
from pathlib import Path

import pack_card_games

ROOT = Path(__file__).resolve().parent.parent

# How a card goes into each console that is not an ESP32 board with a slot of
# its own: (profile, the `cards =` this is written for, title, words).
PROFILES = (
    ("host/consoles/anbernic-rg40xx-v.conf", "watch", "Anbernic RG40XX V",
     "The second slot. The first holds Braino."),
    ("host/consoles/raspberrypi-zero-w.conf", "start", "Raspberry Pi Zero W, on a TV",
     "A USB card reader or a USB stick. Plug it in, then switch on."),
    ("host/consoles/raspberrypi-zero-2-w.conf", "start", "Raspberry Pi Zero 2 W, on a TV",
     "A USB card reader or a USB stick. Plug it in, then switch on."),
    ("host/android/consoles/meta-portal-plus.conf", "none", "Meta Portal+", ""),
)
# Profiles that are nobody's console: a processor, for one not yet named.
NOT_A_CONSOLE = {"host/consoles/allwinner-h700.conf"}
BOARD_WORDS = {"attaky_core": "The microSD slot of its Media I/O module."}
BOARD_SLOT = "The board's own microSD slot."
TABLET = ("Android tablet with a card slot",
          "Its own microSD slot. Scores made on a tablet stay with that tablet. "
          "Experimental, and still to be tried on one.")


class CardGamesError(Exception):
    """Something the page would say is not what the tree says."""


def read(*parts):
    return ROOT.joinpath(*parts).read_text(encoding="utf-8")


def shipped():
    """The listing of every game the release's zip carries."""
    return [dict(pack_card_games.read_listing(folder / "game.txt"), folder=folder.name)
            for folder, _source, ships in pack_card_games.samples() if ships]


def render_games(repo):
    games = shipped()
    if not games:
        raise CardGamesError("no wasm/*/game.txt: cardgames.html would offer an empty download")
    return "\n".join(
        '    <li><b>%s</b>%s <a href="%s/tree/main/wasm/%s">Its source</a></li>'
        % (escape(g["title"]), escape(g["blurb"]), escape(repo), escape(g["folder"]))
        for g in games)


def board_takes_cards(section):
    ini = read("platformio.ini")
    body = re.search(r"^\[board_%s\](.*?)(?=^\[|\Z)" % re.escape(section), ini, re.M | re.S).group(1)
    header = re.search(r'GUME_BOARD_HEADER=\\"([^\\"]+)\\"', body).group(1)
    cs = re.search(r"SdProfile\{\s*/\*\s*cs\s*\*/\s*(\w+)", read("include", header))
    if not cs:
        raise CardGamesError("include/%s: no SdProfile{ /* cs */ ...: does this board "
                             "take a card?" % header)
    return cs.group(1) != "PIN_NONE"


def board_title(board):
    # "2.8-inch, ... -- E32R28T-1 / ESP32-32E (...)": the size and the name.
    size, _, model = board["label"].partition(" -- ")
    return "%s (%s)" % (re.split(r" / | \(|, | in a | CYD", model)[0], size.split(",")[0])


def consoles(boards):
    """([(title, how the card goes in)], [title of one that takes none])."""
    takes, none = [], []
    for board in boards:
        title = board_title(board)
        if board_takes_cards(board["id"]):
            takes.append((title, BOARD_WORDS.get(board["id"], BOARD_SLOT)))
        else:
            none.append(title)
    known = {path for path, *_ in PROFILES} | NOT_A_CONSOLE
    for folder in ("host/consoles", "host/android/consoles"):
        for conf in sorted(ROOT.joinpath(folder).glob("*.conf")):
            path = conf.relative_to(ROOT).as_posix()
            if path not in known:
                raise CardGamesError("%s is not in PROFILES in tools/site_card_games.py: "
                                     "say how a card goes into it, or that none does" % path)
    for path, expected, title, words in PROFILES:
        found = re.search(r"^cards\s*=\s*(\w+)", read(path), re.M)
        if not found or found.group(1) != expected:
            raise CardGamesError("%s says cards = %s, and tools/site_card_games.py's words "
                                 "are for %s" % (path, found and found.group(1), expected))
        if expected == "none":
            none.append(title)
        else:
            takes.append((title, words))
    takes.append(TABLET)
    return takes, none


def render_takes(boards):
    return "\n".join("    <li><b>%s</b>%s</li>" % (escape(title), escape(words))
                     for title, words in consoles(boards)[0])


def spoken(names, last="and"):
    names = [escape(n) for n in names]
    return (", ".join(names[:-1]) + " %s " % last + names[-1] if len(names) > 1
            else "".join(names))


def render_none(boards):
    return spoken(consoles(boards)[1])


def render_unread_boards(boards):
    """The sentence the Install tab's card step has while there is a board
    whose card Braino cannot read, and nothing once there is none. That step
    sent every owner of a board to its slot, and on two of them nothing ever
    appeared."""
    names = [board_title(b) for b in boards if not board_takes_cards(b["id"])]
    if not names:
        return ""
    return "Braino cannot read a card on the %s yet." % spoken(names, "or the")


def render_example():
    """wasm/hello/hello.c from its #include down: the notice above it is the
    file's, and the page links to the file."""
    source = read("wasm", "hello", "hello.c")
    if '#include "../braino.h"' not in source:
        raise CardGamesError("wasm/hello/hello.c does not include ../braino.h")
    # Two braces together are how a template says "fill this in", and
    # gen_site.py refuses a page with any left; in C they start a table.
    return escape(source[source.index('#include "../braino.h"'):].strip(),
                  quote=False).replace("{{", "{&#123;")
