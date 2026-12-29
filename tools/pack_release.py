#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Assemble the files a GitHub release publishes, from a finished `pio run`.

This is the whole of what `.github/workflows/release.yml` does between building
and uploading, kept here rather than in YAML for one reason: YAML in a workflow
is only ever executed by the workflow, on a tag, when it is far too late to
find out it was wrong. This can be run against a local build:

    pio run $(python tools/envs.py --product --pio-args)
    python tools/pack_release.py --version 5.0.1 --out dist/

It produces, per environment:

    braino-<version>-<board>-<env>-firmware.bin     the four parts, at the
    braino-<version>-<board>-<env>-bootloader.bin   offsets FLASHING.txt lists
    braino-<version>-<board>-<env>-partitions.bin
    braino-<version>-<board>-<env>-boot_app0.bin
    braino-<version>-<board>-<env>-merged.bin       all four, written at 0x0

plus SHA256SUMS.txt, FLASHING.txt, NOTES.md and THIRD-PARTY-LICENSES.txt --
every library the images compile in, the Arduino core and ESP-IDF under
them, and what those bring, with their licence texts in full as each project
ships them, from the copies kept in tools/third_party/licences/
(tools/third_party.py). The
images are other people's work as
well as this project's, and MIT, BSD and Apache-2.0 each ask that a copy of
the binary carry the notice.

## Two things are derived rather than restated, and both have bitten already

**The environment list comes from platformio.ini**, not from a list here or in
the workflow. `pages.yml` hard-coded "app bringup wifidiag" while gen_site.py
declared only ("app",), and every Pages deploy from 2026-08-15 died after a
clean build -- the installer silently stayed on an old version for two pushes.
A release that quietly omits an environment fails the same way, except the
evidence is a missing download rather than a red run.

It is the *product* environments, though, not every one. A release used to
carry all twenty-one, so fourteen of the images attached to a tag were bench
probes -- a bringup, a batdiag and an audiodiag per board, plus four boardless
ones. Nobody downloads a probe: whoever needs one has the toolchain open and
runs `pio run -e batdiag -t upload`, which gives them the build in front of
them rather than the one a tag froze. `tools/envs.py` reads the `custom_env_kind`
each environment declares, so which images a release publishes is a fact stated
once, beside the environments themselves.

**The flash mode, frequency and size are `keep`**, so esptool copies them out
of the bootloader image the build just produced. Writing `dio` / `40m` / `4MB`
here would be a fourth place the board is described, and the one nobody would
think to update when a board with a different flash arrives -- and the failure
is a merged image that bricks at boot rather than anything a check would see.
Verified byte-identical to the explicit flags on this board.

## Release notes come out of CHANGELOG.md

The section for the version being released is lifted word for word, with its
wrapped lines joined. Hand-written release notes are a second changelog that
agrees with the first only on the day it is written.

**Its pictures are in it**, written with their path in the repository, so that
they show in CHANGELOG.md too: `![Mancala](docs/gameplay/mancala.gif)`, or an
`<img src="docs/gameplay/mancala.gif" alt="Mancala" width="24%">` for several
in a row. A release's page is not in the repository, so each is given the
address of that file at the release's own tag, which cannot change later. The
pictures of 5.16.0 were put into its notes by hand, and publishing it again
would have dropped them.
"""

import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
import textwrap

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import envs as env_kinds       # noqa: E402  (path set immediately above)
import third_party             # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# The parts, in flash order. Only the BOOTLOADER's offset depends on the chip
# -- the other three are the standard Arduino-ESP32 layout on every target.
PART_NAMES = ("bootloader.bin", "partitions.bin", "boot_app0.bin",
              "firmware.bin")

# Where each chip's ROM looks for the bootloader. THIS IS NOT COSMETIC: put an
# ESP32-S3 bootloader at 0x1000 and the ROM reads 0xFF from 0x0, prints
# "invalid header: 0xff" and loops forever. Every hash still verifies, so the
# flash reports success and the board is simply dead -- which is exactly how
# 5.9.0 shipped a Freenove image that could not boot, and a web-installer
# entry that bricked the board it was offered for.
#
# Chip ids are the values in the ESP image header, which is why they are read
# off the artifact rather than guessed from an environment name.
CHIP_IDS = {
    0:  ("esp32",    0x1000),
    2:  ("esp32s2",  0x1000),
    5:  ("esp32c3",  0x0),
    9:  ("esp32s3",  0x0),
    12: ("esp32c2",  0x0),
    13: ("esp32c6",  0x0),
    16: ("esp32h2",  0x0),
}


def chip_of(bootloader_path):
    """Read the chip and its bootloader offset out of the image header.

    Derived from the bytes being packed rather than from a table keyed on the
    environment name, so it cannot drift when a board is added: the header is
    written by the very build this is packing. Bytes 0 is the magic and 12..13
    are the chip id, little-endian.
    """
    with open(bootloader_path, "rb") as handle:
        header = handle.read(16)
    if len(header) < 14 or header[0] != 0xE9:
        die("%s is not an ESP image (magic 0x%02X, expected 0xE9)"
            % (bootloader_path, header[0] if header else 0))
    chip_id = header[12] | (header[13] << 8)
    if chip_id not in CHIP_IDS:
        die("%s reports chip id %d, which this packer does not know. Add it to "
            "CHIP_IDS with the offset its ROM reads the bootloader from -- "
            "guessing 0x1000 is how an unbootable image ships."
            % (bootloader_path, chip_id))
    return CHIP_IDS[chip_id]


def flash_parts(bootloader_offset):
    """The four parts with their offsets, for one chip."""
    return (
        ("bootloader.bin", "0x%x" % bootloader_offset),
        ("partitions.bin", "0x8000"),
        ("boot_app0.bin",  "0xe000"),
        ("firmware.bin",   "0x10000"),
    )

# What each environment is for, in the words the README and CLAUDE.md use.
# An environment with no entry still ships -- it just gets no description, and
# `--strict` turns that into an error so a new environment cannot arrive
# unexplained.
#
# Keyed by the environment's *role*, not its full name. A board adds an
# `app_<board>`, a `bringup_<board>` and a `batdiag_<board>`, and all three do
# exactly what the unsuffixed ones do -- the board is already named separately,
# on the same line. Keying on the full name meant three new entries per board
# saying nothing new, and 5.2.0 found out the hard way: the six environments the
# CYD variants added had no blurbs, so `--strict` refused to pack and the
# failure landed on the tag rather than on the pull request.
ENV_BLURBS = {
    "app": "The console -- the games, profiles, scores, settings, Wi-Fi clock "
           "and the BLE beacon. This is the firmware for normal use.",
    "bringup": "Display/touch/SD check, for triaging a board that will not "
               "draw or will not respond to a press.",
    "wifidiag": "Radio test, built alone so no TFT, touch or game code can "
                "interfere with the result.",
    "batdiag": "Eight-page battery bring-up and calibration tool, with CSV "
               "over serial for capturing a full discharge.",
    "audiodiag": "DAC audio bring-up probe: sine wave, frequency sweep, the "
                 "full cue vocabulary and the boot phrase, built alone so the "
                 "app's frame budget and watchdog cannot interfere.",
    "app_e32r40t": "Braino! for the 4-inch E32R40T (ST7796): the full console on a bigger screen, with games scaled up for easier reading.",
    "diag4": "Bring-up probe for an unsupported 4-inch ST7796 board: identifies the panel controller over SPI, sweeps candidate backlight pins and tests both touch wirings.",
    "s3diag": "Bring-up probe for an unsupported ESP32-S3 board: panel, "
              "rotation, I2C touch scan and battery divider. Not the console.",
    "diag32p": "Bring-up probe for the 3.2-inch E32R32P (ST7789P3): identifies "
               "the panel controller over SPI, sweeps candidate backlight pins, "
               "checks colour order and rotation, and tests both touch wirings. "
               "Not the console.",
}


def env_role(env, board):
    """The environment's role, with any board suffix stripped.

    `app_esp32_2432s028_inv` on board `esp32_2432s028_inv` is the `app` role. The
    board id is matched exactly rather than splitting on the first underscore,
    so a role whose own name contains one cannot be truncated silently.
    """
    suffix = "_%s" % board
    if board and env.endswith(suffix):
        return env[:-len(suffix)]
    return env


def die(message):
    sys.stderr.write("pack_release: %s\n" % message)
    raise SystemExit(1)


def read(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as handle:
        return handle.read()


def firmware_version():
    """The release's identity: BRAINO_VERSION, the same on every platform.

    An image reports it with a +device part (include/FirmwareVersion.h). That
    part is build metadata and never belongs to a published version, so a
    version carrying a "+" is refused here as well as in check_docs.py."""
    match = re.search(r'BRAINO_VERSION\s+"([^"]+)"', read("include", "AppVersion.h"))
    if not match:
        die("include/AppVersion.h: BRAINO_VERSION not found")
    return match.group(1)


def environments(ini, kinds=(env_kinds.PRODUCT,)):
    """Every [env:*] of these kinds, with the board each one composes. A
    release is the product environments; `--only` may also name an
    experimental one, for a CI run's testers.

    An environment that references no [board_*] section is board-agnostic --
    wifidiag builds src/wifi_diag.cpp alone and touches no board peripheral.
    With a single board defined it still carries that board's name, because the
    release is *for* that board; once there are several, a board-agnostic build
    cannot claim one and goes unlabelled.
    """
    boards = re.findall(r"^\[board_(\w+)\]", ini, re.M)
    found = []
    for env in [e for kind in kinds for e in env_kinds.of_kind(kind, ini)]:
        body = re.search(r"^\[env:%s\](.*?)(?=^\[|\Z)" % re.escape(env),
                         ini, re.M | re.S).group(1)
        used = [b for b in boards
                if re.search(r"\$\{board_%s\.build_flags\}" % re.escape(b), body)]
        if len(used) > 1:
            die("[env:%s] composes more than one board section (%s) -- one "
                "board per environment is the rule in CLAUDE.md"
                % (env, ", ".join(used)))
        if used:
            board = used[0]
        elif len(boards) == 1:
            board = boards[0]
        else:
            board = None
        found.append((env, board))
    if not found:
        die("platformio.ini declares no [env:*] sections")
    return found


def boot_app0():
    """The stock boot_app0.bin from the Arduino framework package.

    Not a build artifact -- it ships with the framework, and pio's own upload
    sends it at 0xe000. A merged image without it boots the wrong slot.
    """
    root = os.path.expanduser("~/.platformio/packages")
    for base, _dirs, files in os.walk(root):
        if "boot_app0.bin" in files and "partitions" in base.replace("\\", "/"):
            return os.path.join(base, "boot_app0.bin")
    die("boot_app0.bin not found under %s -- has the framework been installed?"
        % root)


def esptool_command():
    """esptool, preferring the copy PlatformIO installed for this project."""
    candidate = os.path.expanduser(
        "~/.platformio/packages/tool-esptoolpy/esptool.py")
    if os.path.exists(candidate):
        return [sys.executable, candidate]
    if shutil.which("esptool.py"):
        return ["esptool.py"]
    die("esptool not found -- install it, or run a `pio run` first so "
        "PlatformIO fetches tool-esptoolpy")


def merge(env_dir, parts, out_path, chip, bootloader_offset):
    """Flatten the four parts into one image to be written at 0x0.

    flash_mode/freq/size are `keep`: esptool reads them from the bootloader
    header the build produced, so this cannot contradict the board.

    `--chip` was hardcoded to esp32 here until 5.9.1, which put the S3's
    bootloader at 0x1000 in the merged image and produced a file that verifies
    perfectly and cannot boot.
    """
    command = esptool_command() + [
        "--chip", chip, "merge_bin", "-o", out_path,
        "--flash_mode", "keep", "--flash_freq", "keep", "--flash_size", "keep",
    ]
    for name, offset in flash_parts(bootloader_offset):
        command += [offset, parts[name]]
    result = subprocess.run(command, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT)
    if result.returncode != 0:
        die("esptool merge_bin failed for %s:\n%s"
            % (env_dir, result.stdout.decode("utf-8", "replace")))


# The most a version's CHANGELOG section may hold, in characters: about eight
# minutes' reading. Somebody deciding whether to update reads a page, and
# GitHub takes 125,000 characters at most, which `publish` would learn only
# after the cards were out. 5.16's section had grown to 171,000 before it was
# rewritten; check_docs.py refuses a longer one than this on every pull
# request. It was 6000 until 5.16, where a new console, games from a card, five
# languages and thirteen games had to share a page, and the search and the
# languages ended as half a line each that nobody found. What is big gets a
# heading of its own; what is small is left out. Shorten the section before
# raising it.
NOTES_LIMIT = 12000

# A line that starts something of its own rather than carrying on the last:
# a heading, a list item, a table row, a quotation.
OWN_LINE = re.compile(r"\s*(?:#{1,6}\s|[-*+]\s|\d+[.)]\s|\||>)")


def unwrapped(text):
    """The same words, with each paragraph and each list item on one line.

    CHANGELOG.md is wrapped to be read in an editor, and GitHub shows every
    line end in a release's text as a line break: 5.14.0's notes went out
    broken in the middle of their sentences. Code between fences is left as
    it is."""
    lines, fenced, carries_on = [], False, False
    for line in text.split("\n"):
        fence = line.lstrip().startswith("```")
        if fence or fenced or not line.strip():
            lines.append(line)
            fenced = fenced != fence
            carries_on = False
        elif carries_on and not OWN_LINE.match(line):
            lines[-1] = "%s %s" % (lines[-1].rstrip(), line.strip())
        else:
            lines.append(line)
            carries_on = not line.lstrip().startswith(("#", "|"))
    return "\n".join(lines)


REPOSITORY = "iamankushpandit/Gume"
# An address in Markdown or HTML: what is before it, a picture's or a link's,
# and the address itself.
ADDRESS = re.compile(r"""(?P<picture>!\[[^\]]*\]\(|<img\b[^>]*?\ssrc=")(?P<shown>[^)"\s]+)"""
                     r"""|(?P<link>\]\(|<a\b[^>]*?\shref=")(?P<led>[^)"\s]+)""")
PICTURE = re.compile(r"!\[(?P<alt>[^\]]*)\]\((?P<path>[^)\s]*)\)|<img\b[^>]*>")


def in_repository(address):
    """Whether an address is a path in this repository."""
    return not re.match(r"[a-z][a-z0-9+.-]*:|[/#]", address, re.I)


def at_tag(text, version):
    """The text with every path of this repository as an address at the
    version's tag: a picture's own bytes, a link's page on GitHub."""
    def address(match):
        kind = "picture" if match.group("picture") else "link"
        path = match.group("shown") or match.group("led")
        if in_repository(path):
            where = ("https://raw.githubusercontent.com/%s/v%s/" if kind == "picture"
                     else "https://github.com/%s/blob/v%s/") % (REPOSITORY, version)
            path = where + path
        return match.group(kind) + path
    return ADDRESS.sub(address, text)


def pictures(text):
    """[(address, words for who cannot see it)] of every picture in a text."""
    found = []
    for match in PICTURE.finditer(text):
        if match.group("path") is not None:
            found.append((match.group("path"), match.group("alt")))
        else:
            said = dict(re.findall(r'\s(src|alt)="([^"]*)"', match.group(0)))
            found.append((said.get("src", ""), said.get("alt", "")))
    return found


def words_of(text):
    """The text without its pictures: what somebody has to read."""
    return PICTURE.sub("", text).strip()


def changelog_entry(version):
    """The CHANGELOG entry for this version as it is written there, without
    its heading."""
    changelog = read("CHANGELOG.md")
    match = re.search(
        r"^##\s+%s\b[^\n]*\n(.*?)(?=^##\s|\Z)" % re.escape(version),
        changelog, re.M | re.S)
    if not match:
        die("CHANGELOG.md has no '## %s' section -- release notes are lifted "
            "from it rather than written twice" % version)
    return match.group(1).strip()


def changelog_section(version):
    """The text of this version's release: its CHANGELOG entry word for word,
    its wrapped lines joined and its pictures at the release's tag."""
    return at_tag(unwrapped(changelog_entry(version)), version)


def sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def flashing_notes(version, built, entries):
    lines = [
        "Braino! %s -- firmware images" % version,
        "",
    ]
    lines += textwrap.wrap(
        "Built from %s. Every image reports its own branch and commit on "
        "About > This build, so a board on a desk can be identified without "
        "guessing which flash it is carrying." % built,
        width=70, break_on_hyphens=False)
    lines += [
        "",
        "Easiest route is the web installer:",
        "  https://iamankushpandit.github.io/Gume/",
        "It flashes over Web Serial from a Chromium browser and needs none of",
        "these files.",
        "",
        "-" * 70,
        "Which image do I want?",
        "-" * 70,
    ]
    # The board is named once when every image is for the same one, and per
    # image only when they differ. Repeating an identical line under each
    # environment is how a list stops being read.
    boards = {board for _env, board, _parts in entries if board}
    # The name column is measured, not guessed. It was a literal 9, which fitted
    # every environment there was until a board suffix made them 29 characters
    # and every description after the first ran ragged.
    column = max([len(env) for env, _board, _parts in entries] or [9])
    if len(boards) == 1:
        lines += ["  Board: %s" % boards.pop(), ""]
    for env, board, _parts in entries:
        blurb = ENV_BLURBS.get(env_role(env, board),
                               "(no description -- see platformio.ini)")
        if len(boards) > 1 and board:
            blurb = "%s [board: %s]" % (blurb, board)
        # break_on_hyphens=False, or "Wi-Fi" and "bring-up" get split
        # across lines at the hyphen.
        wrapped = textwrap.wrap(blurb, width=58,
                                break_on_hyphens=False) or [""]
        lines.append("  %-*s %s" % (column, env, wrapped[0]))
        for extra in wrapped[1:]:
            lines.append("  %-*s %s" % (column, "", extra))
    lines += [
        "",
        "The bench probes -- bringup, batdiag, audiodiag, wifidiag and the",
        "board bring-up diagnostics -- are deliberately NOT attached here.",
        "They are built from source when a board needs triaging:",
        "  pio run -e batdiag -t upload",
        "",
        "-" * 70,
        "Flashing the merged image (one command)",
        "-" * 70,
        "  esptool.py --chip %s --port COM5 --baud 460800 \\"
        % entries[0][2]["chip"],
        "      write_flash 0x0 %s" % entries[0][2]["merged_name"],
        "",
        "The merged file already contains the four parts below at their",
        "offsets, and carries the flash mode, frequency and size the firmware",
        "was built with.",
        "",
        "THE --chip AND THE BOOTLOADER OFFSET ARE PER BOARD. The ESP32 reads",
        "its bootloader from 0x1000 and the ESP32-S3 from 0x0, so a command",
        "copied from the wrong board's section produces an image that",
        "verifies every hash and then loops on `invalid header: 0xff`. The",
        "table below is generated per environment for that reason.",
        "",
        "-" * 70,
        "Flashing the parts separately",
        "-" * 70,
    ]
    for env, board, parts in entries:
        lines.append("  %s (%s):" % (env, parts["chip"]))
        lines.append("  esptool.py --chip %s --port COM5 --baud 460800 "
                     "write_flash \\" % parts["chip"])
        rows = flash_parts(parts["bootloader_offset"])
        for name, offset in rows:
            lines.append("      %-7s %s \\" % (offset, parts[name + "_name"]))
        lines[-1] = lines[-1].rstrip(" \\")
        lines.append("")
    lines += [
        "",
        "Substitute another environment's name to flash a different board.",
        "",
        "-" * 70,
        "What flashing destroys",
        "-" * 70,
        "NVS holds touch calibration, player profiles and scores.",
        "",
        "Flashing the FOUR PARTS leaves NVS alone: nothing is written between",
        "0x9000 and 0xe000, where it lives.",
        "",
        "Flashing the MERGED image ERASES IT. The merged file is one",
        "contiguous blob starting at 0x0, so it necessarily covers the NVS",
        "region and writes 0xFF padding across it. Profiles, scores and the",
        "touch calibration are gone and the panel needs recalibrating on",
        "first boot. That is the right behaviour for installing onto a new",
        "board and the wrong one for updating a board somebody is using --",
        "use the four parts for an update. This file previously claimed both",
        "paths preserved NVS, which was true only of the parts.",
        "",
        "`esptool.py erase_flash` erases everything, always.",
        "",
        "-" * 70,
        "Verifying a download",
        "-" * 70,
        "  sha256sum -c SHA256SUMS.txt",
        "",
    ]
    return "\n".join(lines)


def pack(version, out_dir, built, strict, only=None):
    """Pack every product environment, or with `only` just that one.

    `only` is for a build that is not a release: a CI job that built one
    environment and wants to hand that one image to a tester, in the same
    four-parts-plus-merged shape a release ships, with the same FLASHING.txt.
    The release workflow never passes it -- a release missing a board is
    exactly what the "every product environment has to be built" refusal
    below exists to catch.
    """
    ini = read("platformio.ini")
    stock_boot_app0 = boot_app0()
    os.makedirs(out_dir, exist_ok=True)

    entries = []
    missing_blurb = []
    # A release is the product environments. `only` may also name an
    # experimental one: a CI run attaches it for testers, and that run is the
    # only place it is ever packed.
    kinds = env_kinds.FIRMWARE_KINDS if only else (env_kinds.PRODUCT,)
    for env, board in environments(ini, kinds):
        if only and env != only:
            continue
        env_dir = os.path.join(ROOT, ".pio", "build", env)
        if not os.path.isdir(env_dir):
            die("no build for [env:%s] at %s -- every product environment in "
                "platformio.ini has to be built before packing, or the "
                "release quietly ships without it. Build them with "
                "`pio run $(python tools/envs.py --product --pio-args)`."
                % (env, env_dir))

        label = "-".join(filter(None, ("braino", version, board, env)))
        parts = {}
        for name in PART_NAMES:
            source = (stock_boot_app0 if name == "boot_app0.bin"
                      else os.path.join(env_dir, name))
            if not os.path.exists(source):
                die("[env:%s] built without %s -- expected at %s"
                    % (env, name, source))
            target_name = "%s-%s" % (label, name)
            shutil.copyfile(source, os.path.join(out_dir, target_name))
            parts[name] = source
            parts[name + "_name"] = target_name

        chip, bootloader_offset = chip_of(parts["bootloader.bin"])
        parts["chip"] = chip
        parts["bootloader_offset"] = bootloader_offset
        parts["merged_name"] = "%s-merged.bin" % label
        merge(env, parts, os.path.join(out_dir, parts["merged_name"]),
              chip, bootloader_offset)

        if env_role(env, board) not in ENV_BLURBS:
            missing_blurb.append(env)
        entries.append((env, board, parts))

    if only and not entries:
        die("--only %s names no product or experimental environment in "
            "platformio.ini" % only)

    if missing_blurb and strict:
        die("no description in ENV_BLURBS for: %s -- a release that offers a "
            "firmware nobody can identify is worse than one that omits it"
            % ", ".join(missing_blurb))

    binaries = sorted(name for name in os.listdir(out_dir)
                      if name.endswith(".bin"))
    with open(os.path.join(out_dir, "SHA256SUMS.txt"), "w",
              encoding="utf-8", newline="\n") as handle:
        for name in binaries:
            handle.write("%s *%s\n" % (sha256(os.path.join(out_dir, name)), name))

    with open(os.path.join(out_dir, "FLASHING.txt"), "w",
              encoding="utf-8", newline="\n") as handle:
        handle.write(flashing_notes(version, built, entries))

    with open(os.path.join(out_dir, "NOTES.md"), "w",
              encoding="utf-8", newline="\n") as handle:
        handle.write(changelog_section(version) + "\n")

    # Refuses a library tools/third_party.py does not list, one with no
    # licence file, and anything the linker put in an image that is on no
    # list, so an image cannot go out with terms it does not carry.
    with open(os.path.join(out_dir, "THIRD-PARTY-LICENSES.txt"), "w",
              encoding="utf-8", newline="\n") as handle:
        handle.write(third_party.notices(
            version, [env for env, _, _ in entries]) + "\n")

    return entries, binaries


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--version", help="release version; defaults to "
                                          "BRAINO_VERSION")
    parser.add_argument("--out", default="dist", help="output directory")
    parser.add_argument("--built", default="a local build",
                        help="how the binaries were built, for FLASHING.txt")
    parser.add_argument("--strict", action="store_true",
                        help="fail if an environment has no description")
    parser.add_argument("--only", metavar="ENV",
                        help="pack this one product or experimental "
                             "environment rather than all of them -- for "
                             "handing a CI build to a tester, never for a "
                             "release")
    args = parser.parse_args()

    version = args.version or firmware_version()
    stated = firmware_version()
    if version != stated:
        die("asked to pack %s but include/AppVersion.h says %s -- the "
            "firmware's own version is the release's identity"
            % (version, stated))
    if "+" in version:
        die("%s carries a '+': the +device part is what an image adds when it "
            "reports itself, and a published version never has one" % version)

    out_dir = args.out if os.path.isabs(args.out) else os.path.join(ROOT, args.out)
    entries, binaries = pack(version, out_dir, args.built, args.strict,
                             args.only)

    print("Packed %s: %d environment(s), %d binaries -> %s"
          % (version, len(entries), len(binaries), out_dir))
    for env, board, parts in entries:
        size = os.path.getsize(os.path.join(out_dir, parts["merged_name"]))
        print("  %-9s %-10s %9s bytes merged"
              % (env, board or "(any board)", format(size, ",")))


if __name__ == "__main__":
    main()
