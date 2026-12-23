# TDD 794: a branch held for a stage below it that is not queued is said so

Tooling only: no behaviour of the lab and no record moves.

## Why

On 2026-12-22 a branch made on a stage that had not landed was held "until it does" (Stage 687) even when that stage
had left the queue.
- 774 and 775 were held behind 767 after 767 was left out for a conflict at 17:23. Only by chance was 767 queued again.
- At 19:05, 692 and 703 were held behind 670 and 680. Both are signed, and neither had been queued all day.

Nothing said so: the line read "held until they do", and their sessions waited on nothing.

| Phase | What | Test |
|---|---|---|
| 1 | `hold_stacked` names the stages below that are not queued (`queued_stages`), with `!!` in the log and a hint in the branch's outcome (make land on that branch again), once a tip and state | `self_test_794`: lost, then queued, then said once; the live queue at 19:05 names 692 and 703 behind 670 and 680 |
