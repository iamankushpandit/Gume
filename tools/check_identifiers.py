#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Refuse to let a hardware or personal identifier into this repository.

WHY THIS FILE EXISTS. `tools/board_registry.json` mapped six boards' MAC
addresses to the exact firmware each was running, and it was tracked for three
commits and shipped inside two release tarballs before anybody noticed. That
is not a stale-docs problem, it is not recoverable, and no later commit undoes
it: a MAC is burned into eFuse, so it cannot be changed, and once published it
is public for the life of the hardware. Anyone with the file knew which
specific boards existed, where to look for them on a network, and what was
running on them.

Vigilance did not catch it. A check does.

WHAT COUNTS AS AN IDENTIFIER HERE. Anything that points at one physical device,
one network, or one person, rather than at a model or a design:

  - MAC addresses, in any separator style
  - Wi-Fi SSIDs and passwords, and any other credential
  - serial numbers, eFuse ids, chip ids read off a specific unit
  - public IP addresses, and hostnames of somebody's own machine
  - a home folder on somebody's computer, which has their name in it
  - a player's name, profile name or score

Placeholders are fine and are what documentation should use. The allowlist
below is deliberately short: an entry is a promise that the string names
nothing real.

EVERY FILE THAT IS NOT BINARY IS READ. This used to be a list of suffixes, and
.log was not on it, so ten logs of real boards went into the repository
without this check opening one.

A CONSOLE'S LOG HAS A RULE OF ITS OWN, because the firmware writes one
console's id and another's on-air tag into it. mask_log() takes those out and
tools/wasm_bench.py runs it over every log it writes; here, a tracked .log
that mask_log() would still change is refused, so the tool and the check
cannot disagree. For a log made any other way:

    python tools/check_identifiers.py --mask docs/wasm-spike/<name>.log

WHAT THIS CANNOT CATCH, so do not treat a clean run as permission. An SSID is
just a word; a hostname looks like a domain; a young player's name looks like any
other name. This checker finds the shapes a machine can recognise, and the
rule in CLAUDE.md covers the rest.
"""

import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# Placeholder MACs, and the documentation prefixes reserved for examples.
ALLOWED_MACS = {
    "aa:bb:cc:00:00:01", "aa:bb:cc:00:00:02", "aa:bb:cc:dd:ee:ff",
    "00:00:00:00:00:00", "ff:ff:ff:ff:ff:ff", "de:ad:be:ef:00:00",
    "01:23:45:67:89:ab", "12:34:56:78:9a:bc",
    # Android's WifiInfo.DEFAULT_MAC_ADDRESS: what every app is told in place
    # of a BSSID it may not see. The same on every device, so it names
    # nothing; host/android/src/HostWifiOsAndroid.cpp tests for it.
    "02:00:00:00:00:00",
}

# Files that necessarily contain the PATTERN in order to describe or test it.
PATTERN_OWNERS = {
    "tools/check_identifiers.py",
}

MAC_RE = re.compile(r"\b(?:[0-9a-fA-F]{2}[:-]){5}[0-9a-fA-F]{2}\b")

# A public IPv4. Private ranges, loopback and 0.0.0.0 are not identifying:
# every home network uses them and they point at nothing from outside.
IPV4_RE = re.compile(r"\b(?:\d{1,3}\.){3}\d{1,3}\b")
PRIVATE_IPV4 = re.compile(
    r"^(?:10\.|127\.|169\.254\.|192\.168\.|0\.|255\.|22[4-9]\.|23\d\.|"
    r"172\.(?:1[6-9]|2\d|3[01])\.|192\.0\.2\.|198\.51\.100\.|203\.0\.113\.)")

# A home folder, on Linux, macOS or Windows, with whose it is as its group.
HOME_RE = re.compile(r"(?i)(?:/home/|/Users/|\b[a-z]:[\\/]+Users[\\/]+)([\w.-]+)")
ALLOWED_HOMES = {
    # The made-up user of a throwaway container (installer/fydeos/).
    "maker",
}

# What a log says of one console, each shape with what is written in its place:
#   - the device id, <model>-<eight hex digits>: `identify`, `[boot]`. The
#     model's half is the profile's idTag, which is not one length;
#   - an on-air tag, two bytes of that console's Bluetooth address, after the
#     words the firmware ([ble], [nearby]) and wasm/duel/duel.c put before
#     one. Any four hex digits after those words are taken for a tag: a number
#     lost from a log is nothing beside a tag published;
#   - a home folder, in where= on the PC build.
LOG_MASKS = (
    (re.compile(r"\b([A-Z0-9]+)-[0-9A-F]{8}\b"), r"\1-xxxxxxxx"),
    (re.compile(r"(\bBraino-|\b(?:accepted|invited|invite to|join|finding|"
                r"poking) )[0-9A-F]{4}\b"), r"\1xxxx"),
    (HOME_RE, "~"),
)

# Each shape once, as the console writes it, tried on every run: a mask that
# had stopped matching would pass every log. The ids are made up.
LOG_SAMPLES = (
    ('# ok v="1" device="R40T-0A1B2C3D" board="E32R40T"',
     '# ok v="1" device="R40T-xxxxxxxx" board="E32R40T"'),
    ("[boot] device=ATK-01234567 reset=POWERON", "[boot] device=ATK-xxxxxxxx reset=POWERON"),
    ("[boot] issued a new device id: CYDINV-00000000",
     "[boot] issued a new device id: CYDINV-xxxxxxxx"),
    ("[ble] advertising started as Braino-0A1B (31 byte payload)",
     "[ble] advertising started as Braino-xxxx (31 byte payload)"),
    ("[ble] game invite to 0A1B, session 43", "[ble] game invite to xxxx, session 43"),
    ("[ble] finding 1234 (nonce 7)", "[ble] finding xxxx (nonce 7)"),
    ("[ble] poking 0A1B (nonce 8)", "[ble] poking xxxx (nonce 8)"),
    ("[nearby] join 0A1B in chess", "[nearby] join xxxx in chess"),
    ("[wasm] app: invited 0A1B session 43", "[wasm] app: invited xxxx session 43"),
    ("R28 [wasm] app: accepted 0A1B session 41, they start",
     "R28 [wasm] app: accepted xxxx session 41, they start"),
    ('ok apps="1" where="/home/somebody/run/apps"', 'ok apps="1" where="~/run/apps"'),
    ("C:\\Users\\somebody\\run", "~\\run"),
    ("[heap] 'duel' free=43880 largest=31732", "[heap] 'duel' free=43880 largest=31732"),
)


def mask_log(text):
    """A console's log with what names one console or one person taken out."""
    for shape, instead in LOG_MASKS:
        text = shape.sub(instead, text)
    return text


def is_binary(path):
    """git's own test: a NUL among the first 8,000 bytes."""
    with open(path, "rb") as handle:
        return b"\0" in handle.read(8000)


def tracked_files():
    # git's list; the folder's only in the game maker's installed copy,
    # which has no git (tools/repo_files.py).
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import repo_files
    return repo_files.tracked(ROOT)


def looks_like_version(text, start, end):
    """`1.2.3.4` in prose is a version, not an address."""
    before = text[max(0, start - 1):start]
    after = text[end:end + 1]
    return before.isdigit() or after.isdigit()


def mask_files(paths):
    """Mask each log where it is, and say how many lines that changed."""
    for path in paths:
        with open(path, encoding="utf-8", newline="") as handle:
            before = handle.read()
        after = mask_log(before)
        with open(path, "w", encoding="utf-8", newline="") as handle:
            handle.write(after)
        print("%s: %d line(s) masked" % (path, sum(
            a != b for a, b in zip(before.split("\n"), after.split("\n")))))


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--mask", nargs="+", metavar="LOG",
                        help="take the ids, the tags and the home folder out "
                             "of these logs instead of checking")
    args = parser.parse_args()
    if args.mask:
        mask_files(args.mask)
        return 0

    problems = ["mask_log() no longer masks a line of the shape %r" % masked
                for line, masked in LOG_SAMPLES if mask_log(line) != masked]
    for rel in tracked_files():
        if rel in PATTERN_OWNERS:
            continue
        path = os.path.join(ROOT, rel)
        try:
            if is_binary(path):
                continue
            with open(path, "r", encoding="utf-8", errors="replace") as handle:
                text = handle.read()
        except OSError:
            continue

        is_log = rel.lower().endswith(".log")
        for line_no, line in enumerate(text.splitlines(), 1):
            # What it found is not repeated: a check's output is public too.
            if is_log and mask_log(line) != line:
                problems.append(
                    "%s:%d: a log line that names one console or somebody's "
                    "home folder.\n"
                    "    Run: python tools/check_identifiers.py --mask %s"
                    % (rel, line_no, rel))
            elif any(home not in ALLOWED_HOMES
                     for home in HOME_RE.findall(line)):
                problems.append(
                    "%s:%d: a home folder on somebody's computer, which has "
                    "their name in it.\n"
                    "    Write the path from the repository, or ~."
                    % (rel, line_no))

            for match in MAC_RE.finditer(line):
                mac = match.group(0).lower().replace("-", ":")
                if mac in ALLOWED_MACS:
                    continue
                problems.append(
                    "%s:%d: looks like a MAC address (%s).\n"
                    "    A MAC is burned into eFuse and cannot be changed, so "
                    "publishing one is permanent.\n"
                    "    Keep it on the machine that owns the hardware. Use "
                    "Board::deviceId() to identify a\n"
                    "    board instead -- the firmware generates it, it means "
                    "nothing off the device, and a\n"
                    "    factory reset reissues it. If this really is a "
                    "placeholder, add it to ALLOWED_MACS."
                    % (rel, line_no, match.group(0)))

            for match in IPV4_RE.finditer(line):
                addr = match.group(0)
                if PRIVATE_IPV4.match(addr) or looks_like_version(
                        line, match.start(), match.end()):
                    continue
                if any(part == "" or int(part) > 255
                       for part in addr.split(".")):
                    continue
                problems.append(
                    "%s:%d: looks like a public IP address (%s). If it "
                    "identifies somebody's own\n"
                    "    network or machine, it does not belong here."
                    % (rel, line_no, addr))

    if problems:
        sys.stderr.write("Identifier check FAILED:\n\n")
        for problem in problems:
            sys.stderr.write("  " + problem + "\n\n")
        sys.stderr.write(
            "See CLAUDE.md, 'No identifiers in this repository'. This is not a "
            "style rule:\n"
            "the last time one of these shipped it reached two releases and "
            "cannot be recalled.\n")
        return 1

    print("Identifier check: clean.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
