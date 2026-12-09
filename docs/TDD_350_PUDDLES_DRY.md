# Stage 350: puddles evaporate (T-LIQ-4, part 3)

GAME_SPEC §11 The floor and its puddles; the roadmap's T-LIQ-4 (R-LIQ-4). Stage 265's Open ("A puddle does not
evaporate"), the user's choice of the next stage (2026-12-09: "Puddles evaporate").

## 1. What changes

### The law

A puddle has no air of its own. A vessel's liquid evaporates into the gas over it, in its own cell, and that gas
leaves by its mouth. A puddle's cell is elastic, as large as what it holds, so an exchange edge to the room's air would
draw that air into it without bound (Stage 265). What leaves a puddle goes straight to the room's air instead, at a
sessile drop's rate: diffusion through still air from a cap of the puddle's radius. Hu and Larson 2002 (J. Phys.
Chem. B 106, 1334), eq. 19:

    ṅ = π R D (c_s − c_∞) (0.27 θ² + 1.30)

Their finite elements against Picknett and Bexon's exact solution (1977) agree to under 1 % on average, for θ from 0 to
π/2. The law is exact at both ends: 2π R D Δc for a hemisphere (eq. 20) and 4 R D Δc for a flat disc (eq. 21). Read
from the paper (NASA NTRS 20020063555, the grant's final report, which reprints it): §5.1 and Figure 9.

- **The angle** is the cap's of the puddle's radius and thickness, `2 atan(h/R)`. A small drop is a cap and this is its
  angle; a pancake is near the flat disc. So one law runs from a drop to a puddle with no switch (R-LIQ-8).
- **Each volatile species** of its liquid has its own rate: water to steam, ethanol to its vapour, and so on, each by
  the table's fast change of phase from that liquid to one gas. c_s is the vapour's concentration over the liquid at
  the puddle's temperature: the pressure at which that change of phase stands still at the puddle's activities.
  c_∞ is the vapour's concentration in the room's air at the air's temperature.
- **D** is the vapour's diffusivity in air, from the table (`gas_diffusion`), at the mean of the two temperatures.
- **Either way.** A negative c_s − c_∞ condenses the air's vapour onto the puddle. This happens on a puddle colder than
  the air's dew point, and on salt water whose water activity is under the air's humidity.

### The lab

`set_puddles`, after the knobs, as each step begins (as a pour's move is: before the step, part of its trace):

- **What changes phase.** For each puddle, each of the table's changes of phase from one liquid, or one gas dissolved,
  to one gas (ν −1 and +1: water, ethanol, acetone, cyclohexane, mercury, dodecane; carbon dioxide, ammonia and the
  rest dissolved). Taken where the puddle holds its condensed form or the air holds its gas, and where it is defined
  in the puddle (no dissolved gas in a puddle with no solvent).
- **Its rate** by the law, from the state at the step's start (Stage 213's rule), times the coming step's length, in
  whole quanta, held to what the puddle holds (going) or the air holds (coming).
- **Moved as gas alone**, by one `transfer` through the puddle's own edge to the room's air (`Puddle::vapour`, saved;
  made at its first evaporation). Both ends of that edge are elastic cells, roots of the air, so the step itself moves
  nothing along it. Going, the change of phase runs in the puddle first (`transform(puddle, change, q)`); coming, it
  runs back in the puddle after (`−q`). The puddle never keeps gas, and the air is never given a liquid or a solute
  to make gas of. (In the air the condensing transform broke T1: water from 45 % air condensing onto an acetone
  puddle ran against the air's own affinity.)

**The energy moved.** The liquid's enthalpy, plus the heat of the change of phase as far as the puddle pays it (going)
or is given it (coming): no more than `PUDDLE_MOST_K` of what stays in the puddle, a fifth of what the step's guide
lets a temperature change (0.1 K). The room's air pays or takes the rest. A puddle emptied gives all its energy (T3).

**The temperature the rates are taken at.** The plate under a puddle (`PUDDLE_W_M2K`, Stage 265) holds it where what
it conducts in pays the change of phase's heat: the root of `G (T_plate − T) = Σ L ṅ(T)`, by bisection. A puddle comes
to it over its own time, its capacity over `G`. At a person's pace a step is much shorter, the limit is never reached,
and the puddle cools by itself. A step as long as that time or longer takes the mean over the step of a temperature
on its way from the puddle's own to the plate's balance. So the pace of drying does not hang on the step's length,
though on a long step the puddle reads within 0.1 K of the plate.

A puddle with no liquid left keeps what was dissolved in it, a residue in its cell (still `used`). A puddle with nothing
at all is free, as before.

### What was found

- **A puddle's heat to the plate never followed its size (Stage 265).** `follow_puddles` set each puddle's
  conductance at its end, after its merges' moves, and the world refuses a change of an edge until the step's ledger
  closes (`World::stepping`). So a puddle kept the conductance of its first drops: an 8 mL water puddle 4 cm round
  had 0.022 W/K, not 0.51, and cooled 2.6 K under the room in dry air where the plate holds it at 0.34 K. Now set as
  a step closes, before any move, and again as one begins (`set_puddle_heat`).
- **A move after the step blocks every command.** The first version moved each step's evaporation after the step,
  through an edge made for it a moment. The ledger then held that move until the next step closed. Every disconnect
  in between was refused: the moment's edge stayed open (one more edge each step, without end), and a pour's own
  end could not take its drain off, so a pour of 90 mL past a brim poured the whole bottle (Stage 265's tests caught
  it). Hence the move at the step's start, through one edge a puddle kept.
- **Condensation must pass gas.** Through `HANDLED`, an edge for liquids and solids, the transfer was refused, the
  transform found nothing to condense, and the release build's assert let both pass in silence: the salt puddle in
  saturated air gained nothing. The test now holds the gain (2.8×10⁻⁵ mol of water in ten minutes at 20 °C).
- **A drying puddle must not hold the step short.** The guide holds a cell's temperature to 0.5 K a step where its
  matter changed (`GUIDE_KELVIN`). With the puddle's share of the heat at up to 1 K a step, a shrinking acetone
  puddle's last drops (capacity going to nothing, the rate only as its radius) held every step of the bench at the
  guide's shortest, 4 ms: a test ran three hours. At a fifth of the guide's, the step grows as it would.
- **What dissolved in it leaves too.** A dry-air acetone puddle kept 2×10⁻⁸ mol of dissolved carbon dioxide (from
  the bottle's air) for ever, as a residue: a gas dissolved now leaves by the same law.
- **Acetone in still air.** A 2 mL spill spreads 8 cm round and 0.1 mm thick, a quarter of a kelvin under the room.
  In dry air it is gone within the hour (5.5 mL: 50 minutes). In 45 % air it takes up the room's water as it goes:
  water's activity in acetone is low, so the room's water condenses into it (3×10⁻⁴ to 1.3×10⁻³ mol in 15 minutes).
  A brim-full beaker over it feeds it: cooled by its own evaporation and warmed again, what its acetone grows by runs
  over (1.5×10⁻³ /K, 0.07 mL a kelvin). A real room's draughts take a spill of acetone in minutes (§20,
  `puddle_still_air`).

## 2. Sources

- The law and its coefficients 0.27 and 1.30: Hu and Larson 2002. They go in `data/surface.json`, with an entry in
  `data/sources.json`, a row in `docs/DATA_SOURCES.md`, and a gate test at the paper's own conditions.
  - The source: Figure 9's drop, water at 25 °C, H = 0.38, R = 0.95 mm, h₀ = 0.364 mm, D = 26.1 mm²/s,
    c_v = 2.32×10⁻⁸ g/mm³.
  - What the source states: eq. 21 within 3.6 % of the experiment, and FEM within 1.3 % of Picknett and Bexon in drying time.
  - The test: the law at those numbers gives eq. 19's rate and eqs. 20 and 21 at their ends. Integrated with its contact
    line pinned, it gives a drying time within the source's 3.6 % of eq. 21's.
  - The lab's own water at the same conditions: its D (NIST TN 2279's 0.254 cm²/s) and its saturation give a rate
    within 4 % of the paper's numbers.
- Water vapour's diffusivity and every vapour's: `species.json` (Stage 50, 99, 129); saturation from the table's
  thermodynamics (Stage 256).
- Still air: a simplification (§20, `data/simplifications.json`). A real puddle a few centimetres wide in a room evaporates
  faster, by its own convection and the room's draughts.

## 3. Records

- **pressure** (a bottle's burst into a puddle): its digest moved at command 17, the wait after the burst, as the
  puddle's water now leaves for the room's air. Every reading within its instrument's resolution of the record's: nine
  moved, the most by 0.000337 of one (the flask's conductivity, 0.797885 to 0.797887 µS/cm). Re-made (`make sessions`).
- Every other session, digest for digest as it was. The experiments' golden records: checked on the runners
  (`make remote-check AREA=all`, its long tier `verify_golden.*`).

## Open

- **The lab catches the clock up as a fast speed begins.** Pressed to 600 times just after a hand's pour, the lab's
  steps are still a hand's, and in the sixth frame it takes the span it fell behind by at once: the drying puddle's
  drawing shrinks 4 px of 156 in that frame, against under 0.75 px in every frame after. Every body on the bench takes
  that step; it is the governor's, not the puddle's (the screen test judges the puddle from its thirtieth frame).
- **Stage 265's merges still move matter after the step.** Two puddles that touch are poured into one by
  `follow_puddles`, after the step; until the next step closes, the world refuses any change of an edge, so the
  merge's own edge stays open (one more edge a merge) and a command in between that takes an edge off is refused. A
  merge is rare (once a spill), but the same fix as this stage's moves would suit it: as the next step begins.
- **On a long step a puddle reads near the plate.** Its share of the heat is held to 0.1 K a step, so after a long
  step it reads within that of the plate, though its rate is taken at the plate's balance (an 8 mL water puddle in dry
  air: 19.84 °C read, 19.66 °C the balance). An instrument held in a puddle would read the difference.

## What was done

| Phase | Work | State |
|---|---|---|
| 350.1 | Spec (GAME_SPEC §11), this TDD; the source read (Hu and Larson 2002, Figure 9's conditions) | Done |
| 350.2 | The law in `lab/surface.hpp` (`sessile_rate`, `cap_angle`), its coefficients in `data/surface.json`, sources, DATA_SOURCES row; its gate tests at the source's conditions (`test_surface.cpp`: against Popov's exact solution, 2.3 % at most; Figure 9's drop) | Done |
| 350.3 | The lab: each puddle's liquids and dissolved gases to and from the room's air as each step begins, through its own edge; the plate's balance on a long step; a puddle's conductance that follows its size; tests (the rate within 1 % of the law, acetone gone in dry air and taking up the room's water in damp, ethanol first, condensation onto salt water, a puddle in dry air under the room; Stage 265's tests, a burst bottle's boiling puddle) | Done |
| 350.4 | The screen: a drying acetone puddle at 600 times, frame by frame at a person's pace: never growing, under 0.5 % of it a frame, leaving through nothing (`test_puddles.cpp`) | Done |
| 350.5 | §20's simplification (`puddle_still_air`); the pressure session re-made within resolution; CHANGELOG, ARCHITECTURE; the commit gate; the user's look (signed off 2026-12-09: "Approved, land and proceed") | Done |
