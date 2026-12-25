# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Every whole-device Linux image of one processor family builds the same
Braino program.

Each image is a Buildroot external tree of its own under host/ (host/rg40xxv/,
host/rpizero2w/), built beside host/buildroot/, which holds Braino's packages.
What makes the program the same is the block of lines each defconfig marks

    # --- The Braino program: identical in every aarch64 image ---
    ...
    # --- end of the Braino program ---

-- the architecture, the core, the optimisation, the C library, the kernel
headers and the package itself. This check holds that block equal across
every image of an architecture, and that every image's build.sh builds with
host/buildroot/ as well as its own tree. A board that needs a different
toolchain is a different processor family, and says so in its own block
under its own BR2_ architecture.

    python tools/check_linux_images.py
"""

import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BEGIN = re.compile(r"^# --- The Braino program: identical in every (\w+) image")
END = re.compile(r"^# --- end of the Braino program")


def block(path):
    """(architecture, [setting lines]) of one defconfig's marked block."""
    arch, lines, inside = None, [], False
    with open(path, encoding="utf-8") as handle:
        for line in handle:
            line = line.rstrip("\n")
            m = BEGIN.match(line)
            if m:
                arch, inside = m.group(1), True
                continue
            if inside and END.match(line):
                return arch, lines
            if inside and line and not line.startswith("#"):
                lines.append(line)
    return None, None


def main():
    problems = []
    images = {}
    for path in sorted(glob.glob(os.path.join(ROOT, "host", "*", "configs", "*_defconfig"))):
        rel = os.path.relpath(path, ROOT).replace(os.sep, "/")
        arch, lines = block(path)
        if arch is None:
            problems.append("%s has no \"The Braino program\" block" % rel)
            continue
        if "BR2_PACKAGE_BRAINO=y" not in lines:
            problems.append("%s: BR2_PACKAGE_BRAINO=y belongs in the block" % rel)
        if not any(l == "BR2_%s=y" % arch for l in lines):
            problems.append("%s: the block says %s but does not set BR2_%s=y"
                            % (rel, arch, arch))
        images.setdefault(arch, []).append((rel, lines))
        board = os.path.dirname(os.path.dirname(path))
        build = os.path.join(board, "build.sh")
        if not os.path.exists(build):
            problems.append("%s has no build.sh beside it" % rel)
        else:
            with open(build, encoding="utf-8") as handle:
                text = handle.read()
            if 'BR2_EXTERNAL="$HERE/../buildroot:$HERE"' not in text:
                problems.append("%s does not build with host/buildroot/ and its "
                                "own tree (BR2_EXTERNAL=\"$HERE/../buildroot:$HERE\")"
                                % os.path.relpath(build, ROOT).replace(os.sep, "/"))
    for arch, found in sorted(images.items()):
        first_rel, first = found[0]
        for rel, lines in found[1:]:
            if lines != first:
                problems.append(
                    "%s and %s build different Braino programs for %s:\n"
                    "      %s\n      %s"
                    % (first_rel, rel, arch, " ".join(first), " ".join(lines)))
    if problems:
        print("check_linux_images: %d problem(s)" % len(problems))
        for problem in problems:
            print("  - " + problem)
        return 1
    print("check_linux_images: OK -- %s"
          % "; ".join("%s: %d image(s)" % (a, len(f)) for a, f in sorted(images.items())))
    return 0


if __name__ == "__main__":
    sys.exit(main())
