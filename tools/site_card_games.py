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
- the example, which is wasm/tapsquare/tapsquare.c itself, whole.
"""

import re
from html import escape
from pathlib import Path

import pack_card_games
import wasm_budget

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


def _code(text):
    # Two braces together are how a template says "fill this in", and
    # gen_site.py refuses a page with any left; in C they start a table.
    return escape(text.strip(), quote=False).replace("{{", "{&#123;")


# Where the reader's own idea goes; the page puts it there when it copies.
PROMPT_IDEA = "[write your idea here]"

# What the page colours in the source: comments, strings, and C's own words.
_C_TOKENS = re.compile(
    r"(?P<c>/\*.*?\*/|//[^\n]*)|(?P<s>\"(?:\\\\.|[^\"\\\\])*\"|'(?:\\\\.|[^'\\\\])*')"
    r"|(?P<k>^\#\w+|\b(?:static|const|void|char|int32_t|typedef|struct|enum|return|if|else"
    r"|while|do|for)\b)", re.S | re.M)


def _editor(source):
    """The source as numbered lines for the page's read-only editor. A line's
    number is drawn by the stylesheet, so copying the text copies code alone."""
    pieces, at = [], 0
    for match in _C_TOKENS.finditer(source):
        pieces.append((None, source[at:match.start()]))
        pieces.append((match.lastgroup, match.group(0)))
        at = match.end()
    pieces.append((None, source[at:]))
    out = []
    for kind, text in pieces:
        # A comment over several lines is closed and opened again at each end.
        lines = [_code_part(line) for line in text.split("\n")]
        if kind:
            lines = ['<i class="%s">%s</i>' % (kind, line) if line else "" for line in lines]
        out.append("\n".join(lines))
    return "".join("<span>%s\n</span>" % line for line in "".join(out).split("\n"))


def _code_part(text):
    # Two braces together are how a template says "fill this in", and
    # gen_site.py refuses a page with any left; in C they start a table.
    return escape(text, quote=False).replace("{{", "{&#123;")


def render_compile():
    """The one command that compiles a game, on one line so that it pastes
    into any terminal: Tap Square's own, out of its build.sh."""
    build = read("wasm", "tapsquare", "build.sh")
    found = re.search(r'^"\$CLANG" (.*?)\n(?=\S)', build + "\n", re.S | re.M)
    if not found or "-o tapsquare.wasm tapsquare.c" not in found.group(1):
        raise CardGamesError("wasm/tapsquare/build.sh has no clang command the page can show")
    flags = " ".join(found.group(1).replace("\\\n", " ").split())
    # In quotes, or PowerShell takes the comma in -Wl,... for a list.
    flags = re.sub(r"(-Wl,\S+)", r'"\1"', flags)
    return _code("clang " + flags.replace("-o tapsquare.wasm tapsquare.c", "-o game.wasm mygame.c"))


def render_prompt():
    """wasm/AI-PROMPT.md's prompt, with Tap Square after it: everything
    somebody's own AI needs, in one piece to copy. Held to the sources it
    speaks of, because an AI believes what it is told here."""
    text = read("wasm", "AI-PROMPT.md")
    prompt = text[text.index("```text\n") + 8:text.rindex("\n```")]
    if prompt.count(PROMPT_IDEA) != 1:
        raise CardGamesError("wasm/AI-PROMPT.md must say %s once" % PROMPT_IDEA)
    header = read("wasm", "braino.h")
    unknown = [name for name in sorted(set(re.findall(r"\bbraino_\w+", prompt)))
               if not re.search(r"\b%s\b" % name, header)]
    unknown += [name for name in sorted(set(re.findall(r"\bBRAINO_[A-Z_]+", prompt)))
                if not re.search(r"\b%s\b" % name, header)]
    if unknown:
        raise CardGamesError("wasm/AI-PROMPT.md names what braino.h has not: %s" % ", ".join(unknown))
    budget, card = read("src", "wasm", "WasmBudget.h"), read("src", "wasm", "CardGame.h")
    for where, source, words in (
            (r"MEMORY_MAX = (\d+) \* 1024", budget, "Memory is small: %d KB"),
            (r"ID_MAX = (\d+)", card, "small letters and digits, at most %d"),
            (r"char title\[(\d+)\]", card, "title = My Game       at most %d letters"),
            (r"char subtitle\[(\d+)\]", card, "What it is.              at most %d letters"),
            (r"char blurb\[(\d+)\]", card, "What the player does.       at most %d letters")):
        found = re.search(where, source)
        number = int(found.group(1)) - (1 if where.startswith("char") else 0) if found else -1
        if words % number not in prompt:
            raise CardGamesError("wasm/AI-PROMPT.md does not say %r" % (words % number))
    room = "The smallest boards have about %d KB for the program" % (
        (wasm_budget.N["SMALLEST_FREE"] - wasm_budget.N["KEEP_FREE"]) // 1024)
    if room not in prompt:
        raise CardGamesError("wasm/AI-PROMPT.md does not say %r" % room)
    source = read("wasm", "tapsquare", "tapsquare.c").strip()
    return "".join("<span>%s\n</span>" % _code_part(line)
                   for line in (prompt + "\n\n" + source).split("\n"))


def render_example():
    """wasm/tapsquare/, the game that ships, as the page's example: its whole
    source and its listing. The comment at the top of the source names every
    call it makes, and this refuses a page where the two have come apart."""
    source = read("wasm", "tapsquare", "tapsquare.c").strip()
    comment = source[source.index("WHAT WE CALL ON THE CONSOLE"):source.index("MAKE IT YOURS")]
    named = set(re.findall(r"^ \*   braino_(\w+)", comment, flags=re.M))
    made = set(re.findall(r"\bbraino_(\w+)\(", source)) - {"strlen"}
    if named != made:
        raise CardGamesError("wasm/tapsquare/tapsquare.c's comment and its calls differ: %s"
                             % ", ".join(sorted(named ^ made)))
    listing = read("wasm", "tapsquare", "game.txt")
    return (
        ("{{TAP_CODE}}", _editor(source)),
        ("{{AI_PROMPT}}", render_prompt()),
        ("{{COMPILE}}", render_compile()),
        ("{{TAP_LISTING}}", _code("\n".join(
            line for line in listing.splitlines() if line and not line.startswith("#")))),
    )
