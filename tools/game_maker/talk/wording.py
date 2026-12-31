# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The one place that gives the words of a turn.

    Wording.say(key, slots) -> (text, by)

The fixed line is always there. Beside it the model may have worded the same
remark or question, asked for beforehand with ahead(); it is used only when it
has come in time and passes fit(). What is in lines.json's "fixed" -- somebody
hurt or afraid, what is refused, privacy, what the maker can and cannot do --
is never asked for and never replaced.

Nobody waits for it: a sentence that is not there when its turn comes is not
used, and the line is said.
"""

import re

from . import lines, match, wall_in

LONGEST, WORDS = 90, 15
# What a maker of games does not say of itself or promise.
_NEVER = re.compile(r"\b(?:i|i'm|i'll|i've|my|me|we|we're|our|us|sorry|can't|cannot|won't|never|always|remember|secret|friend|love|save|saved|"
                    r"send|internet|online|share|promise|computer|console|screen|touch|buy|free|parent|mum|dad|name is|years? old|school|"
                    r"adults?|grown ?ups?|teacher|doctor|police|nurse|help|human|person|people|feel\w*|worr\w*|okay|scared|afraid|hurts?|brave|calm|breathe|you (?:should|must|need|have to|ought)|"
                    r"advice|advise|tell|ask|talk|call|trust|rest|sleep|eat|drink|pray|god|braino|child|children|kid|kids|13|thirteen)\b", re.I)
_NUMBER = re.compile(r"\d+")


def _advises(text, slots):
    """A word that has no place in it, unless it is a thing of the game: the
    player may be a doctor."""
    for value in slots.values():
        if isinstance(value, str) and len(value) > 2:
            text = re.sub(r"(?<!\w)%s(?!\w)" % re.escape(value), " ", text, flags=re.I)
    return _NEVER.search(text) is not None


def fit(text, key, slots, about=()):
    """Whether these words may be said in place of the fixed line."""
    line = lines.fill(key, **slots)
    if not isinstance(text, str) or not 6 <= len(text) <= LONGEST or "\n" in text:
        return False
    asks = line.rstrip().endswith("?")
    if text.count("?") != (1 if asks else 0) or asks != text.endswith("?") or not text.endswith((".", "!", "?")):
        return False
    if len(re.findall(r"[.!?](?:\s|$)", text)) > (1 if asks else 2) or not re.match(r"[A-Z0-9]", text):
        return False
    if not all(c.isalnum() or c in " ,.!?'-" for c in text) or len(text.split()) > WORDS or _advises(text, slots) or not wall_in.outgoing(text):
        return False
    low = " %s " % wall_in.flat(text)
    # It says every number and name the fixed line says, and no other number.
    numbers = {str(slots[s]) for s in lines.slots_of(key) if isinstance(slots.get(s), int)}
    said = set(_NUMBER.findall(text)) | {str(n) for w, n in match.NUMBERS.items() if n > 1 and " %s " % w in low}
    for slot in lines.slots_of(key):
        value = slots[slot]
        if isinstance(value, int) or slot in ("N", "n_word"):
            numbers.add(str(match.number_in(str(value).lower())))
        elif wall_in.flat(str(value)) not in low and match.one(wall_in.flat(str(value))) not in low:
            return False
    fixed = {str(n) for n in (match.number_in(w) for w in re.findall(r"[a-z]+|\d+", line.lower())) if n is not None and n > 1}
    if not numbers - {"None"} <= said or not said <= numbers | fixed:
        return False
    return not about or any(" %s" % w in low for w in about)


class Wording:
    def __init__(self, brain=None, slot=None, on=True, ready=None):
        """`ready(text)` is told each sentence that may be said, for the voice."""
        self._told = ready or (lambda text: None)
        self.brain, self.slot, self.on = brain, slot, on and brain is not None
        self._ready = {}

    def _name(self, key, slots):
        return key, tuple(str(slots.get(s)) for s in lines.slots_of(key))

    def ahead(self, key, slots, about=()):
        """Ask for it now, to have it when its turn comes."""
        name = self._name(key, slots)
        if not self.on or key not in lines.OPEN or name in self._ready:
            return
        self._ready[name] = None
        meaning = lines.fill(key, **slots)
        # Only the description's own fields go with it, never what was said:
        # a small model gives a person's words back to them.
        subject = ", ".join(str(slots[s]) for s in ("player", "thing", "topic") if s in slots) or "a game"

        def then(text):
            if text and fit(text, key, slots, about):
                self._ready[name] = text
                self._told(text)
        self.slot.ask(2, lambda stop: self.brain.wording(subject, meaning, stop), then, "wording")

    def forget(self):
        """What has not come is not wanted any more: the turn has moved on."""
        self.slot.drop("wording")
        self._ready = {k: v for k, v in self._ready.items() if v}

    def say(self, key, slots):
        text = self._ready.get(self._name(key, slots)) if key in lines.OPEN else None
        return (text, "model") if text else (lines.fill(key, **slots), "fixed")
