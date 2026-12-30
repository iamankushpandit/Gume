# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Getting a finished game ready to send: terms first, then a branch.

Nothing here pushes or opens a pull request. It shows the contribution terms,
runs every check, commits the game's own folder -- wasm/<id>/: its C file, its
build script and its listing -- on its own branch (feat/<id>) and writes the
pull request's text to a file, then tells the maker the one command that
sends it, for them to run when they are ready.

Nothing of the console is touched: a game from a card is not added to the
firmware, its game list, its launcher or its documents. The compiled
game.wasm is not committed either; whoever reviews the game builds it from
the source with the folder's build.sh, and the listing's memory and sha256
lines are written by that build.

The commit's author is whoever git says the maker is. No trailer names a tool
or a model: a trailer is a claim of authorship, and a tool cannot hold one
(root CLAUDE.md). That the code was drafted by a local model is said in the
commit body in a plain sentence instead.
"""

import json
import re
import shlex
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import checks    # noqa: E402
import local     # noqa: E402
import needs as needs_mod  # noqa: E402
import scaffold  # noqa: E402

ROOT = local.ROOT
TERMS_URL = "https://github.com/iamankushpandit/Gume/blob/dev/NOTICE.md#contribution-terms"


def git(*args, check=True):
    out = subprocess.run(["git", *args], cwd=str(ROOT), capture_output=True, text=True,
                         encoding="utf-8", errors="replace", **local.no_window())
    if check and out.returncode != 0:
        raise RuntimeError("git %s: %s" % (" ".join(args), out.stderr.strip()))
    return out.stdout


def _section(text, heading_re):
    m = re.search(r"^(#{2,3}) %s\s*$" % heading_re, text, re.M | re.I)
    if not m:
        return None
    rest = text[m.end():]
    end = re.search(r"^#{1,%d} " % len(m.group(1)), rest, re.M)
    return rest[:end.start() if end else len(rest)].strip()


def _plain(markdown):
    """The terms as a reader sees them rendered: no quote marks, no links."""
    text = re.sub(r"^> ?", "", markdown, flags=re.M)
    return re.sub(r"\[([^\]]+)\]\([^)]+\)", r"\1", text)


def terms():
    """The contribution terms, word for word from NOTICE.md -- the one place
    they are stated -- and the tick box exactly as the pull request template
    words it. Nothing here restates or paraphrases them."""
    notice = (ROOT / "NOTICE.md").read_text(encoding="utf-8")
    found = _section(notice, "Contribution terms")
    template = (ROOT / ".github" / "pull_request_template.md").read_text(encoding="utf-8")
    box = re.search(r"^- \[ \] (I accept .*)$", template, re.M)
    return {"text": _plain(found or ""), "source": "NOTICE.md", "url": TERMS_URL,
            "box": _plain(box.group(1)).rstrip(".") if box else "I accept the contribution terms",
            "box_markdown": box.group(1) if box else "I accept the [contribution terms](%s)." % TERMS_URL}


def files_for(game_id):
    """The game's own folder, and nothing anybody else did."""
    folder = scaffold.source_dir(game_id)
    return sorted(p.relative_to(ROOT).as_posix() for p in folder.iterdir()
                  if p.is_file() and p.suffix != ".wasm")


def _models(game_id):
    rounds = scaffold.state_dir(game_id) / "rounds.json"
    if not rounds.exists():
        return []
    try:
        made = json.loads(rounds.read_text(encoding="utf-8"))
        return sorted({r["model"] for r in made if r.get("model")})
    except (OSError, ValueError, AttributeError, TypeError):
        return []


def commit_message(spec, models, shapes):
    drafted = ("The game's C file was drafted with a local coding model (%s) through\n"
               "tools/game_maker" % ", ".join(models)) if models else \
              "The game's C file was written by hand, started from tools/game_maker's\nstarting game"
    return (
        "Card games: %s\n\n"
        "%s\n\n"
        "A game from a card: wasm/%s/ holds its C source against wasm/braino.h,\n"
        "its build script and its listing. Nothing in the console changes.\n\n"
        "%s, which wrote the listing and the build script by\n"
        "rule. %s Not yet tried on a real console.\n"
        % (spec["title"], spec["blurb"].rstrip(".") + ".", spec["id"], drafted, shapes))


def _shapes_sentence(ran_checks):
    runs = next((r.get("runs") for r in ran_checks if r["name"] == "shapes" and r.get("runs")), None)
    if not runs:
        if any(r["name"] == "player" and r["ok"] for r in ran_checks):
            return ("Opened and pressed on every shape of console in the game maker's own\n"
                    "player; not opened in the PC build.")
        return "Compiled and read by the tool; not opened in the PC build."
    played = sum(1 for r in runs if r["result"] == "played")
    dimmed = sum(1 for r in runs if r["result"] == "dimmed")
    return ("Opened in the PC build on %d shapes of console: played on %d, shown dimmed as\n"
            "its listing asks on %d." % (len(runs), played, dimmed))


def prepare(game_id, log, accepted_terms, ran_checks=None):
    """Commit the game on feat/<id> and write its pull request. Does not push."""
    if not accepted_terms:
        return {"ok": False, "why": "Read the contribution terms and accept them first."}
    spec = scaffold.load_spec(game_id)
    branch = "feat/%s" % game_id
    if ran_checks is None:
        ran_checks = checks.run_all(log, spec)
    failed = [r["title"] for r in checks.failed(ran_checks)]
    if failed:
        return {"ok": False, "why": "These checks did not pass yet: " + "; ".join(failed)}
    if local.INSTALLED:
        return pack_to_upload(spec, log, ran_checks)

    current = git("rev-parse", "--abbrev-ref", "HEAD").strip()
    if current != branch:
        if git("branch", "--list", branch).strip():
            return {"ok": False, "why": "A branch called %s already exists." % branch}
        why = _own_commits(current)
        if why:
            return {"ok": False, "why": why}
        git("switch", "-c", branch)            # carries the uncommitted game with it
        log("Made the branch %s (from %s)." % (branch, current))
    paths = files_for(game_id)
    git("add", "--", *paths)
    message = commit_message(spec, _models(game_id), _shapes_sentence(ran_checks))
    out = subprocess.run(["git", "commit", "-q", "-F", "-", "--", *paths], input=message,
                         cwd=str(ROOT), capture_output=True, text=True, encoding="utf-8",
                         **local.no_window())
    if out.returncode != 0:
        return {"ok": False, "why": "git commit: " + (out.stderr or out.stdout).strip()}
    sha = git("rev-parse", "--short", "HEAD").strip()
    log("Committed %s on %s." % (sha, branch))

    body = pr_body(spec, ran_checks)
    body_file = scaffold.state_dir(game_id) / "pull-request.md"
    body_file.write_text(body, encoding="utf-8")
    return {
        "ok": True, "branch": branch, "commit": sha, "files": paths,
        "body_file": str(body_file),
        "send": ["git push -u origin %s" % branch,
                 "gh pr create --base dev --head %s --title %s --body-file %s"
                 % (branch, quoted("Card games: " + spec["title"]), quoted(str(body_file)))],
    }


def _own_commits(current):
    """Why a game's branch may not start here, or None. Starting it on a
    branch with work of its own would put that work in the game's request."""
    for base in ("upstream/dev", "origin/dev", "dev"):
        if subprocess.run(["git", "rev-parse", "-q", "--verify", base + "^{commit}"], cwd=str(ROOT),
                          capture_output=True, **local.no_window()).returncode == 0:
            break
    else:
        return "This copy has no branch called dev, which a game's branch starts from."
    more = int(git("rev-list", "--count", "%s..HEAD" % base).strip())
    if not more:
        return None
    return ("A game's branch starts from dev, and %s has %d other change%s in it that would be "
            "sent with your game. Run git switch dev, then send it again."
            % (current, more, "" if more == 1 else "s"))


REPO_URL = "https://github.com/iamankushpandit/Gume"


def pack_to_upload(spec, log, ran_checks):
    """The installed copy has no git: the game's folder and its pull request's
    text go into one zip instead, to upload from GitHub's own page. Nothing is
    sent from here either way."""
    import zipfile
    game_id = spec["id"]
    body_file = scaffold.state_dir(game_id) / "pull-request.md"
    body_file.write_text(pr_body(spec, ran_checks), encoding="utf-8")
    out = scaffold.state_dir(game_id) / ("%s-to-send.zip" % game_id)
    paths = files_for(game_id)
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for rel in paths:
            z.write(ROOT / rel, rel[len("wasm/"):])
        z.write(body_file, "pull-request.md")
        z.writestr("commit-message.txt",
                   commit_message(spec, _models(game_id), _shapes_sentence(ran_checks)))
    log("Packed %s: the folder %s/, commit-message.txt and pull-request.md." % (out, game_id))
    return {
        "ok": True, "zip": str(out), "files": paths, "body_file": str(body_file),
        "steps": [
            "Sign in to GitHub and fork %s (the Fork button)." % REPO_URL,
            "Unzip %s. It holds the folder %s, commit-message.txt and pull-request.md."
            % (out.name, game_id),
            "In your fork, choose the branch dev, open the folder wasm, and choose "
            "Add file, then Upload files. Drag the folder %s in." % game_id,
            "Paste commit-message.txt as the commit's message: its first line in the "
            "first box, the rest below. Choose \"Create a new branch\", name it feat/%s, "
            "and choose Propose changes." % game_id,
            "Open the pull request against dev, and paste pull-request.md as its text.",
        ],
    }


def quoted(text):
    """The text as one word of a command, for the shell it is pasted into. On
    Windows that is PowerShell or the old prompt, and nobody says which: both
    take double quotes the same way round anything without these characters."""
    if any(ord(c) < 32 or ord(c) == 127 for c in text):
        raise ValueError("A command cannot hold a line break or another control character.")
    if not local.IS_WINDOWS:
        return shlex.quote(text)
    if not any(c in text for c in "\"$`%\u201c\u201d\u201e"):
        return '"%s"' % text
    return "'%s'" % re.sub("(['\u2018\u2019\u201a\u201b])", r"\1\1", text)


def pr_body(spec, ran_checks):
    ticks = "\n".join("- [%s] %s%s" % ("x" if r["ok"] else " ", r["title"],
                                       " (not run on this computer)" if r["ok"] is None else "")
                      for r in ran_checks)
    who = needs_mod.who_plays(spec.get("needs", []))
    plays = "\n".join("- %s: %s" % (k["name"], "plays it" if k["plays"] else
                                    "shows it dimmed (no %s)" % ", ".join(k["lacks"]).lower())
                      for k in who["kinds"])
    return """# What changed

A new game from a card, **%s**: %s

It is `wasm/%s/`: the C source against `wasm/braino.h`, its build script and
its listing. Nothing in the console changes.

# What it needs, and who plays it

Its listing says it needs: %s.

%s

# How it was tested

Made with `tools/game_maker`. %s
Not yet played on a real console: build it with `wasm/%s/build.sh`, copy
`apps/%s/` to a card and try it.

%s

# The two rules that outrank everything

- [x] **This adds no new outbound flow.** A game from a card has no call that
      reaches the internet.
- [x] **The commit author is the accountable person.** No trailer names a tool
      or a model; the commit body says in a sentence how it was drafted.

# Contribution terms

- [x] %s
""" % (spec["title"], spec["blurb"], spec["id"],
       ", ".join(spec.get("needs", [])) or "nothing beyond pressing what it draws", plays,
       _shapes_sentence(ran_checks).replace("\n", " "), spec["id"], spec["id"], ticks,
       terms()["box_markdown"])
