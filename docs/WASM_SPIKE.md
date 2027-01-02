# Spike: WebAssembly apps on the console

**Question.** Can the console load a WebAssembly app at run time -- from the
SD card, not compiled in -- and run it with acceptable graphics performance,
on an ESP32 as well as on Linux?

**Answer, in one line, as the spike found it.** It worked -- the app loaded
from the SD card and ran -- and on a classic ESP32 it was not worth having: the runtime did not fit beside the 53 games, and with the console's
radios up the heap left a 3.7 KB app about 9 KB to spare. On Linux, and on
a board with PSRAM, it was a different question, and the same file ran there
unchanged. Recommendation at the end. What was built since -- the runtime is
now in every ESP32 product image, which leave State Flags and State Maps out
for the room, in the Linux card images and in the Android build -- is in
"Card games: what is built on the spike since".

**Second question: can such an app do what the built-in games do** -- keep
its state, keep the privacy rules, and play another console over the
radios? Through the host API, yes: two PC consoles, and then two boards
-- the 4-inch with Wi-Fi up and a 2.8-inch -- played the same `.wasm` game
against each other over Bluetooth, whole games, moves checked on both
sides. On the 4-inch it fitted only once the console stopped its Wi-Fi
station while the app ran and freed the file after compiling it.
[What the built-in games do](#what-the-built-in-games-do-and-whether-an-app-can).

**Third question: what would let such games run well on these boards?**
Not mainly the runtime: every screen in the console is held in RAM all the
time, 39 KB of it, and holding only the open one would free about 33 KB.
[Where the memory goes](#where-the-memory-goes-and-what-would-free-it).

**One call was added after the spike: `braino_button`**, a filled
rectangle with an outline. It is how a game says "this can be pressed": the
d-pad's selector stops on it, so a game is played with keys, a remote or a
phone as well as a finger. `braino_keys()` still answers 0.

**What happened since.** The spike's recommendation was acted on: the two
screen arenas freed the memory, State Flags and State Maps were left out of
the ESP32 images to free the flash, and the runtime ships: it is in every
ESP32 product image, the Linux card images and the Android build
(`[card_games]` in `platformio.ini`, `BRAINO_CARD_GAMES` in Buildroot and
CMake). `wasm/braino.h` is no longer a spike's header but API 1, the calls
every one of those offers a game; a call is added under a new API number
and none is changed. Every release ships Tap Square (`wasm/tapsquare/`),
built from its source in CI and packed ready for a card
(`tools/pack_card_games.py`); the other folders under `wasm/` are the test
apps below. The measurements below are the spike's own, taken before those
changes, and are kept as the record of why they were made.

The spike was branch `feat/wasm-runtime-spike`, from `dev` at `af3e26f`.
Every line is behind `GUME_CARD_GAMES`.

## What was built

| Piece | Where |
|---|---|
| The runtime: wasm3 0.5.0, an interpreter | `wasm3/Wasm3@0.5.0` in `platformio.ini`; FetchContent at `v0.5.0` in `host/cmake/BrainoSources.cmake` |
| Loading, linking, running one app, the log | `src/wasm/WasmApp.{h,cpp}`, sharing `src/wasm/WasmRun.h` |
| The host API: drawing, input, time | `src/wasm/WasmDraw.cpp` |
| The host API: storage, scores, sound, the light, nearby play | `src/wasm/WasmPlay.cpp` |
| Where apps are: `SD:/apps`, else the data partition's `/apps` | `src/wasm/WasmFiles.h`, `WasmFilesEsp32.cpp`; the PC build's `host/src/HostWasmFiles.cpp` (`$BRAINO_APPS` or `<data dir>/apps`) |
| The interpreter's own native stack (see "Bottlenecks") | `src/wasm/WasmStack.h`, `WasmStackEsp32.cpp`, `host/src/HostWasmStack.cpp` |
| Serial console: `wasm` (list, run, stop, read the log) and `wasm-put` (write an app over the cable; a bench's alone since, as are the log and a bare `<name>.wasm` -- `src/wasm/CardBench.h`) | `src/engine/AppRuntimeWasm.cpp`, two rows in the command table |
| The guest SDK, a header | `wasm/braino.h` |
| The stress app | `wasm/stress/stress.c`, `build.sh` (clang `--target=wasm32 -Os`, no libc) |
| A game across two consoles, as an app | `wasm/duel/duel.c`, `build.sh` |
| Bench driver: sends the app, runs it, reads the log back | `tools/wasm_bench.py` |
| Two environments, never products | `env:wasmspike` (E32R28T-1) and `env:wasmspike_e32r40t` (E32R40T), both on `partitions_wasm_spike.csv`. The E32R40T's profile declared no SD slot until 5.17, so its environment named the slot's pins (`-D WASM_SPIKE_SD_*`: CS 5, MOSI 23, MISO 19, SCK 18, as the maker's pin table gives them) and the spike mounts the card itself |

### Why wasm3

- **One file everywhere.** An interpreter runs the same `.wasm` on Xtensa,
  RISC-V, ARM and x86. That is the property the SD-card idea needs: a game
  dropped on a card has to run on whichever console it is put in.
- **It is small and embeddable.** Plain C, no OS assumptions, an Arduino
  library in the PlatformIO registry, MIT licence (compatible with GPLv3).
- **It can cap memory below wasm's 64 KB page.** `runtime->memoryLimit`
  allocates only part of the page and traps past it. On a heap of 47 KB that
  is not optional.
- **The alternative was WAMR.** Its AOT mode should be much faster, but an
  AOT file is compiled for one target, so a card would need one file per chip
  and the desktop builder would have to know every target. Its interpreters
  keep the one-file property; neither WAMR mode was measured here. The cost
  of choosing wasm3 is that upstream has said it is entering a minimal
  maintenance phase.

### The host API

Forty-one imports from module `braino`, all `i32`. The app exports `init()`
and `frame(now_ms)` and is called once per console frame (20 ms pacing).
These fourteen draw, read input and keep time; the other twenty-seven are in
[What the built-in games do](#what-the-built-in-games-do-and-whether-an-app-can).

| Import | What |
|---|---|
| `screen_w()`, `screen_h()` | The app's area in panel pixels (below the top bar) |
| `millis()` | Time |
| `fill_rect(x,y,w,h,c)` | One rectangle |
| `fill_rects(ptr,n)` | Many rectangles in one call (12-byte records) |
| `line(x0,y0,x1,y1,c)`, `fill_circle(x,y,r,c)` | Shapes |
| `blit(x,y,w,h,ptr)` | RGB565 pixels from linear memory |
| `sprite(x,y,w,h,ptr,key)` | The same with a transparent colour |
| `text(x,y,ptr,len,font,fg,bg)` | The panel's own fonts |
| `touch(ptr)`, `keys()` | Input |
| `log(ptr,len)`, `mark(ptr,len)` | A log line; the name of the workload now running |

Every pointer is bounds-checked against linear memory (`m3ApiCheckMem`) and
every rectangle is clipped to the app's area, so an app cannot draw over the
top bar or read outside its memory. Drawing goes to the panel at its own
pixels, not to the games' scaled 320x240 canvas, so a blit and a fill agree
about size on every panel.

### Finding an app on the console

- **A tile for every app**, among the games A to Z where its name puts it,
  with its own letter on the rail and its own splash (`src/wasm/WasmShelf.cpp`).
  An app from the card carries a small card mark in the tile's corner, so it
  is never mistaken for a game built in; one sent into flash says "Sent to
  this console." The name is the file's, tidied (`ant_storm.wasm` is "Ant
  storm"), and every app wears the dice: an app cannot say its own name or
  icon yet. Every player sees them, Guest included (in the spike only).
- **Discovery.** While the launcher is up and nothing is loaded, a task looks
  at the slot every 10 seconds (`WasmFiles::watch()`), off the loop, because
  an empty slot takes about 0.7 s to answer. A card's apps are listed only
  when what it found changes: a card in or out, another card, or other files
  on the same one, told by a print of the card (`src/wasm/CardLook.h`: each
  folder's name, its `game.wasm`'s size and time, its `game.txt`). A card put in brings "Reading the card..." and,
  a moment later, "2 games from the card."; the launcher repaints with the
  tiles in place, and a card taken out takes its tiles with it. Measured on
  the 4-inch board: the card mounted in 61 ms and its two apps were on the
  launcher in the same look. On Linux the apps folder stands in for the
  card, and a file copied into it arrives the same way. The list costs
  about 1.5 KB of heap, taken once: static RAM had no room left for it, and
  the native-stack rule moved from 44 KB free to 40 KB with it, after the
  4-inch board, 1.5 KB poorer, gave the stress app 8 KB and it overflowed.
  The task that looks is started when the launcher comes up; when it goes
  the task stops and the loop deletes it: its 6 KB stack is heap, and kept alive it cost the stress
  app its compile ("memory allocation failed when acquiring a new M3 code
  page"). With it gone the 4-inch board loads the stress app with 10 KB of
  native stack and 14 KB left over.
- **The update check was off in these images, and is back.** The secure
  connection could not be made beside a loaded app (7 KB free while the
  handshake ran), and each try held the screen for about two minutes, the
  library's handshake timeout. It now waits while a game from a card is
  open, stops the card watcher first, is not sent without 60 KB free and a
  20 KB block, and gives the handshake eight seconds (`src/hal/UpdateGate.h`).
- **A card badge in the launcher header**, filled when a card answered the
  last time the console looked and struck through when none did. It
  stands with what the console says, left of Wi-Fi; on a small panel in
  landscape, where that row is full, left of the padlock. It shows the last look, not the
  slot: these boards wire no card-detect pin, and looking costs about 0.7 s
  with the slot empty, so the console looks when it lists the apps and not
  every frame. On Linux and Android it is whether a card is mounted, asked
  each time; the card a console started from is not one.
- **The serial console's `wasm` command** still runs an app by name, which
  is how the boards were tested without a hand on them -- after `unlock`
  with the admin PIN, and only an app the player using the console could
  open from the launcher (anything, for the administrator). Only the bare
  `wasm` list is open.

### The stress app

`wasm/stress/stress.c`, 3.7 KB as `.wasm`. Seven workloads of six seconds
each, round and round; a tap moves to the next.

| Workload | Per frame | Tests |
|---|---|---|
| `rects-call` | 300 `fill_rect` calls | the cost of crossing into the host |
| `rects-batch` | the same 300 in one `fill_rects` | the same drawing, one crossing |
| `sprites` | 48 keyed 16x16 sprites, erased and redrawn | blits with transparency |
| `plasma` | a 128x96 plasma computed in wasm, blitted in strips | the interpreter's own speed |
| `lines` | 96 lines erased and redrawn | per-pixel panel writes |
| `text` | 16 lines of changing text | fonts |
| `fullscreen` | every pixel of the area computed in wasm and blitted | interpreter plus bandwidth |

## Results

### On the board: E32R40T

ESP32-D0WD-V3 at 240 MHz, no PSRAM in use (every figure below is internal
RAM), 4 MB flash, ST7796 480x320 over SPI
(the app's area is 480x290). Set up as an owner's console: Wi-Fi configured,
the Bluetooth beacon and Nearby on. Two runs of the same file: one from a 64 GB
card in the board's slot (FAT32; the file put there on a PC)
([wasm-spike/e32r40t-sd-stress.log](wasm-spike/e32r40t-sd-stress.log)), and
one from the board's data partition, sent over the cable with `wasm-put`
([wasm-spike/e32r40t-stress.log](wasm-spike/e32r40t-stress.log)). Each log
has the serial port's lines and the board's own `stress.log`. Frame rates
agreed to within 1.7 fps. The table is the run from flash -- 100 seconds,
2,681 frames, every workload at least twice, the table from the second
round -- and "From the SD card" below gives the differences.

| Workload | fps avg | fps min | frame ms avg | frame ms max | native share | host calls / frame |
|---|---:|---:|---:|---:|---:|---:|
| rects-call | 32.2 | 30.3 | 29.1 | 86.6 | 76% | 300 |
| rects-batch | 40.8 | 37.1 | 22.5 | 79.8 | 80% | 1 |
| sprites | 48.0 | 44.1 | 16.7 | 74.6 | 90% | 96 |
| plasma | **8.9** | 8.7 | 110.9 | 166.4 | 6% | 7 |
| lines | 16.3 | 15.7 | 59.4 | 87.6 | 94% | 191 |
| text | 30.9 | 27.6 | 30.2 | 86.4 | 92% | 16 |
| fullscreen | **3.3** | 3.3 | 305.1 | 359.1 | 21% | 97 |

*fps min* is the slowest frame-to-frame interval; *frame ms* is the app's
`frame()` call alone; *native share* is the part of it spent in host
functions. The console paces to 20 ms, so 50 fps is the ceiling. *frame ms
max* is very likely each workload's first frame, which clears the whole area:
139,200 pixels over SPI, about the 75-87 ms every workload shows.

**Load** (3,724-byte file): read 20-40 ms (LittleFS), parse 2.1 ms, load
0.6 ms, link 0.8 ms, compile 7.2 ms, the app's `init()` 7.4 ms. **38-59 ms
in all.**

**From the SD card**, after the console had been up for 90 seconds: load
113.7 ms in all, of which reading the file was 95.2 ms (mounting the card
twice included -- it is mounted to look for the app and again to read it)
against 20-40 ms from flash; every later stage within 0.1 ms of the run from
flash. Heap before load 46,212 bytes free, largest block 38,900 -- the same
as from flash, because the card is unmounted before the interpreter starts.
2,628 frames in 99.8 s; per workload within 1.7 fps of the table above
(`rects-call` 28.8-30.5, `lines` 15.4, the rest equal to the first decimal).

That needed one change, and it is a finding of its own: **a mounted card
holds about 26 KB of heap.** The first run from the card had 20.6 KB free
before load and failed to read the file. This framework's FAT uses 4 KB
sectors with a sector cache in every open-file slot, and `SD.begin()` keeps
five slots, so a mount reserves five 4 KB caches and a 4 KB window. The spike
now mounts the card only while it lists, reads or writes an app, and keeps
the log on the data partition (`src/wasm/WasmFilesEsp32.cpp`). The product's
own `Board::begin()` mounts the 2.8-inch board's card the same way at boot
and keeps it; by the same arithmetic that is about 26 KB of every such
console's heap, not measured on that board here.

**Heap**, with the console up and its radios on (the watchdog's `LOW HEAP`
warning fired every second while the app ran; the log keeps them):

| Stage | Takes | Free after | Largest block |
|---|---:|---:|---:|
| before load | | 46,492 | 19,444 |
| the interpreter's native stack (a task) | 10,240 | | |
| the file, the environment, the runtime (1 KB value stack) | 6,092 | 30,160 | 19,444 |
| parse | 2,184 | 27,976 | 19,444 |
| linear memory: 8 KB (the app declares 7.4 KB) | 9,260 | 18,716 | 11,252 |
| compiled code (for 3.7 KB of wasm) | 10,004 | 8,712 | 1,908 |
| **while running** | **37,780** | **8,712** | **1,908** |

That was the app's second load in a row, as the log records it. After boot
the largest block is 38,900; unloading gives back all but about 240 bytes
but leaves the heap in pieces (19,444 largest), and the second load still
fitted because the native stack, its largest single need, is 10 KB. Deepest
use of that stack: **8,684 bytes**.

### On Linux: the PC build

The same `stress.wasm`, the same host API, the same `WasmApp.cpp`: the PC
build compiles `src/` unchanged ([host/CLAUDE.md](../host/CLAUDE.md)). WSL2
on a laptop, at the board's panel size and at the 2.8-inch board's:
[480x320](wasm-spike/linux-480x320-stress.log),
[320x240](wasm-spike/linux-320x240-stress.log). Heap figures on the PC build
are a fixed picture, so only time means anything there.

| Workload | frame ms avg, PC (480x320) | frame ms avg, E32R40T | ratio |
|---|---:|---:|---:|
| rects-call | 0.53 | 29.1 | 55x |
| rects-batch | 0.51 | 22.5 | 44x |
| sprites | 0.30 | 16.7 | 56x |
| plasma | 0.46 | 110.9 | **240x** |
| lines | 0.33 | 59.4 | 180x |
| text | 0.46 | 30.2 | 66x |
| fullscreen | 10.9 | 305.1 | 28x |

Every workload holds the 20 ms pacing on the PC (41-46 fps measured; WSLg's
window, not the frame, is the limit). Load is 0.2-0.5 ms. Each scene was
photographed (`BRAINO_SHOTS`) and checked by eye at both sizes.

**Android was not measured.** The Android build is the same host code
(`host/android/`) and has carried `WasmApp` since 5.16.0, reading games from
a removable card or stick (`host/android/CLAUDE.md`, "Games from a card"),
but nothing in this spike measured it. Nor was `env:wasmspike` run on a 2.8-inch board:
it builds, and its card is the one `Board::begin()` already mounts.

### Flash

Same tree, the same board (E32R28T-1), `env:app` against `env:wasmspike`:

| Section | env:app | env:wasmspike | Difference |
|---|---:|---:|---:|
| `.flash.text` (code) | 1,693,235 | 1,753,951 | +60,716 |
| `.flash.rodata` | 1,756,400 | 1,769,512 | +13,112 |
| `.iram0.text` | 123,119 | 123,159 | +40 |
| `.dram0.data` | 32,340 | 32,596 | +256 |
| `.dram0.bss` | 90,080 | 91,880 | +1,800 |
| **Flash used** | **3,606,121** | **3,680,245** | **+74,124** |
| Static RAM | 122,420 | 124,476 | +2,056 |

About 72 KB of flash for the runtime and the spike's glue, almost all of it
wasm3's interpreter. `partitions.csv`'s app partition is 3,670,016 bytes, so
`dev` has 63,895 free: the runtime does not fit beside the catalogue, which
is why the spike has a partition table of its own. Built on Windows; the
same commit measures slightly differently elsewhere.

The storage, sound and nearby calls added afterwards cost about 6.4 KB more
(the 4-inch environment went from 3,680,877 to 3,686,829 bytes, against the
same environment's 3,735,552-byte partition).

## Bottlenecks, in the order they bit

1. **The heap, not the CPU, is what decides it on a classic ESP32.** With
   Wi-Fi, the beacon and the console up there are 47 KB free, and running a
   3.7 KB app took 38 KB of it. The first attempt asked for a flat 48 KB of
   linear memory and could not have it; the next ran out compiling; every
   step after that was a trim (linear memory sized from the app's own
   `__heap_base`, `-Os`, a 1 KB value stack, 1 KB code pages, the app's
   buffers shared) until it fitted with 1.9 KB contiguous to spare. A real
   game is bigger in every one of those lines. Compiled code alone is about
   2.7x the size of the wasm.
2. **Xtensa needs the interpreter on a stack of its own, and a deep one.**
   wasm3 dispatches by calling from one opcode's handler into the next and
   relies on the compiler making those calls jumps. The ESP32's windowed ABI
   cannot, so every opcode of a straight run is a C frame: the first run
   overflowed the loop task, and an 8 KB stack overflowed too. It needed
   8.7 KB, and that 10 KB comes out of the same heap. Measured precisely on
   the duel game: 48 bytes of native stack for each instruction a function
   runs before it returns, and a caller keeps its share while its callee
   runs -- so it is the length of the app's functions that decides the
   stack, and `-fno-inline` plus short functions took the game from 9.6 KB
   to 7.4-7.9 KB. A game that went past the end restarted the console until
   5.17; now it is ended ("A game that goes too deep", below). RISC-V chips (ESP32-C3,
   C6) would not have this problem; nothing here measured one.
3. **The interpreter runs from flash.** wasm3 puts its handlers in IRAM on
   an ESP32 and the console's IRAM is full, so `-D M3_IN_IRAM` (wasm3's own
   switch) leaves them in flash, behind the cache. Computing in wasm is the
   expensive thing: about 8.5 us a pixel for the plasma, 240 times the PC.
4. **The flash budget.** The runtime is about 72 KB (above) and `dev` has
   64 KB free, so it does not fit in `partitions.csv` beside the catalogue.
   The spike took 64 KB from the data partition to make room.
5. **A mounted SD card costs 26 KB of heap** (above), which is more than
   half of what is left for an app, so the card has to be let go before the
   app runs. Reading from it is about four times slower than from flash, a
   one-off of under 100 ms for this app.
6. **Static RAM.** The image has about 1.5 KB of DRAM to spare, which is why
   every buffer in the spike is on the heap and owned. Adding the nearby
   calls' argument block overflowed it by 80 bytes, and the log's buffer gave
   back 128.
7. **The panel, for drawing.** Where the drawing is native the cost is SPI:
   rectangles, sprites and text run at 30-48 fps on 480x290. Lines, plotted a
   pixel at a time, are the slowest native work (16 fps).
8. **Crossing into the host costs, and batching pays.** 300 rectangles as
   300 calls take 29 ms, and the same 300 in one call take 22.5 ms. An API
   for real games should prefer calls that do a lot.

Found in passing, and not the spike's: every boot logs
`[heap] 'Profiles' left ~3.6 KB short`, so the player picker keeps about
3.6 KB after it is left. On this board that is more than the app had to
spare.

## What the built-in games do, and whether an app can

The question was whether a game loaded from the card could do whatever the
built-in games do. So the 53 games were read for every call they make on
the console (`AppContext`, `src/engine/Game.h`) and every engine they lean
on, and each was offered to an app in the same shape -- or not, with the
reason. `src/wasm/WasmPlay.cpp` is the code; `wasm/braino.h` is the API as an
app sees it.

| What the games do | Who | An app on the card | How the rule is kept |
|---|---|---|---|
| Draw, read touch and keys, keep time | all | yes | clipped to the app's area; the top bar and Home stay the console's |
| Keep state per player (`loadBlob`/`saveBlob`) | Backgammon, Chess, Go, Ludo, Vepoly, Mirabble, Odd One Out, Sea Battle | yes: `store_load`/`store_save`, 4 slots of 512 B | in the spike, under the active player's slot and a key made from the app's file name, through the same `Board` calls. Since: files in the game's own folder's `saves/`, never the console's NVS (below); Guest keeps nothing; an app cannot name another app's file or another player's |
| A best score (`getScore`, `saveBestScore`) | about 35 | yes: `score_get`, `score_best` | the player's own, in its folder's `saves/` as the slots are. It is **not** advertised to other consoles: Nearby's shared score is looked up in the registry, and an app is not in it |
| Sound (`playSound`, `beepOk`/`beepError`) | nearly all | yes: `sound(cue)` | through `playSound()`, so Mute holds. The find bell and the boot phrase are refused: the bell means "this console is being looked for" |
| The case light (`pulseRgb`) | many | yes: `light(rgb, ms)` | two seconds at most, so it is a pulse, never a light an app holds on |
| Chance | 45 | yes: `random(n)` | the console's generator |
| The battery (`batteryLow`) | the 9 board games | no | the console shows its own notice over any game |
| Go home | 4 | yes: `go_home()` | done by the runtime between frames: going home unloads the runtime the call is in |
| **Play another console** (every `nearby*` call) | Backgammon, Chess, Go, Ludo, Mancala, Vepoly, Mirabble, Mosaic, Sea Battle | yes: the same calls, one for one (`near_*`), by seat | below |
| Keep a game across consoles in the console's slot | the same 9 | yes: `table_load`/`table_save`/`table_clear` | one file an app, in its folder's `saves/`; kept for Guest, as for every game across consoles |
| Levels that follow the player (`courseLevel`, `Course::Ladder`) | 34 courses | **no** | the level is stored under a game's id in the catalogue; an app has none. It could keep its own in a slot, but then the console's `level` command and the administrator's tools do not reach it |
| Practice history (`practice*`) | Counting, Fingers, Math | no | the same reason |
| Players' names and scores (`consolePlayer*`) | Odd One Out | **no, on purpose** | a name is the one thing an app could carry onto the air (below) |
| A peer console's label (`NearbySeat::name`) | every lobby | **no, on purpose** | the same. It sees a seat, 0 to 7, and has the console write what that one is called (`near_label`) |
| Translation (`Lang::tr`) | every system screen; games as they are converted | no | an app's words are its own; a host call taking an English key into the console's tables would be the way |
| The themed helpers (`Ui::` buttons, tiles, palettes in every theme) | 84 files | no | an app draws in raw colours and does not follow the theme. These must stay native and become host calls, or every app carries its own copy |
| Big read-only tables (words, countries, elements, glyphs, flags) | 8 | no | they are hundreds of KB; an app would need a call that reads its own data file a piece at a time |
| Kept on leaving, *Carry on?*, `resume()` after sleep | 60 / 50 files | no | the app is unloaded when it is left; a game across consoles survives through the console slot, as above, but nothing else does |
| The d-pad selector's ring, the gamepad's answer keys | every screen on a board with keys | partly | an app reads the keys itself; the selector finds controls as the console's helpers draw them, so an app's own buttons are not stops |
| `Content` (Memory's card faces) | Memory | no | not needed by anything else |

### Two consoles, over the radios

`wasm/duel/duel.c` is a game across consoles written as an app: 21 stones, a
turn takes 1, 2 or 3, whoever takes the last loses. It is the smallest game
with everything the protocol carries -- a lobby, an invitation, the
service's coin toss for who starts, numbered plies, acks, a move checked
against this console's own position, an ending, the console's slot and a
best score -- and it follows Mancala's protocol, the reference every nearby
game uses (`src/games/MancalaNet.cpp`). It plays itself, so two consoles can
be tested with nobody holding them: a console invites one that has the
game open, and a console
takes stones after a moment unless a finger picks first.

**On the PC build, two consoles over `BRAINO_BLE_LOOPBACK`:** one invited,
the other accepted, both agreed who started, they played a whole game move
for move -- every move received was checked against the receiver's own pile
before it was played -- the loser said so, and the next game began
(`docs/wasm-spike/linux-duel-a.log`, `-b.log`). That needed two changes in
the console, both behind `GUME_CARD_GAMES`:

- **An app needs a game number on the air.** An invitation names its game by
  its index in the registry, and a lobby accepts only one naming the game
  open on it (`NearbySeat::forThisGame`). An app is in no registry, so it
  advertised no game and no invitation could ever be for it. The spike gives
  each app a number from its file name, 0xC0 to 0xFE
  (`NearbyPlay::setSpikeGameIndex()`); the registry's are far below, and a
  console that does not know the number shows it as a game it does not know.
  **For a product this is a change to what goes on the air** -- a new
  meaning for an existing byte -- and needs the maintainer's agreement like
  any other. Two apps can also share a number (one chance in 63), and would
  then accept each other's invitations; a product would need a real registry
  of app ids.
- **The runtime announced only games from the catalogue**
  (`enterApp()` in `AppRuntimeKeep.cpp`), so the app is announced too.

**On two boards, over the air: two whole games, each console winning one.**
The 4-inch E32R40T (Wi-Fi connected, beacon and Nearby on) and a 2.8-inch
E32R28T-1 (beacon and Nearby on, no Wi-Fi saved) each had the game in their
own flash, and the console started it on both. The smaller tag invited, the
other accepted, the service's coin toss chose who started, and they played
21 stones down to the last, every move checked against the receiver's own
pile before it was played -- then the next game, with the other console
starting (`docs/wasm-spike/e32r40t-two-boards.log`,
`e32r28t1-two-boards.log`). Getting there took three things, each found on
the boards:

- **Ask only a console that has this game open.** Another Braino in the
  room had a smaller tag than either test board, and the first lobby asked
  the smallest free tag -- so both test boards sat waiting on a console that
  was not playing. Every beacon already says which game is open on it, so
  the service now tells a lobby, for each console it hears, whether that one
  has the same game open (`NearbySeat::sameApp`), and the app asks only
  those. A built-in game's lobby lists consoles for the player to choose
  from; an app that picks for itself needs this.
- **The interpreter's stack is spent per instruction, not per call.**
  (Bottlenecks, item 2.) The first build of the game, at `-Os`, inlined
  everything into a few long functions and overflowed a 10 KB stack on the
  first frame. Built with `-fno-inline` and with no function longer than a
  screen, it peaks at 7.4-7.9 KB.
- **The 4-inch board is short of heap with Wi-Fi up**, and every stack size
  failed one way or the other: 8 KB left the radio 7 KB of heap and it
  aborted on its next allocation; 6 KB overflowed the stack as the game sent
  its first invitation. Two changes gave it 9 KB back, both measured:

  | Change | Heap freed |
  |---|---|
  | Stop the Wi-Fi station while an app runs (no app can reach the network) | 3.7 KB |
  | Free the `.wasm` once it is compiled | 5.4 KB (the file's size) |

  After loading with an 8 KB stack the board then had 16 KB free and played
  two whole games in 200 seconds at 49 fps with no fault
  (`two-boards-8k-stack.log`). 8 KB of stack left only 264 bytes unused, so
  the stack is now 10 KB wherever 44 KB is free when the app starts, which
  this board now is: 14 KB of heap free after loading, steady for 240
  seconds of play, and 7.9 KB of the stack the deepest it went.
  The watchdog's LOW HEAP warning fires every few seconds the whole time; it
  is a warning, not a fault, but a product would raise its threshold while
  an app is running.
- **Frame rates while playing:** 49 fps on the 4-inch and
  48 on the 2.8-inch while playing; the frame the game spends waiting for
  the other console costs nothing.

**Every call that writes flash or talks to the radio runs on the console's
stack, not the interpreter's.** With 10 KB offered the interpreter has
about 1.5 KB to spare, and an NVS write or a NimBLE call wants more. So
`WasmStack::onConsole()` hands the call back to the loop task, which is
waiting anyway, and returns: two task switches a call, a few tens of
microseconds. Measured on the board: the app's `init()` loaded its two
blobs this way in 2.2 ms.

### What keeps an app from leaking

A built-in game is trusted because it was reviewed. An app on a card is
code nobody here has read, so the API gives it nothing worth leaking rather
than asking it to behave:

- **No name reaches an app.** Not a player's, not a peer's label. An app
  that could read a name could spell it out on the air, because it has a
  channel there: a move is five numbers it chooses.
- **That channel is real, and only bounded.** A move carries 12 bits the app
  chooses (`from`, `to`), plus the ply and the ack, every time the other
  console acknowledges -- tens of bits a second. Every console in range hears
  every move. What an app can read is a player's touches and keys, its own
  stored data and its own score, so a hostile app could
  send what a player draws or types on it, slowly, to anybody listening. The
  API cannot tell a move from a message, because it does not know the game.
  **So an app from a card must be trusted the way a built-in game is** --
  reviewed and signed, or only from a source the administrator chooses --
  before it may use the nearby calls. That is a decision for the
  maintainer, not something a host API can settle.
- **Everything on the air still goes through `NearbyPlay`**: move-shaped,
  range-checked by the host (a number out of range stops the app rather than
  being masked into a different move), refused when the beacon or Nearby is
  off, broadcast and never private. Nothing in the advertisement changes
  except the game byte above.
- **Storage is the player's and the app's, and it is on the card.** In the
  spike it went through the same `Board` calls as every game, under a key
  made from a 16-bit hash of the file name. Since, a game in a folder keeps
  everything in that folder's `saves/` (`WasmFiles::saveWrite()`), named by
  the console (`CardGame::saveName()`), and **no card game writes to the
  console's NVS at all** -- the spike's fallback for a game without a
  folder is gone. A bare file, which only a bench runs, keeps nothing.
  On an Android tablet that `saves/` is in Braino's own folder on the same
  card, `Android/data/<package>/apps/<id>/saves/`, because Android lets an
  app write a removable volume nowhere else; other consoles do not read it,
  and Android deletes it with Braino. Where is the platform's answer
  (`HostCardFolders::savesRoot()`), and a card with nowhere to write keeps
  no saves rather than putting them on the console.
  Guest's writes are dropped and the console slot alone is kept for Guest.
- **Nothing it draws leaves its area** (`src/wasm/WasmClip.h`). Every
  number a drawing call is given must fit in 16 bits, or the call draws
  nothing, and that is checked before anything is added to it. A button
  once tested `x + w` in 32 bits, which a width near 2^31 passed, and
  handed the driver a rectangle running over the top bar; a blit and a
  sprite go through a raw address window that no viewport clips, so for
  them `WasmClip::image()` is the only clip there is.
- **It cannot make the console write.** The spike's measurement log stayed
  on: every load and close appended about 1 KB to `<name>.log` on the data
  partition (448 KB, shared with the practice history), unbounded, and an
  app calling `braino_log()` every frame caused a flash write every few
  frames. A product image now writes no log file; an app's lines reach the
  serial port four a second at most, and the rest are counted. A bench
  keeps a log, started afresh at each load, never past 8 KB, and written
  between frames at most once every five seconds (`src/wasm/WasmLog.h`).
- **Only a game with a listing runs on a product.** A bare `<name>.wasm`
  was listed, judged Ok with nothing checked, run with the default memory
  and no SHA-256, and kept its data in NVS. Now a product neither lists nor
  runs one and answers `wasm-put` with `err bench`; the two `wasmspike*`
  environments and a PC build with `-DBRAINO_CARD_BENCH=ON` keep all three
  (`src/wasm/CardBench.h`).
- **No fifth outbound flow.** An app has no network call, and the four flows
  are unchanged.

## Recommendation

- **No-go for SD-card WebAssembly games on the boards built on the original
  ESP32** (E32R28T-1, ESP32-2432S028, E32R32P, E32R40T). It runs, from the
  card, and frame rates are acceptable where the drawing is native. But the
  runtime cannot be shipped in the product image without dropping games, the
  heap left after a toy app is less than any of the existing games would
  need, and the card itself takes 26 KB of that heap while it is mounted. A loaded game would
  also have to give up Wi-Fi or the beacon to have room, which the console
  cannot ask a player to choose.
- **Go, conditionally, on Linux and Android**, and worth measuring on a
  board with PSRAM (the Freenove FNK0104B and the Attaky Core have 8 MB): the same file ran on
  Linux unchanged, loads in under a millisecond, and holds the frame budget
  in every workload. On a PSRAM board linear memory and compiled code could
  live in PSRAM; the native stack must still be internal RAM.
- **Go for selectable games at build time, without WebAssembly.** The
  desktop image builder -- choose which games go in, see each one's flash --
  needs no runtime at all: it needs the catalogue to be a set of modules the
  build can include or leave out (below). That is where the flash goes, it
  works on every board, and it costs no RAM. A user's own game can be
  compiled into a custom image the same way.

- **Multiplayer is not what stops it.** An app can play another console
  through the same move-shaped service the built-in games use, keeping their
  rules, and two boards did, with Wi-Fi up on one of them. What limits it on
  these boards is memory: the 5.4 KB game fitted on the 4-inch only once the
  Wi-Fi station was stopped for it and its file freed, with 16 KB to spare;
  a game the size of the built-in board games would not. The screen arena
  (under "Where the memory goes") is what would change that. And before any
  app may use the radio, the project has to decide who may publish one,
  because a move is a channel.

- **A game must not load on a console that cannot give it what it needs.**
  Today the spike does the opposite: an import the console does not offer is
  skipped at link time (`m3Err_functionLookupFailed` is tolerated in
  `WasmApp.cpp`), so the app loads and traps the first time it makes that
  call -- in the middle of a game. A product should check before anything is
  compiled, and refuse with a reason the player can read:
  - **every import resolves**, or the app is not loaded;
  - **a manifest the app carries** -- a custom section in the `.wasm`, read
    before parsing the code -- states what it needs: the API version, the
    calls it uses (nearby, storage, sound, keys), the least panel size, the
    heap it needs to compile and run (measurable at build time, as the load
    log does now), and whether it needs the radio;
  - **the console states what it provides** the same way -- its API
    version, its calls, its panel, whether Nearby is on, and the heap free
    at that moment -- and the two are compared at load. A mismatch is a
    refusal, not a degradation, the same rule `BoardConfig.h` keeps for a
    board that cannot run Braino.

  The desktop image builder needs the same comparison the other way round:
  it should not offer a game for a board that cannot run it. Not built in
  the spike.

If WebAssembly is pursued, the next measurements are a PSRAM board, a
RISC-V board, and WAMR's AOT on the same app, and the API should grow by
what the existing games use (the table above), never by what an app could
do with raw memory.

## Where the memory goes, and what would free it

The question the board kept asking was memory, so it was measured rather
than guessed (`nm` and `gdb` on the 4-inch image, `sizeof` on every member):

| Where | RAM | Freed by |
|---|---|---|
| Every screen, all the time (`GameInstances`: 53 games, 7 system screens) | **39.3 KB** of static RAM | holding only the screen that is open |
| The rest of the runtime (`BrainoApp` around them) | 8.4 KB | -- |
| The app's native stack | 8 KB of heap | shorter functions in the app (below) |
| wasm3: the runtime, the parse, linear memory | about 14 KB of heap | -- |
| Compiled code (12 pages for the duel game) | about 12.8 KB of heap | smaller apps |
| The `.wasm` file itself, while it compiles | its size (5.4 KB) | freed once compiled (done) |
| The Wi-Fi station's buffers, while an app runs | measured below | stopping the station while an app runs (done) |
| A mounted SD card | 26 KB of heap | mounting only while reading (done) |
| What the player picker keeps after it is left | 3.6-3.9 KB of heap | a bug to find |

The largest one is not the runtime's. **Every game is a `static` instance
for the life of the device**, so 39 KB of RAM holds 59 screens of which one
is on the panel. The biggest are Nearby (5.2 KB), System Info (5.2 KB), Go
(5.1 KB) and Scores (3.4 KB); most games are under half a kilobyte.

**Taking games out of the image and making them apps frees flash, and RAM
only by their instance size.** A game moved to WebAssembly no longer has a
`static` instance, so the RAM it gives back is its `sizeof` -- a few hundred
bytes for most of them, 5 KB for Go. Moving the four big ones would free
about 19 KB; moving them all, 39 KB less whatever stays built in. The same
39 KB is available without moving anything: **one arena the size of the
largest screen, in which the open screen is constructed when it is entered
and destroyed when it is left**, frees about 33 KB on every board and every
image. That is the change that would let a WebAssembly game run with Wi-Fi
and the beacon up on the original ESP32, and it is a refactor of the
runtime rather than of the games:

- a screen kept for *Carry on?* (`keepsGame()`) has to put its state
  somewhere when the arena is reused -- a fixed blob per game, like the
  console slot nearby games already save to, written on leave and read on
  `resume()`;
- placement construction into a static arena is not heap allocation, so
  the memory rule holds, but it needs the comment the rule asks for;
- a screen's constructor and destructor start to run on every visit, which
  today they never do.

**The app's own stack is the next lever, and it is in the app's hands.**
wasm3 on an ESP32 spends 48 bytes of native stack on every instruction a
function runs before it returns, and a caller keeps its share while its
callee runs. The duel game reached 9.6 KB as one long `frame()`; split into
functions of a few lines each it reached 5.5 KB on the same moves. So an SDK
for these apps would ship `-fno-inline` and a rule about short functions --
or a native stack measured per app, which the load log already reports
(`stack_deepest`). It is measured from the `.wasm` since 5.17:
`tools/wasm_depth.py`.

## Towards a framework: apps from removable storage

The maintainer's direction for this is a framework -- the console as a
platform that loads applications from a card or another removable drive --
rather than these particular games. What the spike says about that:

- **Loading from removable storage works.** The console lists apps from the
  card and from its own flash together (the card's tiles carry its mark), reads
  one, and lets the card go before the app runs. Nothing in the format
  depends on where the file came from: the same `.wasm` ran from the card,
  from flash and on Linux.
- **The host API is the framework's contract**, and it is already the
  console's own services rather than raw access: drawing, input, time,
  sound, the player's storage, the console's slot, scores and the nearby
  service. A framework grows that list from what built-in games use and
  versions it, and every app states the version and the calls it needs
  (the pre-load check under Recommendation).
- **On the original ESP32 a framework needs the memory first**: the screen
  arena above, so that the console's own screens stop holding 39 KB, and
  then built-in games can become apps one at a time without each costing
  RAM twice. On a PSRAM board or Linux it does not.
- **Built-in games as apps** would also make the desktop image builder and
  the card the same mechanism: an image would carry a few apps in its data
  partition, a card would carry more, and a game would be the same file in
  both places.

## Card games: what is built on the spike since

Still behind `GUME_CARD_GAMES`, which every ESP32 product image, the Linux
card images and the Android build now set. What the owner decided on
2026-12-21, and where each part is:

| Decided | Built | Where |
|---|---|---|
| One layout on every console: `apps/<id>/` with `game.txt`, `game.wasm`, `saves/` | yes | `src/wasm/CardGame.h`, `test/host/card_game_test.cpp` |
| A game says what it needs and what it is better with; a console that lacks a need shows it dimmed and says why | yes | `AppDefinition::needs()` / `refusal()`, the Compatibility screen |
| A game comes with its data and leaves with it; nothing of it is kept on the console | yes | `WasmFiles::saveRead()` / `saveWrite()`, `WasmPlay.cpp` |
| On an Android tablet, saves go to `Android/data/<package>/apps/<id>/saves/` on the same card, the one place Android lets an app write it; other consoles do not read them and uninstalling Braino deletes them | yes, not yet tried on a tablet | `HostCardFolders::savesRoot()`, `BrainoCards.java`, `test/host/card_saves_test.cpp` |
| A player's file is named by the console's generated id and a number the console drew for that player, never a name | yes | `CardGame::saveName()`, `Board::playerCardId()` |
| Scores shows a card game's best while its card is in | yes, on the Mine tab | `src/wasm/CardScores.*` |
| The Pi reads its card once, at start-up; the Anbernic watches every slot; a console may take none | on the Linux build: `cards = start`, `watch` or `none` in the console's profile, and `BRAINO_APPS` may name several folders | `host/src/HostWasmFiles.cpp`, `host/consoles/` |
| File checks before a game runs | SHA-256 against the listing and against the hash kept when it was given; format and API version | `WasmApp::load()`, `WasmShelf::fileGiven()` |
| Memory cap | the listing's `memory`, never above the console's | `WasmApp::load()` |
| A watchdog | loading a game and every call into it may take 3 s; past that the game is ended, the console goes home and says so | `WasmGuard.h`, `runGuarded()` in `WasmApp.cpp`, `tools/wasm3_patch.py` |
| A limit on depth | a game that would run out of the interpreter's stack is ended before it does, the console goes home and says so; the packer and the game maker refuse such a game first | `WasmDepth.h`, `WasmStack*.cpp`, `tools/wasm3_patch.py`, `tools/wasm_depth.py` |
| Drawing stays in the game's area | every coordinate and size must fit in 16 bits before it is added to anything; a blit is placed by the same arithmetic | `WasmClip.h`, `WasmDraw.cpp` |
| No log file on a product; a bench's bounded | an app is heard four lines a second; a bench's file is under 8 KB a run and written at most every 5 s while playing | `WasmLog.h`, `WasmApp.cpp` |
| Only a game in a folder with a good listing is listed or run; nothing written to the console's NVS | a bare `<name>.wasm` and `wasm-put` on a bench only | `CardBench.h`, `WasmFilesEsp32.cpp`, `HostWasmFiles.cpp`, `WasmPlay.cpp` |
| Only the administrator sees a card's games until they are given to a player | yes | `AppDefinition::visible()`, `game <slot> <id> on` |
| Only the administrator's session reads a game nobody was given: for anybody else its folder is passed over by name, unopened | yes | `CardGrant::mayRead()`, `WasmFiles::readOnly()`, `tickWasmShelf()` |
| A game given is that file: a changed `game.wasm` is new again, taken back from every player and *Waiting* for the administrator | yes | `CardGrant::Approvals`, `CardGrant::settleShelf()`, `WasmFiles::codeHash()`, `BrainoApp::settleCardGames()` |
| A card taken out mid-game: home, with a notice | yes, asked every 10 s; on an ESP32 board not while the game leaves no free block of 24 KB, which asking takes (below) | `BrainoApp::tickWasmShelf()`, `WasmFiles::stillThere()` |
| ESP32 looks for a card every 10 s | yes, on a board whose profile has a slot; one without takes no cards | `WasmFilesEsp32.cpp`, `CardLook.h` |
| Expansions: a list of what the card brought, launching nothing | yes | `src/wasm/ExpansionsApp.*` |
| Signing | the listing's last line signs all of it; checked with the public keys built in, which are none yet, so every game is *Not signed by Braino* and asks before it is given | `CardKeys.h`, `CardSign.h`, `SignCheck.cpp`, `CardGrant::giving()` |
| Bluetooth through the nearby service, no internet | as the spike had it | `WasmPlay.cpp` |

**In the card images.** The RG40XX V's and the Raspberry Pi's images build
Braino with `-DBRAINO_CARD_GAMES=ON` (`host/buildroot/package/braino/`,
wasm3 as the package `braino-wasm3`), and `braino-run` names the folder:
`apps/` at the top of the card's `BRAINODATA` partition, one folder a game.
The flag was `GUME_WASM_SPIKE` until then; the two bench environments keep
their names. The Android build always sets it and reads `apps/` on each removable volume
Android has mounted; the Meta Portal+'s profile says `cards = none`, so it
takes no game from outside. Every ESP32 product image carries the runtime
(`[card_games]` in `platformio.ini`).
The RG40XX V names a second folder: `apps/` at the top of a FAT32 or exFAT
card in its second slot, which the image mounts at `/media/slot2` as the card
goes in and unmounts as it comes out
(`host/rg40xxv/board/overlay/usr/bin/braino-slots`).
The Raspberry Pi's names more: at start-up `S03cards` mounts, read and write
at `/media/usb1` and on, each FAT32 or exFAT card in a USB reader or stick
that has `apps/` at its top, the card a board takes in its slot, and
`braino-run` names each ahead of `/data/apps`. A game keeps its files in the
folder its code was read from, even if another folder holds a game of the
same name (`WasmFiles::opening()`), so its saves leave with its card; closed,
it is wherever the launcher finds it now, which is what Scores reads.

**A card pulled while a game fills the memory.** On an ESP32 board, asking
whether the card is still in means mounting it, and a mount that fails for
want of memory reads as a card taken out. So `WasmFiles::stillThere()` asks
only while the largest free block is 24 KB or more; under that the game
plays on without its card, and what it saves is not kept. The 24 KB is from
when the card was mounted for five open files; it is mounted for two now, so
it is probably more than a look needs, and it stays until it is measured. To
settle it, on an E32R28T-1 with a card in: open a small game and one with
`memory = 48`, wait ten seconds in each, and read the log line `[wasm] card
asked after` or `not asked after`, said each time a game is opened, which
gives the largest free block; then, at the launcher, take `ESP.getMaxAllocHeap()` before `Board::sdHold()` and
while the card is held. The difference, with a few KB over, is the figure.

**A game's picture after the console wakes.** The saver, sleep and the lock
screen draw over a game, and coming back clears its area
(`WasmApp::renderStatic()`); so does turning the panel, or changing the theme
or the language. A notice, the clock and the badges repaint the top bar alone. A
board has no memory for a copy of the screen -- 134 KB on the smallest panel
-- so the game draws it again, the same way on every console. A game may
export `redraw()`, which the console calls before the next `frame()`; a
console that does not know it ignores it, so it is still API 1. For a game
made without it the console watches what is drawn in the second after the
area was cleared (`src/wasm/WasmPicture.h`): a game that draws everything
every frame is left alone, and one whose picture is not whole again is loaded
afresh, which loses the round but not what it saved. Black counts as nothing
to miss, because it is what the console clears to: a game that blacked its
area once and then repaints only the field in the middle is left alone too. Starting a game is the
only thing that makes one written with no thought of this draw its screen.
`wasm/sandbox/wake.py` shows each of these on the PC build.

**A game that goes too deep.** On an ESP32 every instruction a function runs
keeps 48 bytes of stack until the function returns (Bottlenecks, item 2), so
a long function, or a call at the end of one, can use up the interpreter's
stack in a game that does very little. That used to run into whatever lay
below and restart the console; Tap Square's first screen came within 228
bytes of it. Four things now:

- wasm3 looks before every instruction whether the stack still has
  `WasmDepth::KEEP_BACK` (1 KB) in it, and as it compiles a block inside a
  block (`tools/wasm3_patch.py`). When it has not, the game ends as one that
  took too long does: the console goes home and says "The game is too big for
  this console." The look costs three machine instructions and 5.3 KB of flash.
  A host function called with little left runs on the console's own stack.
- The stack is as much as the board has to spare
  (`WasmDepth::stackFor()`): 11 KB on the plain boards, of which a game may
  use 10, as in 5.16.0, and 16 or 24 KB where there is more memory. It was 10 KB on all of
  them, with nothing kept back. The plain boards get it above 38 KB free, where
  5.16.0 asked for 40: the firmware's own static RAM has grown by 1.7 KB since,
  so the same board has that much less to offer, and `wasm_depth_test` fails if
  it grows past what the 38 KB allow for.
- `tools/wasm_depth.py` works a game's depth out from its `.wasm`: the
  longest way through its functions, 48 bytes for each instruction and 64 for
  those that keep more, reading and writing memory among them. `tools/pack_card_games.py`
  prints it with the game's size and memory, and both it and the game maker
  refuse a game over 10 KB, or one whose functions call themselves, saying
  which function to split.
- `wasm/stress` has two scenes about shape, one long function and eight
  inside one another, which take it to just under the limit; it only had
  scenes about work before, and work is not what uses this stack.

The PC build cannot show the ESP32's case, because there wasm3's calls are
jumps. `wasm/stuck/on_chip.py` can, without a board: it sends the games that
go too deep to `env:qemu_cards`, the firmware's own ESP32 code in QEMU, and
looks that each is ended and the console carries on. The games of past
releases, in `wasm/stuck/released/`, have to play there.

**A game that needs too much memory** (issue 335). A small board has about 39
to 47 KB free as a game opens (41 to 49 measured on the 4-inch board, less that
growth). That is `ESP.getFreeHeap()`, and 6,788 bytes of it are no use to a
game: the rest of the chip's instruction memory, which only takes whole words.
Every figure above this one has them in; from here on free memory is what an
allocation can be given, so 32 KB at the least. The runtime reads a file of up to 64 KB and gives up to 48 KB of
memory. What a game takes is worked out from its `.wasm`, by one set of numbers
in `src/wasm/WasmBudget.h`:

| Part | Bytes | From |
|---|---|---|
| The interpreter's stack | 11,264 | `WasmDepth.h` |
| wasm3 itself, open | 2,360 | the same for every game measured |
| Each function, the console's calls included | 88, and 600 once | 8 to 67 functions took 1,268 to 6,460 |
| The game's memory | its `__heap_base` in whole KB, and 1,080 | |
| Its code, made ready to run | 3.1 for each byte in the file, in pages of 1,040 | 2.5 to 3.1 measured |
| The file | its size, only while it loads | |
| The card, open | 15 KB, only while the file is read | one block of 14,520 bytes (6,248, and 4,136 for each of two open files, from the core's `libfatfs.a`) and small ones; worked out, **not measured** |
| Left for the radio and the console | 2 KB; 1 KB while it loads | with 7 KB left by `getFreeHeap()`, so next to nothing, the 4-inch board's radio restarted it; 8.7 KB, so 2 KB, was enough |

The costs were measured in QEMU on 29 December 2026 with five games, and the
duel took the same on a 2.8-inch board. **What a small board has free with this
version is not measured on a board**: the budget takes the least of that range.
It leaves about 19 KB for a game's code and data together, and a file of 5 KB
at the most, which is read with the card open.

- **A game that fits is never refused.** The sum rounds up, by an eighth at the
  most, so the console does not refuse by it. It asks for the least a game can
  take three times as it opens one -- with the file's size, before it is read;
  with its functions and code, before wasm3 is given it; and with its memory --
  and stops only at one that cannot fit. Then it looks at what is really left
  after the game's memory is made, after each function is made ready, and once
  the file is given back. A game
  that would leave too little is ended there: the console goes home and says
  "The game is too big for this console.", as it does when an allocation fails.
  What it had taken goes back before anything else, the Wi-Fi's start included.
  The card's 15 KB refuses nothing on the console, not being measured.
- **wasm3 itself crashed when it ran out of memory in the wrong place**: it
  lost a list there was no room to make longer, then walked it by the new
  count. `tools/wasm3_patch.py` has it keep the list and say so.
  `wasm/stuck/no_memory.py` fails every allocation in turn, on a PC, under the
  sanitizers.
- `tools/wasm_budget.py` does the sum for the smallest board, so what it allows
  does fit. Tap Square takes 94% of one, the keeper 47%, the duel 151% and the
  stress app 161%: those two are the bench's. `tools/pack_card_games.py` refuses a game over 100%, because
  what a release ships is for every console; the game maker says how full a
  small board is, and that a game over it will not start there, and still packs
  it, because a console with more memory plays it.
- `wasm/stuck/on_chip.py` fails when a game takes more than was worked out,
  when it takes less than the console would refuse it by, when the console and
  the tool come to different sums, when more than 7 KB of `getFreeHeap()` are no
  use to a game, or when a game too big to start leaves anything behind.

**What is too much to hold** (issue 335). `file_read(file, at, dst, len)`
reads up to 4 KB of `data1.bin` to `data8.bin` in the game's own folder, 1 MB
of them together at the most: a flag, a question, a level. It is API 2, and a
game that does not call it still says 1 and plays on 5.16.

- A file is a number, so nothing a game says is ever a path.
- The packing tool writes the SHA-256 of each into the `game.wasm`, in a section
  nothing runs (`src/wasm/CardFiles.h`). The administrator approves the
  `game.wasm` by its own SHA-256, so the approval covers the files with nothing
  more to keep: change one and the game does not start.
- Each is read through and checked once, as the game opens. A piece read later
  is not checked again: a card changed for another under an open game can give it
  wrong data, which can spoil a picture and nothing else.
- **On a board each piece mounts the card, which takes about 15 KB, not
  measured on a board.** Before it is touched the console asks for that and the
  radio's 2 KB, and for the mount's one block of 14,520 bytes
  (`WasmBudget::cardFits()`); with less the piece is -1 and the card is left
  alone. A game's saves ask the same: they used to mount it whatever was left.
  The smallest boards have 21 KB for a game with a Wi-Fi network set up, so
  there every piece is -1, and a game of more than 4 KB keeps nothing in its
  own slots. Two ways out are to be tried on a board: room for one open file
  instead of two, which is 4 KB less, and reading the card without mounting it.
- **The best score is kept there all the same** (`src/wasm/CardSaves.h`). It is
  read before the game takes its memory, held while the game is open, and
  written as it closes, unless the card then says a better one. A console
  switched off before that loses it. The slots would need 2.5 KB held the same
  way, and read as early: a game that is told its slot is empty and saves as it
  closes would write over what the player had.
- What could not be read is never written over, a score or a slot.
- Every one of a game's files is read and written with `open()`. The core's
  `File` takes another 4 KB for each, and an allocation that throws.

**A game that will not give the turn back.** Loading a game -- reading the
module, the values its memory and tables start with, its start function --
and every call into it run under one limit of three seconds
(`src/wasm/WasmGuard.h`). A game in a loop that calls the console is stopped
at the next call (`guarded()`); one that calls its own functions is stopped
by wasm3's `m3_Yield()` hook, which wasm3 asks before every call; and one
that calls nothing is stopped by the same hook, which `tools/wasm3_patch.py`
has wasm3 ask at every jump back to the top of a loop as well (every build
applies it: the PlatformIO pre-script and `braino_card_games()` in
`host/cmake/BrainoSources.cmake`, which the PC build, the card images and
Android go through). The clock is read once in 256 questions, so
`memory.copy` and `memory.fill`, each one step that can move all of a game's
memory, ask one question and another for every kilobyte: a loop full of big
copies used to turn 256 times before anybody looked. `memory.grow` clears
what it adds, and the same patch keeps a game from giving memory back
(`memory.grow(-1)` wrapped round to no pages) to have it cleared again. A drawing call is cut
to the screen before it is drawn, and one `fill_rects` call paints at most
four times the game's area (`src/wasm/WasmClip.h`), so no call to the
console runs long either.
Waiting for the card is not the game's time: `WasmRun::cardWork()` gives
back to the call what a load or a save took, up to five seconds a call
(`CARD_WAIT_MS`), so a worn card does not end a game that did nothing wrong
and a game that does nothing but save is still stopped, at about eight
seconds. The ESP32's watchdog and the Linux build's exit start again round
each one (`WasmStack::onCard()`).
The game is then ended: the console goes home and says "The game stopped
answering." (`BrainoApp::tickWasmShelf()`). The Linux build's ten-second exit
(`host/src/HostWasmStack.cpp`) stays as a last resort nothing should reach.
`wasm/spinner` is a test app for a loop that calls and, built with
`-DSPINNER_CALLS_NOTHING`, one that does not; `wasm/stuck/make.py` writes a
card of games stuck at load and in play, and `wasm/stuck/check.py` runs them
in the PC build, in CI's `walk-cards` job too. `wasm/sandbox/make.py` writes three that try the other
edges -- drawing with numbers that overflow, logging every frame, and a bare
file beside the folders -- and `wasm/sandbox/check.py` runs them in a
product build and, with `--bench`, a bench build, and opens well-behaved
ones as a player, as Guest and as the administrator to hold who may;
`wasm/sandbox/two_folders.py` plays one game that two folders hold and takes
the first away while it is open;
`test/host/wasm_sandbox_test.cpp` tests the same rules without the
runtime.

Not built yet: a game that held the console being refused the next time.
The runtime is in every ESP32 product image:
the images leave games out, State Flags and State Maps first, to make room for it
(`[esp32_games_out]` in `platformio.ini`). The card images are built with it
on in CI, and the Raspberry Pi images are started in QEMU there.

Two things to know. A player's files follow the player: the number in
their names is kept with the player's other keys, so it moves when a player
before them is removed and is gone when they are, and the next player in
that slot draws a new one. And who a card game has been given to is kept on
the console, in that player's own list -- it is the administrator's decision
about a player, and kept there a card cannot grant itself to anybody.

## Splitting the existing games into selectable modules

What the code already has, and what it would take.

**Already in place.** Each game declares its own `AppMetadata` (id, titles,
icon, launcher index, default visibility) in its own `.cpp`; game state is
scoped per player by `Board`; what a player sees and their level in a game
are keyed by a hash of the game's id, not its position
(`GameVisibility`, `Course`), so removing a game does not move anybody's
settings onto a neighbour. Games use `AppContext`, a narrow surface, rather
than the whole board.

**What would have to change, for build-time selection:**

1. **The registry is a hand-written table with a compile-time count.**
   `APP_REGISTRY[]` in `AppRegistry.cpp`, `PLAYABLE_APP_COUNT` in
   `AppRegistry.h`, and one member per game in `GameInstances.h`. A selection
   needs them generated from a list -- one line per included game -- or each
   game registering itself (a linker section of `AppDefinition`s). Launcher
   indices must stop being hand-numbered and contiguous by rule; they are
   already not used as identity for storage.
2. **One switch per game in the build.** `build_src_filter` or a
   `GUME_GAME_<ID>` define per game, so a left-out game's code and data do
   not link. `GameSubjects.cpp` must be generated the same way.
3. **Shared engines become libraries a game declares it needs.** Several
   games share code: `LetterTracer` (Trace, Cursive), `Course` and
   `QuestionDeck` (34 games), `NearbyWatch` (every game across consoles),
   `Progress` and `RecentQuestions`. The builder has to know that including
   Cursive brings `LetterTracer` and its glyph table, and that leaving out
   the last game using one leaves the engine out too.
4. **Flash per game has to be measured, not guessed.** The builder's "how
   much does this game cost" is the sum of its objects and its data tables
   in the linker map, plus whatever shared library it alone pulls in.
   `tools/elf_size.py` reads sections today; it would need to read the map
   per object and attribute shared code.
5. **Every count of games in the tree becomes a count of a build.** README,
   About, the site and `check_docs.py` derive the game count from
   `AppRegistry`, which is right, but they assume one catalogue. A custom
   image would report its own; the published one keeps the full list.
6. **The checks follow.** `check_catalog.py` checks one catalogue's indices,
   icons and subjects; it would check the full set and every generated one.

**And for run-time loading (WebAssembly or anything else), additionally:**

7. **The API is `AppContext`, and it is large.** A game today draws through
   `Ui::Renderer` and the themed `Ui::` helpers (buttons, top bar, tabs,
   palettes in every theme), stores scoped blobs and scores, reads and stores
   its course level, plays the shared sound vocabulary, translates its words
   through `Lang::tr()`, and, for the board games, plays across consoles
   through the move-shaped nearby service. Each of those becomes host
   functions; the themed helpers must stay native, or every app carries its
   own copy and stops following the theme.
8. **Big read-only data cannot be loaded into linear memory.** Mirabble's
   word tables, the country and element tables, the cursive glyphs and the
   flags are hundreds of KB of flash today. A loaded game would need a host
   API that reads its own data file a piece at a time.
9. **The rules that hold for games must hold for apps.** A loaded app must
   not be able to transmit (the closed list of four outbound flows), must go
   through `Board::playSound()` (mute), and must be reached only from the
   launcher with the player's visibility, as games are. A host API is the
   place those are enforced; a raw one is where they are lost.

## Reproducing it

```bash
wsl -d Ubuntu -- sh wasm/stress/build.sh          # clang + wasm-ld
pio run -e wasmspike_e32r40t                       # take the board lock first
# from the SD card: copy stress.wasm to /apps/ on a FAT32 card, put it in
python tools/wasm_bench.py stress --no-send --settle 90 --port COM6 \
    --seconds 100 --out docs/wasm-spike/e32r40t-sd-stress.log
# with no card: send the file over the cable into the data partition
python tools/wasm_bench.py --port COM6 --seconds 100 \
    --out docs/wasm-spike/e32r40t-stress.log wasm/stress/stress.wasm
# the two-console game, alone in its lobby; --stack is the native stack in KB
wsl -d Ubuntu -- sh wasm/duel/build.sh
python tools/wasm_bench.py --port COM8 --stack 8 --seconds 60 --settle 60 \
    --out docs/wasm-spike/e32r40t-duel.log wasm/duel/duel.wasm
```

The tool masks the board's device id and both consoles' on-air tags as it
writes a log. One made any other way, as the PC consoles' below are, is masked
before it is committed with `python tools/check_identifiers.py --mask <file>`,
which also takes the home folder out; the same check refuses one that is not.

Two PC consoles: build with `-DBRAINO_CARD_GAMES=ON -DBRAINO_TEST_HOOKS=ON`, start two with the
same `BRAINO_BLE_LOOPBACK=<folder>`, a `BRAINO_DATA_DIR` each and the same
`BRAINO_APPS`, and type `unlock 0000`, `set setup done`, `set beacon on`,
`set nearby on`, `wasm duel`, then `lock` into both, with the administrator
picked as the player.

Those are bench images: a bare `<name>.wasm`, `wasm-put` and `wasm log`
work only in `env:wasmspike*` and in a PC build with
`-DBRAINO_CARD_BENCH=ON` (`src/wasm/CardBench.h`). A product image runs only
a game in a folder with its `game.txt`.

Opening the port can restart the board, so `--settle` waits for Wi-Fi and
the clock before the run. `wasm_bench.py` asks for the admin PIN (or reads
`BRAINO_ADMIN_PIN`) and sends `unlock` before each step. By hand: type
`unlock <admin PIN>`, then `wasm stress` on the serial console (`wasm` lists
what it finds, `wasm stop` ends it, `wasm log stress` reads the log back).
It opens the app for whoever is playing, so pick the administrator on the
board first. Going to sleep, or to the screen saver, ends the administrator's
session and leaves the board to Guest: the answer is then `err hidden` and
nothing lights, with the lock screen switched off (`set wakelock off`) or not.
Wake the board, pick the administrator again, then type it again.
`err lockscreen` is only for a player who was given the game: hold the button
on the lock screen, then type it again. On the PC build:
`cmake -S host -B build/host -DBRAINO_CARD_GAMES=ON -DBRAINO_CARD_BENCH=ON`, put the file in
`<data dir>/apps/` or `$BRAINO_APPS`, and type the same commands on standard
input.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
