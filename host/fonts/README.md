# host/fonts/

The typeface the Linux build draws its text in, at the panel's own
resolution, instead of the ESP32's bitmap fonts. It is compiled into the
`braino` binary (`host/cmake/EmbedFont.cmake`), so every Linux build -- the
PC program, the RG40XX V and Raspberry Pi images, the Android program and
the web build -- carries it without installing anything.

**The ESP32 boards carry part of it too.** Their own bitmap fonts are English
only, so `tools/gen_lang.py` draws the accented, Cyrillic and Hindi letters
the translations use from this same file, at the panel's three text sizes,
into `src/ui/LangGlyphs.cpp`. See [docs/LANGUAGES.md](../../docs/LANGUAGES.md).

| File | What it is |
|---|---|
| `FreeSans-Braino.ttf` | GNU FreeFont's FreeSans, cut down to the characters the firmware can draw |
| `COPYING` | GNU FreeFont's licence: the GNU GPL, version 3, as shipped with the font |

## Licence

GNU FreeFont is free software under the **GNU General Public License,
version 3 or (at your option) any later version**, with the **font
exception**: a document that embeds the font is not thereby covered by the
GPL. That is the same licence family as Braino (GPL-3.0-or-later), so the
font and the program that embeds it are under compatible terms with no
further conditions. The full text is `COPYING` beside this file.

Copyright of the typeface: the GNU FreeFont contributors
(<https://www.gnu.org/software/freefont/>), as listed in the release's
`AUTHORS` and `CREDITS`.

## Where it came from, and what was changed

- Source: `https://ftp.gnu.org/gnu/freefont/freefont-ttf-20120503.zip`,
  SHA-256 `7c85baf1bf82a1a1845d1322112bc6ca982221b484e3b3925022e25b5cae89af`.
- `FreeSans.ttf` in it: SHA-256
  `c80858440d8fb618e0ac5ff6f16251dbfa6b3316f00f3cdd17d477297dd87b04`, 1,563,256
  bytes.
- **Modified**, with fontTools 4.59.0, in two steps. The whole font is 1.5 MB
  and the firmware draws a few alphabets of it.

  First, the font's newer Devanagari rules (the `dev2` script) are taken out
  of its `GSUB` and `GPOS` tables, leaving the older `deva` ones. HarfBuzz
  takes the newer set where there is one, and in this font that set does not
  join a letter to the र after it: त्र, क्र, प्र and ट्र come out as two letters
  with a stroke between them. The older set joins them. (29 of the 851 Hindi
  words on the screens differ.)

  ```python
  from fontTools.ttLib import TTFont
  font = TTFont("FreeSans.ttf")
  for tag in ("GSUB", "GPOS"):
      scripts = font[tag].table.ScriptList
      scripts.ScriptRecord = [r for r in scripts.ScriptRecord if r.ScriptTag != "dev2"]
      scripts.ScriptCount = len(scripts.ScriptRecord)
  font.save("FreeSans-deva.ttf")
  ```

  Then it is cut down to Latin with the accents of the languages the screens
  come in, Cyrillic, Devanagari, and a few punctuation marks, arrows and math
  signs, with hinting removed:

  ```bash
  python -m fontTools.subset FreeSans-deva.ttf \
    --unicodes="U+0020-007E,U+00A0-00FF,U+0152-0153,U+0178,U+0400-045F,U+0900-097F,U+200C-200D,U+2013-2014,U+2018-201D,U+2022,U+2026,U+20AC,U+2190-2193,U+2212,U+00D7,U+00F7" \
    --no-hinting --layout-features='*' --layout-scripts=deva --name-IDs='*' \
    --name-legacy --output-file=FreeSans-Braino.ttf
  ```

  Result: SHA-256
  `47f05eefed657c6850f5d12744be453e4d344fc26b9b3aad0024e1a4f76954b6`, 61,372
  bytes. The font's own name table is kept unchanged.

To add a character, rerun both steps with it added to `--unicodes`, from the
same source file, update the hash here, and run `python3 tools/gen_lang.py`.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
