# TDD 345: graduations printed on the glass, and a hand's pour to a mark (Stage 345)

GAME_SPEC §12.3 ("A vessel's print") and §13 ("A hand's pace", "To a mark").

The user asked for this on 2026-12-08. The pour bar:

> The UX of hand pouring is nice, but it could be even better, a sort of compromise between free hand pouring and
> accurate pouring. When a hand starts pouring a vertical bar should appear, where the cursor is at the bottom of the
> bar. The bar should have markings of milliliters, where bottom is 0ml and the top is the max ml that the vessel can
> contain. [...] The bar waits for one second [...] the pour starts, with the goal of pouring the full vessel. [...]
> The pour should pour liquid such that the remaining liquid is the target [...] The bar itself shows as if it has
> liquid in it, matching the colors of the liquids in the pouring vessel [...] The cursor should lock onto marks on
> the bar if it's close to them.

Then, on the marks: "there should be no mark beyond the last mark of the vessel, in the beaker case 250ml". And: "add
volume marks to vessels in general, some of them should have marks on the outside of the glass, and I want it to be
visualized. It should look just like the markings of real lab equipment. The bar would reflect and match those
markings. Basically it's a simplified view of the vessel itself, including the markings."

**The user's choices (2026-12-08):**
- The button is held, as now; letting go ends the pour.
- Every pour segment takes 5 s of lab time, whatever its amount.
- The bar runs to the brim.
- The marks are printed on the glass, in the pass.
- The bar is a straight column, linear in mL, with the vessel's own marks.

**Behaviour change:**
- Every graduated vessel's picture changes, and so does a hand's pour that is pressed and held without moving (it now
  begins after the bar's second of stillness).
- What the records' readings moved by, and the user's approvals, are in §4.

## Phases

| Phase | What | Status |
|---|---|---|
| 345.1 | The print as data: `print` on each graduated kind (`data/glassware.json`); the enamels (`data/optics/media.json`); their `sources.json` entries | Done |
| 345.2 | `glass::Vessel::marks`: each mark's volume, height, rank and number, and its height's slope in the piece's print scale. Made at build time (`chem_glassgen`), the same bits as `glass::make` | Done |
| 345.3 | The pour bar: `Hand::Waits`, segments to a target, the bar painted from the vessel's marks and liquids, snapping, the keys; tests, the person's pace on a layered beaker | Done |
| 345.4 | The print in the pass and the truth (one source): `OpticsBody::Print`, `print_at`. Budgets; the GPU's cost | Done |
| 345.5 | The print flat (`ui_flat.cpp`) | Done |
| 345.6 | Records, the person's-pace play, docs | Done |
| 345.7 | The user's look and sign-off | Done (2026-12-09, after four looks: "Looks perfect! Approved") |

## 1. The marks (345.1, 345.2)

| Kind | Lines every | Major | Numbered | Ink |
|---|---|---|---|---|
| beaker 50 / 250 / 1000 | 10 / 25 / 100 mL | — | 10 / 50 / 100 mL | white |
| conical flask 250 | 25 mL | — | 50 mL | white |
| bottle 500 | 50 mL | — | 100 mL | white |
| measuring cylinder 10 / 25 / 100 | 0.2 / 0.5 / 1 mL | 1 / 1 / 5 mL | 1 / 5 / 10 mL | white |
| burette 50 (from its zero line down) | 0.1 mL | 0.5 mL | 1 mL | amber |
| gas syringe 100 | 1 mL | 5 mL | 10 mL | black |
| pipette, volumetric flask | one ring at the mark | | | white |

- None past the nominal volume: the 250 mL beaker's last line is 250, about 30 mL under its brim.
- A vessel's volume has no line at its floor. A burette's and a syringe's scales have their zero.
- **The print's scale.** The lab reads a piece's volume by its marks with an error drawn from its seed
  (`instruments::marks_ml`; a burette's and a cylinder's by its class's tolerance; a pipette's mark at its own true
  volume). So that the print agrees with its readings, each piece's print is off by one scale `f`: a value printed
  stands at its true volume over `f`.
- Each mark keeps `slope`, the derivative of its height with respect to its value times that value. Its height for a
  piece is then `y + slope (1/f − 1)`. To the first order this is within 2e-3 of the height at a 4 % scale (test). It
  lets every piece of one kind and size share one set of marks, as they share one shape.

## 2. The pour bar (345.3)

**Where it lives.** The bar belongs to the screen: `Ui::Impl` (`ui_impl.hpp`), `hand_frame` (`ui_controls.cpp`),
`paint_pour_bar` (`ui_paint.cpp`). The lab is asked `hold`, `pour {from, rate: tilt}` and `unpour` as before. No
command, schema or digest field is new. Plays and tests drive it through the pointer.

**The hand's states.**
- **Approach** ends in **Waits**, not in Pours, when the bar is shown.
- **Waits** holds the vessel at its pouring place.
  - If something ran as it came in (a target changed mid-pour), the stream dies away as a let-go one does. It follows
    the smooth step over `BACK_SECONDS` through `Lab::pour_tilt`, then stays at the tilt where nothing runs.
  - A segment starts once two things hold: the target has been unchanged for `STILL_S` of the screen's clock, and
    the vessel holds more than the target plus 0.05 mL. The segment sets `pour_ml` (what is in the vessel now),
    `pour_to` (the target) and `pour_since = MOVE_SECONDS`.
- **`pour_means`** now pours to a target: it pours `pour_ml - pour_to` on the same smoothstep, and its catch-up aims at
  `pour_to + A (1 - out)`. With `pour_to = 0` this is the old formula, bit for bit.
- **The "never back while held" rule** applies only when the vessel is to be emptied.

**Why each segment starts at `MOVE_SECONDS`.** Before this stage, `pour_since` counted from the press: the 5 s plan
began 0.5 s into the approach, so the first half second of the plan was already behind it when the vessel reached the
lip. Now a segment starts from rest at the lip. Starting the plan at 0 changed the course of a full pour, and Stage
208's layered test failed:
- Its green-then-blue stream showed the front receding where the layers change.
- The cause: at peak flow, 64 mL/s, the top layer's last ~1.25 mL leaves within one lab step. With the plan shifted,
  that step fell elsewhere.

Starting each segment at `MOVE_SECONDS` makes a full pour held still the same course as main's, only 1 s later (the
bar's second). That test's fragility was there before this stage (see Open).

**The bar.**
- It is `BAR_PX` (300) px tall at the screen's own scale, its foot at the press. It shows mL to the brim
  (`glass::Vessel::capacity()`): the 500 mL bottle holds 663 mL to its brim, so 2.2 mL to the pixel; the 50 mL beaker
  about 0.2 mL to the pixel.
- Its marks are the vessel's `marks`, at their true volume `ml / f` (`ItemView::print_scale`).
  - Rank-0 lines are drawn only where they stand at least 2 px apart.
  - A burette or a syringe gets no lock onto its marks, which are too dense; it does lock onto the foot.
- The fill comes from the composed scene (`bar_capture`, `ui_flat.cpp`): each liquid band's colour (`through_code` of
  its `LIQUID_ROW`) bottom-up, against `ItemView::layers`. Where the counts differ, the body's one colour is used.
- Locator names, for tests: `pourbar`, `pourbar:target`, `pourbar:mark@N` (N the printed value).

**The user's first look (2026-12-09)**, three notes, each fixed and tested:

- "The bar doesn't have the values which are visible on the vessel itself." They were drawn: each numbered mark's
  value beside the bar, in the vessel's enamel. But beside the bar is the room's wall (`0xdedede`) and the enamel is
  white, so they could not be read; nor could the target's "N mL left". First they were put on one dark panel with
  the column; the user's second look found it too large and asked for nothing behind the bar: its outline and its
  liquids' colours alone, its writing white edged in black (`BAR_WRITING`, `BAR_EDGE`: eight black copies a pixel
  off), its marks edged in black; and beyond its numbers (`BAR_LABELS` 40 px out), the target's volume, each
  boundary between its liquids and its surface, and "max N mL" at its brim, a note nearer than 14 px to another
  left out. The third look: "max" is the capacity printed on the vessel ("max 500 mL" by the bottle's 500 mark), not
  its brim's; and the line from the pointer to the target, which slanted and ran past the bar when the pointer was
  beyond it, is gone: the target is a level line across the bar alone (`bar_target_y`), on its liquid even where a
  pour's last drops leave a little under the target. The fourth: "The extra markers can hide the base markers, in particular the
  max marker always hides the bar marker which corresponds to it": a note's line ran from the bar out to its text,
  across the numbers' column, and "max" stands by the last mark. Now a note's line is a 4 px stub out of the bar, and
  the vessel's own marks and numbers are drawn last, over everything else of the bar.
- "The cursor height is not in sync with the bar target line." The bar is painted on the screen, unzoomed, but its
  foot and the pointer's height were the room's layout's: with the room seen closer (the user's view was at 2.2x)
  the target moved by 1/2.2 of the pointer's move, from a foot not under the press. Now the bar's foot is the press
  on the screen (`sx`, `sy`) and it follows the pointer's height on the screen (`pointer_screen_y`), only as it moves.
- "The bar target line should be limited to ... 0ml and current ml in vessel." The target is clamped to what the
  vessel holds now, a mark above it not locked onto, and Up stops there; it was clamped to the brim.

**Tests** (`test_ui.cpp`, Stage 345):

| Test | What it shows |
|---|---|
| The bar's geometry and marks | foot at the press, 300 px to the brim, the last mark the nominal volume |
| Held still, to a mark | to the 100 mark: 99.50 by its marks; to the 200 mark: 199.88; the stream stopped |
| Moved mid-pour | stopped at the lip within 0.6 s; nothing runs in the rest of its second; then on to the new mark; a target above what is left runs nothing |
| Snapping | within 6 px the mark, 10 px off the pointer; a move that keeps the target keeps its second |
| Fill and keys | layers' heights; Up and Down by marks |
| The pointer on the screen (the user's look) | at 1x and 2x: the target within the 6 px lock of the pointer under what it holds; over it, at what it holds; Up stops there |
| Its writing, see-through (the user's looks) | every number of the bottle's marks written white edged in black; "max 500 mL" by its 500 mark; nothing filled across the bar over its liquid |
| The target level, on the bar (the user's third look) | the pointer past either side, over the top, under the foot: no slanted line; the target's line across the bar inside its outline, on its liquid |
| Its own marks over its notes (the user's fourth look) | nothing drawn after a mark's number covers it; "500" and "max 500 mL" both written |
| A layered beaker's volumes (the user's second look) | the boundary's and the surface's volumes at their heights; "all", then "100 mL left" at the 100 mark |
| A person's pace, layered | 165.8 mL; a second into a pour to 50, corrected to the 100 mark: 99.96; none of the blue under it poured; every invariant |
| The 5-second plan, the layered stream, the over-brim tests | shifted by the bar's second, otherwise as they were |

**Moved mid-pour, at its peak.** The die-away takes what runs over 0.6 s, so at a bottle's peak flow about 30 mL more
leaves after the move: moved at 157 mL, it stopped at 126. A person correcting a target near what is left at full
flow will overshoot. This is what a real pour's let-go does, and the user asked that the pour "stops until the cursor
stops".

## 3. The print in the pass (345.4, 345.5)

**The design: a thing of the lab, not a surface of the tracer.** The plan was to read a mask where a traced ray meets
the outer glass and end it there, as sediment ends one. Reading the pass changed that:
- That route runs through `trace_one`, `trace_group`, the met records (`met_put`'s codes), `slot_does`, the beams'
  layers and the CPU's twin tracer. An enamel would need its own code in each, and a colour row of its own, and every
  set's ten rows are taken.
- The print faces the eye on the outside of the glass, so it is seen before anything refracts. That makes it the same
  as Stage 52's fill mark, already a bar thing in front of its vessel.

So the print is one thing of the lab (`OpticsBody::Print`) in front of its vessel, on its layer:
- It is opaque, of its ink's surface (the set's `SOLID_ROW`, from `data/optics/media.json`), and lit by the room as a
  slab or a bar is.
- **Its strokes**, ticks and digits alike, are straight segments. `print::strokes` lays them out in the vessel's frame
  in cm, each place on the arc seen at `r sin(s / r)`. `ui_compose.cpp` maps them to the screen each frame: the
  vessel's turn about its pivot, or half a turn when it is upside down. `at_view` then maps them to the view
  (`prints_at_view`, as a sensor's relay is).
- **In the scene**, it is written to the table as a bar with `FORM.w = -1`, and its strokes go into the images buffer:
  a head (the count, the way up the axis, the longest stroke along it), then two vec4s per stroke, sorted by where each
  begins along the axis. The block is written apart from the screens' and the flames' blocks, compared before it is
  copied, as the sensor displays' are. A carried vessel therefore never rewrites a screen's image.
- **In the pass**, `print_at` (inside `thing_at`) binary-searches for the first stroke that can reach a place: one
  whose start along the axis is within the longest stroke's length below it. It then reads those that begin before the
  place, at most `PRINT_TRIED` (64), and returns the greatest of half-width minus distance. `layer_at` samples it at
  4 × 4 places, as it does a bar. The truth reads `layer_at` through the same source.
- **Flat**: each stroke is drawn as a line at least a pixel wide.
- **What it leaves out**: the print on the far side of the glass, seen through the vessel. The print faces the eye,
  and so it is drawn only where the eye meets it first.

**Tests**:
- `test_things.cpp` (Stage 345): the 250 mL beaker's print at 40 px/cm, upright and turned 0.7 rad. Every stroke's
  middle is inked; a numbered line's middle is the ink's reflectance within 5 %; nothing between two lines. Every
  pixel is held against 64 of the truth's rays: worst 4.1 upright and 2.0 turned on the eye metric, under
  `EYE_VISIBLE`.
- `test_glassware.cpp` (Stage 345): a number's strokes are its digits' (180: 3 + 15 + 8). The beaker's 10 lines stand
  at its marks, each its rank's length (as seen, a little shorter), all on its outside. At a scale of 1.04 the 100
  mark stands where 100 / 1.04 mL does. A pipette's ring spans its whole width at its mark; a round flask has none.

**What it costs on the GPU** (`make pass-times BASE=main`, `data/plays/cost.json`, ms per frame, the passes summed,
each mark's median over 3 turns, alternating):

| Mark | main | first | outside its box, a point once | one search a pixel | a stroke a vec4, buckets | `print_at` stubbed |
|---|---|---|---|---|---|---|
| settled | 5.3–5.5 | +0.78 | +0.76 | +0.65 | +0.66 | ≈ 0 |
| carry | 8.4 | −0.16 | −0.16 | −0.12 | −0.30 | |
| pour | 16.2 | +0.36 | +0.03 | +0.01 | −0.14 | ≈ 0 |
| rest | 58 | +1.38 | +0.60 | +0.96 | −0.44 | |
| stir | 24.3 | +6.87 | +4.53 | +4.14 | **+3.53** | +1.5 |
| fast | 11.7 | +2.17 | +1.93 | +1.72 | **+1.41** | ≈ 0 |
| infrared | 3.6 | +1.69 | +1.34 | +1.17 | **+0.75** | +0.1 |
| restart | 9.3 | +1.63 | +0.01 | +0.31 | +0.48 | |

- **First version.** Every traced ray walking a layer called `layer_at` on the print body of its grid cell, as on any
  thing. That meant 16 places, each with a 13-step binary search whose reads wait on one another, then a window of
  two vec4s per stroke.
- **Stubbing `print_at`** (`STUB=print_at`) brought settled, fast and infrared back to main's. So the cost is the
  reading of the strokes, not the source's size, nor the extra body in the layers (that is stir's +1.5).
- **The reads now**:
  - nothing outside the print's box, padded by a sample's width;
  - a ray's point query (a sample under 0.01 px) read once;
  - one search for a pixel's 16 places;
  - one vec4 per stroke (a print's strokes all share one width, the head's);
  - 256 buckets along the axis instead of the search.
  
  Every picture stayed the same through each change, to the last digit of the things test's worst pixel.
- **What is left** is the stirred flask (+3.5 ms; the frame from 36.3 to 39.3 ms), its fast clock (+1.4) and the
  infrared view (+0.75). All three are a graduated vessel's pixels retraced every frame, each of its rays reading the
  print where they cross the print's box. The user decides whether that is accepted (§Open).

**Budgets** (raised in the open, `tools/shader_budget.json`, `tools/pass_budget.json`): 7666 lines of code, 324
functions; `step_pixel` written out 561613. Each pass written out against main's: the beams passes +3.4 % (lean +6.7 %),
the screen pass +4.0 %, the corners +5.6 %, the resample pass +19.6 % (a small pass: 15073 to 18024), 770 more
instructions each. The print is read by `layer_at` and the edge's column (`column_open`) alone, each with one search
for its places, never through `thing_at`: inside `thing_at` the print's loops were written out again under every 4x4
loop that calls it (up to 11.6 % more of the written-out code, for no change in the picture).

**The cold compile on the device** (`make compile-cost BASE=main`, two passes side by side): 290 s on the clock against
main's 250 s (+16 %; 499 s summed against 433). The beams-and-groups pass, the longest, 245.7 s against 211.3. With the
print still read through `thing_at` it was 312 s against 240 (+30 %).

## 4. Records

**Every record is as it was.** On Linux's runners (`make remote-check AREA=all RE='verify_golden|session|^pace_'`, 161
entries) every experiment's golden record, every session's digests and every pace floor hold. The lab's readings
and digests read no pixel of the print, and a hand's pour is the screen's. Nothing was re-recorded.

**Tests whose counts moved** (a print is a bar body, `FORM.w = -1`):
- `ui.2`: the jar carried is the last body but its own print.
- `ui.3`, `wall_pixels.3`: prints are counted apart from bars (`ui.3`: 6 of them).
- `optics.11`: the bench's bodies, its five prints left out.

**O37 and the noise** (`apart.1`). With parts read apart, a cabinet pixel on a print's strokes (156, 556) kept every
part of its state within 1e-12, except its noise: 1.51655647842244 against 1.51655647842078 (1.1e-12 relative).
That noise is the square of the eye's distance between two estimates near each other (`history_take`): the estimates'
own rounding, from the order of a sum's terms, divided by that small distance. O37 now holds the noise to 1e-10 of
itself, and everything else to 1e-12 as before. Its self-test still fires.

**After the sign-off: the train** (2026-12-09). The train with main's Stage 265 (the floor: everything on the bench 3
px higher) failed two entries that passed on the branch before:
- `kept.3`: with every body's colour changed, kept beams save at least 18 rays a pixel. With the print they saved 17.99
  (9807 for 545 pixels): a ray that meets the print ends there, so each pixel traces 19.5 rays afresh against 20.2
  (10602 against 11035; main's at the merge), and its corrections fewer too (795 against 850). The share kept is as
  it was (7.5 % of afresh against 7.7 %). The check now asks 17 a pixel, and kept at most a tenth of afresh.
- `a11y_colour.6`: the fizz flask's copper colour named "white, lightness 86". The colour reader's disc (4 px) was
  at the middle of what the flask holds, and the print's lines start half a label left of the middle: on the floor's
  3 px, a white line and its number fell in the disc. A person reads a colour through clear glass, beside the scale:
  the reader is now there, halfway between the inside's left and where the lines start, at the same height (GAME_SPEC
  §13.18, A colour named). Every test that reads it (`test_a11y_colour.cpp`, `test_a11y_spectra.cpp`) passes.

The full train (eleven branches) failed two more of 345's, found on the branch with main's Stage 351 merged:
- `ui.39` (Stage 208: a layered pour's stream bluer at its lip than down it): at frame 184 the band at the lip was a
  watery green (Ni 0.50 M where the layer is 0.80). A bit of the stream records what it carries from the cell it
  leaves (`made_of`, `lab_pouring.cpp`); where a step drains more than that cell holds, the rest comes up from the
  layer under it within the step, and was not recorded: a step that took 0.309 mL of the top layer and 0.230 of the
  next was a bit of 0.539 mL holding 0.309's solute (Ni 0.456 M). It goes on down the column now (`column_under`),
  and the bit holds both. Stage 351's thinner boundary layers put a step across a boundary at that frame; Stage 208's
  bug, not 351's. `made` is saved, not digested: no digest moves. The layered pour's and the column's tests pass.
- `play_person.1` (Stage 312): counted a flame by the scene's images, which hold the prints' strokes now; it reads
  the burners instead (an open valve, a spirit burner burning).

## Open

- **The print's cost while a graduated vessel is retraced** (§3): +3.5 ms a frame on the stirred flask, +1.4 at 600x,
  +0.75 in the infrared view, +0.66 settled. A cheaper read could skip a ray's crossing of the print's plane where that
  ray left the vessel's own front, or cache each pixel's print coverage with its beam.
- **The layered stream's fragility** (from Stage 208): at peak flow a layer of a millilitre or so leaves within one lab
  step, so where the stream's colour changes depends on where the plan's steps fall. Stage 345 keeps the old course
  (§2), so nothing here moved, but any change to the 5 s plan's timing may bring it back.

## Sign-off

The user signed off on 2026-12-09 ("Looks perfect! Approved, land and proceed"), after four looks at the bar. With it
the questions put at the first look stand as built: the print is a thing of the lab in front of the glass (not a mask
read in the tracer); its enamel stays white on the glass (the bar's writing white edged in black); and its cost on the
GPU (§3: +3.5 ms a frame on the stirred flask, +1.4 at 600x, +0.75 in the infrared view, +0.66 settled; the cold
compile +16 %) is accepted, its cheaper reads Open.
