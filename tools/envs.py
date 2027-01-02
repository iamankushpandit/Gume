#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Which PlatformIO environments are the product, and which are bench tools.

`platformio.ini` declares one product environment per supported board and
rather more besides. The rest are hardware probes -- bringup, batdiag, audiodiag,
wifidiag, s3diag, diag4, diag32p and their per-board copies -- and they exist to
be flashed at a board on a desk when something is wrong with it. Nobody
downloads one from the installer, and nobody wants one in a release.

Every workflow used to name its own list. Three lists, hand-kept, and they had
already drifted: ci.yml and pages.yml both built eighteen environments and
neither of them built `audiodiag`, `diag32p` or `audiodiag_e32r32p`, which had
been added months earlier -- exactly the "an environment nobody builds is an
environment that is already broken and has not been told yet" failure pages.yml
warns about in its own comment. release.yml derived its list and so published
fourteen diagnostic images per release that nothing pointed at.

So the list lives in `platformio.ini`, beside the environments, as
`custom_env_kind`. Every environment must declare one -- an unclassified
environment is an error rather than a default, because the failure of a default
is silent in whichever direction it guesses.

There are three kinds:

- `product` -- Braino! for a board people can install. CI builds it and
  attaches its image to the run; a release, the web installer and the update
  manifest carry it.
- `experimental` -- Braino! for a board that is not offered yet. CI builds it
  exactly as it builds a product and attaches its image to the run, so a
  tester holding the board can flash it; nothing public carries it -- no
  release, no installer, no `latest.txt`. Its build flags carry
  `-D GUME_EXPERIMENTAL=1` and nothing else may: that is what the firmware
  knows of it, and classify() refuses the one without the other. Publishing
  it is changing the word to `product` and dropping the flag.
- `diagnostic` -- for the bench: a hardware probe, or the console for the
  emulator. No workflow builds one, except that esp32-qemu.yml builds `qemu`
  and `qemu_cards` for itself. Whoever needs a probe builds it (README, "Diagnostics").

    python tools/envs.py --product              app app_e32r32p ...
    python tools/envs.py --product --pio-args   -e app -e app_e32r32p ...
    python tools/envs.py --experimental
    python tools/envs.py --diagnostic
    python tools/envs.py --all
    python tools/envs.py --for-changes file [file ...]
    python tools/envs.py --for-changes --reaches-host file [file ...]
    python tools/envs.py --for-changes --reaches-game-maker file [file ...]

`--for-changes` is what CI asks: given the paths a push or a pull request
touched, which environments actually need building? The product side answers
conservatively -- `app` for any firmware source, every board for
platformio.ini, the shared board contract or src/hal/ -- except that one
board's own header, include/boards/<id>.h, builds only the environments whose
board section names it. host/ and test/ build no board at all: nothing under
them is in a board's image. It never answers with a diagnostic environment
(the owner's decision of 25 December 2026): a change to platformio.ini built
twelve probes nobody downloaded. A probe's own source, which its
`build_src_filter` names, builds nothing, because no image CI makes has it.

`--for-changes --reaches-host` answers the same question for the PC build of
host/: true or false. `--reaches-game-maker` answers it for the game maker's
two installers (game-maker-installer.yml): the game maker's own files, the
tools and the firmware's headers they read, the two checks they run in an
installed copy, the licence texts they carry, the version they are named by
and the icon the FydeOS installer puts in the launcher.

A change to what a job itself runs -- a script its steps name, what that
script uses, the workflow it is written in -- starts that job as well
(BOARD_JOBS, WALK_INPUTS, HOST_JOBS, GAME_MAKER). A job left out is skipped,
and `verify` takes a skip for a pass, so a pull request that broke only the
emulator's walk used to merge and be found on the push to dev.
tools/check_ci_inputs.py follows the steps of every such job and fails on a
file these lists do not name.
"""

import argparse
import io
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import card_inputs  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

PRODUCT = "product"
EXPERIMENTAL = "experimental"
DIAGNOSTIC = "diagnostic"
KINDS = (PRODUCT, EXPERIMENTAL, DIAGNOSTIC)
# The kinds that are Braino! for a board: built like the product on every
# push, and attached to the CI run for testers. Only PRODUCT is published.
FIRMWARE_KINDS = (PRODUCT, EXPERIMENTAL)
EXPERIMENTAL_FLAG = re.compile(r"-D\s*GUME_EXPERIMENTAL\s*=\s*1\b")

# A change to any of these changes every board's build, so every product
# environment is rebuilt rather than reasoned about. `src/hal/` is here because
# it is where the board profile is consumed; `include/boards/` because it is
# where the board is described. What plays a game from a card is here too: it
# runs in the memory the board has left, which is another amount on each, and
# two boards have another processor. partitions.csv is every board's flash.
PRODUCT_WIDE = (
    "platformio.ini",
    "partitions.csv",
    "include/BoardProfile.h",
    "include/BoardConfig.h",
    "src/hal/",
    "src/vm/",
    "src/wasm/",
    "src/engine/AppRuntimeWasm",
    "wasm/braino.h",
)

# The reference product environment. A change under src/ or include/ that is
# not board-wide still has to compile, and compiling it once is what a pull
# request needs; the other six boards differ only in flags and are covered on
# the push to dev.
REFERENCE_ENV = "app"

# A board's own profile header, include/boards/<id>.h, is compiled by the
# environments whose [board_*] section names it in GUME_BOARD_HEADER, and by
# nothing else: BoardConfig.h includes exactly that one. So a change to one
# board's header builds that board, not all of them.
BOARD_HEADERS = "include/boards/"

# Paths that are not ESP32 firmware source. host/ adapts to src/, never the
# reverse, so nothing under it reaches a board's image; test/host/ is built by
# g++ on the runner. Neither builds `app` to prove it still compiles.
NOT_FIRMWARE = re.compile(r"^(docs/|cases/|site/|tools/|host/|test/|\.github/|LICENSE$)")

# What the PC build (host/, ci.yml's `host` job) is compiled from: Braino's
# source, the host's own, the product mark it embeds, the change it makes to
# wasm3 for games from a card and the library versions platformio.ini pins.
# Not the card image's Buildroot tree, not the muOS packer, not Markdown.
HOST_BUILD = ("src/", "include/", "lib/", "host/", "tools/braino-badge.svg",
              "tools/wasm3_patch.py", "platformio.ini")
NOT_HOST_BUILD = ("host/rg40xxv/", "host/muos/", "host/rpizero2w/", "host/rpizerow/",
                  "host/buildroot/", "host/web/", "host/card-update/")
# What is known to be no part of the PC build, beside those and what only an
# ESP32 compiles. A path nobody has said anything about reaches it.
NOT_PC = re.compile(r"^(docs|site|cases|data|test|lang|tools|wasm|\.github|\.vscode|\.claude)/"
                    r"|^partitions\w*\.csv$|^\.git(attributes|ignore)$|^LICENSE$")
# What the walks (walk.yml) run with besides the PC build itself: the two
# that walk, those that turn About's pages, play the quizzes, try what a phone may do and
# set every variable a test sets, the workflow that runs them, all of wasm/ --
# the card games the card-games walk opens, packed as a release packs them,
# and the checks run after it on games made for them, which try the bench tool
# and the mask it puts over its logs as well -- and what packs them. A change to any of them walks again: otherwise a
# broken walk is first seen on a release tag.
WALK_INPUTS = ("tools/pc_tests.py", "tools/walk_test.py", "tools/walk_consoles_test.py",
               "tools/driver.py", "tools/driver_pc.py", "tools/walk_parts.py",
               "tools/about_fit_test.py", "tools/quiz_fit_test.py",
               "tools/phone_guard_test.py", "tools/test_switches_test.py",
               "tools/pi_crash_test.py", "tools/driver_pi.py",
               ".github/workflows/walk.yml",
               "wasm/", "tools/pack_card_games.py", "tools/game_maker/card.py", "tools/game_maker/local.py",
               "tools/wasm_depth.py", "tools/wasm_budget.py",
               "tools/wasm_bench.py", "tools/check_identifiers.py",
               # the check of a card game's signature, by the console's own code
               "tools/check_card_sign.py", "tools/card_sign.py", "test/host/sign_check.cpp",
               "test/host/keys/", "tools/release_ready.py")

# What the walks' scripts use in turn, and the two other workflows whose own
# steps compile the PC build: ci.yml's `host` job, and Android's.
HOST_JOBS = ("tools/app_registry_parser.py", "wasm/stuck/",
             # Android's emulator, and the shared tests' driver for it
             "tools/android_emulator.sh", "tools/driver_android.py",
             "tools/android_crash_test.py",
             ".github/workflows/ci.yml", ".github/workflows/android.yml")

# What the jobs that build a board and start its image in the emulator run
# besides the firmware: the scripts platformio.ini runs before a build, the two
# checks of a built image, the packing, the emulator's tool, what each of them
# imports, and the workflows themselves. NOT_FIRMWARE skips all of tools/ and
# .github/, so a change to one of these builds REFERENCE_ENV by name, and the
# emulator starts on what was built.
BOARD_JOBS = ("tools/build_stamp.py", "tools/games_out.py", "tools/game_libs.py",
              "tools/board_signature.py",
              "tools/app_registry_parser.py", "tools/wasm3_patch.py",
              "tools/check_platforms.py", "tools/check_credits.py", "tools/guide.py",
              "tools/pack_release.py", "tools/third_party.py",
              "tools/envs.py", "tools/card_inputs.py", "tools/esp32_qemu.py",
              "tools/wasm_depth.py", "tools/wasm_budget.py", "wasm/stuck/", "wasm/stress/stress.wasm",
              # and the shared tests, played there through its driver
              "tools/walk_test.py", "tools/walk_parts.py", "tools/driver.py",
              "tools/driver_pc.py", "tools/driver_esp32.py",
              "tools/console_games.py", "tools/repo_files.py", "tools/game_maker/needs.py",
              "host/src/PartyContent.cpp", "wasm/sandbox/make.py",
              ".github/workflows/esp32-qemu.yml", ".github/workflows/ci.yml")

# A bringup environment builds the whole tree with -D CYD_BRINGUP_ONLY, so its
# build_src_filter names no file of its own. What is actually distinct about it
# is the branch in main.cpp that the macro selects -- everything else it
# compiles is compiled again by the app environment for the same board.
BRINGUP_SOURCE = "src/main.cpp"


def read_ini():
    with io.open(os.path.join(ROOT, "platformio.ini"), encoding="utf-8") as handle:
        return handle.read()


def die(message):
    sys.stderr.write("envs: %s\n" % message)
    raise SystemExit(1)


def sections(ini):
    """Every [env:*] with its body, in the order platformio.ini declares them."""
    found = []
    for match in re.finditer(r"^\[env:(\w+)\](.*?)(?=^\[|\Z)", ini, re.M | re.S):
        found.append((match.group(1), match.group(2)))
    return found


def classify(ini=None):
    """{env: kind}, and a hard error for anything that has not said which.

    Returned in declaration order so every list this module prints is stable --
    a set here would reorder the build command between Python versions and make
    two identical CI runs look different.
    """
    ini = read_ini() if ini is None else ini
    kinds, problems = {}, []
    for env, body in sections(ini):
        match = re.search(r"^custom_env_kind\s*=\s*(\w+)\s*$", body, re.M)
        if not match:
            problems.append(
                "[env:%s] does not declare `custom_env_kind`. Say `product` if "
                "it is Braino! for a board, or `diagnostic` if it is a bench "
                "probe -- nothing builds or releases an environment that has "
                "not said which it is." % env)
            continue
        if match.group(1) not in KINDS:
            problems.append("[env:%s] has custom_env_kind = %s; expected one of %s"
                            % (env, match.group(1), ", ".join(KINDS)))
            continue
        # The firmware's half of the same fact, in both directions: an
        # experimental image with no flag would offer its owner a release it
        # is not in, and a flag on a product would hide every update.
        flagged = bool(EXPERIMENTAL_FLAG.search(body))
        if flagged != (match.group(1) == EXPERIMENTAL):
            problems.append(
                "[env:%s] is custom_env_kind = %s but %s -D GUME_EXPERIMENTAL=1; "
                "an experimental environment carries the flag and nothing else "
                "may" % (env, match.group(1),
                         "carries" if flagged else "does not carry"))
            continue
        kinds[env] = match.group(1)
    if problems:
        die("\n  ".join(["platformio.ini:"] + problems))
    if not kinds:
        die("platformio.ini declares no [env:*] sections")
    return kinds


def board_name(env, ini=None):
    """The BOARD_NAME an environment builds for, or None for a boardless probe.

    Followed through the `${board_<id>.build_flags}` the environment composes,
    to the `BOARD_NAME` that board section states -- the same fact the
    firmware prints as `[boot] board=`, read from the one place it is written.
    Used to name CI jobs after the board, so a red job says which board broke.
    """
    ini = read_ini() if ini is None else ini
    body = dict(sections(ini)).get(env)
    if body is None:
        return None
    ref = re.search(r"\$\{board_(\w+)\.build_flags\}", body)
    if not ref:
        return None
    section = re.search(r"^\[board_%s\](.*?)(?=^\[|\Z)" % re.escape(ref.group(1)),
                        ini, re.M | re.S)
    if not section:
        return None
    name = re.search(r'BOARD_NAME=\\"([^\\"]+)\\"', section.group(1))
    return name.group(1) if name else None


def published(env, ini=None):
    """Whether an environment's image is offered publicly: in a release, on
    the web installer and in the update manifest. Only `product` is."""
    return classify(ini).get(env) == PRODUCT


def games_out(env, ini):
    """The game ids an environment's image leaves out: its `custom_games_out`,
    through the section it refers to (`${esp32_games_out.custom_games_out}`)
    or the environment it extends."""
    def value(name):
        body = re.search(r"^\[%s\](.*?)(?=^\[|\Z)" % re.escape(name), ini, re.M | re.S)
        if not body:
            return ""
        line = re.search(r"^custom_games_out[ \t]*=[ \t]*(.*)$", body.group(1), re.M)
        if line:
            return line.group(1).strip()
        above = re.search(r"^extends[ \t]*=[ \t]*(\S+)$", body.group(1), re.M)
        return value(above.group(1)) if above else ""

    raw = value("env:" + env)
    ref = re.fullmatch(r"\$\{(\w+)\.custom_games_out\}", raw)
    if ref:
        raw = value(ref.group(1))
    return tuple(i for i in re.split(r"[,\s]+", raw) if i)


def games_out_everywhere(ini):
    """The game ids every product image leaves out: the ones no board has."""
    sets = [set(games_out(env, ini)) for env in of_kind(PRODUCT, ini)]
    return set.intersection(*sets) if sets else set()


def of_kind(kind, ini=None):
    kinds = classify(ini)
    return [env for env, value in kinds.items() if value == kind]


def diagnostic_sources(ini=None):
    """{env: [paths it is the only build of]} for the diagnostic environments.

    Derived from `build_src_filter`, so a probe that grows a second file is
    picked up without a second list to keep. An environment whose filter is the
    whole tree is a bringup build, and what is distinct about it is main.cpp.
    """
    ini = read_ini() if ini is None else ini
    kinds = classify(ini)
    sources = {}
    for env, body in sections(ini):
        if kinds.get(env) != DIAGNOSTIC:
            continue
        match = re.search(r"^build_src_filter\s*=\s*(.+)$", body, re.M)
        included = re.findall(r"\+<([^>]+)>", match.group(1)) if match else []
        named = [name for name in included if name != "*"]
        sources[env] = (["src/" + name for name in named] if named
                        else [BRINGUP_SOURCE])
    return sources


def for_changes(paths, ini=None, with_product=False):
    """Which environments a set of changed paths makes it worth building:
    product and experimental ones, never a diagnostic one.

    `with_product` unions in every product environment regardless of the diff.
    That is what a push to main or dev asks for: those are the branches the
    installer and the release are cut from, so every product board is proven
    there whatever the diff looked like.
    """
    ini = read_ini() if ini is None else ini
    kinds = classify(ini)
    paths = [path.replace("\\", "/") for path in paths]
    wanted = []

    def add(env):
        if env in kinds and env not in wanted:
            wanted.append(env)

    sources = diagnostic_sources(ini)
    # A file that ONLY a probe compiles is not firmware source as far as the
    # console is concerned. Without this, editing src/battery_diag.cpp built
    # env:app to prove that a file it does not contain still compiles.
    probe_only = {path for env, files in sources.items() for path in files
                  if path != BRINGUP_SOURCE}

    def touched(prefixes):
        return any(path == prefix or path.startswith(prefix)
                   for path in paths for prefix in prefixes)

    product_wide = touched(PRODUCT_WIDE)
    owners = board_header_envs(ini)
    code = any(path in BOARD_JOBS
               or (path not in probe_only
                   and path not in owners
                   and not NOT_FIRMWARE.match(path)
                   and not path.endswith(".md")) for path in paths)

    for env, kind in kinds.items():
        if kind in FIRMWARE_KINDS and (with_product or product_wide
                                or (code and env == REFERENCE_ENV)):
            add(env)

    for path in paths:
        for env in owners.get(path, ()):
            if kinds[env] in FIRMWARE_KINDS:
                add(env)

    return [env for env in kinds if env in wanted]


def board_header_envs(ini=None):
    """{"include/boards/<file>": [environments that compile it]}.

    Followed from each environment's `${board_<id>.build_flags}` to the
    GUME_BOARD_HEADER that board section states. A header no environment
    names is not in the map, so a change to it counts as ordinary source.
    """
    ini = read_ini() if ini is None else ini
    headers = {}
    for section, body in re.findall(r"^\[board_(\w+)\](.*?)(?=^\[|\Z)", ini,
                                    re.M | re.S):
        match = re.search(r'GUME_BOARD_HEADER=\\"([^\\"]+)\\"', body)
        if match:
            headers[section] = "include/" + match.group(1)
    owners = {}
    for env, body in sections(ini):
        ref = re.search(r"\$\{board_(\w+)\.build_flags\}", body)
        if ref and ref.group(1) in headers:
            owners.setdefault(headers[ref.group(1)], []).append(env)
    return owners


def reaches_host(paths, with_product=False):
    """Whether these changed paths reach the PC build of host/, or what the
    jobs that build and walk it run it with (WALK_INPUTS, HOST_JOBS). What
    only an ESP32 compiles (card_inputs.ESP32_ONLY) does not.

    `with_product` says yes regardless, as a push to main or dev does for the
    boards. The host TESTS are not decided here: they run on every pull
    request, because they need nothing but the runner's g++.
    """
    if with_product:
        return True
    for path in (path.replace("\\", "/") for path in paths):
        if (path.endswith(".md") or path.startswith(NOT_HOST_BUILD)
                or card_inputs.esp32_only(path)):
            continue
        if path.startswith(HOST_BUILD + WALK_INPUTS + HOST_JOBS) or not NOT_PC.match(path):
            return True
    return False


# What the game maker's installers are made of and tried with, beyond the
# copy of the repository they carry, which reaches them only through these:
# their own files, the tools they import, the licence texts they carry, and
# what the installed copy's tests and its page read of the firmware -- a
# card game's limits and calls, and every console's screen and controls.
GAME_MAKER = ("tools/game_maker/", "tools/repo_files.py", "tools/check_licenses.py",
              "tools/check_identifiers.py", "include/AppVersion.h", "tools/braino-badge.svg",
              "tools/third_party.py", "tools/third_party/licences/", "tools/wasm_depth.py",
              "tools/wasm_budget.py", "src/wasm/WasmBudget.h", "src/wasm/CardFiles.h",
              "tools/app_registry_parser.py", "tools/envs.py", "tools/card_inputs.py", "tools/gen_board_docs.py",
              "src/hal/PlayAbilities.h", "src/engine/Compatibility.h", "src/wasm/CardGame.h",
              "src/wasm/WasmApp.cpp", "src/wasm/WasmGuard.h", "src/wasm/WasmDepth.h", "wasm/braino.h",
              "host/consoles/", "host/src/HostPlatform.cpp", "include/boards/", "platformio.ini",
              ".github/workflows/game-maker-installer.yml")


def reaches_game_maker(paths, with_product=False):
    """Whether these changed paths reach the game maker's installers.
    A push to main or dev says yes, as it does for the boards."""
    if with_product:
        return True
    return any(path.replace("\\", "/").startswith(GAME_MAKER) for path in paths)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--product", action="store_const", const=PRODUCT,
                       dest="kind", help="the environments that are Braino! "
                                         "and published")
    group.add_argument("--experimental", action="store_const",
                       const=EXPERIMENTAL, dest="kind",
                       help="Braino! for a board not offered yet: built and "
                            "attached by CI, never published")
    group.add_argument("--diagnostic", action="store_const", const=DIAGNOSTIC,
                       dest="kind", help="the bench probes")
    group.add_argument("--all", action="store_true", help="every environment")
    group.add_argument("--for-changes", nargs="*", metavar="PATH",
                       help="what these changed paths make worth building; "
                            "reads one path per line from stdin if none given")
    parser.add_argument("--with-product", action="store_true",
                        help="with --for-changes: union in every product "
                             "and experimental environment, whatever the "
                             "change was")
    parser.add_argument("--reaches-host", action="store_true",
                        help="with --for-changes: print true or false -- "
                             "whether the change reaches the PC build of "
                             "host/ -- instead of environments")
    parser.add_argument("--reaches-game-maker", action="store_true",
                        help="with --for-changes: print true or false -- "
                             "whether the change reaches the game maker's "
                             "installers")
    parser.add_argument("--pio-args", action="store_true",
                        help="print as `-e name` arguments for `pio run`")
    parser.add_argument("--matrix", action="store_true",
                        help="print a JSON list of {env, board, kind, name} for a CI "
                             "matrix; name is what the job is called")
    args = parser.parse_args()

    ini = read_ini()
    if args.all:
        envs = list(classify(ini))
    elif args.for_changes is not None:
        paths = args.for_changes or [line.strip() for line in sys.stdin
                                     if line.strip()]
        if args.reaches_host:
            print("true" if reaches_host(paths, args.with_product) else "false")
            return
        if args.reaches_game_maker:
            print("true" if reaches_game_maker(paths, args.with_product) else "false")
            return
        envs = for_changes(paths, ini, with_product=args.with_product)
    else:
        envs = of_kind(args.kind, ini)

    if args.matrix:
        # "E32R28T-1 (app)": the board first, because that is what a person
        # reading a red job needs; the environment beside it, because that is
        # what they type to reproduce it. A boardless probe is its env alone.
        # `kind` says whether it is published or for testers alone.
        kinds = dict(classify(ini))
        rows = []
        for env in envs:
            board = board_name(env, ini)
            rows.append({"env": env, "board": board or "",
                         "kind": kinds.get(env, ""),
                         "name": "%s (%s)" % (board, env) if board else env})
        print(json.dumps(rows))
    elif args.pio_args:
        # Nothing to build is not an empty `pio run` -- that builds default_envs.
        # The caller has to be able to see the difference, so print nothing and
        # let it test for an empty string.
        print(" ".join("-e %s" % env for env in envs))
    else:
        print(" ".join(envs))


if __name__ == "__main__":
    main()
