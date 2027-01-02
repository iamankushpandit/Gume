#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A card game's signature means the same to the tools as to the console.

One listing, signed once with the PUBLISHED example key of RFC 6979 A.2.5 --
a key everybody has, so it protects nothing and is in no list of Braino's --
and every way of spoiling it: a byte of the title, the needs or the blurb, a
line put after the signature, digits missing or too many, an unknown kind, an
unknown or a retired key. tools/card_sign.py has to answer each as written
here. With --against <sign_check>, the console's own code with its own Mbed
TLS has to as well (test/host/sign_check.cpp; tools/pc_tests.py runs it so).

It also holds that src/wasm/CardKeys.h can be read and that no two keys share
a number, and that signing refuses where there is no such key. It makes no
key, and nothing in this repository does."""

import argparse
import hashlib
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import card_sign  # noqa: E402

POINT = ("0460fed4ba255a9d31c961eb74c6356d68c049b8923b61fa6ce669622e60f29fb6"
         "7903fe1008b8bc99a41ae9e95628bc64f2f1b20c2d7e9f5177a3c294d4462299")
KNOWN = {7: (False, POINT), 8: (True, POINT)}
GAME = b"a game"
BODY = (b"format = 1\napi = 1\nid = snake\ntitle = Snake\nsubtitle = Eat and grow.\n"
        b"blurb = Eat, grow, and mind your tail.\nneeds = quick-taps\n"
        b"sha256 = 7ad4329bf6b2460d46758507dfcf2dd54b1bd8477a51f039296a99e3318c9b28\n"
        b"publisher = braino-7\n")
R = b"455352bf4afa2bf213ec71f82cd46623b61d3e55106a5f384a8a93c796e28a4d"
S = b"52fb10b361ba36f5aef8c22cb2b976dc37864eaffefb964d5aa23f8f8f125649"
LINE = b"signature = 1 " + R + S
GOOD = BODY + LINE + b"\n"
ZERO = b"0" * 64
ORDER = b"ffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551"


def cases():
    said = lambda sig: BODY + b"signature = " + sig + b"\n"
    by = lambda who: GOOD.replace(b"braino-7", who)
    return [
        ("as signed", GOOD, "signed"),
        ("no line end at the end", GOOD[:-1], "signed"),
        ("no signature", BODY, "not-signed"),
        ("no publisher and no signature", BODY.replace(b"publisher = braino-7\n", b""), "not-signed"),
        # Changed after it was signed.
        ("the title changed", GOOD.replace(b"title = Snake", b"title = Snaky"), "wrong"),
        ("the needs changed", GOOD.replace(b"quick-taps", b"colour"), "wrong"),
        ("the blurb changed", GOOD.replace(b"your tail", b"your tall"), "wrong"),
        ("the file's hash changed", GOOD.replace(b"7ad4", b"7ad5"), "wrong"),
        ("other line ends", GOOD.replace(b"\n", b"\r\n"), "wrong"),
        ("a byte-order mark in front", b"\xef\xbb\xbf" + GOOD, "refused"),
        ("a comment put in", b"# hello\n" + GOOD, "wrong"),
        # After the signature, and twice.
        ("a line after it", GOOD + b"version = 2\n", "wrong"),
        ("a comment after it", GOOD + b"# hello\n", "wrong"),
        ("an empty line after it", GOOD + b"\n", "wrong"),
        ("two signatures", GOOD + LINE + b"\n", "wrong"),
        ("two publishers", b"publisher = braino-7\n" + GOOD, "wrong"),
        ("two hashes", GOOD.replace(b"publisher", b"sha256 = " + b"0" * 64 + b"\npublisher"), "wrong"),
        ("no hash of the file", GOOD.replace(BODY[BODY.index(b"sha256"):BODY.index(b"publisher")], b""), "wrong"),
        # Not written as one.
        ("a digit short", said(b"1 " + (R + S)[:-1]), "wrong"),
        ("a byte short", said(b"1 " + (R + S)[:-2]), "wrong"),
        ("a digit long", said(b"1 " + R + S + b"0"), "wrong"),
        ("a byte long", said(b"1 " + R + S + b"00"), "wrong"),
        ("not hex", said(b"1 " + R + S[:-1] + b"g"), "wrong"),
        ("capitals", said(b"1 " + (R + S).upper()), "wrong"),
        ("nothing after the kind", said(b"1"), "wrong"),
        ("two spaces", said(b"1  " + R + S), "wrong"),
        ("all zero", said(b"1 " + ZERO + ZERO), "wrong"),
        ("s is zero", said(b"1 " + R + ZERO), "wrong"),
        ("r is the curve's order", said(b"1 " + ORDER + S), "wrong"),
        ("the largest numbers", said(b"1 " + b"f" * 128), "wrong"),
        # Nothing this console can judge.
        ("an unknown kind", said(b"2 " + R + S), "not-signed"),
        ("a kind with no name", said(R + S), "not-signed"),
        ("an empty signature", said(b""), "not-signed"),
        ("an unknown key", by(b"braino-9"), "not-signed"),
        ("a retired key", by(b"braino-8"), "not-signed"),
        ("key 0", by(b"braino-0"), "not-signed"),
        ("a key with a nought in front", by(b"braino-07"), "not-signed"),
        ("a number past 255", by(b"braino-263"), "not-signed"),
        ("no number", by(b"braino-"), "not-signed"),
        ("somebody else", by(b"another-7"), "not-signed"),
        ("a NUL after the publisher", by(b"braino-7\0"), "wrong"),
        # No console plays these, whoever signed them.
        ("a line with no =", GOOD.replace(b"needs = quick-taps", b"needs quick-taps"), "refused"),
        ("a need nobody knows", GOOD.replace(b"quick-taps", b"a-mouse"), "refused"),
        ("a second need nobody knows", GOOD.replace(b"quick-taps", b"quick-taps  a-mouse"), "refused"),
        ("a newer api", GOOD.replace(b"api = 1", b"api = 99"), "refused"),
        ("an api that is no number", GOOD.replace(b"api = 1", b"api = one"), "refused"),
        ("its sha256 in capitals", GOOD.replace(b"7ad4329bf", b"7AD4329BF"), "refused"),
        ("a sha256 cut short", GOOD.replace(b"9b28\n", b"9b2\n"), "refused"),
        ("a newer format", GOOD.replace(b"format = 1", b"format = 9"), "refused"),
        ("no format", GOOD.replace(b"format = 1\n", b""), "refused"),
        ("a second format, newer", b"format = 9\n" + GOOD, "refused"),
        ("no memory", GOOD.replace(b"title", b"memory = 0\ntitle"), "refused"),
        ("more memory than can be said", GOOD.replace(b"title", b"memory = 65536\ntitle"), "refused"),
        ("a version past 255", GOOD.replace(b"title", b"version = 999\ntitle"), "refused"),
        ("no id", GOOD.replace(b"id = snake\n", b""), "refused"),
        ("another id", GOOD.replace(b"id = snake", b"id = snaky"), "refused"),
        ("an id too long", GOOD.replace(b"id = snake", b"id = snakesnakesnake1"), "refused"),
        ("an id in capitals", GOOD.replace(b"id = snake", b"id = Snake"), "refused"),
        ("no title", GOOD.replace(b"title = Snake\n", b""), "refused"),
        ("an empty title", GOOD.replace(b"title = Snake\n", b"title =\n"), "refused"),
        ("a title that is a NUL", GOOD.replace(b"title = Snake\n", b"title = \0\n"), "refused"),
        # Passed over by both: taken as it is, and so only changed since.
        ("no api", GOOD.replace(b"api = 1\n", b""), "wrong"),
        ("a better-with nobody knows", GOOD.replace(b"title", b"better-with = a-mouse\ntitle"), "wrong"),
        ("a line of a later format", GOOD.replace(b"title", b"colour-of = red\ntitle"), "wrong"),
        # Too long for a console to read.
        ("too long", b"# " + b"x" * 1024 + b"\n" + GOOD, "refused"),
    ]


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--against", help="the PC test build's sign_check")
    against = parser.parse_args().against
    found = []
    try:
        listed = card_sign.keys()
    except card_sign.SignError as why:
        found.append(str(why))
        listed = {}
    with tempfile.TemporaryDirectory() as base:
        folder = Path(base, "snake")
        folder.mkdir()
        (folder / "game.wasm").write_bytes(GAME)
        for name, raw, want in cases():
            (folder / "game.txt").write_bytes(raw)
            # sign_check reads the listing alone, and so does this; the file
            # it names is held below.
            got = "refused" if card_sign.refusal(raw, "snake") else card_sign.judge(raw, KNOWN)[0]
            whole = card_sign.check_folder(folder, KNOWN)[0]
            if "hash" not in name and whole != got:
                found.append("card_sign.py says '%s' of a folder whose listing has %s, not '%s'" % (whole, name, got))
            if got != want:
                found.append("card_sign.py says '%s' of a listing with %s, not '%s'" % (got, name, want))
            if against:
                said = subprocess.run([against, "snake"], input=raw, stdout=subprocess.PIPE).stdout.decode().strip()
                if said != want:
                    found.append("the console says '%s' of a listing with %s, not '%s'" % (said, name, want))
        (folder / "game.txt").write_bytes(GOOD)
        (folder / "game.wasm").write_bytes(GAME + b"!")
        if card_sign.check_folder(folder, KNOWN)[0] != "refused":
            found.append("a game.wasm swapped under a signed listing is not refused")
        (folder / "game.wasm").write_bytes(GAME)
        if card_sign.check_folder(folder, {})[0] != "not-signed":
            found.append("with no keys a signed game is not simply 'not signed'")
        for size in (0, card_sign.CODE_MAX + 1):
            (folder / "game.wasm").write_bytes(b"x" * size)
            if card_sign.check_folder(folder, KNOWN)[0] != "refused":
                found.append("a game.wasm of %d bytes is not refused" % size)
        (folder / "game.wasm").write_bytes(GAME)
        # What no console plays is not signed, and the key is not even asked.
        asked, real, listed_keys = [], card_sign.ask_windows, card_sign.keys
        card_sign.ask_windows = lambda *_: asked.append(1) or (POINT, (R + S).decode())
        card_sign.keys = lambda: KNOWN
        for name, raw, want in cases():
            (folder / "game.txt").write_bytes(raw)
            if want != "refused" or "sha256" in name:    # its sha256 line is written afresh
                continue
            try:
                card_sign.sign_folder(folder, "no key is asked", 7)
                found.append("a listing with %s was signed" % name)
            except card_sign.SignError as why:
                if "no console would play it" not in str(why):
                    found.append("signing a listing with %s says: %s" % (name, why))
        if asked:
            found.append("the key was asked to sign what no console plays")
        # And what one does play reaches the key, and comes out as it was signed.
        (folder / "game.txt").write_bytes(GOOD)
        try:
            card_sign.sign_folder(folder, "the example", 7)
            if not asked or (folder / "game.txt").read_bytes() != GOOD:
                found.append("a listing signed again is not the one the example signature was made for")
        except card_sign.SignError as why:
            found.append("a good listing could not be signed: %s" % why)
        card_sign.ask_windows, card_sign.keys = real, listed_keys
        # Signing, as far as the refusal.
        before = (folder / "game.txt").read_bytes()
        for number, name in [(250, "no such number")] + [(n, "no such key") for n in listed if not listed[n][0]]:
            try:
                card_sign.sign_folder(folder, "Braino check: a key that does not exist", number)
                found.append("signing with %s was not refused" % name)
            except card_sign.SignError:
                pass
        if sys.platform == "win32":
            try:
                card_sign.ask_windows("Braino check: a key that does not exist",
                                      "Microsoft Software Key Storage Provider", bytes(32))
                found.append("Windows signed with a key that does not exist")
            except card_sign.SignError as why:
                if "there is no key named" not in str(why):
                    found.append("a missing key is refused with: %s" % why)
        if (folder / "game.txt").read_bytes() != before:
            found.append("a refused signing changed the listing")
    if against and subprocess.run([against]).returncode:
        found.append("the published vectors fail in the console's own check")
    for one in found:
        print("FAIL  " + one)
    if not found:
        print("OK    %d listings, signed and spoiled, judged as the console judges them%s; %d key(s) in "
              "src/wasm/CardKeys.h; signing refuses with no key"
              % (len(cases()), " (and by its own code)" if against else "", len(listed)))
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
