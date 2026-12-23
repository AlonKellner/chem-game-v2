# TDD 826: trains of ten, and records branches on the commit tier

Tooling only: no behaviour of the lab and no record moves.

## Why (the inbox, 2026-12-22 21:55)

At 21:55, 32 branches were queued, the oldest signed at 11:52. One game train of 6 took 35 to 70 min, so the queue
would take about 5 h to drain. Of the 14 records branches, 12 changed bench/sessions, bench/smooth or bench/carry.
814's `record_ids` named none of those, so any train carrying one was gated in full: about 200 runner-minutes against
about 65 at the commit tier.

Gate read the ctest list of 810's build and searched the repository for what checks each record:
- **bench/sessions/pressure.\***: `pressure_session`, `chem_tool_tables_in_play`, `chemsim_run`, and
  `lab_tests.(record|table_set|tables).*`.
- **bench/sessions/demo.\***: `lab_tests.(demo_record|table_set).*`.
- **bench/carry/carried(_over).json**: `carry_record`, `carry_record_over`.
- **Checked by no test at either tier**, so the commit tier loses nothing by them:
  - bench/smooth/\*.json (smooth.yml);
  - bench/carry/\*_gpu.json (the Mac's GPU, after the land);
  - bench/o4/screenshots.json;
  - \*.results.txt and demo.readings.jsonl.
- Any other record still gates the train in full.

| Phase | What | Test |
|---|---|---|
| 1 | `LAND_TRAIN_MOST` 6 → 10 | `self_test_774` |
| 2 | `RECORD_ENTRIES`: each record's ctest entries named in the one Gate-Must line, or none where no test checks it | `self_test_814` |
