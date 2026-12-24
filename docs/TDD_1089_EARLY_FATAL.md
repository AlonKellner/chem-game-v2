# TDD 1089: a train whose early run fails an entry no record explains stops its records and is judged at once

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 23:40)

A game train is pushed to CI while its records are made on its tip (Stage 397, the early run). Train a995738ba (956, 1034, 1039, 1032, 1061, 1029, 1031, 955, 951) had its early run fail lab_tests.phase_family.1 by 23:38: no record and no reading, but 951's own fault. At 23:40 the conductor was still making records, times and paces on that tip, for a train that could not pass. It would have found out only after them, and after a second CI round. Flow took 951 out by hand at 23:41.

| Phase | What | Test |
|---|---|---|
| 1 | train early_fatal_watch: from the early push until the train is made, its early run is looked at every 120 s. Once a job has failed (one question of GitHub), its failed entries are read (ci.run_failures). One that no record explains (not verify_golden.\*, a session's, pace_\*, shares_drift, times_\*; not main's known failure) is kept in EARLY_FATAL, and the scratch's records are stopped (land.STOPS). | train self_test_1089 |
| 2 | land fanned: once stopped, the records and times not yet started are not started; recorded_held's runs start none. | train self_test_1089 |
| 3 | train points_once: stopped, the tip is put back as it was (nothing committed, said in the log). The tip is the early run's, so the gate waits on that run: failed, judged as any failed train (its culprit found, or halved). LAND_EARLY_FATAL=0: its records made to their end, as before. | train self-test |
