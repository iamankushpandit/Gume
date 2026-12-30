# src/games

One or more files per game or system screen (`tools/game_libs.py` works out which are whose). Settings, Wi-Fi, Profiles, Scores, System Info, About and Nearby are `Game` subclasses (`../engine/Game.h`); the launcher is also a `Game`, but it lives in `src/engine` because it is part of the runtime shell.

## Lifecycle

```cpp
const char* title() const;                                // display name
void begin(AppContext& host);                             // ordinary game
void update(AppContext& host, const TouchPoint& touch);
void render(AppContext& host);
void end(AppContext& host);                               // optional
Keep keepsGame() const;                                   // what leaving keeps
void resume(AppContext& host, uint32_t awayMs);           // optional
```

System/UI screens that genuinely need privileged access still subclass `Game` directly and keep the `GameHost&` signatures. Right now that list is exactly: Launcher, Settings, Wi-Fi, Profiles, Scores, Progress, About, System Info and Nearby, Expansions in `src/wasm`, and the runtime's own `CarryOnScreen`, `SplashScreen`, `SetupScreen`, `SearchScreen` and `CompatibilityScreen` in `src/engine`. Guard protected actions with `requireCapability()`. Profiles guards one more thing of its own: a change to a player is the administrator's, with the PIN given on that visit (`PickerEdit.h`, `ProfileApp::editAllowed()`; the root CLAUDE.md says why), and a new edit on that screen asks it.

The runtime (`BrainoApp`, `src/engine/AppRuntime.cpp`) calls `begin()` -> `render()` -> `clearDirty()` on launch, then each frame calls `update()` and re-renders only when `needsRender()` is true. On leaving, `end()` is called once via `leaveActiveGame()`, before the next screen's `begin()`.

The default `end()` does nothing, which is right for a game holding only its own members. Override it if your screen acquires anything that outlives a frame. Every transition also compares free heap against the value captured before `begin()` and logs `[heap] '<screen>' left N bytes short` if a screen does not hand it back: watch the serial log after adding one.

**What a game owes a player who left in the middle.** Players press Home by mistake. The runtime keeps the game -- the last game left is still built in the games' arena, so everything is still there -- and brings it back with `resume()` in place of `begin()`. Opening another game builds that one in its place and ends the kept one, so a game that must survive that, or a power cut, saves itself, as Chess, Go, Ludo, Backgammon, Sea Battle, Mirabble and Vepoly do (Mancala and Mosaic save only a game across consoles). The game says how, as the screen is left, from `keepsGame()`:

| Answer | When | What the player gets |
|---|---|---|
| `Keep::Ask` (the default) | a round under way, a score, a puzzle part done | *Carry on? / New game*, then `resume()` or `begin()` |
| `Keep::Quietly` | the screen holds a place, not a game -- the letter being traced, the open tab -- or the game has its own control to end one (most board games) | straight back, `resume()` |
| `Keep::No` | a result or game-over screen, a menu, nothing achieved yet, a tool | `begin()`, as before |

Decide it for every state the screen can be in. Two rules: **never Quietly for a state the player cannot leave by a control on the screen** -- with no question on the way in, that is a game they are shut in until another is opened or the console is switched off -- and **never test for "nothing pressed yet"**, which the runtime already does.

`resume(host, awayMs)` is for a game with a clock. Every deadline and stopwatch is a `millis()` stamp, and the game was not running: move each on with `movedOn(stamp_, awayMs)`, or start it again where a fresh window is fairer (the mole that was up in Whack A Mole). Never reset progress, never draw -- a full repaint follows. **It is also called after the screen saver, sleep and the lock screen**, when nothing was lost, so it must leave a paused game exactly as it was, and it must be harmless on a result screen. A game with no `millis()` in it needs no `resume()` at all.

What `begin()` loads -- a best score, a config -- is not loaded again on the way back. That is right for the same player, which is the only player a game is kept for.

Inside `render()`, guard static chrome behind `if (needsFullRender())` and draw dynamic parts unconditionally. Call `markDirty()` for content changes and `markFullDirty()` for layout changes. A full-screen repaint costs ~30 ms of visible blanking, so rapidly-updating games should do partial redraws: `CinnamonGame` is the reference implementation.

## House rules

- Prefer `AppGame` for ordinary games. Reach the system through `AppContext`: `display()` returns `Ui::Renderer&`, plus `content()`, scoped score/blob helpers, feedback helpers, `drawTopBar()`, `goHome()`, `relaunchActiveGame()`. Only system screens should still depend on `GameHost` / `Board`; `tools/check_catalog.py` fails if a playable app does.
- Draw with `Ui::` functions so the active Dark/Light theme applies.
- A string goes through `Lang::tr()` as it is drawn. Every game is converted: on Linux and Android a game is drawn in the console's language, and on the ESP32 boards in English, because the boards' tables carry only the system screens' strings. How, and what to leave alone, is in [docs/LANGUAGES.md](../../docs/LANGUAGES.md).
- Persist with `getScore()` / `setScore()` / `saveBestScore()` / `loadBlob()` / `saveBlob()` using a plain key: profile prefixing, app-scoped key translation and legacy-key migration all happen inside `Board`, and Guest writes are dropped automatically. Do not build storage keys yourself.
- Hit test with `Rect{...}.contains(touch.x, touch.y, TOUCH_HIT_SLOP)`.
- Feedback via `beepOk()` / `beepError()` for a right and a wrong answer: each
  pulses the RGB LED and plays its cue.
- **Anything else a game wants to say goes through `playSound(Sound::...)`**,
  from the fixed vocabulary in `hal/Sound.h` -- `Coin` for a point scored,
  `Whoosh` for something sliding, `LevelUp` for a round cleared, `Victory` and
  `GameOver` for the end of one, `HighScore` for a personal best, `Countdown`
  for a timer running out, `Step` for a piece walking one square, `YourTurn`
  when play comes round to the person holding the console. Pick the cue that matches what actually happened,
  not the one that sounds nicest: the whole value of the vocabulary is that
  `Coin` means the same thing in every game. There is no way for a game to ask
  for a frequency, deliberately -- if none of the words fits, add one to
  `Sound.h` rather than working around it.
- `playSound()` does **not** pulse the LED. On a board with no codec that pulse
  is the entire feedback, so a cue replacing a `beepOk()` at a moment that
  deserves a colour must keep the `pulseRgb()` call by hand -- `MazeGame` and
  `MemoryGame` are the worked examples.
- Sound is silent on a board with no audio hardware, and silent again when the
  owner has muted it in
  **Settings -> Sound**. Nothing may *depend* on a cue having been heard, and
  no screen should consult `soundEnabled()` to decide what to do -- the gate is
  inside `playSound()` and a second check outside it is how the two get to
  disagree. The one exception is the Sound tab itself, which has to *describe*
  the state it is offering to change.

  Which boards those are has changed: the Freenove has a codec, and the
  E32R28T-1, the inverted-panel CYD, the E32R32P and the E32R40T drive the
  ESP32's built-in DAC, the Attaky Core drives a bare I2S
  amplifier (`GUME_HAS_AUDIO_I2S`), and the Linux build plays through SDL. Every app is offered on
  every board regardless -- `playSound()` compiles to nothing where there is no
  audio path, so an app needs no guard of its own, and one that leans on sound
  should carry the same information visually. Piano draws the note name on the
  key for exactly that reason.
- Assume a fixed 320x240 landscape canvas **unless the app sets `followsLayout`**. That is the default and it is right for almost everything: the runtime forces landscape and scales the canvas up on a bigger panel, so a game gets free upscaling and never thinks about orientation. Piano and Chess are the exceptions.
- **`followsLayout` is both halves or neither.** An app that sets it honours the owner's orientation AND draws through the raw renderer at the panel's real size, with touch delivered unmapped. Read `tft.width()`/`tft.height()` at render time; never `SCREEN_WIDTH`, `SCREEN_HEIGHT` or `GAME_CANVAS_*`. The two are decided by the same flag on purpose -- a game with real pixels to draw on and canvas coordinates to hit-test against lays a third of itself off the edge of a portrait panel, and the serial log looks perfectly healthy while it does.
- System/UI apps (Settings, Wi-Fi, System Info, Profiles, Scores, Progress, About, Nearby, and any future app-style screens) read `tft.width()` / `tft.height()` at render time rather than the compile-time constants `SCREEN_WIDTH` / `SCREEN_HEIGHT`. Portrait is decided per screen, not owed by every one (the maintainer withdrew the blanket rule in issue 22; see "Rendering model" in the root CLAUDE.md). Use `Ui::drawTab()` + `Ui::drawTabBaseline()` for multi-section content; the tab strip adapts naturally when you divide `tft.width()` at render time.
- Never read a setting from `board` more than once per screen change in a hot path. `Preferences` is flash-backed, so every getter is an NVS lookup. The frequently-read settings have write-through RAM mirrors in `Board`; add to those rather than reaching for a fresh getter each frame. Never call anything containing a `delay()` from `render()` or `update()`.
- Don't rebuild content that didn't change. Scrolling changes an offset, not content. Gate expensive rebuilds behind a stale flag.
- **A full redraw is the exception, and that applies to every game here.**
  `markFullDirty()` costs ~150KB over SPI and ~30ms of visible blanking, so
  doing it to change a few pixels is a flash in the player's hand rather
  than a lost optimisation. Something appeared? Draw it. Something moved?
  Erase its own box, derived from the geometry that drew it, and repaint the
  guide over that box -- idempotent draw functions can be re-run whole, which
  is simpler than working out what overlapped. Something animating on its own
  clock? Change its colour rather than its size, so it never has to be
  erased. Repaint fully only when the scene genuinely changed. The worked
  example is in the root `CLAUDE.md`: the tracer's direction arrow cleared
  the screen eleven times per word before this was written down.
- `RowList` section headings are struck through by a rule that starts a fixed 54px in, so keep them to about six characters. `NearbyApp` puts the peer's tag in the heading and everything else about it in rows for exactly this reason.
- **Everything a player presses is drawn as a stop for the d-pad.** A console
  with keys finds its controls as they are drawn: a fill followed by an
  outline of the same rectangle, square or rounded. A board drawn as one
  picture has nothing to stop on, so draw each square, key or cell as such a
  pair -- the outline in the fill's own colour changes nothing on the panel
  (Chess, Go, Backgammon, Tic-Tac-Toe, Elements, Piano's lower keys), or put
  the pair under what is drawn on it. A stop goes away when a fill wider than
  it covers its middle; a fill inside it is it repainting itself. Keep what
  is not pressed from being a pair (Maze's walls, Odd One Out's squares), and
  the stops under 160 and at least 12px a side. A screen that waits for a tap
  anywhere still needs one stop that is not the header (Sea Battle's
  hand-over). An answer that is a picture needs its box like any other
  (Fractions' pies were bare circles, issue 322), a question drawn as a box
  is told to the selector as nothing to press (`Ui::setBoardStops(rect,
  false)`), and one to three controls beside buttons need a shadow, as
  `Ui::drawButton()` and `drawChip()` draw, or they are taken for cards.
  `check_answers_with_a_remote()` in `tools/walk_test.py` holds this. Check with the host: `BRAINO_FOCUS_LOG=1` logs every stop.
- Never block `update()` for more than a second or two. The loop is watchdogged (`Watchdog::TIMEOUT_SECONDS = 12`) and a long busy-wait reboots the device. Games do not feed or touch the watchdog themselves; if you genuinely must block, ask `Board` to do it behind a `Watchdog::Pause`.

## The four-button quiz screens

Math, Multiplication, Space, Roman, Spanish, Botany and Animals are one layout: header counters, a
question panel, four answer buttons at
`(18 + col * 152, 144 + row * 46, 132, 38)`, a strip between them. Time
(`152 + row * 40`, 34 high, under its dial), Flag (`6 + col * 158`, under
its flag) and Percent place theirs round their pictures. Math and
Multiplication share the panel too, `(26, 70, 268, 56)`. If you add another,
copy `MathGame` or `SpaceGame` rather than inventing the rects again -- two
screens with the same shape should not put their buttons in two
nearly-identical places. Counting is the cousin: the same header and strip
idea, but a picture panel and four buttons in one row at
`(15 + i * 76, 188, 62, 40)`.

Three things about that family are load-bearing, and all three are mistakes
somebody already made here:

- **The question panel is DYNAMIC, gated on a `drawn...` flag.** Classing it as
  static means only `markFullDirty()` can repaint it, which makes every new
  question a 320x240 wipe.
- **Invalidate the button trackers in `newQuestion()`.** A button repaints only
  when its *state* changes, and on a new question the two that were never
  highlighted go 0 -> 0 -- so they keep the previous question's labels.
- **Derive the strip below the panel from the panel's own bottom edge.** Math
  typed both in and they overlapped by five rows for two releases, erasing the
  panel's border on every answer. `docs/RENDER_AUDIT.md` has the full story.
  Multiplication and Counting carried the same overlap, five rows and six,
  until they became courses.

**Wrap text with `Ui::wrapLines()`, not `Ui::drawWrappedText()`.** The second
builds every line with `String`, which is right where it is used (a game
message changes when the game says something) and wrong for a question that is
rewritten every few seconds for as long as a young player keeps playing. `wrapLines()`
writes into the caller's fixed buffers, allocates nothing, and returns how many
lines the text *needed* -- which is what lets a panel say "wrap at font 2, and
if that wanted a fourth line, wrap it again at font 1" instead of discovering
the overflow on the panel. TFT_eSPI cuts an overlong string at the viewport
edge with no mark and mid-word, and `tools/gen_screens.py` cannot reproduce
that, so a label that overflows looks perfect in every mock-up.

**What is said of an answer has a layout of its own in Hindi**
(`TallNote.h`): in Space, Botany, Animals, Spanish and Human Body the answers stand
lower and closer together where `Lang::tall()`, because two lines of it are 34
rows and the strip had 18 (issue 436). A tall answer button stays 38 rows lying
down: Hindi wraps in it. Every other language, and every board in English,
keeps the rects above. Space, Botany and Animals take their whole layout from
one function, `KnowledgeLayout.h`, whose `static_assert`s hold it for both
canvases and both kinds of language: move a row there, never in one of them.

## A quiz that is a course

Math, Multiplication, Counting, Shape Arith, Fingers, Time, Number Line, Calendar, Color Mix, Shapes, Odd One Out, Money, Fractions, Percent, Roman, Pencil Math, Sorting, Memory, Cinnamon, Flags, State Flags, State Maps, US States, Space, Spanish, Botany, Human Body, Body Systems, Animals, GRE Words, Elements, Circuits, Word Search, Crossword, Trace, Cursive and Likho keep each player's level between visits and
deal every question of a level before any comes back. The pieces are
`../engine/Course.h` (`Course::Ladder`, `Course::QuestionDeck`) and, for each
game, a pure `<Game>Course.h` that knows its levels: how many questions each
has, how to make question number `item`, and which wrong answers a player at
that level actually gives. The game itself only wires the two together, in
three places. From `MathGame`:

```cpp
void MathGame::begin(AppContext& host) {
    score_ = 0;                                   // the visit's, not the level's
    ladder_.start(MathCourse::LEVEL_COUNT, host.courseLevel());
    startLevel();                                 // deck_.reset(poolSize(level)), recent_.reset()
    newQuestion();
}

void MathGame::newQuestion() {
    const uint8_t level = ladder_.level();
    if (MathCourse::numbered(level)) {            // levels 1-5: a few dozen questions each
        item_ = deck_.next(esp_random());
        MathCourse::makeNumbered(level, item_, question_);
    } else {                                      // levels 6-12: too many to number
        for (uint8_t tries = 0; tries < 20; ++tries) {
            MathCourse::makeDrawn(level, esp_random(), question_);
            if (!recent_.recentlyUsed(MathCourse::token(level, question_))) break;
        }
        recent_.remember(MathCourse::token(level, question_));
    }
    MathCourse::makeOptions(level, question_, esp_random());
}

// in update(), on the one press a question gets:
if (!right && MathCourse::numbered(ladder_.level())) {
    deck_.missed(item_);                          // before the ladder moves
}
const Course::Ladder::Step step = ladder_.answer(right);
if (step != Course::Ladder::Step::Up) right ? host.beepOk() : host.beepError();
if (step != Course::Ladder::Step::Stay) {         // climb()
    host.setCourseLevel(ladder_.level());
    startLevel();                                 // a new level is a new deck
    if (step == Course::Ladder::Step::Up) {
        announceNext_ = ladder_.level();          // "Level 4: Cross ten" in the strip
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(Sound::LevelUp);
    }
}
```

What each line is guarding against:

- **`courseLevel()` in `begin()` only.** Not in `resume()`: a game taken up
  again carries on with the ladder it has. And `begin()` is also New game on
  the *Carry on?* question, which starts the score again and must not start
  the level again.
- **`setCourseLevel()` only on Up or Down.** Storing every answer would be a
  flash write a question, and storing on the way out would write over a level
  the console set while the game was open.
- **`missed()` before `answer()`.** A step resets the deck, and an item number
  means something only on the level that dealt it.
- **One `answer()` per question.** Every screen in the family has one try; a
  game that offers a second must not let the second move the ladder.
- **The level's name, not a message about failing.** A step up names the new
  level in the strip over its first question (Counting, whose strip is under
  the picture, puts it on the question line and the question in the strip).
  A step down says nothing.
- **How far the next level is, on every one of them.** `LevelGoal.{h,cpp}`
  draws the ladder's meter as six dots -- a member `goal_` on the screen,
  `goal_.beside()`, `between()`, `row()` or `draw()` -- and
  `tools/check_game_libs.py` fails on a game that holds a `Course::Ladder`
  and never draws them. Five rules. The dots stand beside the level where
  the row has room, and what gives way is the streak or the best, never the
  level. Pass `justUp` while the answer that moved the level up is on show:
  the row is full then, though the ladder's meter is already 0. Call
  `goal_.forget()` after anything clears the dots' place, or they are not
  drawn again: between two answers only the dots that changed are painted.
  The words ("3 more to Level 2", `LevelGoal::words()` or `line()`) only
  where one answer is one step and the line has nothing better to say; a
  prompt that tells the player what to do stays. And fit is measured, in all
  five languages: `words()` takes the width and answers false where they do
  not fit whole, and the screen then says its own short line ("Tap the
  answer"); a row of dots is not cut short either, and at the highest level
  it is full where "Top level" does not fit.
- **The wrong options are the course header's job, and its test's.** Each
  `<Game>Course.h` builds them from the level's own mistakes -- the carry
  forgotten, the smaller digit taken from the larger, the neighbouring fact --
  places the answer at random among them, and its host test checks the answer
  is not given away by where it ranks among the four (Math's, by its last
  digit as well).
  Noise around the answer does both of those, which is what these games had.

## What Progress hears

A course says nothing: `Course::Ladder::answer()` notes the answer and its
level (`engine/Heard.h`), and the runtime puts it in the player's record. A
game with an ending and no ladder calls `Heard::finished(What)` once, in the
place its game ends -- `Won` or `Lost` when one person played the computer,
`Finished` for everything else. A game that asks another game's question calls
`Heard::answerOf(id, level, levels)` right before its own `answer()`. Nothing
under this folder but `ProgressApp` reads the record.

## Adding a game

The full checklist lives in the root `CLAUDE.md` under "Adding a game or an app": work through that, not this summary. It covers the docs, the screenshots and the verification steps, which is where things have actually been shipped broken. The code edits alone are:

1. In `../catalog/GameListings.cpp`, add the game's listing: one `AppMetadata` block under a `/* <index>: <GameFile> */` line and a `...AppMetadata()` accessor, a `LISTING()` line in `GameListings.h`. Never in the game's own `.cpp`: the catalogue is what every build lists, the game's code is what only some builds carry. Keep `id` stable; blurb must stay under ~46 chars. The listing also owns launcher icon, launcher index and default visibility, and last the game's own version: 1 for a new game, raised only when the game plays or looks so that a player would call it another version, never for a fix, with its row in `docs/GAME-VERSIONS.md` in the same commit (issue 191; `check_catalog.py` holds the two together). The splash and About show it; nothing sends it.
2. If the game records a score, declare one `AppScoreInfo` there too and point the listing at it; the game reads it as `...AppMetadata().score`.
2b. If it asks questions at levels, make it a course (above): the level from `courseLevel()`, never from the score.
2c. `GameInstances.h`: add the game's class to the arena's list, and in `../engine/AppRegistry.cpp` the one-line accessor, written `Seat<NewGame, GameBuild::has("<id>")>::in(games)` like its neighbours. That form is what lets a build leave the game's code out and still list it; no file here reads `GUME_GAMES_OUT`, and `python tools/game_libs.py` shows which files it takes to be the game's. `tools/check_game_libs.py` holds all three, and that a game with a level shows how far the next one is.
3. `../engine/AppRegistry.cpp`: add a `metadataCatalogApp(...AppMetadata(), instance)` line at the same playable position as the metadata launcher index. `tools/check_catalog.py` verifies the index, icon binding and `AppGame` subclass.
4. `../engine/AppRegistry.h`: update `PLAYABLE_APP_COUNT`.
5. **Look at its splash before it joins the others.** Every game opens on a splash the runtime draws from that metadata -- the icon doubled on its tile colour, the title, the subtitle -- so the game draws none, and the metadata has to stand being shown that large. Open it from its tile on the PC build, both orientations, small panel and large, and look. `tools/check_catalog.py` refuses an empty icon, title or subtitle, a subtitle with no full stop, and either too long to fit; the look is yours. Step 5b in the root `CLAUDE.md`.
6. **Its tests, in the same change, or it is not released** (step 16 in the root `CLAUDE.md`): a host test in `test/host/` of the game's pure logic -- the `...Course.h` or `...Rules.h` above is what it tests -- whose header names the game on a `// Covers: <id>` line before the first `#include`, and a play of it in `tools/walk_test.py` by keys and by touch, under `@plays("<id>", "keys")` and `@plays("<id>", "touch")`. `tools/check_game_tests.py` fails a game with neither; `tools/game_tests_baseline.json`, the games that came before the rule, may only shrink.

Then the part that gets forgotten: a README table row and gallery image, a `tools/gen_screens.py` render function, regenerated screens, a changelog entry, and `python tools/check_docs.py` clean. A game that launches correctly and is invisible in every document describing the product is not finished.

### If other agents are working in parallel

Do this on its own branch in its own worktree (`git worktree add ../GUme-<game-id> -b feat/<game-id>`) rather than in the shared checkout: see the root `CLAUDE.md`.

The registry line still lands in a shared file, so two agents adding games at once will still collide there. The dangerous case is not the visible conflict: it's that the local `AppMetadata::launcherIndex` is launcher-order data, so a merge that duplicates or skips an index compiles cleanly and launches the wrong game. Re-run `python tools/check_catalog.py` after any merge touching the registry or a game's metadata.

Pick an `id` that nobody else is likely to be using concurrently, and re-read the catalog right before appending: it may have grown since you last looked.

## Two-player games on nearby consoles

**Every game across consoles takes a join.** At the very top of its
`update()`, before anything else, it asks `host.nearbyTakeJoin(seat)` and on
a yes accepts that seat exactly as its lobby's Accept would -- `acceptInvite()`,
`accept()`, `startRemote(..., false)`, or for Ludo `openTable()` then
`sitAt()` -- whatever mode it opened in. That is what lets a player answer an
invitation from the notice on the launcher and land in the game with that
console, without finding it in a list. A new game across consoles adds the
same hook.

`AppContext`'s `nearby*` calls are a **service**, not a chess feature. A game
gets seats (who is in the room, with the owner's own label for each), an
invitation, a numbered turn each way, and an ending. It never gets the radio:
the surface is move-shaped, so a game can say "I played X to Y" and cannot say
"put these bytes on the air".

Two questions are answered by the service so that the next game cannot answer
them differently. **Who moves first** is a coin toss inside `nearbyInvite()` --
the console doing the asking must not also claim first move. **"I am stopping"**
is a reserved turn encoding the service owns, delivered as `NearbyTurn::ended`;
never invent a second one.

**An invitation names its game and its console, and stands until it is
answered.** A lobby accepts one only when `NearbySeat::forThisGame` is set --
otherwise a Sea Battle invitation answered from the Chess lobby is two
consoles playing different games at each other. And `NearbySeat::inviting` is
true only for an invitation aimed at THIS console: an invitation is a
broadcast, and a third console shown somebody else's could accept a game
nobody was offering it and sit in it for ever.

It used to leave the air after six seconds, like a poke. That left the console
that asked waiting in its lobby for an answer nobody could give any more, and
turned the other player's tap, a moment late, into a second invitation
crossing the first. It now stays up until the first turn replaces it,
`nearbyStop()` withdraws it, or another replaces it -- so **no game may time
an invitation, re-send one or give up on one**. The console that asked waits
until it is answered or the player takes it back. When two consoles ask each
other at the same moment, the one whose own tag (`nearbySelfId()`) compares
greater withdraws its invitation and accepts the other's; the one with the
smaller tag waits. No clock is involved, so the two cannot disagree.

**The lobby says who is there and what they are doing.** One row per console
in the room, re-read about once a second. First match wins:

| The seat says | The row reads | A press |
|---|---|---|
| `inviting && forThisGame` | "A4F2 invites you" (filled `success`) | accepts |
| `asking` | "A4F2 is asking B3C1" | nothing (Ludo: sits at that table) |
| `inGame`, `partner` set | "A4F2 is playing B3C1" | nothing |
| `inGame` | "Play A4F2 (in a game)" | invites |
| otherwise | "Play A4F2" | invites |

`inGame` is a move heard on that console's advertisement lately; a move does
not say which game it belongs to, so the row cannot either. `partner` is the
other console saying moves in the same session, when it is in the room too. A
console in a game whose partner cannot be seen may be waiting for THIS console
to come back to a game it has lost, which is why that row still invites: the
banner on their screen tells them somebody is asking. **A row that takes no
press is not drawn as a button** -- a fill and an outline of one rectangle is
what the d-pad's selector stops on -- and the press handler skips it. The
lobby repaints when any of those fields changes for any row, not only when a
console arrives or leaves.

**A game across consoles belongs to the console, and only End game ends it.**
The other console is playing *this console*, whoever is holding it. So:

- **Its state is saved in the console's slot** (`saveConsoleBlob()` /
  `loadConsoleBlob()` / `clearConsoleBlob()`), never in the player's. It
  survives a change of player, it is kept for Guest (whose own saves are
  dropped) through a power cut, and it never overwrites a player's own game
  against the computer -- that one stays in the player's slot (`saveBlob()`)
  and is there again when the nearby game is over.
- **Every game saves under its own key** (`chess_game`, `go_game`, `bg_game`,
  `sea_game`, `ludo_game`, `mnc_game`, `mosaic_game`, `mb_game`, `mpoly_game`).
  The first five used to save under `"game"`, so leaving a
  Chess game and then playing Ludo destroyed the Chess game. An old save is
  read from `"game"` once, if it validates as this game's and is not a nearby
  game, and never written there again.
- **Opening the game**, in this order: the instance still holds a nearby game
  from this boot -> keep it as it is, finished or not; else the console's
  slot holds one still in play -> restore it and say its turn again; else the
  player's own save, or the lobby. If the result is not a nearby game,
  `nearbyStop()`. And if it is a local or computer game while an invitation
  for this app is waiting for this console, show the lobby instead, without
  touching the save -- otherwise the banner sends a player to a screen with no
  way to say yes.
- **Leaving the screen**: save; a nearby game still in play keeps its turn on
  the air and does nothing else; one that is over calls `nearbyStopLater()`,
  which gives its last word a minute to be heard and then takes it down;
  anything else calls `nearbyStop()`.
- **Nothing else ends it.** Not leaving the screen, the console sleeping, the
  saver, Keep waiting, a change of player or another game being opened. Only
  End game pressed here, the other console's ending heard, the game finishing
  by its rules, or (Ludo) the host playing on without a console.
- **`nearbyStop()` is safe to call from anywhere in a game.** It withdraws
  this console's invitation and takes the turn down only if THIS app put it
  there, so one game's lobby cannot remove another game's kept move. The air
  still holds one turn: a second nearby game that says a turn replaces the
  first game's, and the first says it again when its screen comes back.
- **A new game takes its session number from `nearbyFreshSession()`**, never
  from the clock: it steps past every session this console still holds a turn
  for, so an old game's last move or ending cannot be read as the new game's.

**More than two seats is the same service.** Ludo reads every other console's
turn by tag, invites them one at a time (only one invitation is on the air at
once), and orders the table with `nearbySelfId()`. Who moves first there comes
from the table's seed rather than the coin toss -- a toss between two cannot
seat four -- and a console replaces its turn only once every other console has
acknowledged it. See the Ludo section below and `LudoRules.h`'s `Net`.

**A peer that stops talking pauses the game, and every game pauses the same
way.** The second way a two-player game ends never arrives as a message: a
flat battery, a young player walking into the next room, a console sat on. Until
5.11 every nearby game sat on "is thinking" for ever when that happened. The
service now measures the silence (`nearbyPeerSilentMs()`, `NearbySeat::silentMs`)
and `NearbyWatch` (`src/games/NearbyWatch.{h,cpp}`) turns it into four states
and one card, so the games cannot each decide what "too long" means:

- *Present* -- heard within `NearbyPlay::PEER_QUIET_MS` (15s: missing a
  few advertisements in a row is ordinary). Play on.
- *Away* -- heard, but saying no move in this game for
  `NearbyPlay::PEER_AWAY_MS` (20s, `nearbyPeerAwayMs()`): it lost the game,
  started another, or switched Nearby off. A console that only left the
  screen keeps its move on the air and stays Present. Same card, "Not in this
  game for 34s". Without it the only sign was a turn that never came, with a
  console that looked perfectly present.
- *Quiet* -- the game pauses. It cannot proceed anyway. The card over the
  board says who it is waiting for and for how long, with **Keep waiting**
  and **End game**. Keep waiting takes the card away and leaves the game
  paused with its own status line saying why; the card comes back once if
  the peer then goes Gone, because that is a new fact. Chess, Go and
  Backgammon then take a move, which waits on the air for the other console
  to come back; Sea Battle and Ludo keep the board still until it does --
  Ludo because a seat may not move until every console has acked the last
  ply, Sea Battle because a shot is only half a turn until it is answered.
  Each game's touch handler and its board stops agree on which.
- *Gone* -- the scanner has dropped the peer (`SIGHTING_TTL_MS`, 45s). Same
  card, "out of range". Waiting has no time limit: the game is saved after
  every move, so waiting costs nothing. A game with more than two seats can
  offer something here that a two-player game cannot: Ludo's host gets a
  third button, *Play without* (see the Ludo section).

The first fifteen seconds after `NearbyWatch::reset()` are a grace for a
peer not heard at all: a console just switched on, or a game just restored,
has not had a scan yet, and an "out of range" card on the first frame only
flashes up and goes. Quiet and Away are things actually heard and are never
graced.

Coming back needs nothing. A turn is state that stays on the air, so a
console that reappears in the same session re-hears the current move and
the game resumes where it stopped -- `NearbyWatch::resumed()` is one frame,
the game repaints whole (the card was over the board) and plays `Pop`. End
from the card is the same ending End game sends, so a console that does come
back goes to its lobby rather than to a board nobody is playing.

Every game hooks it the same way: `updatePause()` after the poll and the
republish (so a move that did arrive is applied before the silence is
measured) and before any tap (so a press through the card is never a move);
`drawPause()` at the end of BOTH render paths, with `pausePainted_` cleared
whenever anything under the card is repainted. Only a live remote game is
watched -- not the lobby, not an unanswered invitation (which has its own
"Asking..." and its own End), not a game the rules have finished. A new
nearby game does the same at the same places; do not invent a fifth state.
While the card is up only its buttons are stops for the d-pad's selector, and
the card itself is not one: `NearbyWatch` says so through `ui/Stops.h`.

**The board says when it takes a press.** The d-pad's selector finds its
stops in what is drawn, and a board stays drawn while the other player
thinks. So every frame a game with a board calls
`Ui::setBoardStops(boardRect, live)` (`src/ui/Stops.h`): *live* exactly when
a touch on the board would be acted on now, and not on the other console's
turn, while the computer thinks, while an invitation is unanswered, when the
game is over, or while an animation owns the board. The lobby calls
`Ui::clearBoardStops()`. It is two assignments, nothing is drawn for it, and
the runtime clears it on every screen change. *Live* also makes every square
a stop however few are left -- beside buttons the selector otherwise takes one
to three plain squares for something to look at, which left a Ludo endgame
with two tokens and a die unplayable from the keys. The second rectangle is
for a control that stands apart from the board and is live with it (Ludo's
die). **While the other side moves the board waits, not quiet**:
`Ui::setBoardStops(rect, Ui::boardNow(live, waits))`, with *waits* while the
computer thinks, the other console has the turn or a move is being shown
(issue 180). Its squares stay stops and the game takes no press on them, so
the ring stays where the player left it; a quiet board's stops went, the ring
fell to the nearest button, and the next OK pressed New or "1 player".
Mancala, Chess, Go, Backgammon, Ludo, Mirabble and Vepoly's hop say it; Sea
Battle and Mosaic stay live through the computer's turn, and Tic-Tac-Toe's
squares are always stops. Quiet is for a game that is over, a card over the
board and an invitation not answered. `check_ring_while_computer_plays()` in
`tools/walk_test.py` plays Mancala by keys and holds it.

**A game whose first control changes what is kept says what plays it.**
With keys the ring comes up on a screen's first control, and an OK too many
lands there. Where that is Level, a track, Reset, New or a letter set's tab,
the game names what plays it as it draws it, `Ui::setNextStop(tft, rect)`
with the renderer it draws through (issue 176): the first answer, the first
square, this console's first pit, the dot being traced. Name the same rect
for every question, so a new one leaves the ring where the player put it;
`check_ring_on_answers()` in `tools/walk_test.py` lists the games and the
controls the ring must not come up on, and a new game of that kind goes in
its `RING_NOT_ON`.

**A lobby, a result and a menu name one too** (issue 302): the row played
last or the game kept, Play again or New game, the button that opened the page
just closed. Never End game, Remove, Reset device or Forget. A result shares
its buttons with the game, so the drawing that names New game when it is over
clears the name when it is not (`Rect{0, 0, 0, 0}`), or a second result of the
same visit moves nothing.

Nothing about this transmits. It is derived from the ABSENCE of the beacon
that is already there, which is why it needed no payload change and no
agreement about what goes on the air.

**And the one case that can be anticipated is.** Your own battery dying is
the one silence you can see coming, so every nearby lobby's footer line
becomes "Battery low: a nearby game may not finish", in the warning colour,
when `AppContext::batteryLow()` says so -- the board's own
`BATTERY_LOW_PERCENT`, from the published snapshot, never the ADC. It
replaces the broadcast note rather than adding a line, because the lobbies
have one line to give. A new nearby lobby should do the same in the same
slot.

Who can use it:

- **Switching the radio on is admin-only** -- *Settings -> Nearby -> Beacon*,
  then *Nearby play*. That is a privacy decision and belongs to an administrator.
- **Playing is not.** Nothing in `NearbyPlay` or `ChessGame` checks the active
  profile, so once an administrator has switched it on, any player on the console can
  invite and be invited. Do not add a profile check to a play path; the gate is
  the switch.
- **A saved game against the computer, or pass-and-play, is per-profile**,
  because `saveBlob()` is transparently profile-scoped; Guest drops those
  writes, the same answer Guest gives to scores. **A game across consoles is
  the console's** and is kept for whoever picks the console up, Guest
  included -- see above.
- **Naming a peer stays admin-only.** It is a device-wide label, not a personal
  one, and it is what every screen then calls that console.

## Pencil Math

The written methods on squared paper. Four courses in one game -- adding,
taking away, times, dividing -- each on its own course **track**
(`courseLevel(track)` / `setCourseLevel(level, track)`, the op's number), so a
player can be on level 5 of one and level 2 of another. Split by the
modularity rule: `PencilMathSheet.h` (the sheet: rows, columns, fixed glyphs,
steps), `PencilMathAddSub.h` and `PencilMathMulDiv.h` (the methods), `PencilMathCourse.h`
(levels, the draw, the words), all pure and proved by
`test/host/pencil_math_course_test.cpp`; then `PencilMathLayout.h` (both orientations,
static_asserted), `PencilMathGame.cpp` (flow) and `PencilMathDraw.cpp` (pixels).

- **The screen knows no arithmetic.** A sum is a sheet of boxes plus a list of
  steps, each naming the box it fills, its digit, the boxes it is worked FROM
  (`focus`, lit while it is asked) and what writing it strikes through or
  marks. The test replays every sheet and checks that a step is only ever
  worked from boxes already on the paper -- which is the rule that puts every
  carry, borrow, placeholder and remainder BEFORE the box that uses it. Add a
  method by building its sheet, never by teaching the screen about it.
- **Every box of the method is checked, not only the answer.** A sum counts
  towards the ladder, and earns a star, only with no miss anywhere. Do not add
  a path that fills a carry for the player and still counts the sum.
- **Taught levels (1 to `DEMO_LEVELS`) work a sum first**, on a clock
  (`LOOK_MS`, `WRITE_MS`). A worked example never counts.
- **The box waiting for a digit blinks** (`BLINK_MS`): on its lit beat it is
  filled three quarters of the way to the accent with a caret along its foot
  (under the corner, for a division's carry). Without it, someone trying
  the game could not tell where the 5 of 9 + 6 went. It changes colour,
  never size, repaints that one box, and comes back lit on every new box and
  every wrong digit. Those two clocks are the only `millis()` in the game, and
  `resume()` moves both on.
- **A shorter number gets 0s in front** (`PencilMathSheet::PAD`, drawn as a
  muted 0): addition both numbers, subtraction the bottom, multiplication the
  top and the two lines being added. So no carry is ever written out in front
  as a special case -- the course test proves `CarryOut`/`MulCarryOut` are
  never built -- and a young player sees 0 + 0 + the carried 1.
- **Where a carry goes is shown as well as said**, through one "ghost" digit
  drawn in the warning colour. `showNext()` flashes the next step's carry in
  its box (or the leftover in the corner of a division's next digit), and
  only on a taught level, in a worked example or on Hint, since it shows the
  digit. `showArrival()` flashes a finished borrow's ten into its corner at
  every level, since it shows only what the player already did. Typing the
  1 of 14 where the 4 goes (`tensTyped_`) is explained, and on a taught level
  is not a miss.
- **Repaint is per box.** `drawCell()` paints one box whole and idempotently;
  the flow marks boxes with `touchStep()`. A digit repaints two or three boxes.
  The whole sheet is repainted for a new sum, a full render or a pivot.
- **The paper's colours are the theme's**: panel, outline for the squares,
  text, success for carries, warning for a digit written in after two misses,
  error for a wrong one, accent for the box being asked. There is no RGB565
  literal in the game.

## Chess and Sea Battle

Both were one `.cpp` each until they passed the size the modularity rule
allows, and both are now split the way Backgammon is: `ChessGame.cpp` (the
game's life, a fresh board, a tap on it), `ChessDraw.cpp` (geometry and every
pixel, the lobby's row geometry included), `ChessNet.cpp` (the lobby and the
poll that plays a nearby game) and `ChessSave.cpp`, over `ChessRules.h` /
`ChessRules.cpp` (move generation, check, the endings) and `ChessAi.cpp` (both
computer levels).

**Those last two are pure and must stay pure.** They are `namespace Ch`, they
include `<stdint.h>` and `<string.h>` and nothing else, and
`test/host/chess_rules_test.cpp` compiles them with a host g++ -- which is what
proves it, since the test will not build if an Arduino header ever leaks in.
That matters here more than the equivalent rule elsewhere, because
`ChessRules.cpp` carried a comment claiming purity for a long time while
including `ChessGame.h`, and therefore `Game.h`, `Ui.h` and TFT_eSPI. The
bodies were honest and the translation unit was not, and nothing could tell the
difference until something tried to build it off the device. A comment is not a
mechanism; the test is.

`ChessInternal.h` survives for the square helpers, but it now takes them from
`ChessRules.h` with four using-declarations rather than defining them --
deliberately four names rather than `using namespace Ch`, so a file has to say
what it is taking.

**The computer runs across frames, never on a task and never to completion in
one.** `ChessAi` splits its alpha-beta at the root: `stepSearch()` scores one
root move per call and the screen stops when the frame's microsecond budget is
spent, so a partial result can never be mistaken for a finished one. Easy is
one ply plus a recapture check. Both are deliberately weak -- a console that
beats a young player every time is a worse product than one they beat half
the time -- and both are deterministic in (position, seed), which is what makes
a bad move reportable rather than a story about one. Sea Battle
is `SeaBattleGame.cpp` (the fleet and a shot as well as the screen -- its
rules are eighty lines), `SeaBattleDraw.cpp`, `SeaBattleNet.cpp` and
`SeaBattleSave.cpp`. The split was by line range and nothing moved changed;
`ChessInternal.h` is for the Chess files and nobody else, like
`NearbyPlayState.h` in the engine.

## Ludo

Split on purpose: `LudoRules` (rules, the computer player and the table
protocol), `LudoGame.cpp` (flow and input), `LudoBoard.cpp` (the board),
`LudoPanel.cpp` (the side panel), `LudoLobby.cpp` (the seat picker, drawn and
answered, and the table lobby), `LudoTable.cpp` (play across consoles) and `LudoSave.cpp`. The
header comment in `LudoRules.h` states the rules as played; read it before
changing one, because several are decisions rather than the only reading of the
board game.

- **`LudoRules` is pure C++ and must stay that way.** No Arduino, no drawing,
  no `millis()`, no `random()`. Every function is a function of a flat `State`
  and a seed. That is what will let a second console compute the same game from
  the same inputs, and what lets the rules be tested off the device:
  `test/host/ludo_rules_test.cpp` builds against the real `LudoRules.cpp` with
  any host compiler (the command is at its top) and plays 3,000 seeded games
  checking invariants after every move. CI runs it with every other test in
  `test/host/` (`tools/run_host_tests.py`); run it yourself after touching a
  rule.
- **The dice are a function, not a generator.** Roll *k* of a game is
  `Ludo::die(seed, k)`. Nothing may draw a die any other way, and the computer
  player's tie-breaks come from a separately salted `mix()` of the same seed so
  that asking it for a move can never change what the die says next.
- **Legality has one definition: `Ludo::target()`.** `move()`, the highlights,
  the computer player and `tokenAt()` all ask it. Never test a move any other
  way, and never apply one without going through `move()`, which refuses an
  illegal one and changes nothing.
- **The phase is derived, never saved.** `enterTurn()` works out whether a
  seat must roll, is holding a roll, or is looking at a roll it cannot use,
  from the rules state alone. A restored game therefore cannot disagree with
  its own position -- and cannot grant a free reroll for putting the device
  down, because the roll it was holding is part of the state.
- **The screen draws `shown_`, not the state.** A move is applied to the rules
  at once and saved at once; the hopping token is `shown_` catching up a square
  at a time. Keep those two apart, or a Lock pressed mid-hop loses the move.
- **Repaint is per place.** 225 grid cells, 16 yard spots and the centre each
  have a dirty bit, and each is drawn by an idempotent function that paints its
  whole box. A move repaints two or three places. `markFullDirty()` is for
  entering the screen and starting a game, nothing else.
- **Computer seats are a seat kind, not a mode.** Any mix of Player and
  Computer, at least two seats and at least one Player. The computer's roll and
  its move are each delayed (`CPU_ROLL_MS`, `CPU_MOVE_MS`) so a young player can see
  what it did; without them a computer's whole turn is one frame.
- **Across consoles, every seat has one decider.** `ownsSeat()` is true for
  the person holding this console and, on the host, for the computer seats;
  every other seat is `remoteSeat()` and its turns come only off the air, in
  ply order, through `Ludo::Net::accept()` -- which checks them against the die
  this console computed, so nothing is applied that the rules did not allow.
  A seat this console owns publishes its ply the moment the roll is resolved
  (`publishPly()` from `doRoll()` or `startMove()`), and may only roll once
  `canPublish()` says everyone has the previous one. The test plays 600 tables
  of separate state copies and requires them identical after every roll.
- **One console stopping ends the table.** A seat nobody plays stops everyone,
  so End game sends the service's ending and every console at the table --
  the one that ended it included -- goes straight back to its lobby, where
  the others read "A4F2 ended the game" until they tap. The ender's word stays
  on the air until its screen closes or it starts another game, so a console
  that has not heard it yet still will.
- **A console that goes quiet pauses the whole table, and the host may play
  on without it.** The same `NearbyWatch` as the two-player games, over every
  chair but our own (`tickTable()`), because a seat that cannot ack the last
  ply stalls `canPublish()` for everyone anyway. Once a chair is *Gone* --
  not merely Quiet: fifteen seconds is a scan gap, forty-five is somebody who
  left -- the host's card carries a third button, *Play without X*. That
  makes the chair's seat a computer seat the host plays, and it has to be
  SAID, because every other console reads that seat's turns from the chair
  it came with: `Ludo::Net::takeoverFrom(seat)` is a numbered ply like a
  move, from 16..19 where nothing already on the air can be mistaken for
  it, published once the remaining chairs have acked the last ply
  (`pendingDrop_` until then, and until then the seat is nobody's, so no
  move for it can get ahead of the word). Only the host's takeover counts.
  A guest that hears its own seat taken goes back to its lobby, told
  "<host> played on without you" -- there is no way back into a seat a
  computer now holds. `droppedChairs_` is saved with the game; a chosen
  but unsaid takeover is not. No payload change and no new flag: it is a
  new meaning for the field the moves already use.
- **Whose turn it is blinks; nothing else does.** A dot beside that seat's row
  in the panel, and -- on the console whose person must roll -- the die's
  frame. Both change colour on one 400ms clock (`blinkPhase()`), never size,
  and each repaints only itself: the dot is its own column in the row, and
  the seat list is not repainted for a new turn at all, only when a place is
  decided. A remote seat's turn reads "Waiting for" and that seat's token.

## Backgammon

Split like Ludo: `BackgammonRules` (the rules) and `BackgammonAi.cpp` (the
computer, declared in the same header), both pure and host-tested by
`test/host/backgammon_rules_test.cpp`; `BackgammonGame.cpp` (flow and input),
`BackgammonDraw.cpp`, `BackgammonNet.cpp` (the lobby and the nearby game) and
`BackgammonSave.cpp`. `BackgammonRules.h` states the rules as played.

- **Legality has one definition: `Bg::legalMoves()`.** A move is legal only if
  the rest of the dice can still reach the most that can be used, and with two
  different dice of which only one can be played, it must be the higher if
  that one can be. The highlights, the computer, `findMove()` and every move
  from another console go through it. The test compares it with a brute-force
  search over every move order on thousands of positions from real games.
- **Doubles are searched in a canonical order** (each source no further from
  home than the last). It reaches every final position the full search does,
  which the same brute-force comparison proves, and cuts the worst case from
  tens of thousands of nodes to a few thousand.
- **The dice are a function of the seed**, as in Ludo. Locally the seed comes
  from `Entropy`; across consoles from `Bg::tableSeed()`. Roll is still a tap:
  it reveals a number that was fixed, which is all a physical die does too.
- **Done is part of the turn.** It makes Undo usable for the last move, it is
  when the device is passed, and in a nearby game it is when the turn goes on
  the air -- a move taken back before Done was never transmitted.
- **The computer's moves are checked before they are played.** Its search has
  a node ceiling so no position can hold the frame; the game re-validates each
  planned move with `findMove()` and falls back to the first legal one, so a
  cut-short search plays a weaker move, never an illegal one.
- **Repaint is per place**: 24 points, the bar and the tray, each an
  idempotent draw of its whole box, plus four panel parts each redrawn only
  when what it shows changed. A move repaints two or three places.
- **Nearby play is the lobby's third way to play**, beside Two players and
  Play the computer: consoles in the room are listed, an invitation to
  Backgammon reads "A4F2 invites you", and one to another game does not. Colour
  comes from the invitation's coin toss, who moves first from the opening roll.
  Either side ending the game sends both back to the lobby.

## Go

Split like Backgammon: `GoRules` (the rules, scoring and the wire encoding)
and `GoAi.cpp` (both computer levels and the dead-stone estimate, declared
in the same header), both pure and host-tested by
`test/host/go_rules_test.cpp`; `GoGame.cpp` (flow and input), `GoLayout.cpp`
(every rectangle), `GoDraw.cpp` (the board, the result card, render),
`GoPanel.cpp` (the side panel), all three over the constants and colours in
`GoDrawArt.h`; `GoLobby.cpp` (the lobby, drawn and answered), `GoNet.cpp`
(invitations and the nearby game) and `GoSave.cpp`. `GoRules.h` states the
rules as played.

- **Legality has one definition: `Go::legal()`**, and one way to change the
  board: `Go::play()`, which refuses an illegal move and changes nothing.
  The ghost, the computer, and every move off the air go through them.
  Simple ko, not superko; suicide illegal; a capture is never suicide.
- **Five rule sets are one enum**, chosen in the lobby and fixed for the
  game. Capture 1/3/5 forbid passing (`legal(PASS)` is false), so the Pass
  button greys and the computer plays its least bad move rather than
  passing. Territory sets `over` on the second pass with `winner` still
  EMPTY: the marking phase decides, through `score(dead)`.
- **The computer never fills its own eye while it has another move** --
  under a Capture rule set, with no pass, eyes can be all that is left, and
  then it must fill one. `fillsOwnEye()` is the one veto in the move
  generator and in the random playouts, because a playout
  that fills its own eyes kills its own groups and judges every position
  wrong. Easy is `chooseEasy()`, now. Medium is `beginSearch()` then
  `stepSearch()` with a microsecond budget each frame (`CPU_SLICE_US`)
  until `bestMove()`; the `Search` is a fixed 2.6 KB member. The dead-stone
  opinion under Territory is `playoutOwnership()` two per frame from
  `updateMarking()`, so neither ever costs a frame.
- **Two taps place a stone.** `tapBoard()` sets a ghost on the nearest point
  (`pointAt()` never answers "nowhere" on the board); the same point tapped
  again, or Place on 19x19, plays it. The ghost follows a held finger. Do
  not add a one-tap path: a misplaced stone is for ever.
- **Repaint is per point.** `dirty_` is a bit per point, `markChanged()`
  compares the board before and after a move, and `repaintPoint()` paints
  one cell whole -- wood, the grid through it clipped to the outer lines, a
  star, the stone, the marker, the ghost, a dead cross, a territory mark.
  The panel is four parts with stale flags. `markFullDirty()` is for entering
  the screen, a new game, Undo, the marking phase (territory can change
  across the board on one toggle) and the result card. The 19x19 magnifier
  is the info box and redraws whenever a point does.
- **19x19 is a compile-time fact about the panel**, `SCREEN_WIDTH >= 480`,
  read once as `BIG_BOARD_AVAILABLE`. Playable games always draw a 320x240
  canvas and get their touch scaled to it, so the 4-inch board buys pixels,
  not coordinates; the magnifier is what makes ten logical pixels a target.
  On a small board the Board chip does not exist rather than being refused.
- **On the air, a Go turn is an eleven-bit word** across the service's two
  six-bit fields (`Go::Net`): two bits of kind -- stone, pass, dead-group
  toggle, accept -- and nine of point. `to` carries a fixed high bit so the
  presence word cannot decode, and the reserved ending decodes to a point
  off every board; both static_assert'd. The marking phase is the one place
  both sides speak out of turn: toggles apply as they arrive from either
  side, any toggle unagrees both, and the game is scored when both have
  accepted. Undo and Resume do not exist across consoles.
- **Board size does not travel.** An invitation cannot carry it, so each
  console plays the size its own chip says; a 19x19 console meeting a 9x9
  one is refused by move validation rather than merged. The lobby only
  offers 19x19 where it can be played, which is one board, so in practice
  the question does not arise; if a second big board is ever supported, the
  size needs to go on the air, and that is a change to what is transmitted.
- **Saved packed**: two bits a point, so 19x19 is a hundred bytes. Undo is
  not saved. The lobby's chips are, and come back whatever else does.

## Circuits

The one course where the answer is built, not picked. `CircuitSim.h` works a
circuit out and `CircuitsCourse.h` holds the levels, the puzzles and what is
said about a circuit that was powered; both are pure, and
`test/host/circuits_course_test.cpp` builds EVERY circuit a player can make
from each puzzle's tray and requires a verdict whose line fits the screen.
`CircuitsGame.cpp` is the flow, `CircuitsDraw.cpp` every pixel, and
`CircuitsLayout.h` the one set of rectangles both read.

- **A circuit is judged by working it out, never by comparing it with the
  answer.** `Circuit::solve()` is nodal analysis over a 4x3 lattice: every
  part a conductance, a cell a source with a tiny resistance of its own, one
  linear system. So any design that does the job is right, and the same code
  answers level 1 (is there a loop?) and level 12 (amps through two resistors
  side by side). The answer a puzzle carries is only what is shown after
  three failed tries, and what the test proves is reachable.
- **A puzzle is a picture.** Five strings of seven characters, read by
  `make()`; the key is at the top of `CircuitsCourse.h`. Each is dealt four
  ways round (mirrored), and a mirror turns a cell round with its edge.
- **Power is the answer, and only the first one moves the ladder.** The
  player may switch on as often as they like; `tried_` keeps the second and
  later tries from calling `Ladder::answer()`.
- **A goal that mentions a switch is judged both ways**, every switch closed
  and every switch open, and the screen shows both, alternating, while the
  result is up.
- **The units are chosen to be read.** A cell is 3 V and a bulb 3 ohms, so a
  bulb is bright at 1 A; over 1.25 A it burns out. Change one and the puzzles
  of levels 8 and 10 have to be worked again -- the test will say which.
- **`drawEdge()` paints the whole box of its part and both leads**, so a part
  placed, the power going on and the switches moving are each a repaint of
  the edges whose `edgeCode()` changed and nothing else. Only a new puzzle
  clears the board's area. A new part needs a case in `drawPart()` that
  stays inside `REACH` along and `HALF_ACROSS` across.

## Crossword

A small crossword, made fresh for each puzzle. `CrosswordCourse.h` holds the
eight levels, the words with their clues and the generator, and is pure: a
puzzle is a function of (level, seed), and `test/host/crossword_course_test.cpp`
builds 24,000 of them. `CrosswordGame.cpp` is the flow and the input,
`CrosswordDraw.cpp` every pixel. Landscape only.

- **The player chooses letters, never types them.** The chosen word's
  letters are dealt as tiles under the grid, shuffled, with a few that are
  not in it from level 4 on (`Level::extras`); a tile puts its letter in the
  next empty square, Back takes the last one out. A keyboard on this panel
  is too small for the players this is for, and choosing among a few
  letters is the spelling worth practising.
- **A puzzle is fair or it is not dealt.** Every word crosses one already
  down at a shared letter; nothing touches a word's ends; no new letter sits
  beside another, so every run of two or more letters across or down is one
  of the puzzle's words; and the whole fits `MAX_ROWS` x `MAX_COLS`. A word
  that cannot cross is put back for another (`WORD_TRIES`), so a puzzle is
  built a word at a time. The test checks every one of those, and that the
  words are all joined.
- **A clue is a sentence a parent would say**, a capital to a full stop, at
  most `CLUE_MAX` characters so it wraps to three lines of font 2 in its box.
  Add a word only with a clue a young player can answer; the test holds the
  length, the stop and that no word appears twice.
- **A word is checked when its last square is filled.** Right, its squares
  lock green, as does any word across it now complete, and the next word
  still to do is chosen. Wrong, it shows red for `WRONG_MS` and its letters
  go back to the tiles. **Hint** locks the first open square's letter.
- **One answer per puzzle.** Finished with at most `SLIPS_ALLOWED` slips -- a
  wrong word or a Hint -- it moves the ladder up; otherwise down.
- **Every square and every tile is a stop**, a fill and an outline of one
  box with its letter over it, and the clue box is one too: pressing it
  moves to the next word, which is how the d-pad's selector reaches a word
  whose squares all cross others. `repaintUnderRing()` puts the letter back.
- **Only a new puzzle clears the screen.** A tile placed, a word chosen,
  checked or hinted repaints the squares whose look or letter changed
  (`drawnLook_`, `drawnChar_`), the tiles that changed, and the clue.

## Word Search

Find every word hidden in a grid. `WordSearchCourse.h` holds the eight
levels, the word list and the generator, and is pure: a puzzle is a function
of (level, seed), and `test/host/word_search_course_test.cpp` builds 24,000
of them. `WordSearchGame.cpp` is the flow and the input, `WordSearchDraw.cpp`
every pixel but the found words' pictures: `WordSearchPictures.cpp` scratches
those free in the word's own boxes, from bytes in `WordPictures.h`'s format.

- **A word is marked by its two ends, and either way of marking them works.**
  A drag from one end to the other, or taps. The second is not a
  convenience: the d-pad's selector presses by tapping, so without it a
  console with keys could not play at all. A tap holds a start; each later
  tap in a straight line from it moves the other end there, and the line is
  judged only once it is a word -- R, E, D finds RED, and so does R then D
  (`WordSearch::tapStep()`, host-tested). A line of taps that is not a word
  yet is held, not a slip; it used to be judged at the second tap, so a
  player tapping letter by letter was told R-E was wrong. A tap off the line
  starts again there; a tap on either end lets go. A drag is judged where
  the finger lifts, as always.
- **A puzzle is fair or it is not dealt.** Each word reads exactly once in
  the finished grid, in any of the eight directions -- which is why the list
  has no palindrome and no two chosen words sit inside each other -- and the
  filler letters never spell anything on `BLOCKED`, forwards or back. A word
  added to the list must not contain a blocked string either way round; the
  test says which, as it did for SHEEP.
- **Two players are a mode, and the rules of it are `WordSearchTurns.h`'s.**
  Every visit asks how to play (`WordSearchStart.cpp`: `Ui::ModeCard`s, and
  the pictures on them; the way that player chose last, blob `way`, has the
  frame). Two take turns over `WORDS_FOR_TWO`
  (four) words on the opener's level grid; `WordSearchTwo.cpp` is the flow and
  `WordSearchTwoDraw.cpp` what only they see, over the rectangles in
  `WordSearchLayout.h` that both modes share. Six things are load-bearing:
  - A line is judged by `WordSearch::judge()` alone. Exactly a word is its
    finder's; a word with letters over on either end is the other player's;
    no word is nobody's. The turn passes after each. Under three letters,
    crooked or already found is a slip, and the turn stays.
  - **Taps never find a word by themselves here** (`twoTap()`, not
    `tapStep()`): finding it the moment the line is one would make a letter
    too many impossible, and tell a player when to stop. The last letter
    pressed again, or Check, judges it; a drag is judged `LIFT_GRACE_MS`
    after the finger lifts, so a touch that drops out costs nobody a turn.
  - A given word is finished, in the other player's mark. So every word ends
    as somebody's, and Hint, which costs the turn, always lets a stuck pair
    finish.
  - A player is a shape as well as a colour everywhere -- a disc, a square --
    and player 2's colour is `secondColour()`'s, because some themes' accent
    and warning are nearly one colour (`word_search_turns_test.cpp` measures
    every theme).
  - Nothing in it moves the ladder, the kept level or the best score.
  - Leaving mid-puzzle asks Carry on?, and a line half dragged is let go, not
    judged. The choice and the result keep nothing.
- **No list is a mode of its own, with a level of its own**
  (`WordSearchNoList.h`, pure, `word_search_no_list_test.cpp`;
  `WordSearchNoList.cpp` the rest). The grids are the levels' own; what is in
  them is not said. Five things are load-bearing:
  - **A real word is never refused.** Three letters or more, hidden there or
    not, checked against Mirabble's list: a player who can see PLAN in PLANT
    is right. A line reads the way it was marked, then the other way.
  - A line is made as two players make one (`updateLine()`): taps are judged
    by Check, because CAR found on the way to CARROT would stop the longer
    word.
  - The course asks about the hidden words alone -- all but
    `MISSED_ALLOWED` is right -- and is track 1 (`NO_LIST_TRACK`), so
    `level wordsearch:1` on the serial console. Done with nothing found is
    not an answer.
  - **How many are hidden is said from the start** (issue 189): "1 of 3", and
    a line for each. They are all alike and fill in the order the words are
    found (`wordOnLine()`), so an empty one tells nothing about its word. A
    word nobody hid fills none: it is a "+1" beside the count, and is
    written under the lines where a row is left. At the end the missed ones
    are written on theirs and light in the grid, and stay until Next. The
    level's block and the words' have a rule between them, or "6 to go" is
    read as words: lying down it is the dots alone (`layoutForNoList()`).
  - It moves no best score.
- **How far the next level is, is on the screen** (`drawGoal()`): a dot for
  each right puzzle a level takes, full for each in hand, and the number to
  go. The meter can be below nothing after bad puzzles, so the number can be
  more than the dots. At the top level there is none, and its room is the
  eighth word's.
- **One answer per puzzle**, for one player. Found with at most `SLIPS_ALLOWED` slips -- a
  line that is not a word, or a Hint -- it moves the ladder up; otherwise
  down. Words found along the way are not answers.
- **Every cell is a stop**, a fill and an outline of one box with the letter
  over it, and `Ui::setBoardStops()` makes all of them stops while the
  puzzle is live. `repaintUnderRing()` puts the letter back.
- **Only a new puzzle clears the grid.** A found word, a line being dragged,
  a red line or a hint repaints the cells whose look changed (`drawnLook_`).
- **A found word is scratched free to show what it names, a picture to a
  box** (issue 183): LEG is three legs. The word turns green, then box after
  box in the order it is read the letter is rubbed away in five slanting
  strokes; all out -- drawn, not due, on frames too slow for a stroke each --
  the pictures stay for `ENJOY_MS` and the green letters
  come back, because another word may cross them. When each stroke is due and
  which pixels it takes is `WordSearchScratch.h`, pure. Every word has its
  own drawing: `word_search_pictures_test.cpp` fails on a word with none, so a
  word added to `WORDS` is drawn in the same commit. Eight things are
  load-bearing:
  - **Only the word's own boxes are painted, and each pixel of one goes from
    letter to picture once.** The letters come back as any cell does, by
    its look (`Stale`), so a box two words share has the colour it has by
    then.
  - **A frame draws one stroke and no more** (`Scratched::next()`), whatever
    it has to catch up with: after a grid painted afresh, or the selector's
    ring lifted off a box, the boxes wait their turn as green letters. The
    picture is read out of its bytes once a word (`WordPictures::Drawing`, a
    member, about 2 KB of the games' arena), a shape is asked only about the
    pixels its box reaches, and a root is taken only beside an edge. The
    host test counts all three in every path and holds them to a limit.
  - **One press ends it.** On one of the word's own boxes that is all the
    press does; anywhere else it is also the press it is, so a fast player
    goes straight on. For two, the turn has passed by then.
  - **A picture is bytes, not code and not an image** (`WordPictures.h`): a
    few shapes in a 100 x 100 box, about 112 bytes. The drawings are in
    `WordPicturesAnimals.h`, `...Food.h`, `...Things.h` and `...Sky.h`, and
    `WordPictureTable.h` says which word each is.
  - **A box is 18 pixels at its smallest, so a picture is worked out, never
    drawn small**: `Drawing::row()` gives each pixel its share of every
    shape that covers part of it, a row at a time.
    Hard-edged circles and triangles at that size are not a crab. It goes to
    the panel's own pixels through `Renderer::drawFineRow()`, so the canvas
    stretching it does not blur it and a television gets a smooth one.
  - **`MORE` is where a small box stops**: the sparkle over GOLD, the snow
    round the snowman. A word with none of it is drawn whole at every size.
    `python tools/word_pictures.py` draws the sheets: **look at a new one at
    the smallest box, on a dark and a light theme.**
  - **The thing keeps its own colours in every theme, and every shape has
    the theme's ink round it**, which is what keeps a white swan on a white
    theme and a black bat on a black one.
  - **One press brings every picture out, the next brings the letters back**;
    neither reaches the grid. The cells stay stops the while, or the
    selector would go to the nearest control left and an OK too many would
    be Hint. A finished puzzle, and a turn for two, wait for the pictures.

## Mancala

`MancalaRules` (the rules and the computer, pure, host-tested by
`test/host/mancala_rules_test.cpp`) under one screen in three files:
`MancalaGame.cpp` (modes, a move, sowing, the computer), `MancalaDraw.cpp`
(every pixel, the lobby included) and `MancalaNet.cpp` (the lobby, the
nearby game and its save), over `MancalaLayout.h` (every rectangle and
colour). Against the computer, two players passing one console, or another
console in the room. The mode button cycles 1 player, 2 players and Nearby;
in a nearby game it is not a button, and End -- asked twice -- is the way out.

- **Across consoles each console draws itself at the bottom.** The board is
  symmetric under a half turn, so the other console's pit p is our slot 7+p
  and nothing else is translated. A move on the air is the pit from the
  mover's side, `from` 0..5 and `to` the same with bit 5 set, so that no
  move reads as the service's ending (`docs/BLE_BEACON_SPEC.md`).
- **Plies number every move, by either console.** A seed in the mover's own
  store is another move by the same side, so a count of only our own moves
  could not tell an extra turn from a move we never heard. A console sows its
  next move only once the other has acknowledged its last -- the air holds
  one turn -- and the board is not a stop for the d-pad until it has. A move
  off the air is played only if it is the next ply, the other side's turn
  here, and legal in our position.
- **The other console is sown live.** Its move arrives as a pit and is sown
  here a seed at a time, exactly as ours is, while the other console sows the
  same seeds; the poll waits while a move is being sown.
- **The nearby game is the console's** (`mnc_game` in its slot), restored by
  `begin()` and said again on the air. Everything else in the nearby rules
  above holds as written: the lobby rows, the crossed invitation settled by
  tag, the pause card from `NearbyWatch`, the low-battery footnote, and a
  finished game's last word left a minute with `nearbyStopLater()`.

- **A move is sown a seed at a time, and the rules say so.**
  `startSow()` / `stepSow()` / `finishSow()` are the move in pieces, and
  `play()` is the same move whole, for the search and the test; the test
  plays thousands of games both ways and requires them identical. The screen
  never works out where a seed goes itself.
- **The computer runs in one call, and that is measured, not hoped.** Hard
  is a depth-5 alpha-beta with a 6,000-node ceiling; the test records the
  worst search over hundreds of games (2,708 positions when written), a few
  milliseconds on the ESP32. Easy looks at its own move only and plays at
  random one move in three -- a computer a young player can beat by planning.
- **Repaint is per slot.** Each pit and store is one idempotent paint of its
  whole box, halo included, keyed on its seed count and its *look* (the gold
  ring on the pit last sown from, the cyan ring on the slot the latest seed
  fell into, the gold name on the store whose owner is to move). A seed
  landing repaints two slots and the message strip.
- **The board is art, fixed in every theme**, like Go's wood: the walnut
  tray, the hollows and the beads do not take the palette, and neither does
  the ink on the wood, which is chosen against it. Only the buttons and the
  tally above the tray are themed.
- **Only the rows a person plays are stops.** A pressable pit is a fill and
  an outline of one rectangle; the computer's pits and both stores are drawn
  as two fills, which looks the same and is not a stop. Every halo starts
  with a plain fill a pixel wider than its ring for the same reason. The
  geometry's `static_assert`s keep every halo off its neighbours: they
  caught the stores overlapping the end pits by a pixel the first time.
## Mosaic

Split like Backgammon: `MosaicRules` (the rules, the computer and the wire
encoding) is pure and host-tested by `test/host/mosaic_rules_test.cpp`;
`MosaicGame.cpp` (flow, timers, touch), `MosaicDraw.cpp` (the table),
`MosaicScreens.cpp` (the lobby, How to play, the result card),
`MosaicNet.cpp` (the lobby's consoles and the nearby game) and
`MosaicSave.cpp`, all over `MosaicArt.h`, which is every rectangle and the
five tile hues. `MosaicRules.h` states the rules as played.

- **Legality has one definition: `Mo::refusal()`, through `Mo::legal()`**, and
  one way to change the table: `Mo::play()`, which refuses an illegal move and
  changes nothing. The row highlights, the computer, every refusal message and
  every move off the air go through them.
- **Every random choice is `State::rng`.** Locally the seed is `Entropy`;
  across consoles `Mo::tableSeed()`, so both deal the same plates. The test
  plays hundreds of seeded matches on two separate states fed the same moves through the wire
  encoding and requires them byte-identical after every move.
- **The tile hues are fixed, and each has a motif** -- a diamond, a sun, a
  cross, a ring, four dots -- so the tiles can be told apart without the hue.
  Everything else on the table is a theme role. Do not theme the hues: they
  are the game, as Cinnamon's pads are.
- **Repaint is per region**: five plates, the middle, the large board's
  header, rows, wall and floor, the small board, the status box -- twelve
  bits in `regions_`, each an idempotent draw that clears its own box from
  `MosaicArt.h`. A move repaints three or four. `markFullDirty()` is for the
  lobby, How to play, a new game and the result card.
- **What a tap will do is drawn before it is done.** A take is ringed on its
  plate; every row that can hold it is outlined, with the tiles shown faded
  in the slots they would fill. Only the rows, the floor, plate tiles and the
  middle's chips are stops; the wall, the small board, the hero picture and
  the middle's table are not.
- **The computer and the other console are shown at one pace**: the take
  ringed for `CPU_SHOW_MS` / `REMOTE_SHOW_MS`, then the move. A move heard
  from the other console counts as played (`applied_`) only when it lands, so
  a screen left while it was being shown hears it again rather than losing it.
- **The end of a round is watched a row at a time** (`tilingStep()`), and is
  safe to run again from a saved state: a row already on the wall is empty and
  a floor already charged is empty, so a restored game restarts it.
- **Nearby is the lobby's third way to play**, as in Backgammon: rows for the
  consoles in the room, the invitation's coin toss deciding which console
  starts the first round, the outbox holding a second move until the first is
  acked, `NearbyWatch` over the table, End game in the status box (asked
  twice), and the game in the console's slot under `mosaic_game`. A game on
  one console is not saved; the runtime keeps it, and *Carry on?* asks.
## Mirabble

A crossword game with letter tiles, split like Backgammon: `MirabbleRules`
(the rules, the computer's search and the wire encoding) over the generated
word table, both pure and host-tested by `test/host/mirabble_rules_test.cpp`;
`MirabbleGame.cpp` (flow and input), `MirabbleDraw.cpp`, `MirabbleNet.cpp`
(the lobby and the nearby game) and `MirabbleSave.cpp`. `MirabbleRules.h`
states the rules as played. The board, its bonus squares and the tile set
are Braino's own, not any published game's.

- **Legality has one definition: `Mb::evaluate()`**, and one way to change
  the game: `Mb::apply()` / `Mb::swap()`, which refuse and change nothing.
  The live score on Play, the computer and every turn off the air go through
  them. Tiles laid but not played are `pending_`, never in `st_`: the rack in
  the rules' state still holds them, which is why a restored game simply has
  them back on the rack.
- **The word list is ENABLE, and it is a helper, not a referee.** Every word
  of two to eight letters in the public-domain ENABLE list, unfiltered --
  80,368 words, front-coded into 183 KB of bits plus a 10 KB bucket index
  (`tools/third_party/wordlist/`, packed by `tools/gen_mirabble_words.py`;
  change the list or the script and regenerate, never the table). The owner
  chose it on 2026-12-01 in place of a 1,800-word hand-written list that did
  not know CLUE, GLUE, TRUE or SUE; it replaced a rule here that said never
  to import one, so the computer can now play any word on it. Never put a
  tournament list (TWL, Collins) here: they are copyrighted. A word not on it
  is still legal: the news line names it ("SUEZ not a word") and Play asks
  "Play it anyway?" once, so a slip is not played by accident; the other
  console never consults the list. The computer plays only list words.
- **The computer reads the list in order and filters before it places.**
  `WordCursor` walks the packed table without going back to the index, and
  `tryWord()` drops a word before trying a square unless the rack plus the
  letters already on the board can make it with at least one tile from the
  rack. That filter is what keeps eighty thousand words inside the think
  time: about 12 ms a search on a PC, which `mirabble_rules_test` prints.
- **The computer has three levels, and the player picks one in the lobby.**
  A Level chip beside *Play the computer* cycles Easy, Medium and Hard and is
  kept under its own key (`mb_level`), not in the saved game, so the saved
  game's layout did not change. `Mb::Level` is passed to `beginSearch()`;
  **Easy never reads the whole list**: it plays from its own ~1,150 everyday
  words of up to five letters (`MirabbleEasyWordTable.cpp`, written by hand
  in `tools/gen_mirabble_easy_words.py` and each checked against ENABLE),
  rejects any play whose words -- cross-words too -- are not all on it
  (`allEasy()`), reads half of it each turn and prefers the best play at or
  under `EASY_AIM` (8). The players are as young as three: a computer that
  plays QI and ZA at them is a dictionary, not an opponent, however low its
  score. Add a word to Easy's list only if a parent would read it aloud
  without a pause. Medium two thirds, up to seven letters,
  under `MEDIUM_AIM`; Hard reads everything and plays the best. An aim is a
  preference, not a wall: with nothing under it, the lowest play over it.
  `mirabble_rules_test` checks that each level scores less than the next on
  the same positions and that Hard beats both over whole games, and prints
  the averages -- look at them after changing an aim.
- **A refused play says which rule.** `faultText()` names it in sixteen
  characters -- the news strip is 106 px -- and an unknown word names the
  word, so a crossing word the player did not mean is not a mystery.
- **The computer runs across frames.** `stepSearch()` tries words until the
  frame's `CPU_SLICE_US` is spent. Four turns in a row without a word,
  by either side, end the game -- without that, two racks that can make
  nothing swap for ever, which the host test caught.
- **Two on one console hide the rack between turns** (`Phase::Handover`): the
  rack area is one "Show tiles" button until the next player taps it. Saved
  as Handover, so a game reopened never shows the other player's tiles.
- **Repaint is per square**: 121 dirty bits, each square an idempotent draw
  of the square, its bonus mark and any tile. Their tiles arriving over the
  air appear one square at a time, in the "theirs" colour, before the turn is
  played; the last turn by the other side stays in that colour until the
  next. The panel is four parts behind hashes. The result card is drawn once,
  over the board, and is fills only so it is not a stop.
- **On the air** it is one ply per tile plus one to finish (`Mb::Net`): see
  the root `CLAUDE.md` and `docs/BLE_BEACON_SPEC.md`. The racks never travel;
  both consoles deal from `Mb::Net::tableSeed()`.
## Vepoly

It was MicroPoly until it was renamed before release, and its files,
classes and id (`micropoly`) keep that name: the id keys every player's
saved game, level and visibility, so changing it would reset them all.
Only what a player sees says Vepoly -- the title, the banner on the board
and the lobby's Start button.

Split like Backgammon: `MicroPolyRules` (the rules, the Lucky deck, the
computer and the wire encoding), pure and host-tested by
`test/host/micropoly_rules_test.cpp`; `MicroPolyDeal` (how a computer
weighs and haggles over a deal), pure and host-tested by
`test/host/micropoly_deal_test.cpp`; `MicroPolyGame.cpp` (flow, input, the
computer's pacing, the hop), `MicroPolyDraw.cpp`, `MicroPolyNet.cpp` (the
lobby and the nearby game), `MicroPolySave.cpp` and `MicroPolyTrade.cpp` (the
deal sheet). `MicroPolyRules.h` states
the rules as played. Every square, street name and card is Vepoly's own:
keep it that way, and do not borrow another game's names or art.

- **Legality has one definition: `Mp::legal()`**, and one way to change the
  game: `Mp::apply()`, which refuses an illegal choice and changes nothing.
  The buttons, the computer and every choice from the air go through them.
- **The dice and the Lucky deck are functions of the seed**, as in Ludo, so
  a turn on the air is only the CHOICE a player made -- Roll, Pay the fine,
  Buy, Pass, Build (with its street) or End. Money, cards and where a token
  lands are worked out on each console. The test plays a twin game fed
  through the wire encoding and requires it identical after every choice.
- **The bank lends on a street.** Borrow (`Act::Mortgage`) pays half its
  price; Repay (`Act::Unmortgage`) costs that and `MORTGAGE_INTEREST` percent
  more. A street with a loan collects no rent, its colour cannot be built
  on, and no street with a house on its colour can be borrowed on. The
  computer repays when it is well off and never borrows for itself.
- **Debt is settled by the bank, the same way on every console**: houses
  sold first at half their cost, then a loan on each street, cheapest first;
  a player who still cannot pay is out and their money goes to whoever they
  owed. Streets stay the player's until then -- the bank used to sell them.
- **Nobody goes out while the bank could still lend.** Computer or person,
  a debt sells houses and then takes loans on every street before anyone is
  out, and the test's four thousand games check every out says why
  (`Event::outOwed`, `outOwedTo`, `outShort`). The news says it in a line,
  the bank's help with a debt is named when it happens (`Event::raised`),
  and the game-over card ranks everybody -- worth for those still in, the
  round for those out (`State::outRound`). An out player's token stays on
  its square, crossed out.
- **Short of a street's price, a player may borrow to buy it** on the same
  turn: `land()` offers the buy when the money plus `loanRoom()` covers it,
  `canMortgage()` allows a loan while the buy is open, and the computer
  borrows for a street that completes a pair or leaves it a cushion.
- **Rents are one table, `Mp::RENT_TIMES`, and it is flat at the top**
  ({1, 4, 10, 20, 30} times base). It was {1, 5, 15, 40, 60}, which made a
  tower cost more than a whole starting purse; 3,000 simulated three-player
  games showed more starting money only brought towers sooner. The street card and
  the mock-up read the same table -- never type a multiplier.
- **Going out shows what the player had**: `pay()` records the cash and
  `property()` (streets and houses at cost, less loans) from before the bank
  raised anything, in the event and in `State::outCash` / `outProperty`, and
  the middle shows it on a card (`card_` is `OUT_CARD` plus the seat) until
  the next roll or a tap. The game-over standings take the card and dice
  area together: worth or the round out, then cash and property in columns.
- **The board is drawn from above**: every special square, house, tower and
  token has a lit top, a darker side and a shadow down and to the right
  (`drawJailArt()`, `drawPoliceCarArt()`, `drawStartArt()`,
  `drawThickCoin()`, `drawLuckyArt()`, `drawHouse3d()`, `drawTower3d()`).
  Shapes in three tones of a colour, never an image. Nothing inside a square
  is a fill and an outline of one rectangle, so the d-pad stops only on the
  square itself.
- **The streets are named for where the console is**: `Mp::useNames()` with
  `namesForOffset()` of the clock's standard UTC offset picks US states for
  the four US zones (each colour a pair of neighbouring states), Indian
  states for India, and Vepoly's own names elsewhere or on an unset clock.
  Names are display only -- prices, colours and rules never change -- so two
  consoles in different zones still play one game; the two Lucky cards that
  name a street follow the set.
- **A street can change hands in a deal with a computer**, on the player's
  own turn, before the roll or after it: buy one of its streets, sell one
  of yours, or swap, with money either way (`MicroPolyDeal.h`). The
  computer values a street at its price, more when the deal completes a pair
  for either side and far more when it breaks its own, and asks a margin on
  top that the lobby's *Deals* chip sets -- Easy, Fair or Tough. Each offer
  in one haggle softens it, to a floor; when an offer falls short it
  counters, and its counter stands on the next round. Fair and Tough stop
  after a few offers in a turn. This was once ruled out ("nothing for a
  young player to be argued out of by a computer"); the maintainer asked for
  it, because a game whose streets are all sold had nothing left to build.
  A street with a house on its colour, or with a loan, does not trade.
  **Two people at one console deal by passing it**: an offer puts the terms
  on the table, the other side answers Agree, Counter (money only -- the
  streets are fixed once offered) or No deal, and a counter comes back the
  same way. Nothing about it is the computer's temper.
- **Loans and deals are this console's alone.** They change the rules state
  but are not choices on the air -- `Net::decode()` refuses Act 7 and 8, and
  the test requires that -- so a game across consoles offers neither: two
  people across a room cannot haggle through a beacon. The bank's own loans
  under debt are worked out on both consoles alike.
- **The temper is kept in its own blob** (`mpoly_deals`) and the save's
  version went to 2 when `State` gained the loans: a game saved before that
  is not reopened, rather than read wrongly.
- **The screen draws `view_`, not `state_`.** A choice is applied and saved
  at once; the token walks a square at a time and `view_` becomes `state_`
  when it arrives. Leaving mid-hop finishes the hop -- the rules already
  have the move.
- **Repaint is per square**: 24 squares, each an idempotent draw of its whole
  box, plus the middle's card and dice and the panel's players, news and
  buttons, each redrawn only when what it shows changed. `markFullDirty()`
  is for entering the screen and starting a game.
- **Nearby is two consoles**, the coin toss deciding who sits in seat 0 and
  rolls first, and the session's low bit carrying Short or Long. Three or
  four people play on one console, passing it.

## Odd One Out

`OddOneCourse.h` deals the grids and `OddOneTimes.h` keeps the times, both
pure and proved by `test/host/odd_one_course_test.cpp`. `OddOneOutGame.cpp`
is the run both modes share; `OddOneOutModes.cpp` is what belongs to one
mode: the choice, Timed's chart and the ranking that ends a timed run, and
Practice's strip.

- **Every visit opens on the choice of mode** (`Phase::Choose`, `begin()`),
  Timed or Practice, the one chosen last filled in the accent. Both cards are
  a fill and an outline of one box, so the d-pad stops on them. The choice
  is a menu: `keepsGame()` is No there. New game on *Carry on?* comes back to
  it; Play again after a run does not -- it starts another run in the same
  mode.
- **One blob per player, `oddTimes`**: the mode chosen last and the fastest
  right answer at each level in milliseconds (0 for none). It is written when
  the mode changes or a level's fastest is beaten, never per answer. Guest's
  is dropped like every Guest write.
- **Timed is the game as it was, plus the chart.** A right answer shows its
  green ring alone for `CHART_AFTER_MS`, then two bars over the middle of the
  grid -- "You" and "Fastest", the player's best at that level BEFORE this
  answer, each with its seconds -- until `CHART_HOLD_MS` after the tap. **The
  gap is the point of it**, shown twice: the heading says it ("0.4 s behind
  your fastest", "New fastest! 0.3 s faster", `OddOneTimes::chartHeading()`),
  and the longer bar's stretch past the shorter one is drawn in the warning
  colour, with a line where it starts. The gap is counted in the tenths the
  bars are labelled with, never in milliseconds, so the three numbers on the
  chart always agree; the host test checks that over every pair. A wrong answer has no chart: its time is not
  comparable with a right one's. The chart is drawn once, as a partial
  repaint; the next grid is a new scene and repaints whole anyway. Its
  outline sits a pixel outside its fill so it is not a stop, and its bars
  are plain fills. Only this player's best is compared: no `AppContext` call
  reads another player's blob, and a score key per level per player would
  be eight more NVS entries each.
- **`resume()` moves on `feedbackUntil_` and `chartAt_`**, so the answer and
  the chart keep the rest of their time; the reaction clock needs nothing,
  because the full repaint that follows starts it again.
- **Practice has no clock anywhere**: no time on the screen, nothing timed
  or stored, no run that five wrong answers end, no ranking. The header is
  the level and "Right 5 of 6"; once answered, the hint line says whether it
  was right and a Next button (a stop) under the grid deals the next one.
  Both stamps stay 0, so `resume()` moves nothing. `keepsGame()` is Ask once
  a grid has been answered.
- **Both modes move the course level.** The ladder counts right answers and
  never speed, and the two modes deal the same grids, so a level earned in
  Practice is the level Timed starts at and the reverse. Everything under
  "A quiz that is a course" holds: `courseLevel()` read in `begin()` only,
  one `answer()` per grid, `setCourseLevel()` only on a step.
- **No level is answered by colour alone.** A colour round's odd card is
  also `marked`, and `drawItem()` draws the mark -- a hole in the middle of
  the shape -- where colour is not enough: a panel without
  `PlayAbilities::COLOUR`, or the Colour-safe theme. Everywhere else it is
  not drawn, so Colour and Close colours still ask the colour. That is why
  Odd One Out does not ask for a colour screen in `GameNeeds.cpp`; the
  course test deals every level with colour left out and fails if the odd
  card is not still the only one of its kind. A new kind of difference
  that a screen without colour cannot show needs the same second mark.
- **The game is on the fixed 320x240 landscape canvas** (no `followsLayout`),
  so there is no portrait layout to keep.

## Mix Bag

Questions from every quiz, one after another. `MixBagDeal.h` (whose turn it
is) and `MixBagRun.h` (levels, misses, clock, score, tally) are pure and proved by
`test/host/mix_bag_test.cpp`; `MixBagGame.cpp` is the flow, `MixBagDraw.cpp`
the choice of mode and a question, `MixBagResult.cpp` the chart and the last
thirty days, all over `MixBagLayout.h`.

- **No ESP32 image carries it** (`[esp32_games_out]` in `platformio.ini`), and
  it runs on a board all the same: keep its memory, its repaints and its
  320x240 layout as if it were there, so that taking its name off that list
  brings it back. While it is out, `BrainoApp::quizAt()` names no provider, so
  none is linked, and `check_platforms.py --elf` fails on an image with one.
- **Mix Bag knows no quiz.** It asks `AppContext::quizAt()` for whatever
  provider each game has (`engine/QuizProviders.cpp`); `check_catalog.py`
  fails a Mix Bag file that names a quiz's header or id. A quiz changes what
  it asks here by changing its provider, never here.
- **A provider makes the question from the quiz's own course**, whole, from
  (track, level, seed), so the same seed is the same question: that is how a
  missed one comes back and how a change of language says it again. Option 0
  is the answer; Mix Bag shuffles. It must not need its game's screen, which
  is not built while Mix Bag is up. A long table in the course's header is
  `inline constexpr`, or the image carries one for the quiz and one for the
  provider (`check_catalog.py`). A course question that is not four
  written answers is refused (`make()` returns false) and another is drawn.
- **A picture is drawn once.** The quiz's screen and its provider call the
  same function (`CountingQuiz::drawThings()`, `PieArt`,
  `TimeQuiz::drawClock()`, `ShapeArithQuiz::drawShape()`,
  `NumberLineQuiz::drawLine()`, `FingersQuiz::drawHand()`). `Question::wide`
  is a picture that wants a strip; any other gets a square.
- **An answer never moves a quiz's level; Mix Bag has levels of its own.**
  `MixBag::questionLevel()`: at level 1 each question comes at
  `courseLevelOf()` that quiz, and each of the ten levels asks every quiz one
  harder, up to that quiz's top. Mixed questions are harder than ten of a
  kind, and a player who slips on them has not lost the quiz's level. The
  ladder, the six dots (`LevelGoal`) and the store are every course's.
- **How to play is two `Ui::ModeCard`s**, with the level on Practice's and
  Timed's alike; `drawWay()` draws their pictures.
- **An answer is whole in its button in every language.** The four are
  `Ui::drawButtonLabel()` in the room beside the tick or the cross
  (`MARK_ROOM`), which `answers_whole_test.cpp` and `mix_bag_test.cpp` measure
  for every quiz that is asked here.
- **An explanation is never cut.** It takes the rows it needs from the
  panel's foot up (`MixBagLayout::noteGrows()`); then the panel is drawn
  again with the question in what is left over it, the quiz's icon gives way
  first, and where both do not fit the question does, because it has been
  read. `mix_bag_play_test.cpp` plays this screen with every explanation of
  every quiz, in five languages and both ways up.
- **The best score is stored in `answer()`**, through `keepScore()`, never on
  the last screen: Home comes before it. The worst waits for a game's end.
- **A question Timed brought by itself takes no press for `DEAF_MS`**: the
  press was meant for the answer that was still up.
- **Subjects take turns, then quizzes inside one**, so five number quizzes
  do not crowd out the one about time. A quiz hidden from the player, dimmed
  here or left out of the image is not asked.
- **`MixBag::RULES` is both modes**: misses allowed, the clock, and whether
  the clock is each question's or the game's. The clock stops while an answer
  is shown and for time away (`resume()`).
- **The practice record's levels are subjects here** (`PracticeGames.cpp`,
  `subjects`), stored as the subject plus one, so `Quiz::Subject` is
  appended to and never reordered. Scores shows them by name.

## Body Systems

How the body's parts work as a team; Human Body, which names them one at a
time, is another game and stays as it is. The two share one figure,
`HumanBodyFigure.{h,cpp}`. `BodySystemsCourse.h` is the twelve levels, the
questions, their wrong answers and the sentence said afterwards, pure and held
by `test/host/body_systems_course_test.cpp`; `BodySystemsGame.cpp` is the
flow, `BodySystemsDraw.cpp` the words and the answers,
`BodySystemsScene.cpp` the body and what travels in it, and
`BodySystemsLayout.h` every rectangle, both ways up.

- **A fact here was looked up before it was written.** Add one only with a
  page behind it, in words a young player says aloud, and write beside it the
  letter of each page that says it: a capital for one you read, a small letter
  for one seen only in a search's extract. Many have one page, not two.
- **An answer that is put in order carries its number**, and right and wrong a
  mark, so nothing is told by colour alone. The marks stand on the control's
  edge, where the selector's ring goes: `repaintUnderRing()` puts them back.
- **A system is lines with a width, not dots.** `TUBES` holds each vessel,
  nerve and tube as a few points a curve goes through, in half pixels, one
  side of the body with a flag for the other; `ROUTES` holds the way of what
  travels in each system. `tools/gen_screens.py` reads both tables from the
  source, so keep their shape. Move a line and look at the body at 1280x720.
- **`paintBody()` is the only thing that paints the body, for any part of
  it.** It paints the whole scene through a viewport and comes out the same
  for a small box as for the whole, so a beat repaints only where the
  traveller was and where it is. Add to the scene there, never on top of it.
- **What travels never gives an answer away.** In a question about what comes
  next it waits where the way has reached, and moves on once the answer is
  found; in an order it goes only where the player has been, and where the
  steps are no places it stays away until the last is found
  (`BodySystemsCourse::mayGoRound()`).
- **A question says what it is about.** A part lit on the body is named, and so
  is the system one answer does not belong to: a dot on a grey figure can be
  many things. A wrong system is never one the part is in too (`fits`), and the
  test has a list of its own (`ALSO_TRUE`).
- **A word another game uses comes with that game's translation.** "Asleep" is
  a console's sleep in System Info, "Veins" a leaf's in Botany. Look the word up
  in `lang/*.po` first, and say it another way here if it is meant otherwise.
- **Each traveller has a sign on it** -- a spark, bubbles, an apple -- so that
  not only its colour says what it is.
- **It is for large screens**, a television, the RG40XX V and a tablet: **no
  ESP32 image carries it** (`[esp32_games_out]`), and a board lists it dimmed.

## Elements

`ElementsGame.cpp` (flow, the table, the tabs), `ElementsGroups.cpp` (the
key in the chart's corner, the group picker and what a square says at each
size), `ElementsCard.cpp` (an element's card and its atom) and
`ElementsQuiz.cpp`, over `ElementData`, `ElementAtom.h` and
`ElementGroups.h` (see Shared data).

- **A square says as much as the panel has room for, measured.** On the
  320x240 canvas, the symbol. Where `drawLettersArt()` answers yes for an
  empty string at the number's height (the PC build at twice the canvas or
  more), the number goes in the corner in the panel's own pixels; at three
  times, the name under the symbol too, on Explore only -- on Quiz a name
  would answer "Find Calcium". On the 4-inch board, where that answers no,
  the number and symbol are drawn in font 1 through `physicalRenderer()`
  once a square is 18 real pixels tall. Never a size typed in for a panel.
- **Lighting a group dims the rest and keeps the colours**: a dimmed square
  is its tint mixed 72% into the background with muted ink. A group lights
  on Explore only; Quiz and Level draw the table as their course says.
- **A line goes round each family on Explore, and it belongs to the squares**
  (issue 192; `ElementMarks.h`, pure, held by `element_atom_test`). It stands
  in the gap between two squares, on the sides where the other is of another
  family or there is none, so no square is smaller for it. `drawGutter()`
  draws a square's share, corners included; its neighbours would draw the
  same, so any one of them brings it back. It is drawn in the panel's own
  pixels from square to square: drawn on the canvas it left slivers and open
  corners on every panel that is not a whole multiple of it. The ring of the
  square picked stands in that gap too, so a ring that goes away is taken off
  with `drawCellUnringed()`, never `drawCellResting()`. A full paint draws
  the lines alone, each run as one rectangle (`drawLines()`): the two must
  paint the same pixels, so change them together.
- **A gas has a folded corner and a liquid waves along its foot**, told apart
  by shape and place; a solid is plain. Explore only, because on the Quiz it
  answers "which one is a gas?". They replaced frames inside the square,
  which the symbol broke into brackets at 16 pixels. They are part of
  `drawCell()`, after the letters, so whatever repaints a square brings them
  back, and clear of the symbol at every size; the square picked has its ring
  instead.
- **The atom is a partial repaint, always.** `stepAtom()` moves whole shells
  round-robin, at most `ATOM_MOVES_PER_FRAME` electrons a frame every
  `ATOM_FRAME_MS`: each electron's old box (the dot and a pixel round it)
  is filled with the background and the rings that pass through it are
  drawn again through a viewport of that box, then the new dots go down.
  The atom is drawn in the panel's own pixels (`physicalRenderer()`):
  where the canvas is stretched more one way than the other -- the 4-inch
  board, a 1280x720 television -- a ring is a circle and a position is
  not, and electrons drawn on the canvas sat off their rings and bit them. Nothing on the card is
  cleared for it. The orbits are slow (`ORBIT_MS_INNER`, a shell's dot moves
  under 7px a round, which the host test holds) and nothing flashes.
- **Words are translated where the games are** (Linux and Android); the
  group labels and descriptions are `Lang::key()` entries in `ElementGroups.h`,
  each a sentence `element_atom_test` holds to two lines of the corner key.

## Tracing games

`LetterTracer` is the finger-tracing engine: waypoint resampling, hit testing,
the pulsing next-dot, the side columns of controls, the progress bar. Trace
(print), Cursive and Likho (Hindi) are shells over it -- a glyph table, a list of alphabets,
and a name. Add another tracing game the same way; do not copy the engine.
It is five files: `LetterTracer.cpp` (logic), `LetterTracerDraw.cpp`
(painting), `LetterTracerArrows.cpp` (where the arrows go),
`LetterTracerWords.cpp` (printed words) and `LetterTracerCopy.cpp` (the copy
of the letter, the ball and the question which hand), sharing
`LetterTracerLayout.h` over `TracingHand.h`, which is pure.

**The players are as young as five, and user testing has overruled the
engine twice.** Arrows on the path confused them and cursive words were too
small to follow. Before making the guide cleverer, ask whether a young player
who has never held a pencil to joined writing would read it.

- **The letter is shown twice, because a finger hides the first** (issue 388).
  A medium right hand covers the guide arrow half of the time on a 4-inch
  panel and four fifths of the time on a 2.8-inch one. So a player says once
  which hand they use -- `TracingHand::KEY`, one key of the player's for both
  games; Guest keeps nothing and is asked at every `begin()` -- and
  `layoutFor()` puts a copy of the letter on the free side and every button on
  the hand's. *Both* keeps a column on either side, and a copy takes the place
  of each while somebody traces. Held upright there is no room beside a
  letter, but a hand comes from below, so the copy is above the canvas and
  Prev, Again and Next are under it. A press on the copy, or on the button of
  two hands, asks again and keeps what was traced.
  `test/host/tracing_hand_test.cpp` holds all six layouts. The cards lie over
  the letter and its buttons, so the finger that answered presses nothing
  until it is off (`TouchSwallow`, as at a change of screen);
  `test/host/tracing_press_test.cpp` presses and draws the real screen.
  A dot on the canvas's edge has a stop, a ring and an arrow that reach
  further than the gap beside it: whatever the letter draws or erases is kept
  inside `Layout::strip()`, or it shaves the buttons and the copy.
- **The buttons sleep while somebody traces**, and for half a second after
  (`TracingHand::Tracing`), because a hand rests on them. A tap on one dot is
  not tracing: that is the d-pad's OK, and Next must answer straight after it.
- **The copy shows as much as the canvas does.** With the arrows gone it shows
  only the dot to aim at, and from memory no letter. **A word's copy shows the
  part being written** at 0.7 of the canvas or more, and turns to the next
  part as the finger gets there: a whole joined word in 82px has letters 12px
  tall. Between turns only the yellow part is painted again.
- **The ball runs the whole way once, before the first touch.** It is erased
  from its own box by painting the letter back. A new press ends it, the press
  that opened the letter does not, and coming back to a letter nobody has
  touched (`resume()`) shows it again.
- **In landscape the buttons are in side columns and must stay there.** A young player tracing the
  top of a letter runs a finger off the top edge, and buttons above or below the
  canvas sit in the natural overshoot of the gesture the game teaches.
- **A `Set` carries its own dot spacing.** A single letter fills the canvas and
  wants 20px; a three-letter word is a third of the height and gets two dots
  per letter at that number. Zero means the default.
- **A `Set` may carry `names`** when one character cannot say what is being
  traced -- that is how the word sets caption themselves, since `Glyph::label`
  is a single char.
- **A `Set` may open at a random entry** (`randomStart`). Right for words and
  wrong for an alphabet: ABC is the order a young player is learning, while always
  being handed the same word first makes fifty words feel like one.
- **A glyph table declares the box it was authored in.** `configure()` takes
  `coordW`/`coordH` and the tracer scales BOTH axes by one number, letterboxing
  the remainder. Two scales is how every glyph came to be drawn 22% short:
  x by canvas-width/200 and y by canvas-height/200 are only equal when the
  canvas is square. If you author a new table, give it the canvas's shape when
  width matters (words) and a square when it does not (single letters).
- **TWO KINDS OF ARROW, and the difference is what each answers.** The
  numbered ones are the PLAN -- which stroke starts where and sets off which
  way -- so they are placed once, never move, and are all muted. The GUIDE is
  one arrow that follows the dot being aimed at, in the highlight colour, and
  answers "which way now": players said an arrow that only appeared at the
  start was an arrow that does not move. `updateGuide()` picks the clearer
  side of the line and draws nothing when neither side is clear, and
  `moveGuide()` repaints it inside its own box -- it moves a couple of times a
  second, so a full repaint there would be a permanent flash.
- **A `Set` carries its dot radius**, because Cursive's loops pass within a few
  pixels of themselves and print's do not: 1 for cursive, 2 for print. The dot
  being aimed at keeps `NEXT_R` either way, so "where next" stays the biggest
  thing on the canvas.
- **Numbered arrows sit BESIDE the stroke, outside the letter, and never
  move.** Every stroke gets a numbered arrow beside its start; a set with
  `turnArrows` also gets one at each sharp reversal (`TURN_COS`, measured on
  the authored vertices, never the resampled dots). `planArrows()` places them
  once per glyph by measuring candidates against the strokes: outside the
  letter first, then sliding along the stroke, standing further off, and only
  then inside. They replaced a single arrow on the path that jumped from turn
  to turn, which young players in testing could not tell apart from the dots.
  Cursive and all word sets have `turnArrows` off: loops everywhere make an
  arrow at each one noise.
- **A stroke finishing is a partial repaint.** The start ring is painted out
  in the background colour, the ghost and dots (both idempotent) are painted
  back over it, and the arrows recolour in place. A printed word is up to eight
  strokes, and a screen clear between each was exactly the flashing the root
  rendering rule forbids. `tools/gen_screens.py` restates the placement
  candidate for candidate; change both or the stills lie.
- **Where a letter begins and the order of its strokes are taught, so they come
  from published school guides, never from what draws nicely** (issue 387).
  Somebody who makes tracing sheets saw that A, M and N went up from the
  bottom; players learn exactly the order the arrows show. An upright is
  first, and from the top down. Every line of `TraceGlyphData.cpp` was
  compared with the formation charts of **Learning Without Tears** (2018;
  capitals, small letters and digits) and the letter formation page of the
  **University of Utah Reading Clinic** (capitals and small letters), and
  where those two differ or say nothing with **Zaner-Bloser**'s teacher
  edition (a c d e f o A E F), the **Neuhaus** list of continuous strokes
  (small letters), the New South Wales guide for the early years (T) and
  **Oak National Academy**'s lessons (digits: which need the pencil lifted).
  `test/host/trace_order_test.cpp` holds the whole list, and fails on a letter
  moved. What the guides differ on, and what Trace does:

  | | Guides | Here |
  |---|---|---|
  | T | down, then across: Learning Without Tears, New South Wales. Across first: Utah | down first, as J and small t |
  | I | upright, top, bottom: Learning Without Tears. Top, upright, bottom: Utah | upright first |
  | H | two uprights, then the bar: Learning Without Tears. Bar second: Utah | uprights first |
  | 1 | a plain line: Learning Without Tears, and schools that mark a hook as wrong. A flag, often with a foot: common in Europe | flag and foot, as the console's type has them |
  | 5 | two strokes, the hat last: Learning Without Tears. One stroke from the top right: Oak | two, the hat last |
  | 8 | from the top centre: Learning Without Tears. From the right: others | top right, beginning like an S |
  | G | two strokes, the bar left to right: Learning Without Tears (2008) | one stroke, the bar right to left |
  | 4 | open at the top: Learning Without Tears (2008) | closed, in the same order |
  | a b d h m n p q r u | small letters without lifting, back up the same line: all | the same order, but the line that would be drawn twice is a stroke of its own, because two runs of dots on one line cannot be followed |

  Two joined letters were turned round: K (its arm came before its upright) and
  I (it ran backwards). The font has them so, and `gen_cursive_glyphs.py`
  turns both round. Its f, l, t and u begin part-way up the stroke that leads
  into them, where Neuhaus begins on the line: that is the font's drawing and
  is left as it is. So is its capital Q, which begins at the bottom left and
  goes up; the chart read for this begins it at the top, and older styles
  begin elsewhere.
- **A course stage takes help away; it never locks anything.** Trace and
  Cursive keep a stage (`TracingCourse.h`), moved on by glyphs finished and
  never back, which says which tab opens and how much is drawn:
  `setAids(1)` drops the numbered arrows and the guide arrow, `setAids(2)`
  the ghost line and the dots not yet reached as well. Both paths simply do
  not draw, so nothing has to be erased, and the next dot and the start
  ring always stay. `setNote()` puts words on the finished glyph's badge.
- **A `Set` may be spelled rather than stored** (`alphabet` names the table
  index of 'a'). Trace's Words tab is strings only: each word is laid out from
  the lowercase letters in `LetterTracerWords.cpp`, all at one scale set by the
  widest word. A wide word shrinks every other word, which is why the list has
  no `quiz`, `mud` or `web`. Cursive cannot do this -- joining is the skill --
  so its words are generated.
- **Cursive's letterforms are generated** by `tools/gen_cursive_glyphs.py` from
  a GPLv3 dotted teaching font. Both `CursiveGlyphData.h` and `.cpp` are
  generated, including the counts, which are `constexpr` because the game's
  `Set` table is. Edit the script, never the output, and **look at
  `docs/cursive-sheet.png`** afterwards: a malformed cursive `q` reads as a
  perfectly good 9 until a young player copies it, and nothing else will tell you.
  Its word list is `KID_WORDS`, two and three letters, under
  `WORD_WIDTH_CAP` -- the cap is what sets how big every word is drawn, and a
  listed word over it fails the script rather than quietly vanishing.

## Likho

Hindi's letters, traced: a shell over `LetterTracer` like Cursive, with a
glyph table generated from strokes this project drew. The name is a working
one and stands in its listing alone. "First version" on the opening card is
one flag there (`AppMetadata::firstVersion`), and the blurb beside it says it
too: when it is no longer one, take both away.

- **The strokes are data, `tools/hindi_strokes.py`, and a person who writes
  Hindi has the last word on them.** Each letter is centre lines in the order
  and the direction they are written, the line on top last in every letter,
  full vowel, syllable and word (the maintainer's rule; a "+" in the table is
  the only way past it, and the dot of Ra and Rha has it), and a curve in one
  stroke, through the upright and on. The order
  comes from two teachers who write by hand on video, one the letters and one
  the matras (the maintainer's choice; order only, no drawing of theirs), named
  at the top of that file with every letter written another way on purpose, and
  `UNSEEN` is what neither shows. Edit it, run
  `tools/gen_likho_glyphs.py`, and look at `tools/gen_hindi_sheet.py`'s sheet;
  never edit `LikhoGlyphData`. No outline of a font is in it.
- **Every matra is written after its consonant, the short i too**, which stands
  before it: one stroke from the top of the consonant's upright, over to the
  left and down. The line after both, in a word too.
- **Four tabs are the four levels** (the maintainer's order): the letters, the
  matras, the barakhadi, the words. The barakhadi is composed by the generator
  from the same strokes (`syllable()`); a pair that needs a shape of its own is
  in `JOINED`, a sign that has to move is in `MOVED`, what Hindi does not write
  is in `NO_ROW` and left out of `TAKES_RI`. Look at every row after a change.
- **A row of the barakhadi is a `Set` with `run`**: a table of its own (459
  signs do not fit the tracer's one-byte index), and its tab, Prev at its first
  sign and Next at its last, or at any once the row is whole, are the shell's
  (`takeAsked()`). `LikhoRows.h` is the rules and the place kept per player
  under `rows`, with what is written of every row;
  `LikhoRowScreens.cpp` the letters to pick from and the row that is written,
  over `LikhoRowLayout.h`. A place left open brings its sign back whatever the
  stage is; taking another tab lets it go. Its stage counts rows, earlier
  visits' with them (`Progress::already()`), never signs.
- **A matra has `LIKHO_MATRA_STEPS` screens**: the vowel, its sign beside a
  letter that stands there already (`Set::pale`, drawn and not traced), the
  whole syllable, and three more letters. Each says what it is as a sum,
  *ka + aa = kaa*.
- **A word is its syllables and then one line over all of it**, broken only
  where a letter stands open on top (tha, dha, bha). Words have no numbered
  arrows (`Set::guideOnly`): eleven of them in one picture is noise. Each has a
  scale of its own, and those with no matra come first.
- **A reading is a string like any other**: `Lang::key("ka")`, translated as it
  is drawn, because it is spelled for the reader of that language. A capital is
  the curled-back sound (Ta, not ta), and no two letters are read alike in any
  language; `likho_glyphs_test.cpp` holds it for English. Two signs may be:
  ta with the ri sign and tra with i are both *tri*, and Hindi spells them
  apart, so the ri signs have a key of their own (`LetterTracer::syllable()`)
  and the generator refuses one key for two signs.
- **Every stroke of a letter has its number** (`Set::everyNumber`): where no
  arrow fits, the number stands alone, nearest its own stroke. A stroke that is
  one dot has none and is still counted: the last letter of the vowels goes 1 2 3, 6.
- **The matras are three stages** (`TracingCourse.h`), because the count is of
  one visit and they are 78 screens. Each opens at its own first matra
  (`Stage::from`), and `LikhoGame.cpp` does not compile when one is missed.
- **What a word means has a key of its own**, `Lang::keyOf("a word to write",
  "duck")`: Animals has the same words to go inside a sentence.
- **It asks for no finger** (`GameNeeds.cpp`), unlike Trace: the next dot is a
  stop, so the RG40XX V's buttons trace it a dot at a time.
- No ESP32 image carries it (`[esp32_games_out]`), so its strings are in the
  Linux and Android tables alone, all but its listing.

## Cinnamon

The reference for partial redraw, and -- since 5.10.0 -- no longer the one
screen that ignores the owner's theme. It used to call `Ui::setTheme(Light)` at
the top of each render half and restore the palette at the bottom, which is why
entering it from a dark launcher flashed white.

**Do not reintroduce that.** The theme is global state in `Ui`, and the two
halves are two calls: on a partial repaint `renderStatic()` does not run at
all, so a force in one and a restore in the other leaves the whole firmware
drawing in this screen's palette. What made the forcing look necessary was two
hard-coded colours inside `drawPad()` -- a black ring and a grey outline, both
invisible on a dark ground -- and those are `Ui::text()` and `Ui::outline()`
now. The four pad hues stay fixed on purpose: they are the game, the way a
traffic light is not themeable, and they are fills rather than text, so nothing
has to be read off them.

## Settings repaints one control, not the tab

`SettingsGame` keeps a `dirtyRect_`. A handler calls `markControl(rect)` with
**the same Rect the control was drawn from**, and `renderDynamic()` clips the
repaint to it with `setViewport`, then re-runs the tab renderer whole. The
renderers are idempotent, so everything outside the box is drawn and discarded
by the clip -- which is what lets a control be repainted without any renderer
knowing it is being repainted alone.

An empty rect means the whole body, and that is right for a tab change, a
rotation, the first paint, and for the few changes that genuinely alter the
tab: muting greys every other control on the Sound tab, and the Power tab's
rows restate themselves in the footnote below. Those use plain `markDirty()`
rather than `markFullDirty()`, because the top bar and the tab strip above the
body did not change and repainting them costs a battery read.

Two things to know before adding a control:

- **Never type in a rectangle.** Derive it from the control's own helper, or
  the clear box and the drawing will drift apart -- the failure the root
  `CLAUDE.md` describes at length.
- **A change that alters something OTHER than the control you touched has to
  say so.** Disarming the factory-reset confirmation changes the reset row's
  label from a tap somewhere else entirely; the old whole-body clear covered
  that by accident and a clipped repaint does not.

## About is laid out, not placed

About's pages are subjects, and a page takes as many screens as its words
need in the language it is in: the counter counts screens, so Hindi's About
is 25 at 320x240 where English is 19. Every block on a page -- a heading, a
paragraph, a label, a value -- goes through `AboutApp::Flow`, which asks
`AboutPages::Placer` (pure, `test/host/about_pages_test.cpp`) where it
stands: a gap under the block before it, or more where the language's
letters stand above or below their cells (`Lang::above()` / `below()`), and
the next screen when it would end past the panel's foot. Four things follow:

- **No block is drawn at a row of its own.** A page used to put its lines
  at fixed rows 14px apart; Hindi's letters are taller than that, and the
  last line of the controls page sat on Prev and Next. A new line is a
  `para()` (wrapped, in Text or Caption, never shrunk to fit), a `value()`
  (one line fitted with the mark) or a `label()` (kept on the screen of the
  value under it).
- **A game's sentence in the list of games is whole.** The rows are 21px
  apart; a sentence that does not fit on one line of Caption beside the name
  takes two in the same row (`drawGameSentence()`, broken between words by
  `Ui::wrapLines()`), and one that fits keeps to one, level with the name.
  Where two of a language's lines are taller than a row -- Hindi's -- it
  keeps to one, and its translation is said in fewer words until it fits
  (issue 199: "Timed runs, or Practice with n." was what a 320 panel left of
  a sentence). No page more and no smaller letters.
- **Each page is laid out twice a repaint**: once without drawing, to count
  every page's screens before the counter is drawn, then drawn. A render
  function must therefore make the same calls whether `f.draw` is set or
  not, and draw only when it is.
- **A screen that goes on repeats the page's heading**, and the intro its
  mark, so a reader dropped on the second screen knows where they are.
- **What differs between consoles is decided in `AboutPages.h`**: which pages
  are shown (`shown()`), what the Wi-Fi is used for (`wifiLine()`) and
  whether the time zone is looked up (`zoneLine()`). Each takes the answers
  the console gave and is held to every combination by the host test. Never
  test a platform in `AboutApp.cpp`; ask `src/hal/`'s interface and decide
  there.
- **`tools/about_fit_test.py` is the check**: it turns every screen in all
  five languages at 320x240 and 480x320 on the PC build -- as a Linux
  console, as a board and as a tablet that takes no cards -- and fails on text
  on a control, under the outline or over other words, on a line of words
  shortened to fit (a text with no space in it, a commit or an address, is
  fitted on purpose), or on a page that is shown where it should not be. It needs a build with
  `-DBRAINO_CARD_GAMES=ON -DBRAINO_TEST_HOOKS=ON`. Run it after
  changing a sentence About shows or a translation of one.

## Shared data

- `CountryData.{h,cpp}`: 195 countries: ISO2, capital, continent, difficulty tier.
- `CountryDataTable.cpp`: generated; edit `tools/gen_country_facts.py` and regenerate rather than hand-editing.
- `ElementData.{h,cpp}`: all 118 elements: symbol, name, atomic number, chart cell, category, room-temperature state, difficulty tier, and one player-facing line. `.cpp` holds only the lookups.
- `ElementDataTable.cpp`: generated; edit `tools/gen_elements.py` and regenerate. The generator is where the real checking lives — unique chart cells, fact length, tier lists naming real symbols.
- `ElementAtom.h` + `ElementAtomTable.cpp` (generated by the same script): each element's electrons per shell (seven bytes) and the neutrons of its most common isotope, and the orbit arithmetic of the card's atom. The shells are the real configuration -- the script fills by the Madelung order and then applies the listed exceptions (Cr, Cu, Ag, Pd, Au...) -- and refuses to write a table whose shells do not add up to Z. `test/host/element_atom_test.cpp` checks it again.
- `ElementGroups.h`: the groups a player can light up on the table -- the ten families, then Gases, Liquids and Solids -- with their plain-words labels, descriptions and the family tints.
- `MazeData.{h,cpp}`: static maze layouts used by Maze; keep path data out of the redraw logic.
- `StateData.{h,cpp}`: 50 US states: code, name, capital, tier.
- `TraceGlyphData.{h,cpp}`: static trace stroke geometry used by Trace; keep glyph data out of the touch/render logic.

Flag and outline artwork comes from the `map-n-flag` library and is blitted via `Ui::drawCountryImage*()`, which streams 4-bit indexed rows straight out of flash.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
