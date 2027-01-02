# Braino! for the Raspberry Pi Zero 2 W — on a television

This directory builds a microSD card image on which a Raspberry Pi Zero 2 W
is Braino and nothing else. Plug the board into a television's HDMI input,
plug in a gamepad or a keyboard, power it, and the television shows Braino:
no desktop, no login, no menu behind it.

This is the 64-bit image; the Zero W's and WH's is 32-bit
([rpizerow](../rpizerow/README.md)). CI boots it in QEMU as far as starting
Braino. What only a board shows is in the
[first-boot checklist](#first-boot-on-the-board) below.

## What it needs

A microSD card of 1 GB or more, a television with an HDMI input (a
mini-HDMI cable or adapter), a 5 V supply into the port marked PWR, and
**something to press with**, because the board has no buttons:

| To | Any one of |
|---|---|
| Set it up -- the first-time setup, and joining Wi-Fi | The television's remote, if the television passes its keys on over HDMI-CEC; a USB keyboard; a USB gamepad; a phone, on the network the console makes when it has none |
| Play | Any of those, with the phone on the same network as the console |

A keyboard or gamepad goes in the port marked USB, not PWR, through a
micro-USB OTG adapter; a hub takes both, and a game card's reader beside
them. Not every television passes its remote's keys on, and there is no
knowing until it is tried, so keep a keyboard or gamepad to hand for the
first start. A phone needs no Wi-Fi to be there first: with none saved the
console makes [a network of its own](#the-network-off-except-when-there-is-a-reason),
and the code on the television joins the phone to it. Bluetooth gamepads are
not supported yet ([Controls](#controls)).

It is a [Buildroot](https://buildroot.org) external tree, beside the
RG40XX V's (`host/rg40xxv/`), and the two run **the same Braino program**.

## One program, two boot layers

| | Shared by every aarch64 image | The Pi's own |
|---|---|---|
| Where | `host/buildroot/` | `host/rpizero2w/` |
| What | Braino and the four libraries it is built with; the toolchain (glibc, Cortex-A53, kernel headers 6.12) | Raspberry Pi firmware and `config.txt`, the Raspberry Pi 6.12 kernel and the Zero 2 W device tree, the card layout, the init scripts |
| Checked by | `tools/check_linux_images.py`: the marked block in each defconfig must be identical for one architecture | — |

The program reports `<version>+linux-aarch64` on both, because it is the same
binary. What it does on each is decided when it starts, from the device tree,
exactly as on the RG40XX V: `HostConsole` reads
`/proc/device-tree/compatible`, finds `raspberrypi,model-zero-2-w`, and reads
`/etc/braino/consoles/raspberrypi-zero-2-w.conf`:

| Profile key | The Pi says | What follows |
|---|---|---|
| `display` | `hdmi` | There is no panel. The television is the panel: Braino waits for one, then lays itself out on its mode |
| `display_max` | `1920x1080` | The largest mode it picks. A 4K television is driven at 1080p and upscales |
| `controls` | `attached` | No buttons on the case. Whatever is plugged in -- a USB gamepad, a keyboard, a TV remote over HDMI-CEC -- is the controls |
| `wifi` | `on-demand` | The station is started for a reason and stopped after (below) |
| `hotspot` | `yes` | Phones join the network the console is on; with none saved, or the saved one out of reach for 90 s, the console makes one of its own for them |

The log says what was found, once, at start-up: `[console]` for the profile
and the controls, `[drm]` for the output and its mode.

## What is on the card

| Partition | Label | Size | What |
|---|---|---|---|
| 1, FAT | `BRAINO` | 64 MB | Raspberry Pi firmware, `config.txt`, `cmdline.txt`, the kernel and the device tree |
| 2, ext4, read-only | `BRAINOSYS` | 320 MB | The system and Braino |
| 3, ext4 | `BRAINODATA` | 64 MB | Players, scores, settings, Wi-Fi, the practice log, the saved clock |

The system partition is mounted read-only, so pulling the power cannot damage
it. Everything Braino keeps is on the data partition, written the way the PC
build writes it -- a new file, `fsync`, then a rename over the old one -- so
a power cut leaves the old version or the new one, never half of each.

## The screen

`BRAINO_HOST_DRM` draws through the kernel's DRM driver (`vc4-kms-v3d`), with
no window system. Braino's layout is resolution-independent: it takes the
television's mode and scales the 320x240 game canvas by the largest whole
number that fits, and the launcher and system screens lay themselves out on
the space around it.

| Television | Pi drives | Laid out on | Scale |
|---|---|---|---|
| 720p | 1280x720 | 426x240 | 3 |
| 1080p | 1920x1080 | 480x270 | 4 |
| 4K | 1920x1080, the TV upscales | 480x270 | 4 |

A board that can drive 3840x2160 needs only `display_max = 3840x2160` in its
profile: Braino then draws native 4K at scale 9 with no other change. The PC
build checks that today (`BRAINO_PANEL=3840x2160`).

## Controls

- **USB gamepad.** Any pad SDL recognises. The d-pad moves the selector, A
  presses, B is Home, the shoulders turn pages. Through an OTG adapter on the
  port marked USB (not PWR).
- **Keyboard.** Arrows move, Enter presses, Esc or Backspace is Home, Page
  Up/Down turn pages.
- **TV remote, over HDMI-CEC.** The image names itself to the television as a
  playback device called Braino!, and the kernel turns the remote's keys into
  key events: arrows, OK, Back. Not every television passes them on.
- **A phone.** Nothing to install. Each time it starts, and whenever the
  phone button in the top bar (beside the speaker) is pressed, the television
  shows a QR code, with the address spelled out under it and four digits. The
  one at start stays until a phone has used it or something else is pressed,
  and keeps the console awake for up to half an hour. Then the console goes
  to sleep like any console nobody is using: with only a phone to press with,
  turn it off and on to see the code again. One asked for is up for twenty
  seconds, longer while its buttons are being used. A
  phone on the same network as the console opens Braino's page with the code
  and is the buzzer for group games. It is a remote as well (arrows, OK, Back,
  Home, next tab, pages) once the four digits have been typed into it. With no
  Wi-Fi set up the console makes a network of its own for phones
  ([below](#the-network-off-except-when-there-is-a-reason)), and the code joins
  the phone to it. This is the way in when the television does not pass its
  remote's keys on.
- **Bluetooth gamepads are not supported yet.** The radio's Bluetooth is
  Braino's own beacon on a raw HCI socket; pairing a pad needs a Bluetooth
  host stack beside it, which is a decision still to make.

Every game but Maze and Whack plays from these. Those two need a finger
dragged along a path or tapping quickly anywhere on the screen, which a
remote and a phone's touch pad do not do well, so on a Pi their tiles are
dimmed and pressing one opens the Compatibility screen. The firmware's
selector stops on every control and every square of every board, so a game
written for a finger needs no change. Three kinds of game feel different
without a touch screen:

| Games | With a finger | With a gamepad |
|---|---|---|
| Trace, Cursive | Draw the letter | Press the next dot, one at a time |
| Word Search | Drag across a word | Press its first letter, then its last; with two players, then **Check** |
| Mosaic, Mirabble, the board games | Tap a piece, tap a square | Select the piece, select the square |

## The network: off, except when there is a reason

The board has no clock that keeps time while it is off. Braino starts the
Wi-Fi station when it has something to do on the network, and stops it when
that is done (`src/hal/RadioDuty.h`, `BoardRadioDuty.cpp`):

- **At start-up**, to set the clock by NTP. Until then the clock is the one
  saved at the last clean shutdown, which is better than 1970.
- **Every six hours**, the NTP resync (the setting in Settings).
- **Once a day**, the update check.
- **While the Wi-Fi screen is open**, so a scan and a join can work.

The station stays up at least 45 seconds and at most three minutes; a job
that has not finished by then is retried fifteen minutes later. The same
four outbound flows as every Braino, and nothing else.

**Phones use the network the console is on.** At start-up Braino waits for
the firmware to join its saved network; phones meet the console there, and
the station stays up for them instead of resting between its jobs.

**With no network, the console makes one for the phones** (the owner's
decision of 2026-12-22). When no network is saved, or the saved one has not
been joined for 90 seconds, `braino-hotspot` starts a WPA2 network named
`Braino-` and four letters, with a password of three groups of four, both
drawn afresh at each start. The join card shows both, and its code is the
Wi-Fi code a phone camera reads: one scan joins the network, and the phone
is sent to the page. The network reaches nothing -- nothing is forwarded
and its DNS answers every name with 192.168.4.1 -- and the password is
handed to the script on its standard input and kept nowhere. Joining a
network from the Wi-Fi screen takes the radio from it, and once the console
is on Wi-Fi the hotspot stops. A failed join brings the hotspot back with a
new password. A network lost while the console is on -- a router switched
off -- is missed within ten seconds or so, and the same 90 seconds follow.
Whichever way the network changed, the card comes up with the new code if a
phone was on the page, or if nothing plugged into the Pi has been pressed
since it started. The maintainer has started a Pi with a phone
alone this way (December 2026).

## Group games: phones as buzzers

Any phone on the page can start group games. Then, whenever a quiz shows four
answers in two rows of two, every phone that has joined with a name gets a
buzzer. Braino stamps each buzz on its own clock, so the order is the
console's and not the network's; the first gets A to D and ten seconds,
which press the answer in that corner as a finger would, then the next in
the order. No quiz changed for it (`host/src/HostPhones.cpp`, the room's
rules in `src/engine/PartyRoom.h`). Up to eight players; a phone that falls
asleep or goes out of range keeps its seat for ten minutes, one that closed
the page for one, and takes it back on reconnecting. In a full room somebody
new gets the seat that has been empty longest, after one minute.

Nothing of the game is covered while a question is up. The group's state is
one line in the top bar, in the title's place, as a notice takes it; the QR
card comes back only when the phone button is pressed or a phone asks for
it ("Show join code on TV"), and no round opens while it is up.

**Group games.** The join card's *Group games* button, or *Group games* on a
phone, opens eight games that take the whole television, with the players
and their points along the bottom; the first phone seated leads, and the
screen's own buttons (the remote's arrows and OK) do what the leader's phone
does:

- **Pin drop.** A country or a landmark comes up on the TV; everyone taps
  where they think it is on a world map on their phone and locks in. The TV
  then draws every pin, how far off it was, and the place. The map is on the
  console (Natural Earth, public domain), so it needs no internet.
- **Draw and guess.** One phone draws a secret word; the TV shows the
  drawing as it is made, the others type guesses, and sooner scores more.
  Everybody draws in turn until it is ended. Needs two players, and waits
  for the second if one leaves.
- **Bluff quiz.** An obscure question; everyone writes a fake answer that
  sounds real, then votes for the one they think is true. Points for finding
  it and for every player a fake fools. Needs two players.
- **Spelling bee.** Two teams, Bees and Wasps. The word is spoken on the
  spelling team's phones, with a sentence, and the team spells it a letter
  each in turn against the clock; one wrong letter ends the word.
- **Number race.** A sum on the TV, four answers on every phone; one try
  each, and the first right answer scores most.
- **Which is more?** Two real things -- two mountains, two animals' weights,
  two rivers -- and everyone picks the one that is more. Right answers in a
  row score more.
- **Name one.** "An animal beginning with B": up to three answers each,
  checked against the console's lists; an answer nobody else gave scores
  most.
- **Quiz time.** One of the console's own quizzes, at a level the leader
  picks: the question is on the TV and the answers on every phone, one try
  each, and the first right answer scores most.

**What this is, for privacy.** A web page served on the local network only,
by Braino, to phones on the network the console is on or on its own. The name
a phone joins a group with stays in RAM and is gone about a minute after the
phone leaves the page, or ten minutes after one that fell asleep was last
heard from; what a phone that typed the four digits writes into one of the
console's own screens, a player's name or the Wi-Fi password, is kept as if it
had been typed there. None of it is sent anywhere. It adds nothing to the four
outbound flows: it answers requests from the room and makes none
([PRIVACY.md](../../PRIVACY.md)).

## Games from a card

The Zero's one card slot holds Braino, so a game card goes in a **USB card
reader**, plugged into the port marked USB (not PWR) through an OTG adapter;
a USB hub takes the reader and a gamepad together. It is the same card an
ESP32 board takes in its slot: a microSD card formatted FAT32 (exFAT works
too), with `apps/` at its top and one folder a game in it. A USB stick
formatted the same way does as well. The README's
[Putting a game on a card](../../docs/guide/03-06-putting-a-game-on-a-card.md#putting-a-game-on-a-card) has the
steps.

- **Plug it in before switching the Pi on.** The Pi reads its card games
  once, as it starts (`cards = start` in its profile): `S03cards` waits up to
  six seconds for a reader or stick, mounts each FAT32 or exFAT card that has
  an `apps` folder, read and write, at `/media/usb1` and on, and lets go of
  any that has none. A card plugged in later is read at the next start.
- **Leave it in while playing.** A game writes its scores and progress into
  its own `saves/` on the card, never onto the Pi's card, in files of their
  own for this Pi and for each player on it. On another console the game
  starts afresh, and the scores are there again when the card comes back. A
  card pulled mid-game ends the game within ten seconds and goes home.
- **Not the `BRAINO` partition.** Windows and macOS can write to the Pi's
  own boot partition, but a game is never read from there: a game saving
  while the power is pulled could leave the Pi unable to start.
- `apps/` on `BRAINODATA` is still read, after the cards, for whoever can
  write ext4 from Linux; a game there keeps its saves there. A game on a
  card and on `BRAINODATA` both is the card's, so it is played with the
  card's own data.

Each card found, or passed over and why, is a line in
`/data/braino/boot.log` and on the serial port.

## Building

On Linux or WSL, with Buildroot 2026.08.1 unpacked at
`~/braino-rg40xxv/buildroot-2026.08.1` (the RG40XX V's build fetches it):

```sh
host/rpizero2w/build.sh
```

The card image is `~/braino-rpizero2w/out/images/braino-rpizero2w.img.gz`.
`BR=` and `OUT=` move either. A first build is about an hour.

**Build both Pi images together**, so they never drift apart:
`tools/build_pi_images.sh` builds this one and the Zero W's from one commit,
starts each in QEMU and fails unless both hold that commit.

### In CI

`.github/workflows/pi-image.yml` builds it on a push to
`main` or `dev` that reaches anything the Pi images are built from
(`tools/card_inputs.py`'s `PI_TRIGGER_PATHS`), on a pull request that changes
the platform (`PI_PULL_REQUEST_PATHS`), in full every Monday, and
`release.yml` calls it on every release.

**Most runs build only Braino**, on an *OS base*: what a full build on `dev`
or `main` left, without Braino. `host/rpizero2w/os-base.sh` cuts it down and
names it, for this board and the Zero W, as `host/rg40xxv/os-base.sh` does
for the RG40XX V, whose [README](../rg40xxv/README.md) says how it works and
what to watch. A full build takes 70 to 100 minutes on a runner, one on a base three to five minutes.
`python3 tools/card_inputs.py --board rpizero2w explain` lists which files
are the OS; the Zero W's (`--board rpizerow`) include this tree's overlay and
`busybox.fragment`. The kernel's tree is kept without what was compiled in
it: it holds no root filesystem here, so nothing links it again, and only
`post-build.sh` and Buildroot read it.

Either way the run then boots the image once in QEMU (`tools/pi_qemu_smoke.sh`), which can show that the kernel
boots, the system mounts, the init scripts run, every kernel module the
boot loads is accepted, and Braino runs: the test puts `braino.selftest=1`
on the kernel's command line, `braino-run` starts Braino with no display
(`BRAINO_DISPLAY=none`) and its output on the serial console, and the test
types `identify` until Braino replies with the commit it was built from. It
cannot show HDMI, Wi-Fi or Bluetooth. A release publishes no Pi card that
did not answer. QEMU's model cannot start the mini UART the Zero 2 W uses as its
console, so the test boots its own copy of the device tree with the
Bluetooth node removed and reads the PL011 (`ttyAMA1`); the card's device
tree is untouched. The update that keeps the players is then taken out of
the image that answered ([below](#updating-a-card-keeping-the-players)). The
image, the update, their checksums, `Update-Braino-Card.cmd` and the image's
corresponding source are attached to the run for 30 days, and every
release publishes them as its own release, `card-rpi-v<version>`.

## Writing a card

For a new card, or to start one over. A card that already has Braino keeps
its players with [the update](#updating-a-card-keeping-the-players) instead.
Any card of 1 GB or more. Download `braino-rpizero2w.img.gz` from the release
`card-rpi-v<version>` (a test build: from its CI run), then write it with Raspberry Pi Imager ("Use custom") or balenaEtcher, both
of which take the `.gz` as it is. On Linux:

```sh
gunzip -c braino-rpizero2w.img.gz | sudo dd of=/dev/sdX bs=4M conv=fsync
```

## Updating a card, keeping the players

Writing the image again replaces everything on the card, `BRAINODATA`
included: the players, their scores and levels, the settings and the Wi-Fi
network. A card that already has Braino takes the **update** instead, from
the same release:

- `braino-rpizero2w-update.zip` (or `braino-rpizerow-update.zip` for a Zero
  W or WH), and its `.sha256`. The zip holds `boot.vfat` and `rootfs.ext4`,
  the image's first two partitions byte for byte, and `braino-update.txt`,
  which says which board, which version, and where each partition starts,
  how long it is and its SHA-256. CI takes them out of the image that
  answered in QEMU (`tools/pack_pi_update.py`).
- `Update-Braino-Card.cmd` writes it from Windows
  ([`host/card-update/`](../card-update/Update-Braino-Card.cmd); it updates an
  RG40XX V's card too):

  1. Put the card in the computer and double-click the file.
  2. Windows asks for administrator rights. Press Yes. The system partition
     is ext4, which Windows cannot write as files, and only an administrator
     may write it any other way.
  3. It shows every card and USB disk in the PC, with a number beside each
     Braino card and the reason beside the others. Type the number and press
     Enter. The PC's own disks are never listed and cannot be named.
  4. It downloads that board's newest update if it is not beside the file
     already, and says what it will do. Type Y and press Enter.
  5. It says Done, and the window stays until you press Enter. Eject the
     card.

  It is a text file: open it in Notepad to read all it does. From a command
  prompt, `-Update <zip>` and `-Disk <number>` say which update and which
  card.

  Before writing anything it checks the zip against its `.sha256` and each
  part against its list, and refuses a card that does not have three
  partitions, `BRAINO` with the Raspberry Pi firmware on it then
  `BRAINOSYS` and `BRAINODATA`; a card that is the other board's (the kernel
  on `BRAINO` says which: `Image` or `zImage`); and a card whose partitions
  do not start and end where the update's do. Then it writes the system,
  then the boot partition, reads both back against their SHA-256, and reads
  `BRAINODATA` before and after to show it did not change. A card pulled
  out half-way still has its players: run the update again.

  `tools/pi_update_test.py` starts the file as a double-click does, on
  made-up card images, on Windows, for every pull request and release: an
  update for each board and every refusal above, and the list with the
  answers typed for it. It never uses a disk, so what needs a card in a
  reader, and Windows' own questions, are tried by hand.
- On Linux, with `sdX` the card (`lsblk -o NAME,LABEL,SIZE` shows its three
  partitions as `BRAINO`, `BRAINOSYS` and `BRAINODATA`). A card called
  `mmcblk0` has `mmcblk0p1` and `mmcblk0p2` for `sdX1` and `sdX2`; `nocreat`
  makes a wrong name fail rather than write a file called that:

  ```sh
  sha256sum -c braino-rpizero2w-update.sha256
  unzip braino-rpizero2w-update.zip boot.vfat rootfs.ext4
  sudo umount /dev/sdX1 /dev/sdX2
  sudo dd if=rootfs.ext4 of=/dev/sdX2 bs=4M conv=fsync,nocreat
  sudo dd if=boot.vfat of=/dev/sdX1 bs=4M conv=fsync,nocreat
  ```

The update replaces everything on `BRAINO`, so a `config.txt` changed by
hand goes back to the release's. **The layout is fixed**: `BRAINO` is 64 MB
at 4 MB, `BRAINOSYS` 320 MB after it (`board/genimage.cfg`,
`BR2_TARGET_ROOTFS_EXT2_SIZE`), and `tools/check_release_gate.py` fails if
either moves, because an update can only go over a card laid out the same
way. A release that has to move them must say in its notes that its cards
need the image. The script also takes `-CardImage <file>` in place of
`-Disk`, to update a copy of a card; that is how it is tested, on a small
made-up image with a marker file in its data partition.

### When Windows blocks the updater

Windows is wary of any file that comes from the internet and is not signed by
a company it knows, and `Update-Braino-Card.cmd` is not signed. Check that it
came from `https://github.com/iamankushpandit/Gume/`, then:

- **The browser says it is not commonly downloaded:** choose *Keep*.
- **"Windows protected your PC":** press *More info*, then *Run anyway*.
- **"Open File - Security Warning":** press *Run*.
- **Smart App Control blocked it, or there is no *Run anyway*:** right-click
  the file, choose *Properties*, tick *Unblock* at the bottom, press OK, and
  double-click it again.

## First boot on the board

What to look at on a board. Each line says what to
look for and where. Most answers are in `/data/braino/` on the card's third
partition, readable from any Linux machine: `braino.log` (Braino),
`hardware.txt` (what the kernel found, MACs scrubbed) and `dmesg.txt`. A
3.3 V serial cable on GPIO 14/15 shows the boot as it happens (115200).

1. **Check the board's name first: it says "Raspberry Pi Zero 2 W".** A
   Zero W or WH looks almost the same, and on one this card stops at the
   rainbow square for ever: the firmware runs, and its 32-bit processor
   cannot run the kernel. Nothing on the card is ever written. The card was
   tried on 2026-12-15 and 16 on a board named as a Zero W, and did exactly
   that, so it says nothing about a Zero 2 W. A Zero W or WH takes the
   [32-bit image](../rpizerow/README.md).
2. **It boots.** A rainbow square, a dark screen, then Braino, with the
   green light beating like a heart. If it stops, the square and the light
   say where: no square is the firmware, the card or the power; a square and
   no heartbeat is the kernel; a heartbeat and no Braino is the display
   (`dmesg.txt` for `vc4`).
3. **HDMI.** `[drm]` in `braino.log` names the connector and mode. Check a
   720p, a 1080p and a 4K television, and one plugged in after power-on
   (hotplug). Check overscan: nothing cut off at the edges.
4. **Memory for the screen.** `cma-64` in `config.txt` should hold two
   1080p buffers. `dmesg.txt`: no `cma: alloc failed`.
5. **Sound.** Braino's cues through the television. `asound.conf` names the
   card `vc4hdmi`; `aplay -l` in `hardware.txt` says the real name.
6. **The remote.** `cec-ctl` in `S05hardware` names the board to the
   television. Do the arrows and OK reach Braino?
7. **Gamepads.** A USB pad through an OTG adapter, and a keyboard. Note any
   pad SDL does not map.
8. **Wi-Fi.** The firmware is `brcmfmac43436` (with `43430` as the fallback
   some boards use); `dmesg.txt` names the file it asked for. Join a network
   from the Wi-Fi screen, then see the station go down a few minutes later
   and come back at the next resync.
9. **The clock.** Correct after boot with Wi-Fi, and after a reboot without.
10. **Data survives.** Make a player, pull the power mid-game, boot: the
    player is there.
11. **Speed.** System Info's Memory tab: worst frame under ~40 ms on the
    launcher and in a busy game, at 1080p. Free memory from `hardware.txt`;
    the budget is 512 MB.
12. **Bluetooth.** `hci0` comes up and Nearby sees another console.
13. **Joining Wi-Fi, and phones.** With no Wi-Fi saved the console makes a
    network of its own and shows its card: `[hotspot] up, at 192.168.4.1` in
    `braino.log`. Then, with the television's remote or a keyboard, no phone
    on the page, and in this order, because the first look used to make every
    later join fail without a word (issue 73):
    1. As the administrator open Wi-Fi, scan, and go Home without joining:
       `[hotspot] down: the Wi-Fi screen is scanning`, then `[wifi] host:
       radio off for sleep`.
    2. Wait about two minutes, until the console's own network is back:
       `[hotspot] up` again.
    3. Open Wi-Fi, scan, choose the home network, type its password and
       press Join. The screen says Connected!, and the log has `[wifi]
       JOIN`, `[wifi] host: joining through wpa_supplicant`, `address up,
       joined` and `[wifi] saved after connecting`.
    4. The card comes up with a new code by itself, a phone on the home
       network opens the page, and the page still answers ten minutes later
       (the station is kept up for phones).
    5. Switch the home network off and start the console again. Ninety
       seconds later its own network is up. Watch something that moves on
       the television for twenty minutes: the picture does not stop when the
       console tries the saved network again (`[radio] network work due:
       starting the station`), and its own network comes back after it.
    6. Switch the home network on, let the console join it, and press Forget
       in Wi-Fi. It is off the network there and then: `[wifi] host: the
       network is left and forgotten`, and with no restart the console's own
       network is up about two minutes later. Put a phone on that and join
       the home network from it as in step 3. The scan lists what was there
       before (`scan from the list read before the console's own network`),
       and the join asks first, on the television and on the phone if it is
       the remote; Join then takes that network away from the phone.
    7. On the home network, press Reset device twice in Settings. The log has
       `[reset] erasing all stored data` and `the network is left and
       forgotten`, then the new start and `[hotspot] up`: the console is as
       new, and the setup's Wi-Fi step says "No network yet". Choose the home
       network there and press Home straight after JOIN. The step says "Set
       up, not connected", and then "Connected" by itself.
14. **The TV remote over CEC.** `hardware.txt` under `== cec` shows a
    physical address. The television switches to the Pi's input at boot,
    and its arrows and OK move Braino's selector. If not, the phone is the
    remote.
15. **Power.** A 5 V 2.5 A supply; no under-voltage lightning bolt, no
    `Undervoltage detected` in `dmesg.txt`.
16. **A game card.** A FAT32 card with `apps/tapsquare/` (from a board) in a
    USB reader, plugged in before power-on: `boot.log` says `game card sda1
    at /media/usb1`, the game is on the administrator's launcher, and after
    a game its `saves/` is on the card. Then an exFAT stick, a card with no
    `apps` folder (passed over), and the reader through a hub with a
    gamepad.

## Licences

The card carries the Raspberry Pi firmware (`bootcode.bin`, `start.elf`,
`fixup.dat`) and the Broadcom/Cypress Wi-Fi and Bluetooth firmware, which are
redistributable binaries under their own licences; everything else is built
from source, and CI attaches the corresponding source (`make legal-info`) to
every image.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
