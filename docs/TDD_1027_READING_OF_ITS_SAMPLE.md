# TDD 1027: a reading's check names its sample

## The fault

A playtest on main (2 of 2 players): a strict tutorial's check ticked a reading taken from the wrong cuvette, at
`standard_addition` step 13 and `job` step 13. Step 13 asks to swap cuvettes and record; `+ absorbance` is one of the
step's own gestures, so it is taken before the swap, with the last step's cuvette still in the well. The check,
`recorded_count` 2, counted the spectrophotometer's readings and never asked whose they were. The right cuvette put in
afterwards ticked the other check, and the step passed.

Journals: the play cache's `sa/`, `q-stdadd/` and `q-job/journal.jsonl` (`chem_tool replay JOURNAL --screen
--catalogue data/experiments.json`). The pupil tests below make the same gesture.

## The key

`"recorded_of": ID`, beside `recorded` (GAME_SPEC §13.2). Only entries read of ID's sample count, for `recorded` and
`recorded_count` alike.

| Instrument | An entry's `of` |
|---|---|
| balance, spectrophotometer | the vessel on the pan or in the well as the entry is made ("": none) |
| refractometer, density meter | the vessel the sample was last drawn from ("": emptied, or none) |
| anything else | none: it reads itself, or no one item |

An entry with no `of` (a save or a verify point made before this stage) counts for any sample, so old points go on.
`of` and `sampled_from` are saved where set, and not digested: no digest moves. A recorder's proposed checks name the
sample. A logger's entries say theirs too.

## The tutorials

Mended (every balance, spectrophotometer, refractometer and density meter check, with `recorded_count` now that sample's
own readings): alum, ammine, antacid, battery, beer, buffer, combustion, copper_cycle, dumas, electroplating,
ethanol_rises, glassware, gravimetric, job, kc, magnesium_oxide, metal_unknown, prepare, quota, rates, salts_ph,
separate, separating_funnel, specific_heat, spin_a_solution, standard_addition, standardise, sulfate, yield.

Left as they are:

| Reading | Tutorials | Why |
|---|---|---|
| a thing's own: a cylinder, burette, syringe, beaker, cup, tube | every `recorded` on such an item | the item named is the sample |
| the multimeter | battery, electroplating, galvanic_cell, nernst | it reads a circuit, no item stands in it; which cell is connected is not recorded |
| a thermometer | glassware, thermometer, thermometer_ideal | it reads where it stands; a step's other check holds the temperature |
| the analytical ultracentrifuge | sedimentation_equilibrium | the readings are radii of one cell |

Not changed by this stage: a second reading of the same sample asked later (a start and an end, a second weighing) is
met by two readings made at the first.

## The probe in the flame

The same kind of fault, on `flames` step 3: "the probe in the flame" was `probe_on: burner`, which the probe on the
burner's body meets (play cache `fp1/journal.jsonl`: `at` [0.5, 0.5]), and the player was then stuck at step 4, every
sodium onto the burner refused. With the probe in the flame (`fp2/journal.jsonl`: `at` [0.5, -3.99]) step 4 goes on. No
key told the two apart. `"probe_in_flame": ID` does: the viewer's probe on that burner, within the box of its flame as
the screen places it (free of anything over it), the flame showing. `flames` asks it now; `spectra`'s probes on the
lamps stay `probe_on` (the lamp's body is its glowing tube). Why the burner's body refused the sodium is not looked into.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `NoteEntry::of`, `Item::sampled_from`, `recorded_of` (parsed, checked, proposed, in the schemas) | done |
| 2 | The tutorials' checks | done |
| 3 | Tests: `test_tutorial.cpp` (the key), `test_first_year_standard_addition.cpp` and `test_first_year_job.cpp` (step 13 with the wrong cuvette) | done |
| 4 | `probe_in_flame`, `flames` step 3, its test (`test_tutorial.cpp`) | done |
| 5 | `verify --modes strict,person,free` of the 30 changed tutorials, all pass (run 51411829042); the tutorial, schema, job and standard_addition test files (run 51421876185). After the kind's entry took the sample (`sample_of`): ethanol_rises, spin_a_solution, glassware and gravimetric again (run 51441803132), the lints `lab_kinds` and `lab_state` (run 51437863820), and the next_body, recorder, schema, tutorial, job and standard_addition files (run 51438835228: 40 of 41 pass; `test_next_body.cpp:432`, O9 on the freezing point's ice bath, fails on main alike: the ledger's `lab_tests.next_body.8`) | done |
| 6 | Sign-off | |
