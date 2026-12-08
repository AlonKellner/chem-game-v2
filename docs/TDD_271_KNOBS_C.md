# TDD 271: the physics knobs, part C: walls, a bath, a probe, a burner; presets (T-KNOB-1)

GAME_SPEC §13.19. The third and last of the process knobs' stages (the roadmap's T-KNOB-1, R-KNOB-1..3;
`docs/roadmap/FEATURE_KNOBS.md` §4 and §7, `docs/roadmap/research/R5_knobs.md` §3.H and §5), on Stage 269's
pipeline and Stage 270's groups.

The user's choices: the plan approved 2026-12-06 (part A the pipeline and the first knobs, B kinetics and mixing, C
walls, heaters and presets); "go ahead with Stage 271" (2026-12-08).

**A lab with no knob set behaves as before.** No edge, no cell and no conductance moves unless a knob is set; every
session and golden record is the same, digest for digest.

## 1. What this stage adds

- **Seven knobs** (`data/knobs.json`, `lab/knobs.hpp`; twenty-two in all), each a process knob, "anytime":
  - H2 `wall.capacity` (a vessel): a massless wall;
  - H3 `wall.conduction` (a vessel): glass of no resistance;
  - H4 `wall.film` (a vessel): nothing between the glass and what it touches;
  - H5 `boil.floor` (a vessel): a hot floor by convection alone;
  - H6 `reaction.heat` (a vessel): isothermal, a bath at the room's temperature;
  - H8 `probe.capacity` (a thermometer): a massless thermometer;
  - H9 `burner.losses` (a spirit burner): its whole heat into the vessel over it.
- **Presets** (`data/knobs.json`'s `presets`, R5 §5): named sets of knobs, each set off together (and on again), from
  the settings and the inspector: their own tab beside the groups'. Only the knobs that exist are in them; what R5 lists
  of later knobs is said in each preset's note.
- No kernel change: every one of these is the lab setting the world's edges and conductances as it already does, and
  Stage 266's masks.

## 2. Decisions

- **H2 is a star's elimination, not new physics.** R5: "the rings frozen and each column cell an edge straight to the
  room, the film, the glass and the outside in series". Freezing a ring closes every edge it has, the burner's and a
  bath's too, so that alone would leave a heated beaker unheated and one in a bath insulated. Here: the rings' edges are
  held off for heat (Stage 266's masks: the glass keeps the temperature it had, its matter untouched), and each ring
  is taken out of the network as a resistor star is: between a cell of its column `c` and a cell outside it `x` (the
  room, the vessel it stands in, a flame), `g_c g_x / G_ring`, `G_ring` the ring's whole conductance to all of them;
  one edge for each such pair, summed over the rings, made at its first need, set each step. What a ring passes
  between two cells of its own column, or between two outside it, is left out: its column's cells conduct between
  themselves, and the glass's own conduction along the wall is gone with its capacity. On again, those edges carry
  nothing, and the rings rejoin at the temperature they kept. The edges it makes are the item's, saved (`bypass` in
  chem-save/2, written where it made any). A first build found them again by a rule (a column cell's edge of no phase
  to the room, a burner or another vessel's column) and zeroed three benches' own edges at their first step, with no
  knob set: syringes, siphon and boyle moved, within resolution (`make verify-check`). Kept by list since; every record
  the same.
- **A massless ring's temperature** is what the films and the outside are worked out at (each a function of the
  glass's temperature): steady between what it touches, by the conductances it has (`massless_k`), so a boiling floor
  is decided at a floor's surface at its steady temperature. From the world's state (its edges' conductances are
  saved), so a loaded lab works it out the same.
- **H3, H4: an ideal joint is `IDEAL_W_K` (10^6 W/K).** The heat network's solve is exact at any conductance (Stage
  116), so "infinite" is a number no step's length tells from it. H3 off: half the glass's resistance nought in every
  film's series (inside, outside, a vessel it stands in) and the glass along the wall `IDEAL_W_K` between rings; on
  again, the built conductance (`ring_link_w_k`, the build's own). H4 off: the film's resistance nought, inside and where
  it stands in another's contents (a powder's bed's too); with H3 off as well, the joint is `IDEAL_W_K`.
- **H5** leaves the floor to Churchill and Chu's convection into the liquid (`into_water`), the nucleate-boiling law
  (`floor_through`) not read; its floor never nucleating.
- **H6 is a bath at the room's temperature, a reservoir of its own** (a cell named "(thermostat)", made at the first
  vessel held isothermal, found by its name in a lab loaded). Not the room: H1 off holds off every edge to the room,
  and a bath is not a loss. Every cell of the vessel's column is joined to it by `IDEAL_W_K`; the reaction's heat
  crosses to it, booked (a reservoir's energy is what it has received: C3). A set point of one's own is a later
  stage's (a bath of its own temperature: a new reservoir).
- **H8 holds a thermometer's every cell off for heat** (its bulb, its glass, its stem) and reads it at what its bulb's
  cell and glass touch outside itself, by their conductances (`probe_k`): its thread where all its mercury at that
  temperature puts it (`thread_at`), so what is drawn and what is read agree.
- **H9 gives a spirit burner's plume and light to the vessel over it**: their conductances added to its edge to the
  vessel's floor, the plume's and the light's own edges held off for heat. Only while a vessel is over it: alone, it
  loses as it does. A burner that is a reservoir (a Bunsen) has no losses modelled.
- **Presets set knobs, and are not knobs**: a preset's row sets each of its members off (the bench's, or an item's in
  the inspector), or, all of them off already, on again. Its members' own rows say what is off. The command `preset`
  is journalled once.
- **Six of R5's eight presets**: textbook ideal, no losses, instant equilibrium, closed system, reversible mechanics,
  isothermal, each of the knobs that exist (its note names the design's later ones). "Ideal solution" has none yet (S1-S3,
  K6 are T-KNOB-2's model knobs); "perfect instruments" is the bench's `readings: "truth"`, not a knob.

## 3. What was measured

| Check | Result |
|---|---|
| `test_knobs_heat.cpp`: H2 | A 100 g beaker at 80 C, ten minutes: massless, 65.80 C, its glass at 80 C to 2e-11 K, 7.43 W through it to the room; with its glass, 67.06 C. On again, its glass moves and nothing passes it by. With the room's loss off too, nothing leaves |
| `test_knobs_heat.cpp`: H2 and a burner | A minute on the burner, massless: its water 20.9 to 74.1 C, its floor's glass at 20 C throughout |
| `test_knobs_heat.cpp`: H3 | A minute on the burner: along its glass 0.0009 K apart with no resistance, 296 K with its own |
| `test_knobs_heat.cpp`: H4 | Two minutes cooling from 80 C, the floor's glass to its water: 0.022 K with neither film nor glass (its lowest water's), 0.60 K with no film, 1.69 K with both |
| `test_knobs_heat.cpp`: H5 | Two minutes on the burner from 95 C: the floor at 357 C by convection alone, 323 C boiling (the water at 100.3 C either way) |
| `test_knobs_heat.cpp`: H6 | A beaker at 80 C at 20 C in five seconds; 0.1 mol of sodium hydroxide poured into 0.05 mol of sulfuric acid: 19.99997 C isothermal, 29.5 C as it is; on again, the bath takes nothing |
| `test_knobs_heat.cpp`: H8 | Stood in 60 C water for two seconds: 59.8 C massless (its bulb's glass touches the water and, over the brim, the room), 28.1 C with its own heat; the water gives it nothing |
| `test_knobs_heat.cpp`: H9 | The combustion bench's flask two minutes over the lamp: 34.7 C with no losses, 24.4 C as it is |
| `test_knobs_heat.cpp`: D2 | A massless wall and an isothermal vessel, saved mid-run, loaded: the same digest, through both set on again |
| `test_knobs.cpp`: on is none | (Stage 269's, over all twenty-two) every knob set on is a lab with none |
| `test_knobs.cpp`: presets | Each names knobs there are; `preset` sets the bench's or an item's off and on again (a lab with none, digest for digest); one of no such id refused (`no_such_preset`) |
| `test_settings.cpp`: presets | Their tab: a row each inside the panel, no knob's row; "no losses" pressed sets its seven (the heat tab says 5), pressed again none; two `preset` commands in the journal, replayed to the bit; held in a published challenge |
| `test_unknowns.cpp`: presets | The inspector's, the bench's and an item's: a row each on the screen; pressed, its knobs off in the file; again, left out |

## Open

- H6's set point: a bath at the room's temperature only.
- H2 on a balloon or a bag (its wall in its own cell): build only, not offered.
- What a ring passes between two cells outside it (a flame's heat through the glass to the room) under H2: left out.
- A massless wall's thermal camera picture: its glass at the temperature it kept.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | GAME_SPEC §13.19 | done |
| 2 | The lab: the seven knobs (walls, the bath, the probe, the burner) | done |
| 3 | Tests: `test_knobs_heat.cpp` | done |
| 4 | Presets: data, the command, the screen | done |
| 5 | Records: every session and golden record the same (`make verify-check`: 71, `make sessions-check`); the knobs' cases under ASan on Linux's runners; the pre-land's CI full gate on 25b9178dd | done |
| 6 | The user's sign-off | signed off 2026-12-08 ("Approved, land 271"); T-KNOB-1 done |
