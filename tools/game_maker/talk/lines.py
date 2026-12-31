# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The maker's own sentences: lines.json, and how a slot in one is filled."""

import json
import re
from pathlib import Path

_ALL = json.loads((Path(__file__).resolve().parent / "lines.json").read_text(encoding="utf-8"))
CARE = json.loads((Path(__file__).resolve().parent / "care.json").read_text(encoding="utf-8"))
FIXED = {**_ALL["fixed"], "care": CARE["text"][0], "care_now": CARE["text"][1]}
OPEN = _ALL["open"]
LINES = {**FIXED, **OPEN}
SLOT = re.compile(r"\{(\w+)\}")


def slots_of(key):
    return SLOT.findall(LINES[key])


def fill(key, **slots):
    """The line with its slots filled. A missing one is a mistake of ours, and
    is raised rather than spoken."""
    text = SLOT.sub(lambda m: str(slots[m.group(1)]), LINES[key])
    text = re.sub(r"\b([Aa]) (?=[aeiou])", r"\1n ", text)
    return text[:1].upper() + text[1:]
