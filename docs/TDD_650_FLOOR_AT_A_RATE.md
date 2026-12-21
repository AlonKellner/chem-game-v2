# TDD 650: what comes off its floor rises over its rise time (Stage 650)

GAME_SPEC §11 "What floats" (Stages 485, 645), §12.8 and §18 SM1. Taken from Stage 645's Open section: freezing_point's
step 11 row at 49 s, where the bath's crushed ice comes off its floor and floats in one step. The inbox, on the user's
behalf:

- **Question 88** (A, 2026-12-21): "Ice lifts off the floor over its physical rise time, from terminal rise velocity with
  Newton drag on the ice's own grain size. That is a general law, not a tuned number." The physics (`off_m3`) stays as
  it is; only the view draws the share risen. The guide to take shorter steps while a lift runs, as its general rule.
- **Question 91** (A, 2026-12-21): the guide rule dropped (section 3), the lift held per picture instead, on two
  conditions: the share a picture shows derived from what SM1 lets one picture change, not tuned (section 2); and the
  view's lag at 1x said (section 2).

## 1. The row

freezing_point step 11, the lab's 49 s (13.2 by eye, 6 tiles; Stage 645's walk). The bath's ice stands at the depth that
just bears it: the liquid it needs to float is 60.106 mL, the liquid there 60.136 mL. `floored_of`'s `aground` is yes or
no, so all 78 mL of it is off its floor from one step to the next, and the picture shows it there at once: the floor's
heap gone, the floating heap at the waterline (Stage 645), the stirrer's vortex back (the heap had stood above the
liquid). freezing_ideal's ideal lab shows the same moment at 68 s (step 8, the bath, 17.9).

## 2. The law

**The rise time.** A grain lighter than its liquid rises at its terminal speed: Ferguson and Church's (2004) law, Stokes's
drag and Newton's together (`flocs::fall_m_s`, the settling law of Stage 316, given the buoyant excess upward:
`Lab::Impl::buoyant(.., rising)`), at the grain's own diameter (`particle_diameter`, from its particles and its volume)
in its liquid's viscosity (`chem::cell_liquid_viscosity`). The heap's rise time is the depth it rises through (its
liquid's column, `chem::column_height`, or the glassware's level) over that speed, the mean of its solids' times by
volume (`Lab::Impl::rise_seconds`). In freezing_point's bath: 4.52 cm in 0.43 s (freezing_ideal's: 0.41 s).

**What rises.** When the lab first follows a vessel's solids off its floor (`follow_strata`), and its floor's strata held
some of what now floats, it keeps `Item::Lift`: the rise time, the floor's strata as they lay, the clock. Everything
off the floor of a solid the strata held rises together (what was held up in the liquid rises with what lay: one rise
time). What comes off a floor that never held it (ice formed in a tube's liquid) floats where it is at once, as before.

**Drawn.** `slabs_of` draws what floats as far as it has risen (`yet_to_rise`: of each solid off its floor, all but the
share risen, `ItemView::off_ml` and each slab and layer by it); `item_view` draws the floor's strata as they lay, each
solid in them less the share of it that left as far as it has risen. What is off the floor and what the floor shows sum
to the solids throughout (ctest `float.10`: within 3 %).

**By the clock, a picture at a time.** The share risen goes on by the lab's clock, but no further between two pictures of
the lab than a share of the rise time: `Lift::share`. A picture is a `Lab::stamp`: a run of the lab (a frame's steps,
the ideal lab brought to its real lab's clock, §13.20), a command. Back on its floor for a moment (a liquid at the very
depth that bears it) a lift goes on by the clock, and rises on from where it was.

**The share, from SM1.** SM1 (Stage 526) holds a sample to have moved, not changed, when what it shows lies within
`SmoothMeasure::reach_px` (one pixel) of where the other picture shows it: a picture shifted by a pixel, or by part of
one, is the same picture. What rises moves the edges it is drawn by (the floor heap's top down, the floating heap's
underside and top up) by no more than the depth it rises through. So a picture may show of the rise no more than a
pixel over that depth as the screen draws it:

    share = reach_px / (depth_cm x px_per_cm)

`px_per_cm` is glassware's drawing scale at the bench's fit (the whole bench in view): `glass::PX_PER_CM` (11.75, Stage
71's one scale, on the lab's bench of 28 x 15 squares of 40 px) times the bench's squares' share of 40 px
(`glass::fit_px_per_cm(cols, rows)`). The screen reads the same constants (`Ui::Impl::glass_px_per_cm`, `BENCH`,
`px_scale`), moved to `lab/glassware.hpp` from the screen's own header so that the two cannot part. A screen zoomed in
draws a centimetre over more pixels: there a picture may move an edge by more than a pixel (SM1's walks are at the
fit).

freezing_point's bath, on a bench of 56 x 30 squares (5.875 px a cm): its ice rises through 4.52 cm of brine, 26.6 px,
so a picture shows at most 3.8 % of the rise, and it rises over 27 pictures.

**The lag.** At 1x a frame is 1/60 s of the lab, so the bath's ice is drawn rising over 27 frames, 0.45 s of the screen,
where its physics takes 0.43 s: a view lag of some 0.02 s (question 91 had about 1 s from 1.6 % a picture, before the
share was derived). At the play's 48x it rises over the same 27 frames, 0.45 s of the screen, where the physics would
put the whole rise inside half a frame (36 times its own time). A deeper vessel, or a bench of fewer squares, draws more
pictures. A view lag, kept small; the physics (what is off its floor, its readings) has it off its
floor at once, as Stage 645 had.

**State.** `Item::Lift` (`rise_s`, `elapsed_s`, `share`, `at`; its strata `lift_strata`) is saved and not digested, since
Stage 650 (`data/schema/chem-save-2.json`); a picture's `stamp` and `shown_s` are not saved (a loaded lab's next picture
is another). No digest moves: the physics is as it was.

## 3. The guide's rule, built and dropped

Question 88 had the guide take steps no longer than `GUIDE_AIM` x `chem::GUIDE_SHARE` (0.8 x 0.02) of a running lift's
rise time (6.5 ms in the bath), the guide's own fraction of a step. Built and walked, it does not change the picture:

- A frame at 48x runs 0.8 s of the lab in as many steps as the guide takes, and the picture is taken once a frame: the
  whole 0.41 s rise still fell inside one frame.
- The ideal lab is brought to its real lab's clock in one run (§13.20): it rose whole inside one of the real lab's steps
  (freezing_ideal step 8, the bath, 17.9, stayed).
- It slowed the screen (freezing_ideal's play 31.5 s to 34.0 s), moved the physics' digests (other step lengths), and the
  shifted timing brought new SM1 rows (99 s, 117 s, 263 s, 376 s).

Held per picture, a rise is never drawn at once whatever a frame or the pair does; the guide rule then adds nothing.

## 4. Walked

On this machine, `chem_tool smooth` (rows as Stage 645 left them, but):

| Experiment | Row | Stage 645 | Stage 650 |
|---|---|---|---|
| freezing_point | step 11, 49 s, the bath | 13.2, 6 tiles | gone |
| freezing_ideal | step 8, 68 s, the bath (ideal lab) | 17.9, 4 tiles | gone |

No row is new. The rows left are main's (freezing_point steps 2, 3, 6, 7, 8, 12, 13; freezing_ideal 1, 2, 5, 6, 9) and
the 168 s row Stage 645 named (freezing_point step 12, the stirring's lift; owner: Smooth's next SM1 stage).

## 5. Tests

- `float.10` (`test_float.cpp`, "what comes off its floor rises ... (Stage 650)"): 110 g of crushed ice on a beaker's
  floor in 100 g of water, 300 g more poured in. The first picture shows under 5 % of it afloat; every later one a
  little more, never less, never more than a tenth at once, the floor's and the floating's sum within 3 % of the
  solids; all of it afloat within 400 pictures and not within 20; one 30 s run shows under a tenth of it.
- Stage 645's tests unchanged: a bench set out with its ice already afloat floats at once (nothing lay on its floor).

## 6. Phases

| Phase | What | State |
|---|---|---|
| A | The row; the rise time (Ferguson and Church at the grains' own size) | done |
| B | The view by the clock; the guide's rule built, walked and dropped (question 91) | done |
| C | Held per picture, its share from SM1's reach at the fit | done |
| D | Records (`make smooth-record ID=freezing_ideal,freezing_point APPROVED=1`, run 50754482771: freezing_point's step 11 row gone, nothing new; freezing_ideal unchanged from 645's); the look; signed off by the user (inbox request 93) | done |
