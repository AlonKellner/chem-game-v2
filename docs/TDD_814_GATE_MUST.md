# TDD 814: a train names the records it changes (Gate-Must)

Tooling only: no behaviour of the lab and no record moves. Made on Stage 811.

## Why (the inbox's sign-off of 811; Gate's form, 2026-12-22 21:20)

811 drops a whole train to the full tier (about 200 runner-minutes) when a branch changes a record, so the commit tier's
limits cannot leave the record's entries out, as 670's gate left alum's out. The narrow way: the train names those entries,
and the commit tier always runs them.

| Phase | What | Test |
|---|---|---|
| 1 | `record_ids`: the experiments a branch's change re-records (bench/verify/<id>.*, the entries of data/pace.json and data/times.json that differ). A session's record or an id outside `[A-Za-z0-9_]` gives None: the full tier. | `self_test_814` |
| 2 | `merged_train` at the commit tier: the merge message's `Gate-Level: commit` is followed by `Gate-Must: ^(verify_golden\.|pace_)(ids)(\.|$)` (Gate's form and characters), where main's gate reads it (`must_read`: preland.yml or gate_cache.py names it). Until then, 811's rule. | `self_test_814`: the regex matches verify_golden.alum.3, pace_alum, pace_solubility.1, not verify_goldenalum |

Gate reads the line in its own stage after 787.
