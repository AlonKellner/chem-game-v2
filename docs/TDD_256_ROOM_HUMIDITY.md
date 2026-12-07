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
  - The equilibria solved together (`solve_together`, Stage 63) are held to the range too. The core tests under the
    sanitizers found it (phase.7, solution.14; a release build reports an invariant and goes on): a drain's copper
    sulfate film, evaporated to the edge in a dry gas, had its bisulfate let go as its ions and its copper's hydroxide
    ion as the free ion in one joint step, 20 → 29.9. Each joint extent is now applied only within the range, as a
    round's own; what would pass it is left to the rounds, which stop at the edge.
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
- **The result** with the wash alone (before §2d): the salt collected was 2.426 g, 98.6 % of the 2.4605 g it could make,
  but the cake did not dry within the session: the dew it took in as it chilled held its water (§2d).
- A drained film of salt water in dry air (`test_alum.cpp`): 99.99999 % of its salt as crystals and 54 pg of water
  after a minute. Before, it stood at the edge, its water held.

## 2d. The ammine salt as it is made: what the sources ask

With the wash, the cake still kept some 0.1 g of water at "Dry on the suction". The user asked what makes the real
preparation work ("This experiment works in the real world, find out what makes it actually tick"). The sources were
read in full (`docs/DATA_SOURCES.md`, "The ammine salt's liquor and its drying (Stage 256)"): Brauer, Biltz and Hall,
Horn and Taylor, Mellor, seven teaching manuals, two hobbyists' accounts.

- **No dry room**: every source makes it in an ordinary lab. The washes end with a volatile liquid: ether (Brauer,
  Biltz, woelen) or acetone (Gluon), "to facilitate drying"; the crystals then dry in minutes on the suction.
- **Cold things become wet** (woelen): the chilled cake takes the room's water as dew, and gives it up as it warms.
- **The bench**: a bottle of acetone (150 g); the tutorial washes with 10 mL of it after the ethanol (step 20, "Washed
  with acetone"), runs it through, then dries on the suction until the cake holds under 5 mg each of water and
  ethanol (the user's choice), and lets it come back to the room's temperature before it is weighed.
- **What kept the dew from drying was the model's**: the copper ammines had no Pitzer pair with sulfate, so their
  activities were Debye and Hückel's alone, far too low past an ionic strength of 5. The 90 mg of dew dissolved
  112 mg of the salt (the measured solubility gives 16 mg), and the lower-ammine liquor left at I ≈ 19 held its water
  at an activity of 0.45: it could never dry in the room's air. Brochantite's nucleation, the first suspect, was not
  the cause.
  - Each ammine (n = 1 to 4) is given copper sulfate's pair with sulfate (Pitzer and Mayorga 1974), the 2:2 sulfates'
    being alike; none is measured for an ammine. The salt's S° is calibrated again to its solubility under the pair:
    385.50 (from 398.28), Brauer's 18.5 g in 100 g at 21.5 °C held (`measured: tetraamminecopper(II) sulfate saturates
    water at Brauer's ...`).
- **The result**, strict: the cake chills to −1.5 °C as the acetone leaves, takes up some 86 mg of dew, and dries
  within about half an hour. The salt collected is 79.2 % of what it could make (the sources: 76 to 96 %); the
  ammine's pair keeps some 11 g/L of it in the cold half-ethanol liquor. Its copper reads 25.92 % (pure 25.86), the
  standards' slope 52.52 L/mol. At a person's pace the experiment takes about 20 minutes (19 on main).
- **A syringe pushed all but empty** (closure.10, Stage 89's random hands): a conduit's crossing took each species'
  share rounded down, so a syringe pushed to its last two quanta of water kept one hydrogen and one hydroxide ion in
  them, an ionic strength of 27.75, which no settling could solve (X3 fired). A crossing now takes each species'
  share to its nearest quantum, so what stays keeps what crosses' composition, and the most plentiful species gives
  back what that rounding took past the share's mass (F1: no more than the conduit's law passes).
- **The settlings' corpus**: the ammine's lines, harvested again (`tools/corpus.py --to ammine=21 ammine`, the
  others' lines kept as they were). Its play with the solve off stops at step 22 on P1 (Open, §6), so it is harvested
  to step 21. The sample's size left out one line each of 30 other experiments. `equilibrium.3`'s floor of lines
  within 2 quanta of the settling is 915, from 940, by the sample alone: 163 of its 197 ammine lines are where the
  settling stops short of the balance (133 of 170 before), and of the others' lines the share within 2 is as it was
  (72.6 % against 72.4 %).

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

## 2e. The guide: a liquid's trace, by its cell's measure

After the records were re-made, six pace floors stood slower than their records. Each was held by the room's water
as a trace: a film too small for any reading, held to 2 % of itself a step.

| Experiment | Steps on record | Steps with the humid room | Limited by |
|---|---|---|---|
| heating_curve | 2775 | 24963 | the cubes' dew and its freezing; the cubes' hidden heat |
| alum | 24439 | 40039 | the crucible's last film; the dish's ethanol vapour |
| torricelli | 471 | 936 | the jar's water, the gauge's steam |
| charles | 509 | 803 | the syringe's water |
| molar_volume | 916 | 1260 | the flask's CO₂(aq) (§2c's 1 %) |
| seed | 2226 | 2598 | other |

- **heating_curve**: ice at 0 °C in damp air. The air's water condenses on the cubes as a film of water (the fast
  equilibrium with steam is the liquid's: ice has no vapour equilibrium of its own). The film freezes as it forms
  (`water_freezing`, a crystal already there). Two rules held every step at 1/240 s:
  - the film grew by 2 % of itself a step, from a few hundred quanta to ten million (0.2 mg), and froze back;
  - the freezing asked more than the film held each step, and Stage 125's rule (a rate that asked more than its
    cell held: the step too long for it) cut the next step to the least.

  With the room dry, the run's steps are the record's (582 at most in a sample).
- **The user's choice**: a general rule, not a refused case. A trace no reading resolves is held by its cell's
  measure:
  - `GUIDE_TRACE` (0.01, `GuideLimits::trace`): a liquid under 1 % of its cell's matter (in quanta) changes by
    `share` of that 1 % a step, not of itself. A dissolved species keeps its own share (a solution's probes read it
    by concentration), and so does a solid;
  - a rate held short because it used up such a trace (`Simulation::Short::trace`) cuts no step.
  - Tried and dropped: a solid held the same way. The demo's flask, hot after boiling, turns its first trace of
    pentahydrate crystals to the trihydrate; not held short, a step of 2 to 4 s used them up whole, and the salt
    stopped growing for a step until it nucleated again (its notice twice: `demo_record.1`). A solid's first grains
    are what its salt grows on.
  - Tried and dropped: a dissolved species held the same way where its whole solution is under that 1 % (a cake's
    last film of liquor). It took alum's slowest sample from 2,040 steps to 1,761, and its cake dried 447 s later
    on the suction (its bath 8.8 g less ice by the end). Nothing showed the later drying was nearer short steps',
    so it is left out.

  The new test: ice cubes in the room run 30 s in 24 steps (3,601 at short steps) and read within 0.0003 g and
  0.0002 K of short steps (`guided: a liquid's trace is held by its cell's measure ...`).
- **After it**: `pace_heating_curve` passes its record as it stands (2,614 steps to its 2,775). Five floors are
  re-recorded (`tools/pace_survey.py` three times, `check_pace.py --record`, the slowest CPU of the three; the user's
  choice: re-record what is left). Steps, and the worst sample's lab seconds a CPU second:

| Experiment | Steps, record → now | Worst, record → now |
|---|---|---|
| alum | 24439 → 42539 | 18.0 → 3.0 |
| charles | 509 → 567 | 338.1 → 241.2 |
| molar_volume | 916 → 1260 | 123.2 → 92.5 |
| seed | 2226 → 2598 | 250.1 → 284.8 |
| torricelli | 471 → 566 | 41.5 → 19.7 |

  molar_volume is held by the flask's CO₂(aq) at §2c's 1 %; seed's extra steps are its seven more samples (43; the
  play's waits are longer in the humid room).
- **alum is slower by its cost a step, not its steps** (Open, §6). Against the merge base, sample for sample, its
  steps are the same but in the crucible's last minutes of drying (2,040 steps a sample against 60). Its equilibria
  take 57 % of a step against 11 %. The beaker the alum was made in keeps, after the liquor is poured off, a film
  of 3.4 µg of water holding potassium, sulfate and bisulfate ions, some 24 mol/kg. Dry, the film's water went to
  the room; at 45 % its water stays. The film is past the activity model's range, and §2b's dry-out crystallizes
  nothing from it: the tables hold no potassium sulfate or bisulfate solid. Each settle takes three solves at the
  edge (0.45 ms; 0.016 ms for the play's other cells), 206 s of the play's 240 s of settling.

## 3. Phases

| Phase | What | Tests |
|-------|------|-------|
| 1 | The sources read; the 45 % chosen; Cotti's equilibria against the table | `measured: copper sulfate's hydrates hold their water ... (Stage 256)` |
| 2 | The room's air humid, the bench's key, the schema | `room: blue crystals in an open dish keep their water a day ...`, the dry room's case (`test_room_humidity.cpp`) |
| 3 | The search, the themes and the trust page with steam in the air | `test_supplies.cpp`, `test_cabinet_tabs.cpp` as they were |
| 4 | The fixes of §2 | the vacuum gauge (X2), immiscible (T2), the barometer's twins, gravimetric's play; `room: a vessel's pH and conductivity are read of a solution of a drop or more ...` |
| 4b | §2b: ammonium sulfate, brochantite, the leak held, the dry-out, X3, the wash | `measured: ammonium sulfate saturates water ...`, `measured: brochantite dissolves in acid ...`, `a solution dried out: ...`, `invariants: ... X3 (Stage 256)`; alum_lab.6/7/8 |
| 4c | §2c: the guide's dissolved gas | converge.6 |
| 4d | §2d: the acetone wash, the ammines' pair with sulfate, the crossing's nearest quantum, the corpus again | `measured: tetraamminecopper(II) sulfate saturates water at Brauer's ...`, alum_lab's ammine strict run, closure.10, corpus.1, equilibrium.3 |
| 4e | §2e: a liquid's trace by its cell's measure; the pace floors again | `guided: a liquid's trace is held by its cell's measure ... (Stage 256)`; ctest `pace_*` |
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
- `test_ui.cpp` (ui.9, the demo played with the pointer alone): its copper sulfate counted in every hydrate, as the
  pentahydrate (10.4 g; over 8). The play heats the flask on toward dryness, and its last solution dried out hot leaves
  2.1 g of the monohydrate beside 7.4 g of the pentahydrate, which takes no water back from the room (Open). The demo's
  own session ends with 10.06 g of the pentahydrate and none of it.
- `test_ui.cpp` (ui.28): the last drop is the bottom layer's if it is nearer blue than green (Open, below).
- `test_stream.cpp` (stream.7): frames 399 and 401 sampled, not 400 (Open, below).
- `test_alum_lab.cpp`, the ammine's strict run:
  - the salt weighed may exceed the ammine salt by 0.08 g, not 0.05: the cake's dried liquor, 0.06 g;
  - the standards' slope is held to Bjerrum's 51.6 within 3 %, not 2 %. It reads 52.52 L/mol (52.66 before §2d). The standards stand
    open in their cuvettes while the cake dries, and longer in the humid room: by the end they have lost 0.33 % of
    their water and a sixth of their ammonia, against 0.14 % in a dry room, where the same play reads 52.24. Main read
    52.12. The sample is read the same way, and its copper holds to 0.2 %.
  - (§2d) the salt held is over 75 % of what the copper could make (the sources' 76 to 96 %), and the cake dries
    to under 5 mg of water and of ethanol.

## 5. Records

Re-made on this Mac after main was merged (Stages 267, 274, 275, 279), with the user's approval to re-record them all
(2026-12-07, "Yes, re-record all"). Readings are judged in their instruments' resolutions (a relative resolution as a
share of the larger value).

- **Sessions** (`make sessions APPROVED=1`):
  - `demo`: 29 readings beyond their resolution. The beaker keeps 0.10 g more water (26.68 → 26.78 g) and ends 0.26 °C
    warmer (19.48 → 19.74 °C): humid air evaporates less and cools it less. The acid bottle keeps 0.04 g more. The
    condenser's pH and conductivity (5.83 and 0.85 µS/cm) now read nothing: it holds only dew, under the drop a probe
    needs (§2).
  - `pressure`: every reading within its resolution (the most by 0.97); re-recorded as it is.
- **Golden records** (`make verify-record APPROVED=1`): 72 experiments, every one played to its report. 41 move beyond
  resolution. Every report's answer is within 1 % of its truth but four, each as far as on main (dumas's molar mass
  45.26 → 45.50 against 58.08, specific_heat's 0.932 → 0.936 against 0.897, vinegar's pKa 4.698 → 4.695 against 4.76
  and its acid 0.7116 → 0.7154 against 0.7065). The most moved reading of each:
  - alum: 538 beyond; the most 12937.8: step 19: Dry on the suction, bath water l g: 257.932 → 387.31
  - ammine: 306 beyond; the most 966.5: step 19: Until it has run through, ethanol ethanol l g: 166.29 → 175.955; lines 36 → 38; new ['step 18: Washed with ethanol', 'step 20: Washed with acetone', 'step 21: Until it has run through', 'step 22: Dry on the suction', "step 23: Back to the room's temperature", 'step 24: Weighed', 'step 25: Off the balance', 'step 26: The volumetric flask, tared', 'step 27: About 0.3 g of your salt', 'step 28: Dissolved in ammonia', 'step 30: To the mark', 'step 31: A cuvette of it', 'step 32: The spectrophotometer', 'step 33: The blank', 'step 34: The 0.0050 M standard', 'step 35: The 0.0100 M standard', 'step 36: The 0.0150 M standard', 'step 37: The 0.0200 M standard', 'step 38: Your sample']; gone ['step 18: Washed again', 'step 20: Dry on the suction', "step 21: Back to the room's temperature", 'step 22: Weighed', 'step 23: Off the balance', 'step 24: The volumetric flask, tared', 'step 25: About 0.3 g of your salt', 'step 26: Dissolved in ammonia', 'step 28: To the mark', 'step 29: A cuvette of it', 'step 30: The spectrophotometer', 'step 31: The blank', 'step 32: The 0.0050 M standard', 'step 33: The 0.0100 M standard', 'step 34: The 0.0150 M standard', 'step 35: The 0.0200 M standard', 'step 36: Your sample']
  - antacid: 45 beyond; the most 291.2: step 14: The first lasting pink, base water l g: 344.188 → 347.1
  - bell_jar: 16 beyond; the most 155.7: step 2: Pump it down, jar celsius: -2.83113 → 12.7393
  - buffer: 41 beyond; the most 326.1: step 9: 25 mL of it, and 25 mL of water, a water l g: 23.3353 → 26.5961
  - carbonate: 1 beyond; the most 12.3: step 5: Until it is black, dish celsius: 502.648 → 501.422
  - carbonate_curve: 42 beyond; the most 615.6: step 4: Fill the burette, burette water l g: 53.2668 → 59.4226
  - charles: 5 beyond; the most 2.2: step 6: It expands, s celsius: 70.2275 → 70.0104
  - conductivity: 68 beyond; the most 1157.5: step 10: Well past the end point, flask water l g: 226.407 → 214.832
  - copper_cycle: 139 beyond; the most 100.4: step 6: Sulfuric acid, beaker water l g: 42.9652 → 43.9688
  - demo: 23 beyond; the most 41.7: step 8: Wait for the malachite to break down, flask celsius: 427.44 → 423.266
  - dumas: 57 beyond; the most 182.8: step 4: A little of the unknown, flask uS/cm: 2.34382e-06 → 2.72734e-05
  - electroplating: 3 beyond; the most 1.4: step 6: Switch off, beaker water l g: 149.971 → 149.985
  - freezing_point: 10 beyond; the most 8.6: step 14: Frozen, bath water l g: 82.6778 → 82.764
  - gravimetric: 276 beyond; the most 847.4: step 11: Until it has run through, beaker water l g: 21.7357 → 30.2095
  - hardness: 36 beyond; the most 749.0: step 8: Until it turns blue, edta water l g: 438.151 → 445.642
  - heating_curve: 35 beyond; the most 77.0: step 10: Ice warming, cubes celsius: 12.8601 → 5.16374
  - hydrate: 18 beyond; the most 19.0: step 7: Until it is white, warning 3 s: 8.26193 → 27.253
  - ksp: 155 beyond; the most 412.0: step 18: Until the pink is gone, burette water l g: 32.1996 → 36.3193
  - magnesium_oxide: 19 beyond; the most 8869.0: step 13: Off the heat, crucible celsius: 1836.64 → 2723.53; lines 21 → 20; gone ['step 12: Until it is all oxide']
  - mixtures: 20 beyond; the most 11.2: step 1: Your guess, ethanol uS/cm: 3.88821e-05 → 4.11827e-05
  - mountain: 2 beyond; the most 1.1: step 1: A laboratory 3 km up, beaker uS/cm: 0.456856 → 0.454422
  - precipitate: 5 beyond; the most 2.6: step 7: Acid on the oxide, beaker water l g: 90.6609 → 90.6872
  - quota: 32 beyond; the most 20.5: step 12: The liquor through, flask celsius: 29.6538 → 31.6996
  - rate: 6 beyond; the most 3.5: step 10: Until the warm oxide is gone, hot celsius: 60.0249 → 60.3737
  - redox_titration: 108 beyond; the most 788.4: step 19: Nearly there, thiosulfate water l g: 342.041 → 349.925
  - seed: 2 beyond; the most 1.5: step 7: The excess is out, stirred water l g: 49.5907 → 49.6057
  - separate: 5 beyond; the most 4.5: step 5: Pour it through, flask celsius: 18.5621 → 19.008
  - siphon: 19 beyond; the most 106.9: step 3: Draw the air out, low water l g: 20.6198 → 21.6891
  - solubility: 75 beyond; the most 5.1: step 12: Until the last crystal goes, b7 uS/cm: 4577.42 → 4460.77
  - standard: 4 beyond; the most 4.4: step 9: The pipette away, the second flask to its mark, water water l g: 276.207 → 276.25
  - standardise: 1 beyond; the most 1.2: step 4: Water, stirred, flask uS/cm: 192.405 → 193.542
  - syringes: 10 beyond; the most 2.8: step 3: Push the air, water_b kPa: 101.518 → 101.239
  - thermometer: 6 beyond; the most 2.2: step 5: And read it, cold water l g: 160.875 → 160.897
  - titration: 17 beyond; the most 30.8: step 10: The end point, flask pH: 8.08424 → 7.77673
  - titration_curve: 11 beyond; the most 4.4: step 9: Past the end point, burette water l g: 28.831 → 28.8752
  - torricelli: 9 beyond; the most 155.3: step 3: Let the air back in, jar celsius: 56.3047 → 40.7735
  - vinegar: 48 beyond; the most 747.8: step 13: Past the end point, burette water l g: 41.1148 → 33.6366
  - yield: 85 beyond; the most 108.3: step 12: Until it has drained, flask water l g: 68.9594 → 67.8768
  - Within resolution: activity_series, battery, beer, boiling, boyle, calorimeter, capillary, combustion, crystal_violet, dilution, divider, fizz, flames, galvanic_cell, hydrogen_volume, iodide_electrolysis, iodine_clock, kc, lechatelier, manometer, molar_volume, neutralisation, oil_and_water, peroxide, prepare, qualitative, rates, salts_ph, solution_heat, specific_heat, vacuum, vapour.
  - The answers that moved most: ammine's yield 99.2 → 79.2 % (§2d: the sources' 76 to 96 %), alum's 94.1 → 96.8 %,
    vinegar's end point 17.79 → 17.885 mL (its truth 17.68 → 17.75), conductivity's 11.86 → 11.91 mL (truth 11.81).
    The water readings that move by grams are of bottles, burettes and baths, how much a play filled or drew, not
    what it found. magnesium_oxide's "Until it is all oxide" is met within the step before it, so its line is gone;
    its answers are as they were.
- **Times** (`make times-record`, `data/times.json`): alum 35 → 38 minutes (1693.5 → 1874.7 s on the screen),
  ammine 19 → 20 (the acetone wash; 595.9 → 591.0 s on the screen, 533.5 → 588.0 s reading), gravimetric 12 → 11,
  ksp 19 → 18, solubility 80 → 79; the rest within a few seconds.
- **Test records**: `state.1`, the demo's save near its end loads to Stage 256's digest (df1b9a12..., from
  8e1e06b7...); `demo_record.1`, `lab.14.*`, `record.1`, `tables.1`, `times.2` and `pressure_session` read the records
  above and pass as they are.

### Again, after §2e (the user's approval, 2026-12-07: "Re-record")

- **Sessions**: `demo` within resolution (840 readings moved, the most by 0.029 of one); `pressure` as it was. Both
  re-recorded.
- **Golden records**: 8 beyond resolution, 6 within (charles, fizz, freezing_point, gravimetric, hydrogen_volume,
  peroxide), the rest digest for digest. The most moved reading of each beyond:
  - alum: 941: step 19, the bath's water 387.31 → 396.72 g (its cake dries later on the suction: the bath melts on)
  - heating_curve: 109: step 10, the ice's meltwater 5.06 → 6.15 g
  - ksp: 46: step 22, the acid bottle's water 313.06 → 312.60 g
  - copper_cycle: 34: step 12, the funnel 67.86 → 64.50 °C
  - torricelli: 25: step 2, the dish's mercury 633.91 → 634.16 g
  - demo: 20: step 8, the flask 423.27 → 421.24 °C
  - bell_jar, dumas: 6.8: the jar's conductivity 0.078 → 0.075 µS/cm; the bath's water 731.73 → 731.80 g
- **The reports**: every answer within 0.04 % of what it was. Alum's "about 1 g" heated is 0.921 → 1.014 g, and its
  water given off moves with it (0.420 → 0.462 g, the same share).
- **Times**: `make times-check` as they were.
- **After main was merged** (Stages 278, 282 to 289): `bell_jar` and `torricelli` within resolution (main's own);
  Stage 282's two experiments, recorded on main without the room's water and re-recorded here, as agreed with its
  session: `boiling_point` within resolution (its truths 0.96 K and 0.48 as they were); `sulfate` beyond, the most
  by 969: step 12, the beaker's water 9.77 → 0.08 g between pours. Its answer is the same to the digit (0.0420412
  mol/L), its truth 0.0420519 → 0.0420494.
- (With solids held the same way, §2e's first try, 15 moved beyond: ammine's yield 79.2 → 78.1 %, separate's
  funnel keeping 1.74 g of water, quota, yield and others. Not kept.)

## 6. Open

- **Alum's beaker film** (§2e): a film of potassium sulfate and bisulfate past the activity model's range, which
  nothing crystallizes, is solved three times a step for the rest of the play. Two ways on:
  - the salts as solids (K₂SO₄ 11.1 g/100 g water at 20 °C; KHSO₄), with their sources and their tests, so the
    film dries as it would;
  - a settle that leaves a cell past the range with nothing to crystallize at rest until more than its air moves.
- **Alum's crucible, its last minutes on the suction**: 2,040 steps in a sample, held by its liquor's aluminium
  hydroxo ion, a dissolved species, which §2e's rule leaves at its own share.

- **The ammine's play with the solve off** (the corpus's harvest, `LAB_SOLVE=0`) stops at step 22, "Dry on the
  suction", on P1: the step's own settling of the cake (cell 67, its acetone drawn off) runs its 1024 rounds without
  rest. Ammonium's deprotonation and bicarbonate's trade three quanta of hydrogen ion a round, the cell holding one;
  the joint solve, cycling, is let go. The game's own path (the solve on) settles it and passes P1. It was so without
  the ammines' pair too (a P1 at step 9895). The corpus is harvested to step 21.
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
