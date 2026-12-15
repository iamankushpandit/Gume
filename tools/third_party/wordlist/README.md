# Mirabble's word list: ENABLE

`words-2-8.txt` is every word of two to eight letters in **ENABLE**
(Enhanced North American Benchmark LEXicon), one per line, lower case,
sorted: 80,368 words. ENABLE is in the **public domain**; it was put there by
its compilers so that word games could share a list nobody owns.

It is kept verbatim, cut only by length, and carries no notice of this
project's for that reason: it is not this project's work.

- Taken from `enable1.txt` in
  [dolph/dictionary](https://github.com/dolph/dictionary) on 2026-12-01:
  172,823 words, SHA-256
  `3f16130220645692ed49c7134e24a18504c2ca55b3c012f7290e3e77c63b1a89`.
- Cut to two to eight letters because that is what the table on the console
  holds (`MAX_WORD_LEN` in `src/games/MirabbleWords.h`). A longer word is
  still playable; the game asks "Sure?" first.
- Nothing is filtered out. The owner chose that on 2026-12-01: the list
  decides what is a word, for the player and for the computer alike.

`tools/gen_mirabble_words.py` reads this file and writes the packed table,
`src/games/MirabbleWordTable.cpp`. Change the list here and regenerate; never
edit the table.

The tournament lists (TWL, Collins) are copyrighted and must not be put here.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
