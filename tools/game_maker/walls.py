# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What the compiler may see of this computer: the game, braino.h, and nothing.

A game's source can come from a coding model or from somebody else, and a C
compiler reads whatever file the source names. So a source is never judged by
its look alone. compile() is the only way it reaches the compiler:

  1. problems() reads it as the compiler would, token by token, and refuses
     what a game has no use for: any header but braino.h, assembler, pragmas,
     glued words, and a quote mark left open, which is where two readers of the
     same text could disagree. Nothing has been started yet.
  2. The preprocessor runs in a file system of its own (-ivfsoverlay, with no
     way through to the real one) that holds the source, wasm/braino.h and the
     compiler's own headers. A name of any other file, a //computer/share one
     included, is answered "not there" without anybody being asked.
  3. What came out is read again, with every macro opened up: the files that
     were entered, and any assembler, however it was spelled, are seen here.
  4. That text, which can no longer name a file, is what is compiled, in a file
     system with nothing in it.

The lines the compiler talks about are still those of the source.
"""

import functools
import json
import os
import re
import subprocess
from pathlib import Path

import local

DIRECTIVES = ("include", "define", "undef", "if", "ifdef", "ifndef", "elif", "else", "endif")
HEADER = '"../braino.h"'
ASSEMBLER = {"asm", "__asm", "__asm__", "_Pragma", "__pragma"}
OF_THIS_COMPUTER = {"__has_include", "__has_include_next", "__has_embed", "__FILE__", "__FILE_NAME__",
                    "__BASE_FILE__", "__INCLUDE_LEVEL__", "__DATE__", "__TIME__", "__TIMESTAMP__",
                    "__builtin_FILE", "__builtin_FILE_NAME"}
TOKEN = re.compile(r"""
    (?P<space>[ \t]+|//[^\n]*|/\*[\s\S]*?\*/) | (?P<line>\n)
  | (?P<text>"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')
  | (?P<word>[^\W\d][\w$]*|\$[\w$]*) | (?P<number>\.?\d(?:[eEpP][+-]|[\w.])*)
  | (?P<open>["']|/\*) | (?P<glue>\#\#|%:%:) | (?P<hash>\#|%:) | (?P<other>[\s\S])
""", re.X)
# Said out loud, so that a newer compiler's newer C reads a game no other way.
LANGUAGE = ["-std=gnu17", "-nostdlibinc"]


def _tokens(text):
    """[(kind, the token)], with joined lines joined and comments gone."""
    text = text.replace("\r\n", "\n").replace("\r", "\n")
    text = re.sub(r"\\[ \t]*\n", "", text)
    return [(m.lastgroup, m.group()) for m in TOKEN.finditer(text) if m.lastgroup != "space"]


def _lines(tokens):
    line = []
    for t in tokens + [("line", "\n")]:
        if t[0] != "line":
            line.append(t)
        elif line:
            yield line
            line = []


def problems(source):
    """What a source may not hold, each as a sentence that says what to
    change; empty when the compiler may be shown it."""
    out = []
    if re.search(r"[\x00-\x08\x0b-\x1f\x7f]", source.replace("\r", "")):
        out.append("There is a character in the file that is not text.")
    for line in _lines(_tokens(source)):
        at = 0
        if line[0][0] == "hash":
            word = line[1][1] if len(line) > 1 else ""
            rest = "".join(t for _k, t in line[2:])
            at = len(line) if word == "define" else 1
            if word == "include" and rest != HEADER:
                out.append("`#include %s`: the only header there is on the console is "
                           "%s. There is no C library." % (rest, HEADER))
            elif word and word not in DIRECTIVES:
                out.append("`#%s` cannot be used in a card game. Only #define and #if and their "
                           "like can." % word)
        if any(k == "hash" for k, _t in line[at:]):
            out.append("There is a # in the middle of a line. It belongs at the start of one.")
        for i, (kind, t) in enumerate(line):
            if kind == "open":
                out.append("A quote mark or a comment is opened and not closed on this line: `%s`. "
                           "Close it, or leave the mark out."
                           % " ".join(x for _k, x in line)[:80])
            elif kind == "glue":
                out.append("`##` cannot be used in a card game. Write the whole name out.")
            elif t in ASSEMBLER:
                out.append("A card game is written in C alone: it cannot hold assembler or a _Pragma.")
            elif t in OF_THIS_COMPUTER:
                out.append("`%s` asks about the computer the game is built on. Leave it out." % t)
            elif kind == "word" and re.fullmatch(r"(?:u8|[uUL])?R", t) and line[i + 1:i + 2] and \
                    line[i + 1][1].startswith('"'):
                out.append('`%s"` cannot be used in a card game. Write an ordinary string.' % t)
    return list(dict.fromkeys(out))


def problems_after(text, allowed):
    """The same question of what the preprocessor made of it. `allowed(path)`
    says whether a file that was entered may have been."""
    out, code = [], []
    for line in text.split("\n"):
        m = re.match(r'# \d+ "((?:\\.|[^"\\])*)"((?: \d)*)\s*$', line)
        if not m:
            code.append(line)
        elif "1" in m.group(2).split():
            path = re.sub(r"\\(.)", r"\1", m.group(1))
            if not path.startswith("<") and not allowed(path):
                out.append("The game reads a file that is not its own: %s" % Path(path).name)
    for line in _lines(_tokens("\n".join(code))):
        for kind, t in line:
            if t in ASSEMBLER or kind in ("hash", "glue"):
                out.append("A card game is written in C alone: it cannot hold assembler or a _Pragma.")
            elif kind == "open":
                out.append("A quote mark is opened and not closed.")
    return list(dict.fromkeys(out))


@functools.lru_cache(maxsize=4)
def _own_headers(clang):
    done = subprocess.run([clang, "-print-resource-dir"], capture_output=True, text=True, timeout=60,
                          **local.no_window())
    return Path(os.path.realpath(done.stdout.strip())) / "include"


def _view(path, files, folders=()):
    """A file system for the compiler that holds these and nothing else."""
    real = lambda p: Path(p).as_posix()     # noqa: E731
    roots = [{"type": "file", "name": real(f), "external-contents": real(f)} for f in files]
    roots += [{"type": "directory-remap", "name": real(f), "external-contents": real(f)} for f in folders]
    if not roots:
        roots = [{"type": "directory", "name": real(path.parent / "nothing"), "contents": []}]
    path.write_text(json.dumps({"version": 0, "case-sensitive": "false" if local.IS_WINDOWS else "true",
                                "fallthrough": "false", "roots": roots}, ensure_ascii=False),
                    encoding="utf-8")
    # Handed to the compiler proper: the driver keeps it to itself, with no more
    # than a warning, when what is compiled has been through the preprocessor.
    return ["-Xclang", "-ivfsoverlay", "-Xclang", str(path)]


def _clean_env():
    """Without the variables that give a compiler more folders to look in."""
    return {k: v for k, v in os.environ.items()
            if k.upper() not in ("CPATH", "C_INCLUDE_PATH", "INCLUDE", "CCC_OVERRIDE_OPTIONS")}


def preprocess(clang, source, work, flags):
    """(what the compiler would compile, or None; what it said)."""
    source = Path(os.path.realpath(source))
    header, own = source.parent.parent / "braino.h", _own_headers(str(clang))
    header = Path(os.path.realpath(header)) if not header.is_symlink() else header
    argv = [str(clang), *flags, *LANGUAGE, *_view(work / "sees.json", [source, header], [own]),
            "-E", str(source)]
    done = subprocess.run(argv, capture_output=True, timeout=300, env=_clean_env(), cwd=str(work),
                          **local.no_window())
    said = done.stderr.decode("utf-8", "replace").replace(str(source), source.name).strip()
    if done.returncode:
        return None, said
    text = done.stdout.decode("utf-8", "replace").replace("\r\n", "\n")

    def allowed(path):
        p = os.path.normcase(os.path.realpath(os.path.join(str(work), path)))
        return p == os.path.normcase(str(header)) or p.startswith(os.path.normcase(str(own)) + os.sep)
    wrong = problems_after(text, allowed)
    if wrong:
        return None, "\n".join("%s: error: %s" % (source.name, w) for w in wrong)
    # The game's file is called by its name alone from here on, so that no
    # folder of this computer is in what the compiler says or makes.
    return re.sub(r'^(# \d+ )"(?:\\.|[^"\\])*[\\/]%s"' % re.escape(source.name),
                  lambda m: '%s"%s"' % (m.group(1), source.name), text, flags=re.M), said


def compile(clang, source, out, flags, warnings):        # noqa: A001
    """source -> out (.wasm): (ok, what the compiler said)."""
    source, out = Path(source), Path(out)
    wrong = problems(source.read_text(encoding="utf-8", errors="replace"))
    if wrong:
        return False, "\n".join("%s: error: %s" % (source.name, w) for w in wrong)
    text, said = preprocess(clang, source, out.parent, [flags[0]])
    if text is None:
        return False, said
    argv = [str(clang), *flags, *warnings, LANGUAGE[0], *_view(out.parent / "sees.json", []),
            "-o", str(out), "-x", "cpp-output", "-"]
    done = subprocess.run(argv, input=text.encode("utf-8"), capture_output=True, timeout=300,
                          env=_clean_env(), cwd=str(out.parent), **local.no_window())
    (out.parent / "sees.json").unlink(missing_ok=True)
    more = (done.stdout + done.stderr).decode("utf-8", "replace").strip()
    return done.returncode == 0 and out.exists(), "\n".join(x for x in (said, more) if x)
