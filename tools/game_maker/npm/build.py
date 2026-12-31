# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Build the game maker's npm package, from this commit.

    python tools/game_maker/npm/build.py --out dist-maker

It writes braino-game-maker-<version>.tgz and its .sha256 into --out: the
launcher (bin/), and the same tree the FydeOS installer carries, packed by
that installer's own code. No npm is needed to build it, and it is never
published from here: package.json says "private", which npm publish refuses.
"""

import argparse
import gzip
import io
import json
import sys
import tarfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "installer"))

import build  # noqa: E402
import build_fydeos  # noqa: E402


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--out", required=True, help="where the package and its .sha256 go")
    ap.add_argument("--ref", default="HEAD", help="the commit to pack (default HEAD)")
    ap.add_argument("--made", help="the folder installer/made.py filled; without it the game maker makes no game")
    opts = ap.parse_args()
    version = build.version()
    when = int(build.git("log", "-1", "--format=%ct", opts.ref))
    maker, count = build_fydeos.payload(opts.ref, version, build.git("rev-parse", "--short", opts.ref),
                                        when, platform="npm",
                                        extra=build.made.files(opts.made) if opts.made else ())
    about = json.loads((HERE / "package.json").read_text(encoding="utf-8"))
    about["version"] = version
    # The systems, from the maker's one list of them.
    lock = json.loads((HERE.parent / "versions.lock.json").read_text(encoding="utf-8"))
    about["computers"] = sorted(lock["computers"].values())
    about["os"] = sorted({c.split("-")[0] for c in about["computers"]})
    about["cpu"] = sorted({c.split("-")[1] for c in about["computers"]})

    def text(path):
        return path.read_bytes().replace(b"\r\n", b"\n")

    inside = [("package.json", json.dumps(about, indent=2).encode("utf-8") + b"\n", 0o644),
              ("bin/braino-game-maker.js", text(HERE / "bin" / "braino-game-maker.js"), 0o755),
              ("README.md", text(HERE / "README.md"), 0o644),
              ("LICENSE", text(build.ROOT / "LICENSE"), 0o644),
              ("NOTICE.md", text(build.ROOT / "NOTICE.md"), 0o644),
              ("maker.tar.gz", maker, 0o644)]
    out = Path(opts.out).resolve()
    out.mkdir(parents=True, exist_ok=True)
    package = out / ("braino-game-maker-%s.tgz" % version)
    with open(package, "wb") as f, gzip.GzipFile("", "wb", fileobj=f, mtime=when) as gz, \
            tarfile.open(fileobj=gz, mode="w", format=tarfile.USTAR_FORMAT) as t:
        for name, data, mode in inside:
            info = tarfile.TarInfo("package/" + name)
            info.size, info.mode, info.mtime = len(data), mode, when
            t.addfile(info, io.BytesIO(data))
    digest = build.sha256(package)
    package.with_name(package.name + ".sha256").write_text(
        "%s  %s\n" % (digest, package.name), encoding="utf-8", newline="\n")
    print("%s: %d files of the maker, %.1f MB, sha256 %s"
          % (package.name, count, package.stat().st_size / 1e6, digest))
    return 0


if __name__ == "__main__":
    sys.exit(main())
