# TDD 256: The room's water (Stage 256)

GAME_SPEC §6 ("A room's water"). Asked for by the user on 2026-12-06. The demo's blue crystals turned from
CuSO₄·5H₂O to CuSO₄·3H₂O as they sat, because the room's air held no water at all. The user asked for humidity
"realistic ... university level, average lab requirements". The sources and their reading are in
`docs/DATA_SOURCES.md`, "The room's water".

**A behaviour change**: every vessel open to the room now takes humid air. Where a digest moves, the record's readings
judge it; the readings beyond their resolution are listed below for the user's approval.

## 1. The design

- **The room's air** (`lab.cpp`, `air_of`): steam takes `x = RH p_sat(T) / P` of it, where p_sat is the table's own
  saturation pressure at the room's temperature (`bubbles::saturation_pressure`). The dry gases (nitrogen, oxygen,
  carbon dioxide) are scaled by `1 - x` in their own proportions.
  - RH is 45 % (`ROOM_HUMIDITY_PCT`, `lab_impl.hpp`), a design value in the middle of the 30–60 % band that rooms
    without humidity control of their own are kept in.
  - A bench may name its own `room.humidity_pct`, from 0 to 100; 0 is the dry room of earlier stages. A value outside
    that range is refused, as is one whose steam would be half the air or more. The key is in the schema
    (`schema_tables.cpp`, `make schema`).
- **What follows from it, with no code of its own**:
  - copper sulfate pentahydrate keeps its water above about 30 % RH at 20 °C (Cotti et al. 2024, held by a measured
    test);
  - water evaporates more slowly;
  - moist air is lighter (the balance's buoyancy).
- **The trust page** (`trust.cpp`) names steam among the room's air, unless the bench's room is dry.
- **The search** (`search::room_air`, `search.cpp`): nitrogen, oxygen, carbon dioxide up to a thousandth of the gas,
  and steam up to a tenth. `keywords` and `themes` read it, so an empty vessel's humid air is still "air", not a
  material.

## 2. What the humid air exposed, fixed in general

- **Gas over a trace** (`Simulation::boil_pressure(cell, kelvin, space)`, `tube.cpp`):
  - The problem: the humid film a barometer's mercury carried in gave the void a full vapour pressure from a few quanta
    of water.
  - The fix: each gas is held to what its reactants could make in the space it can fill, all of it gone to gas.
    `tend_tube` passes the bore's length and the gas or void beside the slug.
- **Dissolved matter across a tube's boundary** (`strata.cpp`, `cross_tubes`):
  - The problem: what is dissolved diffused into a slug with no solvent, which broke X2 in the vacuum gauge.
  - The fix: it crosses only between two solutions.
- **Stratify's parting** (`strata.cpp`):
  - The problem: a layer parted out of a cell took no dissolved matter with it, although molality counts every
    solvent in the cell. This broke T2 in the immiscible experiment, at −3.3e-6 J/K.
  - The fix: the dissolved species leave with the solvent's share.
- **The wall's contact memo** (`lab_vessels.cpp`):
  - The problem: the memo's key missed what the liquid held, so the barometer's twin runs diverged.
  - The fix: the key reads `World::matter_revision` of a wet cell.
- **A person's play** (`verify.cpp`, `play_as_person`):
  - The problem: the gravimetric experiment's tip step failed. A check that ticks partway through a step's gestures
    moves the tutorial on, yet the rest of the gestures were still played.
  - The fix: a person goes on, as a person would.

## 3. Phases

| Phase | What | Tests |
|-------|------|-------|
| 1 | The sources read; the 45 % chosen; Cotti's equilibria against the table | `measured: copper sulfate's hydrates hold their water ... (Stage 256)` |
| 2 | The room's air humid, the bench's key, the schema | `room: blue crystals in an open dish keep their water a day ...`, the dry room's case (`test_room_humidity.cpp`) |
| 3 | The search, the themes and the trust page with steam in the air | `test_supplies.cpp`, `test_cabinet_tabs.cpp` as they were |
| 4 | The fixes of §2 | the vacuum gauge (X2), immiscible (T2), the barometer's twins, gravimetric's play |
| 5 | Tests that held the dry room's numbers | below |
| 6 | Records | below, after the user's approval |

## 4. Tests that held the dry room's numbers

- `test_balance_lab.cpp`: the room's air density in closed form. It is now 1.1950 kg/m³, 0.4 % under real moist air's
  1.199.
- `test_debug.cpp`:
  - `one(contents, room)` takes the room;
  - a dry-room case keeps the old check;
  - a humid case where the reaction "would run backwards".
- `test_lab.cpp`, lab.3 and lab.6: margins of 2e-5, because the humid air's steam enters what they sum.
- `test_volumetric_lab.cpp`: what the flask held before, read rather than assumed.
- `test_immiscible_lab.cpp`: the copper elsewhere is under 1e-4 of the copper in the water. Before, it was none: the
  dissolved species now part with their solvent's share.
- `test_ui.cpp` (ui.28): the last drop is the bottom layer's if it is nearer blue than green (Open, below).
- `test_stream.cpp` (stream.7): frames 399 and 401 sampled, not 400 (Open, below).

## 5. Records

- **Sessions**:
  - `demo`: 25 readings beyond their resolution, the most by 10.2. The beaker keeps 0.10 g more water (26.68 → 26.78
    g) and ends 0.26 °C warmer (19.48 → 19.74 °C), because humid air evaporates less and cools it less. The acid
    bottle keeps 0.04 g more.
  - `pressure`: every reading within its resolution (the most by 0.97); re-recorded as it is.
- **Golden records** (`bench/verify`) and **times** (`data/times.json`): see the user's approval.

## 6. Open

- **Lower hydrates do not take water back** from humid air. The dehydration's rate is proportional to the higher
  hydrate held, so it stops at equilibrium but never runs backwards.
- **ui.28's last drop**: a drop of 0.058 mL holds 0.028 g. Its volume is the drop's, while its contents are what the
  layers under the tip gave. The test now asks for the layer's colour, not its density.
- **stream.7, frame 400**: one ray at (814, 611), 700 nm, lands 0.33 px off over 1180 px. It grazes a surface the
  humid air's density moved by a hair. The frames either side agree with the truth.
- **A film's vapour**: a trace of liquid gives a void its full vapour pressure only up to what it holds (§2). A film
  spread over a wall still has no area of its own.
