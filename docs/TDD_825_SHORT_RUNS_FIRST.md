# TDD 825: short small runs ahead of wide builds

Tooling only: no behaviour of the lab and no record moves.

## Why (the inbox, 2026-12-22 21:45)

At 21:43, test runs of 4 s waited about 230 s behind lab-tests builds. Over the last four hours, runs of 2 slots or fewer
and 30 s or less (476 of 759) waited 155 s at p90.

There were three causes:
- A run's estimate counted passes alone (rc 0). A session's most common run is one failing test case (rc 1), so it had
  no estimate.
- A filtered test's key (`lab_tests -tc=x*`) is new at almost every run, so it had no history either.
- A run with an estimate could backfill free slots (Stage 283) only until a run ahead of it had waited 120 s (Stage
  778, starved). The places beside the slots were open to quick builds and pictures alone (Stage 541).

| Phase | What | Test |
|---|---|---|
| 1 | history_estimate counts rc 1. A filtered key not seen takes the median of the same binary's last 20 filtered runs. | `slots --self-test` |
| 2 | A short small run (2 slots or fewer, 30 s or less: SLOTS_SHORT_SLOTS, SLOTS_SHORT_S) takes a place beside the slots like a quick build, and backfills past a starved run. The wait it adds to that run is bounded by its 30 s. | `slots --self-test` |
