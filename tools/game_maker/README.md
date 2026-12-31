# The Braino! game maker

Make a Braino! game on your own computer by talking about it: an adult and a
young player together say what they want, press a picture to answer, play it, and
put it on a card. No account, and no internet.

**It is held back from the release for now.** Braino! 5.16 carries no
installer of it and the website has no page about it, because it is still
being worked on; it runs from a checkout of this repository.

What it makes is a **game from a card**: a small WebAssembly program in a
folder. Copy the folder to a microSD card, put the card in a console that
takes card games, and the game is on its launcher. Nothing is added to the
console's own firmware, and nothing has to be flashed.

There are two pages. **The talking page** is the game maker: it is what every
installer, `npx` and the start scripts open, and it asks for an adult first. **The
coding page** is older and is for somebody who works on this repository. It asks
for no adult, has no list of words that mean somebody is hurt, and lets nobody
tick what its model wrote, so an installed copy does not open it at all: not
even from inside the talking page, where one more press by an adult who has
just been asked would open a page without any of that. In a checkout it is
`python tools/game_maker/maker.py`.

On the coding page you say what happens in your game, or start from one that works. A coding
model on your computer writes it. This tool compiles it, checks it against the
rules a console holds a card game to, plays it on every shape of console, and
shows it to you running, to play and to change. Every version is kept. When
you are happy it goes on a card, or into one file for somebody else, or is got
ready to offer to the project.

## The talking page

A game is made by talking: somebody says or types what they want, answers a few
questions by pressing a picture, sees the game's screens, plays it in the page
and writes it on a card. Every installer opens it; in a checkout,
`start-windows.cmd` and `start.sh` do, or

    python tools/game_maker/talk_server.py

- **An adult is asked for first**, and the page answers nothing until one has
  said to be there and to stay.
- **Somebody who is hurt or afraid** is heard by a list of words, which misses
  some of them: [`talk/SAFETY.md`](talk/SAFETY.md) says what happens then and how
  many.
- **No model leads the talk.** Code does, by the words it knows and by what is
  pressed (`talk/`), so it works with no model at all, and that is how it
  starts, from an installer too. `--model default` adds the 7B, once setup has
  downloaded it, which writes titles and content behind the talk; no button of
  the page fetches one. A computer with 8 GB of memory has no room for one.
- **No game is compiled.** A game is a description (`describe/`), checked
  against its rules and put into one of the engine's images (`engine/`,
  `wasm/engine/`). The images are in `.game-maker/engine/`; without them the
  page draws a sketch of the game and writes no card.
- **The whole game is played in the page**, in Braino itself built for a
  browser (`host/web/`), in `.game-maker/console/`.
- **Every game made is kept**, with its versions, and the first page lists
  them: one press opens a game as it was left.
- **A game on a card is never lost to another.** Each game made has an id of its
  own, so two called "Treasure Hunt" stand on a card side by side. Another
  game's folder is never written over; the same game made again is written over
  only after the page has asked, and its players' saves stay. On a Chromebook
  or FydeOS share the card first: in the Files app, right-click it and choose
  *Share with Linux*.
- **What the AI wrote is read by the adult, line by line, before a card is
  written.** A tick belongs to the words, not to their place: a line that was
  changed, joined or put where a read one stood waits to be read, in every
  version, and `weld.for_card()` asks once more of the very words it writes.
  A person's own lines stay when the AI's come, in every version.
- **It hears and speaks** with programs on this computer (`voice/`). They are
  about 280 MB on Windows and 290 MB on Linux (200 MB on ARM), and are fetched
  only when the adult presses the button that offers them. Windows may then lack
  a part of Microsoft's, which is offered by itself, after them. Without them the
  words are typed and read. The sound is wiped
  once it was heard. Of the words, only those put into the game are kept, in it.
- **The helpers answer nobody else.** The writing model's server and the one that
  hears listen on this computer only, each on a port that is free at that moment
  and with a key made anew at every start: the model's is asked for with each
  request (`model.door()`), the ear's is the address itself. A website open in the
  same browser knows neither.

An installer brings the engine and the console. In a checkout, make both, once
`setup.py --compiler` has fetched Emscripten:

    python tools/game_maker/installer/made.py --out .game-maker

## What the coding page can make, and what it cannot

It is good at **simple games**: a quiz, a counting game, pressing things
before time runs out, a small board like noughts and crosses. A small local
model writes a few hundred lines well and cannot hold a big game in its head.

A game from a card is also small by rule ([README](../../README.md#games-from-a-card),
[docs/WASM_SPIKE.md](../../docs/WASM_SPIKE.md)). The maker reads these
figures from the firmware's source, never from a copy here:

| A card game | Limit |
|---|---|
| its `game.wasm` | 64 KB |
| its memory, fixed when it is built | 48 KB, with a 1 KB stack |
| both together, on an ESP32 board without extra memory | about 19 KB, where a byte of program counts three times. The maker says how full such a board is, and when a game may not start on one ([`tools/wasm_budget.py`](../wasm_budget.py)) |
| one call into it | 3 seconds, then the console ends the game |
| what it can call | the calls in [`wasm/braino.h`](../../wasm/braino.h): drawing, the touch point, sounds, its own saves, nearby play. None reaches the internet |
| its text | plain ASCII in two sizes; it is not translated and does not follow the theme |

Ask for one change at a time. "Make the squares bigger" works; "add levels,
sounds and a two-player mode" usually does not.

## The coding page

**My games**, and **a new game**: say what happens in it, or press one of four
games that work (`examples/`) and change that. When your words hint that the
game needs more than pressing -- drawing, dragging, quick taps, typing, telling
colours apart, a second console -- the maker asks about that, in a picture, and
shows which consoles will play the game and which will show it dimmed
(`idea.py`). Everything else it could need is one press further.

**The game itself** is one screen: the game running in the console you choose,
large, and under it the strip of its versions, each with a picture and what was
asked for, ending in the next one: "What is different in version 3?". You play
with a finger or the mouse, or with the arrow keys and Enter. While the model
works, the strip says what it is doing, how long it has taken and how long it
usually takes on this computer; you can go on playing, or press Stop, which
leaves the game as it was.

- **Going back** is a press on an earlier version, which runs it, and *Go back
  to this one*. Nothing is deleted: the next version is numbered after the
  last.
- **Try every console** opens and presses the game on each shape of console and
  says what went wrong in words, with **Mend it**, which hands the model that
  fault and nothing else.
- **Keep a check**: play up to something that must always work, press it, and
  tick what the screen has to say there. The same presses are made again after
  every change, and you are told if they no longer come out the same: mend it,
  or say that it is right now. The checks are in the game's own folder
  (`checks.json`) and go with it.
- **Put it on a card** writes `apps/<id>/` to the card you choose, reads it
  back, and leaves every other file on the card and the game's `saves/` alone.
  A card is a removable drive. On Windows one that is not FAT32 is refused,
  because no console reads it; elsewhere look at the card yourself.
  On a Chromebook or FydeOS a card is seen
  once it is shared: in the Files app, right-click it and choose *Share with
  Linux*. A zip is there for a computer that cannot see the card.
- **Share it** saves `<id>.braino-game`, which somebody else's game maker
  opens: what the game is called and its two sentences, its source, the game
  built, a picture, and the checks with the words that were typed for them.
  What was typed to have the game made is not put in it, and the launcher's two
  sentences are not made from that: they are neutral until you write your own,
  where the page says that they go along. (The C source is as the model wrote
  it.) A file from somebody else
  is read with doubt (`share.py`): only those five members, up to a size.
  Opening it compiles nothing. The game in it is held to everything a console
  asks of a card game, and is played shut in, as from a card. Its source is
  compiled only for **Run the checks**, for **Offer it to everyone** and for a
  change you ask for, behind the walls below.

A card, a zip, a shared file and a console's window are always given the
version the game is. A change is made beside it, and only one that was built,
opened and pressed without a fault takes its place; after any other, a Stop or a full
disk, every file is what it was. Which version the game is stands in one small
file that is only ever replaced whole, and which also says whether the working
files are to be put back; so the maker can be ended at any moment, and the next
start knows.

The page is light or dark with the computer, or as you choose; it holds at 200%
zoom, and all of it works from the keyboard and with a screen reader. It asks
nothing of any other place, and its own server's header forbids it to.

## What the compiler may see

A C compiler reads whatever file a source names, and a source can come from the
model or from somebody else. So every source goes to it one way, `walls.py`:

1. Only a **small C** is let through, and everything else is refused before any
   program is started: plain ASCII letters, no other line than
   `#include "../braino.h"`, `#define`, `#undef` and `#if` and its like may
   begin with `#`, and no assembler, `##`, `__FILE__`, `__has_include`, raw
   string, trigraph, line joined with a `\`, or quote mark left open. The maker
   does not try to read all of C as the compiler does; what two readers could
   take differently is what is left out. This reading is one pass, however bad
   the text. (A byte-order mark in front, as Notepad writes one, is taken off.)
2. The preprocessor runs in a temporary folder on files called `game.c`,
   `../braino.h` and `../inc/stdint.h`, in a file system that holds those three.
   Any other name is answered "not there", and no folder of this computer is in
   any name it could put into a game.
3. What came out is read again with every macro opened up. A file name in it is
   compared as text with those three; no file is asked after for being named.
4. That text alone is compiled, in a file system with nothing in it, by a
   compiler told to take no assembler (`-fno-gnu-inline-asm`), and the game is
   linked from the object it made.

Each step may take 60 seconds, 8 MB of disk and 1 GB of memory (4 GB of
addresses outside Windows, where the shell's `ulimit` keeps the count and macOS
keeps none), and is ended past that.

## What a game needs

What a game cannot be played without goes into its listing (`needs = ...` in
`game.txt`), which is what a console reads. A game that needs nothing is played
by pressing what it draws, which every console can do.

None of that is a table kept here. `needs.py` reads the abilities from
`src/hal/PlayAbilities.h`, the listing's words from `src/wasm/CardGame.h`,
the kinds of console and their labels from `src/engine/Compatibility.h`, and
each Linux console from `host/consoles/*.conf`. `python tools/game_maker/cli.py needs
quick-taps` prints the answer for one choice.

Another console in the room (`nearby`) is always "better with": it never dims
a game.

## The card folder

```
.game-maker/card/apps/<id>/
    game.txt     the listing: id, title, subtitle, blurb, needs, memory, sha256
    game.wasm    the game
    saves/       empty; the console keeps the game's scores and saves here
```

An Android tablet is the exception: Android lets an app write on a card
only in its own folder, so a tablet keeps a game's saves in
`Android/data/io.github.iamankushpandit.braino/apps/<id>/saves/` on the same
card, where other consoles do not look.

Copy `apps/` to the top of a microSD card formatted FAT32; the README's
[Putting a game on a card](../../README.md#putting-a-game-on-a-card) says
where the card goes in each console (on a Raspberry Pi, a USB card reader).
That is the layout `src/wasm/CardGame.h`
defines; the listing's `memory` and `sha256` lines are written from the file
that was built. A card's games are the administrator's until they are given
to a player in that player's games list.

The game's source is `wasm/<id>/` in this repository: `<id>.c`, written
against `wasm/braino.h`; `build.sh`, which compiles it with the same flags as
`wasm/duel/build.sh`; and `game.txt` without the two built lines. That folder
is what is offered to the project.

## Where it runs

Setup is written for **Windows** 10 and 11, **macOS** on Apple Silicon and on
Intel, and **Ubuntu** (22.04 and later), on x86-64 or ARM64, with nothing
installed first and no administrator. It writes nothing outside
`.game-maker/` at the top of this repository. It needs about 8 GB of memory
(16 GB for the usual model), about 12 GB of free disk, and the internet once.

Three parts of the tool need different things, and setup brings the first two
to every system:

- **Writing, compiling and checking a game** needs a clang with the `wasm32`
  target. Setup's Emscripten brings one; a system clang (15 or later, with
  `wasm-ld`) is used where there is one; `CLANG=<path>` names another.
- **Opening it, playing it and trying it on every shape of console** needs
  Node, which Emscripten brings as well, and the browser. This is the
  **maker's own player** (below), so a game is opened on Windows, macOS,
  FydeOS and Linux alike.
- **Opening it in the console's own program** needs the PC build of
  Braino! with card games on and its test hooks
  (`cmake -S host -B <dir> -DBRAINO_CARD_GAMES=ON -DBRAINO_TEST_HOOKS=ON`:
  only a test build takes the commands that open and play a game, and the
  pairing code the television shape types),
  which is a native program: cmake, a C++ compiler and SDL2. That is Linux,
  or WSL on Windows, today. The maker builds it where it can and uses the one
  named in `BRAINO_HOST_BIN` otherwise. Where it is, *Try every console* runs
  the game in it too and offers its window. Without it a game is still played
  in the maker's own player, and the checks before sending say that the
  console's own program did not run here.

### The maker's own player

`web/console.js` is a second, small reading of `wasm/braino.h`: every call a
card game has, drawn into a picture in memory with the console's own two fonts
(TFT_eSPI's, read from the copy setup downloads; without it a bar stands for
each word). The page runs it in a worker, which it ends when a game does not
come back within three seconds. It has the memory a console would give it and
no more (`web/memory.js` looks at every place the game reads or writes), and
its saves are a console's: four places of 512 bytes, zeroes where nothing was
saved. `web/try-game.js` runs it in Node, which is how
`player.py` opens a game on every shape, presses what it draws fourteen times
and says what it found: an empty screen, nothing to press, a press nothing
answers, a button or a word past the edge, a button the arrows cannot get to, a
loop that never ends, a trap, a save no console keeps, or a call that thinks
for more than a second of this computer's own time, which a console, many times
slower, would end at its three.

It is not the console, and the page says so. It draws where a console draws,
and holds a game to the same area on each shape, but its colours are a
computer screen's, it is faster, and Nearby is not in it: there is never
another console in the room.

## On Windows, from the installer

`braino-<version>-game-maker-windows-x64.exe`, with its `.sha256`, is an
installer for Windows 10 and 11 on x64. It is the way in for somebody who has
never used git: no repository, no terminal. What it is and is not, how to
install it and how to use it, with pictures of its page, is
[`site/gamemaker.template.html`](../../site/gamemaker.template.html), a page
of the website that is published with the installers.

- **It installs for one user, with no administrator**, into
  `%LOCALAPPDATA%\Programs\Braino Game Maker`, and puts **Braino! Game
  Maker** and its uninstaller in the Start menu. The entry runs
  `start-windows.cmd`: a window that is the game maker while it runs (close
  it to stop it) and the page in the browser.
- **It carries the game maker and a Python to run it on**: the repository's
  files at that release, without the website, its pictures, the printable
  cases and the agents' and editor's settings, which the maker does not
  read; and python-build-standalone's CPython 3.12.16, the build and
  checksum `setup.ps1` pins, without its
  debug files, its tests and Tk. Its `THIRD-PARTY-LICENSES.txt` says what
  else that Python contains.
- **It opens the talking page, ready to use**, and asks for an adult. It needs
  no download to make a game. Hearing and the voice are fetched when the adult
  presses the button that offers them, each file against its checksum, and a
  download cut off carries on.
- **The uninstaller removes everything it installed and everything the page
  downloaded**, and asks before deleting a writing model, where somebody has
  fetched one with setup, and before deleting the games you made, which are yours.
- **It is not signed.** Windows shows *Windows protected your PC* the first
  time; **More info**, then **Run anyway**, opens it. The `.sha256` beside it
  and the release's `SHA256SUMS.txt` say what the file should be:
  `(Get-FileHash <installer>).Hash` in PowerShell prints its checksum.

An installed copy is not a checkout. For the steps in a terminal (`cli.py`) that
means three things. It has no
git: a finished game is packed into `<id>-to-send.zip`, with its commit
message and its pull request's text, to upload from GitHub's own page,
rather than committed. It runs the game's own two checks and the two
repository checks that read the game's files (`check_licenses.py` and
`check_identifiers.py`, which list files without git there, through
`tools/repo_files.py`); the others check the console's own code, which the
copy does not change, and run on GitHub when the game is sent.
`check_about.py` would ask GitHub, and the game maker reaches the internet for
nothing but what the adult fetches. And it has no C++ compiler, so it plays a game
in the maker's own player and not in the console's program; that check is
listed as not run on this computer, there and in the pull request's text.

The installers are built in GitHub Actions, never kept in the repository:
`.github/workflows/game-maker-installer.yml` runs `installer/build.py` with
Inno Setup on a Windows runner, installs the result, starts it, asks the page
for things with no adult there and must be refused each
(`installer/ask_page.py`), tries to open the coding page and must not,
uninstalls it and checks the folder is
gone. A pull request that reaches the game maker runs it, and so does a
release while `PUBLISH_GAME_MAKER` in `tools/release_ready.py` is on, which
attaches the installer and its `.sha256` only after that has passed. `python tools/game_maker/installer/build.py --out <dir> --stage-only`
writes the folder the installer would install, without Inno Setup.

## On FydeOS and ChromeOS, from the installer

`braino-<version>-game-maker-fydeos.sh`, with its `.sha256`, is the game
maker for FydeOS and ChromeOS, installed in their Linux
environment (the Debian container they call Linux; Crostini). The maker
runs inside the container, and its page opens in the browser outside it:
the system forwards every port 1024 and above that a program in the
container listens on to the same port on the browser's own `127.0.0.1`.

- **It is one shell script, not a `.deb`.** The game maker writes where it
  is installed: the games made in `wasm/`, everything it downloads in
  `.game-maker/`. So it is installed for one person, in their own folder,
  with no sudo, as on Windows; a `.deb` would put it where only root may
  write. The launcher's own Uninstall, for a `.deb`, removes it without
  asking anything, where this uninstaller asks before deleting the model
  and the games. And one script works on x86_64 and ARM64.
- **What it installs**, into `~/.local/share/braino-game-maker`: the
  repository's files at that release, without the website, its pictures
  and the printable cases (packed into the script, about 7 MB), and a
  Python to run them on. The Python is not in the script: it downloads it
  at install, from python-build-standalone on github.com, the build and
  checksum `setup.sh` pins (CPython 3.12.16, about 57 MB on x86_64, 45 MB on
  ARM64; about 290 MB on disk once unpacked, with the maker's 27 MB), so a
  checkout, a Windows install and a FydeOS install run on the
  same Python. Its licence is in `.game-maker/runtime/python/`.
- **The launcher.** It adds **Braino! Game Maker** and **Stop Braino! Game
  Maker** (`.desktop` files in `~/.local/share/applications`, which the
  system shows beside its own apps) with the Braino! badge as the icon.
  The first runs `installer/fydeos/open.sh`: it starts the maker with no
  window of its own, its output in `.game-maker/maker.log`, and the maker
  opens its page in the browser; when the maker is already running it only
  opens the page again. The second runs `stop.sh`, which stops the maker
  and the model it started.
- **It opens the talking page, as on Windows**, and the page offers hearing and
  the voice there.
- **The uninstaller**, `sh ~/.local/share/braino-game-maker/tools/game_maker/installer/fydeos/uninstall.sh`
  in the Terminal, stops the maker, removes every file the installer put
  there (it keeps a list), the Python, everything it downloaded
  and the launcher entries, and asks, No unless you type y:
  whether to delete a writing model, and whether to delete the games made
  with it. What is kept is listed, and installing again keeps it.
  `--delete-model`, `--keep-model`, `--delete-games` and `--keep-games`
  answer without asking. The launcher's own Uninstall does not work for
  it, because no package owns it.
- **Installing again** over an install replaces its files and keeps what
  it downloaded and the games made with it.

An installed copy on FydeOS is the same as on Windows in what it checks and
how a game is sent (above), and in where it opens one, unless
`sudo apt install g++ libsdl2-dev` gives the container a C++ compiler for the
console's own program (untried; see "What is not done").

`game-maker-installer.yml`'s `fydeos` job builds it with
`installer/build_fydeos.py` and tries it in fresh Debian 12 and 13
containers with `installer/fydeos/try-in-debian.sh`: installed as an
ordinary user, its copy's tests and file checks run, started from its
launcher entry's own command, its page asked as
on Windows, opened a second time (one maker, not two), stopped from its Stop
entry, uninstalled keeping a model and a game and then, installed again,
uninstalled deleting both, until the home folder is as it was. `verify` and
the release's `publish` wait for it, as for the Windows one.
`python tools/game_maker/installer/build_fydeos.py --out <dir>` builds it on
any computer with git; `--ref "$(git stash create)"` builds uncommitted work.

## What was run, and what was not

On 2026-12-22, on a Windows 11 laptop (a six-core, twelve-thread processor,
32 GB of memory, no graphics card used) with Ubuntu in WSL, and with the
processor kept busy throughout by other builds:

- **Setup, from nothing, on Windows:** `setup-windows.cmd` fetched, checked
  and installed everything in the table below into `.game-maker/`: 6.8 GB.
  By the folder's dates it took about 33 minutes, the model's 4.7 GB about
  3.5 of them.
- **The maker, started from `start-windows.cmd`, making a game:** "Apple
  Count", made through the page's server with the default model. The model
  read the brief (about 4,700 tokens) in 8 minutes and wrote 3,264 tokens at
  1.2 a second: **54 minutes** for the first round. It compiled with
  Emscripten's clang in about a second and the round was reported passed,
  because the maker did not open a game on Windows then; it does now.
  Opened afterwards in the PC build in WSL, it was stopped in its
  first frame on every shape (`[trap] stack overflow`): the model had
  written `button[3]` to `button[10]` into an array of three, and the game
  was still the starter's square to tap, with no apples.
- **A change asked for in words:** the crash and the missing apples
  described in the Change box. The model read about 6,000 tokens in 13
  minutes and wrote 2,245 at about 0.6 a second: about **70 minutes**. The
  result played on every shape, with nothing stopped -- but it was still
  not the game asked for: a menu of buttons 1, 2 and 3 that each start a
  round of tapping a green circle, and no apples to count. A 7B model on a
  laptop processor writes a working small game in an hour or so; what it
  writes is the starting game with a few things changed, and getting the
  game you meant takes more rounds than that.
- **A click in the maker's window froze it.** Twenty minutes into that
  change the window was clicked, Windows started a text selection there,
  and the maker stopped at its next line of output; the model finished
  into a connection nobody was reading. Esc in the window set it going
  again. The maker now turns that selection-on-click off for its own
  window at start (checked: the console's Quick Edit bit is off); a real
  click on the fixed maker was not tried.
- **Closing the maker's window** ends the model with it, and its memory
  comes back (about 8 GB); tried with the window Windows Terminal opens.
- **Every shape, with the PC build in WSL** (`BRAINO_HOST_BIN`, run from
  WSL): the starting game played on every shape, opened as a player given the
  game -- see "How each console is pressed, and as whom".
- **The tests:** `test_card.py`, `test_loop.py`, `test_needs.py` and
  `test_patch.py`, with the maker's own Python on Windows.
- **The FydeOS installer, in WSL's Ubuntu 24.04** (a scratch home folder,
  the maker on port 8799): built from the uncommitted tree, then every step
  `try-in-debian.sh` takes, all passing -- installed, its Python downloaded
  and checked, its tests and checks run in the installed copy, started from
  the launcher entry's command, its page answering with the six downloads
  of the first start (5.5 GB, nothing downloaded), opened again without a
  second maker, stopped, uninstalled keeping a model and a game, installed
  again over them, uninstalled deleting both, and the home folder as it was.

And on 2026-12-29, on the same laptop, with the page as it is now:

- **The whole page, in Chrome**, with a stand-in that answers as the model does:
  an example opened, a new game made, changed, one that did not compile, one
  that was stopped, a check kept and replayed, every console, a made-up card
  written, going back; at 1280x800, at 1920x1080 and at 200% zoom, light and
  dark. Games were compiled by clang 18 in WSL.
- **The tests**, `test_player.py` and `test_making.py` among them.
- **Not run:** the new page with a real model behind it; any of it on macOS or
  plain Ubuntu; a real card in a real reader; a screen reader; a game on a real
  console; anything on FydeOS or ChromeOS themselves (see "What is not done").

## What is not done

- **The installer's licence file is not complete.** python-build-standalone's
  install-only archive carries CPython's licence (with bzip2's and Tcl's), and
  `THIRD-PARTY-LICENSES.txt` adds Inno Setup's and the Apache-2.0 text, but
  for libffi, SQLite, zlib, xz, mpdecimal and Expat it gives the name, the
  licence and the holders, not the text. Their texts are in
  python-build-standalone's full archives, which the build does not fetch yet.
- **The voice's button has not been pressed on a clean computer.** Its order is
  tested with stand-ins (`test_talk_live.py`), and `voice/try_parts.py` makes the
  same downloads, checks them and hears and speaks with them in GitHub Actions.
- **An installed copy has no writing model** and no button that fetches one.
- **A small ESP32 board plays none of the talking page's games.** The smallest of
  the examples needs over two and a half times the memory it has
  (`test_pack.py` prints each); the page says so for every game.

- **The FydeOS installer has not been run on FydeOS or ChromeOS.** WSL's
  Ubuntu and, in Actions, Debian containers are the nearest things here.
  Only the owner's FydeOS machine can show: that the two launcher entries
  appear in the launcher, with the icon; that the page opens in its browser
  from the entry, through the system's port forwarding (if it does not,
  Settings, Linux, Port forwarding, add 8765); that Stop and the uninstaller
  work from there; whether `sudo apt install g++ libsdl2-dev`
  lets it build the PC build and open a game; and ARM64 at all.

- **Two players over the air, and games for a room on its phones.** The maker's
  own player has no second console, so a nearby game is opened alone there.
  Group games from a card need calls no console has yet.
- **How full a stage is.** The page says how much of what a console gives a game
  this one takes. Games in stages, and a budget per console, wait for the
  console's side of it.
- **The coding page does not use Braino in the browser.** The talking page plays a
  game in it (`host/web/`); the coding page still has a player of its own.
- **A game is played with keys only through `braino_button`.** What a game
  draws with it is a stop for the d-pad's selector on a console with keys, a
  remote or a phone, and OK presses it; what it draws any other way can be
  pressed only with a finger. `braino_keys()` answers 0. The brief tells
  the model to draw everything pressable with `braino_button` and to rely
  on single presses; a game that is awkward that way should say what it
  needs. The every-console test now presses each console with its own
  controls, so a game that cannot be reached by keys fails there.
- **Every game from a card wears the same launcher icon.**
- **A real console.** Its colours, its speed (a board runs a game many
  times slower and sends every pixel down a wire) and what pressing feels
  like are only seen on one.

## Set it up (once)

**Windows:** double-click `tools\game_maker\setup-windows.cmd`.

**macOS and Ubuntu:** in a terminal, `sh tools/game_maker/setup.sh`.

Setup first says what it still has to download and how big that is, and
waits for Enter. Every download prints a progress line and is checked
against a pinned checksum, with one exception: Emscripten's parts on a Mac,
which emsdk fetches itself and checks against nothing (see "Downloads checked, and
resumed" below). If the connection drops, run setup again:
it carries on where it stopped, and skips what is done. Then start the
maker:

**Windows:** double-click `tools\game_maker\start-windows.cmd`.
**macOS and Ubuntu:** `sh tools/game_maker/start.sh`.

It opens a page at `http://127.0.0.1:8765/`. That page is served by your own
computer to your own computer and nothing else can reach it.

## What setup downloads

| What | From | Size | Licence |
|---|---|---|---|
| **Python 3.12.16**, a build that runs from any folder (python-build-standalone 20261215) | github.com/astral-sh | 21-57 MB | PSF |
| **CMake, Ninja, Pillow, uharfbuzz** (into that Python only) | pypi.org | about 45 MB | BSD-3, Apache-2.0, MIT-CMU, Apache-2.0 (HarfBuzz: MIT) |
| **Emscripten 7.0.5**, with its compiler (LLVM) and Node, and on Windows a Python of emsdk's own | github.com/emscripten-core, storage.googleapis.com | about 780 MB | MIT and University of Illinois/NCSA; LLVM: Apache-2.0 with LLVM exceptions; Node: MIT; Python: PSF |
| **TFT_eSPI, ArduinoJson, map-n-flag**, the libraries Braino!'s PC build pins | github.com | 7.6 MB | FreeBSD, MIT, MIT |
| **FreeType 2.13.2** source | download.savannah.gnu.org | 3.9 MB | FreeType Licence |
| **llama.cpp** b13171, its build for your system without a graphics card | github.com/ggml-org | 13-26 MB | MIT |
| **The coding model**, one of the three below | huggingface.co | 1-19 GB | Apache-2.0 |

Where setup can make the PC build, CMake also fetches **wasm3 0.5.0** (MIT,
github.com/wasm3), the runtime a console runs a card game in, at the tag
`host/cmake/BrainoSources.cmake` pins.

The model is chosen by memory:

| Memory | Model | Download |
|---|---|---|
| under 10 GB | Qwen2.5-Coder 1.5B Instruct, Q4_K_M | 0.99 GB |
| 10 GB or more | Qwen2.5-Coder 7B Instruct, Q4_K_M (the usual one) | 4.7 GB |
| asked for: `setup --model big` | Qwen3-Coder 30B-A3B Instruct, Q4_K_M | 18.6 GB |

All three are Apache-2.0, which is what lets a game written with one be
offered under the project's contribution terms. Qwen2.5-Coder **3B** is
left out on purpose: its licence (the Qwen Research Licence) does not allow
commercial use.

None of this is for an installed game maker, whose page needs only a Python
(the Windows installer carries it, the FydeOS installer downloads it) and the
voice, if the adult asks for it. All of it is for the coding page and for
building what the installers carry.

After setup the maker talks only to the model on `127.0.0.1`. Braino!
itself is unchanged by any of this: the console still sends exactly the four
things listed in the main README's Privacy section, and a game made here adds
nothing to them -- a game from a card has no call that sends anything.

`BRAINO_MODEL_URL=http://127.0.0.1:<port>/v1` uses a server you already run
instead (llama-server, or Ollama's OpenAI-compatible API), with
`BRAINO_MODEL=<its name for the model>`; check that model's licence yourself.

## How it works

1. **What the game needs** (`needs.py`, `idea.py`), asked first where the words
   hint at it, with the consoles that will play it.
2. **The rules part is done by the tool, not the model** (`scaffold.py`,
   `card.py`): the game's id, its folder under `wasm/`, its listing, its
   build script, the licence notice on its files, and a small working game
   to start from (`templates/`). Nothing of the console is edited.
3. **The model writes only the game's one C file**, `wasm/<id>/<id>.c`. It
   is given a short brief (`brief.md`: the game's area and its size, `init`
   and `frame`, the drawing calls, presses, sounds, saving, the fixed
   memory, the three-second rule, no C library, no internet) and the game as
   it is.
4. **The tool checks every answer** (`agent.py`): the notice is put back;
   the source is read for what a card game may not do; it is compiled where
   no other file can be seen; the
   `.wasm` is read without running it -- only the console's own calls,
   `init` and `frame`, inside the size and memory limits; the card folder is
   packed; the game is opened and pressed in the maker's own player on every
   shape (`player.py`); and, where there is a PC build, on the smallest panel
   in that, so a trap, an empty screen or a call that does not return is
   caught.
5. **A repair is small** (`patch.py`). What went wrong goes back to the model
   in the compiler's or the console's own words, with only the lines it
   names, and the model answers with search-and-replace edits instead of
   rewriting the game. After four tries the version before stays the game.
   One that passes is kept as the next version (`versions.py`) and the checks
   kept with the game are replayed; a check that fails does not refuse the
   version, because the change may have been meant to end it. The person is
   asked.
6. **Every shape of console, in the console's own program** (`host.py`): the PC build runs the game once
   for each panel size the boards have (read from the board profiles), as a
   touchscreen console, and once under each console profile in
   `host/consoles/` that takes card games, at that console's own size. The
   program itself decides, from the listing, whether to play the game or
   show it dimmed; a shape passes when it did what the listing says. Where
   it plays the game, the game is pressed the way that console is held
   (below), and every press is reported with whether the game answered.
   Each run's pictures are the program's own frames. The page can also open
   the game in that program's window, for a player it was given to.
7. **Every check** (`checks.py`): the game's own four, then every
   `tools/check_*.py`, in plain words.
8. **Send it** (`submit.py`): the contribution terms are shown first and must
   be accepted. Then `wasm/<id>/` is committed on its own branch,
   `feat/<id>`, and the pull request's text is written to a file. The tool
   does not push or open the pull request: it shows you the two commands
   that do, for you to run when you are ready.

### How each console is pressed, and as whom

A card game is opened by a player who has been given it. Guest is given no
card games -- that is the console's rule (`src/wasm/CardGrant.h`), and the
test keeps it -- so before each run, and before a window is opened to
play in, `host.py` adds a player called `Tester` over the serial console (`profile-add`), chooses it in the player picker,
gives it the game (`game <slot> <id> on`, asked again until the launcher has
read the card) and only then opens the game. A run that is still refused says
so in the console's own words.

Then the game is pressed five times, by whatever that console has:

| Console | Pressed with | Through |
|---|---|---|
| A touchscreen board, each panel size | taps on each control the game draws, then nine points across its area | `@tap` |
| A board with keys (the Attaky Core) and the handhelds' profiles (`controls = dpad a ...`) | the d-pad to the next control, then A | `@key`, the BRAINO_TAPS key table |
| A console on a television (`display = hdmi`, the Raspberry Pi) | a remote's arrows and OK | the phone page's `key` messages, the same handler as the TV's remote |
| The same, when the game needs drawing | a phone's touch pad, dragged across the area | the phone page's `t d` / `t u` |
| The same, when the game draws four answers in two rows of two | a phone buzzing in and answering | the phone page's `buzz` and `answer` |

A press counts as answered when the game's controls changed or its picture
changed outside the selector's ring and the press point; a game that moves
on its own with nothing pressed is reported as "cannot tell" rather than
answered. It says the game reacted, not that the press scored: a round that
ends on its own clock in the same moment counts too. Each run in `checks.py`
and on the page lists every press and what it did.

Run on 2026-12-22 in WSL's PC build with card games (Debug, sanitizers on),
with `wasm/tapsquare/` built four ways -- with no needs (as it ships
now), saying it needs quick taps (as it was first made), and saying it needs
drawing -- and a four-answer quiz:

| Shape | Tap Square, no needs | needs quick taps | needs drawing | four answers |
|---|---|---|---|---|
| Touch, 320x240 and 480x320 | 6 taps, all answered | 6 taps, all answered | 6 taps, all answered | 5 taps, all answered |
| Keys, 320x240 (Attaky Core) | 5 d-pad + A, all answered | 5, all answered | 5, all answered | 4 questions answered in a row |
| Allwinner H700, Anbernic RG40XX V | 5 d-pad + A, all answered | dimmed, as listed | dimmed, as listed | 4 questions answered in a row |
| Raspberry Pi Zero W, 1280x720 | 5 remote presses, all answered | dimmed, as listed | 5 remote presses and 2 phone strokes, all answered | 4 by remote, then a phone buzzed in and answered |
| Raspberry Pi Zero 2 W, 1920x1080 | 5 remote presses, all answered | dimmed, as listed | 3 remote presses and 2 phone strokes, all answered | 4 by remote, then a phone buzzed in and answered |

Every run opened the game as Tester; none was refused. A Pi run took from half
a minute to six minutes there, mostly in reading 1920x1080 frames under the
sanitizers, and longer while other builds shared the machine. On a
television console the phones' card is up at the start, so the picker is
reached by one press off the card's buttons, which only puts it away.

`cli.py` does steps 1, 2, 4 (without the model), 6 and the packing from a
terminal, for somebody writing the C file themselves:

```
python tools/game_maker/cli.py needs [word ...]
python tools/game_maker/cli.py new --title "Tap Square" --subtitle "Tap the square." \
        --blurb "Tap the square before time runs out." --idea "..." --needs quick-taps
python tools/game_maker/cli.py build tapsquare
python tools/game_maker/cli.py test tapsquare
python tools/game_maker/cli.py card tapsquare --to /media/card
```

[`wasm/tapsquare/`](../../wasm/tapsquare/) is the starting game, made exactly
that way. Its listing has since dropped `needs = quick-taps`: the table above
shows a remote and a d-pad play it too, and it is the game every release
ships ready for a card (`tools/pack_card_games.py`), for every console.

## Design decisions

Each choice, why, and what was turned down.

- **A card game, not a firmware game.** The maker used to add a game to the
  firmware: a dozen files edited by rule, a rebuild of the console for every
  try, and a board's flash to fit into. A game from a card touches nothing
  of the console, builds in a second, and reaches a player on a card.
- **Needs before the game.** A game written first and found to need a
  finger afterwards is a game that has to be written again for half the
  consoles. Asked first, the need shapes the brief the model is given.
- **A player of its own, beside the console's program.** The PC build is the
  truth and needs a C++ compiler, which a person who wants to make a game does
  not have; the maker once passed games on Windows that crashed on every
  console. Rejected: shipping a compiled PC build per system, and compiling
  the runtime with Emscripten, which would add wasm3, SDL and a second build
  to setup to run a `.wasm` in a browser that runs `.wasm` already.
- **Checks are played, not written.** A person shows what must work by doing it.
  A check is presses and the words on the screen after them, so it reads the
  same after the colours, the sizes or the console change.
- **The compiled game is not committed.** `wasm/<id>/` holds source, and the
  card folder is made in `.game-maker/`. Whoever reviews a game builds it.
- **The model is not asked to use keys.** `braino_keys()` answers 0 today,
  so a game written around it would work nowhere. It draws its buttons
  with `braino_button` instead, and the console's selector does the rest.
- **Two tiny starters, then one Python path.** `setup.ps1` and `setup.sh`
  only fetch a Python; everything after is `setup.py`, the same on every
  system. Rejected: a starter per system doing the whole setup, and using a
  Python already installed.
- **python-build-standalone for that Python.** It is a CPython built to run
  from any folder, published for all five systems with checksums.
- **llama.cpp's llama-server for the model.** About 25 MB, MIT, a CPU build
  for every system, and the same OpenAI-compatible API Ollama has, so either
  can be used.
- **The model chosen by memory, Apache-2.0 only.** The 7B fits 16 GB; the
  1.5B is the one that fits 8 GB; the 30B-A3B writes better but is 18.6 GB
  and needs 32 GB of memory, so it is asked for rather than chosen.
- **Short briefs, patch-only repairs, four tries.** On a processor the
  model reads a few hundred tokens a second and writes a few, so every
  token in and out is waiting time. The licence notice is taken out of what
  the model is shown and put back afterwards; a repair is the error and its
  lines, answered with edits.
- **Downloads checked, and resumed.** Every file setup fetches is pinned to
  a version and a SHA-256, and a cut-off download carries on from where it
  stopped. A site that is busy is asked again after as long as it says, up to
  three times; after that setup, and the talking page, say that the site
  turned the download away and that nothing is wrong with this computer.
  emsdk checks nothing it downloads, so setup fetches Emscripten's
  parts itself, checks them, and leaves them where emsdk looks
  (`EMSDK_KEEP_DOWNLOADS`), for Windows on x64 and for Linux on x86_64 and
  ARM64 (`EMSDK_ARCHIVES` in `setup.py`; Node's sums are nodejs.org's, and
  Emscripten's are the ones emsdk itself publishes). On a Mac emsdk still
  fetches them unchecked, and setup says so. The pip packages are pinned in
  `requirements.txt` with the SHA-256 of every file, and pip takes no other;
  their cache is kept in `.game-maker/pip-cache`, not the user's own.

## Files

| File | Does |
|---|---|
| `setup.ps1`, `setup.sh`, `setup-windows.cmd` | fetch Python, then run `setup.py` |
| `setup.py`, `requirements.txt` | everything else setup does, the same on every system (`test_setup.py`), and the Python packages with their checksums |
| `installer/` | the Windows installer: `build.py` stages it and runs Inno Setup on `braino-game-maker.iss`; and the FydeOS one: `build_fydeos.py` packs the repository under `fydeos/install.sh`, whose `open.sh`, `stop.sh` and `uninstall.sh` are the launcher entries and the uninstaller, tried by `fydeos/try-in-debian.sh`; `ask_page.py` is what every installed copy's page is tried with |
| `npm/` | the package for `npx`: `build.py` packs it, `bin/` installs, starts and removes it (`test_npm.py`) |
| `installer/made.py` | builds what the installers carry and the repository does not: the engine's images and Braino for a browser |
| `talk_server.py`, `talk_live.py`, `talk_api.py`, `web/talk.html` | the talking page, on 127.0.0.1 only (`test_talk_server.py`, `test_talk_live.py`; `walk_page.js` walks it in Chrome) |
| `kept.py`, `sdcards.py` | the games made here, each with an id no other has, and putting one on a card where another game is never written over (`test_talk_live.py`) |
| `talk/`, `describe/`, `voice/`, `engine/` | the talk (`test_talk.py`, `test_away.py`), a game's description (`test_describe.py`, `test_careless.py`, `test_pack.py`), hearing and speaking (`test_voice.py`, `test_parts.py`), the engine's build (`engine/test_engine.py`) |
| `start.sh`, `start-windows.cmd` | open the talking page |
| `maker.py` | the coding page's server, on 127.0.0.1 only; it does not open in an installed copy |
| `web/maker.js`, `web/maker.css` | the coding page; `web/console.js` is the maker's own player, `web/memory.js` holds a game to a console's memory, `web/player-worker.js` runs it for the page and `web/try-game.js` in Node |
| `player.py` | a game on every shape in that player, and the checks kept with it (`test_player.py`) |
| `fonts.py` | the console's two fonts, out of the library setup downloads |
| `versions.py`, `share.py`, `removable.py`, `idea.py` | earlier versions, one file to give away, the cards in this computer, and what the first words say (`test_making.py`, with the page's own answers) |
| `examples/` | the games a person can start from |
| `cli.py` | the same steps from a terminal, without the model |
| `local.py` | this computer: where things are, running a tool |
| `needs.py` | what a game can need and which consoles give it, read from the firmware (`test_needs.py`) |
| `scaffold.py`, `templates/` | a new game's folder and its starting game; removes them too |
| `card.py` | the compiler and its flags, reading a `.wasm`, the listing and the card folder (`test_card.py`) |
| `walls.py` | what the compiler may see of this computer: the game, `braino.h` and nothing (`test_walls.py`) |
| `brief.md`, `model.py`, `agent.py`, `patch.py` | the brief, the model server, the loop and the repairs (`test_loop.py`, `test_patch.py`) |
| `devices.py` | every panel size, from the board profiles |
| `host.py` | the PC build with card games: building it, and a game on every shape, opened by a player it was given (`test_host.py`, on `stand_in.py`, a console that is a script) |
| `drive.py` | how each shape is pressed -- taps, the d-pad and A, a remote, a phone -- and telling whether the game answered (`test_drive.py`) |
| `checks.py` | a game's checks and the repository's, in plain words |
| `submit.py` | the terms, the commit and the pull request's text (`test_submit.py`) |
| `ftraster/`, `webtests.py` | not part of making a card game: FreeType for `tools/gen_lang.py` where the system has none, and the firmware's host tests under Emscripten |

The maker keeps its own state, logs, pictures and card folders in
`.game-maker/` at the top of the repository, or of the folder the installer
put it in. It is ignored by git.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
