# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Hold every job a pull request may skip to being started by what it runs.

ci.yml builds, walks and packs only what a change reaches: tools/envs.py says
what that is, from the list of changed files, and the two card workflows
start by their own `paths:`. A script such a job runs that no list names is a
hole. A change that breaks only that script leaves the job skipped, `verify`
takes a skip for a pass, and the break is first seen on the push to dev, after
the merge (issue 88: the emulator's walk, the test of About's words and the
patch every card game's runtime is given were all outside).

So this takes every job that may be skipped and follows what its steps name:
the scripts, what they import and the files their code names, the scripts
platformio.ini runs before a build, what the PC build's CMake files run, and
the headers src/ takes from outside itself. Each file found, changed alone,
must start the job -- asked of tools/envs.py and tools/card_inputs.py, as CI
asks them. The one list kept here is EXCEPT: the few files that need not, each
with the reason.

What it cannot see is a file a script reaches without naming it: one it finds
by listing a folder, or whose name it puts together as it runs. Of those it
knows one: the driver walk_test.py loads for `--on esp32`, read from the step
that says so. Two kinds it
sees and leaves alone: a checker (tools/check_*.py) that a script imports,
because the plan job runs every one of them on every pull request, and
Markdown, because no job runs it.

It also holds every workflow to actions that run on a Node.js GitHub still
has (ACTIONS): one that GitHub stops running stops every job that uses it.
And a change to what every console stands on, its radios and what plays a game
from a card, starts everything that could show it broken (PLATFORM): by hand,
because no step names those files, and because a board or an image that is
left out is skipped, and a skip counts as a pass.
And no run but a push to main or dev may save the toolchains or the compiled
objects: a pull request's copy is one only it can read, and at a gigabyte each
they push out the ones every run reads.

    python tools/check_ci_inputs.py
    python tools/check_ci_inputs.py --list     # what each job runs, and why
"""

import ast
import functools
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import card_inputs                                    # noqa: E402
import choose_tests                                   # noqa: E402
import envs                                           # noqa: E402
import game_libs                                      # noqa: E402
import repo_files                                     # noqa: E402
from check_release_gate import jobs, strip_comments   # noqa: E402

ROOT = envs.ROOT
CI = ".github/workflows/ci.yml"

# Every action a workflow may use, and the first major version of it that runs
# on Node 24: read each one's action.yml, `runs.using`. Node 20, which the
# versions before these ran on, is on its way out of GitHub's runners.
# upload-pages-artifact runs no Node itself; that is the first version whose
# own upload-artifact does.
ACTIONS = {
    "actions/cache": 5,
    "actions/checkout": 5,
    "actions/configure-pages": 6,
    "actions/deploy-pages": 5,
    "actions/download-artifact": 7,
    "actions/setup-python": 6,
    "actions/upload-artifact": 6,
    "actions/upload-pages-artifact": 5,
}

# What a job runs and need not be started by: (the job's switch, the file).
# A switch is one of plan's outputs, or a card workflow.
EXCEPT = {
    ("walk", "tools/run_host_tests.py"):
        "the host job runs every host test on every pull request",
    ("host", "tools/game_libs.py"):
        "run by a PC build that leaves games out, and no job makes one",
    ("walk", "tools/game_libs.py"):
        "run by a PC build that leaves games out, and no job makes one",
    ("card-image", "tools/game_libs.py"):
        "run by a build that leaves games out, and no card image does",
    ("pi-image", "tools/game_libs.py"):
        "run by a build that leaves games out, and no card image does",
    ("card-image", "test/host/sign_check.cpp"):
        "built by a PC test build, which no card image is",
    ("pi-image", "test/host/sign_check.cpp"):
        "built by a PC test build, which no card image is",
    ("card-image", "tools/card_notes.py"):
        "words a release's notes, once the image is built",
    ("pi-image", "tools/card_notes.py"):
        "words a release's notes, once the images are built and booted",
    ("pi-image", ".github/workflows/card-update.yml"):
        "ci.yml's card-update job runs it on every pull request",
    ("pi-image", "tools/driver.py"):
        "the walk runs driver_pi.py over it (pi_crash_test.py) on every change to it",
    ("qemu", "host/CMakeLists.txt"):
        "read for the games a Linux image leaves out, and the ESP32's driver asks about the boards",
}

# What must be started by a change to the platform, one file at a time, in a
# pull request. Some of these files are not there yet or will go: the rule is
# about the place, so that a new file in it is covered from its first day.
#   boards   every board's build, so the emulator too
#   linux    the PC build with its host tests, both walks and Android
#   cards    the RG40XX V's image and both Raspberry Pi's
PLATFORM = (
    ("what plays a game from a card", "boards linux cards",
     ("src/vm/Rv32.cpp", "src/vm/Pages.h", "src/vm/Window.h", "src/wasm/CardCalls.cpp",
      "src/wasm/WasmApp.cpp", "src/wasm/WasmDraw.cpp", "src/engine/AppRuntimeWasm.cpp",
      "wasm/braino.h")),
    ("the radios and sleep", "boards linux cards",
     ("src/hal/BleBeacon.cpp", "src/hal/BleScanner.h", "src/hal/BoardNetwork.cpp",
      "src/hal/BoardRadioDuty.cpp", "src/hal/SleepPower.h", "src/hal/RadioRest.h",
      "src/hal/WifiAway.h", "src/hal/JoinAgain.h", "include/BoardProfile.h")),
    ("the boards' own half", "boards",
     ("src/hal/SleepPowerEsp32.cpp", "src/wasm/WasmFilesEsp32.cpp",
      "src/wasm/WasmStackEsp32.cpp", "partitions.csv")),
    ("the libraries and the flags", "boards linux", ("platformio.ini",)),
    ("Linux's and Android's half", "linux cards",
     ("host/src/HostSleepPower.cpp", "host/cmake/BrainoSources.cmake")),
    ("the card games and what packs them", "linux",
     ("tools/pack_card_games.py", "wasm/tapsquare/tapsquare.c", "wasm/likho/likho.c")),
)

# Tools whose code names files to say something about them, not to read them.
LISTS = ("tools/envs.py", "tools/card_inputs.py", "tools/third_party.py")

FILES = set(repo_files.tracked(ROOT))
# The files at the top of the repository that a build reads: platformio.ini,
# the partition tables, LICENSE.
AT_THE_TOP = [path for path in FILES if re.fullmatch(r"[A-Za-z]\w*(\.(?!md$)\w+)?", path)]
NAMED = re.compile(r"(?<![\w.-])(?:\.github|tools|wasm|host|include|src|test)/[\w./+-]*\w"
                   r"|(?<![\w./-])(?:%s)(?![\w./-])" % "|".join(map(re.escape, AT_THE_TOP)))
BARE = re.compile(r"(?<![\w./+-])[\w-]+\.(?:py|sh)\b")
# Words a step prints: a file named in them is not run.
PRINTED = re.compile(r'\becho "(?:[^"\\$]|\\.|\$(?!\())*"')
SCRIPTS = {}              # a script's bare name: where it is
for _path in FILES:
    if _path.startswith(("tools/", "wasm/")):
        SCRIPTS.setdefault(_path.rsplit("/", 1)[1], []).append(_path)


@functools.lru_cache(maxsize=None)
def read(path):
    with open(os.path.join(ROOT, path), encoding="utf-8", errors="replace") as handle:
        return handle.read().replace("\r\n", "\n")


def is_checker(path):
    return re.fullmatch(r"tools/check_\w+\.py", path) is not None


def in_text(text):
    """The files a workflow, a shell script or a CMake file names: by their
    path, or a script by its name alone where only one is called that."""
    text = PRINTED.sub("echo", strip_comments(text)).replace("\\", "/")
    found = {name for name in NAMED.findall(text) if name in FILES}
    return found | {SCRIPTS[name][0] for name in BARE.findall(text)
                    if len(SCRIPTS.get(name, ())) == 1}


def strings(tree):
    """The paths a Python file spells: whole strings, and strings put
    together with os.path.join() or a Path's `/`."""
    def text(node):
        return node.value if isinstance(node, ast.Constant) and isinstance(node.value, str) else None

    for node in ast.walk(tree):
        parts = []
        if text(node):
            parts = [text(node)]
        elif isinstance(node, ast.Call) and getattr(node.func, "attr", "") == "join":
            parts = [text(arg) for arg in node.args]
        elif isinstance(node, ast.BinOp) and isinstance(node.op, ast.Div):
            while isinstance(node, ast.BinOp) and isinstance(node.op, ast.Div):
                parts.insert(0, text(node.right))
                node = node.left
        yield "/".join(part for part in parts if part and part != "..")


@functools.lru_cache(maxsize=None)
def in_python(path):
    here, tree, found = os.path.dirname(path), ast.parse(read(path)), set()
    for node in ast.walk(tree):
        if isinstance(node, ast.Import):
            modules = [name.name for name in node.names]
        elif isinstance(node, ast.ImportFrom) and node.module:
            modules = [node.module]
        else:
            continue
        for module in modules:
            # Beside it, in tools/, or wherever the one script of that name is.
            places = ["%s/%s.py" % (here, module), "tools/%s.py" % module]
            named = SCRIPTS.get(module + ".py", ())
            places = [p for p in places if p in FILES] or (named if len(named) == 1 else [])
            found |= {p for p in places[:1] if not is_checker(p)}
    if path not in LISTS and not is_checker(path):
        for name in strings(tree):
            found |= {c for c in (name, here + "/" + name)
                      if c in FILES and ("/" in c or c in AT_THE_TOP)}
    return found - {path}


def follow(start, switch):
    """{file: what names it}, from the files a job's steps name. What a file
    in EXCEPT names is excepted with it, and Markdown is left out."""
    found, todo = {}, [(path, "its steps") for path in sorted(start)]
    while todo:
        path, by = todo.pop()
        if path in found:
            continue
        if path.endswith(".md"):
            continue
        found[path] = by
        if (switch, path) in EXCEPT:
            names = ()
        elif path.endswith(".py"):
            names = in_python(path)
        elif path.endswith((".sh", ".ps1", ".cmake", "/CMakeLists.txt")):
            names = in_text(read(path))
        else:
            names = ()
        todo += [(name, path) for name in sorted(names) if name not in found]
    return found


@functools.lru_cache(maxsize=None)
def outside_headers():
    """The headers src/, include/ and host/src/ take from anywhere else."""
    found = set()
    for path in FILES:
        if path.startswith(("src/", "include/", "host/src/")) and path.endswith((".h", ".cpp")):
            for name in re.findall(r'^\s*#\s*include\s+"(\.\./[^"]+)"', read(path), re.M):
                target = os.path.normpath(os.path.join(os.path.dirname(path), name)).replace(os.sep, "/")
                if target in FILES and not target.startswith(("src/", "include/", "host/")):
                    found.add(target)
    return found


def drivers(text):
    """The drivers these steps play the shared tests through: walk_test.py
    loads one by a name it puts together from `--on`, where following what it
    names cannot see it."""
    said = strip_comments(text)
    for path in in_text(text):
        if path.endswith(".sh"):
            said += "\n" + strip_comments(read(path))
    return {"tools/driver_%s.py" % platform for platform in re.findall(r"--on[ =](\w+)", said)}


def runs(text, switch):
    """What these steps run, with what a build brings along. A card image
    runs the PC build's CMake files through Buildroot."""
    start = in_text(text) | drivers(text)
    if re.search(r"\bpio run\b", text):
        start |= set(re.findall(r"^\s+(?:pre|post):(\S+)", read("platformio.ini"), re.M))
    if switch in CARDS or re.search(r"\bcmake -S host\b", text):
        start |= {"host/CMakeLists.txt"} | outside_headers()
        start |= {os.path.relpath(p, ROOT).replace(os.sep, "/")
                  for p in glob.glob(os.path.join(ROOT, "host", "cmake", "*.cmake"))}
    return follow(start, switch)


@functools.lru_cache(maxsize=None)
def environments(path):
    return tuple(envs.for_changes([path]))


KINDS = envs.classify()
LIBRARIES = game_libs.libraries()
# Each of plan's outputs a job may wait on, and what makes it say yes.
SWITCHES = {
    "envs": lambda path: bool(environments(path)),
    "qemu": lambda path: any(KINDS[env] in envs.FIRMWARE_KINDS for env in environments(path)),
    "host": lambda path: envs.reaches_host([path]),
    "walk": lambda path: choose_tests.walk([path], LIBRARIES)[0] != choose_tests.NOTHING,
    "gamemaker": lambda path: envs.reaches_game_maker([path]),
}
CARDS = {
    "card-image": lambda path: card_inputs.matches(card_inputs.TRIGGER_PATHS, path),
    "pi-image": lambda path: card_inputs.matches(card_inputs.PI_TRIGGER_PATHS, path),
}


def skippable():
    """[(job, its switch, what it runs)] for every job of ci.yml that plan may
    leave out, whole or some of its steps, and the two card workflows; and
    what of the workflows this cannot read, in words."""
    found, unread = [], []
    for name, block in jobs(strip_comments(read(CI))).items():
        steps = re.split(r"(?m)^(?=      - )", block)
        head = steps[0]                    # the job itself; its steps follow
        whole = re.search(r"^    if:.*\bneeds\.plan\.outputs\.(\w+)", head, re.M)
        by_switch = {}
        if whole:
            by_switch[whole.group(1)] = block
        else:
            for step in steps[1:]:
                one = re.search(r"\bif:.*\bneeds\.plan\.outputs\.(\w+)", step)
                if one:
                    by_switch[one.group(1)] = by_switch.get(one.group(1), "") + step
        for switch in sorted(set(re.findall(r"\bneeds\.plan\.outputs\.(\w+)", block)) - set(by_switch)):
            unread.append("ci.yml's %s uses plan's output %s, but not in an if: of one line, so what "
                          "it is skipped by is not known" % (name, switch))
        if name == "verify":               # it reads the answers; it is never left out by one
            unread = [u for u in unread if not u.startswith("ci.yml's verify uses")]
        called = re.search(r"^    uses: \./(\S+)", head, re.M)
        for switch, text in by_switch.items():
            found.append((name, switch, dict(
                runs(read(called.group(1)) if called else text, switch),
                **{called.group(1) if called else CI: "it is written there"})))
    for name in CARDS:
        path = ".github/workflows/%s.yml" % name
        text = re.sub(r"(?ms)^on:\n.*?(?=^\S)", "", read(path))
        found.append((name, name, dict(runs(text, name), **{path: "it is written there"})))
    for path in sorted(FILES):
        if (path.startswith(".github/workflows/") and os.path.basename(path)[:-4] not in CARDS
                and re.search(r"^\s+paths(-ignore)?:", strip_comments(read(path)), re.M)):
            unread.append("%s starts by paths of its own, which CARDS here does not know" % path)
    return found, unread


def old_actions():
    """What is wrong with the actions the workflows use."""
    problems = []
    for path in sorted(FILES):
        if not path.startswith(".github/workflows/"):
            continue
        for used in re.findall(r"^\s*(?:- )?uses:\s*([^\s#]+)", read(path), re.M):
            if used.startswith("./"):
                continue
            action = re.fullmatch(r"([\w-]+/[\w-]+)(?:/[\w/-]+)?@v(\d+)", used)
            first = ACTIONS.get(action.group(1)) if action else None
            if first is None:
                problems.append("%s uses %s, which ACTIONS here does not know: say from which "
                                "version it runs on Node 24" % (path, used))
            elif int(action.group(2)) < first:
                problems.append("%s uses %s, which runs on a Node.js GitHub is taking away; "
                                "v%d is the first on Node 24" % (path, used, first))
    return problems


# What only a push to main or dev may save: the paths, and the condition that
# says so. pages.yml runs on main and nowhere else, which its triggers say.
BIG_CACHES = ("~/.platformio", ".pio/build_cache")
PUSHED = ("github.event_name == 'push' && "
          "(github.ref == 'refs/heads/main' || github.ref == 'refs/heads/dev')")
MAIN_ONLY = ".github/workflows/pages.yml"


def saved_caches(texts):
    """The steps that could save a large cache from a pull request.

    texts is {path: the workflow}. actions/cache saves as its job ends, and
    actions/cache/save where it stands; actions/cache/restore never does.
    """
    problems = []
    for path, text in sorted(texts.items()):
        if path == MAIN_ONLY:
            if not re.search(r"^on:\n  push:\n    branches: \[main\]\n  workflow_dispatch:\n\n",
                             strip_comments(text), re.M):
                problems.append("%s saves the toolchains, and no longer runs on main alone" % path)
            continue
        for step in re.split(r"^(?=      - )", strip_comments(text), flags=re.M):
            if not re.search(r"uses:\s*actions/cache(?:/save)?@", step):
                continue
            big = [each for each in BIG_CACHES if each in step]
            when = re.search(r"^        if: (.*)$", step, re.M)
            when = when.group(1).strip() if when else ""
            only = when == PUSHED or when.endswith(" && " + PUSHED)
            if big and (not only or "||" in when[:-len(PUSHED)]):
                name = re.search(r"name: (.*)", step)
                problems.append("%s, step '%s', may save %s from a pull request: only a push to main "
                                "or dev may" % (path, name.group(1) if name else "?", " and ".join(big)))
    return problems


def platform():
    """What a change to one file of PLATFORM leaves out and must not."""
    boards = [env for env, kind in KINDS.items() if kind in envs.FIRMWARE_KINDS]
    starts = {
        "boards": (("every board", lambda path: sorted(environments(path)) == sorted(boards)),
                   ("the emulator", SWITCHES["qemu"])),
        "linux": (("the PC build and Android", SWITCHES["host"]),
                  ("both walks, whole",
                   lambda path: choose_tests.walk([path], LIBRARIES)[0] == choose_tests.ALL)),
        "cards": (("the RG40XX V's image",
                   lambda path: card_inputs.matches(card_inputs.PULL_REQUEST_PATHS, path)),
                  ("the Raspberry Pi's images",
                   lambda path: card_inputs.matches(card_inputs.PI_PULL_REQUEST_PATHS, path))),
    }
    return ["a pull request with %s alone (%s) does not start %s" % (path, what, name)
            for what, wanted, paths in PLATFORM for path in paths
            for kind in wanted.split() for name, asks in starts[kind] if not asks(path)]


def main():
    used, count = set(), 0
    table, problems = skippable()
    problems += platform()
    problems += old_actions()
    problems += saved_caches({path: read(path) for path in FILES
                              if path.startswith(".github/workflows/")})
    for job, switch, files in table:
        problems += ["%s plays the tests through %s, which is not there" % (job, path)
                     for path in sorted(files) if path not in FILES]
        starts = SWITCHES.get(switch) or CARDS.get(switch)
        if starts is None:
            problems.append("ci.yml's %s waits on plan's output %s, which SWITCHES here does not know"
                            % (job, switch))
            continue
        for path, by in sorted(files.items()):
            count += 1
            if starts(path):
                continue
            if (switch, path) in EXCEPT:
                used.add((switch, path))
                continue
            problems.append("%s runs %s (%s), and a change to that file alone does not start it"
                            % (job, path, by if by.startswith("it is") else "named by " + by))
    for switch, path in sorted(set(EXCEPT) - used):
        problems.append("EXCEPT says %s need not start %s, which it is not asked to" % (path, switch))

    if "--list" in sys.argv[1:]:
        for job, switch, files in table:
            print("%s (%s)" % (job, switch))
            for path, by in sorted(files.items()):
                print("  %-46s %s" % (path, EXCEPT.get((switch, path)) or by))
    if problems:
        print("check_ci_inputs: %d problem(s)" % len(problems))
        for problem in problems:
            print("  - " + problem)
        print("  The lists are BOARD_JOBS, HOST_BUILD, WALK_INPUTS, HOST_JOBS and GAME_MAKER in "
              "tools/envs.py,\n  and TRIGGER_PATHS and PI_TRIGGER_PATHS in tools/card_inputs.py.")
        return 1
    print("check_ci_inputs: each of the %d files %d jobs run starts its job, or says why it need not."
          % (count, len(table)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
