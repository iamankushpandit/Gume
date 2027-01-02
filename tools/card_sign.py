#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Sign a card game's folder, and check one as the console does.

    python tools/card_sign.py check apps/snake
    python tools/card_sign.py sign apps/snake --key "<name>" --number 1

What a signature is, is in src/wasm/CardSign.h: the last line of game.txt,
over every byte before it. `check` says what a console of this version makes
of the folder: signed, not signed, or refused and why.

`sign` runs on Windows, and never has the key. It asks Windows' own key store
to sign a hash with the key of that name, which stays where it is -- by
default in the computer's security chip, which gives no private key out.
Nothing here makes, reads, prints, exports or writes one. It refuses when
there is no key of that name, when the key is not the public one that
src/wasm/CardKeys.h has under that number, when what it wrote does not
check, and when the folder is one that no console would play: refusal() holds
it to what CardGame::parse() and the look at a card refuse.

Checking the mathematics is OpenSSL's, which Linux and Git for Windows both
have; the console's is Mbed TLS. tools/check_card_sign.py holds the two to
the same answers."""

import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PREFIX = b"braino-card-game-1\n"
CHIP = "Microsoft Platform Crypto Provider"


class SignError(Exception):
    pass


def keys(text=None):
    """{number: (retired?, point)} from src/wasm/CardKeys.h."""
    if text is None:
        text = (ROOT / "src" / "wasm" / "CardKeys.h").read_text(encoding="utf-8")
    found = {}
    for number, use, point in re.findall(r'^\s*\{(\d+), Use::(Signs|Retired), "([^"]*)"\}', text, re.M):
        if int(number) == 0:
            continue
        if int(number) > 255 or int(number) in found or not re.fullmatch("04[0-9a-f]{128}", point):
            raise SignError("src/wasm/CardKeys.h: key %s is not written as its head says" % number)
        found[int(number)] = (use == "Retired", point)
    return found


def header(name):
    return (ROOT / "src" / "wasm" / name).read_text(encoding="utf-8")


def number_in(name, what):
    """A number the console is built with, so that it is written once."""
    return eval(re.search(r"constexpr \w+ %s = ([0-9 *]+);" % what, header(name)).group(1))


LISTING_MAX = number_in("CardGame.h", "LISTING_MAX")
CODE_MAX = number_in("WasmFiles.h", "CODE_MAX")
FORMAT = number_in("CardGame.h", "FORMAT")
API = number_in("CardGame.h", "API")
ID_MAX = number_in("CardGame.h", "ID_MAX")
NEEDS = {word.encode() for word in re.findall(r'same\(w, n, "([a-z-]+)"\)', header("CardGame.h"))}
PUBLISHER_MAX = int(re.search(r"char publisher\[(\d+)\]", header("CardGame.h")).group(1)) - 1


def text_of(value, most):
    """A value as the console keeps it: cut to fit, and ended by a NUL."""
    return value[:most].split(b"\0")[0]


def refusal(raw, folder):
    """Why no console takes this listing, found in a folder of that name, or
    None: CardGame::parse(), line for line. It stops at the first thing wrong."""
    def number(value, least, most):
        return re.fullmatch(rb"[0-9]{1,6}", value) is not None and least <= int(value) <= most
    if len(raw) > LISTING_MAX:
        return "game.txt is longer than a console reads"
    said = {}
    for line in raw.split(b"\n"):
        line = line.strip(b" \t\r")
        if not line or line.startswith(b"#"):
            continue
        key, equals, value = (part.strip(b" \t\r") for part in line.partition(b"="))
        if not equals:
            return "a line of its listing has no = in it"
        if key == b"format" and not number(value, 1, FORMAT):
            return "its format is not one this version reads"
        if key == b"api" and not number(value, 0, API):
            return "its api is not one this version has"
        if key == b"id" and len(value) > ID_MAX:
            return "its id is longer than %d characters" % ID_MAX
        if key == b"needs" and not set(re.split(rb"[ \t\r]+", value)) <= NEEDS | {b""}:
            return "it needs something this version has no word for"
        if key == b"memory" and not number(value, 1, 0xFFFF):
            return "its memory is not a number of KB"
        if key == b"version" and not number(value, 1, 0xFF):
            return "its version is not a number from 1 to 255"
        if key == b"sha256" and not re.fullmatch(rb"[0-9a-f]{64}", value):
            return "its sha256 is not 64 lower-case hex digits"
        said[key] = value
    if b"format" not in said:
        return "its listing has no format line that a console can read"
    name = text_of(said.get(b"id", b""), ID_MAX)
    if not re.fullmatch(rb"[a-z0-9]+", name):
        return "its id is not small letters and digits"
    if name != folder.encode():
        return "its id is not its folder's name"
    if not text_of(said.get(b"title", b""), 1):
        return "it has no title"
    return None


def lines_of(raw):
    """(where the line begins, key, value) of every line a console reads."""
    at, out = 0, []
    while at < len(raw):
        end = raw.find(b"\n", at)
        end = len(raw) if end < 0 else end
        line = raw[at:end].strip(b" \t\r")
        if line and not line.startswith(b"#") and b"=" in line:
            key, _, value = line.partition(b"=")
            out.append((at, end, key.strip(b" \t\r"), value.strip(b" \t\r")))
        at = end + 1
    return out


def openssl():
    found = shutil.which("openssl")
    for base in (r"C:\Program Files\Git\usr\bin", r"C:\Program Files\Git\mingw64\bin"):
        found = found or shutil.which("openssl", path=base)
    if not found:
        raise SignError("openssl was not found, and a signature cannot be checked without it")
    return found


def holds(digest, point, signature):
    """Whether OpenSSL says that the 64 bytes sign that hash."""
    def number(raw):
        raw = raw.lstrip(b"\0") or b"\0"
        raw = b"\0" + raw if raw[0] & 0x80 else raw
        return b"\x02" + bytes([len(raw)]) + raw
    body = number(signature[:32]) + number(signature[32:])
    # A public key on P-256, as OpenSSL reads one: this head, then the point.
    head = bytes.fromhex("3059301306072a8648ce3d020106082a8648ce3d030107034200")
    with tempfile.TemporaryDirectory() as folder:
        for name, raw in (("key", head + bytes.fromhex(point)), ("sig", b"\x30" + bytes([len(body)]) + body),
                          ("hash", digest)):
            Path(folder, name).write_bytes(raw)
        said = subprocess.run([openssl(), "pkeyutl", "-verify", "-pubin", "-keyform", "DER", "-inkey", "key",
                               "-sigfile", "sig", "-in", "hash"], cwd=folder, stdin=subprocess.DEVNULL,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return said.returncode == 0


def judge(raw, known):
    """("signed" | "not-signed" | "wrong", why) for a listing the console takes:
    CardSign::judge(), line for line."""
    lines = lines_of(raw)
    of = lambda key: [line for line in lines if line[2] == key]
    signatures, publishers = of(b"signature"), of(b"publisher")
    if not signatures:
        return "not-signed", "it has no signature"
    at, end, _, value = signatures[-1]
    kind, _, digits = value.partition(b" ")
    if kind != b"1":
        return "not-signed", "its signature is of a kind this version does not know"
    named = text_of(publishers[-1][3], PUBLISHER_MAX) if publishers else b""
    match = re.fullmatch(rb"braino-([1-9][0-9]{0,2})", named)
    key = known.get(int(match.group(1))) if match else None
    if key is None or key[0]:
        return "not-signed", "it is not signed with a key of Braino's" if key is None else "its key was retired"
    if len(signatures) != 1 or len(publishers) != 1 or len(of(b"sha256")) != 1:
        return "wrong", "it needs exactly one publisher, one sha256 and one signature line"
    if end + 1 < len(raw):
        return "wrong", "something stands after its signature"
    if not re.fullmatch(rb"[0-9a-f]{128}", digits):
        return "wrong", "its signature is not 128 hex digits"
    if not holds(hashlib.sha256(PREFIX + raw[:at]).digest(), key[1], bytes.fromhex(digits.decode())):
        return "wrong", "it was changed after it was signed"
    return "signed", "signed by Braino, key %d" % int(match.group(1))


def code_refusal(folder):
    size = (folder / "game.wasm").stat().st_size
    return None if 0 < size <= CODE_MAX else "its game.wasm is empty, or larger than a console reads"


def check_folder(folder, known=None):
    """What the console makes of apps/<id>/."""
    folder = Path(folder).resolve()
    raw = (folder / "game.txt").read_bytes()
    why = refusal(raw, folder.name) or code_refusal(folder)
    if why:
        return "refused", why
    named = [line[3] for line in lines_of(raw) if line[2] == b"sha256"]
    if named and named[-1].decode("ascii") != hashlib.sha256((folder / "game.wasm").read_bytes()).hexdigest():
        return "refused", "its sha256 line is not its game.wasm's"
    return judge(raw, keys() if known is None else known)


ASK = r"""
$ErrorActionPreference = 'Stop'
$provider = [System.Security.Cryptography.CngProvider]::new($env:BRAINO_SIGN_STORE)
if (-not [System.Security.Cryptography.CngKey]::Exists($env:BRAINO_SIGN_KEY, $provider)) { 'none'; exit 3 }
$key = [System.Security.Cryptography.CngKey]::Open($env:BRAINO_SIGN_KEY, $provider)
if ($key.Algorithm.Algorithm -ne 'ECDSA_P256') { 'kind'; exit 4 }
$public = $key.Export([System.Security.Cryptography.CngKeyBlobFormat]::EccPublicBlob)
$hash = [byte[]]::new(32)
for ($i = 0; $i -lt 32; $i++) { $hash[$i] = [Convert]::ToByte($env:BRAINO_SIGN_HASH.Substring(2 * $i, 2), 16) }
$signer = [System.Security.Cryptography.ECDsaCng]::new($key)
'public ' + [BitConverter]::ToString($public, 8).Replace('-', '').ToLower()
'signed ' + [BitConverter]::ToString($signer.SignHash($hash)).Replace('-', '').ToLower()
"""


def ask_windows(name, store, digest):
    """(public point, signature) from Windows' key store, which keeps the key."""
    if sys.platform != "win32":
        raise SignError("signing is done on Windows, where the key is")
    said = subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", ASK],
                          env=dict(os.environ, BRAINO_SIGN_KEY=name, BRAINO_SIGN_STORE=store,
                                   BRAINO_SIGN_HASH=digest.hex()),
                          stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    if said.returncode == 3:
        raise SignError("there is no key named '%s' in %s, and this tool makes none" % (name, store))
    if said.returncode == 4:
        raise SignError("the key '%s' is not an ECDSA P-256 key" % name)
    got = dict(line.split(" ", 1) for line in said.stdout.splitlines() if " " in line)
    if said.returncode or "public" not in got or "signed" not in got:
        raise SignError("Windows did not sign: %s" % (said.stderr.strip().splitlines() or ["no reason given"])[0])
    return "04" + got["public"].strip(), got["signed"].strip()


def unsigned(raw, digest):
    """The listing with no publisher or signature, and with its sha256 line,
    ending in a line end. Nothing else of it is touched."""
    gone = [(at, end) for at, end, key, _ in lines_of(raw) if key in (b"publisher", b"signature", b"sha256")]
    for at, end in reversed(gone):
        raw = raw[:at] + raw[end + 1:]
    raw = raw.rstrip(b"\r\n") + b"\n"
    return raw + b"sha256 = " + digest.encode() + b"\n"


def sign_folder(folder, name, number, store=CHIP):
    folder = Path(folder).resolve()
    known = keys()
    if number not in known or known[number][0]:
        raise SignError("src/wasm/CardKeys.h has no key %d that signs, so no console would know it" % number)
    listing = folder / "game.txt"
    raw = unsigned(listing.read_bytes(), hashlib.sha256((folder / "game.wasm").read_bytes()).hexdigest())
    raw += b"publisher = braino-%d\n" % number
    # Asked with a signature's length there, and before the key is.
    why = refusal(raw + b"signature = 1 " + b"0" * 128 + b"\n", folder.name) or code_refusal(folder)
    if why:
        raise SignError("no console would play it: " + why)
    point, signature = ask_windows(name, store, hashlib.sha256(PREFIX + raw).digest())
    if point != known[number][1]:
        raise SignError("the key '%s' is not the one src/wasm/CardKeys.h has as %d" % (name, number))
    raw += b"signature = 1 " + signature.encode("ascii") + b"\n"
    mark, why = judge(raw, known)
    if mark != "signed":
        raise SignError("what was signed does not check: " + why)
    listing.write_bytes(raw)
    return why


def main():
    parser = argparse.ArgumentParser(description="Sign or check a card game's folder.")
    does = parser.add_subparsers(dest="does", required=True)
    one = does.add_parser("check", help="what a console makes of the folder")
    one.add_argument("folder")
    one = does.add_parser("sign", help="write the publisher and signature lines")
    one.add_argument("folder")
    one.add_argument("--key", required=True, help="the key's name in Windows' key store")
    one.add_argument("--number", required=True, type=int, help="its number in src/wasm/CardKeys.h")
    one.add_argument("--store", default=CHIP, help="the key store provider (default: the security chip)")
    asked = parser.parse_args()
    try:
        if asked.does == "sign":
            print(sign_folder(asked.folder, asked.key, asked.number, asked.store))
            return 0
        mark, why = check_folder(asked.folder)
    except (SignError, OSError) as said:
        print("card_sign: %s" % said, file=sys.stderr)
        return 1
    print("%s: %s" % (mark, why))
    return 0 if mark in ("signed", "not-signed") else 1


if __name__ == "__main__":
    sys.exit(main())
