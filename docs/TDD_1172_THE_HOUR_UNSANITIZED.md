# TDD 1172: the hour-long two-layer test, in the ordinary build alone

Tests only: no behaviour of the lab, no limit and no record moves.

"the layered bench stays two layers for an hour" (Stage 909) passes under the sanitizers in 916 s (run 51555292569), where some two minutes
were expected: about 0.6 % of a whole sanitizer run's work. Sep, whose test it is (2026-12-24): the hour is only about the count of layers staying two;
the ten-minute case beside it runs the same code on the same bench.

| Phase | What | Test |
|---|---|---|
| 1 | under the sanitizers the case says that it is the ordinary build's and plays nothing; the ordinary build plays the whole hour as before | `lab_tests.column_lab.1` (ten minutes, both builds), `.2` (the hour, the ordinary build) |
