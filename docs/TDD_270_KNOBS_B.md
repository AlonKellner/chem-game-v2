# TDD 270: the physics knobs, part B: kinetics and mixing (T-KNOB-1)

GAME_SPEC §4.7 (ideal limits), §13.19. The second of the physics knobs' stages (the roadmap's T-KNOB-1, R-KNOB-1..3;
`docs/roadmap/FEATURE_KNOBS.md`, `docs/roadmap/research/R5_knobs.md` §3.K and §3.M), on Stage 269's pipeline.

The user's choices: the plan approved 2026-12-06 (part A the pipeline and the first knobs, B kinetics and mixing, C
walls, heaters and presets); "fold M8 into `held`".

**A lab with no knob set behaves as before.** A cell's ideal limits are 0 unless a knob sets them, and are saved and
digested only where set; every session and golden record is the same, digest for digest.

## 1. What this stage adds

- **Nine knobs** (`data/knobs.json`, `lab/knobs.hpp`; fifteen in all), each a process knob, "anytime", on a vessel:
  - K2 `kinetics.transport`, K3 `kinetics.nucleation`, K4 `kinetics.secondary`, K5 `kinetics.bubbling`;
  - M1 `mixing.column`, M2 `mixing.diffusion`, M3 `mixing.jet`, M7 `mixing.settling`, M8 `mixing.sides`.
- **The kernel's ideal limits** (§4.7): `CellMeta::ideal`, one bit a limit (`chem::Ideal`: transport, barrier,
  secondary, bubbling, mixed, diffusion), `World::set_ideal` between steps, `World::Builder::set_ideal` for a save; a
  layer grown under a cell takes that cell's. Read where each rate is:
  - transport: `surface_steps` returns at its surface's rate, its transport `HUGE_VAL` (the code's own "no limit");
  - barrier: `react`'s nucleation (below, §2);
  - secondary: the bred nuclei nought, in `react` and in `rate_driver` (the guide's);
  - bubbling: `bubbles_stir`, what a cell's bubbles add to its stirring, nought (in `react` and `rate_driver`); the
    bubbles themselves still kept and saved (Stage 202's D2);
  - mixed: `stratify` merges two layers wherever their liquids mix, splits none by contrast, and `grow_columns` grows
    none for a contrast (two liquids that do not mix still part);
  - diffusion: `stratify`'s layer-to-layer diffusion and liquids crossing, and `sideways`' diffusion across a split
    vessel's sides, pass by.
- **The lab's three** (no kernel limit: the lab sets what they read):
  - M3: `set_landings` gives a vessel whose knob is off a landing speed of nought (a gentle pour's);
  - M7: `set_stirring` holds what the turning holds up and no more, at once (no settling lag);
  - M8: `split_for_rods` holds a split vessel's sides with two rods in it, or its knob off; the resolver holds them
    where they differ from what that says (a divider holds its own).
- **The resolver** sets each vessel's ideal bits in its cell and its layers, with the masks, when the world's edges
  or a knob change.
- **The report**: a crystal's line says "the first at once (no barrier)" under K3 and no breeding under K4.
- **The screen** (§13.19): the knobs grouped by their code's letter (heat, kinetics, mixing, mechanics,
  `knobs::GROUP_IDS`, `group_of`), one group at a time behind a tab a group, in the settings and the inspector (the
  bench's and an item's): fifteen rows did not fit the settings' panel under its rules, and Stage 271 brings more.
  The settings' tab says how many of its group are off.

## 2. Decisions

- **K3 is nucleation at its limit**, not "a first nucleus at once". R5's wording ("a nucleus whenever S > 1 and the
  solid is absent") was built first and measured: a supersaturated copper sulfate solution's one nucleus of a quantum
  grew 1.2e-7 mol in an hour; the excess (4 mmol) stayed. The limit of a nucleation rate without bound is every
  quantum of the excess a nucleus: the excess out at once (`reach`, the affinity's end, as every rated reaction is
  held), its grains a quantum each (about 6 um for the pentahydrate: a crash precipitate), no new constant. A cell
  that already has crystals gets the excess over what they grow this step as new grains. The textbook's "no
  supersaturation, no supercooling" holds exactly; "keeps growth kinetics" (R5) does not, and is said here.
- **R5's `none` for K3** (no primary nucleation, seeded growth only: an isolation knob) is not offered: a knob is
  on or off. Open.
- **K5 is read where the bubbles stir**, not where they are made: `bubbling_` is kept and saved as before, so a knob
  set mid-run takes effect at once, and D2 is untouched.
- **M1 and M2 are the column's top's bits**; K2-K5 every vessel cell's (a rated reaction runs in a layer). The
  resolver sets one value in all of a vessel's cells.
- **M8 folds into `held`** (`CellMeta::held`, Stage 112): off, a split vessel's sides are held as two rods hold them.
  It splits no vessel: a vessel splits only by its rods or a divider.
- **No invariant for M1.** "Never two miscible layers" holds as the column ends its stratifying, not as the step
  ends (a pour lands in the top after it), so it is a test (below), not a check of §18.
- **Groups by the code's letter**, not a new key in `data/knobs.json`: the format is unchanged.

## 3. What was measured

| Check | Result |
|---|---|
| `test_ideals.cpp` (chem_tests): the world's limits | Set between steps; an unknown bit, an unknown cell refused; a world built with one refused; the cell's revision touched; a layer grown under a cell takes its bits |
| `test_ideals.cpp`: transport | Salt (50 crystals of 5 g) dissolving at A = -2 kJ/mol: surface 5.82, transport 0.0033 (still) and 0.70 (0.5 W/kg), together 0.0032 and 0.62 mol/m2/s; at its limit 5.82 either way |
| `test_sweeps.cpp`: the masked sweep | Random ideal bits in random cells between steps, beside the masks: every invariant holds (400 worlds here; 2000 in the gate) |
| `test_knobs_rates.cpp`: K2 | Salt in water 30 s, mixed and without a stirrer's heat: off, still and stirred alike (0.0856 mol, all of it); on, 0.00036 mol still and 0.038 mol stirred |
| `test_knobs_rates.cpp`: K3 | The seed bench's solution (1.06 times saturated): off, 3.896 mmol of crystals in 3.896e9 grains at the first step (a quantum each); ten minutes on, 4.11 mmol (as it cools back to the room from what crystallising gave out); on, clear |
| `test_knobs_rates.cpp`: K4 | A seed of one crystal stirred ten minutes: off, one crystal (4.4e-5 mol); on, 181,720 (4.1e-4 mol) |
| `test_knobs_rates.cpp`: K5 | A lump of magnesium (0.1 g) in 1 M acid, 20 s: off, 4.112 mmol left; on, 4.057 mmol; with transport off too, the two alike to the bit (and at one temperature) |
| `test_knobs_rates.cpp`: M1 | The layers bench: two layers, one at the first step, one while heated from below a minute; oil poured on copper sulfate still stands apart |
| `test_knobs_rates.cpp`: M2 | The layers bench ten minutes: on, 3.0e-5 mol of copper in the green layer; off, none |
| `test_knobs_rates.cpp`: M3 | 60 mL of the green poured fast into the blue: on, one liquid (0.112 mol of copper in its top); off, four layers, 2e-9 mol of copper in the top (a quantum's rounding of the landing's shares) |
| `test_knobs_rates.cpp`: M7 | Copper oxide powder stirred then let be: off, what is held up never over what the turning holds (0 a minute on); on, lagging by up to 0.069 |
| `test_knobs_rates.cpp`: M8 | The sides bench ten minutes: on, one again; off, two sides (34 layers on its right); on again, one within a minute |
| `test_knobs_rates.cpp`: D2 | Every kinetics and mixing knob off, saved mid-run, loaded: the same digest and save, through a knob set on again |
| `test_knobs.cpp`: on is none | (Stage 269's, over all fifteen) every knob set on is a lab with none |
| `test_converge.cpp`: K2-K5 | Guided steps against 1/120 s, each knob off: the rate bench 0.0005, the seed bench (K3) 0.016, (K4) 0.005, the hydrogen bench (K5) 0.021 resolutions at most |
| `test_settings.cpp`, `test_unknowns.cpp` | Each group's tab shows its knobs and no other's, every row inside its panel; 269's cases through the tabs |

## Open

- K3's `none` (no primary nucleation): an isolation knob, not offered (§2).
- An area of the bench as a knob's scope, still (Stage 269's Open).
- A knob's `when` other than "anytime": none of this stage's needs it.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | GAME_SPEC §4.7 (ideal limits), §13.19 | done |
| 2 | The kernel: `CellMeta::ideal`, `set_ideal`, K2-K5 in the rates, M1 and M2 in the column | done |
| 3 | The lab: the nine knobs, the resolver's bits, M3, M7, M8, the report's lines | done |
| 4 | Tests: `test_ideals.cpp`, the masked sweep, `test_knobs_rates.cpp`, the converge cases | done |
| 5 | The screen: a group at a time in the settings and the inspector | done |
| 6 | Records: every session and golden record the same (`make verify-check`, `make sessions-check`); `chem_tests` and the knobs' cases under ASan on Linux's runners; the pre-land's CI full gate | done |
| 7 | The user's sign-off | signed off 2026-12-08 ("Approved, land 270"); next, Stage 271: walls, heaters, presets |
