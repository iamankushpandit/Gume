# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Every test of the game maker, one after another:

    python tools/game_maker/run_tests.py [--all] [test_walls.py ...]

Found by name (test_*.py), so a new one runs from the commit that adds it. A
test passes over what this computer has no compiler or Node for and says so;
with --all that is a failure, which is how card-games.yml runs them. Named, only
those are run: game-maker-installer.yml runs the ones that compile, with the
compiler the maker installs.
"""

import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent


def main():
    everything, bad = "--all" in sys.argv, []
    tests = sorted(HERE.glob("test_*.py"))
    named = [a for a in sys.argv[1:] if not a.startswith("--")]
    if set(named) - {t.name for t in tests}:
        sys.exit("no such test: %s" % ", ".join(sorted(set(named) - {t.name for t in tests})))
    tests = [t for t in tests if not named or t.name in named]
    for path in tests:
        print("== %s" % path.name, flush=True)
        proc = subprocess.Popen([sys.executable, "-u", str(path)], stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace")
        skipped = False
        for line in proc.stdout:
            print(line, end="", flush=True)
            skipped = skipped or line.startswith("skipped")
        if proc.wait() != 0 or (everything and skipped):
            bad.append(path.name)
    print("%d test files, %s" % (len(tests), "failed: " + ", ".join(bad) if bad else "all passed"))
    return 1 if bad or not tests else 0


if __name__ == "__main__":
    sys.exit(main())
