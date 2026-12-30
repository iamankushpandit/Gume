#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The title and notes of a card release, for every workflow that makes one.

A card release is the RG40XX V's (card-rg40xxv-*) or both Raspberry Pi
Zeros' (card-rpi-*). release.yml publishes a version's, after every image is
built and every emulator test has passed; card-image.yml and pi-image.yml
publish a test build on any other card tag. The words were written out in
each workflow, and two copies of a list of downloads drift: this is the one.

    python tools/card_notes.py rg40xxv card-rg40xxv-v5.16.0 1a2b3c4 \\
        --title-file title.txt --notes-file notes.md

A tag of the form card-<card>-v<version> is a version's card: titled with the
version and linking to v<version>. Anything else is a test build.
"""

import argparse
import re
import sys

REPO_URL = "https://github.com/iamankushpandit/Gume"
SITE = "https://iamankushpandit.github.io/Gume/"

# What Windows does with a downloaded file nobody signed, on both releases.
BLOCKED = ("If Windows blocks it: *More info*, then *Run anyway*; or right-click it, *Properties*, "
           "tick *Unblock*, OK, and double-click it again.")

CARDS = {
    "rg40xxv": {
        "name": "the Anbernic RG40XX V",
        "test": "the Anbernic RG40XX V card",
        "anchor": "#flash-handheld",
        "body": """**Already have Braino on the card? Use the update, not the image.** Writing the image replaces everything on the card, the players, their scores and levels and the Wi-Fi network included. The update replaces only the system on the card's BRAINO partition and keeps all of that.

A new card needs a microSD card of 1 GB or more.

- `braino-rg40xxv-update.zip`: the update, for a card that already has Braino.
- `Update-Braino-Card.cmd`: puts the update on the card from Windows. Double-click it. It shows the cards in the PC with a number beside yours, and downloads the update itself. {blocked} On Linux or macOS, unzip it over the card's BRAINO drive.
- `braino-rg40xxv-update.sha256`: the checksum of the update.
- `braino-rg40xxv.img.gz`: the card image, for a new card.
- `write-card.ps1`: writes it from Windows without Windows touching the card afterwards.
- `braino-rg40xxv.sha256`: the checksums of the image, packed and unpacked.
- `braino-rg40xxv-sources.tar`: the corresponding source of everything on the card, and the licences.

The image was built and not started in an emulator: there is no emulator of this console. Its Braino is the program the Raspberry Pi Zero 2 W's image starts in QEMU.

Step-by-step commands for Windows, Linux and macOS, ready to paste: {site}""",
    },
    "rpi": {
        "name": "the Raspberry Pi Zero",
        "test": "the Raspberry Pi Zero cards",
        "anchor": "#flash-pi",
        "body": """**Already have Braino on the card? Use the update, not the image.** Writing the image replaces everything on the card, the players, their scores and levels, the settings and the Wi-Fi network included. The update replaces only the card's boot and system partitions and keeps all of that.

A new card needs a microSD card of 1 GB or more. The Pi has no buttons, so have one of these to hand for the first start: the television's remote, if the television passes its keys on over HDMI-CEC, or a USB keyboard or gamepad through a micro-USB OTG adapter in the port marked USB. A phone is a remote too, once it has scanned the code on the television and typed the four digits beside it. With no Wi-Fi saved, the console makes a network of its own for phones, so a phone can do the first start as well; that has not been tried on a board yet.

- `braino-rpizerow-update.zip`, `braino-rpizero2w-update.zip`: the update for each board, for a card that already has Braino.
- `braino-rpizerow-update.sha256`, `braino-rpizero2w-update.sha256`: the checksum of each update. The updater does not write an update without it, and downloads both.
- `Update-Braino-Card.cmd`: puts the update on the card from Windows. Double-click it. It asks for administrator rights, shows the cards in the PC with a number beside yours, and downloads the update for its board. It writes only to a card that has Braino. {blocked} On Linux, write the zip's `boot.vfat` and `rootfs.ext4` to the card's first and second partitions.
- `braino-rpizerow.img.gz`: the 32-bit card image for the Raspberry Pi Zero W and Zero WH, for a new card.
- `braino-rpizero2w.img.gz`: the 64-bit card image for the Raspberry Pi Zero 2 W, for a new card.
- `braino-rpizerow.sha256`, `braino-rpizero2w.sha256`: the checksums of each image.
- `braino-rpizerow-sources.tar.gz`, `braino-rpizero2w-sources.tar.gz`: the corresponding source of everything on each card, and the licences.

Both images were started in QEMU before this was published, and Braino answered on each one's serial console. Each update is the first two partitions of the image that answered, byte for byte.

Step-by-step commands for Windows, Linux and macOS: {site}""",
    },
}


def notes(card, tag, commit):
    """(title, markdown, is_version) for one card release."""
    info = CARDS[card]
    site = SITE + info["anchor"]
    match = re.fullmatch(r"card-%s-v(\d[0-9A-Za-z.-]*)" % card, tag)
    if match:
        version = match.group(1)
        title = "Braino %s for %s" % (version, info["name"])
        intro = ("Braino %s for %s, built by CI from `%s`: the same release as "
                 "[v%s](%s/releases/tag/v%s), on a card."
                 % (version, info["name"], commit, version, REPO_URL, version))
    else:
        title = "Braino for %s (test build, %s)" % (info["name"], tag)
        intro = ("A test build of %s, built by CI from `%s`. For the released "
                 "card, see the newest card-%s-v release."
                 % (info["test"], commit, card))
    return title, intro + "\n\n" + info["body"].format(site=site, blocked=BLOCKED) + "\n", bool(match)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("card", choices=sorted(CARDS))
    parser.add_argument("tag")
    parser.add_argument("commit")
    parser.add_argument("--title-file", required=True)
    parser.add_argument("--notes-file", required=True)
    args = parser.parse_args()
    if not args.tag.startswith("card-%s-" % args.card):
        print("card_notes: %s is not a card-%s-* tag" % (args.tag, args.card))
        return 1
    title, text, _ = notes(args.card, args.tag, args.commit)
    with open(args.title_file, "w", encoding="utf-8") as handle:
        handle.write(title + "\n")
    with open(args.notes_file, "w", encoding="utf-8") as handle:
        handle.write(text)
    print(title)
    return 0


if __name__ == "__main__":
    sys.exit(main())
