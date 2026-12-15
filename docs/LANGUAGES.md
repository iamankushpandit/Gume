# Languages

Braino's screens can be read in English, Spanish, French, Hindi and Russian.
The system screens are translated: the launcher and every game's title, the
splash, the player picker, Settings, Wi-Fi, Scores, System Info, About, Nearby,
the lock screen, notices, *Carry on?*, the first start's setup and the tour. **The games themselves are still in
English.** This page is for three people: one correcting a translation, one
adding a language, and one converting a game.

**Every translation here is a machine draft.** Nobody who speaks Spanish,
French, Hindi or Russian has read them yet. A reader is worth more to this
project than any code in it.

## Correcting a translation

Open `lang/es.po`, `fr.po`, `hi.po` or `ru.po` in Poedit or any text editor.
Each entry is the English (`msgid`), the translation (`msgstr`) and, until
somebody has read it, the mark `#, fuzzy`. **Taking the mark off is how you say
it is right.** A marked entry is still used on the console.

- **Write for a young player**: short words, spoken to informally.
- **`%s`, `%d` and `%u` are filled in by the console** -- a name, a number.
  Keep every one, in the same order. The check refuses anything else.
- **`\n` is a line break** the screen needs. Lines also wrap by themselves.
- **A button is narrow.** The check measures every string whose space is known
  and says how many pixels it is over. If it does not fit, choose a shorter
  word rather than an abbreviation.
- **An entry left empty is drawn in English.** One that should be the same as
  the English says so by repeating it.

Then rebuild the tables and check, from the repository:

```bash
python3 tools/gen_lang.py      # Linux, or WSL on Windows
python tools/check_lang.py
```

To see it, build the PC program and run it with `BRAINO_TEXT=board`, which
draws the letters a board draws. `BRAINO_FIT_LOG=1` prints every text that was
cut. See [host/CLAUDE.md](../host/CLAUDE.md).

## Converting a game

1. **Wrap each string where it is drawn**: `Lang::tr("Try again")`. A format is
   translated whole, `snprintf(line, sizeof(line), tr("Level %u"), level)`,
   never built from pieces: word order is not English's.
2. **Keep English until the moment it is drawn.** A table, a member or a
   constant holds the English, marked `Lang::key("Try again")` so the tools
   find it, and the draw call does `tr(text_)`. Translated text depends on the
   language that is current; kept past a change of language it draws as noise.
3. **Never translate data**: a player's name, a word the game teaches, a chess
   square, a score key, a log line. In the Spanish game the words are the
   lesson; its buttons are not.
4. **A word with two meanings takes a context**: `trc("a colour", "Orange")`.
5. **Measure, never count.** A letter may be two bytes. Cut with
   `Ui::fitInto()` or `LangText::copy()`, wrap with `Ui::wrapLines()` or
   `Ui::drawLines()`, and step lines by `Lang::lineHeight(font)`, because Hindi
   is taller. Leave a third more width than the English needs.
6. `python3 tools/gen_lang.py --sync` adds the new strings to the four files.
   Translate them, run `gen_lang.py` again, then
   `python tools/check_lang.py --update-baseline`. From then on the file is
   held to it: a new English string drawn without `tr()` fails the check.
7. If a label sits in a space of a known width, add it to
   `tools/lang_fit.py`, so the next translation is measured too.
8. Play it in all five, in both orientations.

## Adding a language

1. Append it to `Lang::Id` (`src/ui/Lang.h`) and to the names in
   `src/ui/Lang.cpp`. **Append, never insert**: the number is stored.
2. Append it to `LANGUAGES` in `tools/lang_catalog.py`, in the same order.
3. `python3 tools/gen_lang.py --sync` writes the new `.po`. Translate it.
4. `python3 tools/gen_lang.py`. If it stops because a letter is missing, the
   typeface needs it: [host/fonts/README.md](../host/fonts/README.md). If the
   alphabet does not sort as its characters are numbered, say how in
   `sort_entries()`.

The Settings button, the console's `set language` and the launcher's rail of
letters follow by themselves. The rail holds 22 letters at most on a 320x240
screen, and the check refuses a language whose titles start with more: choose
titles that share first letters, as Hindi's do.

A script written right to left, such as Arabic or Urdu, needs the layouts
turned round as well and is not supported. Chinese and Japanese take about 120
bytes a character at the three sizes, so some 70 KB for 600 characters before
a word of text (worked out, not measured).

## Seeing every screen in a language

`docs/lang-sheets/` holds every system screen in each language, photographed
from the PC build: `<language>-<panel>-<land|port>-<a|b|c|d>.png`, where *a* is
Settings, Wi-Fi, Nearby, Scores and Profiles, *b* System Info and About, *c* a
game's splash, Carry on?, the lock screen and every launcher page, and *d* the
first start's setup and the tour. The panels are 320x240 and 480x320; *d* has
no portrait at 480x320. A native reader correcting a translation
should start there: it shows where each string lands and how much room it has.

## How it is stored, and what it costs

The strings are tables in the app itself, built from the `.po` files. A 32-bit
hash of the English finds the string, so the English is not stored twice, and
the letters a language uses most take one byte each. Measured on the 956
strings of the system screens:

| | Bytes | For each byte of English |
|---|---:|---:|
| The English (already in the source) | 16,175 | 1.00 |
| Spanish | 18,582 | 1.15 |
| French | 18,499 | 1.14 |
| Hindi | 16,017 | 0.99 |
| Russian | 16,971 | 1.05 |
| The hashes, shared by all four | 4,064 | |
| The letters: 125 characters and 137 Hindi shapes, at three sizes | 15,210 | |
| **All four languages** | **89,343** | |

**Why not a partition of their own?** It was the alternative, and it buys
nothing. The bytes are the same wherever they sit. A fifth part to flash is a
fifth part that can be missing or older than the app beside it, so every
string would need a version check and an English fallback for a broken set. If
the app runs out of room, the same 448 KB of data partition can be handed to
`app0` instead, with no new failure to handle.

### What the games would cost

Counted from the source, each different string once:

| What | English | One language more | All four |
|---|---:|---:|---:|
| Every game's buttons, questions and messages (about 2,400 strings) | 35 KB | 35 to 41 KB | about 165 KB |
| The facts in Botany, Animals, Human Body and Space (about 4,500 strings) | 133 KB | 135 to 155 KB | about 610 KB |

Both rows include four bytes a string for the hashes in the last column. The
letters are already there, except a few more Hindi shapes. Not counted, because
they are the lesson and stay as they are: the GRE words, the Crossword's and
Word Search's words, Mirabble's word lists and the Spanish game's phrases.

The app partition is 3,584 KB. **All four languages of the games' own text do
not fit in what is left of it, and the facts do not fit at all.** Before the
games are converted, somebody has to choose between a larger `app0` (taken from
the practice history's partition), an image that carries English and one other
language, and translating some games only.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
