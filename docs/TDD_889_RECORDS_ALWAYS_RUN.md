# TDD 889: a branch's gate runs every record check and script

Tooling only: no behaviour of the lab, no limit and no record moves. A fix of Stage 870.

Stage 870 was approved with a branch's gate leaving out C++ test cases alone: the record checks and the scripts were not
in the cover's map of 2026-12-21. Stage 772 maps them, and the first map with them (run 51196294195, 02:12 on 12-23) holds
103 `verify_golden`, 94 `verify_keys` and 73 others, which the cover then chose among: stage-752's gate ran 85 of the 270.
A record check judges the readings, not the lines it runs; of the 92 past failures replayed for Stage 870, 25 were met by
such a check alone.

| Phase | What | Test |
|---|---|---|
| 1 | `gate_cache.cover_pool`: in the release tree the cover chooses among `lab_tests` and `chem_tests` entries; the sanitizers, which look for memory errors, among all the map holds, as before | `tools/test_gate_cache.py` |

The lines a record check runs are not counted as run: the test cases chosen are the same as if it were not there.
