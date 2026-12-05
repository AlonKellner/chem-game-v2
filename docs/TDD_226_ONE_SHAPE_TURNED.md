# TDD 226: One shape at any turn (Stage 226)

The roadmap's T-LIQ track, T-LIQ-9's second part (R-LIQ-10). **No behaviour changes in the lab**: the lab reads a
level surface (`contents::lying` with no surface `Liquid`), so its law, its steps and every digest are as they were.
What changes is the picture: the shape of a liquid's surface in a turned vessel, now Stage 215's at every turn.

## The request

The user, 2026-12-05, after Stage 215's sign-off: "Fix the tipping jump next". Stage 215's Open: "Upright and turned
meet with a step": a vessel turned kept Stage 172's gathered pool and the level surface with its edges, upright the
sliding shape; tipping a vessel by a milliradian moved a little liquid's footprint by up to half a centimetre at once.

## What was found

- **Two models cannot meet without a step.** Stage 172's turned shape was a level cut with Laplace's edges at its two
  ends, or a gathered pool where that cut was thinner than a puddle; Stage 215's upright shape a foot sliding along
  the glass from the floor's middle. Neither is the other's limit, so any blend between them by the turn is a third
  shape (the user's requirement since Stage 215: "not one effect switched for another").
- **The slide generalises.** Upright, the path along the glass is one side of a symmetric outline; turned, the whole
  outline is one path, from one brim down and over the floor to the other, and the liquid's two feet slide apart
  along it from where the glass is lowest. Upright, the two feet are each other's mirror, and the shape is Stage 215's
  to the last digit.
- **Where the feet start must move smoothly.** The lowest place of a level floor tipped by a hair jumps from the
  floor's middle to its rim. A mean over the glass near the lowest level, weighted by `exp(−rise / l)` within a dozen
  capillary lengths, moves smoothly from the middle (upright, exactly) to the low side as the floor tips.
- **A pool on a floor barely tipped creeps.** Measured: a few millilitres of water on the beaker's floor move 0.05 to
  0.07 cm a milliradian of turn. That is about where a real one lets go: Furmidge's balance of a pool's weight against
  its edge's hysteresis puts the sliding angle of a few millilitres of water on glass near a degree. The model has
  no hysteresis (§20), so it creeps from the first; linearly, with no step (H3 at a tenth of the turn is a tenth).
- **What steps, found by the turn sweep, and how each was taken out:**
  - A held stretch on a tilted floor widened its edge at once: a held edge's width is now Laplace's, eased toward the
    stretch's own over a tenth of a capillary length of hold (`HELD_EASES`); the stretches found in the upright
    frame, a level floor's rounding (1e-9) not a hold.
  - `surface::arc` at no inclination had no width (and 2 l at 1e-7 rad): its width is now the limit, `2 l` (or the
    room), so a spirit's film is continuous through a level floor.
  - A flared brim at 86° stood under the start's sole: the volume the start's sole holds (`sole_less`) is taken off.
  - A foot at a corner with no rise moved its `ask` not at all: `ask` grows by 0.02 cm a radian of the glass's slope
    turned through (`CORNER_PINNED`) as well as 0.03 of the path (`PINNED`).
  - The lip's bound (the edge no deeper under the middle than a puddle's thickness or a capillary length) applied
    only at the brim: a foot sliding up to it took its edge from 0.33 cm down to 0.27 cm at once (75 mL in the
    250 mL beaker at 65°). The bound now eases in by the foot's distance from the brim along the glass.

## What was done

| Phase | Work | State |
|-------|------|-------|
| 226.1 | The outline as one signed path, the start's weighted mean, the two feet's scans (`footing_of`, cached by turn) | done |
| 226.2 | The general branch of `lying` (the sole through the feet, the footprint, false position over `ask`); Stage 215's upright branch and Stage 172's gathered pool removed (`slid_of`, `gathered_holds`, `Lying::to_wall`, `gathered`, `pool_edge`) | done |
| 226.3 | H1's check for the sole (`sole_turn`, `sole_level`, `sole_middle`, `sole_less`) | done |
| 226.4 | The steps the sweep found (above): the held width's ease, the arc's limit at no inclination, the start's sole, the corner's ask, the lip's bound eased | done |
| 226.5 | Tests: a little liquid turned (a pool where the glass is lowest), H3 at a milliradian, H3 over the whole turn | done |
| 226.6 | Docs; the commit gate, the pre-land; the user's look | |

## What was measured

- `surface: a little water in a turned beaker runs to where its glass is lowest ...` (new): the pool's footprint on
  the low side of the floor, mercury's thicker, a spirit's a film along the glass; H1.
- `surface: H3, as a vessel tips from upright nothing of its surface jumps ...` (new): the round flask, the test tube,
  the beaker and the conical flask; water, mercury and a spirit; from a thousandth of the capacity to 95 % by 15 %
  steps; tipped by ±1 mrad and ±0.1 mrad. A tenth of the turn moves it less than a fifth as far (no step). The most
  anything moves at a milliradian (Stage 215's Open measured up to 0.48 cm):

  | Vessel | Water | Mercury | Spirit |
  |---|---|---|---|
  | round flask 250 | 0.0040 cm | 0.0038 cm | 0.0040 cm |
  | test tube 18 | 0.0005 cm | 0.0003 cm | 0.0005 cm |
  | beaker 250 | 0.049 cm (2.3 mL) | 0.056 cm (5.4 mL) | 0.011 cm |
  | conical flask 250 | 0.060 cm (3.3 mL) | 0.069 cm (7.6 mL) | 0.018 cm |

  (the beaker's and the conical flask's: a pool on a level floor creeping, above)
- `surface: H3, as a vessel turns, nothing of its surface jumps ...` (new): the same four vessels, water and mercury,
  at 0.2 %, 2 % and 30 % of the capacity, turned from upright to 1.5 rad by 0.002 rad: H1 at every step, no step moving
  anything more than 0.15 cm (the most: the test tube at 30 %, 0.136 cm at 1.374 rad, where its level crosses the
  round bottom's join), and the largest step no jump: in eight steps over it none moves more than 0.3 of it (the most:
  0.24, the beaker at 30 % at 1.138 rad, the foot reaching the brim).
- Upright, every Stage 215 test as it was (the shape at no turn is 215's).

## Open

- **No hysteresis.** A real pool holds where it was put until its floor tips past a degree or so, then runs; here it
  creeps from the first milliradian (a millimetre for every two).
- **A test tube at 30 % near 79°** moves 0.14 cm in a step of 0.002 rad (continuous: an eighth of the step moves an
  eighth); where the level crosses the round bottom's join the foot runs fast along the glass.
- **What steps the sweep does not see.** The sweep is 0.002 rad; a step smaller than 0.3 of the largest in that cell
  would pass. The same rule as 215's: an eye on the user's screen is the judge.
