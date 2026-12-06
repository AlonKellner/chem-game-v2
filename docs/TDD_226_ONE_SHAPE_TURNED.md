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
- **What the lab's suite found past the vessel's side** (the pour tests: a bottle poured past 90°, one set upside
  down):
  - **A path that ends at the brims has no place for liquid in a mouth.** The acid bottle upside down: its two brims
    the lowest places, at the path's two ends, the start's mean came to the base (the top), and the 241 mL were drawn
    there. Turned 91° and pouring, both feet ran to the brims and the sole (the mouth's plane, upright in the room)
    was taken the wrong way round: the middle stood 14 cm over the bottle. The outline is now a loop, closed across
    the mouth by open places (no glass, the surface level to them); where the mouth leans over the liquid the middle
    rises MOUTH_HOLDS (1000) times as fast as a foot crosses it, by its lean's cosine, so a foot at a lip stays and the
    liquid stands over it (Stage 172's lip, as it was); facing down, the mouth is a floor. The feet go each way round
    to where their asks meet (each rises its own way round: one place). The bottle upside down: its acid at its mouth,
    the eye metric against the truth 0.52 (it was 1.04 on main).
  - **On a loop, the start's mean saw some glass twice, and glass beyond a ridge joined at once.** A test tube lying
    almost flat (82°): the two ways from the lowest place met round the loop, and the mouth and the upper wall came in
    whole as the brim crossed the reach, a jump of 4 cm. Each place now weighs less as the ridge between it and the
    lowest rises, to nothing at the reach, and the reach is no higher than the loop's top.
  - **Where the liquid starts at a flared lip, the glass's line cuts through the vessel.** The beaker at 126°: its
    lowest place the lip's flare, the sole along the flare took 202 mL of the inside as the start's, and the middle
    stood 4 cm over the level surface. The sole is now level where the feet meet and turns to the line through them
    as they part by a capillary length; it passes through their middle.
  - **The wetted side is noise where the feet are a hair apart.** Taking the sole's under side as the side the wetted
    glass lies on, everywhere, turned it over at 4 nm apart (H1: the whole beaker, or nothing). The room's under side
    is the liquid's but where the sole stands nearly upright (its feet one over the other, a capillary length apart
    or more): there, the wetted glass's.
  - **A pool is a surface whose edges both come down.** A lip's edge comes down at the brim while the other climbs a
    wall: drawn as a pool (the liquid ending at its footprint), 163 rays of 13,200 about the bottle's mouth went
    another way by the pass than by the truth (O9 allows 132); drawn as a surface meeting the glass, 31.
  - **At the brim, Linux's trig put the feet over the section's top.** On GitHub's Linux runners the 30 mL crucible
  upright with 25 to 28.5 mL failed H1 (it held 24.86 or 28.73, nothing between): with both feet at its brim, their
  middle came out an ulp over the vessel's height (the brim's place is the glass's arc's end, through the system's
  `sin` and `cos`), where the section has no radius, so the footprint had no depth. The feet's middle is on the loop,
  between the floor and the brim: it is now read within the section.
- **O9's bound on a ray thrown off a rim.** A ray thrown off the bottle's mouth along 7.4 cm of its acid came 14 µm
    longer by the one tracer than the other (landing 0.11 px apart in 365): O9 held what passes and the chord to a
    thousandth absolutely. Its chord is now held to a thousandth of itself where it is longer than a centimetre, as
    where it lands is held to how far it is thrown (`check_O9`).

## What was done

| Phase | Work | State |
|-------|------|-------|
| 226.1 | The outline as one signed path, the start's weighted mean, the two feet's scans (`footing_of`, cached by turn) | done |
| 226.2 | The general branch of `lying` (the sole through the feet, the footprint, false position over `ask`); Stage 215's upright branch and Stage 172's gathered pool removed (`slid_of`, `gathered_holds`, `Lying::to_wall`, `gathered`, `pool_edge`) | done |
| 226.3 | H1's check for the sole (`sole_turn`, `sole_level`, `sole_middle`, `sole_less`) | done |
| 226.4 | The steps the sweep found (above): the held width's ease, the arc's limit at no inclination, the start's sole, the corner's ask, the lip's bound eased | done |
| 226.5 | Tests: a little liquid turned (a pool where the glass is lowest), H3 at a milliradian, H3 over the whole turn | done |
| 226.6 | Past the side (the lab's suite): the loop through the mouth, the start's ridge fade, the sole level where the feet meet, the room's under side, a pool both edges down, O9's thrown chord relative; a test of a vessel past its side | done |
| 226.7 | Docs (§20's row in `data/simplifications.json`); main merged (Stages 225, 220, 223): the author mode's palette lacked Stage 215's round flask (`lab_tests.author.7` failed on main), now one of its items; the commit gate, the pre-land; the user's look: approved (2026-12-06) | done |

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
  | conical flask 250 | 0.060 cm (3.3 mL) | 0.069 cm (7.6 mL) | 0.017 cm |

  (the beaker's and the conical flask's: a pool on a level floor creeping, above)
- `surface: H3, as a vessel turns, nothing of its surface jumps ...` (new; four ctest entries, a vessel each, 2.6 s
  each): the same four vessels, water and mercury, at 0.2 %, 2 % and 30 % of the capacity, turned from upright to
  1.5 rad by 0.002 rad: H1 at every step, no step moving anything more than 0.15 cm (the most: the conical flask with
  2 % of mercury at its first step, 0.133 cm, its pool creeping; the test tube at 30 %, 0.133 cm at 1.376 rad, where
  its level crosses the round bottom's join), and the largest step no jump: in eight steps over it none moves more
  than 0.3 of it (the most: 0.24, the beaker at 30 % at 1.138 rad, the foot reaching the brim).
- `surface: a vessel turned past its side holds its liquid in its mouth ...` (new): the beaker, the round flask and
  the conical flask at 2.2, 2.8 and 3.14 rad with 5 % and 30 % of the capacity: H1; the middle within two capillary
  lengths of the level surface's, the footprint's middle within a quarter of the cut's half length (and two lengths)
  of the cut's, its half length the cut's to 25 % (the beaker at 2.2 rad: 0.01 cm from the level surface).
- `pour: a vessel set upside down is drawn upside down ...` (Stage 27): the eye metric against the truth 0.52 (1.04 on
  main, where the level surface was drawn).
- Upright, every Stage 215 test as it was (the shape at no turn is 215's).
- The cost: a turn not kept costs the loop's places each way (0.4 to 0.6 ms with H1's check: the sweep's 18,000 shapes
  in 10.3 s); a vessel held turned is asked at one turn a frame.

## Open

- **No hysteresis.** A real pool holds where it was put until its floor tips past a degree or so, then runs; here it
  creeps from the first milliradian (a millimetre for every two).
- **A test tube at 30 % near 79°** moves 0.14 cm in a step of 0.002 rad (continuous: an eighth of the step moves an
  eighth); where the level crosses the round bottom's join the foot runs fast along the glass.
- **Past its side, a liquid moves from one hollow to another at once.** Where the lowest place moves from one hollow
  of the glass to another, the liquid goes with it: the round flask at 105° (its body to its lip, 2 to 5 cm), the
  conical flask at 103° (7 cm), a little in the beaker between 89° and 96° (1 to 2 cm). The level surface the lab reads does the same (its liquid is
  under one level, wherever the lowest place is). A real liquid stays in its hollow until it flows over the ridge:
  that needs what was, which `lying` (pure) has not. Near 90° a little liquid in a test tube or a beaker runs from end
  to end in a few hundredths of a radian (0.3 to 0.5 cm in a step of 0.002 rad, an eighth of it in an eighth: a real
  slide, steep, no jump).
- **What steps the sweep does not see.** The sweep is 0.002 rad; a step smaller than 0.3 of the largest in that cell
  would pass. The same rule as 215's: an eye on the user's screen is the judge.
