# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Is it the talking page that opened, and does it wait for an adult?

    python tools/game_maker/installer/ask_page.py http://127.0.0.1:8765/

What every way to install and start the maker is tried with (Windows', FydeOS'
and npm's): waits for the page, asks it for things with no adult there and is
refused each, says that an adult is there and stays, and is answered. Exits
with 1 and one line saying what was wrong.
"""

import json
import sys
import time
import urllib.error
import urllib.request

TITLE = b"<title>Braino! Game Maker</title>"
CLOSED = ("api/cards", "api/talk/events", "api/state")
CLOSED_POSTS = ("api/talk/start", "api/talk/text", "api/talk/read", "api/voice/install")


def ask(url, path, body=None):
    """(status, answer)"""
    data = None if body is None else json.dumps(body).encode()
    head = {"Content-Type": "application/json"} if data else {}
    try:
        with urllib.request.urlopen(urllib.request.Request(url + path, data=data, headers=head), timeout=15) as r:
            return r.status, r.read()
    except urllib.error.HTTPError as e:
        return e.code, e.read()


def tried(url, wait=60, alive=lambda: True):
    """What is wrong with the page at url, in a line, or None."""
    until = time.monotonic() + wait
    while True:
        try:
            status, page = ask(url, "")
            break
        except OSError as e:
            if time.monotonic() > until or not alive():
                return "the page did not answer (%s)" % e
            time.sleep(0.5)
    if status != 200 or TITLE not in page:
        return "it is not the talking page that opened (%s: %r)" % (status, page[:80])
    if json.loads(ask(url, "api/adult")[1])["here"]:
        return "it does not ask for an adult first"
    for path in CLOSED:
        if ask(url, path)[0] != 403:
            return "/%s is answered with no adult there" % path
    for path in CLOSED_POSTS:
        if ask(url, path, {"text": "a frog"})[0] != 403:
            return "/%s is done with no adult there" % path
    if ask(url, "api/adult", {"adult": True, "staying": False})[0] == 200 and ask(url, "api/cards")[0] != 403:
        return "one of the adult's two ticks is enough"
    ask(url, "api/adult", {"adult": True, "staying": True})
    if ask(url, "api/cards")[0] != 200:
        return "it does not open once the adult has said yes"
    if not json.loads(ask(url, "console")[1])["here"]:
        print("(without Braino in the page)", flush=True)
    ask(url, "api/adult", {"adult": False})
    if ask(url, "api/cards")[0] != 403:
        return "it stays open when the adult leaves"
    return None


if __name__ == "__main__":
    wrong = tried(sys.argv[1])
    print("::error::" + wrong if wrong else "The talking page opened, and waited for an adult.", flush=True)
    sys.exit(1 if wrong else 0)
