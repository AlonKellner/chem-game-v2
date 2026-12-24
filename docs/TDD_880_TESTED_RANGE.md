# Stage 880: the lab says where a salt is past its test

Roadmap T-Y1-6c (the inbox's request 462). Stage 827 left lead chloride known wrong in hydrochloric acid past 0.5 N (over 12
times too much at 5 N): the lab showed it as surely as all else. The lab warns and never refuses.

## What it does

- A salt's row may say where its dissolving was held to measurements: `"tested": {"celsius": [0, 80], "ion": "hydrogen_ion",
  "molality": 0.5}`, either half or both. A row whose range names no dissolved species, or whose salt has no `dissolves`, is refused.
- A vessel with water that holds the salt, or every one of its ions past 1e-6 mol/kg, and is past the range, is told so once, a
  warning. Again only once it has been back within, by two degrees and by a tenth of the molality.
- The kernel does not read the range: no reading and no digest moves. What was told is saved (an older save: told anew).
- A bench that opens past the range is told at its first reading.

## What it does not

- Only Stage 827's three salts have a range (lead chloride, silver iodate 10 to 45 °C, cream of tartar); any other says nothing.
- It is the salt's own law alone: not its complexes', not a mixture's ionic strength.

## Tests

`native/tests/game/test_tested_range.cpp`: strong acid told once; weak acid, plain water and strong acid with no lead, nothing;
70 °C tells cream of tartar and not lead chloride; a save keeps that it was told.

| Phase | State |
|---|---|
| The row, its reader, the notice | done |
| Tests | done: 20 pass with the notices' and the salts' own |
| Records | none move: no bench, session or play holds one of the three salts |
