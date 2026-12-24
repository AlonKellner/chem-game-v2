# TDD 1101: the check of a kept temperature asks for the temperature

## 1. The flaw

Main's sanitizers stopped at 173 entries (verify-main at ce5ae3df6, 2026-12-24; 23 when it was first read), every one at this assertion: "a cell changed within a step and its temperature was not derived again". The assertion is
Stage 1016's, in debug builds alone, so no gate or train had met it. It asked whether the cell's revision was the one its temperature was derived at. A revision moves with
any write of a cell, and `set_head` (a column weighed as the step goes) is one; `thermal_state` reads no head. The check asked too much.

Stage 1016 said its assertion was tested by "every debug run", and had not run the columns' tests in one.

## 2. Was any temperature stale?

No. A debug build of main 590e6c112 that derived the temperature again wherever the assertion would have stopped, and compared: 8.57 million times, none different in any bit
(temperature, pressure, heat capacity, free volume). Whole: `test_sides`, `test_column`, `test_head`, `test_sedimentation`, `test_compare`, `test_freezing_lab`, `test_circuit_lab`,
`test_draw`, `test_float`, `test_knobs_rates`. `test_supply_lab` and `test_column_lab` as far as 200 s took them.

## 3. The mend

`Simulation::thermal()`: where the revision has moved, the temperature is derived again and must equal the kept one, all of `Thermal`, exactly. A write that changes what a
temperature comes from still stops there; one that does not passes. Debug builds alone: no behaviour, no record.

## 4. Tests

| What | Outcome |
|---|---|
| Debug build, `test_electrolysis`, `test_sides`, `test_head` | 27 cases pass |
| The same with Stage 1016's mend taken out of `circuit.cpp` (its flaw put back) | `test_electrolysis` stops at the assertion, as it must; the other two, which hold no circuit, pass |
| The entries main's sanitizers stopped at, to their ends, under the sanitizers on GitHub's runners | §5 |

## 5. Under the sanitizers

33 entries, to their ends, all pass (https://github.com/AlonKellner/chem-game-v2/actions/runs/51489766900): the 23 first named by Watch and `test_electrolysis`'s, `supply_lab.21`, `circuit_lab.9`,
`verify_keys.electroplating`, `verify_golden.ammine` and `verify_golden.alum.person` (28 min) among them. The other 150 of main's 173 were not run here: main's own run takes them after the land.
