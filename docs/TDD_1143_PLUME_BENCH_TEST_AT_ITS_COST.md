# TDD 1143: the plume bench's test at its cost (Stage 1143)

Tests only: no behaviour of the lab, no record moves.

Main's full run 51531481681 timed out at 900 s in `lab_tests.drop_plume_bench.1` (Stage 1080's test; Watch's
diagnosis): 871 s of it in `picture()`, `optics_area_truth` at 40 x 24 points, once before and three times after the
first drop for each of the eight stations. Its figure, how much the vessel's picture changed, was only written in the
test's MESSAGE: no CHECK read it. The picture is taken out. What the test holds is unchanged: from the experiments' list,
each burette's tap opened at a person's pace lands its first drop (`landed_ml`), a plume is in the scene's grid for each
dense pair and none for the two 'not yet' liquids, and none before the drop lands. No limit was raised.

| Phase | What | State |
|---|---|---|
| 1143.1 | The untested picture out of `test_drop_plume_bench.cpp` | done |
