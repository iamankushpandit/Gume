#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The README and the guide's chapters, read as the one text they were.

README.md was 3,400 lines. It is a short page now, and everything else is a
chapter in docs/guide/, moved word for word under the same headings. What the
checks and the site's generator hold the README to -- the game tables, the
build figures, the source listing, the credits -- may sit in any of them, so
they ask for text() here and never open README.md for it.

    python tools/guide.py            list the chapters and check their links
"""

import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FOLDER = "docs/guide"


def chapters():
    """Every chapter's path from the root, in order: 01-install.md first."""
    return ["%s/%s" % (FOLDER, name)
            for name in sorted(os.listdir(os.path.join(ROOT, FOLDER)))
            if re.match(r"\d\d-.*\.md$", name)]


def _read(path):
    with open(os.path.join(ROOT, path), encoding="utf-8") as handle:
        return handle.read()


def text():
    """README.md, then each chapter. A chapter's own "# " title is its only
    addition; the sections keep the headings they had in the README."""
    return "\n\n".join(_read(path) for path in ["README.md"] + chapters())


def slug(heading):
    """The anchor GitHub gives a heading."""
    heading = re.sub(r"[`*]", "", heading).strip().lower()
    return re.sub(r"[^\w\- ]", "", heading).replace(" ", "-")


def _prose(content):
    return re.sub(r"^```.*?^```", "", content, flags=re.M | re.S)


def problems():
    """Every chapter is in the README's list, and every relative link and
    anchor in the README and the chapters leads somewhere."""
    found = []
    readme = _read("README.md")
    for path in chapters():
        if "](%s)" % path not in readme:
            found.append("README.md's guide does not list %s" % path)
    for path in ["README.md"] + chapters():
        for url in re.findall(r'\]\(([^)\s]+)\)|(?:src|href)="([^"]+)"',
                              _prose(_read(path))):
            url = url[0] or url[1]
            if re.match(r"(https?|mailto):", url):
                continue
            target, _, anchor = url.partition("#")
            full = (os.path.normpath(os.path.join(os.path.dirname(path), target))
                    .replace(os.sep, "/") if target else path)
            if not os.path.exists(os.path.join(ROOT, full)):
                found.append("%s links %s, which does not exist" % (path, url))
            elif anchor and full.endswith(".md"):
                anchors = {slug(h) for h in
                           re.findall(r"^#{1,6} (.+)$", _prose(_read(full)), re.M)}
                if anchor not in anchors:
                    found.append("%s links %s, and there is no such heading"
                                 % (path, url))
    return found


if __name__ == "__main__":
    for chapter in chapters():
        print(chapter)
    bad = problems()
    for line in bad:
        print("guide: " + line)
    sys.exit(1 if bad else 0)
