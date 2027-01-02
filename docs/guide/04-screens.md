# The screens

*Chapter 4 of the Braino! guide.* [&larr; How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [For educators &rarr;](05-educators.md)

## The home screen

**Finding a game.** The launcher lists the games A to Z, and a rail of
letters runs down its right-hand side, the way a phone's contacts do: press a
letter, or run a finger down the rail, and the launcher turns to the games
that start with it. The letters come from the games themselves, so a new game
adds its own. The last stop, a small computer, opens About, Settings, Wi-Fi,
Nearby and the other system screens, which sit after the games on a page of
their own. On the Attaky Core and the Anbernic the arrow keys reach every
letter like any other button. Where the letters are more in the way than
useful -- a small touch panel -- **Settings → Device → Letter search**
switches them off: the tiles take their width, and the search moves to a magnifier at the
start of the header's controls. A new Attaky Core starts with them off,
because it has a small screen and a keyboard to search with. The writing on the tiles is one size in
portrait and landscape alike, chosen so that every name fits both ways.

**Changing player.** The button at the top of the home screen has the name of
whoever is playing. Press it for the list of players. The whole name is always
in it, on every panel.

<p align="center">
  <img src="../../docs/screens/launcher-wide.png" width="420" alt="Home screen, Wide layout">
  <img src="../../docs/screens/launcher-tall.png" width="315" alt="Home screen, Tall layout">
</p>

## System screens

### The first time it is switched on

<p align="center">
  <img src="../../docs/screens/setup-welcome.png" width="360" alt="First-time setup: welcome">
  <img src="../../docs/screens/setup-pin.png" width="360" alt="First-time setup: choosing the administrator's PIN">
  <img src="../../docs/screens/setup-games.png" width="360" alt="First-time setup: games for one player, by subject">
  <img src="../../docs/screens/setup-tour-gear.png" width="360" alt="The tour: the gear that opens Settings">
</p>

A new console asks how it is to be set up, one question a screen, with
**Back**, **Leave setup**, **Skip** and **Next** under it and a bar that shows
how far along it is:

1. the language, when the firmware carries more than one;
2. which way up the screen goes, where it can be turned -- not under a
   television, which stands one way up, so the Raspberry Pi is not asked;
3. the administrator's name, and a PIN typed twice. Keeping 0000 is possible,
   and takes a second press;
4. Wi-Fi, which is optional, and the time zone once there is a network. The
   step says whether the console is connected, and changes by itself while it
   is still joining. If nobody picks a zone, here or later, the console looks
   it up when it connects;
5. sound, brightness, the theme and the screen saver;
6. the players: add, rename or remove them, up to five with the
   administrator;
7. each player's games: all of them, by subject (Numbers, Words, World and
   science, Puzzles, Board games), or one by one. Scores, About, Nearby and
   Profiles can be given to a player there too. A game from a card is given
   one by one only, by its name, because giving it is also the
   administrator's approval of that game, and one that Braino has not signed
   asks first. With the card in, its games are in
   that list from the first setup on;
8. nearby play, which uses Bluetooth and stays off unless it is switched on.
   Switched on, the next question offers to name the consoles in the room
   there and then, on Nearby's own screen, with **Home** to come back. Until
   a console is heard it says so, and the step can be waited on or skipped;
9. what stays on the console and what leaves it;
10. a tour: the games, and what a dimmed tile means where this console does
    not play one of them; then the player's name, the padlock, the speaker,
    the gear, Home, the player picker and the games lists. On a console that
    takes games from a card it says too that a player's list starts with
    those unticked, where Expansions is, and that their tiles have a card in
    the corner.

A new console starts at medium sound and medium brightness, the middle of each
slider. Under a television only the sound does: the light there is the
television's own.

Each choice is in force as it is made. **Next** goes on and keeps what the
screen shows. Where there is nothing to keep yet -- no Wi-Fi network, no
console in the room named -- it is dimmed until there is. **Skip** goes on to
the next question and changes nothing: a choice already made on the screen
stays, because each is stored as it is made. The PIN is the one question that
has to be answered, so it has no Skip: going on with 0000 is asked in words
("Keep 0000?"). The pages that only say something have nothing to skip.
**Leave setup** asks once, then ends the whole setup. What is not answered
stays as a new console has it, the sound and the brightness at medium, and the
last screen opens the player picker with Guest in use.

It runs once. The step it has reached is kept, so a console switched off half
way carries on there, and asks for the PIN first if one has been chosen. A
console that already had players when it was updated is not asked anything,
and is as loud and as bright as it was; its administrator is offered the tour,
once, by a notice on the home screen.
*Settings → Admin* has **Set up again** and **Take the tour**. Setting up
again asks for the admin PIN as it opens, 0000 as well, because its steps
change the players, their games and the PIN; Close there goes back to
Settings. It removes no players and no scores, and shows the sound and the
brightness the console has. A factory reset brings the first-time questions back, and
medium with them.

### Settings

<p align="center">
  <img src="../../docs/screens/settings-device.png" width="360" alt="Settings: device">
  <img src="../../docs/screens/settings-device-180.png" width="360" alt="Settings: the screen turned half a turn">
  <img src="../../docs/screens/settings-nearby.png" width="360" alt="Settings: other consoles nearby">
  <img src="../../docs/screens/settings-power.png" width="360" alt="Settings: power and sleep">
  <img src="../../docs/screens/settings-sound.png" width="360" alt="Settings: sound and volume">
  <img src="../../docs/screens/settings-sound-sets.png" width="360" alt="Settings: the set of sounds, on Linux and Android">
  <img src="../../docs/screens/settings-admin.png" width="360" alt="Settings: the admin PIN">
</p>

**Twenty-five themes**, chosen with the button beside *Theme* on the
**Device** tab; every screen follows the one chosen. **Colour-safe** is for
players who see colour differently -- red-green (deuteranopia, protanopia) or
blue-yellow (tritanopia): a right answer, a wrong one and the three kinds of
launcher tile differ in lightness as well as colour, and are checked through a
simulation of each of the three. The animation below is older than it and
than Coast:

<p align="center">
  <img src="../../docs/showcase/themes.gif" width="480" alt="The home screen in twenty-three of the themes in turn">
</p>

Five tabs. **Device** holds theme, the screen position, the Network button, the
[language](#languages), the case light, the NTP resync interval, the letters on
the home screen, screen brightness, and a factory reset on a row of its own,
behind a two-tap confirm and the admin PIN.

**Nearby** holds everything about other consoles: the [Beacon](06-privacy.md#the-ble-beacon)
switch, *Nearby play*, *Who is playing what*, *Find alert*, and *Who is here*, which opens the
[Nearby](#nearby) screen. Under them it says what the beacon does and which
four characters this console goes by. All of it rides on the beacon, so with
that off the other switches are greyed and refuse a press. **Find alert**
decides whether a *Find* from another console makes this one ring. It stays
live while the console is muted, because muted is exactly the state it governs:
on **Ring** a find briefly unmutes the console so it can answer and mutes it
again afterwards; on **Quiet** the console still shows the notice and blinks
its LED and never makes a sound. See [Find my Braino](#nearby).

Automatic NTP resync is **1–24 hours**, default **6 hours**; boot-time sync and
the Network screen's **Sync now** action stay immediate. **Power** holds
the idle policy, its two delays and the hold-to-unlock guard — see [Screen
saver and sleep](#screen-saver-and-sleep). They were one screen until the sleep settings
arrived and there was nowhere left to put them. On a device that can suspend
— the RG40XXV, not the ESP32 boards, which have no way to be woken from it —
Power also has **Deep sleep**, off by default and changeable only by the
admin: after 15 minutes asleep the whole console suspends, which saves
battery, and then only the power button wakes it.

**Sound** holds the mute switch and the volume. Mute is a switch of its own
rather than volume zero, so the level survives being silenced and comes back
where it was; muting takes *everything*, including the startup phrase, and
leaves the case LED still flashing green and red. The volume slider is capped
below 100% and says so — **85** on the Freenove, **75** on the boards that
play through the ESP32's built-in DAC, **50** on the Attaky Core until
somebody has listened to it — because a control that relabelled its
ceiling as 100% would read better and lie. That ceiling is a hearing-safety
limit for a device held near a young player's ears, the counterpart of the 25%
brightness floor. It is stated per board because it depends on the amplifier
and the speaker: 85 was set by listening on the Freenove's own driver, and 75
by ear on the 2.8-inch boards, above which the speaker distorts without
getting meaningfully louder. Two test buttons sit under it, because setting a
volume you cannot hear while you set it is guesswork: one plays a cue, the
other says "Let's play Braino!". Each press of the minus or the plus beside it
plays a note at the new level. Under the volume, on every console but the
ESP32 boards, *Sound set* chooses what all of it sounds like. On a board with no audio path at all the tab says so plainly
rather than offering controls that do nothing — "this board cannot" and "you
have muted it" are different things to tell an owner — though every supported
board has one today. See [Sound](03-how-it-plays.md#sound).

**Admin** holds the PIN and **Recalibrate touch**. The calibration wizard runs
on its own only when nothing is stored, which leaves one hole it cannot fill: a
calibration that is *present but wrong* — drifted, or captured by a young player
tapping past the three targets — reports as fine and never re-runs, and the
only cure was a factory reset behind a touch target nobody could hit. This is
the way back. It is safe to press by mistake, because the wizard reads the
panel raw and replaces what is stored only if the new three-point fit succeeds;
time it out and the old calibration is still there. Boards with capacitive
panels have nothing to fit and say so instead of offering the button.

Game visibility is **not** here — it is per player, so it lives with the player,
under *Profiles → the player's pencil → Games*. See [The admin profile](#the-admin-profile).

Brightness floors at **25%, not 0**, deliberately: at lower duty the panel is
unreadable and a player who took it to the bottom could not see the control
needed to undo it.

**The screen has four positions**, on one split button: *Landscape*,
*Portrait*, *Landscape 180* and *Portrait 180*. The right half of the button
turns the screen a quarter on and the left half a quarter back, so a step too
far is one tap to undo. The first two are the board the way its profile
describes it; the two marked 180 are the same pictures turned half a turn, for
an enclosure that holds the board the other way up. A case decides which way
up a board sits, and there are far more cases for these boards than this
project will ever draw. Touch follows the screen in all four.

**A device that knows which way up it is held has a fifth: Auto.** None of
the ESP32 boards has a motion sensor, so they never offer it. The Meta Portal+
does -- its stand pivots the screen -- and there Auto is the default: the
launcher and the system screens stand up when the device is turned to
portrait, and everything turns over with a half turn, exactly as if the
matching one of the four had been chosen. Games stay landscape in portrait,
as they do on every board. A device carried across a room does not turn at
every step: a pose counts once it has held for half a second, and a device
lying flat keeps the last one. Choosing any of the four turns Auto off and
fixes the screen there.

**A television has none.** It stands one way up, so a console whose only
screen is one -- the Raspberry Pi -- offers no orientation in Settings or the
setup, and is always drawn landscape and the right way up. A Pi that stored
*Portrait* or a 180 before that control went is drawn landscape too; what it
stored is left as it was, not rewritten.

On a device with a motion sensor the header also has a **rotation lock**,
beside the padlock and the speaker: two arrows chasing round a ring. Pressing
it stops the screen turning and keeps it the way it is held now; the arrows get
a slash through them, and Settings reads that position rather than Auto.
Pressing it again lets the screen turn again. It is Auto itself, not a second
switch, so it needs no PIN and the two cannot disagree; on the serial console it is
`set auto_rotate on|off`. The ESP32 boards have no motion sensor, so they have
no rotation lock either and their header is laid out as before.

To turn the screen for a case:

1. Choose the admin profile and open **Settings** (the gear).
2. On the **Device** tab, find the button beside the theme: it reads
   `< Landscape >` on a console that has never been changed.
3. Tap its **right half**. Each tap is a quarter turn: Portrait, Landscape 180,
   Portrait 180, and back to Landscape. The left half goes the other way.
4. Stop when the picture is the right way up for the case. Settings itself is
   always landscape, so it turns over on every second tap -- into Landscape
   180, and back out of Portrait 180 -- and stays put on the taps between.
5. Leave Settings. The choice is kept across restarts.

A console that is already upside down in its case can still be set this way:
touch lands where the picture is, whichever way up it is drawn.

**Portrait is for the menus; the half turn is for everything.** Every game is
authored against the fixed 320×240 landscape canvas, so Portrait changes the
home screen and the screens that follow it, and a game still opens in
landscape. Turning the screen over applies to the games too — landscape turned
over is still landscape. The setting is kept across restarts and cleared by a
factory reset; over a cable it is `set flip on` on the serial console.

**Admin** holds the PIN that guards the admin profile (see below), **Set up
again**, **Take the tour** and, on a resistive panel, the touch calibration.

Like everything else in Settings, the sound controls are **the admin's** —
the speaker belongs to whoever is in the room, so volume is a device setting
rather than a per-player one. Mute, beside the padlock on every screen, is
the exception: anyone can silence the console.

### Languages

The launcher, Settings and every other system screen come in **English,
Spanish, French, Hindi, Russian and Brazilian Portuguese**. *Settings -> Device* has a button with
the language's own name on it -- *Español*, *Français*, *हिन्दी*, *Русский*, *Português* -- and
pressing it changes every screen at once, with no restart. It is the console's
setting, like the theme, not a player's. The launcher sorts the games by their
names in that language, and its rail of letters follows.

**On Linux and Android the games are translated too** -- every question,
button, fact and result, the element, country and capital names included,
and the group games on the television and on the phones.
**On the ESP32 boards the games stay in English**, apart from their names and
the card each one opens with: the flash has no room for them
([docs/LANGUAGES.md](../../docs/LANGUAGES.md#what-the-games-cost) has the numbers).
What a game teaches stays as it is in every language: the GRE and Spanish
words, the crossword's words, the letters traced and signed. The keyboard is
Latin too: a player's name is typed in Latin letters whatever the language.
An answer is never cut short in its button, in any language: one that is too
long for a line goes onto two, and only then into the smaller letters.

**The translations are machine drafts that no native speaker has read yet**,
and every one is marked so in the files. If you speak one of these languages,
correcting it needs no programming: [docs/LANGUAGES.md](../../docs/LANGUAGES.md)
says how.

### The admin profile

<p align="center">
  <img src="../../docs/screens/profiles-pin.png" width="360" alt="The admin PIN prompt">
  <img src="../../docs/screens/settings-pin.png" width="360" alt="Setting a new admin PIN">
</p>

One profile is the **admin**, and it is guarded by a four-digit PIN. It carries
a small shield with a star in the profile picker, so the player who will be
asked for a PIN is seen before the tap rather than after it. The picker,
*Choose your profile*, shows each player as a round bubble with their first
letter in a colour of its own and their name below; the profile in use has a
ring round it. The Braino! mark is at the top and the players stand centred
under it as one group. There is always one for Guest. The first time Guest is chosen
after a start, the console says once that Guest's scores are not saved.

**Changing a player is the admin's alone.** In the admin's session -- the admin
the player in use -- the picker has a pencil beside each bubble, which opens
that player's menu, and a bubble with a plus that adds a player. For every
other player and for Guest there are only the bubbles: no pencil, no Add
Player, and nothing to press where they would be.

The PIN is asked for on the two routes *into* the admin's powers:

- switching to the admin profile,
- the first **pencil** or **Add Player** of each visit to the picker, which
  reach renaming, adding, each player's games, their theme and saver, and
  removing them. That PIN is good until the picker is left, a player is
  chosen or the console goes idle; every change checks it again by itself.

It is asked **every time**, including immediately after a correct entry.
"Already admin" is not evidence that the person now holding the device is the
one who typed the PIN — which is the entire situation this guards against, a
device handed to a player mid-session.

**The admin decides who plays what.** Game visibility is per player, set from
*Profiles → the player's pencil → Games*, and only the admin can change it. Anyone can open
the list and see which games are on or off — a player seeing that something is
switched off is fine, and better than a launcher that is mysteriously short —
and the checkboxes only respond to the admin who gave the PIN on that visit.
Before this the feature enforced nothing: a player opened their own row and
turned back on everything that had been hidden from them.

**Removing a player is also the admin's call**, because it destroys that
player's scores and mastery data permanently. Any player could previously delete
a sibling in two taps. Renaming and adding players were left open once; they
are the admin's too now, since a name is what the whole console calls a player.

**Settings is the admin's.** A player who is not the admin does not see
Settings, Wi-Fi or System Info at all: no tile for them in the launcher, and
no gear in the launcher's header or the top bar. The console is handed to a
player as a set of games, and the controls that change the device are not
part of that set. Signing in as the admin — Profiles, then the PIN — brings
all three back; leaving the admin profile takes them away again, and so does
the device going idle, which ends an admin session — a screen that was open
for the admin is not where the next player wakes up. A room playing on its
phones keeps the picture on, and the session ends at the idle time all the
same. Profiles stays visible to everyone, because it is how the admin gets
back in.

The device also refuses to **boot** into the admin profile: if admin was active
at power-off, the next boot drops to Guest. Home leaves the picker
with whatever profile is already active, so a remembered admin selection would
have handed out admin with no PIN at all.

The admin profile **cannot be removed** — the Remove button greys out on that
row and says why.

A fresh device ships with the admin profile **Admin** and the PIN **0000**,
and the [first-time setup](#the-first-time-it-is-switched-on) asks for both.
Change the PIN later from *Settings → Admin → Change admin PIN*: the present PIN is
asked first, then the new PIN is entered twice and is only written if both
entries match. A mistyped PIN stored anyway
would lock the owner out of their own device with no recovery short of a
factory reset.

What the PIN is **not**: it is a parental control, not a security boundary. It
is four digits, and anyone who can reflash the board can clear it. Three wrong
PINs over the USB cable or from phones mean a 30-second wait; on the console's
own screen there is no limit. It is sized to stop a player changing settings, not an
adversary.

### Nearby

<p align="center">
  <img src="../../docs/screens/nearby.png" width="420" alt="Nearby: who else is playing">
  <img src="../../docs/screens/nearby-pick.png" width="420" alt="Nearby: twelve ready-made names for a console, one of them already another's">
  <img src="../../docs/screens/nearby-name.png" width="420" alt="Nearby: typing a name, on a keyboard made for a d-pad">
  <img src="../../docs/screens/nearby-pick-tall.png" width="240" alt="Nearby: the ready-made names held upright">
  <img src="../../docs/screens/nearby-name-tall.png" width="240" alt="Nearby: the keyboard held upright">
</p>

**Off by default.** Turned on, the console listens for other Brainos in range
and shows who is there, which game they have open, and their best score for it.
When somebody's score beats the record on this device, a
[notice](#notices) says so for a few seconds.

**The notices leave a game alone.** The console says who is nearby once, a few
seconds after it starts. After that:

| What happens | What a player sees |
|---|---|
| A console turns up that has not been heard for an hour or more | A notice within seconds |
| One already known drops out and comes back | Nothing |
| Somebody changes game, or beats a score | Kept for one notice, at most every fifteen minutes, and only if it is still so |
| An invitation, a poke, a *Find* | A notice at once |

An administrator who would rather nobody is told what others play switches
**Settings → Nearby → Who is playing what** off (`set nearby_news off` on the
serial console). It changes what this console says, not what it sends, and the
list on the Nearby screen stays. Which consoles were heard, and when, is kept
in memory only and is gone when the console is switched off.

It is anonymous by construction. A peer is **four hex digits of its own
Bluetooth MAC** — the same id already used to name the device — and the only
other things that travel are a game index and a score. No player name, no
profile name, nothing profile-scoped is read by the feature at all. Two
players learn that *someone with a Braino nearby has 9 on Maze* and nothing
whatever about each other.

Two switches guard it, in this order: the **BLE beacon** must be on, and then
**Nearby** must be on. Turning the beacon off stands Nearby down with it. The
scan is passive, so listening never transmits anything.

**Consoles arriving together get one notice.** When several consoles come into
range at once -- a classroom switching on -- the console waits five seconds for
the rest and then says so once: *0BE1, 7E09 and 2 more are nearby*, with the
owner's own name for any console that has one. Pressing that notice opens
Nearby at the first console it named, which is where the administrator names
consoles. Pokes, finds and invitations still have a notice each.

**Your own tag is on the home screen.** While the beacon is on, the launcher
shows the four characters other consoles see this one as, beside the
Bluetooth rune at the head of the header's top row, so people in a room can tell
each other their numbers. It is read from what the beacon already sends, and
every player sees it, on every panel.

<p align="center">
  <img src="../../docs/screens/launcher-nearby.png" width="420" alt="Home screen on a 480x320 panel: the header's top row with this console's tag beside the Bluetooth rune, Wi-Fi, the battery and the clock, the padlock, speaker and gear under them, and between Prev and Next one notice naming three consoles that came into range">
</p>

**Poke.** Each peer in the list carries a *Poke* button. Pressing it nudges that
console: a [notice](#notices) on it says who poked it, and it makes a sound. So
do an invitation to a game and a *Find*, below: each is a person asking for
your attention. Everything else Nearby raises is news about the room, and
silent.

Two honest details about how it works, because the mechanism is visible and
should be:

- **A poke is a broadcast, not a message.** The beacon is non-connectable
  advertising, which has no addressing at all: every Braino in range hears that
  `A4F2` poked `B1C3`, and only `B1C3` reacts. The only identifier involved is
  the target's own four hex digits — the id that device is already broadcasting
  about itself every second.
- **It borrows the score's bytes for six seconds.** The payload with Nearby on
  is *exactly* the 31 legal bytes, so there is nowhere to append a poke. While
  one is on air the best-score field is simply not sent; the game stays visible
  and peers keep the last score they heard rather than showing a zero. It is
  transmitted repeatedly for those seconds because a listener's scan windows
  have gaps, and a nonce makes sure the target reacts exactly once no matter how
  many copies it hears.

**Find my Braino.** Beside each peer's *Poke* there is a *Find*, and it is the
one to press when the console is not in the room you are in. The far end does
not blip once and hope somebody is looking at it: it **rings a bell every
second and a half for twenty seconds, blinks its case LED, and lights its
screen**, so you can walk towards it. Any touch, or the BOOT key, stops it; so
does the twenty seconds running out.

Three things worth knowing, because they are the difference between a feature
that works when you need it and one that does not:

- **It will unmute a muted console, and mute it again afterwards.** A console
  that has been silenced is exactly the one you cannot find, so a find flips
  the switch to answer and puts it back the moment the alert ends. If you would
  rather it never did that, **Settings > Nearby > Find alert: Quiet** leaves the
  notice and the LED and takes the bell -- and with it the unmuting.
- **It wakes the screen even from sleep**, arriving at the lock screen if you
  use hold-to-unlock, which is the screen that shows the wordmark and the
  battery, and which stays up for as long as it rings. It puts itself back to
  sleep if nobody picks it up.
- **It sends nothing new.** A find is the same poke on the same beacon with one
  spare flag bit set: no extra bytes, no new kind of data, and the same
  broadcast caveat as a poke -- everyone in range hears who is looking for
  whom, and only the named console rings.

**Naming a device.** A tag like `A4F2` says nothing about whose console it is,
so the admin can label one, and the list and the poke notification then say the
name instead. **Twelve names are ready to pick with one press** -- Fox, Panda,
Kitchen, School -- drawn in the console's language, with one that another
console already has dimmed. *Type a name* opens a keyboard for anything else,
up to 10 characters, laid out for a remote or a d-pad: an arrow past an edge
comes in at the other side, Delete and OK end the rows of letters, and the
digits are behind *123*. "Panda" takes 22 presses there instead of 41. The **tag stays visible beside it**,
because the tag is what actually travels and what that console calls itself; if
a label ends up on the wrong device, the tag is the only way to notice.

That label **never leaves this device**. The beacon builds its advertised name
from the family id and the hardware id and does not read the label table at
all, so what goes on air is identical byte for byte whether every peer is named
or none is. It is the same idea as naming a contact in your own phone: your
word for someone else's device, held locally. Storing is not collecting, and
the list of what leaves the device is unchanged.

Names are **global to the device and admin-only**: the other consoles in the
room are the same consoles whoever is holding this one, and a label every
player sees should not be writable by any player. OK on an empty name forgets
the console's. A name typed earlier that is the same as a ready-made one
is shown translated too.

The list scrolls, with a scroll bar, once there are more peers than fit.

### Network & Time

<p align="center">
  <img src="../../docs/screens/network-time.png" width="360" alt="Network and Time">
  <img src="../../docs/screens/timezone.png" width="360" alt="Time zone picker">
</p>

Wi-Fi exists **only** to set the clock, and the check mark beside the time says
that it has been checked since the console was started. The time zone is detected from the
public IP at each start-up and Sync until a zone is picked; the picker overrides it with named zones carrying
POSIX rules (`CST6CDT,M3.2.0,M11.1.0`), so daylight saving is handled without
anyone touching it in March and November.

### Screen saver and sleep

<p align="center">
  <img src="../../docs/screens/screensaver.png" width="360" alt="Pong screen saver, with its clock">
  <img src="../../docs/screens/screensaver-flip.png" width="360" alt="The Flip clock screen saver">
  <img src="../../docs/screens/wakelock.png" width="360" alt="Hold to unlock">
  <img src="../../docs/screens/wakelock-tall.png" width="200" alt="Hold to unlock, Tall layout">
</p>

Seven savers, chosen in **Settings → Power**, where the one chosen plays in
a small window beside *Idle after* -- tap its left half for the previous one,
its right half for the next (or use the console's `saver_style`). That is the
console's saver; a player the administrator has given one of their own in
Profiles sees theirs:

| Saver | What it shows |
|---|---|
| **Pong + clock** (the default) | Pong that plays itself, the mark at the top and a flip clock along the bottom |
| **Pong** | The rally alone |
| **Flip clock** | A flip clock drawn in lines like the mark, one outlined card per digit (08:21:45) |
| **Analog clock** | A numbered dial, light on dark, with plain hands and a seconds hand that sweeps |
| **Digital clock** | Large figures in a colour that changes each minute, mirrored on the case LED |
| **Bounce** | The product mark on a card, bouncing off the edges and changing colour at each one |
| **Stars** | Flying through a field of stars |

<p align="center">
  <img src="../../docs/showcase/saver-pong-clock.gif" width="260" alt="Pong + clock: the rally, the mark at the top and a flip clock along the bottom">
  <img src="../../docs/showcase/saver-pong.gif" width="260" alt="Pong: the rally alone">
  <img src="../../docs/showcase/saver-flip.gif" width="260" alt="Flip clock: one outlined card per digit, the seconds card folding over">
  <img src="../../docs/showcase/saver-analog.gif" width="260" alt="Analog clock: a numbered dial with a sweeping seconds hand">
  <img src="../../docs/showcase/saver-digital.gif" width="260" alt="Digital clock: large figures with the seconds beside them">
  <img src="../../docs/showcase/saver-bounce.gif" width="260" alt="Bounce: the mark on a card, bouncing off the edges and changing colour">
  <img src="../../docs/showcase/saver-stars.gif" width="260" alt="Stars: flying through a field of stars">
</p>

In Pong the paddles sweep opposite ways; every rally speeds the ball up and
advances the colour, mirrored on the case LED. The **product mark** sits still,
in a dim shade of the rally colour, so it changes with every paddle hit; it is
the same artwork the case badge is cut from, carried in the firmware as a
one-bit mask. The clocks are drawn rather than typeset -- figures stroked with
a broad nib, full weight upright and finer across -- and only the card or the
figure that changed is repainted. A flip card turns as a flip card does: the
old upper leaf folds down onto the hinge, then the new lower leaf falls over
the old one. Under every clock is the whole mark, the brain with the name,
and the date; the still savers move a few pixels every few
minutes so that nothing stands on the same pixels all night. Touching any of
them returns you to **whatever you were doing** — not the home screen.

After the saver, the device **sleeps**: the backlight goes off and the panel
drops into its low-power state, which is what actually saves the battery — a
lit screen playing Pong to an empty room does not. A touch anywhere wakes it,
and you land back on the screen you left.

Three policies, set in **Settings → Power**:

| Policy | What happens after the idle delay |
|---|---|
| **Saver then sleep** | Pong runs, then the screen blanks after the sleep delay |
| **Sleep only** | The screen blanks straight away — no Pong |
| **Saver only** | Pong runs and the screen never blanks |

Both delays are configurable: **Idle after** (30s / 1m / 2m / 5m) is the wait
from the last touch, key or push of a stick, and **Sleep after** (15s / 30s /
1m / 2m / 5m) is how long the saver runs before the screen goes dark.

**Sleep is not `esp_deep_sleep`.** The CPU stays up so it can poll the touch
panel — there is no wake source wired for a true deep sleep on this board. But
it does less while asleep: the main loop drops from 50 Hz to 10 Hz, the
processor slows from 240 MHz to 80 MHz, and after five minutes asleep **Wi-Fi
switches off** until the next touch, which reconnects it while you unlock.
Bluetooth is left as it was, so a console that has the beacon on still shows
up in Nearby and can still be found. Leaving the Wi-Fi screen also puts the
radio's power saving back on; until 5.14.0 it stayed off until a restart. The
battery still drains while asleep, just far more slowly than with the screen
on.

#### Hold to unlock

A console in a bag or a coat pocket gets pressed constantly. A touch therefore
**lights the screen and nothing else**: it lands on a lock screen, and only a
deliberate **press-and-hold of about a second** on the unlock button hands the
device back to the screen underneath. A progress bar fills while you hold, so
it is obvious what the device is waiting for. The screen carries the
**Braino!** mark, a **flip clock** under it -- hours, minutes and seconds --
and the **battery level** in the corner, so somebody who finds the
device locked can see the time, what it is and whether it is about to die
without touching anything. Nothing drifts around the panel the way the
screen saver's wordmark does — this screen is up for seconds, not hours.

This is an accidental-touch guard, not a password. It is **nothing to do with
the admin PIN** — unlocking neither grants nor revokes admin, and you come back
to exactly the profile and screen you left, in the orientation you left them in.
It guards the screen saver and panel sleep alike, and it is deliberately
tolerant of the way a resistive panel drops contact mid-press: gaps of up to
150 ms do not restart the hold. If nobody unlocks within 12 seconds the device
goes back to sleep on its own.

On a television -- the Raspberry Pi -- **one press of OK** unlocks it. Many
televisions pass on a key of their remote as one short press, however long it
is held, and a console under a television is in no bag.

Turn it off in **Settings → Power → Hold to unlock** if you would rather any
touch went straight through. It is on by default, and like every device
setting it is global and admin-writable only.

#### Lock now

The padlock beside **Home** — and on the launcher's own header, in both
layouts — blanks the screen at once, without waiting for an idle timeout. It
is the same guard, reached deliberately: for a console being carried, handed
across a car seat, or dropped into a bag with a game still open.

The next touch lands on the same **Hold to unlock** screen above, and a
completed hold puts back the exact screen that was open. Pressing Lock
yourself is a request, so it produces the lock screen even if **Hold to
unlock** is switched off. Nothing is stored, no profile or score is touched,
and the tap is consumed by the shell — whatever sat under the padlock is not
pressed as well.

### The BOOT key is a Home button

The small **BOOT** key on the board — the one the ROM uses for serial download
mode — goes back to the launcher from any screen. It also wakes the panel and
dismisses the screen saver, exactly as a touch does. Useful when a small player
has wandered into a game and cannot find the way out, or when the top bar's
Home glyph is simply harder to hit than a physical key.

It is a shortcut and never the only way to do anything. Everything it reaches
is reachable by touch, so a board that does not wire the key behaves as it
always did. Two places ignore it on purpose: the **Hold to unlock** screen,
because a key pressed through the side of a bag is the accident that screen
exists to catch, and the launcher, where you are already home.

Holding it while the console starts is unchanged and has nothing to do with
this — that is a message to the chip's own ROM, which reads the pin at reset,
long before this firmware runs. **RESET**, beside it, cannot be given a job at
all: it pulls the chip's enable line, so there is no software on either side of
it to notice.

On the **Attaky Core** the power key's short press does what the on-screen
Lock button does: the screen goes dark and comes back to **Hold to unlock**.
Its long press switches the console off in hardware, as Attaky built it; the
firmware never sees that press and does nothing with it.

**Its keys work every screen, the way the RG40XX V's do.** The D-pad --
the gamepad's, or the Core's own -- moves a selector from control to control:
every button, tile, keyboard key and tab, and the header's Home, padlock,
speaker, gear and player name. **A** presses what it is on, **B** is Home,
**L1** and **R1** turn pages (**R1** goes on from a step of the first-time
setup too), **L2** mutes, **R2** locks, **Menu** goes to
the next tab (or Settings), and **Select + Start** held for three seconds
restarts. Pushing past the end of a row turns the page, and past the end of a
list scrolls it. A finger on the glass puts the selector away. It stops on
every square of every board too, so the board games play from the keys.

### Notices

A notice is a line or two that comes up by itself and goes again after a few
seconds: the battery is low, there is a newer Braino, another console nearby
has done something -- arrived, changed game, beaten a record, poked this one, asked it to a
game -- or a card of games has been put in or taken out. The offer of a tour,
made once to the administrator of a console that was in use before there was
a [first-time setup](#the-first-time-it-is-switched-on), is one too.

<p>
  <img src="../../docs/screens/notice.png" width="280" alt="Math with a notice in its top bar, where the title was: Battery low, time to charge. Home, the padlock, the speaker and the battery are where they always are, and nothing of the question or its answers is covered">
</p>

In a game, and on every other screen with a top bar, a notice takes **the
title's place in the bar**. Home, the padlock, the speaker, the gear, Wi-Fi
and the battery stay where they are and still work, and nothing of the screen
below is covered. The title and the clock come back when it goes.

On the home screen it is in the header, beside the player's name, where there
is room. On a small panel, or with the console upright, it is between Prev and
Next, where the page number was; and upright on the smallest panel it takes the
row with the Braino! mark, at the top. On the player picker, in a player's
pages in Profiles and in the first-time setup it takes the title's place, or
the copyright's; while the tour shows a picture of a screen, it is on the
tour's card. So a notice covers no button anywhere.

**A press on a notice puts it away**, and nothing under it is pressed. Three
do one thing more: an invitation asks whether to join that game, the arrival
of other consoles opens Nearby, and the offer of a tour starts it. Left
alone, every notice goes by itself.

As it comes and goes a notice redraws its own place and no more, so the rest
of the screen does not blink.

### Scores, Profiles, About and System Info

Five more screens, all of them ordinary `Game` subclasses like everything else:

- **Profiles** -- shown at boot; picks whose scores are being written. Carries
  the Braino! product mark at the top, the copyright line centred at its foot
  and the battery beside it. A press on a bubble goes
  straight in; only the administrator also has *Done*, to leave without typing
  the PIN again.
- **Scores** -- three tabs:
  - **Mine** shows bests and worsts for the active player, per game.
  - **Device** shows the device-wide best and its holder across every player on
    the device. The holder's name appears in gold when it is the current player
    — a small recognition for being on top.
  - **Practice** shows how the active player's
    [practice](03-how-it-plays.md#practice-at-one-level) is going, day by day.
- **Progress** -- how each player is getting on, and what to do about it, for
  the administrator alone. Scores is for players, if you give it to them;
  Progress is only for you: it cannot be given to a player by any screen or over
  the cable, no search finds it for one, and it closes when the administrator's
  session ends.
  - The first page is one player. At the top is **the one thing to do**: a game,
    what to do with it, and why. Under it is a word for each of numbers, words,
    the world, puzzles and board games.
  - Press a subject for its own suggestion, the game that goes well, the one
    that is hard, and the last four weeks in numbers. Press the game's name to
    be told where to find it.
  - *Getting better* and *finding it hard* compare the last two weeks with the
    six before, each game with itself, and a right answer on a harder level
    counts for more, so a player who has moved up a level is not told it went
    worse. With fewer than twenty answers on either side it does not compare.
    Practice at a level that is not the player's own is in the last four weeks'
    numbers and in nothing else: easy answers there are not getting better.
  - The suggestions are a short list of rules in `src/engine/PlayInsight.h`, over
    a table of what each level teaches, what comes before it and what shows it
    differently, in `src/engine/PlayTable.h`; both are tested. They name only
    games this console plays, and say so when the player has not been given one.
  - There are no marks and no comparing of players. The record holds counts,
    never a question or an answer, fills in from ordinary play and from
    Practice, and never leaves the console.
- **About** -- what each game is for, in a parent's words, plus a **What the
  radios do** page. Every fact on that page is read from the running system
  rather than typed in: the playable app list comes from `AppRegistry`, the
  version from the firmware constant, Wi-Fi state from `Board`, and beacon
  state and the advertised name from `BleBeacon`. It cannot drift out of date.
  Its first page says how many of the games play on this console, and, where
  some do not, that they are dimmed on the home screen and say why when
  pressed, or that they are hidden.
  On a console where phones can join (an HDMI socket: a Raspberry Pi, the
  RG40XX V), the Wi-Fi line names the phones beside the clock and the daily
  update check,
  and a **Phones in the room** page follows: phones on the same Wi-Fi open a
  page the console serves, as its remote and for group games; nothing leaves
  the network for it, and the code a phone types to be the remote, which
  phone it is and the name a player gives to join a group game are never
  stored, while what a phone types into one of the console's screens is kept
  like anything typed there. Whether the page is up, how many
  phones have it open, whether they are on a network the console made for
  them and the code are read from `PhoneLink`; the administrator has
  **New code** there. Elsewhere the page is not there, and nor is the page
  about games from a card on a console that takes no cards. How the Wi-Fi
  password is kept is asked of the platform too: plain text on an ESP32
  board, sealed on Linux and Android, and not stored at all where there is
  no key to seal it with.
  The last page is **This build** -- the branch, the abbreviated commit and
  the build time, stamped in at compile time by `tools/build_stamp.py`. The
  version number cannot answer "which firmware is on this board?", because
  it is identical across every flash of a release; this can. A build made
  from a source tarball with no git says `unknown` rather than guessing.
- **System Info** -- seven tabs: board, memory, network, BLE, battery, app
  state and traffic. This is a diagnostics screen, not a toy: chip and reset
  reason, heap with a fragmentation meter, NVS usage and namespace counts,
  how full the storage of the players' records is,
  Wi-Fi throughput, watchdog stalls, and the branch, commit and build time
  this firmware was built from. **Traffic** lists every request the console
  made to the internet in the last 31 days -- each NTP time query, time-zone
  lookup and update check -- with when, where it went, the status and size
  of the answer and what it said (a time-zone offset, a version number); see
  [Privacy](06-privacy.md#privacy).

<p align="center">
  <img src="../../docs/screens/scores-mine.png" width="360" alt="Scores: this player">
  <img src="../../docs/screens/scores-device.png" width="360" alt="Scores: device best">
</p>

<p align="center">
  <img src="../../docs/screens/progress-player.png" width="360" alt="Progress, for the administrator: one thing to do, and a word for each subject">
  <img src="../../docs/screens/progress-subject.png" width="360" alt="Progress: a subject's suggestion, what goes well and what is hard">
</p>

<p align="center">
  <img src="../../docs/screens/profiles.png" width="360" alt="Profiles: choose your profile, a bubble for each player">
  <img src="../../docs/screens/profiles-admin.png" width="360" alt="Profiles: the administrator's picker, with a pencil beside each player and Add Player">
  <img src="../../docs/screens/profiles-guest.png" width="360" alt="Profiles: Guest's scores are not saved, said once after a start">
  <img src="../../docs/screens/about-radios.png" width="360" alt="About: what the radios do">
  <img src="../../docs/screens/about-phones.png" width="360" alt="About: phones in the room, on a console they can join">
  <img src="../../docs/screens/about-cards.png" width="360" alt="About: games from a card, how many are in, Wi-Fi off while one is open on a board, and what one can reach">
  <img src="../../docs/screens/about-build.png" width="360" alt="About: which build is on the device">
  <img src="../../docs/screens/about-updates.png" width="360" alt="About: whether a newer firmware exists">
  <img src="../../docs/screens/systeminfo-memory.png" width="360" alt="System Info: heap and CPU">
  <img src="../../docs/screens/systeminfo-battery.png" width="360" alt="System Info: where the battery went">
  <img src="../../docs/screens/systeminfo-traffic.png" width="360" alt="System Info: every request to the internet, kept a month">
</p>

### Battery

The gauge reads GPIO34 through the board's divider, converted with the ESP32's
own eFuse ADC calibration rather than a nominal 3.3V reference — at 11dB
attenuation the converter is only linear to about 2.45V and its reference varies
part to part, so the naive `raw / 4095 × 3.3` is wrong twice over.

Percentage comes off a piecewise LiPo discharge curve, not a straight line: a
cell sits near 3.7V for most of its life, so a linear map reads about 20 points
high through the middle.

**There is no charging indicator on this board, because it has no
charge-status line** (a handheld or a tablet whose system reports its charger
shows a bolt beside the number). The charger's CHRG pin never reaches a GPIO, so the only thing the
firmware can see is the cell voltage on GPIO34. It used to infer "charging"
from how that voltage moved; that was a guess shown as a fact, so since 5.10.0
the icon shows the percentage and nothing else.

The **battery icon shows the percentage as a number**, inside the shell, the
way an iPhone or an Android status bar does it — because eleven pixels of fill
is not a figure anyone can read, and "how long have I got?" is a number
question. Underneath the digits a two-pixel gauge still runs along the inside
of the shell, so the analogue cue is there too. It is in the same ink as
every other sign in the header until the battery is at **15%** or below, when
shell and digits go red: it is the only colour up there, which is what makes
*charge me* visible across a room.

**The header's signs are one family**, as in a phone's status bar: the same
height, the same line and the theme's own ink, on every console. Each says its
state by its shape. Wi-Fi lights an arc for each step of signal, the clock has
a tick once it is set and an exclamation mark until then, the card is full or
an empty outline, and whatever is off has one slash through it.

**This board cannot tell whether a battery is fitted, and the gauge does not
claim to.** The charger holds its BAT output at float voltage whether or not a
cell is attached, so running on USB with no pack reads *between* the two
states a real pack produces — measured here as 4.159 V with no pack, against
4.066 V on a pack alone and 4.224 V on a pack plus USB. No threshold can
separate them in either direction. With no pack fitted the gauge therefore
reads **high, close to full**, rather than showing an empty or absent battery.
The digits blank only when the ADC reads outside a plausible range, which means
a sensor fault, not a missing pack.

**The Attaky Core is the exception: its Power module reports the cell over
I²C, not through a divider.** Attaky make three, with three different chips,
and the firmware finds whichever is fitted: on the Standard Cell 1.0 a
MAX17048 fuel gauge, whose own state of charge the badge shows; on the
Standard Cell 1.1 an INA219 and on the 18650 Cell an INA226, which measure
the voltage, so the badge uses the same LiPo curve as every other board. The
thresholds and the steadying are the same either way. Unclip the module
and the gauge stops answering, so the badge disappears and no warning is raised
-- the console does not mistake a missing module for an empty battery.

The icon is **one size at every level**, the width `100` needs, with the
number centred inside it, so it does not shrink as the battery drops from 10%
to 9%. The status rows around it are still laid out from its measured width,
because a board with no battery sense shows no icon at all.

At **15% or less** it turns red, and an exclamation mark stands behind the
number in place of the gauge, unless the console knows it is on the charger
and shows its bolt there. A [notice](#notices) says so too, on whatever
screen is open: *Battery low - time to charge*, and *Battery empty - plug in
the charger* at 5%. It shows for six seconds and repeats every two minutes, so it
stays a warning rather than becoming furniture. A board cannot tell that it is
charging, so there the notice goes by the percentage alone and stops once the
reading climbs back above 15%. A console that can tell shows none while it is
on the charger.

The divider ratio itself is still an assumption pending a meter on the board.

### Reliability

A background **watchdog** supervises the main loop (`src/hal/Watchdog.cpp`). The
ESP32 hardware task watchdog reboots the device if any frame takes longer than
12 seconds, so a hung game cannot leave a player staring at a frozen screen, and
a low-priority monitor task samples frame times and heap once a second, logging
a stall long before that. After an unclean reset the breadcrumb -- which screen
was up, uptime, heap low-water mark -- survives the reboot and is printed on the
next boot.

---

[&larr; How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [For educators &rarr;](05-educators.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
