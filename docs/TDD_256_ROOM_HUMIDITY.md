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
- **A pour from a vessel with no liquid** (`ui_press.cpp`):
  - The problem: in the gravimetric experiment's person play, step 12's typed 20 mL poured all 20.28 mL, so the beaker
    held only its solid at step 14. Its "pour" then left the panel open, and the next gesture's drag only closed it.
  - The fix: "pour" (or "gently") on a vessel with no liquid tips it over the other and nothing comes. The panel
    closes and the vessel is set back, as after a pour.
- **A vessel's pH and conductivity need a drop** (`instruments.json`, `least_ml` 0.05 mL; `lab_views.cpp`). The
  user's choice: a humid room's dew, and the film a drained vessel keeps, gave readings to tens of records. A probe
  reads a solution of at least a drop, by its solvent's share of the liquid.

## 2b. The copper-ammonia salt in a humid room

The ammine experiment (alum_lab.6/7/8, recorder.1.3) stopped at "Dry on the suction". The ethanol-washed cake cools
to 3–7 °C as it dries, below the humid air's dew point, so it takes water from the air the pump draws through it.
Its ammonia leaves with the air, and the salt dissolves into that water as lower ammines until the solution stands at
the activity model's range (ionic strength 20). There the evaporation was held, so the cake never dried.

What was found, each fixed in general (the user's choices, in order):

- **Ammonium sulfate**, (NH₄)₂SO₄(s): a real solid the liquor's ammonium and sulfate can form (NBS 1982 p. 2-71; S°
  calibrated to the CRC Handbook's 43.3 % at 25 °C; COD 1530066). Alone, it did not free the stall: the liquor's
  sulfate was paired with copper.
- **Brochantite**, Cu₄SO₄(OH)₆(s), the basic copper sulfate a copper sulfate solution gives as its ammonia goes
  (Zittlau et al. 2012's S°; NBS's ΔfG; COD 2006544). The sources are in `docs/DATA_SOURCES.md`, "Basic copper sulfate
  (Stage 256)"; its log K for dissolving in acid, 15.32, lies within the compilations' 15.22–15.44 (a measured test).
  - First a fast equilibrium. That reached far past this stage: a little base into copper sulfate brought brochantite
    down instead of the hydroxide (precipitation.4, .5), plain 0.5 mol/kg copper sulfate put down a trace of it and
    read pH 3.89, and a sealed two-layer flask's settling cycled it against water's neutralisation (P1,
    pressure_lab.5).
  - So it is a rated crystallization with no nucleation (ammonium sulfate's growth a stand-in): in a solution it
    forms as it ages, over days, and a copper sulfate solution keeps clear. It grows only on crystals of its own, and
    the dry-out (below) takes it at its balance at the range's edge, as every crystallization of the solution.
- **A crystal whose ion is taken as it comes** (`sim.cpp`, `settled_reach`). The brochantite the cake carries
  into the 100 mL flask of 1 M ammonia did not dissolve: the copper read 25.17 % (pure 25.86).
  - Its free copper ion's balance there is some 1e-14 mol/L, under a quantum in the flask. With none of the ion,
    its affinity to dissolve is boundless, and a rate's step is asked. But one quantum of the crystal is 4 quanta of
    free copper, already past that balance, so `reach` gave its step's end as nothing.
  - The ammonia takes the copper as its ammine as it comes. A rated reaction whose affinity is boundless while its
    first quantum crosses its balance is that case, and nothing else is. Its step is now judged on the cell as the
    fast equilibria leave it: the rate's step, then eighths of it down to a two-millionth, until one after which they
    leave its affinity in its direction and the cell's entropy at its energy risen (none: nothing).
  - The entropy is needed. With the affinity alone, alum's strict run failed T2 at step 11221: its crystals in the
    dish's alkaline liquor, already saturated with them as aluminate, read a boundless affinity (the aluminium ion at
    nought by its rounding), and 1e9 quanta a step dissolved while the cell's entropy fell by 0.17–0.34 J/K a step.
  - In 1 M ammonia the 35 mg dissolves within seconds. In pure water it dissolves only to its balance (0.05 %: 2e-7
    mol/L of copper). Test: `a crystal dissolving into a solution that takes its ion on as it comes ...`.
- **A leak past the range** (`sim.cpp`, the step's own settling). When the joint solve gave no answer, a cell a
  quantum's rounding past the range had no bound at all (`within_range` returns everything for a cell past it). The
  brochantite dissolved and the water boiled away to its last quantum, leaving 0.7 mmol of ions in 1e-12 mol of
  water. Now a cell past the range takes a reaction that would strengthen it no further, as a rated reaction
  already did (Stage 130). Invariant **X3** (§18): no step carries a solution past the range, or further past it.
  - P1 reads the same hold: on a cell past the range it asks nothing of a reaction that would strengthen it (alum
    saturated at 80–90 °C stands at an ionic strength near 27, its aluminium hydroxide's dissolving held).
  - The settlings' corpus (`native/tests/data/corpus/settled.jsonl`, Stage 149) kept one such leak: line 1232, a
    48 µg film past the range in the separate experiment losing 120,000 quanta of its water to steam. The step
    now holds it, so the line is removed; every other line settles as it was kept.
- **A solution dried out** (`sim.cpp`, `project`; GAME_SPEC §8). The user chose a general rule: a solution's last
  solvent leaving past the activity model's range leaves its ions as the most stable solids they can form, never as
  ions without water.
  - A solution the solve leaves at the range's edge (I ≥ 0.999 of 20) is solved again by a second solver, `dry_solver_`.
    That solver holds the equilibria that trade with no gas, plus the rated reactions that make a solid out of the
    solution alone (the crystallizations: the copper sulfate hydrates, the chlorides, carbonates, acetate, KHP, alum,
    the ammine salt, ammonium sulfate, and copper oxide from cuprate).
  - Its crystallizations come to their balance with the solvent as it stands; the ordinary solve then takes the
    solvent on toward the edge again. A step takes up to eight such passes (`DRY_PASSES`) and ends with the ordinary
    solve (P1).
  - Why not one solve of both: its answer is the corner where the liquid vanishes, and the rounds crawl toward it
    without arriving ("the rounds take next to nothing of their steps").
  - Each pass frees as much water as crystallizing takes: a salt of 6 mol/kg saturated leaves 0.3 of the film a pass.
- **The ammonia-ethanol wash** (`benches/ammine.json`, `tutorials/ammine.json`): the real procedure washes the cake
  with 1:1 concentrated ammonia and ethanol, then with ethanol. A lab procedure uses chilled 1:1 15.0 M ammonia and 95 %
  ethanol, in small portions on the funnel. A patent (RU2251528C1) uses 1:1 ethanol and 25 % ammonia, then
  ethanol-ether. Its ammonia keeps the copper as its tetrammine while the liquor is washed out.
  - The bench gains a bottle of it: 25 mL of 15 M ammonia (16.1 g water, 0.375 mol NH₃) and 25 mL of ethanol (19.7 g).
    Step 15 washes with 10 mL of it; step 17 with 10 mL of ethanol.
  - The bottle is at room temperature, not chilled (a simplification).
- **The result**, strict: the salt collected is 2.426 g, 98.6 % of the 2.4605 g it could make. The cake dries to 2 µg
  of water and holds some 0.06 g of ammonium sulfate and brochantite from its liquor (0.029 g and 0.033 g). The
  brochantite dissolves in the flask's ammonia, and its copper reads 25.91 % (pure 25.86).
- A drained film of salt water in dry air (`test_alum.cpp`): 99.99999 % of its salt as crystals and 54 pg of water
  after a minute. Before, it stood at the edge, its water held.

## 2c. The guide: a dissolved gas

converge.6 (the iodine clock's water taking the room's carbon dioxide for ten minutes in guided steps) stood 1.75
resolutions off, its conductivity 0.916 against 0.924 µS/cm. In the dry room it was 0.96: steam in the room's air held
the last 300 s to short steps, and at 45 % it no longer does. The guided run lagged in CO₂ uptake by 1.8 %, in the
cuvette's gas and in its water alike. What a mouth's exchange brings in, the water takes up at the step's start's
difference.

- The user's choice: tighten the guide. A gas's dissolved form (the dissolved species of a two-term fast equilibrium
  with a gas: CO₂(aq), NH₃(aq)) may change by `GUIDE_DISSOLVED_GAS`, 0.01 of itself a step, against 0.02 for every
  other amount. `Lab::set_guide_limits` scales it with `share`.
- converge.6: 0.861 resolutions, in 31 steps instead of 22. A global share of 0.01 gives the same 0.861, so the
  carbon dioxide alone was what lagged.
- The cost, guided steps over every converge session (and ms):

| Session | Steps at 0.02 | Steps at 0.01 |
|---|---|---|
| demo | 15384 (3427 ms) | 15411 (3393 ms) |
| freezing_point | 1439 | 1439 |
| heating_curve | 178532 | 178532 |
| hydrogen_volume | 1665 | 1665 |
| iodine_clock | 140 | 140 |
| lechatelier, rate, seed, sides, solution_heat, syringes | 125, 93, 290, 415, 309, 94 | the same |

## 3. Phases

| Phase | What | Tests |
|-------|------|-------|
| 1 | The sources read; the 45 % chosen; Cotti's equilibria against the table | `measured: copper sulfate's hydrates hold their water ... (Stage 256)` |
| 2 | The room's air humid, the bench's key, the schema | `room: blue crystals in an open dish keep their water a day ...`, the dry room's case (`test_room_humidity.cpp`) |
| 3 | The search, the themes and the trust page with steam in the air | `test_supplies.cpp`, `test_cabinet_tabs.cpp` as they were |
| 4 | The fixes of §2 | the vacuum gauge (X2), immiscible (T2), the barometer's twins, gravimetric's play; `room: a vessel's pH and conductivity are read of a solution of a drop or more ...` |
| 4b | §2b: ammonium sulfate, brochantite, the leak held, the dry-out, X3, the wash | `measured: ammonium sulfate saturates water ...`, `measured: brochantite dissolves in acid ...`, `a solution dried out: ...`, `invariants: ... X3 (Stage 256)`; alum_lab.6/7/8 |
| 4c | §2c: the guide's dissolved gas | converge.6 |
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
- `test_alum_lab.cpp`, the ammine's strict run:
  - the salt weighed may exceed the ammine salt by 0.08 g, not 0.05: the cake's dried liquor, 0.06 g;
  - the standards' slope is held to Bjerrum's 51.6 within 3 %, not 2 %. It reads 52.66 L/mol. The standards stand
    open in their cuvettes while the cake dries, and longer in the humid room: by the end they have lost 0.33 % of
    their water and a sixth of their ammonia, against 0.14 % in a dry room, where the same play reads 52.24. Main read
    52.12. The sample is read the same way, and its copper holds to 0.2 %.

## 5. Records

- **Sessions**:
  - `demo`: 25 readings beyond their resolution, the most by 10.2. The beaker keeps 0.10 g more water (26.68 → 26.78
    g) and ends 0.26 °C warmer (19.48 → 19.74 °C), because humid air evaporates less and cools it less. The acid
    bottle keeps 0.04 g more.
  - `pressure`: every reading within its resolution (the most by 0.97); re-recorded as it is.
- **Golden records** (`bench/verify`) and **times** (`data/times.json`): see the user's approval.

## 6. Open

- **The wash bottle is at room temperature**: the procedure chills it; a warmer wash dissolves a little more salt.
- **The dry-out's passes**: eight a step at most. A film far past saturation dries over a few steps, not in one.
- **Lower hydrates do not take water back** from humid air. The dehydration's rate is proportional to the higher
  hydrate held, so it stops at equilibrium but never runs backwards.
- **ui.28's last drop**: a drop of 0.058 mL holds 0.028 g. Its volume is the drop's, while its contents are what the
  layers under the tip gave. The test now asks for the layer's colour, not its density.
- **stream.7, frame 400**: one ray at (814, 611), 700 nm, lands 0.33 px off over 1180 px. It grazes a surface the
  humid air's density moved by a hair. The frames either side agree with the truth.
- **A film's vapour**: a trace of liquid gives a void its full vapour pressure only up to what it holds (§2). A film
  spread over a wall still has no area of its own.
