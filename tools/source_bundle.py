# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Braino's own part of the source bundle a card image is published with.

The bundle is Buildroot's `make legal-info`: every package's source and
licence texts, and manifest.csv, which names each with its licence. A build
on a stored system takes the bundle that system was built with and puts this
commit's Braino into it (host/rpizero2w/os-base.sh, `sources`, and
card-image.yml), so what the bundle says of Braino is nobody's but ours to
get right. This does the last of it and then looks, on every image, whichever
way it was built:

- the row of manifest.csv says the licence that braino.mk says (BRAINO_LICENSE
  and BRAINO_LICENSE_FILES): it came from the stored system, whose braino.mk
  may be months old;
- licenses/ has every one of those files, byte for byte this commit's, and
  no other version's;
- a Braino source archive that is there has them too, the same.

    python3 tools/source_bundle.py <legal-info>

It ends 1, with what is wrong, before anything is packed. What it does is
tried by tools/check_card_inputs.py on a made-up bundle.
"""

import csv
import hashlib
import io
import os
import re
import sys
import tarfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PACKAGE = "host/buildroot/package/braino/braino.mk"


def read(path):
    with open(path, "rb") as handle:
        return handle.read()


def package(root=ROOT):
    """(the licence, [its files]) as Braino's own package states them."""
    text = read(os.path.join(root, *PACKAGE.split("/"))).decode("utf-8")
    said = [re.search(r"^%s = (.+)$" % name, text, re.M)
            for name in ("BRAINO_LICENSE", "BRAINO_LICENSE_FILES")]
    if not all(said):
        sys.exit("source_bundle: %s states no BRAINO_LICENSE or no BRAINO_LICENSE_FILES" % PACKAGE)
    return said[0].group(1).strip(), said[1].group(1).split()


def as_lines(text):
    return list(csv.reader(io.StringIO(text)))


def braino_row(manifest):
    """(the header, the number of Braino's line, its cells)."""
    lines = manifest.splitlines()
    rows = [(i, as_lines(line)[0]) for i, line in enumerate(lines) if line.startswith('"braino",')]
    if len(rows) != 1:
        sys.exit("source_bundle: manifest.csv has %d rows for braino, not one" % len(rows))
    return (as_lines(lines[0])[0],) + rows[0]


def column(header, name):
    if name not in header:
        sys.exit("source_bundle: manifest.csv has no column %s" % name)
    return header.index(name)


def renew(legal, root=ROOT):
    """Say braino.mk's licence in the manifest's row, and make the bundle's
    checksums again if that changed it."""
    path = os.path.join(legal, "manifest.csv")
    manifest = read(path).decode("utf-8")
    header, at, cells = braino_row(manifest)
    licence, files = package(root)
    wanted = list(cells)
    wanted[column(header, "LICENSE")] = licence
    wanted[column(header, "LICENSE FILES")] = " ".join(files)
    if wanted == cells:
        return
    out = io.StringIO()
    csv.writer(out, quoting=csv.QUOTE_ALL, lineterminator="\n").writerow(wanted)
    lines = manifest.splitlines(True)
    lines[at] = out.getvalue()
    with open(path, "wb") as handle:
        handle.write("".join(lines).encode("utf-8"))
    sums = os.path.join(legal, "legal-info.sha256")
    if os.path.exists(sums):
        new = hashlib.sha256(read(path)).hexdigest().encode()
        old = read(sums)
        text = re.sub(rb"(?m)^[0-9a-f]{64}(?=  (?:\./)?manifest\.csv$)", new, old)
        with open(sums, "wb") as handle:
            handle.write(text)


def problems(legal, root=ROOT):
    """What is wrong with Braino's part of the bundle, in words."""
    found = []
    manifest = read(os.path.join(legal, "manifest.csv"))
    header, _, cells = braino_row(manifest.decode("utf-8"))
    licence, files = package(root)
    version = cells[column(header, "VERSION")]
    for name, wanted in (("LICENSE", licence), ("LICENSE FILES", " ".join(files))):
        if cells[column(header, name)] != wanted:
            found.append("manifest.csv says %r for Braino's %s, not %r"
                         % (cells[column(header, name)], name, wanted))
    rows = {"%s-%s" % (row[0], row[1]) for row in as_lines(manifest.decode("utf-8")) if len(row) > 1}
    for place in ("licenses", "sources"):
        there = os.path.join(legal, place)
        for name in sorted(os.listdir(there)) if os.path.isdir(there) else ():
            if name.startswith("braino-") and name not in rows:
                found.append("%s/%s is of no package the manifest names" % (place, name))
    for file in files:
        ours = read(os.path.join(root, file))
        there = os.path.join(legal, "licenses", "braino-" + version, file)
        if not os.path.isfile(there):
            found.append("licenses/braino-%s/ has no %s" % (version, file))
        elif read(there) != ours:
            found.append("licenses/braino-%s/%s is not this commit's" % (version, file))
    sources = os.path.join(legal, "sources", "braino-" + version)
    archives = [n for n in sorted(os.listdir(sources)) if ".tar" in n] if os.path.isdir(sources) else []
    for name in archives:
        left = {"braino-%s/%s" % (version, file): file for file in files}
        with tarfile.open(os.path.join(sources, name)) as archive:
            for member in archive:
                file = left.pop(member.name, None)
                if file and archive.extractfile(member).read() != read(os.path.join(root, file)):
                    found.append("sources/braino-%s/%s: its %s is not this commit's" % (version, name, file))
        found += ["sources/braino-%s/%s has no %s" % (version, name, file) for file in left.values()]
    sums = os.path.join(legal, "legal-info.sha256")
    if os.path.exists(sums):
        said = re.search(rb"(?m)^([0-9a-f]{64})  (?:\./)?manifest\.csv$", read(sums))
        if said and said.group(1).decode() != hashlib.sha256(manifest).hexdigest():
            found.append("legal-info.sha256 is not manifest.csv's")
    if not archives:
        found.append("sources/braino-%s/ has no archive of Braino's source" % version)
    return found


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: source_bundle.py <legal-info>")
    legal = sys.argv[1]
    renew(legal)
    found = problems(legal)
    for problem in found:
        print("source_bundle: " + problem)
    if found:
        return 1
    header, _, cells = braino_row(read(os.path.join(legal, "manifest.csv")).decode("utf-8"))
    print("source_bundle: Braino %s, %s; in the bundle: %s"
          % (cells[column(header, "VERSION")], package()[0], ", ".join(package()[1])))
    return 0


if __name__ == "__main__":
    sys.exit(main())
