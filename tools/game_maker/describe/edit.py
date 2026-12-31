# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Changing a game: a list of edits, on a copy, checked whole, or not at all.

    change(game, edits, by)  -> Changed(game, label, also)   or Refused
    read(game, paths)        -> the game, those words read by an adult
    unread(game)             -> [(path, words)] nobody has read yet

An edit is one of
    {"set": path, "to": value}      a field, or a thing of a list, made this
    {"add": path, "item": value, "at": place}    into a list; at its end without "at"
    {"remove": path}
    {"move": path, "to": place}     to that place of its list
with paths as JSON pointers. The same four serve a hand's change, a slider, a
pick's answer and the model's CHANGE.

A change touches what was asked and nothing else. The one thing done besides
is the game's own list of pictures, which nobody asks about: a picture now used
is put in, one no longer used is taken out. If the change would leave a game
that is not one, it is refused with a sentence and, where there is one plain
way, the edits that would make it possible: `settle=True` takes them, unless
they would take back what was asked, and says what else that changed.
"""

# A tick belongs to the words. The game keeps in `read` a short sum of every line
# an adult has read, made of its words and of what they stand beside (a question
# and all its answers are one line), and of nothing about where it stands. The
# word in `written_by` only follows it. A line that was changed, or that has come
# to the place of one that was read, is unread; one that only moves up is not.

import copy
import hashlib
import json
from collections import namedtuple

from . import check, pictures, letters
from .words import FIELDS, at, called, place, up

Changed = namedtuple("Changed", "game label also")
PEOPLE = ("person", "set", "model", "model, read by an adult")
MOST_SETTLED = 20      # a chain of consequences longer than this is another game
LABEL = 60


class Refused(Exception):
    """path, where (in words), why (a sentence), fix (edits that would let it be)."""

    def __init__(self, path, where, why, fix=()):
        super().__init__(why)
        self.path, self.where, self.why, self.fix = path, where, why, list(fix)


def _parent(game, path):
    """(what holds it, its key there), or Refused."""
    steps = path.split("/")
    if len(steps) < 2 or steps[0] or not all(steps[1:]):
        raise Refused(path, path, "There is no such place in a game.")
    holder = at(game, "/".join(steps[:-1])) if len(steps) > 2 else game
    key = steps[-1]
    if isinstance(holder, list):
        if not (key.isdigit() and int(key) < len(holder)):
            raise Refused(path, place(game, path), "There is no number %s in %s."
                          % (int(key) + 1 if key.isdigit() else key, FIELDS.get(steps[-2], steps[-2])))
        key = int(key)
    elif not isinstance(holder, dict):
        raise Refused(path, place(game, path), "This game has no %s." % place(game, path))
    return holder, key


def _by(game, path):
    """Who wrote what is at `path`: the nearest word on it."""
    steps = path.split("/")
    for n in range(len(steps), 1, -1):
        who = game["written_by"].get("/".join(steps[:n]))
        if who:
            return who
    return "set"


def _wrote(game, path, by):
    """`path` and all in it is by `by` from now on."""
    notes = game["written_by"]
    for p in [p for p in notes if p == path or p.startswith(path + "/")]:
        del notes[p]
    if _by(game, path) != by:
        notes[path] = by


def _renumber(game, base, to):
    """The things of the list `base` have moved: to(old place) is the new one,
    or None for the one that is gone."""
    out = {}
    for p, who in game["written_by"].items():
        if p.startswith(base + "/"):
            step, _, rest = p[len(base) + 1:].partition("/")
            new = to(int(step))
            if new is None:
                continue
            p = "%s/%d%s" % (base, new, "/" + rest if rest else "")
        out[p] = who
    game["written_by"] = out


def _say(value):
    if isinstance(value, bool):
        return "yes" if value else "no"
    if isinstance(value, dict) and "library" in value:
        return value["library"].replace("_", " ")
    return "none" if value in (None, "") else str(value).replace("_", " ")


def _short(item):
    """One thing of a list in a word or two."""
    if isinstance(item, dict) and isinstance(item.get("glyph"), str):
        return item["glyph"]
    return called(item) or "it"


def _one(game, edit, by):
    """Do one edit to `game`; what it did, in words."""
    if not isinstance(edit, dict):
        raise Refused("", "the change", "That is not a change this maker knows.")
    kind = next((k for k in ("set", "add", "remove", "move") if k in edit), None)
    if kind is None or set(edit) - {kind, "to", "item", "at"} or not isinstance(edit[kind], str) or \
            (kind in ("set", "move")) != ("to" in edit) or (kind == "add") != ("item" in edit) or \
            ("at" in edit and kind != "add"):
        raise Refused("", "the change", "That is not a change this maker knows.")
    path = edit[kind]
    if path.split("/")[1:2] in (["written_by"], ["read"], ["braino_game"], [""]):
        raise Refused(path, path, "That is the maker's own note, and not part of the game.")
    if kind == "add":
        items, where = at(game, path), edit.get("at")
        if not isinstance(items, list):
            raise Refused(path, place(game, path), "Nothing can be added to %s." % place(game, path))
        where = len(items) if where is None else where
        if not _whole(where) or not 0 <= where <= len(items):
            raise Refused(path, place(game, path), "%s has %d, so nothing goes there." % (up(place(game, path)), len(items)))
        items.insert(where, copy.deepcopy(edit["item"]))
        _renumber(game, path, lambda n: n + (n >= where))
        _wrote(game, "%s/%d" % (path, where), by)
        return "%s in" % (called(items[where]) or _say(items[where]))
    holder, key = _parent(game, path)
    base = path.rsplit("/", 1)[0]
    if kind == "set":
        was = copy.deepcopy(holder[key] if isinstance(holder, list) else holder.get(key))
        if was == edit["to"] and type(was) is type(edit["to"]):
            return None
        name = _short(holder) if len(path.split("/")) > 3 and isinstance(at(game, base.rsplit("/", 1)[0]), list) else ""
        holder[key] = copy.deepcopy(edit["to"])
        _wrote(game, path, by)
        return _label(game, path, name, was, edit["to"])
    if isinstance(holder, dict) and key not in holder:
        raise Refused(path, place(game, path), "This game has no %s." % place(game, path))
    if kind == "remove":
        gone = _short(holder[key]) if isinstance(holder, list) else place(game, path)
        del holder[key]
        for p in [p for p in game["written_by"] if p == path or p.startswith(path + "/")]:
            del game["written_by"][p]
        if isinstance(holder, list):
            _renumber(game, base, lambda n: None if n == key else n - (n > key))
        return "%s out" % gone
    to = edit["to"]
    if not isinstance(holder, list) or not _whole(to) or not 0 <= to < len(holder):
        raise Refused(path, place(game, path), "%s cannot go there." % up(place(game, path)))
    order = list(range(len(holder)))
    order.insert(to, order.pop(key))
    name = _short(holder[key])
    holder[:] = [holder[n] for n in order]
    _renumber(game, base, order.index)
    return "%s moved to place %d" % (name, to + 1) if to != key else None


def _whole(n):
    return isinstance(n, int) and not isinstance(n, bool)


def _label(game, path, name, was, now):
    if isinstance(now, (dict, list)) and not (isinstance(now, dict) and "library" in now) or isinstance(was, (dict, list)):
        return "%s changed" % up(place(game, path))
    said = "%s to %s" % (_say(was), _say(now))
    if name and path.rsplit("/", 1)[1] in ("word", "picture", "name", "ask", "answer", "label", "thing"):
        return "%s: %s" % (name, said)
    where = FIELDS.get(path.rsplit("/", 1)[1], path.rsplit("/", 1)[1])
    where = where[4:] if where.startswith("the ") else where
    return up("%s, %s: %s" % (name, where, said) if name else "%s %s" % (where, said))


def _pictures(game):
    """The game's own list of pictures, brought up to what it uses."""
    drawn, used = game.get("pictures"), set()
    if not isinstance(drawn, dict):
        return
    for path, name in check.strings({k: v for k, v in game.items() if k not in ("pictures", "written_by", "read")}):
        if path.rsplit("/", 1)[1] in ("picture", "a_picture", "b_picture"):
            used.add(name)
    for name in sorted(used - set(drawn)):
        if name in pictures.LIBRARY:
            drawn[name] = {"library": name}
    for name in [n for n, what in drawn.items() if n not in used and isinstance(what, dict) and "library" in what]:
        del drawn[name]                 # one drawn by hand stays: it is somebody's work


def _join(said):
    said = list(dict.fromkeys(s for s in said if s))
    if not said:
        return "Nothing changed"
    out = up(said[0])
    for n, more in enumerate(said[1:], 1):
        if len(out) + len(more) + 2 > LABEL:
            return "%s and %d more" % (out, len(said) - n)
        out += ", " + more
    return out


def _over(fix, asked):
    """Would this take back what was just asked for?"""
    p = fix.get("set") or fix.get("remove") or ""
    return any(p == a or a.startswith(p + "/") for a in asked)


def _tidy(game):
    """Signs a game has not got, as the ones it has, in every line at once."""
    for path, text in list(check.shown(game)):
        neat = letters.tidy(text)
        if neat and neat != text and not letters.strange(neat, "latin"):
            holder, key = _parent(game, path)
            holder[key] = neat


def change(game, edits, by="person", settle=False):
    if by not in PEOPLE:
        raise ValueError("written by %r" % by)
    new = copy.deepcopy(game)
    said = [_one(new, e, by) for e in edits]
    _pictures(new)
    asked = {e["set"] for e in edits if "set" in e}
    if settle and not check.shape.faults(new):
        _tidy(new)
    also, left = [], check.refuses(new)
    while left:
        first = next((f for f in left if f.fix), left[0]) if settle else left[0]
        if not settle or not first.fix or len(also) >= MOST_SETTLED:
            raise Refused(first.path, place(new, first.path), first.why, first.fix)
        if any(_over(e, asked) for e in first.fix):
            raise Refused(first.path, place(new, first.path), first.why)
        also += [_one(new, e, "set") for e in first.fix]
        _pictures(new)
        left = check.refuses(new)
    new["written_by"] = {p: who for p, who in new["written_by"].items() if at(new, p) is not None}
    _follow(new)
    return Changed(new, _join(said), list(dict.fromkeys(a for a in also if a)))


def mend(game):
    """A whole game somebody or something wrote, made one that passes where
    there is a plain way: `also` says each thing done. Refused otherwise."""
    if check.shape.faults(game):
        first = check.refuses(game)[0]
        raise Refused(first.path, place(game, first.path), first.why)
    return change(game, [], "set", settle=True)


def _line(path):
    """The line a path is in: the outermost thing of a list, or the path itself."""
    steps = path.split("/")
    n = next((n for n, s in enumerate(steps) if s.isdigit()), len(steps) - 1)
    return "/".join(steps[:n + 1])


def _sums(game):
    """{path: (words, sum)} of everything a player reads."""
    lines, bins = {}, (game.get("sort") or {}).get("bins", [])
    for path, text in check.shown(game):
        lines.setdefault(_line(path), []).append((path, text))
    out = {}
    for line, words in lines.items():
        base, _, last = line.rpartition("/")
        thing = at(game, line) if last.isdigit() else None
        beside = [[p[len(line):], text] for p, text in words]
        if isinstance(thing, dict) and _whole(thing.get("bin")) and 0 <= thing["bin"] < len(bins):
            beside.append(["in", bins[thing["bin"]]["name"]])        # what it is said to belong in
        whole = [base if last.isdigit() else line, beside]
        for path, text in words:
            made = json.dumps(whole + [path[len(line):]], ensure_ascii=False)
            out[path] = text, hashlib.sha256(made.encode("utf-8")).hexdigest()[:16]
    return out


def _models(game, path):
    return _by(game, path).startswith("model")


def _follow(game):
    """`written_by` says of each line of the model's whether it was read, as
    `read` has it: the page shows that, and nothing here goes by it."""
    done, keys = set(game.get("read", ())), {}
    notes = game["written_by"]
    for path, (_text, made) in _sums(game).items():
        key = path
        while key and key not in notes:
            key = key.rpartition("/")[0]
        if key and notes[key].startswith("model"):
            keys.setdefault(key, []).append((path, made in done))
    for key, words in keys.items():
        whole = all(is_read for _p, is_read in words)
        notes[key] = "model, read by an adult" if whole else "model"
        for path, is_read in words:
            if is_read and not whole and path != key:
                notes[path] = "model, read by an adult"
    return game


def follow(game, was=None):
    """`game` with its notes true to its words. A line that nobody had read in
    `was` and that stands here word for word is still the model's and unread,
    whatever the way it came here says."""
    if was:
        waiting = {made for path, (_t, made) in _sums(was).items() if _models(was, path)} - set(was.get("read", ()))
        here = [p for p, (_t, made) in _sums(game).items() if made in waiting and not _models(game, p)] if waiting else []
        if here:
            game = copy.deepcopy(game)
            for p in here:
                game["written_by"][p] = "model"
    if any(who.startswith("model") for who in game["written_by"].values()):
        game = _follow(copy.deepcopy(game))
    return game


def by_hand(was, game):
    """`game`, with every word that is not what stood there in `was` written by a
    person. For a change that was said, and made in the game itself. Where a
    list has grown or shrunk its places say nothing, and its notes stay."""
    old = {p: t for p, (t, _s) in _sums(was).items() if _as_long(was, game, p)}
    for p, (t, _s) in _sums(game).items():
        if p in old and old[p] != t:
            _wrote(game, p, "person")
    return game


def _as_long(was, game, path):
    steps = path.split("/")
    lists = [(at(was, base), at(game, base)) for base in ("/".join(steps[:n]) for n in range(2, len(steps)) if steps[n].isdigit())]
    return all(isinstance(b, list) and len(a) == len(b) for a, b in lists)


def taken_out(game, base, places):
    """The things at these places of the list `base` have gone from it: the
    notes on the others go with them."""
    _renumber(game, base, lambda n: None if n in places else n - sum(p < n for p in places))


def unread(game):
    """The model's words nobody has read, in the order of the game."""
    done = set(game.get("read", ()))
    return [(p, text) for p, (text, made) in _sums(game).items() if _models(game, p) and made not in done]


def read(game, paths):
    """`game` with the words at `paths`, or in the lines they name, read by an
    adult; only an adult's own press may call this."""
    return seen(game, sums(game, paths))


def sums(game, paths):
    """What `read` keeps of the model's words at these paths."""
    return [made for p, (_t, made) in _sums(game).items() if _models(game, p) and any(p == q or p.startswith(q + "/") for q in paths)]


def seen(game, made):
    """`game` with the lines of these sums read, those of them it has."""
    new = copy.deepcopy(game)
    here = {s for p, (_t, s) in _sums(new).items() if _models(new, p)}
    more = [s for s in dict.fromkeys(made) if s in here and s not in new.get("read", ())]
    if more:
        new["read"] = list(new.get("read", ())) + more
    return _follow(new)
