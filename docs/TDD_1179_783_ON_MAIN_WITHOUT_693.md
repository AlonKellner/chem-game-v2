# TDD 1179: Stage 783 on main without 693 (Stage 1179)

No behaviour of its own: Stage 783's code as the user signed it (inbox request 645, "The candle experiment works ... as
expected!"), with its stack (721, 753, 770, 813), on today's main.

`stage-783` had merged Pack's `stage-693` (which carries 675) before its own land, on advice later withdrawn (Watch,
2026-12-24): 693 waits for its own records and an answer on alum's pace. A merge pushed is not undone without a force-push,
and a revert of it would undo 693's commits when 693 lands. So the stack's top is carried here instead: branched from
977a50f9e (783 with main merged, no commit of 675 or 693), its generated files (GAME_SPEC §20, CREDITS, budgets) written
again on this base. `stage-783` stays as it is and is not queued; 675 and 693 land after this, their records made on top.
(2026-12-25) 693 landed first after all (9c2e146bf): main merged here with it, without a conflict (the files they
share, `lab_commands.cpp` and `lab_impl.hpp`, changed in other lines), and this stack's records made again on top of it.

Records: made once on main after the game train carrying Stages 1037, 1124, 1026, 1028 and 1137 lands (alum, ammine,
copper_cycle, iodide_electrolysis, activity_series, carbonate as the merges mark them; the demo session; alum's pace parts
re-cut under q529).

| Phase | What | State |
|---|---|---|
| 1179.1 | 783 carried from 977a50f9e, main merged, generated files written again | done |
| 1179.2 | the stack's records once, on main after the game train | done (2026-12-25, below) |
| 1179.3 | today's main merged; the train's J3 failure found and mended by Stage 1283, merged | done |
| 1179.4 | gate; queued with 721, 753, 770, 813 (WITH=stage-1179) | waiting |

## Two trains failed (2026-12-24), and why

Runs 51673316045 and 51680184749: `lab_tests.supply_lab.21` (the potassium iodide split at 0.3 A) broke J3 at step 23, and
`verify_golden.copper_cycle` moved 868 readings, the most by 253 of its resolution. Main passed alone.

**J3** was main's own flaw, which 1179 only reached: the circuit's nodal solve stalled and the step ended unsolved (no current,
a diffusion potential of -1.93e-7 V left across a segment carrying nothing). 1179 moved a hydrogen couple's equilibrium at that
step by 0.16 mV; main's solve at the same step walked at rounding's floor for 7 rounds before a slope crossed, 1179's for 84. The
mend is its own stage, landing first: Stage 1283 (`docs/TDD_1283_CIRCUIT_SOLVE.md`), merged here. With it the supply lab's file
passes on this stack (its 21st with every case).

**copper_cycle's 253** is 1179's own (Stage 721's, as its record first made it, `docs/TDD_753_GAS_LAYERS.md`): the warning that
the funnel's glass is strained past half, at 253.3 s, which main's run never gives; it has nothing of a circuit.

## Records made again on today's main (2026-12-25)

Main's records of the marked experiments taken whole, then made again on this branch's build: the digests on the runners (run
51759307193, on main 6d4601830: Stage 1283's solve, and Stage 693 landed), alum's points and the demo session on the Mac. Against main's
records:

| Experiment | Moved | Beyond its resolution |
|---|---|---|
| copper_cycle | 862 | 58, listed for the user (below) |
| alum | 2561 | 59, listed for the user (below) |
| activity_series | 820 | none (the most 0.94 of one: a1's temperature, 42.18 to 42.27 C) |
| carbonate | 32 | none (0.32: the dish, 436.38 to 436.35 C) |
| ammine | digest alone | none |
| demo | 544 | none (0.006) |
| iodide_electrolysis | 18 | none (0.0069: the beaker's nitrogen) |
| the demo session | 884 | none (0.0046: the flask, 64.8496 to 64.8491 C) |

(An earlier sessions' list, 26 readings past their resolution, held the session to 1179's own record of 12-24 on an older
main; against main's every reading is within its resolution, and that list was withdrawn from the approvals.)

**copper_cycle**, beyond its resolution (Stage 721's drained beaker: dry by 247 s, its steamy gas swapped with the room's air
by buoyancy where main's trace of water held it to diffusion):

| Reading | Steps | The most |
|---|---|---|
| the funnel strained past half (warning 4) | 15-16 | none on main; 253.3 s (253 of its resolution) |
| the beaker's temperature | 7-16 | step 12: 75.79 to 66.37 C (94) |
| the beaker's water | 7-9 | step 8: 51.03 to 51.20 g (17) |
| the flask's water | 10-16 | step 12: 50.32 to 50.47 g (15) |
| the funnel's temperature | 10-14 | step 10: 81.02 to 82.19 C (12) |
| the beaker's nitrogen | 8-14 | step 12: 0.127 to 0.233 g (11) |
| the flask's temperature | 10-16 | step 10: 70.85 to 71.76 C (9.1) |
| the beaker's steam | 12-14 | step 12: 0.081 to 0.024 g (5.7) |
| the dish's temperature | 14 | 47.08 to 47.54 C (4.6) |
| the beaker's oxygen | 12-14 | step 12: 0.039 to 0.071 g (3.2) |
| the funnel's water | 10-11 | step 10: 39.68 to 39.71 g (3.0) |
| warning 3's time | 8-16 | step 8: 218.4 to 216.3 s (2.1) |
| the beaker's pH | 7 | 3.361 to 3.345 (1.6) |

**alum**, beyond its resolution (its ice bath, as Stage 721's record of it):

| Reading | Steps | The most |
|---|---|---|
| the bath's water and ice | 5-19 | step 5: 87.23 to 87.10 g of water, 372.78 to 372.91 g of ice (13) |
| warnings 1 and 2's times | 26-29 | step 26: 15911 to 15906 s (4.8) |
| the beaker's temperature | 5 | 41.27 to 41.41 C (1.4) |
| the beaker's and the flask's water | 8-29 | 19.58 to 19.59 g, 37.75 to 37.76 g (1.0) |

## References (2026-12-25)

Each of the stack's `data/sources.json` entries names its works by id (`tools/references.py cite`). `britter1979plume`: its
record by Crossref, its abstract's radius only as a search gives it, the paper not read (Elsevier's page refuses readers;
roadmap T-PLUME-4). The others each read in its own copy for the number the entry takes: `cheng2011diffusion` (Table 1,
0.00190 m2/s at 0.17 air changes an hour), `takahashi2005cupburner` (15.7 % for methane), `senecal2003cupburner`,
`preece2003cupburner` and `takahashi2006cupburner` (Table 3's 20.7 and 20.9 %, Table 2's 22.2 %, 19.2 %), `nist2026webbook`
with `prosen1945paraffin` (-44.89 kcal/mol, the WebBook's -187.8 kJ/mol). The reader's reach, the candle's bench and the
burner's outside are the game's own: none. No number moved.
