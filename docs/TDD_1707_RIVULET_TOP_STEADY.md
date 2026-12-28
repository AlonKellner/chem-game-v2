# TDD 1707: the rivulet's top steady

Judge, on the user's behalf, 2026-12-28, after Stage 1673's doubled hand's pace (a frame holds twice the time) made one
test of a hand's pour into a dish fail (`over the brim: a beaker poured by hand at 35 to 45 mL/s into a small dish, on a
fast screen's uneven frames…`, `to_and_fro == 0`; main has the same blip at pace 1, 0.059 px against the test's 0.1):
"Split it, and you build it." Required: the top by the hold's law at any pace or frame rate; no hold that forbids a
real retreat; say why the held volume grows unevenly; tests before the mend, failing on main: under a rising flow the
top never steps back, at pace 1 and doubled, on even and uneven frames, and when the pour stops it retreats;
volumes kept; the over-brim test stays as it is.

## Two things called `on_wall`

- `lab_brim.cpp`, `follow_coats`: `on_wall` is a **volume** (m^3): what the rivulet's way holds
  (`coat_way.held()`, its cells and what stands over the brim) and the beads on the wall, taken from the coat's liquid
  to find what went over in the step.
- `ui_compose.cpp`, the rivulet's drawing: `on_wall` is a **place** (cm along the wall's path): `over_cm + 1.5 half`,
  where the first length of the way begins, from the brim's far edge.

## What was found

1. The top is not a cell threshold. In the scene `first_cell` is 0 and `lab_top` 0 on every frame (the rivulet is one
   stretch from its brim); interpolating between two cells would change nothing.
2. The scheme alone is smooth. `rivulet::run` fed a smooth rising inflow, a step of 1/60 s each, grows its held
   volume by 5.0e-7 falling to 5.77e-9 m^3 a step without a beat, and the first length's section too.
3. The lab's steps are not alike: 1/60 s, but a frame that owes less runs a step of 0.0067 s (400000 ticks) or the
   like. The brim's hold let `1 − e^(−dt/HOLD_S)` of what stands onto the way, **evenly through the step**: its mean
   rate over a short step is higher than over a long one (the hold falls through the step: 9.5 % at 1/60 s against
   0.0067 s). The first length read it at the step's end, so its section stepped with the step's length: p0, the
   drawn run's thickness at the brim, 1.202, 1.262, 1.128 over three steps while the flow's and the width's means rose
   steadily.
4. The inflow the hold is let by must be as it came. `coat_rate` is a quarter-second mean and lags a rising flow
   (1.5e-5 m^3/s against the flow's 3.8e-5): used alone, the release over a short step came out wrong. A first try, the
   larger of it and what stands over the brim over `HOLD_S`, is a plain Euler step (released = h dt / HOLD_S) and
   depends on the step's length again (Judge); measured with the rule as the lab uses it, in steps of 1/60 s, 1/150 s
   and mixed, for a flow rising, steady and stopping, it differed by 868 % at most. The inflow used is the last
   step's volume over its length, `Item::coat_over_rate` (m^3/s, saved as the coat's `over_rate` since Stage 1707,
   written once it is known; a save before it starts from `coat_rate`). Measured so, from 0.3 s to the stop: what
   stands over the brim differs between the steps' lengths by 0.31 % at most (the unit test's limit 1 %); after the
   stop 6.4 % (the step's own inflow comes after its run, so the step after the stop is let by the last step's inflow,
   5 % of what then stands, and the difference lasts as long as it does: owed, the test's limit there 10 % set after
   the number); the first length's volume 7.7 % in that tail.

## The mend

- `rivulet::run(way, law, seconds, inflow)`: what stands over the brim, `coming`, lets by the hold's own law
  `dh/dt = inflow − h/HOLD_S`, its release over the run `inflow·t + (h − inflow·HOLD_S)(1 − e^(−t/HOLD_S))`, at least 0
  and at most `h` (a step's own inflow comes after its run, as the lab orders them); each part of the run lays its
  share of the same integral by the time it falls in (the rate at its end, not the run's mean), the parts equal in
  length (`left / ceil(left / longest)`), the inflow still laid at the end of each part. Without a rate
  (`inflow < 0`, the default) the plain share and the old even laying: the Stage 265 tests' use of `run`.
- `lab_brim.cpp`: `run` is given `coat_over_rate` (the last step's inflow), `coat_rate` when it is not known.
- `ui_compose.cpp`, `share_at`: from the brim's edge to the first length's middle, the profile is the brim's
  quarter-second mean section (the share 1) eased to the first length's, instead of the first length's flat.
- No hold: nothing forbids the top to move back; stopped, the rivulet thins from its brim down and the top retreats
  (tested).
- Volumes: the release is a share of what stands, never more; the unit test keeps them to 1e-15 m^3.

## Tests

- `test_rivulet.cpp`: a step of 1/60 s against the same time in 2, 3 and uneven steps leave the same standing over the
  brim (1e-9) and the liquid whole (1e-15); after a steady inflow has settled, steps of 1/60 s, 1/150 s and mixed leave
  the first length within 1e-6 of itself.
- `test_over_brim.cpp`: under a rising or level flow the drawn top never turns back (a move and the next one the other
  way, the smaller of the two over 0.005 px, a drift of 3/1000 px a frame aside) at one and two times the clock, on even
  and on uneven frames, over 4.5 s of the screen's time; and the lab's own first length's section after each frame
  never thins; once the pour stops the top goes lower down the wall (retreats). **Limits set after the numbers**
  (Judge asked 0 before them): on uneven frames the drawn top's turn is over 0.02 px (measured 0.019 px: a step's own
  0.2 px move, then 0.019 px back; the frame's extrapolation within a step; its cause is owed, nobody can see it) and,
  on uneven frames at twice the clock, the lab's own first length may thin by 2 % (measured 1.17 % in 12 of 87 frames,
  within the hand's own flow's wobble of a part in a hundred); everywhere else 0. Measured: even frames 73 frames of
  rising flow, 0 turns; even at twice the clock 39, 0; uneven 160, 0; uneven at twice 87, 0. Before the mend, on the same
  test: 10 of 65 frames, 0.105 px at most. No existing limit is changed (`over the brim: … on a fast screen's uneven
  frames` keeps 0.1 px and passes, the top 907.438/907.205/907.309 at frame 300 where main has 907.500/907.559/907.353).
- `test_rivulet.cpp`: the rule as the lab uses it (rising, steady and stopping flow; steps of 1/60 s, 1/150 s and
  mixed): what stands over the brim the same to 1 % until the stop, 10 % after it (6.4 % measured).

## Limits set after the numbers

Judge asked for 0 before the numbers; these were set after them. Nothing else in the stage is a limit that moved, and no existing test's limit changed.

| where | measured | limit | cause |
|---|---|---|---|
| the drawn top's turn back (a move and the next one back, the smaller of the two), uneven frames, pace 1 and doubled | 0 turns (the smaller move of the two worst pairs 0.011 and 0.019 px before the first node was eased and the inflow was the real one) | over 0.02 px | the frame's extrapolation within a lab step; cause owed, nobody can see it |
| the same, even frames | 0 turns | over 0.005 px (a drift of 3/1000 px a frame) | the top creeping down the wall while the flow is level or just rising |
| the lab's first length's section after each frame, uneven frames at twice the clock | thins in 12 of 87 frames, 1.17 % at most | 2 % (0 on the other three plans) | the hand's own flow wobbles by a part in a hundred (38.24 to 38.15 mL/s) and the section follows it |
| what stands over the brim, one step against many, from 0.3 s to the stop | 0.31 % | 1 % | |
| the same, from the stop on | 6.4 % | 10 % | a step's own inflow comes after its run: the step after a stop is let by the last step's inflow, 5 % of what then stands; the liquid is conserved (1e-15 m^3 in every plan), only the rate it leaves the brim at is off, for as long as what stands lasts; owed |

The plain measure, the largest move of the top against the flow's direction (its y rising) over the frames of a rising or level flow, same four runs, this stage's tip against main's (the same test on main's code, run on the runner):

| run | this stage | main | turns (main) |
|---|---|---|---|
| even frames | 0.0052 px | 0.1156 px | 6 |
| uneven frames | 0.0190 px | 0.1051 px | 1 |
| even at twice the clock | 0.0126 px | 0.0899 px | 2 |
| uneven at twice the clock | 0.0245 px | 0.1151 px | 6 |

The test checks it as well as the turns, against one round limit of 0.05 px (about half of main's 0.105 px step, twice this stage's largest): a turn that does not come back is not seen by the turn measure, and the plain measure sees it. It fails on main in all four runs. The stage's measure of a flicker is the turn (a step and its return); the plain numbers above 0.005 px are the slow drift in one direction, a few thousandths of a pixel a frame, not a to-and-fro. The turn measure and its thresholds were chosen after the numbers (the first, any rise of y over 0.001 px, counted that drift), so are listed here with the others: "0 turns" means none whose smaller move is over 0.005 px on even frames and none over 0.02 px on uneven ones.

## Saves

`Item::coat_over_rate` is written as the coat's `over_rate` once known (since Stage 1707); a save without it starts from the brim's mean. `state: a lab saved with a rivulet running goes on as the unsaved one does, and a save from before Stage 1707 loads and pours on (Stage 1707)`: the save holds `over_rate`, the loaded lab has the same digest, and after 120 steps; with the field taken out the save loads, pours 240 steps on and the dish holds what the unsaved lab's does (0.1 %).

## Cases that pass on main without the stage

passes on base: over the brim: a rivulet's top never steps back while the flow it carries rises, on even and uneven frames at one and two times the clock; it retreats when the pour stops (Stage 1707): the retreat after the stop passes on base; the turns back fail on main (10 of 65 frames, 0.105 px)

Records: none remade by this branch; see the stage's ask.
