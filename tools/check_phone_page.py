#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Check that the phone page's script runs: every screen it draws, every group game.

host/src/HostPhonePage.h is the page a phone shows -- the remote and the
group games -- and it is a C++ string, so no compiler, test or browser looks
at its script until somebody holds a phone. The Spelling bee shipped that way
unplayable: spellUi() called the translation helper t() and then declared a
local `t` in the same function, so the first call was in the temporal dead
zone and the page stopped drawing the game.

    python tools/check_phone_page.py

Five checks.

1. Without Node: no function may declare a local, or take a parameter, named
   like one of the page's own top-level functions or the T and $ helpers.
   That is the fault above, and it is the one a reader does not see.
2. Without Node: every word the page writes itself is in every language of
   its table T. That is each literal passed to t() or tf(), and each data-t
   and data-ta value (an element's words, and the name a screen reader says
   for it); a translation must keep the English's {places}, and a key that
   is not English (LOST, GROUP_HELP) must have its English in EN. Words the
   console sends are already in its language and are not the page's to
   translate.
3. Without Node: the page's help names every group game, by the title its
   game returns (title() in host/src/HostParty*.cpp) -- in English, and in
   each language whose lang/<code>.po already translates that title, by that
   translation, so the help calls a game what the television calls it.
4. Without Node: every element the script looks up by a literal id is in the
   page's HTML, or is given that id by the script. A browser answers null for
   any other, and the next word of the script throws.
5. With Node: the script must parse (`node --check`), and run. It is loaded
   with a small stand-in for the DOM, holding the elements of the page's own
   HTML and no others, then every screen is drawn from the
   state the console sends -- the remote's modes, the buzzer, the pick list,
   both lobbies, the scores, and each group game in each of its phases --
   in every language the page carries, with a voice and without. Every
   control is then pressed, the ones the script drew and the page's fixed
   ones (the tabs, the remote's keys, the pairing code, Join). A throw, or "undefined", "NaN" or
   "[object" in the page's text, fails. Each game id the host offers
   (host/src/HostParty*.cpp) must be in the page's table of games and in the
   states below, so a new game cannot arrive without being drawn here. Then
   a phone is turned away from a full group: it must say "The group is
   full." in its language for as long as the console's states say so, and
   stop, with the form to join still up, once a seat comes free. And a red
   line is drawn on Draw and guess's pad with a second finger down: only that
   line is painted and sent, and it is painted again when the pad changes
   size or the page is drawn afresh. The same line drawn with a thumb resting
   on the pad first is painted and sent as well, and nothing of the thumb.
   A page that was out of sight and heard nothing opens a new line by itself.

`--states <file>` draws a list of recorded states as well, each
{"label", "joined", "state"} with "state" the console's message less its "t":
how the states a PC build really sends were checked against the page.

Node is on every GitHub runner, so CI runs all five. Where Node is missing
the fifth is skipped with a note, and fails under CI=true.
"""

import html as html_lib
import html.parser
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PAGE = os.path.join(ROOT, "host", "src", "HostPhonePage.h")
PARTY = os.path.join(ROOT, "host", "src")


LANG_DIR = os.path.join(ROOT, "lang")
FULL = "The group is full."


def page_html():
    with open(PAGE, encoding="utf-8") as f:
        text = f.read()
    m = re.search(r'R"PAGE\((.*?)\)PAGE"', text, re.S)
    if not m:
        sys.exit(f"{PAGE}: no R\"PAGE(...)PAGE\" string found")
    return m.group(1)


def page_script():
    s = re.search(r"<script>(.*?)</script>", page_html(), re.S)
    if not s:
        sys.exit(f"{PAGE}: the page has no <script>")
    return s.group(1)


def party_games():
    """(id, title) of every group game, from its file in host/src/."""
    games = []
    for name in sorted(os.listdir(PARTY)):
        if name.startswith("HostParty") and name.endswith(".cpp"):
            with open(os.path.join(PARTY, name), encoding="utf-8") as f:
                text = f.read()
            m = re.search(r'const char\* id\(\) const override \{ return "(\w+)"; \}', text)
            if not m:
                continue
            # The title's last literal: a quiz's title is the chosen quiz's, else "Quiz time".
            t = re.search(r"const char\* title\(\) const override \{ return (.*?); \}", text)
            lits = re.findall(r'"((?:[^"\\]|\\.)*)"', t.group(1)) if t else []
            games.append((m.group(1), lits[-1] if lits else None))
    return games


def party_ids():
    return [gid for gid, _ in party_games()]


# --- 1. Shadowed helpers -----------------------------------------------------

def strip_strings(js):
    """The script with string and comment contents blanked, offsets kept."""
    out, i, n = [], 0, len(js)
    while i < n:
        c = js[i]
        if c in "\"'`":
            j = i + 1
            while j < n and js[j] != c:
                j += 2 if js[j] == "\\" else 1
            out.append(c + " " * (j - i - 1) + c)
            i = j + 1
        elif js.startswith("/*", i):
            j = js.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(" " * (j - i))
            i = j
        else:
            out.append(c)
            i += 1
    return "".join(out)


def declarators(js, start):
    """Names declared by the let/const/var whose declarators begin at start."""
    names, depth, i, expect = [], 0, start, True
    while i < len(js):
        c = js[i]
        if c in "([{":
            depth += 1
        elif c in ")]}":
            if depth == 0:
                break
            depth -= 1
        elif depth == 0 and c in ";\n":
            break
        elif depth == 0 and c == ",":
            expect = True
        elif expect and not c.isspace():
            m = re.match(r"[\w$]+", js[i:])
            if m:
                names.append(m.group(0))
                i += len(m.group(0))
                expect = False
                continue
            expect = False
        i += 1
    return names


def top_level(code):
    """The script with everything inside braces blanked: what is left is the
    page's own names, wherever on a line they are declared."""
    out, depth = [], 0
    for c in code:
        if c == "}":
            depth -= 1
        out.append(c if depth == 0 or c == "\n" else " ")
        if c == "{":
            depth += 1
    # A function's closing brace ends its declaration.
    return "".join(out).replace("}", ";")


def shadow_faults(js):
    code = strip_strings(js)
    helpers = set(re.findall(r"(?:^|;)\s*function ([\w$]+)\(", top_level(code), re.M))
    helpers.update(n for m in re.finditer(r"^const ", code, re.M)
                   for n in declarators(code, m.end()) if n in ("T", "$"))
    faults = []

    def line_of(pos):
        return code.count("\n", 0, pos) + 1

    for m in re.finditer(r"(?<![\w$.])(let|const|var)\s+", code):
        if code.rfind("\n", 0, m.start()) == m.start() - 1:
            continue                      # a top-level declaration
        for name in declarators(code, m.end()):
            if name in helpers:
                faults.append((line_of(m.start()), f"a local `{name}` hides the page's own `{name}`"))
    for m in re.finditer(r"function\s*[\w$]*\s*\(([^()]*)\)|\(([^()]*)\)\s*=>|(?<![\w$.)])([\w$]+)\s*=>", code):
        for name in re.findall(r"[\w$]+", m.group(1) or m.group(2) or m.group(3) or ""):
            if name in helpers:
                faults.append((line_of(m.start()), f"a parameter `{name}` hides the page's own `{name}`"))
    return faults


# --- 2. Every word the page writes, in every language -----------------------

def js_string(s):
    return json.loads('"' + s + '"')


def page_table(js):
    """The page's T (language -> key -> words) and EN (key -> English)."""
    tables = {}
    for name in ("T", "EN"):
        m = re.search(r"^const " + name + r"=(\{.*\});$", js, re.M)
        if not m:
            sys.exit(f"{PAGE}: the page's script has no one-line `const {name}={{...}};`")
        tables[name] = json.loads(m.group(1))
    return tables["T"], tables["EN"]


def page_words(html, js):
    """Every key the page looks up with a literal: t("..."), tf("..."),
    data-t / data-ta attributes, and dataset.t / dataset.ta set in script."""
    keys = set()
    for m in re.finditer(r'(?<![\w$.])tf?\(\s*"((?:[^"\\]|\\.)*)"', js):
        keys.add(js_string(m.group(1)))
    for m in re.finditer(r'\bdata-ta?="([^"]*)"', html):
        keys.add(html_lib.unescape(m.group(1)))
    for m in re.finditer(r'\bdataset\.ta?\s*=\s*"((?:[^"\\]|\\.)*)"', js):
        keys.add(js_string(m.group(1)))
    return keys


def places(s):
    return sorted(re.findall(r"\{(\w+)\}", s))


def translation_faults(html, js):
    table, english = page_table(js)
    keys = page_words(html, js)
    faults = []
    # An element's own words are its English, which is what t() gives in
    # English: the key itself, or EN's words for a key that is not English.
    for m in re.finditer(r'\bdata-t="([^"]*)"[^>]*>([^<]*)<', html):
        key, text = m.group(1), html_lib.unescape(m.group(2))
        if text != english.get(key, key):
            faults.append(f"the element with data-t={json.dumps(key)} says {json.dumps(text)} in English, but t() says "
                          f"{json.dumps(english.get(key, key))}" + ("" if key in english else " (a key that is not English needs EN)"))
    for lang in sorted(table):
        missing = sorted(k for k in keys if k not in table[lang])
        if missing:
            faults.append(f"T has no '{lang}' for " + ", ".join(json.dumps(k, ensure_ascii=False) for k in missing))
        for key in sorted(keys & set(table[lang])):
            want = places(english.get(key, key))
            if places(table[lang][key]) != want:
                faults.append(f"T['{lang}'][{json.dumps(key, ensure_ascii=False)}] has places "
                              f"{places(table[lang][key])}, the English {want}")
    return faults


# --- 3. The help names every game -------------------------------------------

def po_translation(lang, msgid):
    path = os.path.join(LANG_DIR, lang + ".po")
    if not os.path.exists(path):
        return ""
    with open(path, encoding="utf-8") as f:
        text = f.read()
    m = re.search(r'^msgid "' + re.escape(msgid.replace('"', '\\"')) + r'"\r?\nmsgstr "((?:[^"\\]|\\.)*)"', text, re.M)
    return js_string(m.group(1)) if m else ""


def help_faults(html, js):
    table, english = page_table(js)
    shown = re.search(r'data-t="GROUP_HELP">([^<]*)<', html)
    faults = []
    games = party_games()
    for gid, title in games:
        if not title:
            faults.append(f"group game '{gid}' has no title() returning a string this check can read")
    titles = [t for _, t in games if t]
    helps = [("EN", english.get("GROUP_HELP", ""))]
    if shown:
        helps.append(("the page's own GROUP_HELP text", shown.group(1)))
    else:
        faults.append("the page has no element with data-t=\"GROUP_HELP\"")
    for where, text in helps:
        lacking = [t for t in titles if t.casefold() not in text.casefold()]
        if lacking:
            faults.append(f"the group games help ({where}) does not name " + ", ".join(lacking))
    for lang in sorted(table):
        text = table[lang].get("GROUP_HELP", "")
        lacking = []
        for title in titles:
            words = po_translation(lang, title)
            if words and words.casefold() not in text.casefold():
                lacking.append(f"{title} ({words}, as lang/{lang}.po has it)")
        if lacking:
            faults.append(f"T['{lang}']['GROUP_HELP'] does not name " + ", ".join(lacking))
    return faults


# --- 4. Every element looked up is there -------------------------------------

def id_faults(html, js):
    there = set(re.findall(r'\bid="([^"]+)"', html)) | set(re.findall(r'\.id="([^"]+)"', js))
    asked = set(re.findall(r'(?:\$|getElementById)\("([^"]+)"\)', js))
    return [f'the script looks up $("{i}"), and nothing on the page has that id' for i in sorted(asked - there)]


class Tree(html.parser.HTMLParser):
    """The page's elements as [tag, {attribute: value}, [children]], text as strings."""
    VOID = ("meta", "link", "img", "input", "br", "hr")

    def __init__(self, text):
        super().__init__()
        self.root = ["html", {}, []]
        self.open = [self.root]
        self.feed(text)

    def handle_starttag(self, tag, attrs):
        node = [tag, {k: v or "" for k, v in attrs}, []]
        self.open[-1][2].append(node)
        if tag not in self.VOID:
            self.open.append(node)

    def handle_endtag(self, tag):
        if any(n[0] == tag for n in self.open[1:]):
            while self.open.pop()[0] != tag:
                pass

    def handle_data(self, data):
        if self.open[-1][0] not in ("script", "style") and data.strip():
            self.open[-1][2].append(data)


# --- 5. Run it ---------------------------------------------------------------

LOOK = {"bg": "#101418", "text": "#ffffff", "accent": "#3cc46a", "radius": 2}


def stage(**kw):
    return dict({"leader": True, "leaderName": "Ana",
                 "games": [["map", "Pin drop"], ["spell", "Spelling bee"]]}, **kw)


def play(game, title, **kw):
    base = {"mode": "play", "game": game, "title": title, "how": "How to play.", "points": 3, "sec": 12, "left": 12000, "len": 20000}
    if kw.get("phase") == "reveal":
        base.update(sec=4, left=3400, len=8000, next="Next round in %d")
    if game in ("spell", "race", "more", "names", "quiz"):
        base["n"] = 1                     # the round, which only these send
    return stage(**dict(base, **kw))


PENS = ["#1B1F27", "#D8433A", "#3A8FE8", "#3CC46A", "#F5B82E", "#B062E0", "#FFFFFF"]   # HostPartyDraw.cpp's seven
BLUFF = [["Paris", 0, 0, 0], ["Lyon", 1, 0, 0], ["Nice", 0, 1, 0]]
BLUFF_SHOWN = [["Paris", 0, 0, 1], ["Lyon", 1, 0, 0], ["Nice", 0, 1, 0]]
SPELL = dict(playing="Bees", speller="Ana", length=5, n=2, say="happy",
             sentence="We are ___ today.")

# Each state the console can send a phone, per game and phase; the fields are
# the ones each game's phone() writes in host/src/HostParty*.cpp.
GAMES = {
    "map": [
        play("map", "Pin drop", phase="aim", prompt="Where is Peru?", placed=False),
        play("map", "Pin drop", phase="aim", prompt="Where is Peru?", placed=True),
        play("map", "Pin drop", phase="reveal", prompt="Where is Peru?", placed=True, km=-1, got=0, lat=-9.2, lon=-75.0),
        play("map", "Pin drop", phase="reveal", prompt="Where is Peru?", placed=True, km=4, got=500, lat=-9.2, lon=-75.0),
        play("map", "Pin drop", phase="reveal", prompt="Where is Peru?", placed=True, km=812, got=120, lat=-9.2, lon=-75.0),
        # The console's own words, as it sends them now; the states above have none, and the page composes its own.
        play("map", "Pin drop", phase="reveal", prompt="¿Dónde está Perú?", placed=True, km=812, got=120, lat=-9.2, lon=-75.0,
             result="A 812 km.  +120"),
    ],
    "draw": [
        play("draw", "Draw and guess", phase="draw", drawer="Ana", word="cat", pens=PENS, got=False, letters=3),
        play("draw", "Draw and guess", phase="guess", drawer="Ben", got=False, letters=3),
        play("draw", "Draw and guess", phase="guess", drawer="Ben", got=True, letters=3),
        play("draw", "Draw and guess", phase="guess", drawer="Ben", got=False, letters=3, line="Ben dessine. 3 lettres."),
        play("draw", "Draw and guess", phase="reveal", drawer="Ben", word="cat", got=False, letters=3),
    ],
    "bluff": [
        play("bluff", "Bluff quiz", phase="write", q="The capital of France?", done=False),
        play("bluff", "Bluff quiz", phase="write", q="The capital of France?", done=True),
        play("bluff", "Bluff quiz", phase="vote", q="The capital of France?", done=False, answers=BLUFF),
        play("bluff", "Bluff quiz", phase="vote", q="The capital of France?", done=True, answers=BLUFF),
        play("bluff", "Bluff quiz", phase="reveal", q="The capital of France?", done=True, answers=BLUFF_SHOWN, got=2),
        play("bluff", "Bluff quiz", phase="reveal", q="The capital of France?", done=True, answers=BLUFF_SHOWN, got=2,
             result="+2 за раунд"),
    ],
    "spell": [
        play("spell", "Spelling bee", phase="spell", team="Bees", ours=True, myTurn=True, typed="ha", **SPELL),
        play("spell", "Spelling bee", phase="spell", team="Bees", ours=True, myTurn=False, typed="", **SPELL),
        play("spell", "Spelling bee", phase="spell", team="Wasps", ours=False, myTurn=False, typed="hap",
             **{k: v for k, v in SPELL.items() if k not in ("say", "sentence")}),
        play("spell", "Spelling bee", phase="spell", team="watching", ours=False, myTurn=False, typed="h",
             **{k: v for k, v in SPELL.items() if k not in ("say", "sentence")}),
        play("spell", "Spelling bee", phase="reveal", team="Bees", ours=True, myTurn=False, typed="happy", spelt=True, **SPELL),
        play("spell", "Spelling bee", phase="reveal", team="Wasps", ours=False, myTurn=False, typed="hapy", spelt=False,
             **{k: v for k, v in SPELL.items() if k != "sentence"}),
        play("spell", "Spelling bee", phase="spell", team="Bees", ours=True, myTurn=True, typed="h",
             line="आप मधुमक्खी हैं। मधुमक्खियाँ वर्तनी बता रही हैं।", turn="आपकी बारी: अगला अक्षर।", **SPELL),
        play("spell", "Spelling bee", phase="spell", team="Bees", ours=True, myTurn=False, typed="h",
             line="Eres una abeja. Deletrean las abejas.", turn="Ana escribe la siguiente letra.", **SPELL),
        play("spell", "Spelling bee", phase="spell", team="watching", ours=False, myTurn=False, typed="h",
             line="You are watching. The Bees are spelling.", **{k: v for k, v in SPELL.items() if k not in ("say", "sentence")}),
        play("spell", "Spelling bee", phase="reveal", team="Bees", ours=True, myTurn=False, typed="happy", spelt=True,
             line="You are a Bee. The Bees are spelling.", result="Spelt! The word was happy.", **SPELL),
    ],
    "race": [
        play("race", "Number race", phase="answer", q="7 + 5 = ?", done=False, choice=-1, opts=[11, 12, 13, 14]),
        play("race", "Number race", phase="answer", q="7 + 5 = ?", done=True, choice=1, right=True, opts=[11, 12, 13, 14]),
        play("race", "Number race", phase="answer", q="7 + 5 = ?", done=True, choice=0, right=False, opts=[11, 12, 13, 14]),
        play("race", "Number race", phase="reveal", q="7 + 5 = ?", done=True, choice=1, right=True, opts=[11, 12, 13, 14], answer=1, got=3),
        play("race", "Number race", phase="reveal", q="7 + 5 = ?", done=False, choice=-1, opts=[11, 12, 13, 14], answer=1, got=0),
    ],
    "more": [
        play("more", "Which is more?", phase="pick", q="Which has more people?", sides=["Peru", "Chile"], choice=-1, done=False, run=0),
        play("more", "Which is more?", phase="pick", q="Which has more people?", sides=["Peru", "Chile"], choice=0, done=True, run=2),
        play("more", "Which is more?", phase="reveal", q="Which has more people?", sides=["Peru", "Chile"], choice=0, done=True, run=3,
             answer=0, got=2, amounts=["34 million", "19 million"]),
        play("more", "Which is more?", phase="reveal", q="Which has more people?", sides=["Peru", "Chile"], choice=1, done=True, run=0,
             answer=0, got=0, amounts=["34 million", "19 million"]),
    ],
    "names": [
        play("names", "Name one", phase="name", q="Name an animal", letter="c", each=3, done=False, found=[["Cat", 0]]),
        play("names", "Name one", phase="name", q="Name an animal", letter="c", each=3, done=True,
             found=[["Cat", 0], ["Cow", 0], ["Crab", 0]]),
        play("names", "Name one", phase="reveal", q="Name an animal", letter="c", each=3, done=True,
             found=[["Cat", 1], ["Cow", 2]], got=3, spares=["Camel", "Crow"]),
        play("names", "Name one", phase="reveal", q="Name an animal", letter="c", each=3, done=False, found=[], got=0, spares=[]),
    ],
    "quiz": [
        play("quiz", "Quiz time", phase="answer", q="Which flag is this?", subject="Flags", pic=True, done=False, choice=-1,
             opts=["Peru", "Chile", "Spain", "Italy"]),
        play("quiz", "Quiz time", phase="answer", q="6 x 7", subject="", pic=False, done=True, choice=2, right=True,
             opts=["40", "41", "42", "43"]),
        play("quiz", "Quiz time", phase="reveal", q="6 x 7", subject="Times tables", pic=False, done=True, choice=2, right=True,
             opts=["40", "41", "42", "43"], answer=2, got=2),
        play("quiz", "Quiz time", phase="reveal", q="6 x 7", subject="Times tables", pic=False, done=True, choice=0, right=False,
             opts=["40", "41", "42", "43"], answer=2, got=0),
    ],
}

# The moment before a question, the same for every game.
for _game in GAMES:
    GAMES[_game].append(play(_game, "A game", phase="ready", ready="Round 2 of 6", more="Level 1: Animals", get="Get ready",
                             sec=20, left=20000))

OTHER = [
    ("pick, leader", stage(mode="pick")),
    ("pick, not leader", stage(mode="pick", leader=False)),
    ("lobby asking, leader", stage(mode="lobby", game="quiz", title="Quiz time", how="Answer first.", points=0,
                                   ask="Which quiz?", choices=["Flags", "Times tables"])),
    ("lobby asking, not leader", stage(mode="lobby", game="quiz", title="Quiz time", how="Answer first.", points=0,
                                       ask="How hard?", choices=["Easy", "Hard"], leader=False)),
    ("lobby, leader", stage(mode="lobby", game="map", title="Pin drop", how="Tap the map.", points=0)),
    ("lobby, not leader", stage(mode="lobby", game="map", title="Pin drop", how="Tap the map.", points=0, leader=False)),
    ("lobby, its words in English", stage(mode="lobby", game="draw", title="Draw and guess", how="Draw the word.", points=0,
                                          english="The words in this game are in English.")),
    ("scores, leader", stage(mode="scores", game="map", title="Pin drop", how="Tap the map.", points=7)),
    ("scores, not leader", stage(mode="scores", game="map", title="Pin drop", how="Tap the map.", points=7, leader=False)),
]

# The remote and the buzzer, around the stage: (party, phase, mode, extra).
REMOTE = [
    (False, "wait", "pad", {}),
    (False, "wait", "touch", {"sw": 320, "sh": 240}),
    (False, "wait", "text", {}),
    (False, "wait", "digits", {}),
    (False, "wait", "pad", {"paired": True, "ask": {"title": "Phones will disconnect", "text": "Phones connected now: 3.", "yes": "Join",
                                                    "no": "Not now"}}),
    (True, "wait", "pad", {}),
    (True, "buzz", "pad", {"buzzed": False}),
    (True, "buzz", "pad", {"buzzed": True}),
    (True, "answering", "pad", {"mine": True, "winner": "Ana"}),
    (True, "answering", "pad", {"mine": False, "winner": "Ben"}),
    (True, "answered", "pad", {"winner": "Ben", "order": [["Ben", 0], ["Ana", 340]]}),
    (True, "wait", "pad", {"full": True}),
]

HARNESS = r"""
"use strict";
const __errors=[];
class ClassList{constructor(){this.s=new Set()}add(...c){c.forEach(x=>this.s.add(x))}remove(...c){c.forEach(x=>this.s.delete(x))}
 contains(c){return this.s.has(c)}toggle(c,on){if(on===undefined)on=!this.s.has(c);if(on)this.s.add(c);else this.s.delete(c);return on}}
const __noop=()=>{};
/* What the page paints: each fill's colour and corners, and any call that paints without them. */
const __paint={ops:[],path:[],style:""};
const __ctx=new Proxy({},{get:(o,k)=>(...a)=>{
  if(k==="beginPath")__paint.path=[];
  else if(k==="arc")__paint.path.push([a[0]-a[2],a[1]-a[2]],[a[0]+a[2],a[1]+a[2]]);
  else if(k==="moveTo"||k==="lineTo")__paint.path.push([a[0],a[1]]);
  else if(k==="fill")__paint.ops.push({c:__paint.style,p:__paint.path});
  else if(k==="fillRect")__paint.ops.push({paper:true,c:__paint.style,w:a[2]});
  else if(k!=="closePath")__paint.ops.push({other:k})},
 set:(o,k,v)=>{if(k==="fillStyle")__paint.style=v;return true}});
class Elem{
 constructor(tag){this.tagName=String(tag).toUpperCase();this.children=[];this.parentNode=null;this.classList=new ClassList();
  this.dataset={};this.style={setProperty:__noop};this._text="";this.value="";this.width=300;this.height=300;this.clientWidth=300;
  this.disabled=false;this.id="";this.listeners={}}
 set className(v){this.classList=new ClassList();String(v).split(/\s+/).filter(Boolean).forEach(c=>this.classList.add(c))}
 get className(){return[...this.classList.s].join(" ")}
 set textContent(v){this.children.forEach(c=>c.parentNode=null);this.children=[];this._text=String(v)}
 get textContent(){return this._text+this.children.map(c=>c.textContent).join("")}
 appendChild(c){c.parentNode=this;this.children.push(c);return c}
 remove(){if(this.parentNode){this.parentNode.children=this.parentNode.children.filter(c=>c!==this);this.parentNode=null}}
 get isConnected(){let e=this;while(e.parentNode)e=e.parentNode;return e===__root}
 addEventListener(t,f){(this.listeners[t]=this.listeners[t]||[]).push(f)}
 setAttribute(k,v){(this.attrs=this.attrs||{})[k]=String(v)}getAttribute(k){return(this.attrs||{})[k]}
 /* The page asks for "tag", "#id tag", "[data-x]" and "tag[name=value]". */
 querySelectorAll(q){const sp=q.indexOf(" ");
  if(sp>0){const from=__find(this,e=>"#"+e.id===q.slice(0,sp))[0];return from?from.querySelectorAll(q.slice(sp+1)):[]}
  const m=/^(\w*)(?:\[([\w-]+)(?:=([\w-]+))?\])?$/.exec(q);if(!m)throw new Error("the DOM stand-in cannot look up "+q);
  return __find(this,e=>e!==this&&(!m[1]||e.tagName===m[1].toUpperCase())&&(!m[2]||(e.getAttribute(m[2])!==undefined&&(!m[3]||e.getAttribute(m[2])===m[3]))))}
 querySelector(q){return this.querySelectorAll(q)[0]||null}
 getContext(){return __ctx}
 getBoundingClientRect(){return{left:0,top:0,width:300,height:300}}
 setPointerCapture(){}focus(){}blur(){}
}
function __find(e,f,out=[]){if(f(e))out.push(e);e.children.forEach(c=>__find(c,f,out));return out}
function __grow([tag,attrs,kids]){const e=new Elem(tag);
 for(const k in attrs){e.setAttribute(k,attrs[k]);if(k==="id")e.id=attrs[k];if(k==="class")e.className=attrs[k];
  if(k.startsWith("data-"))e.dataset[k.slice(5)]=attrs[k]}
 kids.forEach(c=>{if(typeof c==="string")e._text+=c;else e.appendChild(__grow(c))});return e}
/* The page's own elements: an id nothing has is null, as in a browser. */
const __root=__grow(__TREE__);
globalThis.window=globalThis;
const __heard={};globalThis.addEventListener=(t,f)=>{(__heard[t]=__heard[t]||[]).push(f)};
globalThis.document={addEventListener:globalThis.addEventListener,
documentElement:__root,
 getElementById(id){return __find(__root,e=>e.id===id)[0]||null},
 createElement(t){return new Elem(t)},
 querySelector:q=>__root.querySelector(q),
 querySelectorAll:q=>__root.querySelectorAll(q)};
globalThis.localStorage={kept:{},getItem(k){return this.kept[k]===undefined?null:this.kept[k]},setItem(k,v){this.kept[k]=String(v)}};
globalThis.innerHeight=900;
globalThis.scrollTo=__noop;
try{Object.defineProperty(globalThis,"navigator",{value:{vibrate:__noop},configurable:true})}catch(x){}
globalThis.location={host:"192.168.4.1"};
globalThis.requestAnimationFrame=f=>f();
let __ws=null;
globalThis.WebSocket=class{constructor(){__ws=this;this.readyState=1;this.sent=[]}send(s){this.sent.push(s)}close(){this.closed=true}};
globalThis.SpeechSynthesisUtterance=class{constructor(s){this.text=s}};
const __voices={on:false};
globalThis.speechSynthesis={getVoices:()=>__voices.on?[{localService:true,lang:"en-GB"}]:[],cancel:__noop,speak:__noop};
"""

DRIVER = r"""
;(function(){
 const STATES=__STATES__;
 const ev={clientX:40,clientY:30,pointerId:1,key:"Enter",preventDefault(){}};
 function walk(e,f){const kids=[...e.children];f(e);kids.forEach(c=>walk(c,f))}
 function fire(e){if(e.tagName==="INPUT")e.value="1234";
  for(const k of["onclick","onpointerdown","onpointermove","onpointerup","onlostpointercapture","onkeydown"])
   if(typeof e[k]==="function")e[k](ev);
  for(const k in e.listeners)e.listeners[k].forEach(f=>f(ev))}
 function bad(e){const s=e.textContent;return/undefined|NaN|\[object/.test(s)?s:""}
 function run(label,fn){try{fn()}catch(x){__errors.push(label+": "+(x&&x.stack?x.stack.split("\n").slice(0,2).join(" | "):x))}}
 const say=m=>__ws.onmessage({data:JSON.stringify(m)});
 for(const lang of __LANGS__)for(const voice of[false,true]){
  __voices.on=voice;
  for(const s of STATES){
   const label=lang+(voice?", a voice":"")+", "+s.label;
   run(label,()=>{
    __ws.onopen();st={party:false};shownKey="";
    say({t:"you",token:7,seat:s.joined?0:-1,name:"Ana"});
    shownKey="";
    say(Object.assign({t:"state",look:Object.assign({},__LOOK__,{lang})},s.state));
    const txt=bad(__root);
    if(txt)throw new Error("drew "+JSON.stringify(txt.slice(0,160)));
    walk(__root,e=>run(label+", pressing "+JSON.stringify(e.textContent.slice(0,30)),()=>fire(e)));
   });
  }
 }
 /* A ninth phone: turned away and told so while the states say so, then
  * free to join as soon as one says there is a seat. */
 for(const lang of __LANGS__)run(lang+", a phone the group is full for",()=>{
  __ws.onopen();st={party:false};shownKey="";
  const look=Object.assign({},__LOOK__,{lang}),want=__FULL__[lang];
  const shows=when=>{const f=$("full");
   if(f.classList.contains("hide")||f.textContent!==want)
    throw new Error(when+": the page shows "+JSON.stringify(f.classList.contains("hide")?"nothing":f.textContent)+", not "+JSON.stringify(want))};
  say({t:"you",token:0,seat:-1,name:""});
  say({t:"state",look,party:true,phase:"wait",full:true,stage:{mode:"pick",leader:false,leaderName:"Ana",games:[]}});
  shows("told the group is full");
  const lobby={mode:"lobby",game:"map",title:"Pin drop",how:"Tap the map.",points:0,leader:false,leaderName:"Ana",games:[]};
  say({t:"state",look,party:true,phase:"wait",full:true,stage:lobby});
  shows("the state after that");
  say({t:"state",look,party:true,phase:"wait",full:false,stage:lobby});
  if(!$("full").classList.contains("hide")||$("full").textContent)throw new Error("a seat is free, and the page still says the group is full");
  if($("join").classList.contains("hide"))throw new Error("a seat is free, and there is no way to join");
  say({t:"you",token:9,seat:3,name:"Zoe"});
  say({t:"state",look,party:true,phase:"wait",full:true,stage:{mode:"pick",leader:false,leaderName:"Ana",games:[]}});
  if(!$("full").classList.contains("hide"))throw new Error("seated, and still told the group is full");
 });
 /* The clock is the console's: how full, the seconds, what comes next. */
 for(const lang of __LANGS__)run(lang+", the clock",()=>{
  let at=1e6;const real=Date.now;Date.now=()=>at;
  try{
   __ws.onopen();st={party:false};shownKey="";
   const look=Object.assign({},__LOOK__,{lang}),base=__CLOCK__;
   say({t:"you",token:7,seat:0,name:"Ana"});
   const shows=(m,wait,cls,says,width)=>{say({t:"state",look,party:true,phase:"wait",stage:Object.assign({},base,m)});at+=wait;clockShow();
    const c=$("clock"),w=parseFloat(c.children[1].children[0].style.width);
    if(c.className!==cls||!c.children[0].textContent.includes(says)||Math.abs(w-width)>.6)
     throw new Error("wanted "+[cls,says,width]+" and it shows "+[c.className,c.children[0].textContent,w])};
   shows({phase:"ready",ready:"Sum 1 of 8",more:"",get:"Get ready",left:20000,len:20000},900,"","Get ready",100);
   if(!$("stage").textContent.includes("Sum 1 of 8"))throw new Error("it does not say which sum comes");
   shows({left:20000,len:20000},8000,"","12",60);
   shows({left:4000,len:20000},1000,"low","3",15);
   shows({phase:"reveal",answer:1,got:0,next:"Next sum in %d",left:8000,len:8000},4500,"next","Next sum in 4",43.75);
   shows({phase:"reveal",answer:1,got:0,left:700,len:0},100,"","",0);
   if($("clock").children[0].textContent)throw new Error("a wait with no end counts seconds");
  }finally{Date.now=real}
 });
 /* A phone that slept (issue 355): back in view with nothing heard for a
  * while it opens a new line, says hello with its seat and lets the old go. */
 run("a phone that woke",()=>{
  const was=__ws,clock=Date.now;let ahead=0;Date.now=()=>clock()+ahead;
  try{__ws.onopen();say({t:"you",token:7,seat:0,name:"Ana"});
   const wake=()=>__heard.visibilitychange.forEach(f=>f());
   ahead=9000;wake();if(__ws!==was)throw new Error("a line that is alive was dropped");
   document.hidden=true;ahead=60000;wake();if(__ws!==was)throw new Error("a page nobody sees asked for a new line");
   document.hidden=false;wake();if(__ws===was||!was.closed||was.onclose)throw new Error("a page that woke stayed on a dead line");
   __ws.onopen();if(!__ws.sent.some(m=>m.startsWith("hello 7 ")))throw new Error("a page that woke did not ask for its seat");
  }finally{Date.now=clock}
 });
 /* The console changes its network (issue 413): the question is the remote's
  * alone and its buttons answer it, and what to do next outlives the
  * connection. */
 for(const lang of __LANGS__)run(lang+", the console changing networks",()=>{
  const look=Object.assign({},__LOOK__,{lang}),need=(ok,what)=>{if(!ok)throw new Error(what)},hid=i=>$(i).classList.contains("hide");
  const to=over=>say(Object.assign({t:"state",look,paired:true,party:false,phase:"wait",stage:{mode:"off"}},over));
  const q={title:"Phones will disconnect",text:"Phones connected now: 3.",yes:"Join",no:"Not now"};
  __ws.onopen();say({t:"you",token:7,seat:0,name:"Ana"});__ws.sent=[];
  to({ask:q});need(!hid("ask")&&$("ask").textContent.includes(q.text),"the question is not shown");
  const b=__find($("ask"),e=>e.tagName==="BUTTON");b[0].onclick();b[1].onclick();
  need(__ws.sent.join()==="say no,say yes","its buttons send "+__ws.sent.join());
  to({ask:q,paired:false});need(hid("ask"),"a phone that never typed the code is asked");
  to({});need(hid("ask"),"the question stays when it is over");
  say({t:"moving",title:"The console is changing its Wi-Fi",steps:["Join this phone to attic.","Scan the new code on the TV."]});
  need(!hid("lost")&&$("lost").textContent.includes("1. Join this phone to attic."),"it does not say what to do");
  to({});__ws.onclose();need(!hid("lost")&&$("lost").textContent.includes("attic"),"what to do went with the connection");
  __ws.onopen();need(hid("lost"),"connected again, and it still says how to come back");
 });
 /* The drawing pad (issue 336): a red line is painted as small filled shapes
  * and nothing else, a second finger draws nothing, and the picture comes
  * back whole when the pad changes size or the page is drawn again. */
 run("the drawing pad",()=>{
  const PENS=["#1B1F27","#D8433A","#FFFFFF"],sg={mode:"play",game:"draw",title:"Draw and guess",phase:"draw",drawer:"Ana",word:"cat",pens:PENS,got:false,letters:3,sec:60,leader:false,leaderName:"Ben",points:0,games:[]};
  const state=over=>say({t:"state",party:false,phase:"wait",stage:Object.assign({},sg,over)});
  const need=(ok,what)=>{if(!ok)throw new Error(what)};
  __ws.onopen();shownKey="";say({t:"you",token:7,seat:0,name:"Ana"});state({phase:"guess"});state({});
  let c=$("pad");const at=(id,x,y,more)=>Object.assign({pointerId:id,clientX:x,clientY:y,isPrimary:id===1,preventDefault(){}},more);
  need(c.width===300,"the pad is "+c.width+" pixels wide, not the phone's 300");
  __find(__root,e=>e.className==="pens")[0].children[1].onclick();
  __ws.sent=[];__paint.ops=[];
  c.onpointerdown(at(1,60,60));for(let x=70;x<=240;x+=10)c.onpointermove(at(1,x,60));
  c.onpointerdown(at(2,150,290));c.onpointermove(at(2,20,280));c.onpointermove(at(1,240,120));
  const drawn=()=>{need(__paint.ops.length>0,"nothing was painted");need(!__paint.ops.some(o=>o.other),"the pad paints with "+(__paint.ops.find(o=>o.other)||{}).other);
   const f=__paint.ops.filter(o=>!o.paper);need(f.every(o=>o.c==="#D8433A"),"a red line is painted in another colour");
   const k=c.width/300,ys=f.flatMap(o=>o.p.map(p=>p[1])),xs=f.flatMap(o=>o.p.map(p=>p[0]));
   need(Math.min(...ys)>=55*k&&Math.max(...ys)<=125*k&&Math.min(...xs)>=55*k&&Math.max(...xs)<=245*k,"red is painted away from the line drawn");return f.length};
  drawn();c.onpointerup(at(2,20,280));c.onpointermove(at(1,240,122));
  c.onpointerup(at(1,240,122));
  const sent=__ws.sent.filter(m=>m.startsWith("g d "));
  need(sent.length&&sent.every(m=>m.split(" ")[3]==="1"),"the line went to the console in another colour");
  need(!sent.some(m=>m.split(" ").slice(4).some((v,j)=>j%2&&v>500)),"the second finger drew on the television");
  __paint.ops=[];c.onpointerdown(at(1,60,60));c.onpointerup(at(1,60,60));
  c.clientWidth=200;__paint.ops=[];__heard.resize.forEach(f=>f());c.clientWidth=300;
  need(c.width===200&&__paint.ops[0]&&__paint.ops[0].paper&&__paint.ops[0].w===200,"a pad of another size is not painted again");
  need(drawn()>10,"the drawing is lost when the pad changes size");
  __paint.ops=[];state({leader:true});c=$("pad");
  need(drawn()>10,"the drawing is lost when the page is drawn again");
  __paint.ops=[];state({phase:"reveal"});state({word:"dog"});
  need(!__paint.ops.some(o=>!o.paper),"the last drawing is on the next one's pad");
  /* A thumb holding the phone lies on the pad first, and stirs a little. */
  const timer=globalThis.setTimeout;let beat=null;globalThis.setTimeout=(f,ms)=>ms===60?(beat=f,0):timer(f,ms);
  try{state({word:"sun"});c=$("pad");__ws.sent=[];
   const strokes=()=>__ws.sent.filter(m=>m.startsWith("g d "));
   c.onpointerdown(at(1,20,290));c.onpointermove(at(1,22,289));beat();
   need(!strokes().length,"a resting thumb is sent to the television");
   __paint.ops=[];c.onpointerdown(at(2,60,60));for(let x=70;x<=240;x+=10)c.onpointermove(at(2,x,60));
   c.onpointermove(at(1,40,280));beat();c.onpointerup(at(2,240,60));
   need(drawn()>10,"with a thumb on the pad the finger draws nothing");
   need(strokes().length&&!strokes().some(m=>m.split(" ").slice(4).some((v,j)=>j%2&&v>500)),"with a thumb on the pad the line is not what is sent");
   c.onpointerup(at(1,40,280));__ws.sent=[];
   c.onpointerdown(at(1,60,60));c.onpointerup(at(1,60,60));need(strokes().length===1,"a dot by itself is not sent");
  }finally{globalThis.setTimeout=timer}
 });
 /* The small remote under a game: whose it is, when it folds by itself,
  * whose choice holds, and that no key stays down past its question. */
 for(const lang of __LANGS__)run(lang+", the remote under a game",()=>{
  localStorage.kept={};underWant=null;tab(true);__ws.onopen();st={party:false};shownKey="";
  const look=Object.assign({},__LOOK__,{lang}),race=__RACE__,draw=__DRAW__;
  const to=(paired,sg)=>say({t:"state",look,paired,party:true,phase:"wait",stage:sg});
  const is=(when,on,open)=>{const a=!$("under").classList.contains("hide"),b=!$("underKeys").classList.contains("hide");
   if(a!==on||b!==open)throw new Error(when+": the small remote is "+(a?b?"open":"one line":"not there"))};
  const press=(k,ev2)=>__find($("underKeys"),e=>e.dataset.k===k)[0].listeners[ev2].forEach(f=>f(ev));
  say({t:"you",token:7,seat:0,name:"Ana"});
  to(false,race);is("a phone that never typed the code",false,false);
  to(true,race);is("a sum, with room",true,true);
  if(__find($("underKeys"),e=>e.dataset.k==="home").length)throw new Error("Home is on the small remote");
  __ws.sent=[];press("up","pointerdown");to(true,Object.assign({},race,{q:"9 + 9 = ?"}));
  if(__ws.sent.join()!=="key up 1,key up 0")throw new Error("a key held as the sum changed: "+__ws.sent.join());
  press("up","pointerup");if(__ws.sent.length!==2)throw new Error("let go twice");
  to(true,draw);is("drawing",true,false);
  $("underBar").onclick();is("drawing, opened by hand",true,true);
  to(true,race);is("a sum after that",true,true);
  $("underBar").onclick();is("a sum, folded by hand",true,false);
  if(localStorage.getItem("brainoUnder")!=="shut")throw new Error("the choice was not kept");
  to(true,Object.assign({},race,{q:"8 + 8 = ?"}));is("the next sum",true,false);
  tab(false);is("the Remote tab",false,false);
  tab(true);say({t:"state",look,paired:true,party:false,phase:"wait",stage:{mode:"off"}});is("no game up",false,false);
  underWant=null;innerHeight=300;to(true,race);$("party").offsetTop=0;$("party").offsetHeight=250;under();is("no room",true,false);
  innerHeight=900;$("party").offsetHeight=0;
  /* From the short page before a question to the taller question itself. */
  const get=Object.assign({},race,{phase:"ready",ready:"Sum 1 of 8",get:"Get ready"});
  const from=(tall,room)=>{say({t:"state",look,paired:true,party:false,phase:"wait",stage:{mode:"off"}});$("party").offsetHeight=100;
   to(true,get);is("before the first sum",true,false);
   $("party").offsetHeight=tall;to(true,Object.assign({},race,{q:tall+" + 1 = ?"}));is("the first sum, "+tall+" tall",true,room);
   $("party").offsetHeight=100;to(true,Object.assign({},get,{ready:"Sum 2 of 8"}));is("before the next sum",true,room)};
  from(800,false);from(300,true);$("party").offsetHeight=0;
 });
 if(__errors.length){console.log(__errors.join("\n"));process.exit(1)}
 console.log("ok "+STATES.length+" states");process.exit(0);
})();
"""


def states(langs):
    out = []
    for party, phase, mode, extra in REMOTE:
        st = dict({"party": party, "phase": phase, "mode": mode}, **extra)
        out.append({"label": f"remote {mode}, {phase}" + (", group games" if party else ""),
                    "joined": True, "state": st})
    for label, sg in OTHER:
        out.append({"label": label, "joined": True, "state": {"party": True, "phase": "wait", "stage": sg}})
    for game, list_ in GAMES.items():
        for k, sg in enumerate(list_):
            for leader in (True, False):
                g = dict(sg, leader=leader)
                out.append({"label": f"{game} {sg['phase']} #{k}" + (", leader" if leader else ""),
                            "joined": True, "state": {"party": True, "phase": "wait", "stage": g}})
    out.append({"label": "not joined, a game up", "joined": False,
                "state": {"party": True, "phase": "wait", "stage": GAMES["spell"][0]}})
    return out


def run_node(js, node, extra):
    faults = []
    langs = ["en"] + sorted(page_table(js)[0])
    with tempfile.TemporaryDirectory() as tmp:
        page = os.path.join(tmp, "page.js")
        with open(page, "w", encoding="utf-8") as f:
            f.write(js)
        r = subprocess.run([node, "--check", page], capture_output=True, text=True)
        if r.returncode:
            return [f"node --check: {(r.stderr or r.stdout).strip()}"]
        test = os.path.join(tmp, "run.js")
        table, _ = page_table(js)
        full = {lang: table.get(lang, {}).get(FULL, FULL) for lang in langs}
        driver = (DRIVER.replace("__STATES__", json.dumps(states(langs) + extra))
                  .replace("__LANGS__", json.dumps(langs)).replace("__LOOK__", json.dumps(LOOK))
                  .replace("__FULL__", json.dumps(full))
                  .replace("__CLOCK__", json.dumps(GAMES["race"][0]))
                  .replace("__RACE__", json.dumps(GAMES["race"][0])).replace("__DRAW__", json.dumps(
                      next(g for g in GAMES["draw"] if g["phase"] == "draw"))))
        with open(test, "w", encoding="utf-8") as f:
            f.write(HARNESS.replace("__TREE__", json.dumps(Tree(page_html()).root)) + "\n" + js.replace('"use strict";', "", 1) + "\n" + driver)
        r = subprocess.run([node, test], capture_output=True, text=True, timeout=120)
        if r.returncode:
            faults += [line for line in (r.stdout + r.stderr).strip().splitlines() if line.strip()]
        else:
            print(f"check_phone_page: {r.stdout.strip()} in {len(langs)} languages, each with and without a voice")
    return faults


def main():
    extra = []
    if len(sys.argv) == 3 and sys.argv[1] == "--states":
        with open(sys.argv[2], encoding="utf-8") as f:
            extra = json.load(f)
    elif len(sys.argv) > 1:
        sys.exit(__doc__)
    html, js = page_html(), page_script()
    faults = [f"{os.path.relpath(PAGE, ROOT)}, script line {ln}: {msg}" for ln, msg in shadow_faults(js)]
    faults += translation_faults(html, js)
    faults += help_faults(html, js)
    faults += id_faults(html, js)

    table = re.search(r"\(\{([^}]*)\}\)\[sg\.game\]", js)
    drawn = set(re.findall(r"(\w+):\w+Ui", table.group(1))) if table else set()
    for gid in party_ids():
        if gid not in drawn:
            faults.append(f"group game '{gid}' has no entry in the phone page's table of games")
        if gid not in GAMES:
            faults.append(f"group game '{gid}' has no states in tools/check_phone_page.py: add its phases to GAMES")

    node = shutil.which("node")
    if node:
        faults += run_node(js, node, extra)
    elif os.environ.get("CI") == "true":
        faults.append("Node is not installed, so the phone page's script was not run")
    else:
        print("check_phone_page: no Node here, so the script was only read, not run (CI runs it)")

    if faults:
        print("check_phone_page: the phone page's script is broken:")
        for f in faults:
            print("  " + f)
        return 1
    print("check_phone_page: ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
