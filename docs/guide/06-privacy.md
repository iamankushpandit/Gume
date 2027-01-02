# Privacy

*Chapter 6 of the Braino! guide.* [&larr; For educators](05-educators.md) &middot; [Contents](../../README.md#the-guide) &middot; [Build it yourself &rarr;](07-build.md)

## What the two radios do

Everything is baked into the firmware: **no SD card needed, no accounts, no
telemetry, no data collection.** A card is only for [games somebody else
made](03-how-it-plays.md#games-from-a-card). Two radios exist and both are narrow by design:

- **Wi-Fi** makes three requests, and none is about the player: the time
  from an NTP server, a public-IP lookup to guess the time zone at each start
  until a zone is picked, and a
  daily check for a newer Braino that says nothing about the device. See
  [The update check](#the-update-check).
- **Bluetooth LE** is **off by default**. Turned on, it broadcasts a device
  name (`Braino-<id>`) and a hardware id. Turn on **Nearby** as well and it also
  broadcasts which game is open and the best score for it — anonymously, with no
  name or profile attached. The device shows you the exact bytes it is
  transmitting either way. See [Privacy](#privacy).

## Privacy

No accounts, analytics, telemetry, or personal-data collection. The optional
Wi-Fi and Bluetooth LE features make only the limited exchanges described
below, and each one is listed. Scores, mastery data and the eight-week record
behind [Progress](04-screens.md#scores-profiles-about-and-system-info), which only the
administrator can open, live in the console's own storage and never leave it.

Wi-Fi connects only to reach an NTP server, to ask `ip-api.com`
to guess the time zone at each start-up until one is picked (the picker overrides it), and to make
the daily [update check](#the-update-check), which says nothing about the
device. You can skip Wi-Fi entirely. After the first clock set, automatic NTP resync is configurable
from 1 to 24 hours and defaults to 6 hours.

The battery diagnostic (*System Info -> Batt*) is held in memory and starts over
at every restart. It stores nothing in flash and adds nothing to what leaves the
device; its log lines go to the serial cable, or on a handheld to the log file
on its own card.

Group games, on a console with an HDMI socket (a Raspberry Pi Zero, the
RG40XX V, or a PC or tablet that has one, never an ESP32 board) -- Pin drop,
Draw and guess, Bluff quiz, Spelling bee, Number race, Which is more?, Name one
and Quiz time, played on the television with phones as the controllers --
answer phones in the room and add no request: the phones open a
page Braino serves, which turns away any connection from outside a private
network, a name given to join one is kept in memory only and gone about a
minute after its phone leaves the page, or ten minutes after a phone that fell
asleep or went out of range was last heard from, and
nothing leaves the room. It is not a fifth outbound flow, because
Braino makes no request for it. The page listens only once somebody presses
the phone button or the Group games tile, and stops again after ten minutes with no phone;
a television device with no other controls is the exception, and listens
from start-up so a phone can be its remote. Being on the same network is not
enough to drive the console: a phone becomes the remote only after typing the
four-digit code the television shows, and until then the one thing it can
press is an answer to a quiz played in a group: one of four equal buttons in
two rows while a game is on the screen, and nothing on any other screen. The
code is drawn afresh at each start, held in memory only and never stored or
logged; the
administrator can draw a new one from About, and three wrong codes, or three
wrong PINs typed on phones, make every phone wait 30 seconds. Such a console,
with no Wi-Fi network to be on, makes one of its own for the phones: WPA2,
its name and password drawn afresh at each start and shown only on the
television -- never logged or stored, and handed to the system's access point
on a pipe rather than in a command line -- and it forwards nothing, its DNS
answering every name with the console's own address; it stops once the console
is on Wi-Fi. On such a console About's radio page says the Wi-Fi is for the clock
and the phones, and its **Phones in the room** page says the rest, reading
whether the page is up, whether it is on the console's own network, and the
code from the console.

Games from a card, on the builds that run them (the ESP32 boards, the
RG40XX V's and the Raspberry Pi's card images, and Android tablets with a
card slot; never the Meta Portal+), are
programs somebody else wrote, so they are run shut in. A game can draw, read
the controls, play the console's sounds and keep files in its own folder on
its card, and that is all: it has no way to ask the internet for anything, to
read another game's folder, a player's name, the Wi-Fi settings or anything
in the console's storage, to write to the console's storage -- nothing it
does is kept there, not even a log -- or to draw outside its own part of
the screen. With Bluetooth and Nearby both on, a game for two
consoles sends its moves the way the built-in ones do -- a game number and a
few small numbers, on the same beacon -- and nothing else. Its files are
named by the console's generated id and a number the console drew for the
player, never a name, and they leave with the card (on an Android tablet,
in Braino's own folder on that card, which Android deletes if Braino is
uninstalled). Only the administrator
is shown a card's games until the administrator gives one to a player, and
while anybody else plays a game nobody was given is not even read. What is
given is that file: if it changes on the card, no player has it until the
administrator gives it again.

**The console keeps a record of what it asked the internet, and shows it to
you.** *System Info -> Traffic* lists every NTP time query, time-zone lookup
and update check from the last 31 days: when, which server, the status and
size of the answer, and a short summary of it -- the offset ip-api.com gave,
the version the update check found. It is kept in the console's own storage
(about 2 KB), the oldest dropped first after 31 days or past 128 entries, and
it is never sent anywhere: it adds nothing to what leaves the device. It
keeps summaries, not replies, and nothing that identifies your network or
you -- no IP address, no network name, no place. The time-zone lookup asks
ip-api.com for the offset alone, so no address or place comes back to keep.
The Bluetooth beacon is not a request and is not listed; see below. Only an
administrator can open System Info, and a factory reset clears the record.

On your own network every ESP32 board gives the router the same name,
`braino`, so the router's list of connected devices says what it is and not
which one. A console started from a card image gives the router no name.
The router also sees the console's Wi-Fi hardware address, as it does for
anything that joins it.

### Where the Wi-Fi password is kept, and what that is worth

In the ESP32's own flash, **in plain text**. It is stored once -- the Wi-Fi
stack's habit of keeping a second copy of its own is switched off, and `Forget`
removes the one that releases up to 5.10.0 let it keep -- and nothing ever
sends it anywhere: not over the radio, not over the cable, not to the screen.

`Forget` and *Reset device* also take the console off the network there and
then. What `Forget` removes can still be read out of the flash, over a cable
and with the right tools, until something else is stored in its place; *Reset
device* erases all of that flash. So reset a console before you give it away.

It is not encrypted, and saying it plainly is better than implying otherwise.
Encrypting it would need a key, and a key stored in the same flash protects
nothing at all: this firmware is open source and published as a binary anyone
can download, so a key inside it is a key everybody has. Real protection here
means the ESP32's own flash encryption, whose key lives in one-time fuses the
CPU can use and software cannot read -- the same shape of answer a phone gives,
where the file is encrypted with a key held in hardware rather than by the app
that wrote it. That is not switched on: it is burned into each chip
individually, cannot be undone, and would stop the web installer from being
able to flash that board again.

So: someone who picks the device up, opens the case and attaches a USB cable
can read the network password out of it, the same as they could from most
hobbyist hardware and from a router's own flash. Someone across the network
cannot. If that trade is wrong for where you keep yours, the honest fix is
flash encryption rather than a scrambled string, and it is worth opening an
issue about.

### The USB cable

A computer connected by USB can ask the device what it is (board, firmware
version, an id the firmware generated) and what its settings are (as counts
and on/off flags), and gets nothing about a player. With the admin PIN, the
same one the device asks for on screen, it can also change settings, list the
players' names, and read or set the level of the player in use. It never
answers with a score, the Wi-Fi network's name or its password, PIN or no
PIN. Nothing about this involves a radio.

### The card images (the RG40XX V and the Raspberry Pi)

Each card holds Braino and the Linux under it, and nothing else: no other
program on it uses the network, and there is no login or remote access of any
kind. Only Braino starts Wi-Fi: to join the network chosen on its Wi-Fi
screen, or, on a television with no network to be on, to make its own for the
phones, which reaches nothing beyond the console. The one thing that answers a
connection is the phones' page described above.

On a network it makes the same three requests a board makes over Wi-Fi -- the
clock sync, the time-zone lookup at each start until a zone is picked, and
the daily update check -- from the same code, and sends nothing in them that
a board would not. Its Bluetooth beacon is a board's opt-in beacon, built by
the same code and off until it is switched on in Settings; it advertises from
a random address the device made up, never the chip's own. The card has no
IPv6 at all, because a Linux system's default IPv6 address is built from the
Wi-Fi chip's hardware address, and when it asks the router for an address it
sends no name, no client identifier and no software version. The router and
other devices on the same network still see the Wi-Fi chip's hardware
address, as they do for a board and for every other Wi-Fi device; it does not
leave that network.

Profiles and scores are kept on the microSD card, which any laptop can read,
so the Wi-Fi network's name and password and the admin PIN are **encrypted**
before they are written to it. The key is derived from the console's own
processor serial, read each time Braino starts and never written down, so the
card read on a computer, or moved to another console, shows only scrambled
bytes. What this does not stop is someone with the whole console who knows
where to look: the code is open, so they can derive the same key -- about the
same effort as reading a board's flash. If the processor serial cannot be
read, the console does not fall back to writing the password readably; it
asks for it again after a restart. The part of Linux that holds the network
has the password in memory only, and `Forget` and *Reset device* clear it
there too, so the console leaves the network at once. What they erase is also
written over on the card, as every setting and score is when it changes; what
a memory card keeps for itself as it moves data about, no program can reach.

### The update check

Once a day, a console with Wi-Fi configured downloads one small file listing the
current firmware version of every supported board, compares it with its own
version, and — if there is something newer — says so in a notice and on
*About -> Updates*. **Braino never updates itself.** Nothing is downloaded,
nothing is installed, and no firmware image is fetched; a person decides, and
does it from the web installer.

The request **says nothing about your device**. It carries no version, no board
model, no profile and no query string, so it is byte-identical to the request
every other Braino makes — which is exactly why the file lists all boards rather
than being fetched per board. What it unavoidably reveals is the same thing any
web request reveals: an IP address, and that something asked.

While a [game from a card](03-how-it-plays.md#games-from-a-card) is open the check waits,
and it runs once the game is closed.

Three honest notes. The check has no switch of its own: it stops when the time
is turned off or Wi-Fi is not set up. On an ESP32 board it needs about 60 KB
of free memory; with less it is not made, *System Info → Traffic* lists it as
*not sent*, and the console tries again half an hour later. And the address
shown to you is compiled into the firmware, never taken from the downloaded
file, so a tampered response can at worst display a wrong version number; it
cannot point you somewhere else.

### Android (the Galaxy Tab A and the Meta Portal+)

On Android, Braino is the device's home screen and makes the same requests a
board makes, from the same code. Its Bluetooth beacon is a board's opt-in
beacon, built by the same code, off until it is switched on in Settings, and
carrying the same bytes. Android lays the advertisement out itself, so two
things differ: it advertises from a private address Android makes and rotates,
never the radio's own, and the beacon's `Braino-<id>` name is sent as the
tablet's Bluetooth name, which Braino sets while the beacon is on and puts back
when it stops. Listening for other consoles needs Android's location
permission and the device's location switched on, which Android puts in front
of Bluetooth and Wi-Fi scans. Where one is missing Nearby, Settings and the
first-time setup say so, with a button to Android's question or page. Braino
looks whether location is on and never reads where the device is.

Two settings are the device's own rather than copies of them, and nothing
about either leaves the device: Braino's volume slider sets Android's media
volume (and follows the volume keys), and its brightness slider sets Android's
screen brightness when the install has let it change system settings. A new
install starts both at medium, like any new console. The
Wi-Fi screen reads the network Android is on from the device's own list of
saved networks, so it can name it with location switched off.

On a tablet with a card slot, Braino holds Android's storage permission to
read a card's `apps/` folder. It keeps those games' saves in its own folder on
the same card, and reads nothing else on the card or in the tablet's own
storage. Its log names a card by its place in the list, never by
the path Android mounts it at, which carries the card's serial number. The
Portal+ takes no cards and looks at no storage.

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

### What Nearby adds, and only while it is on

[Nearby](04-screens.md#nearby) is a second opt-in on top of the beacon. While it is on, two
more fields join the manufacturer data:

| Field | Contents |
|---|---|
| Open game | An index into the playable-game list — `12` is Maze |
| Best score | This device's best score for that game |

While it is off, those fields are **absent from the payload** rather than
present and zeroed: the manufacturer block is five bytes shorter and the flag
bit is clear. "Not transmitted" has to be structural to be worth claiming.

A **poke** adds one more thing, and only for the few seconds it is on air: the
device id being poked, plus a counter that lets the target tell a repeat from a
new poke. A **find** is that same poke with one spare flag bit set, so it adds
nothing further at all -- what differs is entirely what the *receiving* console
does about it. That id is not new information on the radio — it is the same id that
device is already broadcasting as its own name. Because the payload is already
full, the poke *replaces* the best-score bytes while it is live rather than
being added to them.

Neither field says who is playing. There is no name, no profile, and no way to
get from a score back to a player — the exchange is a leaderboard with nobody's
name on it. Listening is passive, so a console that is only watching transmits
nothing extra.

*System Info -> BLE* reports **Open game** and **Best score** as `Broadcast` or
`Not Broadcast` read from the same structure the controller was handed, so that
row cannot disagree with the radio — including the moment a poke has displaced
the score, where it reports the truth rather than the setting.

### You can check all of this on the device

<p align="center">
  <img src="../../docs/screens/systeminfo-ble.png" width="420" alt="System Info: what BLE is broadcasting">
</p>

*System Info -> BLE* shows whether advertising is currently active, the actual
name being advertised, every decoded field of the manufacturer data, the privacy
list above, and -- under *Show advanced* -- the interval, TX power, advertising
type, controller address and a **hex dump of the bytes actually on air** (27 of
the 31 legal bytes with Nearby off, all 31 with it on, 30 while a poke is being
transmitted).

Turn the beacon off and the same screen says *Broadcasting: Nothing*, relabelling
the identity block as configuration so nothing reads as being transmitted when it
is not.

None of that is UI copy describing the payload from memory. There is one
authoritative structure -- `BleBeacon::Advertisement` -- which is compiled into a
raw byte buffer, handed to the controller verbatim, and read back by the screen.
The display and the radio cannot drift apart. The contract is written down in
[`docs/BLE_BEACON_SPEC.md`](../../docs/BLE_BEACON_SPEC.md).

The governing principle: **if the device transmits something wirelessly, the
owner should be able to see what it is transmitting, from the device itself.**

---

[&larr; For educators](05-educators.md) &middot; [Contents](../../README.md#the-guide) &middot; [Build it yourself &rarr;](07-build.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
