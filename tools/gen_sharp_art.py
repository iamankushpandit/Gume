#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The flags and the state outlines Linux and Android draw, from the originals.

A board draws map-n-flag's pictures: a flag is 80x60 in 16 colours and a
state's outline fits 96x96, which is what a 2.8-inch panel can show and what
its flash can hold. A television shows the same pictures as blocks. So this
makes the same flags and the same outlines again from the drawings map-n-flag
made them from, large, for the builds that have the room:

  host/art/flags.bin           every flag map-n-flag has, 640x480 in up to 64
                               colours, compressed (host/src/HostFlagArt.h
                               has the layout). The build embeds the file.
  host/src/HostStateMapArt.cpp every state's outline, as a shape
                               (host/src/HostPictureArt.cpp fills it)
  test/host/small_flags.h      map-n-flag's own flags in eight by six colours,
                               which sharp_art_test holds each large flag to

Nothing here reaches an ESP32 board.

The originals are not in the repository and nothing is fetched. They are
four folders in one place, at the commits and versions below, and a file
that is not the one named there stops the script (CONTENTS):

  flag-icons/     lipis/flag-icons (MIT)                       FLAG_ICONS
  region-flags/   fonttools/region-flags (public domain)       REGION_FLAGS
  commons/        US-MN.svg and US-UT.svg (public domain)      NEW_FLAGS
  natural-earth/  ne_10m_admin_1_states_provinces.geojson (public domain)
                                                               NATURAL_EARTH

Minnesota and Utah have had new flags since 2024, and region-flags and
map-n-flag still have the ones before (issue 434). Those two are drawn from
these at every size (HostFlagArt::newer()).

A flag is stretched to 4:3 and an outline projected and cropped exactly as
map-n-flag's own tools do it, so each lands where the small one does.

  python tools/gen_sharp_art.py --sources <folder> --sharp <folder with
         node_modules/sharp> --map-n-flag <map-n-flag's src folder>

Needs Node with the `sharp` package (it draws the SVGs) and Pillow. Look at
the flags after running it: --sheet <png> draws every one on one sheet.
"""
import argparse
import hashlib
import json
import math
import re
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

from PIL import Image

from check_licenses import header_for
from host_shape_art import emit_shapes, simplify

ROOT = Path(__file__).resolve().parent.parent
FLAGS_OUT = ROOT / "host" / "art" / "flags.bin"
MAPS_OUT = ROOT / "host" / "src" / "HostStateMapArt.cpp"
SMALL_OUT = ROOT / "test" / "host" / "small_flags.h"

FLAG_ICONS = "293bf30c"      # lipis/flag-icons
REGION_FLAGS = "c7f54514"    # fonttools/region-flags
NATURAL_EARTH = "5.1.2"      # nvkelso/natural-earth-vector's tag; 5.1.0 has the same file

# The states' flags that are not region-flags', each a file of Wikimedia
# Commons in the public domain, as it was on the day given:
#   MN  File:Flag of Minnesota.svg, 16 July 2024: by the State Emblems
#       Redesign Commission, from its report.
#   UT  File:Flag of Utah.svg, 14 May 2024: by the State of Utah, from
#       flag.utah.gov's own drawing.
NEW_FLAGS = ("MN", "UT")

# What the files used are, so that the folders are those commits and not
# whatever is in them: SHA-256 over a line a file, its git blob id and name.
# A new commit needs a new line here, after its files were compared with the
# ids its repository lists (gh api repos/<name>/git/trees/<commit>?recursive=1).
CONTENTS = {
    "flag-icons": "e4cfee697d03ff76c8856296e31598ab1a0f898c7ea8ec61990d49f294903d90",
    "region-flags": "b7aa4a8a05db34651e6e8a26f84d0a5e8307f0333a62243aee4b4d396a58d36f",
    "commons": "d09c84dc47c10417aa965600a7cd925522a14acea0df2101964c246d8f5886d4",
    "natural-earth": "4b835448a1a5dec9be037963af08cc3458c61ea132c5067cb41f09bc1b579f8b",
}

W, H, COLOURS = 640, 480, 64
MAP_BOX = 96                 # map-n-flag's box, in its pixels
MAP_TOLERANCE = 0.05         # how far a simplified outline may stray, in them

# Hawaii's outline goes on for 2,000 km past Kauai in reefs a few hundred metres
# across. With them in the box the islands anybody knows fill a quarter of it.
WEST_END = {"HI": -161}      # rings wholly west of this are left out

# Sharp draws an SVG at the largest density it accepts, then takes it down.
RASTERISE = """
const sharp = require(process.argv[1]);
const jobs = JSON.parse(require('fs').readFileSync(process.argv[2], 'utf8'));
(async () => {
  for (const [svg, png] of jobs) {
    for (const density of [300, 150, 72]) {
      try {
        await sharp(svg, {density, limitInputPixels: false})
          .resize(%d, %d, {fit: 'fill', kernel: 'lanczos3'})
          .png({palette: true, colours: %d, dither: 0}).toFile(png);
        break;
      } catch (e) { if (density === 72) throw new Error(svg + ': ' + e.message); }
    }
  }
})().catch(e => { console.error(e.message); process.exit(1); });
""" % (W, H, COLOURS)


def same_files(folder, files):
    """Stops unless `files`, of the source `folder`, are the ones CONTENTS says."""
    lines = []
    for path in sorted(files, key=lambda p: p.name):
        body = path.read_bytes().replace(b"\r\n", b"\n")     # as git stores it, whatever checked it out
        lines.append("%s %s\n" % (hashlib.sha1(b"blob %d\0" % len(body) + body).hexdigest(), path.name))
    found = hashlib.sha256("".join(lines).encode()).hexdigest()
    if found != CONTENTS[folder]:
        sys.exit("%s: these are not the files this script names (%d files, %s)" % (folder, len(lines), found))


def codes(table):
    """The two-letter codes in one of map-n-flag's generated tables."""
    found = re.findall(r'\{\s*"([A-Z]{2})"\s*,', table.read_text(encoding="utf-8"))
    if not found or len(set(found)) != len(found):
        sys.exit("%s: no codes read, or one twice" % table)
    return sorted(found)


def packed(png):
    """One flag as (palette of R, G, B, A bytes, its pixels compressed). The
    palette is sorted, so the file does not depend on the order the quantiser
    found the colours in."""
    img = Image.open(png)
    if img.size != (W, H):
        sys.exit("%s: %s" % (png, img.size))
    raw = img.convert("RGBA").tobytes()
    pixels = [raw[i:i + 4] for i in range(0, len(raw), 4)]
    pixels = [p if p[3] else b"\0\0\0\0" for p in pixels]
    palette = sorted(set(pixels), key=lambda p: (p[3], p[0] * 3 + p[1] * 6 + p[2], p))
    if len(palette) > 256:
        sys.exit("%s: %d colours" % (png, len(palette)))
    at = {p: i for i, p in enumerate(palette)}
    body = bytes(at[p] for p in pixels)
    pack = zlib.compressobj(9, zlib.DEFLATED, -15, 9)
    return palette, pack.compress(body) + pack.flush()


def flags(args, countries, states):
    icons = args.sources / "flag-icons" / "flags" / "4x3"
    region = args.sources / "region-flags" / "svg"
    wanted = [(0, c, icons / (c.lower() + ".svg")) for c in countries]
    wanted += [(1, c, (args.sources / "commons" if c in NEW_FLAGS else region) / ("US-%s.svg" % c)) for c in states]
    missing = [str(svg) for _, _, svg in wanted if not svg.exists()]
    if missing:
        sys.exit("no original for: " + ", ".join(missing))
    for folder in ("flag-icons", "region-flags", "commons"):
        same_files(folder, [svg for _, _, svg in wanted if args.sources / folder in svg.parents])
    entries, blobs = [], []
    with tempfile.TemporaryDirectory() as tmp:
        pngs = [Path(tmp) / ("%d-%s.png" % (kind, code)) for kind, code, _ in wanted]
        jobs = Path(tmp) / "jobs.json"
        jobs.write_text(json.dumps([[str(svg), str(png)] for (_, _, svg), png in zip(wanted, pngs)]))
        subprocess.run(["node", "-e", RASTERISE, str((args.sharp / "node_modules" / "sharp").resolve()),
                        str(jobs)], check=True)
        for (kind, code, _), png in zip(wanted, pngs):
            palette, body = packed(png)
            entries.append((kind, code, len(palette), len(body)))
            blobs.append(b"".join(palette) + body)
        if args.sheet:
            sheet(args.sheet, pngs)
    source = ("flag-icons %s MIT; region-flags %s public domain; %s Wikimedia Commons "
              "public domain" % (FLAG_ICONS, REGION_FLAGS, " ".join(NEW_FLAGS))).encode()
    # The header, the index, then each flag's palette and pixels.
    offset = 16 + len(source) + 12 * len(entries)
    total = offset + sum(len(b) for b in blobs)
    head = struct.pack("<4sIHHHH", b"BFLG", total, len(entries), W, H, len(source)) + source
    index = b""
    for (kind, code, colours, size), blob in zip(entries, blobs):
        index += struct.pack("<B2sBII", kind, code.encode(), colours - 1, offset, size)
        offset += len(blob)
    FLAGS_OUT.parent.mkdir(exist_ok=True)
    FLAGS_OUT.write_bytes(head + index + b"".join(blobs))
    print("%s: %d flags, %d KB" % (FLAGS_OUT.relative_to(ROOT), len(entries), FLAGS_OUT.stat().st_size // 1024))


def sheet(out, pngs):
    cols, w, h = 16, 120, 90
    page = Image.new("RGB", (cols * (w + 8) + 8, math.ceil(len(pngs) / cols) * (h + 8) + 8), (128, 128, 128))
    for i, png in enumerate(pngs):
        img = Image.open(png).convert("RGBA").resize((w, h), Image.LANCZOS)
        page.paste(img, (8 + i % cols * (w + 8), 8 + i // cols * (h + 8)), img)
    page.save(out)


def outline(feature, west_end=None):
    """A state's rings in map-n-flag's pixels, and the outline's size in them:
    render_state_maps.py's projection and crop, without the picture and without
    what lies west of `west_end`."""
    geometry = feature["geometry"]
    polygons = [geometry["coordinates"]] if geometry["type"] == "Polygon" else geometry["coordinates"]
    rings = [[(p[0], p[1]) for p in ring] for polygon in polygons for ring in polygon]
    if west_end is not None:
        rings = [ring for ring in rings if max(x for x, _ in ring) > west_end]
    lons = [x for ring in rings for x, _ in ring]
    if min(lons) < 0 < max(lons) and max(lons) - min(lons) > 180:   # Alaska crosses the date line
        rings = [[(x + 360 if x < 0 else x, y) for x, y in ring] for ring in rings]
        lons = [x for ring in rings for x, _ in ring]
    lats = [y for ring in rings for _, y in ring]
    west, north = min(lons), max(lats)
    narrow = math.cos(math.radians((min(lats) + north) / 2))
    wide, tall = (max(lons) - west) * narrow, north - min(lats)
    k = MAP_BOX / max(wide, tall)
    out = []
    for ring in rings:
        ring = ring[:-1] if ring[0] == ring[-1] else ring
        pts = simplify([((x - west) * narrow * k, (north - y) * k) for x, y in ring], MAP_TOLERANCE)
        if len(pts) >= 3:
            out.append(pts)
    return out, wide * k, tall * k


def maps(args, states):
    path = args.sources / "natural-earth" / "ne_10m_admin_1_states_provinces.geojson"
    same_files("natural-earth", [path])
    features = {f["properties"].get("iso_3166_2"): f
                for f in json.loads(path.read_text(encoding="utf-8"))["features"]}
    shapes = []
    for code in states:
        rings, w, h = outline(features["US-" + code], WEST_END.get(code))
        shapes.append((code, rings, w, h, False))
    text = emit_shapes(header_for(".cpp"),
                       "GENERATED by tools/gen_sharp_art.py from Natural Earth %s's\n"
                       " * public domain admin 1 outlines (1:10m): do not edit." % NATURAL_EARTH, shapes, "STATE_SHAPES")
    text += "\nconst char STATE_SHAPE_CODES[] = \"%s\";\n" % "".join(states)
    text += "const uint8_t STATE_SHAPES_COUNT = %d;\n" % len(states)
    MAPS_OUT.write_text(text, encoding="utf-8", newline="\n")
    print("%s: %d outlines, %d points" % (MAPS_OUT.relative_to(ROOT), len(shapes),
                                          sum(len(r) for s in shapes for r in s[1])))


def small(args, countries, states):
    """map-n-flag's flags, by its own names for them and from its own pixels:
    nothing of the originals is in this, so a large flag under another's code
    does not agree with it."""
    text = "".join(p.read_text(encoding="utf-8") for p in sorted(args.map_n_flag.glob("mnf_*flag_data_*.cpp")))
    data = {name: bytes(int(v, 16) for v in re.findall(r"0x[0-9A-Fa-f]{2}", body)) for name, body in
            re.findall(r"uint8_t (mnf_\w+)_data\[\d+\] = \{(.*?)\};", text, re.S)}
    across, down, cell = 8, 6, 10       # of 80x60
    rows = []
    for kind, code in [(0, c) for c in countries] + [(1, c) for c in states]:
        blob = data[("mnf_flag_" if kind == 0 else "mnf_state_flag_") + code.lower()]
        if len(blob) != 64 + 40 * 60:
            sys.exit("%s: not 80x60" % code)
        palette = [[(blob[i * 4 + 2 - ch] * blob[i * 4 + 3] + 255 * (255 - blob[i * 4 + 3])) / 255
                    for ch in range(3)] for i in range(16)]        # B, G, R, A, on white
        colours = []
        for cy in range(down):
            for cx in range(across):
                got = [palette[blob[64 + y * 40 + x // 2] >> (0 if x & 1 else 4) & 15]
                       for y in range(cy * cell, (cy + 1) * cell) for x in range(cx * cell, (cx + 1) * cell)]
                colours.append("%02X%02X%02X" % tuple(round(sum(p[ch] for p in got) / len(got)) for ch in range(3)))
        rows.append('    {%d, "%s", "%s"},' % (kind, code, "".join(colours)))
    SMALL_OUT.write_text(
        header_for(".h") + "#pragma once\n\n"
        "/* GENERATED by tools/gen_sharp_art.py from map-n-flag's small flags, by its\n"
        " * own names for them: do not edit. Each is eight by six colours, RRGGBB, each\n"
        " * the middle of ten by ten of its pixels on white. */\n"
        "struct SmallFlag { unsigned char kind; const char* code; const char* colours; };\n"
        "constexpr int SMALL_ACROSS = %d, SMALL_DOWN = %d;\n"
        "constexpr SmallFlag SMALL_FLAGS[] = {\n" % (across, down) + "\n".join(rows) + "\n};\n",
        encoding="utf-8", newline="\n")
    print("%s: %d flags" % (SMALL_OUT.relative_to(ROOT), len(rows)))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--sources", type=Path, required=True)
    ap.add_argument("--sharp", type=Path, required=True)
    ap.add_argument("--map-n-flag", type=Path, required=True)
    ap.add_argument("--sheet", type=Path)
    args = ap.parse_args()
    countries = codes(args.map_n_flag / "mnf_table.cpp")
    states = codes(args.map_n_flag / "mnf_state_table.cpp")
    flags(args, countries, states)
    maps(args, states)
    small(args, countries, states)


if __name__ == "__main__":
    main()
