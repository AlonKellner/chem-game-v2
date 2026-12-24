# TDD 1150: a train main moved past whose early run already failed is settled failed, not kept; an unproven set protected once

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-24 08:50)

At 08:47:28, 692's train had an early run that failed chemsim_run, lab_tests.record.1 and lab_tests.table_set.2, which no record explains (Stage 1089); nine jobs were red. At 08:49:38 main moved past it, and moved_ends (Stage 1076) kept and protected its set (Stages 887 and 892) as "the set CI passed before main moved". 692 rode alone again, with 1143 (main's mend) and 911 behind it. CI had not passed it. Stage 1148 makes each such protection dearer, since it now holds other lanes' lands by reach.

| Phase | What | Test |
|---|---|---|
| 1 | In settle, a "moved" train whose early run had failed entries no record explains (EARLY_FATAL) is settled as failed: its run is cancelled and its culprit found as for any failed train. It is not kept or protected. | train self_test_1150 (@beside) |
| 2 | moved_ends protects a given set (lane and names) once, not at each remake with nothing known. Its proven set is still kept, and its log line no longer says CI passed it. LAND_MOVED_FAILED=0: as before. | train self_test_1150 |
