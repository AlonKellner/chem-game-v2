# TDD 381: the target bar, the pour bar's companion (Stage 381)

GAME_SPEC §13 ("To a mark").

## The user's request (2026-12-09)

> I want to add a companion to the pouring bar. The pouring bar should appear beside the pouring vessel and should
> indicate the liquid in the pouring vessel. The companion I want is a bar for the target vessel, where it visualizes
> a simplified view of the target vessel, exactly like the pouring vessel bar. It should have the same markings as
> the pouring bar, including the target line, but the target line should be the expected volume after the pour, it
> should be reversly synced to the pouring bar target line, and be in the empty section instead of the filled
> section. If the liquid will overflow, the target line should visually indicate so [...] It should be a simple
> additive volume calculation.

## The user's choices (2026-12-09)

**Placement.** "The bottom of the pouring bar should align with the tip tilt rotation pivot point. The top of the
target bar should be the top of the target vessel. This way - both don't overlap, and signify their corresponding
vessels clearly."

**Driving.** "if the cursor is at the height of the pouring bar, it should move the pouring bar target line, if it's at
the height of the target bar, it should move the target bar target line. Their heights should never overlap, so that
should be non ambiguous. Either way, both should snap to markers regardless of which is the 'driver'."

**Snapping.** Asked whether the target bar should lock onto the target vessel's own marks, the user chose "both".

**Behaviour change.**
- Where the pour bar stands.
- How the pointer's height sets a hand's pour target.
- What the target locks onto.

These are the screen's alone: no lab command, schema, digest or reading moves (§4).

## Phases

| Phase | What | Status |
|---|---|---|
| 381.1 | `Bar` (one bar's geometry), `pour_bar` and `into_bar`, `bar_anchor`; the pour bar moved to the pivot | Done |
| 381.2 | The target bar: its expected volume, `paint_bar` for both (writing mirrored), the overflow's warning, `bar_capture` for both | Done |
| 381.3 | Driving by height, the press's shake, both vessels' marks as stops with the lock's third (`lock_px`), the keys | Done |
| 381.4 | Tests: Stage 345's moved to the new place, seven new | Done |
| 381.5 | GAME_SPEC §13, ARCHITECTURE, CHANGELOG | Done |
| 381.6 | The user's first look: the bars' colours flicker (§5) | Done |
| 381.7 | The user's look and sign-off | Done (2026-12-10, after two looks: "Approved, land and proceed") |

## 1. The two bars

**One quantity.** The hand's target is still `bar_ml`, the true mL to be left in the vessel in hand. At the press the
screen records what each vessel holds (`from0`, `into0`). The target bar's line is what the vessel poured into will
hold: `into0 + from0 − bar_ml` (`into_expected`).

It is fixed from the press, not read live, for two reasons:
- The line holds still as the pour fills the vessel.
- It does not dip by what is falling in the stream or wets the lip.

A new press records both again.

**Where they stand** (`bar_anchor` at the press, mapped to the screen each frame by `sx`/`sy`, so they stay with
their vessels when the room is seen closer):
- The pivot is the vessel's lip tip at its pouring place: `(over.cx() − stream_reach, over.y − LIP_GAP)`, as `drawn`
  places it.
- **The pour bar's foot is at the pivot's height.**
  - It stands on the vessel's side away from what it pours into (`−pour_side`).
  - Its near side is `BAR_GAP` past the circle the vessel's farthest corner turns on. However far the vessel turns, it
    never crosses its bar.
- **The target bar's top is at the other vessel's top.**
  - It stands on that vessel's other side (`pour_side`), `BAR_GAP` from it.
- The pour bar spans `[pivot − 300, pivot]` and the target bar `[top, top + 300]`. With `pivot = top − LIP_GAP`,
  their heights never overlap, and their boxes stand on opposite sides.
- Each bar's writing (its numbers, its notes, their stubs) is on its side away from its vessel. Its marks are
  mirrored too: a bar left of its vessel draws them from its right side. A text's width is taken as 0.58 of its size a
  character, near enough for the screen's font.

**Which side the bottle pours from** is as before (Stage 31), set at the press. It is decided by where the carried
vessel hangs, its grab point under the pointer, relative to the other's middle, not by where it was carried from.
The layout test presses 12 px right of the flask's middle for its "from the right" case.

**The target bar's line.**
- It is drawn at `min(expected, brim)`, green while the pour waits and white while it pours, as the pour bar's is.
- Its note is "N mL after", in the vessel's printed scale.
- Past the brim (`into_spills`: the expected volume plus a powder's room in it):
  - the line is at the brim in `BAD` red, and the outline is red;
  - a red warning triangle edged in black with a "!" stands over the bar;
  - the note is "spills N mL".
- Past its last printed mark but under its brim, the line is amber (`WARN`): its marks will not read it.
- A pour is never refused for any of this (the user's rule: warn, don't refuse).
- A vessel poured into that has no known glass (`glass_of` null) shows no target bar.

## 2. Driving by height, and the lock (`bar_target`)

**Which bar reads the pointer.**
- Above the pour bar's foot, the pour bar reads it: the target is what is to be left, clamped to `[0, held now]`.
- Below the target bar's top, the target bar reads it: what the vessel is to hold after, then `bar_ml = into0 + from0 −
  that`.
- In the `LIP_GAP` between them, the target is the pour bar's foot: all of it.

**The press's shake.** As before, the bar follows the pointer only as it moves, so a press held still pours all of it.
But the press is now on the target bar's height (it is over that vessel). A hand's shake there would set a target
at once. So the bar is read only once the pointer has left the press's height by more than `SNAP_PX` (`bar_armed`;
the keys arm it too).

**The stops** (`bar_stops`), as what is to be left, sorted:
- the foot (0);
- what the vessel holds now;
- the vessel's own marks;
- each mark of the other vessel, at what would leave the other at it.

Each set follows Stage 345's rule: a burette's and a syringe's scales are not stops. The keys step through these
stops.

**The lock's third** (`lock_px`). Both vessels' marks together can stand a few pixels apart. The flask's 25 mL lines
are 11 px apart on the 500 mL bottle's bar, the bottle's own 50 mL lines 22 px. With a plain 6 px lock almost every
height locked onto something, and a target of one's own could not be set: the first test found no free height
within 60 px of the 100 mark.

So a stop locks within `SNAP_PX` and within a third of the way to its nearest other stop, a stop within a pixel of it
counting as one with it. Between any two stops there is room for a target of one's own. A single vessel's marks 18 px
or more apart (the bottle's) keep their full 6 px.

## 3. Tests (`test_ui.cpp`)

**Stage 345's, moved** (their names now end at Stage 381 where their claim changed):
- Its geometry: the foot at the pivot, over the press, the bottle's bar on its far side.
- Its pointer test: the line at the pointer's height on the bar, at 1x and 2x, and where a lock puts it.
- The lock test: a height clear of every stop of either bar is found and is where the pointer is.
- The arrows: they step through the union of both vessels' stops.
- `BarPour` gained the pour bar's foot, `from0`, `into0`, `stops()`, `bar_y`, `expect_at` (the lock rule, `bar_lock`),
  a target and a press offset.

**New (Stage 381):**

| Test | What it shows |
|---|---|
| The bars' places | From the left and from the right, at 1x and 2x: the target bar on the flask's side away from the bottle, the pour bar on the bottle's far side, their heights 5–30 px apart (the lip's gap); both still through 150 frames of pouring |
| The reverse line | At the press, the target line at `into0 + from0`; the pour bar's line moved up between two free heights moves the target's down by `Δ · 663 / capacity(flask)`; its note; the line held still as the flask fills; the flask ends at 106.49 against 106.08 expected |
| Driven from the target bar | At the flask's 100 mark: the target bar's line on the mark, the pour bar's at what leaves the bottle there; the flask ends at 100.39 by its marks |
| Both lock, either driving | 3 px off where the flask reads 100, on the pour bar; 3 px off where the bottle reads 100, on the target bar; each where the lock rule puts it |
| Overflow | The 50 mL beaker (25 mL in it) and the bottle (240.9 mL): 191 mL over the brim. The line at the brim, the outline red, the warning located, "spills 191 mL" in red; at its 50 mark no warning; to all of it again the warning, and the pour runs |
| The press's shake | Shaking ±3 px at the press: the target stays all of it, and the bottle empties |
| A person's pace | To the flask's 100 mark in half a second, shaking ±1 px, its second, a second into the pour (23.3 mL in), corrected to the 150 mark: 151.77 by its marks (within 1 % of the bottle's brim, as Stage 345's); every frame without a failure; both bars gone when let go |

**What moved in Stage 345's layered person test**: it ended at 101.37 mL against 99.96 before, within its 2.5 mL. Its
target now also locks onto the empty beaker's marks.

## 4. Records

Screen only: the lab is asked `hold`, `pour {from, rate}` and `unpour` as before, and no digest reads the bar. None of
the plays moves the pointer while a hand pours: their moves with the button down are drags and a plunger, and
`cost.json`'s pour is held still. So each play's course is as it was. Only the bars' drawn places differ (overlays,
over the pass).

## 5. The user's first look (2026-12-10): the colours flicker

> Overall it looks good, but for one note: The liquid colors on the bars flicker during a pour. Specifically when I
> test when the pouring vessel or target vessel have two layers [...] the bottom layer can take the color of the top
> layer for a moment as the top layer depletes, the target vessel color can become a pale white instead of the
> expected color for moments.

**What was found.** A trace of `bar_capture` through Stage 345's layered pour (a 160 mL two-liquid beaker into an
empty one, the scene made each frame as the host makes it) showed two faults.

**The vessel's own body was missed.** Stage 345 matched it by its address: `bodies[b].item == &view.items[i]`. But
while a vessel fills or empties by a visible amount, its body is a copy of it at the frame's time (`drawn_item`,
Stage 265), not the view's item. So on most frames of a pour, neither vessel's body was found:
- **The target bar** had its colours cleared and found none. It was painted the fallback, `0xc8dcf0`, the pale white
  the user saw: 106 of the pour's frames.
- **The pour bar** kept colours taken before the pour, for a different number of layers. The beaker's view went
  from 4 layers to 6 as its boundaries' diffused bands were listed, then to one.

**The count match.** Where the colours' count and the layers' differed, Stage 345 painted every layer the *last*
colour, the top band's: the bottom layer took the top layer's colour.

**The fix:**
- A vessel's body is found by its id, as an item's body that is not a supply's box (`named`), not a stream of it and
  not its print (`shape == Item`).
- A layer takes its band's colour by its place from the bottom, the nearest band where the scene was made with a
  layer more or fewer (one step's change). It never takes the top's for all.
- The colours are cleared at a press, and kept between scenes otherwise: while the view moves, the scene stands as
  it was made.

**The test.** "A layered beaker poured by hand keeps each bar's liquids in their own colours at every frame" holds
the layered pour, the scene made each frame, through all 520 frames:
- no fill of either bar is the fallback colour;
- the target bar is filled whenever it holds over 5 mL;
- the pour bar's lowest fill is the blue (blue over green) while the blue layer holds over 5 mL under the green.

It failed on 106 frames before the fix.

## Open

- **The pour bar's distance.** The turn's circle keeps a tall, narrow vessel's bar (a measuring cylinder's) well away
  from it upright. If that reads too far at the look, the bound can be the envelope of the vessel's own full turn.
- **Text widths** are estimated (0.58 of the size a character) for the mirrored writing. The screen has no measure of
  a string's width.

## Sign-off

The user signed off on 2026-12-10 ("Approved, land and proceed"), after two looks. At the first ("Overall it looks
good"), the one note was the bars' colours flickering (§5), fixed. My own choices stand as built and were not
objected to:
- the lock's third of the way to the next stop;
- no target until the pointer leaves the press's height by more than 6 px;
- the amber line past the last printed mark;
- the pour bar's distance by the turn's circle.
