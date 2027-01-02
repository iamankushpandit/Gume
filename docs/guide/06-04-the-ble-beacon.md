# Privacy, page 4 of 5

[&larr; Back](06-03-android.md) &middot; [Privacy](06-privacy.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](06-05-what-nearby-adds.md)

<!-- page -->

### The BLE beacon

The beacon is **off by default** and opt-in from *Settings -> Nearby -> Beacon*. When it is
on, the launcher header shows the Bluetooth sign -- drawn **only** while the radio
is genuinely advertising, so it is never a question of whether an icon looks
greyed out. It stands with this console's tag at the head of the header's
top row, in both orientations, and nothing else in the header moves as
it comes or goes.

With Nearby off, what goes on air is a device name and a hardware id. That is
all:

| AD type | Contents |
|---|---|
| Flags | LE General Discoverable, BR/EDR not supported |
| Complete Local Name | `Braino-A4F2` |
| Manufacturer Data | company `0xFFFF`, `"BR"`, layout version, two MAC bytes, flags |

The id is the last two bytes of the factory Bluetooth MAC -- a hardware serial,
stable so you can recognise your own device in a scanner. Nobody types it and it
is not derived from anything a player entered. Advertising is **non-connectable**:
there is no GATT server, so there is nothing to connect to.

**Consoles can play each other over it.** When players start a game from the
Chess, Go, Sea Battle, Ludo, Backgammon, Mancala, Mosaic, Mirabble or Vepoly lobby, each console advertises its latest turn: a
session number, a move number, two small numbers saying what was played, and
how far it has caught up with everyone else. In Chess the two numbers are
squares; in Ludo they are a seat and a token, in Backgammon the point a checker
left and the point it reached, in Mancala the pit that was sown, in Mosaic
which tiles were taken and the row they went to (the tiles themselves are never
sent), in Vepoly the choice made -- roll, buy,
pass, build, pay the Jail fine or end the turn -- and the street built on;
money and Lucky cards are never sent, and the dice are never sent at all
-- every console at the table works each roll out for itself and checks every
move against it. In Mirabble they are one tile's letter and square at a time,
and the racks are never sent: both consoles deal the same bag and refuse any
tile the other player does not hold. Nothing about the format is specific to one game, which is why
it talks about turns rather than pieces. That is all — no name, no profile and no
score travels with a move, and the moves occupy the same four bytes the best
score normally uses, because the advertisement is already full at 31 bytes.
Ludo seats up to four consoles; that uses the same turn, read by more consoles,
and adds nothing to what any one of them transmits.

**Each lobby shows the room.** Every console nearby is a row saying what it is
doing -- inviting you, asking somebody else, playing whom, or free -- all read
from what consoles already advertise. An invitation stays on the air until it
is answered or taken back, so the other player can take their time; Go's says
which rules and board it offers, inside the session number it already carries.
A game across consoles is saved as the console's, not the player's, so it is
still there after a change of player or a power cut, for Guest too.

**If the other console goes quiet, the game pauses and says so.** A battery
going flat or a young player walking into the next room cannot send anything, so the
only sign is that the beacon stopped. After about fifteen seconds without hearing
the other console every nearby game pauses, names who it is waiting for and
for how long, and offers Keep waiting or End game; after 45 seconds it says out
of range. Waiting has no limit -- the game is saved after every move -- and a
console that comes back into range picks the game up where it stopped, because
each console's latest move is still on the air. Going Home does not end a
game either: it is saved, the last move stays on the air, and opening the game
again carries on. Only End game ends it. Ending from that card tells the
other console, if it returns, that the game is over. At a Ludo table the whole
table pauses for one quiet console, and once it has been out of range for 45
seconds the host is offered *Play without* it: that seat becomes a computer
seat the host plays, announced to the table as an ordinary numbered turn, and
the console that left is sent back to its lobby if it returns, told why.
Nothing new is transmitted for any of this: it is worked out from the beacon
not being there, and the takeover is a new meaning for a field the moves
already use. The one silence that can be seen coming is your own: when the
battery is low, every nearby lobby says so before a game starts.

Consoles can be given names, and a name is what you see on screen -- but a name
is stored on your own device and is never transmitted. The advertisement is
identical byte for byte whether every console you know is named or none is.

It is a **broadcast**, and worth being plain about: anyone in range with the
right software hears the moves, exactly as they can already hear that a device
is present. Only the consoles in the game act on them. Every move received
is checked against the receiver's own board and discarded unless it is legal
there, so a bad actor cannot corrupt a game — at worst they can be ignored.

**Not broadcast:** player information, player name, profile name, location, Wi-Fi
credentials, Wi-Fi SSID, IP address, game progress, usage history.

That list is structural rather than a promise. `buildPayload()` emits a name AD
and a manufacturer AD and nothing else, and nothing profile-scoped is reachable
from the radio path at all.

<!-- /page -->

---

[&larr; Back](06-03-android.md) &middot; [Privacy](06-privacy.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](06-05-what-nearby-adds.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
