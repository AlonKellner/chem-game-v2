# TDD 1420: a stirred column's row holds what was left unweighed

2026-12-25. Found by the train 2cc83b55a (run 51817971383): `lab_tests.column_lab.5` stopped on Z1, "column 0 is given -7250 quanta by gravity, its shares -7250, its potential energy's fall -7250.50864".

## Cause

`Simulation::weigh_column` gives a column's cells `round(before - after - unweighed)`, and writes a row of it that Z1 reads. `unweighed` (Stage 444) is the potential energy moved by what the ledger does not weigh. A stirred column that rises is
paid by its stirrer (Stage 316) and its row is written apart, and there `unweighed` was left out. Z1 then rounds another sum than the kernel did, and the two differ by a whole quantum where that part carries the sum over a half. It is a few
hundredths of a quantum, so it seldom showed: any change of a last digit, by any stage, could bring it up or hide it.

## Mend

The row holds `unweighed`, as the other path's does. Only what the check is told changes: no cell, no transfer, no limit.

## Test

`test_blending.cpp`: a stirred beaker of green over blue with M9 off, 40 steps held to every invariant, all 40 paid by the stirrer. What their rows hold as left unweighed is 0 quanta before the mend (the test fails) and at most 0.022 after.
