# Render audit

One entry per screen, written **before** that screen is converted to
`renderStatic()` / `renderDynamic()`. The conversion is mechanical; deciding
what is actually static, and how the old pixels get removed, is not — and it is
a different answer for every screen, because every screen draws different
things.

A screen whose honest answer is "a full repaint is correct here" is a valid
result, recorded with its reason. What is not acceptable is converting a screen
without having asked.

**A conversion is not done until it has been seen on a panel.** Every defect
this refactor can introduce -- a trail, a stale digit, a mark left on a cell it
has moved off -- compiles cleanly and passes every checker. The build tells you
nothing about whether it worked.

## The method

Three questions, in this order.

**1. What is static?** Painted once and unchanged while the screen is up:
background, top bar, board outlines, grid lines, fixed labels. `Ui::clear()`
belongs in `renderStatic()` and nowhere else.

**2. What is pixel-identical between states?** This is the question that pays,
and it is easy to miss because the code redraws it every time. The launcher's
tile buttons were the whole win there: a tile's rect comes from its *slot* and
its colour from `slot % 3`, so paging changes what is written inside a button
and never the button. Look for chrome that is indexed by position rather than
by content.

**3. How does each changed thing erase its predecessor?** There is no
framebuffer. Today every screen relies on `Ui::clear()` to wipe the previous
frame; the moment it stops, nothing removes the old pixels but the screen
itself.

## The two traps

Both were found converting the launcher. Neither is visible in a build log.

**Shrinking text.** `drawString` with an opaque background colour paints only
behind the glyphs it actually draws. A value that gets *narrower* leaves its
tail on screen — the launcher's `"%u/%u"` pager going `10/12` → `9/12` kept the
trailing character. Every variable-width number needs a fill over its old
extent first, or a fixed width. **Counters that reset to zero are the worst
case**, because that is the largest shrink a screen ever does.

**Things that stop being drawn.** A tile slot with no entry, a panel that was
showing and now is not, a highlight that moved. The old code `break`s or skips;
with no clear behind it, skipping means leaving. Either erase explicitly, or
recognise the transition as a *layout* change and call `markFullDirty()` —
which is often the honest answer, because a thing appearing or disappearing
usually is one.

## Screens

| Screen | State | Notes |
|---|---|---|
| LauncherApp | **converted, verified** | Reference for the pattern. Paging on the 4-inch. |
| MemoryGame | **converted, verified** | Below. Checked on hardware (2.8-inch). |
| WhackAMoleGame | **converted, verified** | Below. Worst offender found. Checked on hardware (2.8-inch). |
| MathGame | **converted** | Group A reference. Question panel static, buttons tracked. |
| Multiplication | **converted** | Group A, follows Math. |
| Counting | **converted** | Group A. Up to 21 dots now static. |
| Flag | **converted** | Group A. The flag blit is static across the capital bonus. |
| *quiz screens (9 left)* | **half split** | Group A. Safe half done by tools/split_render.py; follow Math. |
| ShapeColorGame | **converted** | Group A-ish: eight rows tracked by state. See below. |
| SpaceGame, RomanGame | **born converted** | Group A. Written against this document rather than fixed afterwards. |
| TicTacToe | **converted** | Group B. |
| SlidingPuzzle | **converted** | Group B. |
| Maze | **converted** | Group C. |
| Trace | **analysed — needs a decision** | Group C. See the correction below. |
| Sort | **converted** | Group C. |
| OddOneOut | **converted** | Group C. First real flash-panel erase. |
| Dice | **converted** | Group C. Was already banded; the band narrows mid-roll. |
| CoinFlip | **converted** | Group C. A spin frame repaints the coin alone. |
| ColorMix, Microku | analysed | Group C — timer-driven, higher priority. |
| About, Scores, GreWords, States, StateFlag, StateMap | **no change needed** | Group D — they only ever full-repaint. |
| Cinnamon | migrate only | Already partial by hand. |
| Nearby | **converted** | Group E. |
| SystemInfo | **converted** | Group E. Mechanical -- it was already careful. |
| Settings | **converted** | Group E. Clears the body region, not the screen. |
| Profiles | analysed | Group E. |
| Wi-Fi | **migrated, full-repaint on purpose** | Group E. Scan now watchdog-guarded. Keyboard is the one partial left. |
| ScreenSaver | **already correct, text gated** | Group F. Net and badge stay unconditional -- gating them was wrong. |
| Locked | **already correct** | Group F — not a Game. |

---

## LauncherApp — converted, reference

**Static:** background, header (wordmark, profile name, clock, status badges,
gear, lock). Paging never touches it.

**Pixel-identical between pages:** the tile buttons. Rect from the slot, colour
from `slot % 3`. `Ui::drawButton` pushes *two* full tile areas — a shadow
roundrect and the fill — plus a bevel and an outline; all of it was being
redrawn to change the icon and label inside. On a content change the interior is
erased with one plain `fillRect` inside the border instead.

**Dynamic:** tile contents (icon, title, subtitle), pager buttons, page text.

**Erase:**
- Tile contents — the interior fill covers them; not optional, because glyph
  widths and icon shapes differ between entries.
- Empty slot on a short last page — was `break`, now painted over. Correct
  before only because the screen had just been cleared.
- `"%u/%u"` page text — explicit fill first; it can shrink.

---

## MemoryGame — converted

A 4×6 board: **24 cards**. Every state change currently redraws all 24, and
each card costs two full-card `fillRoundRect`s plus an outline plus its symbol.

**Static**
- Background, top bar.
- **Card shadow** — `fillRoundRect(r.x + 2, r.y + 3, …, 0xBDF7)`. Constant rect,
  constant colour, for the life of the round.
- **Card outline** — `drawRoundRect(…, TFT_DARKGREY)`. Constant.

Both are indexed by position, not by card state. This is the same win the
launcher had, and it halves the per-card cost.

**Dynamic**
| Element | Changes when |
|---|---|
| One card's face (fill + symbol or dot) | it is revealed, matched, or hidden again |
| `Moves N` | a second card completes a pair |
| `Best N` | a new best is saved (rare) |
| Win panel | the last pair goes down / a new round is dealt |

**The win here is bigger than the launcher's.** Look at what actually changes
per interaction:

- Revealing the first card of a pair: **1 card**.
- Completing or missing a pair: **2 cards**, plus `Moves`.
- The 900 ms resolve timer flipping a wrong pair back: **2 cards**.

So the common case is 1 of 24 cards, and the screen redraws all 24. Repainting
only what changed is roughly an order of magnitude, before counting the shadow
and outline that never needed redrawing at all.

**How to know which cards changed:** keep `drawnState_[MAX_MEMORY_CARDS]` — one
byte per card holding what is currently *on the panel* (back / front / matched)
— and in `renderDynamic()` repaint only cards whose live state differs, then
update it. That is `CinnamonGame::litDrawn_[]`'s pattern. Prefer it over a dirty
bitmask set by `update()`: it is self-correcting, so a state change someone
forgets to flag still paints, where a missed bitmask bit is a card stuck
showing the wrong face.

**Erase**
- **Card face** — self-erasing. `fillRoundRect` with the new colour covers the
  same rect exactly, and the symbol is drawn with that colour as its text
  background. Only the shadow can be skipped, not the fill.
- **`Moves N`** — needs an explicit fill. It grows `9` → `10`, but `newRound()`
  resets it, so `Moves 23` → `Moves 0` leaves `3` behind.
- **`Best N`** — needs a fill. Lower is better here, so it only ever shrinks.
- **Win panel** — nothing erases it when a new round is dealt. Do **not** patch
  this with a fill: dealing a new board reshuffles every card, resets the
  counter and removes the panel, which is a layout change. `newRound()` should
  call `markFullDirty()`.

**Invalidation changes**
- `newRound()` → `markFullDirty()` (currently `markDirty()`). This is what makes
  the panel and both text tails correct without special-casing any of them.
- Everything else stays `markDirty()`.

**Risk:** low. No scrolling, no viewport, no theme override, fixed geometry from
`cardRect()`.


---

## WhackAMoleGame — converted

**The worst case found so far, and the first one that is not paced by the
player.** The grid is `GRID * GRID` where `GRID = 9` — **81 cells** of 20x20 —
and every repaint redraws all of them: 81 `fillRect`s, 81 `drawRect`s, four
strings and a full clear.

What actually changes:

| Event | Cells that change |
|---|---|
| A mole spawns | **2** — the old cell loses its smile, the new one gains it |
| A hit or a miss | 1–2, plus the counters |
| The flash timer expiring | **1** |

So one or two of eighty-one. That is a 40–80x over-draw.

**And it repaints on timers, not on touches.** Memory only redraws when the
player does something; this screen has three independent clocks — the spawn
timer, the mole's expiry, and `flashUntil_` — each calling `markDirty()`. So the
full-screen cost is paid several times a second for the whole game, which is why
this one will feel worst on the 480x320 panel: ~60ms of blanking, repeatedly,
while the player is trying to react to a mole.

**Static**
- Background, top bar.
- **All 81 cell outlines.** `drawRect(r.x, r.y, r.w, r.h, Ui::outline())` —
  position-indexed, constant colour. Better than Memory's case: the interior
  fill is already **inset by one pixel** (`fillRect(r.x + 1, r.y + 1, r.w - 2,
  r.h - 2, …)`), so a cell repaint cannot touch its own outline. The grid can be
  drawn once and never again.

**Dynamic**
| Element | Changes when |
|---|---|
| A cell's interior (fill + smile) | a mole appears or leaves it, or it flashes hit/miss |
| `Score N` | a hit |
| `Level N Miss N/10` | a hit or a miss |
| `Best N` | a new best |
| `Speed Nms` | the level changes |
| Game-over panel | the tenth miss / a restart |

**Tracking:** `drawnCell_[81]`, one byte encoding what is painted there — fill
kind (normal / hit / miss) plus whether the smile is on it. Repaint only where
it disagrees with live state. Same reasoning as Memory's `drawnFace_[]`.

**Erase**
- **Cell interior** — self-erasing. The inset `fillRect` covers the whole
  interior including any smile that was on it, so a cell always repaints from a
  clean fill and the smile goes back on top.
- **The two left-aligned strings** (`Score`, `Level … Miss …`) — both shrink.
  `Score` resets to 0 on restart; `Miss 10/10` -> `Miss 0/10` loses a character.
  Fill first.
- **The two right-aligned strings** (`Best`, `Speed`) — these are `TR_DATUM`,
  and that is a trap of its own: a right-aligned string grows **leftwards**, so
  when it shrinks the stale characters are left at the LEFT end, not the right.
  `Speed 1000ms` -> `Speed 900ms` is the normal case, because the mole gets
  faster as the level rises. The erase rect has to cover the old extent measured
  leftward from the right margin, not a fixed box anchored at the text origin.
- **Game-over panel** — a thing that stops being drawn. Restart reshuffles
  everything and resets both counters, so it is a layout change: the restart
  path should `markFullDirty()`, exactly as Memory's `newRound()` now does.

**Invalidation changes**
- The restart branch → `markFullDirty()`.
- The three timer paths stay `markDirty()` — they are the whole point of the
  exercise.

**Risk:** low-moderate. No scrolling or viewport, fixed geometry, but 81 cells
means the tracking array is the largest so far and the timer-driven paths make
a missed repaint more visible than on a screen the player is stepping through.
This is the screen where `drawnCell_[]` being self-correcting rather than
flag-driven earns its keep.

---

# The remaining screens

Analysed by class, because the classes are real: nineteen of them are the same
screen with different questions in it, and the answer for one is the answer for
all nineteen.

A third trap turned up doing this, and it is now the one to watch for:
**right-aligned text**. `TR_DATUM` grows leftwards, so when the value shrinks
the stale characters are left at the LEFT end, where an erase rect anchored on
the text origin will not reach them. Nearly every screen below has at least one.

---

## Group A — the quiz screens (19)

`MathGame`, `MultiplicationGame`, `CountingGame`, `FractionGame`, `FlagGame`,
`TimeGame`, `MoneyGame`, `ObjectAddGame`, `FingerCountGame`, `NumberLineGame`,
`PercentCircleGame`, `SequenceGame`, `ShapeColorGame`, `ElementsGame`,
`ColorMixGame` (see also Group C), and the rest of the same shape.

They are all one layout: header counters, a question panel, four answer
buttons, a feedback line.

**Two transitions, and only one of them is a layout change.**

| Transition | What changes |
|---|---|
| **Answering** (`answered_ = true`) | the four buttons recolour (correct green, chosen red) and the feedback line changes. **The question panel does not.** |
| **Next question** | everything. Genuinely full. |

So the conversion is: question panel and its frame in `renderStatic()`, buttons
and feedback line in `renderDynamic()`, and the next-question path calls
`markFullDirty()`.

**This is a smaller win than a board game — perhaps a third of the panel — but
it is the one the player feels most.** Answering is the moment they are waiting
on: tap, and the button should go green now. Today that costs a full wipe of a
question that has not changed.

**Erase notes**

- The buttons are `Ui::drawButton`, which fills its rect opaquely, so a recolour
  self-erases.
- The feedback line alternates between two *different-length* strings, e.g.
  `"Tap the answer"` and `"Green is correct - tap next"`. That is the shrinking
  trap at its worst; it needs a fill across the longest of them.
- Header counters (`Score`, `Streak`, `Best`, `Level`) need the usual fills, and
  on most of these `Best` and `Streak` are `TR_DATUM`.

**Also worth fixing while in there:** several build their text with `String`
concatenation *inside render*. `MathGame` does it six times per repaint,
including `String(left_) + " " + symbol + …`. That is heap churn at repaint
rate, which the memory rule in `CLAUDE.md` is explicitly about. Converting to
`snprintf` pays the frame-rules ratchet down at the same time, as Memory's did.

**Special case, `MathGame` has a live clock.** `formatSeconds(elapsedSeconds())`
sits in the header but only repaints when something else triggers one, so the
displayed time already jumps rather than ticks. Decide that deliberately rather
than inheriting it: if it should tick, that is a per-second `markDirty()` and the
counter block needs its own erase.

### Update: a new question no longer clears the screen (6 done)

The audit above framed the win as *answering* -- recolouring four buttons
without repainting the question. That was right, and it missed the larger and
more visible half: **going from one question to the next was a full repaint on
every one of these screens**, because the question panel was classified as
static and only `markFullDirty()` replaces a static element. Every question
change therefore cost a 320x240 wipe, a top bar redraw and a battery read.

The fix is not a new mechanism. The question panel is **dynamic, not static**:
gated on a `drawn...` flag so it is not repainted every frame, but repainted
without clearing the screen when the question changes. `newQuestion()`
invalidates what it changes and asks for `markDirty()`.

Done: `MathGame`, `MultiplicationGame`, `CountingGame`, `TimeGame`, `FlagGame`,
`PercentCircleGame`.

**The trap that nearly shipped, and will catch the next one.** These screens
repaint an answer button only when its *state* changed. On a new question the
two buttons that were never highlighted go from state 0 to state 0 -- so they
are skipped, and keep the previous question's labels. The full repaint hid this
by resetting the trackers in `renderStatic()`. **Every conversion here must
invalidate the button trackers in `newQuestion()`**, and the same applies to
any counter block whose condition only fires on a score change: `MathGame`'s
header carries the elapsed clock, and a wrong answer with the streak already at
0 moves neither score nor streak.

**What made each one safe was an opaque fill, checked individually**, not a
rule:

| Screen | Why the question region self-erases |
|---|---|
| Math, Multiplication | fixed rect, `fillRoundRect` before the text |
| Counting | fixed panel filled before any of the up-to-21 circles |
| Time | `drawClock()` opens with a `fillCircle` over the whole face |
| Flag | the card is filled, and the 2x image fills it exactly |

`FlagGame` also moved its difficulty button from static to dynamic, gated on
the tier value rather than a bool -- six correct in a row auto-promotes, and
the old label used to survive until the next full repaint.

**`PercentCircleGame` is the one that still needs the redraw, sometimes.** Its
three round types have genuinely different layouts, so a round that changes
type must clear and a round that does not must not. It compares the type
across `newRound()` rather than following a rule, so a fourth type needs no
edit here.

**`ElementsGame` was deliberately left alone.** Its full repaints are tab
switches and card open/close, which are real layout changes. It is also still
on the old single `render()` with a `needsFullRender()` guard rather than the
two-phase split, so it is a conversion rather than a tweak.

**Still outstanding:** the nine screens carrying only the mechanical split
(`ColorMix`, `FingerCount`, `Fraction`, `Microku`, `Money`, `NumberLine`,
`ObjectAdd`, `Sequence`, `ShapeColor`). They never call `markFullDirty()`, so
they do not wipe the screen -- but they refill the whole body on every repaint,
which is nearly the same thing to look at. They are the next piece of work.

---

## Group B — the board games (2)

### TicTacToeGame

Nine cells. Placing a mark changes **one**. The board panel and the four grid
bars are position-indexed constants, so they are static — the same shape as
Memory's card shadows.

- **Static:** background, top bar, Reset button, board panel, grid bars.
- **Dynamic:** the nine marks, the `X n  O n  D n` score line, the red
  game-over outline.
- **Erase:** `drawMark` draws onto the panel colour. A cell being *cleared* on
  reset would need its square filled back — but reset changes every cell anyway,
  so making reset `markFullDirty()` removes the question.
- **Trap:** the game-over `drawRoundRect` in red is a thing that stops being
  drawn; the full repaint on reset covers it.
- The score line is `TR_DATUM`, and `X 10  O 9  D 2` → `X 0  O 0  D 0` shrinks
  hard.

### SlidingPuzzleGame

A move swaps a tile with the blank: **exactly two tiles change**, out of 4, 9 or
16. Everything else on the board is identical.

- **Static:** background, top bar, the "Slide tiles into order" hint.
- **Dynamic:** the tiles, `%ux%u Moves %u`, `Best %u`, the solved panel.
- **Erase:** tiles are `Ui::drawButton` / `fillRoundRect`, opaque and same rect,
  so they self-erase. Track `drawnTile_[]` by tile value.
- **Traps:** `Moves` resets to 0 on a new board; `Best` is `TR_DATUM` and only
  falls; the solved panel disappears. **The board also changes size** (2x2 → 3x3
  on solving), so `setupSolved()` / `shuffle()` must be `markFullDirty()`. It is
  the one screen so far whose static geometry is not constant for the life of
  the screen.

---

## Group C — timer-driven (8)

`ColorMixGame`, `MicrokuGame`, `SortGame`, `OddOneOutGame`, `MazeGame`,
`TraceGame`, `CoinFlipGame`, `DiceGame`.

These repaint **without the player doing anything**, which is what made
Whack-a-Mole the worst case: the cost is paid several times a second for the
length of the game rather than once per tap. Treat this group as higher priority
than Group A despite being smaller, for exactly that reason.

The common pattern is a **flash**: `correctFlash_` / `wrongFlash_` against a
`flashUntil_` deadline, with a panel drawn over the middle of the screen while
it is set. Two consequences:

- The flash panel is a **disappearing thing**. When the timer clears it, nothing
  erases it. This is the most common defect waiting in this group.
- The flash expiring is a *content* change, not a layout one, so it must repaint
  the region the panel covered rather than the screen. In `ColorMixGame` that
  panel sits at `96,96,128,34`, over the two colour swatches and the `+`.

**`CoinFlipGame` and `DiceGame` are animations** and already carry partial
guards — check whether the guard is the base class's or a private flag, and
migrate rather than rewrite.

**`MazeGame` and `TraceGame` draw a persistent trail.** The player's path
accumulates, so they are the best possible case for partial repaint — append
only, nothing ever needs erasing — and should be near the top of the list.

---

## Group D — no change needed (6)

`AboutApp`, `ScoresApp`, `GreWordsGame`, `StatesGame`, `StateFlagGame`,
`StateMapGame`.

**Every one of these has zero `markDirty()` calls.** They only ever
`markFullDirty()`, because they change everything when they change anything: a
new question, a new page, a new tab. A full repaint is the correct and honest
answer here, and converting them would add tracking state for no benefit.

Recorded so nobody audits them twice. They would still need the
`renderStatic()` / `renderDynamic()` signatures if the base `render()` is ever
removed, but that is a mechanical rename, not a redraw change.

---

## Group E — system screens (5)

### SettingsApp

Toggling one row repaints the whole tab. Rows are cheap and this is not
latency-critical, so convert it, but late. The tab strip and baseline are
static, the rows are dynamic. Its invalidation is already more considered than
most — 10 `markDirty` against 10 `markFullDirty`.

### SystemInfoApp — the careful one

It sets a viewport for scrolling and must reset it. Two different changes are
conflated today: **scrolling**, where every row moves and a full repaint is
correct, and **the live values ticking** on four timers, where one row's number
changes. The second is what should become dynamic. Do not split the viewport
across the two halves — set and reset it inside whichever function draws the
scrolling region, or an early return leaks the clip onto the next screen.

### ProfileApp

Its own header, plus a PIN-entry phase that owns the whole panel — which is why
it already returns `false` from `renderChrome()`. Phase changes are layout
changes; within the picker, only the selected row changes. Convert after the
games.

**The PIN pad is done.** It was the worst single case in the firmware and the
audit under-rated it: `renderPinEntry()` opened with `Ui::clear()`, and every
digit called `markFullDirty()`, so a full 320x240 wipe — ~150 KB over SPI, ~30
ms of blanking — was paid once per keypress on the one screen where the player
is deliberately tapping four times in a row. It is now split by the question
this document asks of everything: *does a digit change it?* The heading, the
Back button and all twelve keys do not, so they are chrome painted once by
`renderStatic()`; the four dots do, and they are the whole of `renderDynamic()`
in that phase.

The dots need no erase and must not be given one — each is a filled circle at a
fixed centre and radius, so the fill covers its predecessor exactly, including
the backwards case of a dot emptying on DEL or on a rejected PIN. That is the
disappearing-thing trap not applying, which is worth stating because it usually
does.

Settings' pad had the same defect and the same fix; it was slightly cheaper
only because it filled the body rather than the whole screen. Its heading
varies (Enter new / Re-enter new) and so is chrome that depends on the task —
safe because every task transition already asks for a full repaint. **If a
third PIN task is added, check that it does too.**

Still only recorded, not done: a single visibility row in the Games list.

### WifiApp — leave until last

229 lines of render, 30 `markDirty()` sites, five timers, and a ~4.3 second
blocking scan inside `update()` with no `Watchdog::Pause`. **That blocking scan
is a separate, already-diagnosed bug and should be fixed before anyone touches
this screen's rendering.** Recorded as not yet analysed rather than analysed
badly.

### NearbyApp

Small, two timers, and a peer list that changes as beacons come and go. A list
whose entries appear and disappear is the disappearing-thing trap in list form:
rows that vanish need erasing, or the list needs a full repaint whenever its
*length* changes.

Done that way, via `RowList::drawChanged()`: a change in the rows' kinds,
heights, count or scroll offset refills the list rect, and otherwise only rows
whose content hash moved are repainted. The first conversion still wiped the
list on every peer-table change, and that counter moves on every advertisement
heard -- several refills a second, for identical text, with a few consoles in
the room.

---

## Suggested order

1. **Maze, Trace** — append-only trails, nothing to erase, easiest real win.
2. **TicTacToe, SlidingPuzzle** — small boards, 1–2 of n cells, pattern already
   proven by Memory.
3. **The rest of Group C** — timer-driven, so their cost is continuous.
4. **Group A** — nineteen screens, one pattern, mechanical once the first is
   done. Pay off the `String` churn at the same time.
5. **Settings, SystemInfo, Profiles, Nearby.**
6. **Wi-Fi**, after its blocking scan is fixed.

---

# Group F — the views that are not screens

`View::ScreenSaver` and `View::Locked` are not `Game` subclasses and have no
`render()`, so they fall outside every sweep of `src/games/`. They are also the
two things on this device that draw *continuously* for the longest, so leaving
them out would have been the worst possible omission.

Both are **already partial**, and both were written that way deliberately. They
are the existing exemplars, not work items.

## ScreenSaver — read this before converting anything else

`BrainoApp::renderScreenSaver()` is the best worked example of partial redraw in
the tree, and every technique the rest of this audit prescribes is already in
it. It runs at ~25fps for hours; a full repaint per frame was never an option.

What it does, and what to copy:

- **Clears once.** `fillScreen(TFT_BLACK)` happens only under
  `!ssav_initialized_`. Nothing else ever wipes the panel.
- **Erase-then-move-then-draw.** The paddles and the ball are filled with black
  at their *current* positions, then the physics advances, then they are drawn
  at the new ones. This is the answer to "a moving element leaves a trail",
  written out plainly.
- **It tracks the previous position of a thing that moves independently.**
  `ssav_textCy_` holds where the bobbing wordmark was last frame, and the band is
  erased at *that* y before the text is drawn at the new one. `-1` means "not
  drawn yet". This is exactly the `drawnFace_[]` / `drawnCell_[]` idea, one
  scalar instead of an array.
- **It already knows about the variable-width trap**, and says so in a comment:
  the battery badge is cleared to `Ui::batteryBadgeWidth()` rather than a fixed
  24px, because *"a fixed 24px wipe would leave the tail of a wider one behind
  as the ball goes past."* That is the shrinking-text trap, found and fixed here
  before this audit existed.

**The one thing it does redraw needlessly:** the dashed centre line, about
seventeen `fillRect`s, every frame. It never moves and nothing erases it — it is
repainted because the ball and the text band punch holes through it. Repainting
only the segments those two erased would remove it from the frame, but the win
is small and the risk of an off-by-one leaving a gap in the net is real. Low
priority; note it and leave it.

**Do not "convert" this screen.** It has no `Game` lifecycle to split, and its
structure is already the target.

## Locked

Also already partial, by the same reasoning and with the same shape:
`lockFullPaint_` gates the header and the chrome, and the hold-progress bar is
the only thing repainted per frame. `CLAUDE.md` documents why — the wordmark and
battery badge are painted once because this screen is up for `LOCK_TIMEOUT_MS`
rather than for hours, so unlike the saver it does not need to move anything to
avoid burn-in.

It also carries a warning worth repeating here, because it applies to every
screen in this audit: **it resets the viewport on entry**, because it owns the
panel and must not inherit a clip from whatever drew before it. `SystemInfoApp`
is the screen that can leave one behind.

**No work needed.** Migrating `lockFullPaint_` to the base class's
`needsFullRender()` would be tidy but is not a redraw change, and the lock screen
is not a `Game`, so it has no base class flag to migrate to.

## Coverage

With these two, every drawing path in the firmware is accounted for:

- 31 playable games — Groups A, B, C, D, plus Memory and Whack-a-Mole converted
- 7 system apps — Groups D and E
- the launcher — converted, reference
- the screen saver and the lock screen — this group, already correct
- the top bar — `Game::renderChrome()`, done separately
- the notice — in the top bar, or in the place the launcher, Profiles and the
  first-time setup give it (`Game::noticeRect()`), each repainted alone; a
  screen with neither, and there is none today, has a strip along the bottom,
  kept to itself by the renderer's paint clip and given back to the screen on
  its own (`BrainoApp::settleNotice()`)


---

## Correction — Trace is not append-only

The Group C entry above said Maze and Trace *"draw a persistent trail... append
only, nothing ever needs erasing"*. **That is wrong for Trace**, and the reason
is worth recording because it is the kind of thing only reading the code finds.

`TraceGame::render()` already has a partial branch, and that branch begins by
wiping the entire glyph canvas:

    tft.fillRect(DRAW_X - 2, DRAW_Y - 2, DRAW_W + 4, DRAW_H + 4, Ui::bg());

then redraws the glyph letter, every completed stroke, every waypoint of the
active stroke, every faint dot of the unclaimed strokes, and the progress bar.
The trail is not appended; it is reconstructed from scratch on every repaint.

**And it repaints on a timer.** `pulseState_` toggles to make the next waypoint
pulse, and the pulse is a *size* change: `fillCircle(x, y, 6, warning)` while
pulsing against `fillCircle(x, y, 4, warning)` while not. A circle that shrinks
cannot erase itself -- going from r=6 to r=4 leaves a two-pixel ring behind --
which is exactly why the canvas wipe is there. The wipe is not laziness, it is
load-bearing.

So Trace pays a full canvas rebuild several times a second purely so that one
dot can breathe.

**This needs a decision, not a refactor.** The options are not equivalent:

1. **Make the pulse a colour change rather than a size change.** A constant r=6
   disc alternating between two colours erases itself, so a pulse tick becomes
   a single `fillCircle` and the canvas wipe is needed only when a point is
   actually claimed. Much the largest win available here -- but it changes how
   the game looks, and that is a design call rather than a refactoring one.
2. **Erase the pulse dot to background and redraw it.** Keeps the size pulse,
   but the glyph letter underneath is punched out inside that 12px disc,
   because nothing restores it.
3. **Leave it.** The wipe is correct, the screen is small, and only the pulse
   cadence is wasteful.

Recorded rather than chosen. Everything else in this audit preserves behaviour
exactly; this one cannot, so it is the maintainer's call.


---

## ShapeColorGame -- converted, and what it found on the way (5.12)

Not a quiz despite sitting in Group A: it is **eight rows and a stats line**,
and a tap changes one row, or one of each column. It used to answer every press
by filling the whole content area and redrawing all eight rows, both shapes in
each, and the header.

**Static** -- the instruction line, and only that. It is the one thing on the
screen that is identical from the first frame to the last.

**Dynamic**

| Element | Changes when |
|---|---|
| One left-hand row | it is selected, deselected, or matched |
| One right-hand row | its item is matched (the outline fills in) |
| `Level N  Taps N  Best N` | any tap |
| The win card | the last pair goes down |

Each row paints its own rounded rect opaquely, so a state change erases its
predecessor with no clear of its own -- the same property the answer buttons
rely on. The trackers are `0xFF` after `renderStatic()` and after a new round,
because a row that goes from state 0 to state 0 **with a different shape on
it** would otherwise be skipped. That is the trap this document already
describes for answer buttons, and it applies verbatim to anything indexed by
position rather than by content.

**A new round is a full repaint, and that is the honest answer.** Four new
shapes, four new labels, a new level in the header and a win card that has to
go: the scene genuinely changed. The win card itself is not -- it is drawn over
the rows and nothing but a new round takes it away.

### The overlap this turned up in MathGame

Worth writing down because the code read correctly for two releases.

Math's question panel was `fillRoundRect(26, 76, 268, 54)`, so rows 76..129.
The prompt strip below it was cleared with `fillRect(20, 125, 280, 18)`, rows
125..142. **Those overlap by five rows**, which includes the panel's bottom
border -- so every answer erased the bottom of the question panel, and nothing
put it back until the next question, because the panel is gated on
`drawnQuestion_`.

It was there from the day the screen was split, on every board. It is invisible
in `docs/screens/` for the reason stated at the top of this file: a mock-up
draws elements in isolation with no clear rectangles at all, so an erase-over
cannot appear in one.

The fix is the rule the root `CLAUDE.md` already states -- derive the clear
rectangle, never type it in. `PANEL_Y`, `PANEL_H` and `BUTTON_TOP` are written
once at the top of `MathGame.cpp`; `PROMPT_Y` and `PROMPT_H` come out of them,
and two `static_assert`s fail if anyone moves one number far enough to bring
the overlap back.

`ShapeColorGame` had the same shape of fault waiting: its stats line is
right-aligned and shrinks, and the obvious clear rectangle for it reaches up
into the instruction line -- which is now **static**, so nothing would ever
have repainted the rows it took off. Starting the strip at 50 rather than 48 is
the whole fix, and the comment there says why the two pixels matter.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
