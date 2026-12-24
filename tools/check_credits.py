#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Every library a build compiles in is credited, with its holders.

wasm3 went into every ESP32 product image, every Linux card image and the
Android build, and README's dependency table, its licence paragraph and
NOTICE.md all went on listing the four libraries that came before it. Nobody
decided to leave it out; nothing connected the list to the build. This does.

What a build compiles in is read from the files that make it do so:

  - every `lib_deps` line in platformio.ini, in any section, but a
    `symlink://` to a folder of this repository, which is the project's own
    code built as a library (env:qemu's include/emulator/esp32-qemu/);
  - every Buildroot package of Braino's own under host/buildroot/package/
    (the packages Buildroot itself provides are credited by its legal-info,
    which the card workflows publish);
  - every `FetchContent_Declare` in a CMake file under host/;
  - every folder in host/third_party/;
  - what the game maker's Windows installer carries: the Python
    tools/game_maker/setup.ps1 pins, which installer/build.py bundles, and
    Inno Setup, whose uninstaller it ships. The one GitHub installs to make
    it (INNO_VERSION in game-maker-installer.yml) must be the version the
    kept licence was taken from, because build.py refuses any other text.

Each must be an entry in tools/third_party.py, at the version the build pins,
and each entry must still be compiled in by something. Then README's
dependency table (under "Build and flash") and its "Credits and licensing"
section, and NOTICE.md, must each name every entry, and the last two its
holders as well.

And every entry, the platform under the ESP32 libraries included, must have
its licence texts in tools/third_party/licences/<name>-<version>/, each the
bytes whose SHA-256 the entry records -- and so must each library the
installer's Python is built with (`PY_PARTS`), which README's Credits must
name. A credit is a name; the licence asks
for its text to travel with the binary, and the release file is written from
these copies. The platform's pin is the `platform =` line, so a platform
bump fails here until the new core's texts are in.

    python tools/check_credits.py

Exit 0 = every library credited, 1 = something is not.
"""

import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import third_party  # noqa: E402  (path set immediately above)

ROOT = third_party.ROOT


def read(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as handle:
        return handle.read()


def lib_deps(ini):
    """Every library line of every `lib_deps` in platformio.ini."""
    specs = []
    collecting = False
    for raw in ini.splitlines():
        line = raw.split(";", 1)[0].rstrip()
        if not line.strip():
            continue
        start = re.match(r"^lib_deps\s*=\s*(.*)$", line)
        if start:
            collecting = True
            first = start.group(1).strip()
            if first:
                specs.append(first)
            continue
        if collecting and raw[:1] in (" ", "\t"):
            specs.append(line.strip())
            continue
        collecting = False
    return [spec for spec in specs
            if not spec.startswith("${") and not ours(spec)]


def ours(spec):
    """A `symlink://` to a folder inside this repository: Braino's own code,
    which LICENSE covers, not a library anybody else holds."""
    if not spec.startswith("symlink://"):
        return False
    target = os.path.realpath(os.path.join(ROOT, spec[len("symlink://"):]))
    root = os.path.realpath(ROOT)
    return target.startswith(root + os.sep) and os.path.isdir(target)


def buildroot_packages():
    """{package: version} for Braino's own Buildroot packages but braino."""
    found = {}
    for path in glob.glob(os.path.join(ROOT, "host", "buildroot", "package",
                                       "*", "*.mk")):
        package = os.path.splitext(os.path.basename(path))[0]
        if package == "braino":
            continue
        with open(path, encoding="utf-8") as handle:
            match = re.search(r"^\w+_VERSION\s*=\s*(\S+)", handle.read(), re.M)
        found[package] = match.group(1) if match else None
    return found


def fetched():
    """{name: tag} for every FetchContent_Declare under host/."""
    found = {}
    paths = (glob.glob(os.path.join(ROOT, "host", "**", "CMakeLists.txt"),
                       recursive=True)
             + glob.glob(os.path.join(ROOT, "host", "**", "*.cmake"),
                         recursive=True))
    for path in paths:
        with open(path, encoding="utf-8") as handle:
            text = handle.read()
        for match in re.finditer(r"FetchContent_Declare\(\s*(\w+)([^)]*)\)",
                                 text):
            tag = re.search(r"\bGIT_TAG\s+(\S+)", match.group(2))
            found[match.group(1)] = tag.group(1) if tag else None
    return found


def vendored():
    folder = os.path.join(ROOT, "host", "third_party")
    return sorted(name for name in os.listdir(folder)
                  if os.path.isdir(os.path.join(folder, name)))


def installer_ships():
    """{name: version} for what the game maker's Windows installer carries
    that is not Braino: the Python setup.ps1 pins, and Inno Setup, which the
    installer script names, with the major version it is written for."""
    found = {}
    folder = os.path.join(ROOT, "tools", "game_maker")
    iss = os.path.join(folder, "installer", "braino-game-maker.iss")
    if not os.path.exists(iss):
        return found
    match = re.search(r'^\$Version = "([\d.]+)"', read("tools", "game_maker", "setup.ps1"), re.M)
    found["cpython"] = match.group(1) if match else None
    # The FydeOS installer downloads the Python setup.sh pins: the same one,
    # or the credit names a version one of the two does not run.
    match = re.search(r"^VERSION=([\d.]+)$", read("tools", "game_maker", "setup.sh"), re.M)
    if not match or match.group(1) != found["cpython"]:
        found["cpython"] = "%s (setup.ps1) and %s (setup.sh)" % (
            found["cpython"], match.group(1) if match else None)
    match = re.search(r"for Inno Setup (\d+)\.", read("tools", "game_maker", "installer",
                                                      "braino-game-maker.iss"))
    found["inno-setup"] = match.group(1) if match else None
    return found


def inno_setup_versions():
    """(the Inno Setup GitHub installs, the one the kept licence is from)."""
    flow = os.path.join(ROOT, ".github", "workflows", "game-maker-installer.yml")
    if not os.path.exists(flow):
        return None, None
    installed = re.search(r'^\s+INNO_VERSION:\s*"([\d.]+)"\s*$',
                          read(".github", "workflows", "game-maker-installer.yml"), re.M)
    kept = [re.search(r"Inno Setup (\d+\.\d+\.\d+)", library.texts_from)
            for library in third_party.LIBRARIES if library.installer == "inno-setup"]
    return (installed.group(1) if installed else "no stated version",
            kept[0].group(1) if kept and kept[0] else "no stated version")


def platform_lines(ini):
    """Every platform = ... value in platformio.ini."""
    return sorted(set(match.group(1).strip() for match in re.finditer(
        r"^platform\s*=\s*([^;\r\n]+)", ini, re.M)))


def vendored_texts(libraries):
    """A vendored library's kept licence is the one in the file vendored:
    stb carries its terms as the last comment of its header."""
    problems = []
    for library in libraries:
        if not library.vendored:
            continue
        folder = os.path.join(ROOT, "host", "third_party", library.vendored)
        sources = "".join(third_party.read_text(os.path.join(folder, name))
                          for name in sorted(os.listdir(folder)))
        for rel, _ in library.texts:
            kept = os.path.join(third_party.text_dir(library), *rel.split("/"))
            if os.path.isfile(kept) and third_party.read_text(kept) not in sources:
                problems.append("tools/third_party/licences/%s-%s/%s is not "
                                "the licence in host/third_party/%s/"
                                % (library.name, library.version, rel,
                                   library.vendored))
    return problems


def split_spec(spec):
    """("owner/Name", "1.2.3") from a lib_deps line, or (url, commit)."""
    for mark in ("#", "@"):
        if mark in spec:
            name, pin = spec.rsplit(mark, 1)
            return name, pin
    return spec, None


def names(text, name):
    """Whether text names a library as a word, not inside another word --
    "curl" is not named by "libcurl"."""
    return re.search(r"(?<![\w-])%s(?![\w-])" % re.escape(name),
                     text) is not None


def same_version(pinned, stated):
    """A tag as a build writes it -- v0.5.0, V2.5.43, curl-8_11_1 -- against
    the plain version tools/third_party.py states."""
    if pinned is None:
        return False
    if re.fullmatch(r"[0-9a-f]{40}", pinned):
        return pinned == stated
    return re.sub(r"^[^0-9]*", "", pinned).replace("_", ".") == stated


def section(text, heading):
    """The text under a `## heading`, up to the next `## `."""
    match = re.search(r"^## %s\s*$(.*?)(?=^## |\Z)" % re.escape(heading),
                      text, re.M | re.S)
    return match.group(1) if match else None


def main():
    problems = []
    libraries = third_party.LIBRARIES
    used = set()

    def entry(field, value):
        for library in libraries:
            if getattr(library, field) == value:
                used.add(library.name)
                return library
        return None

    for spec in lib_deps(read("platformio.ini")):
        name, pin = split_spec(spec)
        library = None
        for candidate in libraries:
            if candidate.pio and split_spec(candidate.pio)[0] == name:
                library = candidate
                used.add(candidate.name)
        if library is None:
            problems.append("platformio.ini compiles in %s, which "
                            "tools/third_party.py does not list" % spec)
        elif re.fullmatch(r"[\w.-]+", pin or "") and spec != library.pio:
            # An exact pin must be the one stated. A range (^1.4.2) is a
            # bench probe's; it resolves to what PlatformIO has, and no
            # published image is built from one.
            problems.append("platformio.ini pins %s; tools/third_party.py "
                            "says %s" % (spec, library.pio))

    for package, version in sorted(buildroot_packages().items()):
        library = entry("buildroot", package)
        if library is None:
            problems.append("host/buildroot/package/%s is not in "
                            "tools/third_party.py" % package)
        elif not same_version(version, library.version):
            problems.append("host/buildroot/package/%s pins %s; "
                            "tools/third_party.py says %s"
                            % (package, version, library.version))

    for name, tag in sorted(fetched().items()):
        library = entry("fetch", name)
        if library is None:
            problems.append("host/ fetches %s, which tools/third_party.py "
                            "does not list" % name)
        elif not same_version(tag, library.version):
            problems.append("host/ fetches %s at %s; tools/third_party.py "
                            "says %s" % (name, tag, library.version))

    for name in vendored():
        if entry("vendored", name) is None:
            problems.append("host/third_party/%s is not in "
                            "tools/third_party.py" % name)

    for name, version in sorted(installer_ships().items()):
        library = entry("installer", name)
        if library is None:
            problems.append("the game maker installer carries %s, which "
                            "tools/third_party.py does not list" % name)
        elif version != library.version:
            problems.append("the game maker installer carries %s %s; "
                            "tools/third_party.py says %s"
                            % (name, version, library.version))

    installed, kept = inno_setup_versions()
    if installed != kept:
        problems.append("game-maker-installer.yml installs Inno Setup %s "
                        "(INNO_VERSION); the licence text kept for it is from "
                        "%s (tools/third_party.py), and installer/build.py "
                        "stops on any other text" % (installed, kept))

    for line in platform_lines(read("platformio.ini")):
        for platform in third_party.PLATFORMS:
            if line != platform.pio_platform:
                problems.append("platformio.ini builds on %s; tools/"
                                "third_party.py keeps %s %s's licence texts "
                                "for %s" % (line, platform.name,
                                            platform.version,
                                            platform.pio_platform))

    problems += third_party.text_problems()
    problems += vendored_texts(libraries)

    for library in libraries:
        if library.name not in used:
            problems.append("tools/third_party.py lists %s, which no build "
                            "compiles in any more" % library.name)

    readme = read("README.md")
    notice = read("NOTICE.md")
    places = (
        ("README's dependency table", section(readme, "Build and flash"),
         False),
        ("README's Credits and licensing", section(readme,
                                                   "Credits and licensing"),
         True),
        ("NOTICE.md", notice, True),
    )
    for where, text, with_holders in places:
        if text is None:
            problems.append("%s is missing" % where)
            continue
        for library in libraries:
            if not names(text, library.name):
                problems.append("%s does not name %s" % (where, library.name))
            elif with_holders:
                for holder in library.holders:
                    if holder not in text:
                        problems.append("%s names %s but not its holder %s"
                                        % (where, library.name, holder))

    # Human Body's drawings are CC BY 4.0, which asks for the credit where they
    # are shown, and that is the console: About's credits page.
    about = read("src/games/AboutApp.cpp")
    if not re.search(r'tr\("[^"]*DBCLS[^"]*CC BY 4\.0[^"]*modified', about):
        problems.append("About's credits (src/games/AboutApp.cpp) do not say "
                        "DBCLS, CC BY 4.0 and modified for Human Body's "
                        "drawings, which their licence asks for")

    # The parts of the installer's Python are credited in CPython's row.
    credits = section(readme, "Credits and licensing") or ""
    for part in third_party.PY_PARTS:
        if not names(credits, part.name):
            problems.append("README's Credits and licensing does not name %s, "
                            "which the installer's Python carries" % part.name)

    if problems:
        for problem in problems:
            print("FAIL  " + problem)
        print("\n%d problem(s). Every library compiled in is listed in "
              "tools/third_party.py, credited, with its holders, in "
              "README and NOTICE.md, and has its licence texts in "
              "tools/third_party/licences/." % len(problems))
        return 1
    print("OK    %d libraries compiled in and %d platform parts under them, "
          "each credited with its holders and its licence texts kept"
          % (len(libraries), len(third_party.PLATFORMS)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
