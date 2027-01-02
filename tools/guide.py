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
chapter in docs/guide/, moved word for word under the same headings. A chapter
longer than about a hundred lines is cut into pages -- 04-02-settings.md is
page 2 of chapter 4 -- and 04-screens.md is then the list of them. What the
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
# Lines in one file, its header and licence included. Cut a longer one.
LONGEST = 140
_PAGE = re.compile(r"^<!-- page(, the listing goes on)? -->\n\n(.*?)\n\n"
                   r"<!-- /page(, the listing goes on)? -->$", re.M | re.S)


def chapters():
    """Every chapter and page, as a path from the root, in order: a chapter's
    own file, then its pages."""
    return ["%s/%s" % (FOLDER, name)
            for name in sorted(os.listdir(os.path.join(ROOT, FOLDER)),
                               key=lambda n: (n[:2], n[3:5].isdigit(), n))
            if re.match(r"\d\d-.*\.md$", name)]


def _read(path):
    with open(os.path.join(ROOT, path), encoding="utf-8") as handle:
        return handle.read()


def text():
    """README.md, then each chapter whole: its pages are put back together
    without the header, the links and the licence each page carries, and a
    listing cut across pages is one listing again."""
    out = _read("README.md")
    for path in chapters():
        content = _read(path)
        page = _PAGE.search(content)
        if not page:
            out += "\n\n" + content
        elif page.group(1):
            out = out[:-len("```")] + page.group(2)[len("```\n"):]
        else:
            out += "\n\n" + page.group(2)
    return out


def slug(heading):
    """The anchor GitHub gives a heading."""
    heading = re.sub(r"[`*]", "", heading).strip().lower()
    return re.sub(r"[^\w\- ]", "", heading).replace(" ", "-")


def _prose(content):
    return re.sub(r"^```.*?^```", "", content, flags=re.M | re.S)


def problems():
    """Every chapter is in the README's list and every page in its chapter's,
    none is too long, and every relative link and anchor leads somewhere."""
    found = []
    readme = _read("README.md")
    for path in chapters():
        name = os.path.basename(path)
        if name[3:5].isdigit():
            lists = [c for c in chapters() if os.path.basename(c)[:3] == name[:3]
                     and not os.path.basename(c)[3:5].isdigit()]
            if not lists or "](%s)" % name not in _read(lists[0]):
                found.append("no chapter lists the page %s" % path)
        elif "](%s)" % path not in readme:
            found.append("README.md's guide does not list %s" % path)
        if _read(path).count("\n") > LONGEST:
            found.append("%s is over %d lines: cut it into pages" % (path, LONGEST))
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
