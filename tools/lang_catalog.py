# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The translations as files, and the strings the source asks for.

Shared by tools/gen_lang.py, which turns them into tables the firmware reads,
and tools/check_lang.py, which refuses a set that does not match the source.
Standard library only, so both can run anywhere the other checks do.

WHERE A STRING COMES FROM. Three places, and nothing is listed by hand:

  - every literal inside `tr(...)`, `Lang::tr(...)` or `Lang::key(...)`,
    every `trc("context", "...")`, and the label given to RowList's
    `addRow(...)` and `addSection(...)`, under src/ and host/src/;
  - every app's title, screen title, subtitle, tile label and blurb, and its
    score's label and unit, from AppMetadata and the registry;
  - nothing else. A string a screen draws without tr() is a string that stays
    English, and check_lang.py counts those.

WHERE A TRANSLATION LIVES. lang/<code>.po, one file a language, in gettext's
format, because that is what translators' programs open (Poedit, Weblate).
`#, fuzzy` has its usual meaning there -- a draft somebody who speaks the
language has not read -- except that a fuzzy entry is still used: a drafted
Spanish screen is more use to a Spanish player than an English one. Clearing
the flag is how a reader says "this one is right".
"""

import os
import re

import app_registry_parser as registry
import envs

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LANG_DIR = os.path.join(ROOT, "lang")

# Lang::Id order without English: the order LANG_STRINGS is emitted in.
LANGUAGES = [("es", "Spanish"), ("fr", "French"), ("hi", "Hindi"), ("ru", "Russian"),
             ("pt", "Portuguese")]

TOKEN = re.compile(
    r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
LITERAL = r'"(?:\\.|[^"\\\n])*"'
CALL = re.compile(r'(?<![\w:])(?:Lang::)?(trc|tr)\s*\(|\bLang::(keyOf|key)\s*\('
                  r'|\.(addRow|addSection)\s*\(')

ESCAPES = {"n": "\n", "r": "\r", "t": "\t", '"': '"', "\\": "\\", "'": "'", "0": "\0"}


def unescape(literal):
    """A C++ string literal's characters. \\x and octal escapes spell UTF-8."""
    body = literal[1:-1]
    out = bytearray()
    i = 0
    while i < len(body):
        c = body[i]
        if c != "\\":
            out += c.encode("utf-8")
            i += 1
            continue
        c = body[i + 1]
        if c == "x":
            m = re.match(r"[0-9A-Fa-f]+", body[i + 2:])
            out.append(int(m.group(0), 16) & 0xFF)
            i += 2 + len(m.group(0))
        elif c in "01234567":
            m = re.match(r"[0-7]{1,3}", body[i + 1:])
            out.append(int(m.group(0), 8) & 0xFF)
            i += 1 + len(m.group(0))
        else:
            out += ESCAPES[c].encode("utf-8")
            i += 2
    return out.decode("utf-8")


def without_comments(text):
    """The source with comments blanked, line numbers kept."""
    return TOKEN.sub(
        lambda m: re.sub(r"[^\n]", " ", m.group(0)) if m.group(0)[0] == "/" else m.group(0), text)


def balanced(text, start):
    """The end of the parenthesis opened just before `start`."""
    depth = 1
    i = start
    while depth:
        m = TOKEN.match(text, i)
        if m:
            i = m.end()
            continue
        depth += {"(": 1, ")": -1}.get(text[i], 0)
        i += 1
    return i - 1


def first_argument(text):
    """An argument list as far as its first comma at the top level."""
    depth = i = 0
    while i < len(text):
        m = TOKEN.match(text, i)
        if m:
            i = m.end()
            continue
        if text[i] == "," and depth == 0:
            return text[:i]
        depth += {"(": 1, "[": 1, "{": 1, ")": -1, "]": -1, "}": -1}.get(text[i], 0)
        i += 1
    return text


def literals(text):
    """The string literals of an argument list, adjacent ones joined."""
    return ["".join(unescape(x) for x in re.findall(LITERAL, run))
            for run in re.findall(r"%s(?:\s*%s)*" % (LITERAL, LITERAL), text)]


def source_files():
    for top in (("src",), ("host", "src")):
        for base, dirs, names in os.walk(os.path.join(ROOT, *top)):
            dirs.sort()
            for name in sorted(names):
                if name.endswith((".cpp", ".h")) and not name.startswith(("Lang", "HostLang")):
                    path = os.path.join(base, name)
                    yield os.path.relpath(path, ROOT).replace("\\", "/"), path


def metadata_strings():
    for app in registry.playable_apps():
        for text in (app.title, app.screen_title, app.subtitle, app.label, app.blurb):
            yield text, app.source_file.replace("\\", "/")
        if app.score:
            yield app.score.label, app.source_file.replace("\\", "/")
            yield app.score.unit, app.source_file.replace("\\", "/")
    for app in registry.system_apps():
        yield app.title, "src/engine/AppRegistry.cpp"
        yield app.subtitle, "src/engine/AppRegistry.cpp"


def titles():
    """Every app's title: what the launcher sorts."""
    return ([app.title for app in registry.playable_apps()]
            + [app.title for app in registry.system_apps()])


def wanted():
    """{(context, english): [files]} for every string the source translates.
    The context is "" for plain tr()."""
    keys, later = {}, {}

    def add(context, text, where):
        if text and re.search(r"[^\W\d_]", text):
            files = keys.setdefault((context, text), [])
            if where not in files:
                files.append(where)

    for text, where in metadata_strings():
        add("", text, where)
    for rel, path in source_files():
        with open(path, encoding="utf-8") as handle:
            text = without_comments(handle.read())
        for m in CALL.finditer(text):
            inside = text[m.end():balanced(text, m.end())]
            found = literals(first_argument(inside) if m.group(3) else inside)
            if m.group(1) == "trc" or m.group(2) == "keyOf":
                if m.group(1) and len(found) == 1:   # a table's string, marked there by keyOf()
                    later.setdefault(found[0], rel)
                    continue
                if len(found) < 2:
                    raise ValueError("%s: trc() wants a literal context and string" % rel)
                for s in found[1:]:
                    add(found[0], s, rel)
            else:
                for s in found:
                    add("", s, rel)
    for context, rel in later.items():
        if not any(key[0] == context for key in keys):
            raise ValueError("%s: no keyOf() has the context %r" % (rel, context))
    return keys


# The games, as against the system screens that live beside them in
# src/games/. A string only games draw is carried by the Linux and Android
# build alone (tools/gen_lang.py, SETS); one any system screen draws, and every
# app's title, subtitle and blurb, is carried by every build.
# The group games and the phones' join card are only ever on a television
# (host/src/HostParty*, Party*, HostPhones*), and so is their tile
# (HostGroupGames.cpp): no board draws them. Nor
# does a board say what Android's sliders cannot reach (HostLevelNotes.h),
# or ask to keep a tablet on Braino (HostKioskWords.h), or say that Android
# will not let it hear other consoles (HostHearWords.h), or name a set of
# sounds, since it carries one (HostSoundSetWords.h).
GAME_FILE = re.compile(r"^src/games/(?!(About|Nearby|Profile|Progress|Scores|Settings|SystemInfo|Wifi))"
                       r"|^host/src/(HostParty|HostGroupGames|Party|HostPhones|HostStage|HostLevelNotes|HostKioskWords|HostSoundSetWords|HostHearWords)")


# What a file outside the games draws for one game alone: with the game out of
# the boards' images, so are its words.
FOR_ONE_GAME = {"src/engine/QuizProviders.cpp": "mixbag"}


def device_keys(keys):
    """The part of wanted() the boards carry: not only games draw it.

    A game no ESP32 image carries the code of ([esp32_games_out] in
    platformio.ini) is still a tile there, so its title and subtitle stay; its
    blurb and its score are About's and Scores', which do not list it."""
    out = envs.games_out_everywhere(envs.read_ini())
    metadata = set()
    for app in registry.playable_apps():
        texts = [app.title, app.screen_title, app.subtitle, app.label]
        if app.id not in out:
            texts.append(app.blurb)
            if app.score:
                texts += [app.score.label, app.score.unit]
        metadata |= {("", text) for text in texts}
    for app in registry.system_apps():
        metadata |= {("", app.title), ("", app.subtitle)}
    listed = {}
    for text, where in metadata_strings():
        listed.setdefault(("", text), set()).add(where)

    def games_alone(key, files):
        return all(GAME_FILE.match(f) or FOR_ONE_GAME.get(f) in out
                   or f in listed.get(key, ()) for f in files)

    return {key: files for key, files in keys.items()
            if key in metadata or not games_alone(key, files)}


# ---- placeholders --------------------------------------------------------

# %% is a placeholder here too: dropped or doubled, it changes what printf
# prints. Only the conversions the firmware uses.
PLACEHOLDER = re.compile(r"%(?:%|[-+ 0#]*(?:\d+|\*)?(?:\.(?:\d+|\*))?(?:hh|h|ll|l|z)?[diuxXcsfge])")


def placeholders(text):
    return PLACEHOLDER.findall(text)


# ---- .po -----------------------------------------------------------------

class Entry:
    __slots__ = ("context", "english", "text", "draft", "note")

    def __init__(self, context, english, text="", draft=True, note=""):
        self.context, self.english, self.text = context, english, text
        self.draft, self.note = draft, note

    @property
    def key(self):
        return self.context, self.english


def po_path(code):
    return os.path.join(LANG_DIR, code + ".po")


def po_quote(text):
    return '"%s"' % (text.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n"))


def read_po(code):
    """(header comment, entries). Reads what write_po() and Poedit write."""
    path = po_path(code)
    if not os.path.isfile(path):
        return "", []
    entries, header = [], []
    cur = {}
    field = None

    def flush():
        if "msgid" in cur:
            if cur["msgid"] != "" or cur.get("msgctxt"):
                entries.append(Entry(cur.get("msgctxt", ""), cur["msgid"], cur.get("msgstr", ""),
                                     cur.get("fuzzy", False), "\n".join(cur.get("note", []))))
        cur.clear()

    with open(path, encoding="utf-8") as handle:
        for number, line in enumerate(handle, 1):
            line = line.strip()
            if line == "":
                flush()
                field = None
                continue
            if line.startswith("#~"):
                continue
            if line.startswith("#"):
                if not entries and "msgid" not in cur and not line.startswith(("#,", "#:", "#.")):
                    header.append(line)
                elif line.startswith("#,"):
                    cur["fuzzy"] = "fuzzy" in line
                elif line.startswith("# ") and entries:
                    cur.setdefault("note", []).append(line[2:])
                continue
            m = re.match(r'(msgctxt|msgid|msgstr)\s+(".*")$', line)
            if m:
                field = m.group(1)
                cur[field] = unescape(m.group(2))
            elif line.startswith('"') and field:
                cur[field] += unescape(line)
            else:
                raise ValueError("%s:%d: cannot read %r" % (path, number, line))
    flush()
    return "\n".join(header), entries


def write_po(code, name, header, entries, files):
    out = [header, 'msgid ""', 'msgstr ""',
           '"Project-Id-Version: Braino!\\n"',
           '"Language: %s\\n"' % code,
           '"MIME-Version: 1.0\\n"',
           '"Content-Type: text/plain; charset=UTF-8\\n"',
           '"Content-Transfer-Encoding: 8bit\\n"', ""]
    for e in entries:
        if e.note:
            out += ["# " + line for line in e.note.split("\n")]
        out.append("#: " + " ".join(files.get(e.key, [])))
        if e.draft:
            out.append("#, fuzzy")
        if e.context:
            out.append("msgctxt " + po_quote(e.context))
        out += ["msgid " + po_quote(e.english), "msgstr " + po_quote(e.text), ""]
    os.makedirs(LANG_DIR, exist_ok=True)
    with open(po_path(code), "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(out))


# ---- what both sides must compute alike ------------------------------------

def fnv(text):
    h = 2166136261
    for b in text.encode("utf-8"):
        h = (h ^ b) * 16777619 & 0xFFFFFFFF
    return h


def hash_of(context, english):
    """Lang.cpp's hashOn(): gettext's context separator in between."""
    return fnv(context + "\x04" + english if context else english)


def digest():
    """Of everything the generated files are made from, so a checker with no
    font tools can tell when they were not regenerated."""
    import hashlib
    h = hashlib.sha256()
    paths = [po_path(code) for code, _ in LANGUAGES]
    paths += [os.path.join(ROOT, *p) for p in (
        ("host", "fonts", "FreeSans-Braino.ttf"), ("tools", "lang_font5x7.py"),
        ("tools", "gen_lang.py"))]
    for path in paths:
        if path.endswith(".po"):
            # What a string says, not which file draws it or who has read it.
            _, entries = read_po(os.path.basename(path)[:-3])
            for e in entries:
                h.update(("%s\x04%s\x00%s\x00" % (e.context, e.english, e.text)).encode("utf-8"))
        else:
            with open(path, "rb") as handle:
                h.update(handle.read().replace(b"\r\n", b"\n"))
    for title in titles():
        h.update(title.encode("utf-8") + b"\0")
    return h.hexdigest()[:16]
