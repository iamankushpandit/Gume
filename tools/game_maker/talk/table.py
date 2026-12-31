# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The game on the table: what it is now, every version it has been, and the
one door a change goes through. Nothing gets past it that the description's
own rules refuse, and nothing it holds is ever deleted.
"""

import copy
from dataclasses import dataclass

from describe import check, edit


@dataclass
class Version:
    n: int
    label: str
    game: dict


class Refused(Exception):
    def __init__(self, field, why, fix=()):
        super().__init__(why)
        self.field, self.why, self.fix = field, why, list(fix)


def change(game, edits, by="person", settle=False):
    """edit.change(), refusing in this part's own way."""
    try:
        return edit.change(game, edits, by, settle)
    except edit.Refused as no:
        raise Refused(no.path, no.why, no.fix) from None


def checked(game):
    """The game, with what one plain edit settles settled. Refused if there is
    more wrong than that."""
    return change(game, [], "set", settle=True).game if check.refuses(game) else game


class Table:
    def __init__(self, keep=None):
        self.keep = keep or (lambda n, label, game: [])
        self.versions, self._back, self._on = [], [], []
        self.now = None         # the Version on the screen

    @property
    def game(self):
        return self.now.game if self.now else None

    def begin(self, game, label="first look"):
        self._back, self._on = [], []
        self.now = None
        return self.put(game, label)

    def recall(self, versions, place):
        """A game that was kept: [(label, game)] of all it has been, and which
        of them it was left at."""
        self.versions = [Version(n, label, game) for n, (label, game) in enumerate(versions, 1)]
        self.now, self._back, self._on = self.versions[place], self.versions[:place], self.versions[place + 1:][::-1]

    def put(self, game, label):
        """A new version, or Refused with everything as it was."""
        game = edit.follow(checked(game), self.game)
        if self.now:
            if game == self.game:
                return self.now
            self._back.append(self.now)
        self._on = []
        self.now = Version(len(self.versions) + 1, label, game)
        self.versions.append(self.now)
        return self.now

    def quietly(self, game):
        """The same version with more in it: a line joined, a word was read."""
        self.now.game = edit.follow(checked(game))

    def everywhere(self, change):
        """The same small thing in every version it fits: a name, a line that
        was written behind the talk. No undo takes it away again."""
        for v in self.versions:
            try:
                game = change(copy.deepcopy(v.game))
                v.game = edit.follow(checked(game)) if game else v.game
            except Refused:
                pass

    def undo(self):
        if not self._back:
            return None
        self._on.append(self.now)
        self.now = self._back.pop()
        return self.now

    def redo(self):
        if not self._on:
            return None
        self._back.append(self.now)
        self.now = self._on.pop()
        return self.now

    def open(self, n):
        """An older one, brought back as it was; the way there can be undone."""
        found = next((v for v in self.versions if v.n == n), None)
        if found and found is not self.now:
            self._back.append(self.now)
            self._on = []
            self.now = found
        return found


def differences(was, now, at=""):
    """(path, value) of what changed, for the page to light up."""
    if type(was) is not type(now) or not isinstance(now, (dict, list)):
        return [] if was == now else [(at, now)]
    if isinstance(now, list):
        if len(was) != len(now):
            return [(at, now)]
        return [d for i, (a, b) in enumerate(zip(was, now)) for d in differences(a, b, "%s/%d" % (at, i))]
    out = [("%s/%s" % (at, k), None) for k in was if k not in now]
    for k, v in now.items():
        out += differences(was[k], v, "%s/%s" % (at, k)) if k in was else [("%s/%s" % (at, k), v)]
    return out
