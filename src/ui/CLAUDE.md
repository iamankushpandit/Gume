# src/ui

## LogoMask.{h,cpp} + Ui::drawLogo()

The product mark -- the brain over the wordmark -- as a one-bit silhouette,
**generated** by `tools/gen_logo_mask.py` from `tools/braino-badge.svg`. Edit
the SVG or the script, never the output, and look at `docs/logo-mask.png`
afterwards: a mark that has lost a stroke still compiles and still draws.

One bit rather than a colour depth, because the caller picks the colour --
the screen saver paints it in a shade of the rally colour that moves with
every paddle hit, which an anti-aliased image could not do without knowing
the background. `drawLogo()` paints only the ink, as horizontal runs, so
redrawing it in a new colour is an overdraw of the same shape and needs no
erase. Ask `logoWidth()`/`logoHeight()` for the variant you are drawing rather
than assuming a size.

Six marks are generated, not one: `BADGE` (the whole artwork, 118px, the screen
saver) and `BADGE_MID` (about half of it, 64px high, the lock screen); `WORD` /
`WORD_SMALL` (the wordmark alone, at the heights the product name used to be
drawn as text in a font-4 header and a font-2 row); and `ICON` / `ICON_BIG`
(the brain on its own, for a row that has no room for the name). `Ui::Logo`
picks between them. **The product name is not drawn as text anywhere in the UI**
-- the launcher, Profiles, the lock screen and About all draw the mark.

Every mark but the icon carries a **trade mark sign**, stamped by the generator
at a proportional height rather than drawn into the SVG, so one artwork serves
every size. That is what makes the next paragraph necessary.

**`drawLogo(cx, ...)` places the mark's OPTICAL centre at `cx`, not the middle
of its bitmap.** The sign hangs off the right-hand end, so centring the image
sits the brain and the name visibly left of centre -- which is exactly how the
lock screen looked when it was first drawn. `<NAME>_CENTRE` is emitted beside
the bits (the centre of the ink *without* the sign) and `Ui::logoCentre()`
exposes it, so a caller placing a mark against a left edge passes
`x + logoCentre(which)` rather than `x + logoWidth(which) / 2`.

## Contrast is checked, not judged

`tools/check_contrast.py` measures every pairing the palette can produce
against the WCAG floors: 4.5:1 for body text, 3:1 for large text and for
graphics that must be seen but not read, 1.6:1 for a hairline. Run it after
touching `PALETTES`. It found sixty-five failures the first time, on colours
that had all been chosen by looking at them.

Three things it knows that are not in the table:

- **A card on a ground may be subtle**, because both are drawn with an outline
  round them. The rule is that the *edge* is findable: either the fills differ
  or the outline differs from both.
- **Text on a themed fill takes its ink from that fill** -- `Ui::onFill()` and
  `Ui::onFillSoft()`, restated in the checker so the launcher tiles are
  measured the way they are drawn. If either goes back to being a constant,
  the check keeps passing while the panel stops being readable.
- **`success()`, `error()` and `warning()` are colours to be seen, not read.**
  They clear 3:1 on `bg` and `surface`, and not always 4.5; on `panel` some
  do not clear 3 (Paper's amber is 2.6:1). So **words in one are drawn in
  `Ui::readOn(colour, ground)`** -- the colour where it reads, else the
  nearest quarter step towards `inkFor()` that does; `drawLabel()`,
  `drawWrappedText()` and `RowList` ask it themselves -- **a label on a fill
  of one takes `Ui::inkFor(fill)`**, and a mark on a ground the theme did not
  choose takes `Ui::seenOn()`, as Chess's rings do on the two woods. The
  checker measures all three on every ground and fill, **and reads the
  source**: a bare status colour as the ink of words, a fixed colour (a
  game's own GREEN or YELLOW) for words on a theme's ground, or a fixed black,
  white or ground colour on a status fill, fails with its file and line. `python
  tools/check_contrast.py --source <tree>` runs that half over another tree.
  It works out for itself which functions draw words in the ink they are
  handed; it cannot follow a colour kept in a table or a member, or see that a
  fixed colour is on a theme's ground when the call does not name the ground.

The check is a floor, not a design: passing it does not make a palette good, it
only means nothing in it is unreadable. Judge the look on glass -- and before
that, in `python tools/gen_screens.py --themes`, which renders a representative
set of screens in every palette to `docs/theme-sheets/`. Every defect
reported off the device -- an invisible Home button on Classic, a grey battery
badge on Silver and Pocket, one hard-coded blue for every theme's primary
button -- was visible in those sheets the moment they existed, and invisible
before, because the stills were all Dark.

`Ui::tileFill()` is cycled by `LauncherLayout::tileFillIndex()`, not by the raw
slot: `slot % 3` paints every column one colour on a three-column grid, so
there it steps by row as well and the fills run diagonally. A mock-up that
cycles by slot on such a grid is drawing something the firmware does not.

`Ui` is a stateless namespace of themed drawing helpers plus the palette. Game code should draw through these rather than hardcoding colours, so that every theme works.

## FocusRecorder + FocusMath -- what the d-pad's selector can land on

On a board with keys, `TftRenderer` reports every fill and outline to
`Focus::` (`FocusRecorder.cpp`), which keeps the controls on the panel by the
Linux host's rule: a fill and an outline of one rectangle is a control, a
button if a shadow was drawn just before it, and shadowless cards count only
where there are no buttons or four or more of them. `drawTab()`,
`drawPagerButton()` and `RowList::drawScrollBar()` say what drawing cannot:
a tab, a Prev or Next, a list that scrolls. A fill over a control's middle
takes it away unless the fill sits inside it. A card with a smaller card's
middle inside it is the panel under that one, and not a stop; a card is
never taken for the panel under a bigger one, or two drawn one inside the
other -- a game's icon on its tile on the splash -- would each have the
other's middle and neither be a stop (issue 179). A screen's own word comes
first: `Ui::stopRuleAt()` (`Stops.h`) makes a quiet board or an overlay's
background no stop at all, and every square of a live board a stop, the
same rule `host/src/HostTftFocus.cpp` applies. A board that waits -- the
computer or the other console moving, a move being shown -- is stops as a
live one is, and the game takes no press on it, so the ring stays where the
player left it (`Ui::BoardNow::Waits`, issue 180). `Stops.h` also carries the one
button that goes on where a screen has no pager: `Ui::setPageOn()`, said by
the first-time setup's footer as it is drawn, cleared as the screen is left,
and pressed by the page-forward key where there is no Next to turn a page.
Beside it, `Ui::setNextStop()`: the control a screen goes on by, said as it is
drawn and cleared on every change of screen, where both selectors put the
ring when the screen came up after a key (issue 157). Naming another control
counts as a new placement (`nextStopEpoch()`); naming the same one again does
not, so a screen may say it on every paint. Clearing it is not a placement,
and naming a control after a clear is one, even the same control: so a name
that holds only for a while is cleared when the while is over and not said
again -- the launcher's game just left, on the page Home showed; the PIN
pad's first key, until a key is pressed. A game on the stretched canvas
names its control with `setNextStop(tft, rect)`, in its own coordinates:
`Renderer::toPanel()` says where that rect is on the panel, which
`ScaledRenderer` works out as `fillRect()` would and every other renderer
leaves alone (issue 176).
`Ui::placeNextStop(rect)` is a clear and a name in one: for the one paint in
which a screen moves on to another tab, phase or page, never for every repaint.
`StopPlacement.h` is when a selector is placed, the one rule the boards' and
the Linux host's both follow (issue 302): afresh on another screen, moved when
the screen names another control, let go while the saver, sleep or the lock is
over the screen (`Ui::setScreenAway()`, said by the runtime every frame) and
put back after. `test/host/stop_placement_test.cpp` holds it.
And `Ui::screenChanged()` / `screenEpoch()`: a count of the runtime's changes
of screen, bumped in `leaveActiveGame()` beside the clearing of all of the
above. A selector tells one screen from the next by it, never by the title,
which a game's opening card shares with its game.
Fixed tables, no allocation,
and on every other board every call is an empty inline. `FocusMath.h` is the
pure step-and-nearest arithmetic, shared with `host/` -- change it for both.
`step()` keeps to a cone so a press does not slide sideways; up and down
then fall back to `stepBeyond()`, the nearest control wholly above or below,
once a list that scrolls that way has had its turn. Without it a lone
control at one end of a wide row -- Wi-Fi's Show box, beside its field --
was reachable only from the keys under it. `test/host/focus_math_test.cpp`.

**`GreyRenderer.h` is what a dimmed tile is drawn through.** It wraps a
renderer and turns each colour into its grey as it passes, so an icon drawn
tomorrow needs nothing done for it. Given the tile's ground it also brings the
art towards that ground and gives the words the faintest grey that reads there
at 4.5:1; on a light ground the greys are turned over, because the icons are
light shapes and were 1.3:1 there. Draw everything on such a tile through it,
and take the ground from `Grey::of(Ui::panel())`. `Ui::shade()` keeps a grey a
grey, which is what lets the selector put a dimmed tile's bevel back exactly.
A new drawing call in `Renderer` is overridden there too, or its colours go
past it. `test/host/grey_tile_test.cpp`; the pixels of a real tile are looked
at by `tools/walk_consoles_test.py`.

**`RingColour.h` is the colour of the ring, and it is measured.** Pure C++,
called by `engine/AppRuntimeSelector.cpp`'s `ringTones()`: `forControl()`
for a control (fill, the outline the ring replaces, and both grounds a
control can sit on, since which one is not recorded) and `forGlyph()` for a
header glyph or a tab's bar (the ground, and the ink beside it). Contrast is
WCAG's, as `check_contrast.py` computes it -- RGB distance called a pale
yellow and a pale grey far apart -- and a control's ring has a second tone,
a keyline of the theme's bg or text one row inside it, so art inside the
control in the ring's own colour still meets a line that is not. The floors
(`FLOOR` 3:1, `SOFT_FLOOR` 1.5:1) are held for every theme by
`test/host/ring_colour_test.cpp`, which reads the palettes out of `Ui.cpp`
itself, so a new theme is measured from the commit that adds it.
`tools/gen_screens.py --rings` restates the same rules to draw
`docs/theme-sheets/selector-rings.png`; change both. The PC build draws its
own selector as an overlay outside the panel (`host/src/HostPlatform.cpp`)
and never runs this.

## Lang, LangText, LangFont -- the language the screens are in

[docs/LANGUAGES.md](../../docs/LANGUAGES.md) is how to use them; this is how
they are built.

- **`Lang.{h,cpp}` is the one door.** `tr(english)` hashes the English and
  binary-searches one sorted list of hashes shared by every language; a
  string that is missing, or an English console, gets the argument back. No
  heap, no copy, no `String`: ten comparisons and at most seven short strings
  stepped over, so it is called per draw and nothing caches its result.
- **`LangText` is the encoding.** Valid UTF-8 plus two private forms: one
  byte for the 64 characters a language uses most, two for a Devanagari
  shape. A byte means nothing on its own and the one-byte form depends on the
  current language, so text is read from its front with `next()`, cut with
  `safeLength()` / `copy()`, and never kept across a change of language. Pure;
  `test/host/lang_text_test.cpp`.
- **`LangFont` draws what the panel's fonts cannot.** `TftRenderer` sends it
  any text with a byte above 126, and it draws the ASCII in it with the
  panel's own font and the rest from `LangGlyphs.cpp`, in the panel font's
  cell. Plain English never reaches it, which is why an English console draws
  exactly the pixels it did. `textWidth()` adds the same advances. The PC
  build has a typeface with every letter and says so
  (`PanelArt::drawsEveryLetter()`), unless `BRAINO_TEXT=board`.
- **Hindi is taller than the cell**: its vowel signs stand above and below
  the line. A block of lines steps by `Lang::lineHeight(font)`, never a
  typed-in number, and a row with a ground of its own asks `Lang::tall()`.
- **`Ui::fitInto()` cuts to a width and marks the cut with a full stop;
  `Ui::shortenInto()` cuts and does not.** Both write into the caller's
  buffer and end between characters.
- `drawTopBar()` translates the title it is given and `RowList` its labels
  and headings, because every caller passes English. Everything else is
  translated by whoever draws it.

## LetterRail -- the launcher's A-Z rail

`LetterRail.h` is the rail's arithmetic and nothing else: the order titles
sort in (`compareTitles()`), the letter a title is filed under (`keyOf()`,
`SYSTEM` for the system apps' stop), the index of stops built from the
launcher's own entries, which page a stop opens and which stops are lit on
a page, and where each stop's box goes and which one a finger is over.
**In another language the order is worked out when the firmware is built**:
the generator files each title under its place and its letter, and
`Lang::sortRank()` reads that, because the alphabet's order -- and which
letter an accented capital goes under -- is not a comparison of bytes.
`check_lang.py` refuses more than the 31 letters a 320x240 rail holds, in
three columns. **A stop is drawn as `Geometry::box()` says and never under
`SMALLEST_STOP` (12px)**, the least the d-pad's selector takes for a control.
**The rail may be switched off** (issue 207): `LauncherLayout::lettersShown()`
answers the console's setting, `railWidth()` is then 0 and nothing of the rail
is drawn or pressed, and `searchRect()` puts its search in the header's
pressed row instead. LetterRail itself does not know: it is asked for no
stops.
Pure C++, tested by `test/host/letter_rail_test.cpp`. The launcher draws it
(`engine/AppRuntimeLauncherRail.cpp`) and `LauncherLayout::railArea()` /
`railWidth()` / `railCellW()` place it; `tileRect()` takes its width so the
grid leaves room. Nothing in it lists letters: they come from the titles.

## Type -- three sizes, each with a job

`Type.h` is the console's type scale, agreed with the owner in 2026-12 after
they saw a clutter of sizes: **Display** (font 4, 26px) is a screen's one
headline or a big number, **Text** (font 2, 16px) is everything that is read,
**Caption** (font 1, 8px) is a unit, a key or a tag -- never a sentence. A
screen passes the role, not the number; `tools/check_type.py` counts the
numbers left (a ratchet in `tools/type_baseline.json`) and fails if a file's
count rises. Two rules no machine sees: **Text never shrinks to Caption to
fit** -- wrap, then make room, then use fewer words -- and **no sentence in
Caption**. There is no fourth size: a bitmap font is several KB in every
language, on a flash budget with almost nothing left.

**On a stretched canvas the text grows with it**, where the platform draws
from a typeface (`Renderer::zoomsText()`, answered by `PanelArt`). A game's
320x240 canvas on a panel under twice its size is stretched by a fraction a
side, and its text used to stay 1x -- a tablet's Space quiz in small print
under big buttons. `ScaledRenderer` now draws it at the smaller of the two
scales, which fits wherever 1x fitted because every box grew by at least as
much, and measures it back in canvas units. A board answers no (its fonts are
bitmaps), as does the PC build with `BRAINO_TEXT=board`.

**How much of that growth each size takes is the platform's** (`TypeZoom.h`,
one answer per platform, asked through `Renderer::typeZoom()`). All of it
everywhere but Android, so the PC build, the Raspberry Pi on a television and
the RG40XX V grow every size alike, as before. On an Android tablet the same
growth put a quiz's three sizes 1 : 2 : 3.25 apart -- small help, a middling
question, very large answers -- and the owner chose, from a sheet of five
quizzes on the Tab A, Text at 0.9 and Display at 0.7 of it, and Caption
all of it (card 131; `host/src/TypeZoomTablet.h`, the one table). Text is
never drawn under its whole size, and **no size takes more than all of it**:
a game fits its words in canvas units, and `ScaledRenderer::textWidth()`
answers in canvas units by dividing out the size's own zoom, which is the
canvas's stretch only up to all of it. Caption at 1.1 was drawn a tenth
wider than it was measured, and fitted lines ran out of their room. `BRAINO_TYPE_ZOOM=tablet` shows it on the PC build.
`test/host/type_zoom_test.cpp`.

**Grown text is placed as the cell it is drawn in, on Android**
(`TypeZoom::placesGrownCell()`, asked by the host's panel shim). A middle
datum moved text up by half the cell's 1x height while the cell was drawn
grown, so grown words sat low in their buttons by half the growth -- 7 of the
Tab A's pixels in a 110-pixel answer. A middle datum is also the middle of
the capitals drawn (the bitmap font's `H`), not of the cell: font 4 keeps more
room under its capitals than font 2, so by the cell numerals sat high in their
buttons where words sat low. The Raspberry Pi on a television grows
its game text too (by 1.5 at 640x360) and has the same offset; it answers
false until its images have been tested, and then the answer can be true
everywhere.

## Renderer

`Renderer::drawMask()` draws a one-bit picture as its runs. **On a scaled canvas a one-pixel row is not one row of the panel**, so a filled picture is drawn with `fillCells()`, which `ScaledRenderer` takes from where the run's first edge lands to where the next run's does; `drawMask()` and `drawLogoArt()` go through it. Through one-pixel `drawFastHLine()`s the product mark on a game's splash, Human Body's figure and Coin Flip's coin came out striped on the 4-inch board, a panel row blank every few. `drawFastHLine()` and `drawFastVLine()` are for a line that is meant to be a line. **`ScaledRenderer` also passes round-ended strokes through** (`drawCapsulesArt()`, ClockArt's figures -- Money's currency signs): turned into panel coordinates, so the host draws them at its full resolution, and filled in panel pixels where a board declines. Left to ClockArt's own fill on a scaled canvas they were canvas-pixel dots with gaps -- the signs on the Portal+ came out as speckle. At 1:1 it steps aside, and ClockArt's edge-blended fill is used as before. **A line two pixels wide is `drawWideLine()`**, never two `drawLine()`s a pixel apart: on a stretched canvas each line stays one panel pixel thick and the pixel between them grows, so Trace's stroke and arrows came apart down the middle. At 1:1 it is those lines; `ScaledRenderer` fills the band they lie in, a run a row or a column, in solid colour, so a stroke drawn twice or in pieces looks the same (`test/host/wide_line_test.cpp`). A capsule (`drawCapsulesArt()`) has blended edges on the host, which grow heavier each time it is drawn again over itself: use it for something drawn once on a cleared ground, as Time's hands are.

`Renderer.h` is the app-facing drawing interface. It declares the small RGB565 primitive set used by games and UI helpers without including `TFT_eSPI.h`, so host renderers can implement the same surface later. `TftRenderer.h` is the firmware adapter around the real panel driver and is owned by `BrainoApp`; ordinary games get only `Ui::Renderer&` from `AppContext::display()`.

## Theme

Twenty-five palettes of RGB565 colours -- the nine originals, then Ocean, Forest, Sunset and Candy, then Aurora, Mocha, Rose, Slate, Arctic, Plum, Mint, Ember, Sand and Neon, then Colour-safe (for players who see colour differently; `tools/check_contrast.py` checks it through three colour-blind simulations), then Coast (dusk over a tropical coast; a mood, not a copy of anything) -- one row each in `PALETTES` (`Ui.cpp`), swapped into live `COLOR_*` globals by `Ui::setTheme()`. Roles: `bg`, `bar`, `barText`, `surface`, `panel`, `text`, `muted`, `outline`, `success`, `error`, `warning`, `accent`, three launcher `tile` fills and a corner `radius`. Helpers read the active palette automatically. `Ui::rgb(r, g, b)` packs a literal colour for icon art, which is the one place fixed colours are expected.

Three of those roles were constants until the period themes needed them, and each one had silently made a whole class of theme impossible:

- **`barText`** was `constexpr COLOR_BAR_TEXT = TFT_WHITE`. It is why the Light theme kept a dark bar ("keep dark header both themes") -- a light bar would have had white glyphs on it. Classic needs a white bar with black glyphs, and Paper wanted a cream one.
- **The three tile fills** were literals in `AppRuntimeLauncher.cpp`. Pocket is four shades of green; three bright RGB rectangles on the first screen anyone sees would have wrecked it.
- **`radius`** was a hardcoded `6` in `drawButton`. A rounded Windows 98 button is not a Windows 98 button.

The lesson generalises: when a theme "can't be done", check for a colour that is a constant rather than a role.

**A theme change is `markFullDirty()`, never `markDirty()`.** It repaints the ground and the chrome, not the content on top of them. Settings used `markDirty()` and left the light-theme tab strip sitting above a dark screen -- visible with two themes, and nine make it unmissable.

**Judge palettes on glass, not in `gen_screens.py`.** PIL renders every palette cleanly and cannot show a resistive overlay diffusing a marginal pairing. `muted` on `surface` is where they fail first, because About and System Info draw most of their body text that way.

## Widgets

`drawButton()` (3D bevel + shadow), `drawTopBar()` (Home, Lock, Mute, the title, gear, clock, Wi-Fi/sync badges), `drawSlider()` and `drawLevel()` (a minus, `drawSlider()`'s bar, a plus: the brightness and the volume, whose bar takes no touch -- issue 185; each button is `drawLevelButton()`, two strokes `LEVEL_SIGN_LEN` by `LEVEL_SIGN_LINE`, with its name "-" or "+" drawn in its own fill for the selector and the walk, and the setup's cells draw theirs through it), `drawPagerButton()`, `drawLabel()`, `drawWrappedText()`, `drawHopArc()` (semicircular hop animation, used by Number Line).

**A button's label is never measured by the screen that draws it.** `drawButton()`'s font is the largest the label may take; `ButtonText.h` (pure, `test/host/answers_whole_test.cpp`) says which size and how many lines hold it whole -- that size, then two lines of it where the button is tall enough, then Caption on one line or two, broken at a space or after a hyphen, and last, for a label with none of a tall language's letters (an English meaning on a Hindi screen), two lines without that language's extra rows -- and only a label none of those holds is cut; a translation that no size holds says it in fewer words. Human Body chose font 2 by `r.w - 10` while the button cut by `r.w - 12`, and "Part with a job" read "Part with a j" (issue 194): one rule, one measure. A quiz with a new course adds its answers to that test.

Tabs have an ordering contract: draw all `drawTab()` calls **first**, then `drawTabBaseline()`, and start the page one row below the baseline -- System Info's list began on that row and painted it out. A tab has three outlined sides **with their corners** (the corners used to be missing, which on Classic and High Contrast read as missing pixels), is square where the theme's buttons are square, keeps a pixel of ground either side so a strip is separate tabs, and the selected one is filled with `page` -- whatever lies under the strip -- and carries a bar of the accent. **Its first two fills are a contract with `host/`**: a radius-6 rounded fill then a seven-row square foot is how the PC and Android panels find a tab (`noteTabFill()` / `noteTabSquare()` in `host/src/HostTft.cpp`), so a square theme squares the corners afterwards instead of asking for another fill. A label that does not fit at font 2 drops to font 1 before it is cut.

**`setTheme()` copies every role, the accent included.** It once left the accent out, so every theme drew Dark's blue; the mock-ups read the table directly and looked right, and only the panel's own frames (the host's `BRAINO_SHOTS`) showed it.

**A glyph on a ground takes its ink from that ground**: `Ui::inkFor()` (the theme's own text colour where it reads, black or white otherwise) and `seenOn()` for a status colour that has to be seen on a bar the theme's surfaces were never chosen for. Every sign in a header is in that one ink; the notices take `onFill()` of the amber, which is dark on Classic, Silver and Pocket. **Keys that mean go or stop** take `Ui::goFill()` / `Ui::stopFill()` -- the theme's panel taken most of the way to its own green or red -- labelled with `inkFor()` of the fill, never a typed-in `rgb()`. **A chip** -- a small label over a value, Chess's and Go's lobby options -- is `Ui::drawChip()`, at least `Ui::CHIP_H` tall.

**The gear** is fills only: a wheel, four rectangular teeth on the axes, four diamond teeth between, and a bore punched out in the `bg` it is given. It was outlined teeth placed with float trigonometry, which truncated asymmetrically and read as a dotted ring.

## ClockArt -- clocks that are drawn

`ClockArt.{h,cpp}` draws the lock screen's and the savers' clocks: a FlipClock **drawn in lines like the product mark** (one outlined card per digit, HH:MM:SS with the hours' leading zero plus a small outlined AM/PM card, a short notch in from each side at the hinge -- never a line across the figure, which read as crossed out -- and each figure one even line, `drawGlyph(..., lineWeight)`; a card that changes folds its upper leaf down and drops its lower one in `FLIP_STEPS` pictures over `FLIP_MS`, and only that card), an AnalogClock (a numbered dial light on dark: every hour in the same line figures, a dot a minute, plain round-ended hands through `strokeLine()`, an accent seconds hand that SWEEPS -- moved every frame from the moment its second began; a tick takes off only the hands that moved, puts back the numerals and dots they lay over, and draws the hands, with an ink hub over the crossing so no seam shows) and a DigitalClock. `drawGlyph()` also draws the currency signs Money writes amounts with -- 'D' $, 'E' €, 'Y' ¥, 'L' £, 'R' ₹ -- as the same stroked figures, because the panel fonts have only the dollar. No dial or clock here copies another maker's design: a named product is a mood, not a drawing. The figures are **stroked, not typeset** -- TFT_eSPI's segment font is not loaded on the PC and handheld builds -- along centre lines on a 60 x 100 grid, as solid quadrilaterals with round joints, and the width follows the direction of travel as a broad nib's does: full upright, two thirds across. Proportions are stated once, in `FlipClock::layout()`: a figure is 0.60 of its card and 0.58 of its own height wide, a card 0.68 times as wide as tall, a pair 0.05 apart and a colon 0.22. Every clock repaints only the card or figure that changed. `tools/gen_screens.py` restates the strokes (`CLOCK_FIGURES`); change both.

Shapes and icons: `drawTriangleShape()`, `drawStarShape()`, `drawGearIcon()`, `drawHomeIcon()`.

Badges: `drawSyncBadge()` (NTP state), `drawWifiBadge()` (bars derived from RSSI), `drawBatteryBadge()` (the percentage as numerals **inside** the shell, iOS/Android status-bar style, over a bordered two-pixel level gauge along the inside bottom; red shell *and* digits at or below `Board::BATTERY_LOW_PERCENT`, since 11 pixels of fill is not a signal a player reads across a room and a number is; and an exclamation mark beside the number in place of the gauge, because on some themes' bars no red both reads and differs from the ink. On an ESP32 board there is no charging bolt -- it has no charge-status line, and 5.10.0 stopped showing a guess; where the platform is *told* a charger is connected (`Board::batteryCharger() == 1`, a handheld's or a tablet's power-supply driver) the caller passes `charging` and a small bolt sits beside the digits inside the same width, or the digits alone at 100. **It is one width at every level** -- the width `100` needs, digits centred -- because it used to grow with its digits and so shrank from 10% to 9% at the same moment it turned red, which read as a glitch. Callers still lay out from `Ui::batteryBadgeWidth()` and never assume a size, because that is how a board with **no battery sense** gets no badge at all: the width is 0 and the draw is a no-op; `cx` is the centre of the whole badge, terminal nub included), `drawBleBadge()` (the Bluetooth rune).

**The signs in a header are one family, and `HeaderSigns.{h,cpp}` draws them
all**: Home, the padlock, the speaker, the phone, the rotation lock, the gear,
the SD card, the sync check, Bluetooth, Wi-Fi and the battery. Each is
`Ui::SIGN_H` (15) rows tall, first row to last, in lines of `Ui::SIGN_LINE`
(2; the battery's shell alone has one, for its digits), in the ink of its
ground, and the badge with this console's tag, beside the Bluetooth sign, is
as tall and in the same ink. A state is a shape and never a colour: arcs lit or
not, a tick or an exclamation mark, a full card or an empty one, one slash for
whatever is off. The one colour is the battery's red when it is low, and that
is a shape too: an exclamation mark behind the number, and no gauge. They were
13, 15, 18 and 20 rows in green, amber, red, grey and two inks, each chosen on
its own: a row of signs that do not share a height reads as a mistake however
good each one is alone.

**What is drawn is not what is pressed.** `Ui::CONTROL_H` (18) is the slot
`LauncherLayout` gives a control in a header, with its sign in the middle of
it (`Ui::signBox()`), and the height of the button with the player's name. The
slots stay where they are however small the sign.

`test/host/header_signs_test.cpp` measures the drawn pixels of every sign in
every state, and `tools/header_signs.txt` is those pixels, which the mock-ups
draw from. **After changing a sign, run the test with `write`, then
`gen_screens.py`**; the test fails while the file is not what it draws.

`drawSpeakerIcon()` is a **control, not an indicator**, and it always shows the
state it is in -- waves for on, a slash for muted. A toggle that looks the same
either way makes "is it muted?" answerable only by making a noise, which is the
one thing you cannot do in the room where somebody just muted it. The tap is
consumed by the runtime above the active screen, like Home, the gear and Lock,
and it is **not** behind the admin PIN -- see `BrainoApp::toggleMute()` for why.

`drawBleBadge()` has **no "off" variant on purpose.** An icon that is always present but sometimes greyed turns "is it transmitting?" into a question of shade, and that is the one question the badge exists to answer at a glance — so callers draw it only while `BleBeacon::active()`. Its upright stands on the given point, with five columns to the left of it and four to the right.

**A badge is a solid pill, a button is a box with an outline.** `drawConsoleTag()`
is the sign and, beside it, this console's four characters cut out of a pill in
the ink of the ground it stands on: something to read. The player's name above
it (`LauncherApp::drawName()`) is panel-coloured with an outline and an arrow:
something to press. Do not draw the one like the other, and never give the pill
an outline of its own rectangle: a fill and an outline of one rectangle is a
stop for the d-pad's selector.

**The top bar is now Home, Lock, MUTE, the title and the status cluster, and
the title paid for the speaker.** Its left edge is derived from
`topBarSpeakerRect()` rather than from the padlock, and it moved from x=62 to
x=86; eight of those pixels came back when the gear shrank to `CONTROL_H`, and
the status cluster is derived from `topBarSettingsRect()` so it followed the
gear rather than staying on an old constant. What is left is about ten
characters at font 2 on a 320px panel, so a long screen title -- "Cinnamon
Says", "Finger Counting" -- is cut, without an ellipsis. **Anything else that
wants space up here has to say what it is taking it from.**

`drawTopBarClock()` redraws only the top bar's time, at the minute, over the old one with its background filled, and refuses (false) when the time changed width; `drawTopBar()` records where it put the clock for it. `Ui::bar()` is the bar's fill, for anything that must stand out on it. `drawTopBar()` carries Home, Lock, Mute, the title and the status cluster, and the bar is full: the cluster is laid out from measured widths off the right edge, so Lock's and Mute's pixels came out of the title (Home narrowed to 32px; the title moved from x=48 to x=62 for Lock, then on to just past the speaker for Mute, `LauncherLayout::topBarTitleLeft()`). `LauncherLayout::topBarHomeRect()` / `topBarLockRect()` / `topBarSpeakerRect()` / `topBarSettingsRect()` are read by both the drawing here and the runtime's hit testing, so a glyph can never end up somewhere its target is not. `drawLockIcon()` takes its proportions from the rect because the same padlock is drawn at 18px in the bar, 24px on the launcher header and 34px on the lock screen.

**A notice goes where it covers nothing, if there is such a place.** `drawTopBar()` draws it in the title's place; the launcher, Profiles, the first-time setup and Nearby's two naming pages, which have no top bar, each say where (`Game::noticeRect()`, over `NoticePlace.h`: the launcher's header, its pager row or its mark's row, a title's place) and paint that place alone (`drawNotice()`). Each is `drawNoticeBox()`: two short lines beside a bell, and where the words do not fit beside it, without the bell. **`NoticePlace.h` may not hold a place that meets a control**: `test/host/notice_place_test.cpp` tries every panel, both ways up, with every header control there and not. `drawNotification()` is for a screen that names no place, and there is none today: a transient strip along the bottom edge of the panel, full width and `NOTIFICATION_HEIGHT` tall. `notificationRect()` is where the strip is drawn, where a press puts it away, and what the runtime keeps every other painter out of while it is up. It is painted by the runtime **after** the screen has drawn itself, and painted once: while it is up `TftRenderer`'s paint clip leaves its strip out, so nothing a screen draws lands on it, and when it goes the screen is rendered again with the clip turned round, so that the strip is the only thing repainted (`BrainoApp::settleNotice()`). It used to be painted over the header, which hid the header. Nothing accumulates: there is no notification list, because a list nobody clears is furniture.

`TftRenderer::setPaintClip()` is that clip, and it is laid over whatever viewport a screen sets for itself rather than replacing it. The panel driver has one viewport, so the two are resolved into one by `PaintClip::resolve()` -- pure arithmetic in `PaintClip.h`, checked on a desk by `test/host/paint_clip_test.cpp` because the PC build's panel keeps a paint clip of its own and never runs that half. Every viewport here is set with `vpDatum` false, a clip and nothing more, and that is the kind this can cut on any side. Image rows go through a raw window that no viewport clips; `pushPixels()` cuts them to the clip one row at a time, which is how every blit in `Ui.cpp` sends them.

## Keypad

`Ui::Keypad` is the on-screen QWERTY keyboard every text field uses but one:
a console nearby is named on `NamePad.h`'s, laid out for a d-pad (issue 283).
That one's rows are all the full width, because the arrows go round its edges:
the screen says so with `Ui::setWrapStops(true)` (`Stops.h`), and both
selectors then move by `FocusMath::stepOrRound()`. Say it only where a whole
screen is one block of keys -- never where a page turns at the end of a row or
a list scrolls -- and keep every row the full width, or round the edge is not
in line. A change of its layer draws the keys over themselves
(`NearbyApp::drawKeys()`) and clears nothing. `test/host/name_pad_test.cpp`
walks it on every panel. `Ui::Keypad` before that was the only one: there
were two hand-rolled copies before it -- ProfileApp's rename and WifiApp's
password entry -- each with its own grid maths, and a third was about to be
written for naming a Nearby peer.

It is stateless: no draft buffer, no cursor, no dirty flag. The screen owns its
text and decides what a keystroke means; this turns a grid position into a
character and back into a rectangle. `keyRect()` answers both "where do I draw
this key" and "what did the finger land on", so those two cannot disagree --
which is the failure both PIN pads had, drawing DEL and OK below the bottom of
a 240px panel where there was physically nothing to press.

Rows are ragged (10/10/9/7 plus a four-key action row: Shift, Space, DEL, OK)
and centred, because that is what QWERTY is. **It types small letters too**:
the table is the capitals and `lower` turns a letter small, in `keyAt()`,
`hit()` and `draw()` alike. The layer is the caller's, like its draft, and a
name field behaves like a phone -- a capital while the draft is empty, small
letters after the first letter, `SHIFT` turns it over (ProfileRename.cpp). It was capitals only, so the firmware could name a player
"admin" and a person could not. **It is anchored to the BOTTOM of the panel**, above a
`bottomReserve` the caller names -- `FOOTER_BUTTON` for a Cancel at
`screenH-30`, `FOOTER_NONE` otherwise. It used to be placed from the top with a
per-orientation fudge of -2 or -22, which was right for exactly the two
320x240-class panels and left the 4-inch board's keyboard floating 84px above
its own button. Anchoring needs no per-panel constant: the slack lands above
the keyboard, where the caller's text field is.

`topY()` is exposed so a caller places that field against the keyboard's real
top edge instead of guessing. Key width is the thing to know before adding a
caller: 26px on a 320px landscape panel, 42px on the 4-inch, and **20px in
240px portrait**, which is the narrowest target in the firmware and is only
usable because `TOUCH_HIT_SLOP` widens it. Do not add an eleventh column.

## ModeCards -- how do you want to play?

A game with more than one way to play asks with cards (`ModeCards.h`): a
picture of that way, its name, one short line, the player's level where it
has one, and a frame round the way played last. The helper lays out and
draws the card; **the game draws the picture**, in `modeCardPicture()`, in
fills only -- an outline round the same box as a fill is a stop for the
d-pad. The names are one step of the type scale over the lines, and all the
cards of a screen take the same step (`modeCardsLarge()`), measured in the
language of now. The frame is outside the card's own box, because the
selector's ring is drawn inside it, and it is drawn before the card's shadow:
a fill between the two and the card is no stop for the d-pad. Word Search and Mix Bag use it; the next game with
a choice does too, rather than a list of its own.

## TypingPanel -- the keypad's absence

On a board with `GUME_HAS_KEYBOARD`, with the clip-on keyboard found at boot,
the five text fields (a player's name, a Nearby peer's, both admin PIN pads,
the Wi-Fi password) leave `Ui::Keypad` -- or Wi-Fi's own grid -- off.
`TypingPanel.h` holds what they share: `KeypadChoice`, decided by `begin()`
as the field opens and kept for that visit; `Typing::fieldRect()`, the larger
field centred in the space the keypad left; the hint line; and the bottom
row -- the keyboard button at the left, OK at the right, Cancel staying
centred where it was. **The keyboard button is not optional**: it is what
keeps every field reachable by touch with the module off. **Nor is the
keyboard's layout the field's**: the keyboard types only `,` `.` `#` of the
punctuation, so a field that takes more keeps those keys on screen -- the
Wi-Fi password keeps its symbol page's three rows (`WifiPassword.cpp`). `KeypadChoice::lost()` turns the keypad
back on, once, when `Modules::keyboardAnswering()` goes false, and the screen
repaints fully -- the layout changed, so this is a scene change. The button
is a `drawButton()` with a glyph drawn inside it, so the d-pad's selector
finds it like any other control. Without the keyboard macro `KeypadChoice` is
an empty class whose `hidden()` is a constant false and the helpers are
inline no-ops, so the screens need no `#if` and the image carries nothing.
`tools/gen_screens.py` draws three of these screens (`profiles-rename-typing`
and `profiles-pin-typing` in landscape, `wifi-password-typing` in both).

## RowList

`RowList` is the scrolling label/value widget System Info is built from — sections, text rows, meters and a tappable action chip, with scrollbar and clamping.

It holds **fixed `char` buffers, not `String`**, and that is the whole point. It was 48 rows x 2 Arduino `String`s rebuilt on every frame: ~96 long-lived allocations freed and re-made at frame rate, interleaved with every transient `String` the row builders create — close to the worst thing you can do to a heap that cannot be compacted. It now allocates nothing, ever, so there is nothing for a caller to release and nothing to fragment. The cost is `LABEL_MAX` / `VALUE_MAX` caps, which is the right trade: the value column is ~140px and was truncating anyway.

`draw()` clips to the given rect with `setViewport(..., false)`. That is not optional — skipping rows wholly outside the rect still lets the row straddling the top edge draw in full, which smears text into whatever chrome sits above.

Callers keep their own scroll offset and pass it in, so one list can serve several tabs.

`draw()` wipes the rect and paints every row; `drawChanged()` repaints only the rows whose content changed since the last paint. It keeps a 32-bit hash per row (192 bytes) plus the layout, rect and offset they were drawn at, and falls back to a full paint when any of those differ. Changed text rows are overdrawn, not cleared -- the glyphs carry their background and only the tail of an old, longer string is erased -- so a value changing does not blink its row. **After the screen under the list has been cleared, call `draw()`**: the hashes describe pixels that are gone. Nearby is the caller; it rebuilds from live beacon data, where nearly every rebuild is identical to the last.

`RowList` uses `Ui::Rect`, defined in `Ui.h` — `{x, y, w, h}` with `contains(px, py, pad)`. Pass `TOUCH_HIT_SLOP` as the pad for touch targets.

## Country and state artwork

`drawCountryImage()`, `drawCountryImageCentred()`, `drawCountryImageTinted()`, `drawCountryImageScaled()` render flags and outlines from the `map-n-flag` library (supplied by the local `file://` path in `lib_deps`).

Images are 4-bit indexed data in flash, decoded one row at a time through `mnf_row_rgb565()` into a ~200-byte stack buffer and pushed with `pushPixels()` — so a full-screen flag costs no heap and no framebuffer. Keep that streaming pattern if you add new image helpers; buffering a whole image would not fit in RAM.

Note the byte-swap correction applied before `pushPixels()`; dropping it produces colour-garbled output.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
