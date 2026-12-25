#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Every script that is run directly is executable in git.

WHY THIS FILE EXISTS. The Raspberry Pi Zero W's image could not be built on
GitHub: `.github/workflows/pi-image.yml` runs `host/<board>/build.sh` for both
boards, and the Zero W's build.sh, post-build.sh and post-image.sh had been
added from Windows at mode 100644 while the Zero 2 W's were 100755. A Windows
checkout does not see the bit, so nothing here showed the difference; the
runner refused with "Permission denied" before Buildroot started. Buildroot
copies an overlay's permissions into the image as they are, so a start-up
script at 100644 is one the console never runs.

The mode that counts is the one in git's index, because that is what a Linux
checkout gets. Set it with `git update-index --chmod=+x <path>`.

What must be 100755:

  - every tracked file under host/, tools/ or wasm/ whose first two bytes
    are `#!`
  - every file a workflow's `run:` step names in command position (the first
    word of a command, not an argument to sh, bash or python)
  - every script a Buildroot defconfig names as its post-build or post-image
    script, which Buildroot runs directly
  - every file in an image overlay's directories of programs (etc/init.d,
    etc/acpi, bin, sbin, usr/bin, usr/sbin), shebang or not

And none of them may start with a byte-order mark, the three bytes some
Windows editors put before a UTF-8 file's first line. Linux looks for `#!` in
the first two bytes, finds the mark, and has a shell run the file instead.
tools/gen_site.py was one, and this check passed over it for the same reason:
it did not begin with `#!`.
"""

import fnmatch
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

SHEBANG_DIRS = ("host/", "tools/", "wasm/")

OVERLAY_PROGRAM_DIRS = ("etc/init.d/", "etc/acpi/", "bin/", "sbin/", "usr/bin/", "usr/sbin/")

MARK = b"\xef\xbb\xbf"

EXECUTABLE = "100755"
SYMLINK = "120000"

# A path at the start of a command: the line's first word, or the first word
# after a pipe, a list operator, a subshell or `run:`, past any VAR=value.
COMMAND_PATH = re.compile(
    r"(?:^|\|\||&&|[|;(]|\$\(|\brun:)\s*"
    r"(?:[A-Za-z_][A-Za-z0-9_]*=(?:\"[^\"]*\"|'[^']*'|[^\s\"'$(]*)\s+)*"
    r"(?:\./)?((?:host|tools|wasm)/[^\s\"'|;&)<>]+)"
)

POST_SCRIPT = re.compile(r'^BR2_ROOTFS_POST_(?:BUILD|IMAGE)_SCRIPT="([^"]*)"', re.M)


def index_modes():
    """Each tracked path and the mode git's index holds for it."""
    out = subprocess.run(
        ["git", "ls-files", "-s", "-z"], cwd=ROOT, capture_output=True, check=True
    ).stdout
    modes = {}
    for entry in out.split(b"\0"):
        if not entry:
            continue
        meta, path = entry.split(b"\t", 1)
        modes[path.decode("utf-8")] = meta.split()[0].decode("ascii")
    return modes


def first_bytes(path):
    """The mark, if there is one, and the two bytes Linux looks at."""
    try:
        with open(os.path.join(ROOT, path), "rb") as f:
            return f.read(len(MARK) + 2)
    except OSError:
        return b""


def shebang_scripts(modes):
    for path, mode in modes.items():
        if (mode != SYMLINK and path.startswith(SHEBANG_DIRS)
                and first_bytes(path).removeprefix(MARK).startswith(b"#!")):
            yield path, "starts with #!"


def workflow_commands(modes):
    """Paths a workflow runs as a program; ${{ ... }} matches any one name."""
    wf_dir = ".github/workflows/"
    for wf in sorted(p for p in modes if p.startswith(wf_dir) and p.endswith((".yml", ".yaml"))):
        with open(os.path.join(ROOT, wf), encoding="utf-8") as f:
            lines = f.read().splitlines()
        for number, line in enumerate(lines, 1):
            if line.lstrip().startswith("#"):
                continue
            line = re.sub(r"\$\{\{[^}]*\}\}", "*", line)
            for match in COMMAND_PATH.finditer(line):
                pattern = match.group(1)
                if pattern.endswith("/"):
                    continue  # a directory named in a heredoc's prose
                where = "%s:%d runs it" % (wf, number)
                found = [p for p in modes if fnmatch.fnmatchcase(p, pattern)]
                if not found:
                    yield pattern, where + ", and git tracks no such file"
                for path in found:
                    yield path, where


def buildroot_post_scripts(modes):
    for defconfig in sorted(p for p in modes if p.endswith("_defconfig") and p.startswith("host/")):
        tree = os.path.dirname(os.path.dirname(defconfig))  # host/<device>
        with open(os.path.join(ROOT, defconfig), encoding="utf-8") as f:
            text = f.read()
        for value in POST_SCRIPT.findall(text):
            for script in value.split():
                path = re.sub(r"^\$\(BR2_EXTERNAL_[A-Z0-9_]+_PATH\)", tree, script)
                path = os.path.normpath(path).replace(os.sep, "/")
                if path not in modes:
                    yield path, "%s names it, and git tracks no such file" % defconfig
                else:
                    yield path, "%s runs it" % defconfig


def overlay_programs(modes):
    for path, mode in modes.items():
        if mode == SYMLINK or "/board/overlay/" not in path:
            continue
        inside = path.split("/board/overlay/", 1)[1]
        if inside.startswith(OVERLAY_PROGRAM_DIRS):
            yield path, "is a program in an image overlay"


def main():
    modes = index_modes()
    reasons = {}
    missing = []
    for source in (shebang_scripts, workflow_commands, buildroot_post_scripts, overlay_programs):
        for path, why in source(modes):
            if path not in modes:
                missing.append((path, why))
            else:
                reasons.setdefault(path, why)

    wrong = sorted((p, w) for p, w in reasons.items() if modes[p] != EXECUTABLE)
    marked = sorted(p for p in reasons if first_bytes(p).startswith(MARK))
    for path, why in missing:
        print("check_scripts: %s -- %s" % (path, why))
    for path, why in wrong:
        print("check_scripts: %s is %s in git, not %s (%s)" % (path, modes[path], EXECUTABLE, why))
    for path in marked:
        print("check_scripts: %s starts with a byte-order mark, so Linux does not see its #!; "
              "save it as UTF-8 without one" % path)
    if wrong:
        print("\nFix: git update-index --chmod=+x " + " ".join(p for p, _ in wrong))
    if missing or wrong or marked:
        return 1
    print("check_scripts: %d scripts, every one executable in git and none behind a byte-order mark"
          % len(reasons))
    return 0


if __name__ == "__main__":
    sys.exit(main())
