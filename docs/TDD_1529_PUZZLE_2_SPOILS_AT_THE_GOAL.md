# Stage 1529: puzzle 2 spoils at its goal's own limit

**Found by:** Playtest, R-PUZ-SEQ sitting 2 (2026-12-26): a right pour was called spoilt, "the acid met the water in cup A".

The three spoils of `one_cup_short.json` read water above 40 g with chloride above 0.001 mol. The acid's own water is 40 g, and a cup emptied by a held pour keeps a few mg, so cup A read 40.0035 g with all the chloride: right by the goal (water at most 42 g) and spoilt together. Held pours, not "all", showed it; the old test poured "all".

**Change:** the three spoils' water threshold is 42 g, the goal's own limit (`data/puzzles/one_cup_short.json`). Mixing is then past what the goal lets A hold.
**Test** (`test_puzzles_1372.cpp`): 3 mL of acid into cup A spoils (about 43 g); 1.5 mL does not; the others as before.
**Not here:** Playtest's named-player gap (a named hold cannot stop at the line, 2.2 g of oil into A) is Screen's 1523.
**Records:** none move (puzzle data and a test).
