# Stage 886: a train's refused pace parts told as pace, not as readings to approve

Watch's ledger, reported:1797995921 (2026-12-23, no owner; given to dev-cycle). When a train leaves a branch out for its
records, the owner's hint (`tools/train.py`, the left-out loop) always said the sessions' readings had moved beyond
their instruments' resolution and pointed to `make pre-land APPROVED=1`. Stages 786 and 800 got it at 02:50 when no
reading had moved: their pace parts were refused ("pace's parts not made: ... work_all 1.38 of the record's"), with that
line beside the hint. The hint pointed at approving something that had nothing to approve.

Flow (train.py is its file) agreed to this stage, asked for Stage 873's `PARTS_FAILED` to be reused, and asked for both
remedies to be kept: merging main and making the step cheaper (the merge costs more than main's by over the record's
margin), and a re-cut asked of the inbox where the experiment's points moved (Watch measured 786 and 800 as that).

Tooling only: no behaviour of the lab and no record moves.

## What

`records_hint(what)`:
- every line a `PARTS_FAILED` line: `PARTS_HINT`, which says no reading moved and gives the two remedies and no
  approval;
- no such line: `MOVED_HINT`, as before;
- both: both.

## Checks

`train.py --self-test`, `self_test_886`: 786's line gets `PARTS_HINT` without `APPROVED=1`; a moved golden gets
`MOVED_HINT`; mixed gets both.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `records_hint`, self-test | done |
| 2 | Sign-off (the inbox), land PRIORITY=1; ledger fixed | |
