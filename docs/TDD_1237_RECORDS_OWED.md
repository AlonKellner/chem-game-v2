# TDD 1237: a train is not failed by the records it makes again

A train is pushed for its early run while the records its merges put in doubt are still being checked, and made again, on this Mac. So
that run fails by them, as it must, and the train's next tip passes. The error ledger called it a failed train each time: 692's twice
and 1168's on 2026-12-24, each a wake and a reading of logs to find that nothing was wrong.

The conductor's log names those experiments before the push ("its merge marks ...'s records", "its merge puts ...'s points in doubt").
A `train_failed` is not raised where every entry that failed is a golden record of one of them (`verify_golden.ID`, or a part of it),
and no job failed otherwise. One other test among them, a person's run, a build that failed, or a train that has nothing in doubt: an
error at once, as before. What failed is read from the shards' own results (`ci.py run_failures`), again only when more jobs failed.

Nothing of the trains changes: the conductor judges each as it did.

Self-test: `tools/errors.py --self-test`.
