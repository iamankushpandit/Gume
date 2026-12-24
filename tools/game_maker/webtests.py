# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""test/host/, built with Emscripten and run under Node.

CI runs every host test with g++ (tools/run_host_tests.py). A maker's computer
has no g++ -- the game maker installs no system compiler -- so this builds
each test from the same line in its own header, with em++ in g++'s place, and
runs the result under emsdk's Node. Same sources, same flags, same asserts;
only the compiler and the machine that runs it differ, and CI still runs the
g++ build on the pull request.
"""

import shlex
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE.parent))

import local                 # noqa: E402
import run_host_tests as rht  # noqa: E402

# The few flags a test needs to run under Node as it runs on Linux: files
# reach the real disk, memory grows, and exit() is the exit code.
EM_FLAGS = ["-sNODERAWFS=1", "-sALLOW_MEMORY_GROWTH=1", "-sSTACK_SIZE=8MB",
            "-sEXIT_RUNTIME=1", "-sENVIRONMENT=node"]


def _one(test, tmp):
    cmd = rht.build_command(test)
    if cmd is None:
        return test.stem, False, "its header states no g++ build line"
    out = Path(tmp) / (test.stem + ".js")
    args = list(cmd)
    if "-o" in args:
        i = args.index("-o")
        del args[i:i + 2]
    em = local.which("em++.bat" if local.IS_WINDOWS else "em++") or "em++"
    argv = [em] + args[1:] + EM_FLAGS + ["-o", str(out)]
    code, text = local.run(argv, lambda _l: None, quiet=True)
    if code != 0:
        return test.stem, False, "did not build:\n" + text[-3000:]
    code, text = local.run([str(local.node()), str(out)], lambda _l: None, quiet=True, timeout=600)
    return test.stem, code == 0, text[-3000:]


def run_all(log, names=None):
    tests = sorted(rht.TEST_DIR.glob("*_test.cpp"))
    if names:
        tests = [t for t in tests if t.stem in names]
    results, start = [], time.time()
    with tempfile.TemporaryDirectory(prefix="braino-tests-", dir=str(local.WORK)) as tmp:
        with ThreadPoolExecutor(max_workers=max(1, (local.machine()["cpus"] or 2) // 2)) as pool:
            for name, ok, text in pool.map(lambda t: _one(t, tmp), tests):
                log("%-34s %s" % (name, "passed" if ok else "FAILED"))
                if not ok:
                    log(text)
                results.append((name, ok, text))
    failed = [r for r in results if not r[1]]
    log("%d of %d tests passed in %.0f s" % (len(results) - len(failed), len(results),
                                             time.time() - start))
    return not failed, results


if __name__ == "__main__":
    ok, _ = run_all(print, sys.argv[1:] or None)
    sys.exit(0 if ok else 1)
