# Languages

Braino's screens can be read in English, Spanish, French, Hindi,
Russian and Brazilian Portuguese.

## Is Spanish, French, Hindi, Russian or Portuguese your first language?

**Every translation here is a machine draft, and needs a reader who speaks the
language.** Telling us what sounds wrong is worth more to this project than any
code in it, and it takes no programming and no git.

1. **Put Braino in your language.** Install it from
   [the website](https://iamankushpandit.github.io/Gume/). A new console asks
   for the language first. On one already in use, the administrator chooses it
   in *Settings -> Device*, on the button with the language's own name.
2. **Use it, and read.** On a Raspberry Pi and an RG40XX V the games are
   translated too. On the ESP32 boards and the Attaky the games stay in
   English, and everything around them is in your language. With no console,
   read [the pictures of the screens](lang-sheets): `es` is Spanish, `fr`
   French, `hi` Hindi, `ru` Russian, `pt` Portuguese. Some are older than what
   a console shows now.
3. **Tell us what sounds wrong.**
   [Open an issue](https://github.com/iamankushpandit/Gume/issues/new?template=bug_report.yml&title=Translation%3A%20)
   and write under *What happened*: the language, the screen or the game, what
   it says, and what you would say instead. One sentence is enough. A photo of
   the screen helps, with no player's name in it. If the form asks something
   you cannot answer, write the same in
   [Discussions](https://github.com/iamankushpandit/Gume/discussions).

## What is translated

The system screens are translated: the launcher and every game's title, the
splash, the player picker, Settings, Wi-Fi, Scores, System Info, About, Nearby,
the lock screen, notices, *Carry on?*, the first start's setup and the tour.
**The games are translated on Linux and Android** -- the PC program, the
card images and the tablets -- facts, element and country names included.
**On the ESP32 boards the games stay in English**, because there is no room
for all of them (see "What the games cost", below).

The rest of this page is for whoever works on the files: to correct a
translation there, to add a language, or to convert a game.

## Correcting a translation

Open `lang/es.po`, `fr.po`, `hi.po`, `ru.po` or `pt.po` in Poedit or any text editor.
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

To see it, build the PC program with `-DBRAINO_TEST_HOOKS=ON` and run it with `BRAINO_TEXT=board`, which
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
   A quiz's answers have no context, so give the second meaning English of its
   own ("Leaf veins" beside "Veins"), and write an answer that fits every
   question it stands under: the test counts equal answers, not wrong grammar.
5. **Measure, never count.** A letter may be two bytes. Cut with
   `Ui::fitInto()` or `LangText::copy()`, wrap with `Ui::wrapLines()` or
   `Ui::drawLines()`, and step lines by `Lang::lineHeight(font)`, because Hindi
   is taller. Leave a third more width than the English needs.
6. `python3 tools/gen_lang.py --sync` adds the new strings to the five files.
   Translate them, run `gen_lang.py` again, then
   `python tools/check_lang.py --update-baseline`. From then on the file is
   held to it: a new English string drawn without `tr()` fails the check.
7. If a label sits in a space of a known width, add it to
   `tools/lang_fit.py`, so the next translation is measured too.
8. Play it in all six, in both orientations, on the PC build:
   `python3 tools/walk_test.py <braino> --only guest --language Hindi`
   opens every game in that language and photographs it.

A header that is host-tested (a `...Course.h`) cannot call `Lang::tr()`,
because the test links no tables. Its functions take the translation as a
parameter named `tr`, `Lang::Words tr = Lang::asIs`, so the test gets the
English and the game passes `Lang::tr`; the parameter's name is what lets the
tools find the strings inside it. A table of names drawn somewhere else -- an
element, a capital -- is marked `Lang::key()` by the generator that writes it,
and a name that comes from a library (the countries, from map-n-flag) is
written into a file of keys of its own (`tools/gen_country_names.py`).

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
letters follow by themselves. On a 320x240 screen the rail holds 31 letters at
most, and the check refuses a language whose titles start with more. Past 20
it takes a third column and the tiles are narrower for it, as in Hindi: choose
titles that share first letters where you can.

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
the letters a language uses most take one byte each. Measured on the 1,186
strings of the system screens:

| | Bytes | For each byte of English |
|---|---:|---:|
| The English (already in the source) | 22,279 | 1.00 |
| Spanish | 23,965 | 1.08 |
| French | 24,061 | 1.08 |
| Hindi | 20,776 | 0.93 |
| Russian | 21,769 | 0.98 |
| Portuguese | 23,756 | 1.07 |
| The hashes, shared by all five | 4,744 | |
| The letters: 128 characters and 136 Hindi shapes, at three sizes | 15,360 | |
| **All five languages** | **134,431** | |

**Why not a partition of their own?** It was the alternative, and it buys
nothing. The bytes are the same wherever they sit. A fifth part to flash is a
fifth part that can be missing or older than the app beside it, so every
string would need a version check and an English fallback for a broken set. If
the app runs out of room, the same 448 KB of data partition can be handed to
`app0` instead, with no new failure to handle.

### What the games cost

`tools/gen_lang.py` writes two sets of tables from the same `.po` files:

| Set | Files | Strings | All five languages |
|---|---|---:|---:|
| The boards | `src/ui/LangStrings.cpp`, `src/ui/LangGlyphs.cpp` | 1,186 | 134,431 bytes |
| Linux and Android | `host/src/HostLangStrings.cpp`, `HostLangGlyphs.cpp` | 8,972 | 1,195,966 bytes |

A string belongs to the boards' set if anything but a game draws it
(`device_keys()` in `tools/lang_catalog.py`); the rest is the games'. A game
no ESP32 image carries (`[esp32_games_out]` in `platformio.ini`) keeps its
title and subtitle there, because its dimmed tile shows them, and nothing
else. The
Linux and Android build compiles its own pair in place of the boards'
(`host/cmake/BrainoSources.cmake`, and `check_platforms.py` knows the pair is
replaced). So a game on a board calls `Lang::tr()` like any screen and gets
its English back, unless the same English is also a system screen's string
("Back", "Level %u"), which is translated there too.

The boards' app partition is 3,584 KB and about 78 KB of it is free. Making
the games translatable cost the boards about 19 KB of it even though they
draw the games in English: every `tr()` call and the larger buffers are there
on every platform. The games'
strings in all five languages would be about 1,037 KB more (the Linux and
Android tables less the boards'), most of it the facts in Botany, Animals, Body Systems,
Human Body and Space. The choices if the
boards are to have them too: a larger `app0` taken from the practice
history's partition (enough for the games' words, never the facts), an image
that carries English and one other language, or some games only.

Not translated, because they are the lesson: the GRE words, the Crossword's
and Word Search's words, Mirabble's words, the Spanish game's phrases, the
letters traced and signed, US state names and element symbols. In the
group games on a television (Linux and Android), the words that are played
with: the word drawn in Draw and guess, Bluff quiz's questions and answers,
Spelling bee's words and the sentence each is read in, and Name one's
answers -- the answers are typed on a phone and checked against English, and
the questions belong with them. Everything around them, on the
television and on the phones, is translated, and the lobby says the words
are English.

The phones are sent UTF-8, and the television draws the firmware's own
encoding: `host/src/HostLangUtf8.cpp` turns one into the other, reading
Hindi's pre-shaped words back through a table `tools/gen_lang.py` writes
beside the host's glyphs (`test/host/party_lang_test.cpp` reads every
translation back). The page's own words -- buttons, help, placeholders --
are a table in the page, `T` in `host/src/HostPhonePage.h`, and
`tools/check_phone_page.py` fails while any of them is missing a language.
<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
