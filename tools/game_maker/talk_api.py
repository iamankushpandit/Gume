# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What stands between the page's server and a talk: the calls a talk answers.

Each call returns at once. What comes of it is said through `emit(event,
**data)`, which the server sets, and reaches every page that is open. The
events are the build plan's section 7, with its additions.
"""


class Refused(Exception):
    """An edit that was not made: the field, and why, in words for the person."""

    def __init__(self, field, why):
        super().__init__(why)
        self.field, self.why = field, why


class Talk:
    def __init__(self):
        self.emit = lambda name, /, **data: None

    def now(self):
        """Everything a page needs that was just opened."""
        raise NotImplementedError

    def start(self, game=None):
        """A new talk, or one about a game that is kept here."""
        raise NotImplementedError

    def hear(self, pcm):
        """A piece of speech: 16 kHz, one channel, 16 bits. Never written down."""
        raise NotImplementedError

    def text(self, text):
        raise NotImplementedError

    def pick(self, question, pick):
        raise NotImplementedError

    def edit(self, edits):
        """Returns the new version's number, or raises Refused."""
        raise NotImplementedError

    def read(self, paths):
        """An adult has read these words of the model's. Says `unread` after."""
        raise NotImplementedError

    def undo(self):
        raise NotImplementedError

    def redo(self):
        raise NotImplementedError

    def make(self):
        raise NotImplementedError

    def press(self, what):
        """go on, show me, stop, card, back, or version <n>."""
        raise NotImplementedError

    def wav(self, n):
        """The sound of line `n`, or None: then the page shows the words only."""
        return None

    def game_file(self, game, version, name):
        """A file of a version, or of a pick that was made ready, or None."""
        return None

    def cards(self):
        """[{"at": where, "name": what to call it}] of the cards in this computer."""
        return []

    def write_card(self, at):
        """Writes the game to that card and returns its folder, or raises Refused:
        while a word the model wrote has not been read by an adult, always."""
        raise Refused("card", "No card can be written here.")
