# TDD 1082: a train's records on its tip made side by side

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 22:25)

A train whose merges mark golden records makes them again on its tip (land.records_remade) before CI. One chem_tool made them one after another, and where any moved, each was made alone again, one after another. The game train of 20:43 spent 1,153 s so. d6d9361d9, at its records from about 21:59, was still at them at 22:22, making one experiment at a time (triiodide, then extraction, 80 s and more each). Every game stage behind it waited those minutes. `make verify-record` has made a branch's records side by side since Stage 297 (tools/records_fan.py), each run writing its own files alone.

| Phase | What | Test |
|---|---|---|
| 1 | land recorded_held: where more than one record is asked, each is its own run, RECORDS_JOBS (3) at a time, the longest first (records_fan's costs and order). Each is held to the kept record, then to each side's, as before; a side's record is written from its tree, not checked out, because the runs share one index. One moved beyond every side is listed for the user (Stage 597), one at a time. | land self_test_1082; land and train self-tests' records cases |
| 2 | land timed_fanned: the person runs (their times) likewise, each into its own copy of data/times.json, merged as records_fan merges them (merged_times). | land self_test_1082 |
| 3 | LAND_RECORDS_JOBS=1: one run of them all, as before. | land self-test |
