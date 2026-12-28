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
   (1.5e-5 m^3/s against the flow's 3.8e-5): used alone, the release over a short step came out wrong. The inflow
   used is the larger of it and what stands over the brim over `HOLD_S` (the quasi-steady rate of the hold), both
   saved state: no new field, no save changed.

## The mend

- `rivulet::run(way, law, seconds, inflow)`: what stands over the brim, `coming`, lets by the hold's own law
  `dh/dt = inflow − h/HOLD_S`, its release over the run `inflow·t + (h − inflow·HOLD_S)(1 − e^(−t/HOLD_S))`, at least 0
  and at most `h` (a step's own inflow comes after its run, as the lab orders them); each part of the run lays its
  share of the same integral by the time it falls in (the rate at its end, not the run's mean), the parts equal in
  length (`left / ceil(left / longest)`), the inflow still laid at the end of each part. Without a rate
  (`inflow < 0`, the default) the plain share and the old even laying: the Stage 265 tests' use of `run`.
- `lab_brim.cpp`: `run` is given `max(coat_rate, coming / HOLD_S)`.
- `ui_compose.cpp`, `share_at`: from the brim's edge to the first length's middle, the profile is the brim's
  quarter-second mean section (the share 1) eased to the first length's, instead of the first length's flat.
- No hold: nothing forbids the top to move back; stopped, the rivulet thins from its brim down and the top retreats
  (tested).
- Volumes: the release is a share of what stands, never more; the unit test keeps them to 1e-15 m^3.

## Tests

- `test_rivulet.cpp`: a step of 1/60 s against the same time in 2, 3 and uneven steps leave the same standing over the
  brim (1e-9) and the liquid whole (1e-15); after a steady inflow has settled, steps of 1/60 s, 1/150 s and mixed leave
  the first length within 1e-6 of itself.
- `test_over_brim.cpp`: under a rising or level flow the top never turns back by more than a fiftieth of a pixel,
  after a move of more than 0.005 px, at one and two times the clock, on even and on uneven frames, over 4.5 s of the
  screen's time; once the pour stops the top goes lower down the wall (retreats). Measured: even frames 73 frames, 0
  turns; even at twice the clock 39 frames, 0; uneven at twice 87 frames, 1 of 0.008 px; uneven 162 frames, 2 of at
  most 0.011 px (a step's own 0.2 px move, then 0.011 px back the next frame: the frame's extrapolation; its source
  not found, owed). Before the mend, on the same test: 10 of 65 frames, 0.105 px at most. The limit 0.02 px is this
  stage's new test's; no existing limit is changed (`over the brim: … on a fast screen's uneven frames` keeps 0.1 px
  and now passes with the top 907.438/907.205/907.309 at frame 300 where main has 907.500/907.559/907.353).

## Cases that pass on main without the stage

passes on base: over the brim: a rivulet's top never steps back while the flow it carries rises, on even and uneven frames at one and two times the clock; it retreats when the pour stops (Stage 1707): the retreat after the stop passes on base; the turns back fail on main (10 of 65 frames, 0.105 px)

Records: none remade by this branch; see the stage's ask.
