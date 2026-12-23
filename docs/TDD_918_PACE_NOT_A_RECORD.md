# TDD 918: a golden entry failed on its pace alone is not made again as a record

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23; the Inbox's C on q572)

verify_golden.ID holds an experiment's golden record, its times and its pace in one entry. Stage 618 reads any failure of it as a record to be made: the train is made again once, with those records made on its tip.

stage-780's train failed on verify_golden.torricelli. CI's log said:
- "golden torricelli: the same, digest for digest";
- "!! all_steps 629, the record's 568 and a 10% margin".

It was made again as a record and ran CI in full a second time for nothing. Stage 904 stops a second run when the records come out the same; this stage doesn't make the records again at all where CI's log already shows it is the pace.

| Phase | What | Test |
|---|---|---|
| 1 | paced_alone: from CI's failed log (ci.gh run view --log-failed, the shared reader), every id's golden record "the same, digest for digest" and a pace line ("!! all_steps / most_steps / samples / work_all / work_most / worst") in its entry's output: those lines. records_moved then makes nothing again; it says so, and the train's failure is settled as any other (alone: out of the queue). Where a record moved, an id isn't said, or the log can't be read: as before. | train self_test_918 |
