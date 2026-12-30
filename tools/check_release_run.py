# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Run release.yml's publish steps, against a stand-in for GitHub.

`publish` is the one job nobody can try. It runs on a release and nowhere
else, and what it gets wrong is public. It had two faults that only a release
that stopped part-way would show: started again by hand, as the documents say,
it made no card unless a box called draft was unticked, and it never turned a
release left as a draft into a published one. Reading the file did not find
them, so this runs it.

    python tools/check_release_run.py

The steps are taken from release.yml as they stand -- each one's `if:`, its
`env:`, its script and what it downloads -- and run in bash, each run in a
folder of its own that holds made-up files under the names the other jobs
upload. `gh` there is a stand-in, answered by this process (class GitHub): it
does what GitHub's command does with a tag, a draft, a release and a file. The
real one is never started, nothing reaches the network, and the token is a
word. tools/release_ready.py and tools/card_notes.py are the real ones.

What must hold, in each case below (CASES):

  - a pushed tag puts out both cards and then v<version>, each whole, with
    v<version> the newest release and never a card, and starts the site last;
  - a run that stopped while gh was uploading, whichever release it was at, is
    finished by starting the workflow by hand with the box as it is offered:
    nothing is left a draft, and there is one release under each tag;
  - with the draft box ticked nothing is public, no tag is made and the site
    is not started, however often it is run; unticked, it is then published;
  - a version that is out cannot be made a draft again, and nothing of it is
    touched by the attempt;
  - when GitHub does not answer, nothing is made on the strength of that;
  - a file that does not match its checksum stops the run before anything is
    public;
  - the game maker follows the one switch, PUBLISH_GAME_MAKER in
    tools/release_ready.py: off, no file, checksum or word of it; on, both
    installers, their checksums and their notes. Both are tried here, whichever
    it is, so turning it on again is not the first time that code runs.

What it cannot show: GitHub itself, the runner, and the actions the workflow
uses. The stand-in does what gh 2.108's source does; a form of a command or a
condition it does not know is a fault here, never a guess.

Run it in Linux or WSL, like the host tests: the steps run there in CI, and
on Windows Git's bash takes minutes over what takes seconds here. On Windows
it says that it did not run, and passes.
"""

import contextlib
import copy
import fnmatch
import hashlib
import io
import os
import re
import runpy
import subprocess
import sys
import tempfile
import threading
import traceback
import types

import check_release_gate  # the workflows, read as that check reads them
import release_ready

REPO = "iamankushpandit/Gume"
SHA = "0123456789abcdef0123456789abcdef01234567"
BEFORE = "v5.15.0"  # the newest release before each case

# What the other jobs of a run upload: the workflow, and the name in it.
UPLOADS = {
    "release-esp32": "release.yml",
    "card-games": "card-games.yml",
    "braino-rg40xxv": "card-image.yml",
    "braino-rg40xxv-sources": "card-image.yml",
    "braino-${{ matrix.board }}-${{ steps.commit.outputs.sha }}": "pi-image.yml",
    "braino-${{ matrix.board }}-sources-${{ steps.commit.outputs.sha }}": "pi-image.yml",
    "game-maker-installer": "game-maker-installer.yml",
    "game-maker-installer-fydeos": "game-maker-installer.yml",
}


# Read by bash before each script (BASH_ENV). gh, git and python are functions
# there that ask this process, over the shell's own output and input, with the
# folder they were called in; so no step reaches the real ones, and none of
# the hundreds of calls costs a process.
ASKING = r"""
exec 8<&0 9>&1 </dev/null
WORK="$PWD"
ask() {
  local code says
  { printf '\001'; printf '%s\0' ".${PWD#"$WORK"}" "$@"; printf '\002'; } >&9
  IFS= read -r -d '' -u 8 code
  IFS= read -r -d '' -u 8 says
  if [ "$code" = 0 ]; then printf '%s' "$says"; else printf '%s' "$says" >&2; fi
  return "$code"
}
gh() { ask gh "$@"; }
git() { ask git "$@"; }
python() { ask python "$@"; }
python3() { ask python "$@"; }
"""


class Odd(Exception):
    """Something this check does not know how to stand in for."""


# ---- the stand-in for GitHub ---------------------------------------------

def options(args, takes_value):
    """(the plain words, {option: value}) of a gh command line."""
    words, found, rest = [], {}, list(args)
    while rest:
        arg = rest.pop(0)
        if not arg.startswith("-"):
            words.append(arg)
            continue
        name, equals, value = arg.partition("=")
        if name not in takes_value:
            raise Odd("gh option " + arg)
        found[name] = value if equals else rest.pop(0) if takes_value[name] else "true"
    return words, found


class GitHub:
    """Tags, releases and their files, and what gh does with them."""

    def __init__(self, tags, latest):
        self.tags = dict.fromkeys(tags, SHA)
        self.latest = latest
        self.releases = {}
        self.events = []         # what became public, in order
        self.newest = []         # every release that became the newest one
        self.stops_at = None     # the release at which an upload is cut off
        self.silent_about = None  # the release GitHub does not say is there

    def seen(self):
        return copy.deepcopy((self.tags, self.latest, self.releases, self.events))

    def take(self, release, files, clobber):
        """Upload files to a release: what gh says when it cannot, or None."""
        for path in files:
            if not os.path.isfile(path):
                return "no matches found for `%s`" % path
            name = os.path.basename(path)
            if name in release["files"] and not clobber:
                return "asset under the same name already exists: [%s]" % name
            with open(path, "rb") as handle:
                release["files"][name] = hashlib.sha256(handle.read()).hexdigest()
            if self.releases.get(self.stops_at) is release:
                self.stops_at = None
                return "HTTP 502: Server Error (https://uploads.github.com)"
        return None

    def put_out(self, tag, latest):
        """A draft becomes public, and the newest release unless told not to."""
        self.releases[tag]["draft"] = False
        self.events.append("published " + tag)
        if latest != "false":
            self.latest = tag
            self.newest.append(tag)

    def api(self, path):
        """What tools/check_about.py's api() answers release_ready.py: a draft
        has no address by its tag, so it is not there."""
        release = self.releases.get(path.rpartition("/")[2])
        return release if release and not release["draft"] else False

    def gh(self, args):
        """(exit code, what it says) for one gh command."""
        if args[0] == "api":
            return self.gh_api(args[1:])
        words, said = options(args, {
            "--repo": True, "--json": True, "--jq": True, "--title": True,
            "--notes-file": True, "--ref": True, "--clobber": False,
            "--draft": False, "--latest": False, "--verify-tag": False})
        if said.get("--repo") != REPO:
            raise Odd("a gh that is not told the repository: " + " ".join(args))
        if words == ["workflow", "run", "pages.yml"] and said.get("--ref") == "main":
            self.events.append("site")
            return 0, ""
        if words[0] != "release" or words[1] not in ("view", "create", "upload", "edit"):
            raise Odd("gh " + " ".join(args))
        doing, tag, files = words[1], words[2], words[3:]
        if self.silent_about == tag and doing == "view":
            return 1, "error connecting to api.github.com"
        if doing == "create":
            return self.gh_create(tag, files, said)
        release = self.releases.get(tag)
        if not release:
            return 1, "release not found"
        if doing == "view":
            return 0, {None: "", ".isDraft": str(release["draft"]).lower(),
                       ".url": "https://github.com/%s/releases/tag/%s" % (REPO, tag)
                       }[said.get("--jq")]
        if doing == "upload":
            wrong = self.take(release, files, "--clobber" in said)
            return (1, wrong) if wrong else (0, "")
        if "--notes-file" in said:
            release["notes"] = text_of(said["--notes-file"])
        if said.get("--draft") == "true":
            release["draft"] = True
        elif "--draft" in said and release["draft"]:
            self.put_out(tag, said.get("--latest"))
        return 0, ""

    def gh_api(self, args):
        ref = re.fullmatch(r"repos/%s/git/ref/tags/(.+)" % REPO, args[0])
        if ref and len(args) == 1:
            return (0, "{}") if ref.group(1) in self.tags else (1, "gh: Not Found (HTTP 404)")
        if args[0] != "repos/%s/git/refs" % REPO or args[1::2] != ["-f", "-f"]:
            raise Odd("gh api " + " ".join(args))
        fields = dict(field.split("=", 1) for field in args[2::2])
        tag = fields["ref"].replace("refs/tags/", "", 1)
        if tag in self.tags:
            return 1, "gh: Reference already exists (HTTP 422)"
        self.tags[tag] = fields["sha"]
        self.events.append("tagged " + tag)
        return 0, "{}"

    def gh_create(self, tag, files, said):
        """gh makes a draft, uploads to it, and only then puts it out."""
        there = self.releases.get(tag)
        if "--verify-tag" in said and tag not in self.tags:
            return 1, "tag %s doesn't exist in the repo %s, aborting" % (tag, REPO)
        if there and not there["draft"]:
            return 1, "a release with the same tag name already exists: " + tag
        if there:
            raise Odd("a second release made beside the draft of " + tag)
        self.releases[tag] = {"draft": True, "files": {}, "title": said["--title"],
                              "notes": text_of(said["--notes-file"])}
        wrong = self.take(self.releases[tag], files, False)
        if wrong:
            return 1, wrong
        if said.get("--draft") != "true":
            self.put_out(tag, said.get("--latest"))
        return 0, "https://github.com/%s/releases/tag/%s\n" % (REPO, tag)


def text_of(path):
    with open(path, encoding="utf-8") as handle:
        return handle.read()


# ---- the workflow, read --------------------------------------------------

def parse(step):
    """One step as {key: its text, or its lines, or {key: text}}."""
    found, key = {}, None
    for line in ("        " + step[8:]).split("\n"):
        head = re.match(r"        ([\w-]+):\s*(.*)$", line)
        if head:
            key = head.group(1)
            found[key] = [] if head.group(2) == "|" else head.group(2) or {}
        elif key and isinstance(found[key], list) and (line.startswith(" " * 10) or not line):
            found[key].append(line[10:])
        elif key and isinstance(found[key], dict):
            inner = re.match(r"          ([\w-]+):\s*(.*)$", line)
            if inner:
                found[key][inner.group(1)] = inner.group(2)
    return found


def filled(text, facts):
    """The text with each ${{ }} in it replaced by what the run would put."""
    def one(match):
        if match.group(1) not in facts:
            raise Odd("${{ %s }}" % match.group(1))
        return facts[match.group(1)]
    return re.sub(r"\$\{\{\s*(.*?)\s*\}\}", one, text)


def holds(condition, facts):
    """Whether an `if:` of the form <fact> == '<word>' or != holds."""
    if condition is None:
        return True
    match = re.fullmatch(r"(\S+) (==|!=) '(\w*)'", check_release_gate.bare(condition))
    if not match or match.group(1) not in facts:
        raise Odd("if: " + condition)
    return (facts[match.group(1)] == match.group(3)) == (match.group(2) == "==")


# ---- one GitHub, and the runs against it ---------------------------------

def sums(files, mark=" "):
    """sha256sum's own lines for some files."""
    return "".join("%s %s%s\n" % (hashlib.sha256(files[name]).hexdigest(), mark, name)
                   for name in sorted(files)).encode()


class Rehearsal:
    """A made-up GitHub, and release.yml run against it as often as asked."""

    def __init__(self, gate, ready, folder, game_maker):
        self.folder, self.read = folder, gate.read
        self.version = ready.app_version().split("-")[0]
        self.tag = "v" + self.version
        self.cards = ready.card_tags(self.version)
        self.game_maker = game_maker
        self.github = GitHub([self.tag, BEFORE], BEFORE)
        release = gate.jobs(gate.read(".github", "workflows", "release.yml"))
        self.publish = [parse(step) for step in gate.steps(release["publish"])]
        self.switch = next(step for step in map(parse, gate.steps(release["checks"]))
                           if step.get("id") == "maker")
        self.held_back = re.search(r"^      held-back: \$\{\{ (.*) \}\}$",
                                   release["gamemaker"], re.M).group(1)
        self.runs = 0
        self.printed = ""
        self.odd = []
        with open(os.path.join(folder, "asking.sh"), "w", encoding="utf-8") as handle:
            handle.write(ASKING)
        # Called past their functions, as `command gh` would, they are these.
        self.bin = os.path.join(folder, "bin")
        os.mkdir(self.bin)
        for name in ("gh", "git", "python", "python3"):
            path = os.path.join(self.bin, name)
            with open(path, "w", encoding="utf-8") as handle:
                handle.write("#!/bin/sh\necho '%s was called past its stand-in' >&2\n"
                             "exit 2\n" % name)
            os.chmod(path, 0o755)

    def artifacts(self):
        """{name: {file: bytes}}: what this run's other jobs upload. Every
        file names the run, so a file replaced by a later one can be told
        from the one it replaced."""
        def made(*names):
            return {name: ("%s of run %d\n" % (name, self.runs)).encode() for name in names}

        v = "braino-" + self.version
        binaries = made(*["%s-%s-%s.bin" % (v, board, part)
                          for board in ("E32R28T-1-app", "Attaky-Core-attaky")
                          for part in ("firmware", "bootloader", "partitions",
                                       "boot_app0", "merged")])
        esp32 = dict(binaries, **made("FLASHING.txt", "THIRD-PARTY-LICENSES.txt"))
        esp32["NOTES.md"] = b"What is new, from the CHANGELOG.\n"
        esp32["SHA256SUMS.txt"] = sums(binaries, "*")
        found = {"release-esp32": esp32}

        zipped = made(v + "-card-games.zip")
        found["card-games"] = dict(zipped, **{v + "-card-games.zip.sha256": sums(zipped)})

        # One updater for every card, the same file on both releases.
        updater = {"Update-Braino-Card.cmd": b"the updater"}
        update = made("braino-rg40xxv-update.zip")
        found["braino-rg40xxv"] = dict(
            update, **made("braino-rg40xxv.img.gz", "braino-rg40xxv.sha256",
                           "write-card.ps1"), **updater)
        found["braino-rg40xxv"]["braino-rg40xxv-update.sha256"] = sums(update)
        found["braino-rg40xxv-sources"] = made("braino-rg40xxv-sources.tar")
        for board in ("rpizerow", "rpizero2w"):
            name = "braino-" + board
            update = made(name + "-update.zip")
            card = dict(update, **made(name + ".img.gz", name + ".sha256"), **updater)
            card[name + "-update.sha256"] = sums(update)
            found["%s-%s" % (name, SHA)] = card
            found["%s-sources-%s" % (name, SHA)] = made(name + "-sources.tar.gz")

        for name, installer in (
                ("game-maker-installer", v + "-game-maker-windows-x64.exe"),
                ("game-maker-installer-fydeos", v + "-game-maker-fydeos.sh")):
            made_one = made(installer)
            found[name] = dict(made_one, **{installer + ".sha256": sums(made_one)})
        return found

    def shell(self, step, facts, work, **more):
        """A step's script, as the runner runs it: bash -e, in the checkout."""
        script = os.path.join(self.folder, "step.sh")
        with open(script, "w", encoding="utf-8") as handle:
            handle.write(filled("\n".join(step["run"]) + "\n", facts))
        # Nothing of this machine's own environment, its GitHub token included.
        env = dict(more, PATH=self.bin + ":/usr/bin:/bin", HOME=self.folder,
                   LC_ALL="C.UTF-8", GITHUB_REPOSITORY=REPO,
                   BASH_ENV=os.path.join(self.folder, "asking.sh"))
        for key, value in step.get("env", {}).items():
            env[key] = filled(value, facts)
        bash = subprocess.Popen(["bash", "-e", script], cwd=work, env=env,
                                stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT)
        stuck = threading.Timer(120, bash.kill)
        stuck.start()
        held = b""
        try:
            while True:
                got = os.read(bash.stdout.fileno(), 65536)
                if not got:
                    break
                held += got
                while b"\2" in held:
                    before, _, rest = held.partition(b"\1")
                    asked, _, after = rest.partition(b"\2")
                    held = before + after
                    folder, *words = asked.decode("utf-8").split("\0")[:-1]
                    code, says = self.answer(os.path.join(work, folder), words)
                    bash.stdin.write(("%d\0%s\0" % (code, says)).encode("utf-8"))
                    bash.stdin.flush()
        finally:
            stuck.cancel()
            bash.stdin.close()
            bash.stdout.close()
        self.printed += held.decode("utf-8", "replace")
        return bash.wait() == 0

    def answer(self, folder, words):
        """(exit code, what it says) for one call of a stand-in."""
        here = os.getcwd()
        try:
            os.chdir(folder)
            if words[0] == "gh":
                return self.github.gh(words[1:])
            if words[0] == "python":
                return self.python(words[1:])
            return 0, {"rev-parse HEAD": SHA, "rev-parse --short=7 HEAD": SHA[:7]
                       }[" ".join(words[1:])]
        except (Odd, LookupError) as odd:
            # The step may swallow a failed command, so it is kept here too.
            self.odd.append("this check does not know %s (%r)" % (" ".join(words)[:200], odd))
            return 2, self.odd[-1]
        finally:
            os.chdir(here)

    def python(self, args):
        """A script of the checkout, or a -c, run here for the same reason gh
        is answered here. What it imports is the checkout's own."""
        ours = ("release_ready", "card_notes", "check_about")
        kept = sys.argv, sys.path[:], {name: sys.modules.pop(name, None) for name in ours}
        sys.modules["check_about"] = types.SimpleNamespace(api=self.github.api)
        sys.argv, says, code = args, io.StringIO(), 0
        try:
            with contextlib.redirect_stdout(says), contextlib.redirect_stderr(says):
                try:
                    if args[0] == "-c":
                        exec(compile(args[1], "-c", "exec"), {"__name__": "__main__"})
                    else:
                        runpy.run_path(args[0], run_name="__main__")
                except SystemExit as left:
                    code = left.code or 0
                except Exception:
                    traceback.print_exc()
                    code = 1
        finally:
            sys.argv, sys.path[:] = kept[0], kept[1]
            for name in ours:
                sys.modules.pop(name, None)
                if kept[2][name]:
                    sys.modules[name] = kept[2][name]
        return code, says.getvalue()

    def run(self, draft, damaged=None):
        """One run of the workflow: does publish pass? `draft` is what the
        box says: nothing for a pushed tag."""
        self.runs += 1
        self.printed = ""
        work = os.path.join(self.folder, "run%d" % self.runs)
        self.checkout(work)
        said = os.path.join(self.folder, "output%d" % self.runs)
        if not self.shell(self.switch, {}, work, GITHUB_OUTPUT=said):
            return False
        maker = text_of(said).strip().partition("game-maker=")[2]
        facts = {"needs.checks.outputs.tag": self.tag,
                 "needs.checks.outputs.version": self.version,
                 "needs.checks.outputs.game-maker": maker,
                 "github.event.inputs.draft": draft, "github.token": "a-word"}
        uploaded = self.artifacts()
        if holds(self.held_back, facts):
            uploaded = {name: files for name, files in uploaded.items()
                        if not name.startswith("game-maker")}
        for files in uploaded.values():
            if damaged in files:
                files[damaged] = b"cut short"
        self.uploaded = uploaded
        for step in self.publish:
            if not holds(step.get("if"), facts):
                continue
            uses = step.get("uses", "")
            if uses.startswith("actions/checkout@"):
                continue
            if uses.startswith("actions/download-artifact@"):
                self.download(step["with"], work)
            elif "run" not in step:
                raise Odd("a step of publish that is neither a script nor a download: %s" % step)
            elif not self.shell(step, facts, work):
                return False
        return True

    def checkout(self, work):
        """The tag's own scripts, with the switch as this case has it."""
        ready, switches = re.subn(r"^PUBLISH_GAME_MAKER = \w+$",
                                  "PUBLISH_GAME_MAKER = %s" % self.game_maker,
                                  self.read("tools", "release_ready.py"), flags=re.M)
        if switches != 1:
            raise Odd("a release_ready.py without one line PUBLISH_GAME_MAKER = ...")
        os.makedirs(os.path.join(work, "tools"))
        for name, text in (("release_ready.py", ready),
                           ("card_notes.py", self.read("tools", "card_notes.py"))):
            with open(os.path.join(work, "tools", name), "w", encoding="utf-8") as handle:
                handle.write(text)

    def download(self, asked, work):
        """actions/download-artifact, by name or by pattern."""
        if set(asked) - {"name", "path", "pattern", "merge-multiple"}:
            raise Odd("download-artifact with %s" % sorted(asked))
        names = ([asked["name"]] if "name" in asked
                 else fnmatch.filter(sorted(self.uploaded), asked["pattern"]))
        for name in names:
            if name not in self.uploaded:
                raise Odd("publish downloads %s, which no job uploaded" % name)
            folder = os.path.join(work, asked["path"])
            if "pattern" in asked and asked.get("merge-multiple") != "true":
                folder = os.path.join(folder, name)
            os.makedirs(folder, exist_ok=True)
            for file, content in self.uploaded[name].items():
                with open(os.path.join(folder, file), "wb") as handle:
                    handle.write(content)

    # ---- what must be true afterwards ------------------------------------

    def files_of(self, tag):
        """The files a release must have after the last run, by name."""
        if tag != self.tag:
            kind = "braino-rg40xxv" if "rg40xxv" in tag else "braino-rpizero"
            return {file: content for name, files in self.uploaded.items()
                    if name.startswith(kind) for file, content in files.items()}
        files = dict(self.uploaded["release-esp32"])
        del files["NOTES.md"]
        for name, more in self.uploaded.items():
            if name.startswith("game-maker"):
                files.update(more)
        files.update({name: content for name, content in self.uploaded["card-games"].items()
                      if name.endswith(".zip")})
        listed = {name: content for name, content in files.items()
                  if name.endswith((".bin", ".zip", ".exe", "-fydeos.sh"))}
        files["SHA256SUMS.txt"] = listed  # by what it lists, not by its bytes
        return files

    def whole(self, tag):
        """What is wrong with a release's files, after the last run."""
        release = self.github.releases.get(tag)
        if not release:
            return [tag + " is not there"]
        wrong, wanted = [], self.files_of(tag)
        for name in sorted(set(wanted) ^ set(release["files"])):
            wrong.append("%s %s %s" % (tag, "lacks" if name in wanted else "carries", name))
        for name in sorted(set(wanted) & set(release["files"])):
            content = wanted[name]
            if name == "SHA256SUMS.txt":
                content = self.listed(content, tag, wrong)
            if content and hashlib.sha256(content).hexdigest() != release["files"][name]:
                wrong.append("%s: %s is not this run's" % (tag, name))
        if tag == self.tag:
            notes = release["notes"]
            for words in ["What is new, from the CHANGELOG.", "How this release was checked",
                          SHA[:7]] + self.cards:
                if words not in notes:
                    wrong.append("the notes of %s do not say `%s`" % (tag, words))
            said = re.sub(r"[ -]", " ", notes.lower())
            if self.game_maker != ("game maker" in said):
                wrong.append("the notes of %s %s the game maker"
                             % (tag, "do not name" if self.game_maker else "name"))
            for name in self.uploaded.get("game-maker-installer", {}):
                if name.replace(".sha256", "") not in notes:
                    wrong.append("the notes of %s do not name %s" % (tag, name))
        return wrong

    def listed(self, files, tag, wrong):
        """SHA256SUMS.txt as this run wrote it, held to the files it is for."""
        path = os.path.join(self.folder, "run%d" % self.runs, "dist", "SHA256SUMS.txt")
        with open(path, "rb") as handle:
            content = handle.read()
        lines = {}
        for line in content.decode().splitlines():
            digest, name = line.split(maxsplit=1)
            lines[name.lstrip("*")] = digest
        if lines != {name: hashlib.sha256(one).hexdigest() for name, one in files.items()}:
            wrong.append("%s: SHA256SUMS.txt lists %s, for %s"
                         % (tag, ", ".join(sorted(lines)), ", ".join(sorted(files))))
        return content

    def everything_out(self):
        """What is missing from a version that should be out, whole, now."""
        github, wanted = self.github, self.cards + [self.tag]
        wrong = [line for tag in wanted for line in self.whole(tag)]
        wrong += [tag + " is left as a draft"
                  for tag, release in github.releases.items() if release["draft"]]
        wrong += [tag + " is a release nobody asked for"
                  for tag in github.releases if tag not in wanted]
        wrong += [tag + " is not on this commit"
                  for tag in self.cards if github.tags.get(tag) != SHA]
        if github.latest != self.tag:
            wrong.append("the newest release is " + github.latest)
        out = [event for event in github.events if not event.startswith("tagged")]
        if "published " + self.tag in out:
            before = out[:out.index("published " + self.tag)]
            wrong += ["%s went out after %s" % (tag, self.tag) for tag in self.cards
                      if "published " + tag not in before]
        if out[-1:] != ["site"]:
            wrong.append("the site was not started last")
        return wrong

    def nothing_public(self):
        """What became public that should not have: any of it."""
        github = self.github
        wrong = [tag + " is out" for tag, release in github.releases.items()
                 if not release["draft"]]
        wrong += ["it did this: " + event for event in github.events]
        if github.latest != BEFORE:
            wrong.append("the newest release is " + github.latest)
        return wrong


# ---- the cases -----------------------------------------------------------

def pushed(it, offered):
    yield it.run(""), True, it.everything_out


def stopped(at):
    def case(it, offered):
        tag = (it.cards + [it.tag])[at]
        it.github.stops_at = tag
        yield it.run(""), False, lambda: (
            [] if it.github.releases[tag]["draft"] else [tag + " is out, and not whole"])
        yield it.run(offered), True, it.everything_out
    return case


def ticked(it, offered):
    for _ in range(2):
        yield it.run("true"), True, lambda: it.nothing_public() + it.whole(it.tag)
    yield it.run("false"), True, it.everything_out


def already_out(it, offered):
    yield it.run(""), True, it.everything_out
    before = it.github.seen()
    yield it.run("true"), False, lambda: (
        [] if it.github.seen() == before else ["the attempt changed something"])
    yield it.run(offered), True, it.everything_out


def silent(at):
    def case(it, offered):
        tag = (it.cards + [it.tag])[at]
        it.github.silent_about = tag
        yield it.run(""), False, lambda: (
            [tag + " was made"] if tag in it.github.releases else []) + (
            ["the site was started"] if "site" in it.github.events else [])
        it.github.silent_about = None
        yield it.run(offered), True, it.everything_out
    return case


def damaged(name):
    def case(it, offered):
        yield it.run("", damaged=name % it.version), False, it.nothing_public
    return case


CASES = (
    ("a tag is pushed", pushed),
    ("a run stops while it uploads the RG40XX V's card, and is started by hand", stopped(0)),
    ("a run stops while it uploads the Raspberry Pi's cards, and is started by hand", stopped(1)),
    ("a run stops while it uploads v<version>, and is started by hand", stopped(2)),
    ("started by hand twice with the draft box ticked, then unticked", ticked),
    ("a version that is out, started with the draft box ticked, then not", already_out),
    ("GitHub does not answer about a card", silent(0)),
    ("GitHub does not answer about v<version>", silent(2)),
    ("an ESP32 image does not match its checksum", damaged("braino-%s-E32R28T-1-app-merged.bin")),
    ("the card games do not match their checksum", damaged("braino-%s-card-games.zip")),
)
MAKER_CASES = (CASES[0], CASES[3], CASES[5],
               ("the game maker's Windows installer does not match its checksum",
                damaged("braino-%s-game-maker-windows-x64.exe")),
               ("the game maker's FydeOS installer does not match its checksum",
                damaged("braino-%s-game-maker-fydeos.sh")))


def rehearse(gate, ready):
    """(how many runs, what was wrong) over every case."""
    problems, runs = [], 0
    for name, flow in UPLOADS.items():
        if "          name: %s\n" % name not in gate.read(".github", "workflows", flow):
            problems.append("%s uploads nothing as `%s`, which this check makes up; "
                            "change UPLOADS and artifacts() with it" % (flow, name))
    offered = re.search(r"^      draft:\n(?:        .*\n)*?        default:\s*(\w+)",
                        gate.strip_comments(gate.read(".github", "workflows", "release.yml")),
                        re.M).group(1)
    for game_maker, cases in ((False, CASES), (True, MAKER_CASES)):
        for name, case in cases:
            name = "%s, the game maker %s" % (name, "published" if game_maker else "held back")
            with tempfile.TemporaryDirectory(prefix="braino-release-") as folder:
                it = Rehearsal(gate, ready, folder, game_maker)
                try:
                    for passed, should, then in case(it, offered):
                        wrong = [] if passed == should else [
                            "run %d %s" % (it.runs, "passed" if passed else "failed")]
                        wrong += (then() if not wrong else []) + it.odd
                        wrong += [tag + " became the newest release"
                                  for tag in it.github.newest if tag != it.tag]
                        if wrong:
                            tail = it.printed.strip().splitlines()[-6:]
                            problems.append("\n      ".join(
                                ["%s:" % name] + wrong + ["-- the run ended with:"] + tail))
                            break
                except Odd as odd:
                    problems.append("%s: this check does not know %s" % (name, odd))
                runs += it.runs
    return runs, problems


def main():
    if sys.platform != "linux":
        print("check_release_run: publish's steps were not run. They run in Linux or WSL "
              "(python3 tools/check_release_run.py); CI runs them")
        return 0
    runs, problems = rehearse(check_release_gate, release_ready)
    if problems:
        print("check_release_run: %d problem(s) in release.yml's publish job" % len(problems))
        for problem in problems:
            print("  - " + problem)
        return 1
    print("check_release_run: OK -- publish run %d times in %d cases against a stand-in for "
          "GitHub, the game maker held back and published"
          % (runs, len(CASES) + len(MAKER_CASES)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
