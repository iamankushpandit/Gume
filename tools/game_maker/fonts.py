# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The two fonts a game's words are drawn in, for the maker's own player.

They are TFT_eSPI's font 1 (glcdfont.c) and font 2 (Font16.c), the library
the console draws with, read from the copy setup downloads for the PC build.
Nothing of them is kept in this repository. Where that copy is missing the
player draws a bar where a word stands, and the page says so.
"""

import json
import re
from pathlib import Path

import local


def folder():
    """TFT_eSPI's Fonts folder: setup's copy, or PlatformIO's in a checkout."""
    places = [local.TOOLCHAIN / "src" / "tft_espi" / "Fonts"]
    places += sorted((local.ROOT / ".pio" / "libdeps").glob("*/TFT_eSPI/Fonts"))
    return next((p for p in places if (p / "Font16.c").exists() and (p / "glcdfont.c").exists()), None)


def _numbers(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    return [int(n, 0) for n in re.findall(r"0x[0-9A-Fa-f]+|\b\d+\b", text)]


def read(fonts):
    """{"f1": 1280 column bytes, "f2w": 96 widths, "f2": 96 lists of rows}."""
    one = (Path(fonts) / "glcdfont.c").read_text(encoding="utf-8", errors="replace")
    f1 = _numbers(one[one.index("{") + 1:one.rindex("}")])
    two = (Path(fonts) / "Font16.c").read_text(encoding="utf-8", errors="replace")
    # The library's own choice for the grave accent: the first of the two rows.
    two = re.sub(r"#ifdef TFT_ESPI_GRAVE_IS_DEGREE(.*?)#else.*?#endif", r"\1", two, flags=re.S)
    widths = re.search(r"widtbl_f16\[96\]\s*=[^{]*\{(.*?)\};", two, re.S)
    letters = {}
    for code, body in re.findall(r"chr_f16_([0-9A-Fa-f]{2})\[\d+\]\s*=[^{]*\{(.*?)\};", two, re.S):
        letters.setdefault(int(code, 16), _numbers(body))
    return {"f1": f1, "f2w": _numbers(widths.group(1)),
            "f2": [letters.get(n, []) for n in range(32, 128)]}


def load():
    """The fonts, or None where there is no copy of the library."""
    at = folder()
    return read(at) if at else None


def as_file():
    """The fonts as a file for Node and the page, made once, or None."""
    out = local.WORK / "build" / "fonts.json"
    if not out.exists():
        got = load()
        if not got:
            return None
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(json.dumps(got), encoding="utf-8")
    return out
