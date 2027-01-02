# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Which boards' cards Braino cannot read, for gen_site.py: a board's answer
is its SdProfile in include/boards/, read and never typed."""

import re
from html import escape
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


class CardGamesError(Exception):
    """Something the page would say is not what the tree says."""


def read(*parts):
    return ROOT.joinpath(*parts).read_text(encoding="utf-8")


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


def spoken(names, last="and"):
    names = [escape(n) for n in names]
    return (", ".join(names[:-1]) + " %s " % last + names[-1] if len(names) > 1
            else "".join(names))


def render_unread_boards(boards):
    """The sentence the Install tab's card step has while there is a board
    whose card Braino cannot read, and nothing once there is none. That step
    sent every owner of a board to its slot, and on two of them nothing ever
    appeared."""
    names = [board_title(b) for b in boards if not board_takes_cards(b["id"])]
    if not names:
        return ""
    return "Braino cannot read a card on the %s yet." % spoken(names, "or the")
