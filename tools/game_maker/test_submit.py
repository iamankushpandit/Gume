# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Tests for getting a game ready to send: python tools/game_maker/test_submit.py

A made-up copy of the project in a temporary folder; nothing is compiled,
opened or sent.
"""

import contextlib
import re
import shlex
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import card      # noqa: E402
import checks    # noqa: E402
import host      # noqa: E402
import local     # noqa: E402
import scaffold  # noqa: E402
import submit    # noqa: E402

SPEC = {"title": "Zz Test", "subtitle": "Tap it.", "blurb": "Tap it.", "idea": "Tap.",
        "needs": [], "better_with": []}


def _git(root, *args):
    subprocess.run(["git", "-c", "user.name=T", "-c", "user.email=t@example.invalid",
                    "-c", "commit.gpgsign=false", *args],
                   cwd=str(root), check=True, capture_output=True)


@contextlib.contextmanager
def project(installed, faults):
    """A folder with the files submit.py reads and one new game, on a computer
    whose console test ends with `faults`."""
    kept = [(m, n, getattr(m, n)) for m, n in (
        (submit, "ROOT"), (scaffold, "ROOT"), (scaffold, "WORK"), (local, "INSTALLED"),
        (card, "build"), (host, "test"), (checks, "checkers"),
        (checks, "run_player"))]
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        for rel in ("NOTICE.md", ".github/pull_request_template.md"):
            (root / rel).parent.mkdir(exist_ok=True)
            (root / rel).write_bytes((local.ROOT / rel).read_bytes())
        (root / ".gitignore").write_text(".game-maker/\n")
        submit.ROOT = scaffold.ROOT = root
        scaffold.WORK = root / ".game-maker"
        local.INSTALLED = installed
        card.build = lambda spec, source, log: ([], None)
        host.test = lambda spec, log: {"runs": [], "problems": [], "faults": list(faults)}
        checks.checkers = lambda: []
        checks.run_player = lambda spec, log: []
        try:
            spec, _files = scaffold.create(SPEC, lambda _l: None)
            yield root, spec["id"]
        finally:
            for module, name, value in kept:
                setattr(module, name, value)


def test_an_installed_copy_packs_a_game_it_cannot_open():
    with project(True, [host.NO_PROGRAM]) as (_root, gid):
        res = submit.prepare(gid, lambda _l: None, True)
        assert res["ok"], res
        with zipfile.ZipFile(res["zip"]) as z:
            names = set(z.namelist())
            request = z.read("pull-request.md").decode("utf-8")
        assert {gid + "/" + gid + ".c", gid + "/build.sh", gid + "/game.txt",
                "commit-message.txt", "pull-request.md"} == names, names
        assert "not opened in the PC build" in request, request
        assert "- [ ] Every shape of console" in request, "a check that was not run is ticked"


def test_any_other_fault_still_stops_it():
    with project(True, ["The PC build would not start."]) as (_root, gid):
        res = submit.prepare(gid, lambda _l: None, True)
        assert not res["ok"] and "Every shape of console" in res["why"], res


def test_the_build_script_needs_no_mode():
    with project(True, []) as (root, gid):
        text = (root / "wasm" / gid / "build.sh").read_bytes()
        assert not text.startswith(b"#!"), "GitHub's page uploads it as 100644, which is refused"


def test_a_changed_game_has_another_print():
    with project(True, []) as (root, gid):
        before = checks.print_of(gid)
        assert before == checks.print_of(gid)
        source = root / "wasm" / gid / (gid + ".c")
        source.write_text(source.read_text(encoding="utf-8") + "\n// changed\n", encoding="utf-8")
        assert checks.print_of(gid) != before


def test_a_games_branch_starts_from_dev():
    with project(False, [host.NO_PROGRAM]) as (root, gid):
        _git(root, "init", "-q", "-b", "dev")
        _git(root, "config", "user.name", "T")
        _git(root, "config", "user.email", "t@example.invalid")
        _git(root, "config", "commit.gpgsign", "false")
        _git(root, "add", "NOTICE.md", ".gitignore", ".github")
        _git(root, "commit", "-q", "-m", "start")
        _git(root, "switch", "-q", "-c", "feat/other")
        _git(root, "commit", "-q", "--allow-empty", "-m", "other work")
        res = submit.prepare(gid, lambda _l: None, True)
        assert not res["ok"] and "git switch dev" in res["why"], res
        _git(root, "switch", "-q", "dev")
        res = submit.prepare(gid, lambda _l: None, True)
        assert res["ok"] and res["branch"] == "feat/" + gid, res


def test_a_title_is_one_word_to_the_shell():
    """The commands are pasted, so nothing in a title may be run by one."""
    kept = local.IS_WINDOWS
    try:
        for title in ("It's Zz", "a & b; c | d", "$(whoami)", "`id`", "%PATH%", 'say "x"', "\u2019; whoami; \u2018"):
            local.IS_WINDOWS = False
            assert shlex.split("x " + submit.quoted(title)) == ["x", title], title
            local.IS_WINDOWS = True
            word = submit.quoted(title)
            if word[0] == '"':                  # nothing in it is opened up, in PowerShell or the old prompt
                assert not set(word[1:-1]) & set("\"$`%\u201c\u201d\u201e"), word
            else:
                inside = word[1:-1]
                assert re.sub("(['\u2018\u2019\u201a\u201b])\\1", "", inside).count("'") == 0, word
                assert "\u2019" not in re.sub("([\u2018\u2019])\\1", "", inside), word
        for wrong in ("a\nb", "a\rb", "a\0b", "a\x1bb"):
            try:
                submit.quoted(wrong)
            except ValueError:
                continue
            raise AssertionError(repr(wrong))
    finally:
        local.IS_WINDOWS = kept
    for title in ("$(whoami)", "a`b", 'a"b', "a\nb", "%x%", "a\\b"):
        assert scaffold.validate(dict(SPEC, title=title)), title
    assert not scaffold.validate(dict(SPEC, title="It's Zz & Co"))


def test_the_command_that_is_shown_is_quoted():
    with project(False, [host.NO_PROGRAM]) as (root, gid):
        spec = scaffold.load_spec(gid)
        scaffold.save_spec(dict(spec, title="Zz's; Test"))
        _git(root, "init", "-q", "-b", "dev")
        _git(root, "config", "user.name", "T")
        _git(root, "config", "user.email", "t@example.invalid")
        _git(root, "config", "commit.gpgsign", "false")
        _git(root, "add", "NOTICE.md", ".gitignore", ".github")
        _git(root, "commit", "-q", "-m", "start")
        res = submit.prepare(gid, lambda _l: None, True)
        assert res["ok"], res
        assert "--title " + submit.quoted("Card games: Zz's; Test") + " " in res["send"][1], res["send"]
        assert res["send"][1].endswith("--body-file " + submit.quoted(res["body_file"])), res["send"]


if __name__ == "__main__":
    for name, fn in sorted(globals().items()):
        if name.startswith("test_"):
            fn()
            print("ok", name)
