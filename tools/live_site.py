# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Is the version just released what the live website gives people?

    python tools/live_site.py                 # the version in AppVersion.h
    python tools/live_site.py 5.16.0          # another one
    python tools/live_site.py --wait 600      # give the deploy ten minutes

pages.yml runs it after every deploy, and release.yml starts pages.yml when a
release is out, so a release ends with this on its own. Every other check
reads the files the site is made from. This one reads the site: after 5.16.0
the page offered 5.16.0 while the visit counter went on calling every install
5.14.0, and nobody noticed for days (issues 341 and 360).

On the live site it asks that:

- firmware/latest.txt, which every console with Wi-Fi reads, names this
  version for every board;
- every product board has an Install button, on this version first; every
  version in the picker has a manifest that names it, and each firmware part
  that lists is there;
- every page answers, and so does every download on it; one from a release is
  from this version's, and is counted under this version;
- no download gen_site.py knows of is missing.

It downloads no image: it asks for each file's headers. It presses nothing and
sends the counter nothing, so whether a press is really counted is still for a
person to see (CLAUDE.md, "After a release"). It also says, without failing,
when a release was not built with the workflow files of its own tag.

The name does not start with check_ on purpose: CI runs every check_*.py on
every pull request, and what is live is not that pull request's doing.
check_release_gate.py runs trials() there, on a small site made up here, and
holds pages.yml to running this.
"""

import argparse
import html
import http.client
import json
import os
import re
import sys
import time
import urllib.error
import urllib.request

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import envs                                           # noqa: E402
import gen_site                                       # noqa: E402
import release_ready                                  # noqa: E402

SITE = "https://iamankushpandit.github.io/Gume/"
RELEASES = gen_site.REPO_URL + "/releases/"
# site/index.template.html, where the script sets each count's name: the
# version has to come before that statement ends.
INSTALL_COUNT = r"'data-goatcounter-click',\s*'install-firmware-'[^;]*'@' \+ chosen\.version\)"
PARTS_COUNT = r'data-count="download-firmware-[^;"]*' + r"'@' \+ chosen\.version \+ '\"'"


def fetch(url, body):
    """The text at an address, or "" when only asked whether it is there.
    None if it is not. A connection that drops is tried three times."""
    request = urllib.request.Request(url, method="GET" if body else "HEAD",
                                     headers={"User-Agent": "release-check",
                                              "Cache-Control": "no-cache"})
    for pause in (2, 5, None):
        try:
            with urllib.request.urlopen(request, timeout=60) as reply:
                if body:
                    return reply.read().decode("utf-8")
                return None if reply.headers.get("Content-Length") == "0" else ""
        except (OSError, http.client.HTTPException, ValueError) as problem:
            if pause is None or getattr(problem, "code", 500) < 500:
                return None
            time.sleep(pause)


def tags(page):
    """Every tag of a page that carries an attribute, as a dict of them."""
    for tag in re.findall(r"<[a-z][\w-]*\s[^>]*>", page):
        yield {name: html.unescape(value)
               for name, value in re.findall(r'([\w-]+)="([^"]*)"', tag)}


def look(version, get, boards, pages, downloads):
    """What is wrong with the site for this version.

    get(address, body) is fetch(); boards the environments an Install button
    is owed for; pages the file names; downloads the count names, without
    their version, of the links that belong to a release."""
    problems, asked = [], {}

    def there(address, body=False):
        if (address, body) not in asked:
            asked[address, body] = get(address, body)
        return asked[address, body]

    def manifest(path, wanted, who):
        text = there(SITE + path, True)
        if text is None:
            problems.append("%s: %s does not answer" % (who, path))
            return
        try:
            said = json.loads(text)
            named = said["version"]
            parts = [part["path"] for build in said["builds"] for part in build["parts"]]
        except (ValueError, KeyError, TypeError):
            problems.append("%s: %s is not a manifest" % (who, path))
            return
        if wanted and named != wanted:
            problems.append("%s: %s is version %s, not %s" % (who, path, named, wanted))
        for part in parts:
            file = path.rsplit("/", 1)[0] + "/" + part
            if there(SITE + file) is None:
                problems.append("%s: %s does not answer" % (who, file))

    latest = there(SITE + "firmware/latest.txt", True)
    lines = [line.split() for line in (latest or "").splitlines()
             if line.strip() and not line.startswith("#")]
    if "*" not in [line[0] for line in lines]:
        problems.append("firmware/latest.txt does not answer, or names no newest version")
    for line in lines:
        if line[1:] != [version]:
            problems.append("firmware/latest.txt tells %s to update to %s"
                            % (line[0], " ".join(line[1:])))

    home = there(SITE + "index.html", True) or ""
    start = re.search(r"var BUILDS = (?=\[)", home)
    try:
        builds = json.JSONDecoder().raw_decode(home, start.end())[0] if start else []
    except ValueError:
        builds = []         # each board is then said to have no Install button
    for env in sorted(set(boards) - {build["env"] for build in builds}):
        problems.append("the Install tab offers no firmware for %s" % env)
    for build in builds:
        who = "Install, %s (%s)" % (build["board"], build["env"])
        if build["versions"][0]["version"] != version:
            problems.append("%s offers %s first" % (who, build["versions"][0]["version"]))
        for offered in build["versions"]:
            manifest(offered["manifest"], offered["version"], who)
    # The page's own script names the counts of the Install button and of the
    # parts under it for the board and version chosen. Each is looked for by
    # its own words: the one without its version was issue 341.
    for what, counts in (("Install button is", INSTALL_COUNT), ("firmware parts are", PARTS_COUNT)):
        if builds and not re.search(counts, home):
            problems.append("the %s not counted under the version offered" % what)

    counted = set()
    for page in pages:
        text = there(SITE + page, True)
        if text is None:
            problems.append("%s does not answer" % page)
            continue
        for tag in tags(text):
            href, name = tag.get("href", ""), tag.get("data-goatcounter-click", "")
            if tag.get("manifest"):
                manifest(tag["manifest"], None, page)
            if href.startswith(RELEASES):
                release = re.match(r"(?:download|tag)/([^/]+)", href[len(RELEASES):])
                if release and release.group(1) not in release_ready.release_tags(version):
                    problems.append("%s: %s is not of %s" % (page, href, version))
                if release and not name.endswith("@" + version):
                    problems.append("%s: %s is counted as %r, not under %s"
                                    % (page, href, name, version))
                counted.add(name.split("@")[0])
            elif not name:
                continue
            address = href if re.match(r"https?:", href) else SITE + href
            if href and address.startswith((SITE, gen_site.REPO_URL)) and there(address) is None:
                problems.append("%s: %s does not answer" % (page, href))
    for name in sorted(set(downloads) - counted):
        problems.append("no page offers %s" % name)
    return problems


def workflow_note(version, api):
    """A sentence if no successful run of release.yml used the tag's own
    workflow files; None if one did, or nobody can say."""
    commit = api("repos/%s/commits/v%s" % (gen_site.REPO_URL.split(".com/")[1], version))
    runs = api("repos/%s/actions/workflows/release.yml/runs?per_page=50&status=success"
               % gen_site.REPO_URL.split(".com/")[1])
    if not commit or not runs:
        return None
    if any(run["head_sha"] == commit["sha"] for run in runs["workflow_runs"]):
        return None
    return ("no successful run of release.yml used the workflow files of v%s itself: it was "
            "started by hand from another commit" % version)


def trials():
    """What look() gets wrong about a site made up here, right and then broken
    one way at a time."""
    version, old = "2.0.0", "1.0.0"
    zipped = RELEASES + "download/v%s/games.zip"
    build = {"board": "one", "env": "app", "versions": [
        {"version": v, "manifest": "firmware/%s/manifest.json" % v} for v in (version, old)]}

    def site():
        pages = {"firmware/latest.txt": "# words\n* 2.0.0\nOne 2.0.0\n",
                 "index.html": "var BUILDS = %s;\n"
                               "set('data-goatcounter-click',\n 'install-firmware-' + board"
                               " + '@' + chosen.version);\n"
                               "' data-count=\"download-firmware-' + part"
                               " + '@' + chosen.version + '\"';\n"
                               '<a class="b" href="%s" data-goatcounter-click='
                               '"download-cardgames-all-zip@2.0.0">' % (json.dumps([build]),
                                                                        zipped % version)}
        for v in (version, old):
            pages["firmware/%s/manifest.json" % v] = json.dumps(
                {"version": v, "builds": [{"parts": [{"path": "a.bin"}]}]})
            pages["firmware/%s/a.bin" % v] = "x"
        found = {SITE + name: text for name, text in pages.items()}
        found[zipped % version] = found[zipped % old] = "x"
        return found

    def judge(found):
        return look(version, lambda address, body: found.get(address), ["app"],
                    ["index.html"], ["download-cardgames-all-zip"])

    out = ["finds fault with a site that is right: %s" % p for p in judge(site())]
    home, manifest = SITE + "index.html", SITE + "firmware/2.0.0/manifest.json"
    for what, address, before, after in (
            ("latest.txt still on the old version", SITE + "firmware/latest.txt",
             "One 2.0.0", "One 1.0.0"),
            ("no latest.txt", SITE + "firmware/latest.txt", None, None),
            ("the old version offered first", home, '"version": "2.0.0"', '"version": "1.0.0"'),
            ("a board with no Install button", home, '"env": "app"', '"env": "other"'),
            ("a manifest of the old version", manifest, "2.0.0", "1.0.0"),
            ("no manifest", manifest, None, None),
            ("a manifest cut short", manifest, "}", ""),
            ("a manifest with no version", manifest, '"version"', '"other"'),
            ("a list of installs cut short", home, "}]}];", ""),
            ("a missing firmware part", SITE + "firmware/2.0.0/a.bin", None, None),
            ("a missing part of an older version", SITE + "firmware/1.0.0/a.bin", None, None),
            ("an install counted under no version", home, "'@' + chosen.version)", "'')"),
            ("a firmware part counted under no version", home, "'@' + chosen.version + '", "'"),
            ("a download of the old release", home, "download/v2.0.0", "download/v1.0.0"),
            ("a download counted as the old version", home, "zip@2.0.0", "zip@1.0.0"),
            ("a download that is not there", zipped % version, None, None),
            ("a download left off the page", home, "<a ", "<!-- "),
            ("no home page", home, None, None)):
        found = site()
        if before is None:
            del found[address]
        else:
            assert before in found[address], what
            found[address] = found[address].replace(before, after)
        if not judge(found):
            out.append("does not notice %s" % what)
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("version", nargs="?", default=release_ready.app_version())
    parser.add_argument("--wait", type=int, default=0, metavar="SECONDS",
                        help="keep asking this long for a deploy to be seen")
    args = parser.parse_args()
    version = args.version
    pages = [name for name in gen_site.NAV_PAGES
             if name != gen_site.GAME_MAKER_PAGE or gen_site.game_maker_on()]
    downloads = ["download-" + key for key, (_, of) in
                 gen_site.download_links(gen_site.REPO_URL, version).items() if of]
    until = time.monotonic() + args.wait
    while True:
        problems = look(version, fetch, envs.of_kind(envs.PRODUCT), pages, downloads)
        if not problems or time.monotonic() >= until:
            break
        print("live_site: %d thing(s) not right yet, asking again in 30 s; the first: %s"
              % (len(problems), problems[0]), flush=True)
        time.sleep(30)

    if problems:
        print("live_site: %d problem(s) with %s on %s" % (len(problems), version, SITE))
        for problem in problems:
            print("  - " + problem)
    else:
        print("live_site: %s is what %s gives: every install button and download answers, and "
              "is counted under it. By hand: press one Install and one card download, and see both "
              "in the counter." % (version, SITE))

    # Only a note, so GitHub refusing to answer takes nothing from the result.
    import check_about  # it reads release_ready at its top
    try:
        note = workflow_note(version, check_about.api)
    except (OSError, http.client.HTTPException, ValueError, KeyError) as problem:
        note = "could not ask GitHub which workflow files built v%s: %s" % (version, problem)
    if note:
        print("%slive_site: %s" % ("::notice::" if os.environ.get("GITHUB_ACTIONS") else "", note))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
