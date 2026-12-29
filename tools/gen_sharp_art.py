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

Nothing here reaches an ESP32 board.

The originals are not in the repository and nothing is fetched. They are
three folders in one place, at the commits below:

  flag-icons/     lipis/flag-icons (MIT)                       FLAG_ICONS
  region-flags/   fonttools/region-flags (public domain)       REGION_FLAGS
  natural-earth/  ne_10m_admin_1_states_provinces.geojson (public domain)

A flag is stretched to 4:3 and an outline projected and cropped exactly as
map-n-flag's own tools do it, so each lands where the small one does.

  python tools/gen_sharp_art.py --sources <folder> --sharp <folder with
         node_modules/sharp> --map-n-flag <map-n-flag's src folder>

Needs Node with the `sharp` package (it draws the SVGs) and Pillow. Look at
the flags after running it: --sheet <png> draws every one on one sheet.
"""
import argparse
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

FLAG_ICONS = "293bf30c"      # lipis/flag-icons
REGION_FLAGS = "c7f54514"    # fonttools/region-flags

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
    wanted += [(1, c, region / ("US-%s.svg" % c)) for c in states]
    missing = [str(svg) for _, _, svg in wanted if not svg.exists()]
    if missing:
        sys.exit("no original for: " + ", ".join(missing))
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
    source = ("flag-icons %s MIT; region-flags %s public domain" % (FLAG_ICONS, REGION_FLAGS)).encode()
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
    features = {f["properties"].get("iso_3166_2"): f
                for f in json.loads(path.read_text(encoding="utf-8"))["features"]}
    shapes = []
    for code in states:
        rings, w, h = outline(features["US-" + code], WEST_END.get(code))
        shapes.append((code, rings, w, h, False))
    text = emit_shapes(header_for(".cpp"),
                       "GENERATED by tools/gen_sharp_art.py from Natural Earth's public domain\n"
                       " * admin 1 outlines (1:10m): do not edit.", shapes, "STATE_SHAPES")
    text += "\nconst char STATE_SHAPE_CODES[] = \"%s\";\n" % "".join(states)
    text += "const uint8_t STATE_SHAPES_COUNT = %d;\n" % len(states)
    MAPS_OUT.write_text(text, encoding="utf-8", newline="\n")
    print("%s: %d outlines, %d points" % (MAPS_OUT.relative_to(ROOT), len(shapes),
                                          sum(len(r) for s in shapes for r in s[1])))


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


if __name__ == "__main__":
    main()
