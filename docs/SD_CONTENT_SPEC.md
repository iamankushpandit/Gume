# SD Content Spec

Put all files under a `games` folder at the root of the microSD card.

```text
/games
  /memory
    default.json
```

The `games` folder is used only for Memory's settings. Counting read a number range
from `/games/counting/default.json` until it became a course with levels of
its own; a file left there is ignored.

Games from a card are a different folder, `apps`, also at the root of the
card: one folder a game, holding `game.txt`, `game.wasm` and the `saves`
folder the game writes its scores into. `src/wasm/CardGame.h` defines the
listing, and the README's "Games from a card" says what a player sees. The
card is FAT32, and the same card works in every console that takes card
games: a board's slot, the RG40XX V's second slot, a USB card reader or
stick on a Raspberry Pi, or an Android tablet's card slot or USB stick (not
the Meta Portal+, which takes none).

A line of `game.txt` that starts with `#` is a comment. The games this
repository ships keep their licence notice there, in the copy beside the
source and in the copy a release packs (`braino-<version>-card-games.zip`,
which holds `apps/` ready to unzip at the top of a card); the packed copy
adds `memory` and the `sha256` of its `game.wasm`, which the console checks
before it runs the game.

A game may have files of its own beside those, `data1.bin` to `data8.bin`,
1 MB together at the most, which it reads a piece at a time. The SHA-256 of
each is written into the `game.wasm` as it is packed, so they are approved
with it, and a game with one of them changed or missing does not start. The
tools that pack a game write that list; for one compiled by hand,
`python tools/game_maker/card.py files <folder>` does, after every change to
`game.wasm` or to a file. A `game.wasm` with no list can read none of them.

On a board the card is mounted for each read and given back, so a card may
be put in or taken out while the console is on; the RG40XX V and an Android
tablet watch for it too. A Raspberry Pi reads its cards once, as it starts,
and again when the administrator starts or stops playing.

Only the administrator's session finds new games. While anybody else plays,
the console opens only the folders of games the administrator has given to
a player; any other folder is passed over by its name, and nothing in it is
read until the administrator plays.

A game given is that file. When the administrator gives a game to a player,
the console keeps the SHA-256 of its `game.wasm` beside its id (in the
console's own storage, for at most 32 games). Every time a folder is read the
file is hashed and compared, and again when the game is loaded. If it no
longer matches, the game counts as new: no player has it, and the
administrator's next look takes it out of every player's games list and
shows it as *Waiting* in Expansions until it is given again, which approves
the file it has then. A `sha256` line in `game.txt` must name the file
beside it, or the game is refused; a listing without one gets the file's
hash when the game is given. Games given before approvals covered the file
keep working, and take their file's hash once, at the administrator's next
look.

A console keeps what it approved for 32 games at most, from every card it
has seen. One more is refused as the administrator ticks it, in Profiles, in
the first-time setup or over the cable, with the reason, and so is a game
whose approval the console's storage has no room for. Taking a game back from
every player who has it makes room; its card has to be in for that.

Before a game that Braino has not signed is given for the first time, the
administrator is asked: it is not signed, and whether to trust where it came
from and whether it runs well on this console is theirs to answer. The
approval is what remembers the answer: while a player has the game, another
can be given that exact file without asking. A changed file asks again, and so
does a game that was taken back from every player.
No game is signed yet, so every game asks.

A signed game's listing ends with two lines, after its `sha256` line:

```text
publisher = braino-1
signature = 1 <128 lower-case hex digits>
```

`braino-1` is which of Braino's public keys (`src/wasm/CardKeys.h`), and the
`1` before the digits is the kind of signature: ECDSA on the curve P-256, r
and then s. What is signed is the SHA-256 of `braino-card-game-1` and a line
feed, followed by every byte of `game.txt` before the signature's line,
exactly as they lie on the card: line ends, comments and all. So the
signature is the last line, with nothing after it but its line end, and a
signed listing is never edited again: sign it again instead.

| The listing | The console |
|---|---|
| no signature, a kind or a key it does not know, or a key that was retired | the game is not signed by Braino, and the administrator is asked |
| one of Braino's keys, and the signature holds | signed by Braino: nothing is asked |
| one of Braino's keys, and it does not hold; or a second `publisher`, `sha256` or `signature` line, no `sha256` line, or anything after the signature | the game is not played: *Changed after it was signed. Copy it again.* |

`python tools/card_sign.py check <folder>` says which. `card_sign.py sign`
writes the lines, on Windows, with a key that stays in Windows' own key
store; it makes no key and refuses without one.

A file is approved as the administrator gives the game, and in no other way.
A game a player is found to have been given with no approval kept for it --
the power went between the two -- is taken back, to be given again. A game
the console refuses cannot be given until its listing is put right. And a
game whose `id` a player's list could not tell from that of a game already
given (the list keeps 14 bits of it) is refused: name it something else.

Only a game in its own folder, with a `game.txt` that passes the listing's
checks, is listed or run. A loose `<name>.wasm` at the top of `apps` is
ignored by every console a player is given: it has no listing to check and
nowhere of its own to keep what it saves. It is the bench's form, used only
by the `wasmspike*` images and a PC build made with
`-DBRAINO_CARD_BENCH=ON` (`src/wasm/CardBench.h`). A game keeps everything it
saves in its folder's `saves`, and nothing on the console: no card game
writes to the console's own storage, and a console a player is given writes
no log file for a card game either.

## Memory Game Config

Location: `/games/memory/default.json`

```json
{
  "type": "memory_config",
  "rows": 4,
  "cols": 6,
  "symbols": ["A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L"]
}
```

Rules:

- `rows` must be 2-4.
- `cols` must be 2-6.
- `rows * cols` must be even.
- The firmware uses up to 12 pairs.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
