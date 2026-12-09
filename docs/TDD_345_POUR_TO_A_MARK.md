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
| 345.6 | Records, the person's-pace play, docs | |
| 345.7 | The user's look and sign-off | |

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

**Tests** (`test_ui.cpp`, Stage 345):

| Test | What it shows |
|---|---|
| The bar's geometry and marks | foot at the press, 300 px to the brim, the last mark the nominal volume |
| Held still, to a mark | to the 100 mark: 99.50 by its marks; to the 200 mark: 199.88; the stream stopped |
| Moved mid-pour | stopped at the lip within 0.6 s; nothing runs in the rest of its second; then on to the new mark; a target above what is left runs nothing |
| Snapping | within 6 px the mark, 10 px off the pointer; a move that keeps the target keeps its second |
| Fill and keys | layers' heights; Up and Down by marks |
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

**Budgets** (raised in the open, `tools/shader_budget.json`, `tools/pass_budget.json`): 7618 lines of code (+45), 322
functions (+1). Written out: `step_pixel` 552130 (+0.8 %), the lean beams passes 293577 (+2.2 %), the resample pass
16343 (+8 %, 7134 instructions: +3.8 %).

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

## Open

- **The layered stream's fragility** (from Stage 208): at peak flow a layer of a millilitre or so leaves within one lab
  step, so where the stream's colour changes depends on where the plan's steps fall. Stage 345 keeps the old course
  (§2), so nothing here moved, but any change to the 5 s plan's timing may bring it back.
