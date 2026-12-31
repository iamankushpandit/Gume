#!/usr/bin/env python3
"""Every file that can carry a licence notice carries one.

The repository has been GPL-3.0-or-later since it was published, and LICENSE,
NOTICE.md and the README all say so. None of that travels. A licence at the
root of a repository is a claim about the repository; the thing that actually
reaches a stranger is a file -- one .cpp pasted into a forum answer, one tool
script copied into another tree, one page of documentation lifted into a wiki.
Split from its repository, an unmarked file carries no author, no terms and no
way back to either, and whoever took it is not being dishonest -- they simply
have nothing to go on.

So every text file that supports a comment states four things itself: the
licence (as an SPDX identifier, which tooling can read), the copyright holder,
where the work came from, and what reuse requires. That is the whole of it.
It grants nothing new and takes nothing back: it is the licence the project
already had, written where it can be seen.

Run it as a check:

    python tools/check_licenses.py

and as its own fix, which is the point of writing it as a tool rather than as
a rule in CLAUDE.md -- a rule that has to be remembered 250 times is a rule
that will be missed:

    python tools/check_licenses.py --fix

WHAT IS EXEMPT, AND WHY. Three kinds of file, each for a reason rather than
for convenience:

  - LICENSE itself. It is the FSF's text and may not be modified.
  - Anything with no comment syntax: JSON, plain text, and binary assets
    (PNG, STL). A notice cannot be put in a file with nowhere to put it. The
    JSON here is configuration examples and one generated baseline, so
    nothing original is at risk in them. A console's log is kept as it came,
    and a template's notice would go into whatever is made from it.
  - PlatformIO's stub READMEs in include/, lib/ and test/, which are the
    toolchain's boilerplate rather than this project's writing.
  - Third-party files kept verbatim under their own licence: the ROCKNIX
    patches, device trees, board config and panel data the RG40XX V image is
    built from (host/rg40xxv/rocknix/, see its PROVENANCE.txt). They are not
    this project's, so stamping its notice on them would claim them -- the
    same reason LICENSE carries none. Likewise Raspberry Pi's own kernel
    patch the Zero W image is built with (host/rpizerow/board/patches/):
    Phil Elwell's, GPL-2.0-or-later as the file it changes, kept as it came
    with its author, sign-off and commit. Only the folder is passed over,
    never the .patch kind: a patch of this project's anywhere else is asked
    for a notice like any other file. Likewise the third-party code the
    Linux build compiles in verbatim (host/third_party/, see its README.md)
    and the font's own licence text (host/fonts/COPYING). Likewise the
    licence texts of the libraries and the platform the images contain
    (tools/third_party/licences/, each recorded with its SHA-256 in
    tools/third_party.py): they are other people's licences, copied byte for
    byte so that a release can carry them.

A KIND OF FILE NOBODY HAS DECIDED ABOUT IS REFUSED. It used to be passed
over in silence: two of the five Java files went without a notice, and the
check could not say so, because nobody had told it about Java. A text file
whose kind has neither a comment style here nor a reason to be exempt now
fails until it has one or the other.

WHAT GENERATED FILES DO. A generated source file carries the same header as a
handwritten one, emitted by its generator, so that regenerating it cannot
quietly strip the notice. The generators are checked here too -- they are
original work in their own right.
"""

import argparse
import os
import re
import sys
import xml.etree.ElementTree as ElementTree

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

HOLDER = "iamankushpandit"
YEAR = "2026"
PROJECT = "Braino!"
REPO = "https://github.com/iamankushpandit/Gume"

# The notice, as plain lines, rendered into whichever comment syntax the file
# speaks. An empty string is a blank comment line.
NOTICE = [
    "SPDX-License-Identifier: GPL-3.0-or-later",
    "SPDX-FileCopyrightText: Copyright (C) {year} {holder} "
    "<https://github.com/{holder}>".format(year=YEAR, holder=HOLDER),
    "",
    "Part of {project} -- {repo}".format(project=PROJECT, repo=REPO),
    "Free software under GPL-3.0-or-later. Reusing any part of this file, in",
    "any work, must keep this notice, credit {holder} as the".format(holder=HOLDER),
    "author, and stay under the same licence with corresponding source",
    "offered. See LICENSE and NOTICE.md.",
]

# The same four facts for a document, where they have to be readable rather
# than merely present: a reader lifting a paragraph out of a rendered page
# never sees an HTML comment.
MARKDOWN_FOOTER = (
    "<!-- SPDX-License-Identifier: GPL-3.0-or-later -->\n"
    "<!-- SPDX-FileCopyrightText: Copyright (C) {year} {holder} -->\n"
    "\n"
    "---\n"
    "\n"
    "*Part of [{project}]({repo}) by [{holder}](https://github.com/{holder}). "
    "Copyright © {year} {holder}, licensed "
    "[GPL-3.0-or-later]({repo}/blob/main/LICENSE) alongside the code — "
    "reuse of this document, in whole or in part, must keep this attribution "
    "and stay under the same licence. See "
    "[NOTICE.md]({repo}/blob/main/NOTICE.md).*\n"
).format(year=YEAR, holder=HOLDER, project=PROJECT, repo=REPO)

MARKER = "SPDX-License-Identifier"

# extension -> (line prefix, block open, block close)
SLASH = ("// ", None, None)
HASH = ("# ", None, None)
SEMI = ("; ", None, None)
XML = ("     ", "<!--", "-->")

STYLES = {
    ".c": SLASH, ".cpp": SLASH, ".cc": SLASH, ".h": SLASH, ".hpp": SLASH,
    ".java": SLASH, ".js": SLASH,
    ".py": HASH, ".yml": HASH, ".yaml": HASH, ".sh": HASH,
    ".ini": SEMI,
    ".html": XML, ".svg": XML, ".xml": XML,
    # The boards' partition tables.
    ".csv": HASH,
    # The site header's shared rules (site/nav.css), inlined by gen_site.py.
    ".css": ("   ", "/*", "*/"),
    ".cmake": HASH,
    # The RG40XX V image's Buildroot tree: makefiles, genimage, kconfig
    # fragments, U-Boot's extlinux and busybox's acpid tables all take "#".
    ".mk": HASH, ".cfg": HASH, ".fragment": HASH, ".desc": HASH,
    ".conf": HASH, ".map": HASH,
    # Inno Setup: the game maker's Windows installer.
    ".iss": SEMI,
    # PowerShell: the RG40XX V's card writer for Windows.
    ".ps1": HASH,
    ".cmd": (":: ", None, None),
    # A linker script: where a game from a card lies (wasm/rv/).
    ".ld": ("   ", "/*", "*/"),
    # gettext's translations (lang/).
    ".po": HASH,
}

# Files whose comment syntax is set by their NAME, not their extension.
# CMakeLists.txt is CMake, but ".txt" in general has no comment syntax at all,
# so it cannot go in STYLES -- and leaving it out entirely would exempt the
# host build's top-level script by accident rather than by decision.
NAMED_STYLES = {
    "CMakeLists.txt": ".cmake",
    "Config.in": ".mk",       # Buildroot's kconfig
    "inittab": ".mk",         # busybox init
    "config.txt": ".mk",      # the Raspberry Pi's boot settings
    ".gitattributes": ".mk",
    # A card game's listing (src/wasm/CardGame.h): "#" starts a comment. It
    # is the one file of a game that a stranger reads, copied onto a card on
    # its own, so it carries the notice like the source beside it does;
    # tools/pack_card_games.py keeps it in the copy a release ships.
    "game.txt": ".mk",
}


def style_ext(path):
    """The STYLES key for `path`: its extension, unless its name decides.

    A Buildroot defconfig is named by its suffix, and a script with no
    extension -- the image's init scripts -- by its "#!" line."""
    name = os.path.basename(path)
    if name in NAMED_STYLES:
        return NAMED_STYLES[name]
    if name.endswith("_defconfig"):
        return ".mk"
    ext = os.path.splitext(path)[1].lower()
    if ext == "" and not name.startswith("."):
        try:
            with open(os.path.join(ROOT, path), "rb") as f:
                if f.read(2) == b"#!":
                    return ".sh"
        except OSError:
            pass
    return ext

# Handled by a footer rather than a header: a comment block before the first
# heading pushes the title down in some renderers, and YAML frontmatter has to
# stay on line 1.
MARKDOWN = {".md"}

EXEMPT_PATHS = {
    "LICENSE",
    "host/fonts/COPYING",
    "include/README",
    "lib/README",
    "test/README",
    ".gitignore",
}

# No comment syntax exists in these; see the module docstring.
EXEMPT_EXTS = {".json", ".png", ".stl", ".jpg", ".jpeg", ".gif", ".bin", ".ttf",
               ".webp", ".mp4", ".pdf", ".wasm", ".txt", ".log", ".tmpl"}

# Files that owe a notice and have none. This list may only get shorter.
OWED = {
    # The game maker's, which waits until after 5.16.0.
    "tools/game_maker/setup-windows.cmd",
    "tools/game_maker/start-windows.cmd",
}


def prologue_len(lines, ext):
    """How many lines must stay first in their file. A notice goes after them."""
    n = 0
    if lines and lines[0].startswith("#!"):
        n = 1
    if ext == ".cmd":
        # A batch file that is PowerShell too opens with "<# :", and nothing
        # may be echoed before "@echo off".
        while n < len(lines) and lines[n].lstrip().lower().startswith(("<#", "@echo off")):
            n += 1
    if ext in (".html", ".svg", ".xml"):
        # A declaration is not a line. An SVG saved by Inkscape wraps its
        # DOCTYPE across two, so counting lines put the notice INSIDE the
        # DOCTYPE and the file stopped parsing -- which is how
        # tools/chess_pieces.svg shipped unopenable. Consume each declaration
        # up to its own closing ">".
        while n < len(lines):
            head = lines[n].lstrip().lower()
            if not (head.startswith("<?xml") or head.startswith("<!doctype")):
                break
            while n < len(lines) and ">" not in lines[n]:
                n += 1
            n += 1
    return n


def render(style):
    prefix, opener, closer = style
    out = []
    if opener:
        out.append(opener)
    for line in NOTICE:
        if closer == "-->":
            # "--" may not appear inside an XML comment (XML 1.0 s2.5), and
            # the notice uses it as an em dash. In HTML a browser forgives it;
            # in an SVG it does not, because an SVG is parsed as XML and a
            # not-well-formed document is dropped whole. Three SVGs here
            # shipped unreadable that way -- including the site's header logo,
            # which rendered as a broken image next to its own wordmark, and
            # tools/braino-badge.svg, which the firmware's product mark is
            # generated from. Sanitise at the one place the notice is
            # rendered, so the wording stays one definition rather than two.
            line = re.sub(r"-{2,}", "-", line)
        out.append((prefix + line).rstrip())
    if closer:
        out.append(closer)
    return out


def header_for(ext):
    """The notice as a comment block, for a generator to emit into its output.

    Generators call this rather than carrying their own copy of the wording,
    so the notice a regenerated file gets is the notice this checker looks
    for. Two copies of a licence header is one copy that will fall behind.
    """
    return "\n".join(render(STYLES[ext])) + "\n"


def markdown_footer():
    """The document notice, for a generator that writes Markdown."""
    return MARKDOWN_FOOTER


def tracked_files():
    # git's list; the folder's only in the game maker's installed copy,
    # which has no git (tools/repo_files.py).
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import repo_files
    return repo_files.tracked(ROOT)


# Third-party, kept verbatim; see the module docstring.
THIRD_PARTY_DIRS = tuple(
    "host/rg40xxv/rocknix/" + d + "/" for d in ("linux", "dts", "firmware", "patches", "uboot")
) + ("host/third_party/stb/", "tools/third_party/licences/", "host/rpizerow/board/patches/")


def classify(path):
    """Return 'header', 'markdown', 'unknown' or None (exempt, or owed)."""
    if path in EXEMPT_PATHS | OWED or path.startswith(THIRD_PARTY_DIRS):
        return None
    ext = style_ext(path)
    if ext in EXEMPT_EXTS:
        return None
    if ext in MARKDOWN:
        return "markdown"
    if ext in STYLES:
        return "header"
    return "unknown"


def is_binary(full):
    """git's own test: a NUL among the first 8,000 bytes."""
    with open(full, "rb") as handle:
        return b"\0" in handle.read(8000)


def fix_header(text, ext):
    lines = text.split("\n")
    n = prologue_len(lines, ext)
    head = lines[:n]
    rest = lines[n:]
    while rest and rest[0].strip() == "":
        rest.pop(0)
    return "\n".join(head + render(STYLES[ext]) + [""] + rest)


# The visible half of the footer, as somebody may have typed or copied it
# without the SPDX lines this check looks for. Five documents had one and were
# given the whole footer after it, so each ended with the same sentence twice.
TYPED_FOOTER = re.compile(r"(?:\n+---)?\n+\*Part of \[%s\][^\n]*\*\s*\Z"
                          % re.escape(PROJECT))


def fix_markdown(text):
    return TYPED_FOOTER.sub("", text.rstrip("\n")) + "\n\n" + MARKDOWN_FOOTER


def malformed_svgs(paths):
    """Tracked SVGs that no longer parse as XML.

    This checker writes into SVGs, so it is the thing most likely to break
    one, and it broke three. An SVG is XML: a browser does not repair it and
    does not report it either -- the image is simply absent, which reads as a
    missing file or a wrong path rather than as a malformed one. The check is
    two lines and catches every way of getting it wrong, not just the "--"
    that caused it here.
    """
    bad = []
    for rel in paths:
        if not rel.lower().endswith(".svg"):
            continue
        full = os.path.join(ROOT, rel)
        if not os.path.isfile(full):
            continue
        try:
            ElementTree.parse(full)
        except ElementTree.ParseError as exc:
            bad.append((rel, str(exc)))
    return bad


def main():
    ap = argparse.ArgumentParser(description="Check every file carries a licence notice.")
    ap.add_argument("--fix", action="store_true",
                    help="write the missing notices instead of listing them")
    args = ap.parse_args()

    missing = []
    unknown = []
    fixed = 0
    for rel in tracked_files():
        kind = classify(rel)
        if not kind:
            continue
        full = os.path.join(ROOT, rel)
        if not os.path.isfile(full):
            continue
        if kind == "unknown":
            if not is_binary(full):
                unknown.append(rel)
            continue
        with open(full, "r", encoding="utf-8") as handle:
            text = handle.read()
        if MARKER in text:
            continue
        if not args.fix:
            missing.append(rel)
            continue
        ext = style_ext(rel)
        new = fix_markdown(text) if kind == "markdown" else fix_header(text, ext)
        with open(full, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(new)
        fixed += 1

    bad = malformed_svgs(tracked_files())
    if bad:
        sys.stderr.write("check_licenses: {0} SVG(s) are not well-formed "
                         "XML and will not render:\n\n".format(len(bad)))
        for rel, why in bad:
            sys.stderr.write("  {0}: {1}\n".format(rel, why))
        sys.stderr.write("\nNote that \"--\" cannot appear inside "
                         "an XML comment.\n")
        return 1

    if unknown:
        sys.stderr.write(
            "check_licenses: {0} file(s) of a kind this check has not been "
            "told about:\n\n".format(len(unknown)))
        for rel in unknown:
            sys.stderr.write("  {0}\n".format(rel))
        sys.stderr.write("\nIn tools/check_licenses.py, give the kind its "
                         "comment style in STYLES and run --fix;\nor, if it "
                         "can carry no comment, add it to EXEMPT_EXTS and say "
                         "why.\n")
        return 1

    if args.fix:
        print("check_licenses: added a notice to {0} file(s).".format(fixed))
        return 0

    if missing:
        sys.stderr.write(
            "check_licenses: {0} file(s) carry no licence notice:\n\n".format(
                len(missing)))
        for rel in missing:
            sys.stderr.write("  {0}\n".format(rel))
        sys.stderr.write("\nRun: python tools/check_licenses.py --fix\n")
        return 1

    print("check_licenses: every eligible file carries a notice, but {0} on "
          "the list of those that owe one.".format(len(OWED)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
