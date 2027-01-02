# How it plays, page 4 of 7

[&larr; Back](03-03-phones-as-remotes-more.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](03-05-games-from-a-card-more.md)

<!-- page -->

### Games from a card

Braino's own games are built in. Most consoles can also play games somebody
else made, from a microSD card, with nothing installed and no restart:

- **Put the card in.** A card holds an `apps` folder with one folder a game:
  the game, a short listing that says what it is called and what it needs,
  and a `saves` folder the game keeps its scores in. Every console reads the
  same layout, from a card formatted FAT32, so one card works in all of
  them: [Putting a game on a card](03-06-putting-a-game-on-a-card.md#putting-a-game-on-a-card) says where it
  goes in each, and [the website shows it](https://iamankushpandit.github.io/Gume/cardgames.html).
- **The administrator sees it first.** A card's games appear on the
  administrator's launcher, marked with a card. Nobody else sees one until
  the administrator ticks it in that player's games list in Profiles, the
  same list that shows and hides the built-in games. Guest is never given
  one.
- **Only the administrator finds new games.** While anybody else is
  playing, Guest included, the console reads only the games on the card
  that the administrator has already given to a player. Any other game's
  folder is passed over by its name: its listing, its code and its saves
  are not opened at all. The next time the administrator plays, the console
  reads the whole card again and the new games appear on their launcher and
  in Expansions.
- **A game given is that file, not just that name.** When the administrator
  gives a game, the console keeps the SHA-256 of its `game.wasm` beside its
  name. If the file on the card changes -- a card swapped, a game copied
  over another with the same name -- the game is new again: the players it
  was given to lose it, and the administrator sees it as *Waiting* in
  Expansions and gives it again. A listing that names its file's SHA-256
  must name this file, or the game is not played at all. A game that keeps
  pictures or questions in files of its own, `data1.bin` and on, names them in
  its `game.wasm`, so the same approval covers them: with one of them changed
  or missing the game does not start.
- **A game Braino has not signed asks first.** Before such a game is a
  player's, the console tells the administrator: Braino has not signed it, give it only if you trust where it came
  from, it may not run well on this console, and it is at your own risk.
  *Not now* gives nothing; *Give it* gives it, and while any
  player has it, that file is given to another without asking. A changed file
  asks again, and so does one that was taken back from every player. Nothing is
  blocked, and a player is never asked. Expansions goes on showing the
  administrator, for each game, *Signed by Braino* or *Not signed by Braino*.
  No game is signed yet, so today every game from a card asks. A game given
  before this was added stays with its players, unasked.
- **What a signature says.** It covers every word of the game's listing, and
  through the SHA-256 in it the game's file, so neither can be changed
  afterwards. The console checks it by itself, with the public keys in
  [`src/wasm/CardKeys.h`](../../src/wasm/CardKeys.h), and asks nobody on the
  internet. A game that says Braino signed it and was changed since is not
  played: *Changed after it was signed. Copy it again.* A signature this
  version does not know is not an error: the game is *Not signed by Braino*.
  There is no key yet; two come first, one of them a spare.
- **A console remembers 32 games given from cards.** One more is refused as
  the administrator ticks it, and a notice says why, until one of them is
  taken back from the players who have it, with its card in the console. A
  game whose SHA-256 the console's storage has no room for is refused too.
- **Expansions** is the list of what the card brought: each game, what it
  needs, and whether this console plays it; for the administrator, which
  games wait to be given. A player sees only the games given to them; with
  none to show, they are asked whether the card is in and sent to the
  administrator. A game that needs something the
  console does not have (a touchscreen on a console with only buttons, say)
  is shown dimmed, and pressing it says what it needs and which consoles
  play it; or it is hidden, if the administrator hides those games.
- **Only a game in its own folder is played.** A game is its folder and its
  listing; a loose `.wasm` file with neither is ignored.

<!-- /page -->

---

[&larr; Back](03-03-phones-as-remotes-more.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](03-05-games-from-a-card-more.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
