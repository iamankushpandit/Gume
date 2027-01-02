#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Which GitHub releases one version of Braino is, and whether all are out.

A version is published as more than one release: v<version> with the ESP32
images, card-rg40xxv-v<version> with the Anbernic RG40XX V's card, and from
5.16.0 card-rpi-v<version> with both Raspberry Pi Zero cards. release.yml's
`publish` job makes all of them in one run, after every image is built and
every emulator test has passed, and nothing else may make a versioned one.

This file is the one list of them, and PUBLISH_GAME_MAKER below is the one
switch for what v<version> carries beside the firmware and the card games. Its
readers:

  - check_about.py fails when a published release is missing a card;
  - pages.yml deploys the site only when every release of the version on
    main is out, because the Install tab and firmware/latest.txt name that
    version, and a link or an update notice for a release still being built
    is a dead end on somebody else's screen;
  - release.yml reads the names and the switch, and check_release_gate.py
    holds it to both;
  - gen_site.py reads the switch, and check_docs.py builds the site with it
    off and with it on.

    python tools/release_ready.py                  # the version in AppVersion.h
    python tools/release_ready.py 5.16.0           # another version
    python tools/release_ready.py --github-output  # ready=true|false, exit 0
    python tools/release_ready.py --game-maker     # true|false: the switch

It asks the GitHub API with GH_TOKEN or GITHUB_TOKEN, or a logged-in `gh`,
through check_about.api(). A draft release is not out. --game-maker asks
nobody.
"""

import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# The first version released with the Raspberry Pi cards. Older releases have
# none, and must not be reported as missing one.
PI_CARDS_FROM = (5, 16, 0)

# Does a release publish the game maker? Its two installers, for Windows and
# for FydeOS, each with its .sha256, their two lines in SHA256SUMS.txt and
# their part of the release's notes. The owner held it back from 5.16.0 on
# 2026-12-23: it waits until after that release.
#
# THE ONE SWITCH. False: release.yml's `gamemaker` job builds nothing and
# passes in seconds, `publish` attaches nothing of the game maker and says
# nothing of it, and the website has no page about it, no link to one, no
# download and no word of it (gen_site.py). True: both installers are built,
# tried and attached again, and its page, its links and its pictures are back
# on the site. Nothing was taken out to hold it back, and a pull request that
# reaches the game maker builds and tries both installers either way (ci.yml).
#
# The documents say which it is, in the words check_release_gate.py looks for
# (MAKER_WORDS there); change them in the commit that changes this.
PUBLISH_GAME_MAKER = False

# Whether a release's card games must be signed by Braino (src/wasm/CardSign.h).
#
# THE ONE SWITCH. False: a game is packed unsigned, as all are today, because
# no key has been made. True: tools/pack_card_games.py, which release.yml
# runs, packs nothing that has no signature that holds. The signing is done
# by hand on the maintainer's computer (tools/card_sign.py), never in a
# workflow: what is packed is the signed listing kept beside the game's
# source, wasm/<id>/game.signed.txt, and it has to name the very file built.
# check_release_gate.py refuses True while src/wasm/CardKeys.h has no key.
REQUIRE_SIGNED_CARD_GAMES = False


def app_version():
    """BRAINO_VERSION, as include/AppVersion.h states it."""
    with open(os.path.join(ROOT, "include", "AppVersion.h"), encoding="utf-8") as handle:
        return re.search(r'BRAINO_VERSION\s+"([^"]+)"', handle.read()).group(1)


def version_tuple(version):
    """(major, minor, patch) of a version, ignoring any -suffix."""
    numbers = re.match(r"(\d+)\.(\d+)\.(\d+)", version)
    if not numbers:
        raise ValueError("not a version: %r" % version)
    return tuple(int(n) for n in numbers.groups())


def card_tags(version):
    """The card releases a version must have, beside v<version>."""
    tags = ["card-rg40xxv-v" + version]
    if version_tuple(version) >= PI_CARDS_FROM:
        tags.append("card-rpi-v" + version)
    return tags


def release_tags(version):
    """Every release a version is published as, in the order made."""
    return ["v" + version] + card_tags(version)


def missing(version, api):
    """The releases of `version` not yet published, or None if the API cannot
    be asked."""
    out = []
    for tag in release_tags(version):
        found = api("repos/iamankushpandit/Gume/releases/tags/" + tag)
        if found is None:
            return None
        if not found or found.get("draft"):
            out.append(tag)
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("version", nargs="?", help="default: AppVersion.h's")
    parser.add_argument("--github-output", action="store_true",
                        help="write ready=true|false to $GITHUB_OUTPUT and exit 0")
    parser.add_argument("--game-maker", action="store_true",
                        help="print true or false, does a release publish the "
                             "game maker, and exit 0")
    args = parser.parse_args()
    if args.game_maker:
        print("true" if PUBLISH_GAME_MAKER else "false")
        return 0
    version = args.version or app_version()

    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import check_about  # noqa: E402 -- it imports this module at its top

    gone = missing(version, check_about.api)
    if gone is None:
        print("release_ready: no GitHub token or gh login to ask with")
        return 2
    ready = not gone
    if ready:
        print("release_ready: %s is out: %s" % (version, ", ".join(release_tags(version))))
    else:
        print("release_ready: %s is not out yet; missing %s"
              % (version, ", ".join(gone)))
    if args.github_output:
        with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as handle:
            handle.write("ready=%s\nversion=%s\n" % ("true" if ready else "false", version))
        return 0
    return 0 if ready else 1


if __name__ == "__main__":
    sys.exit(main())
