# TDD 1008: records main moved are the train's: a branch is not made to remake them

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow's measure of 2026-12-23; the inbox's C on q714)

Today 13 full record remakes ran on branches after they merged main: about 7.2 runner-h and 2.4 Mac-h. 830 alone made 8 full runs. Its own change moves about 100 experiments, so each merge of main made its merged digests owed again. Two things drove the remakes:

- gates.sh failed the worktree's gate while a records_remake mark stood (a record both sides made).
- A stale verify_golden turned the branch's own CI red.

The train already boards a gate red on golden records alone (Stage 596), and makes records marked on both sides once on its tip. Records that moved only on the merged build failed its CI first, then were made (Stage 618): one CI ride spent.

| Phase | What | Test |
|---|---|---|
| 1 | gates.sh: the records_remake mark is a warning, not a failure. The train makes those records on its tip, and the message says not to run make records after merging main unless the branch's own code moved them. | bash -n; the train's merges make them as before |
| 2 | train merged_train: a branch's own digests (bench/verify/ID.jsonl changed from its merge base) are marked and made once on the train's tip, before its CI, where main changed a game file since that base (native/, data/ but pace, times and shares). At most LAND_RECORDS_MAIN_MOVED_MOST (10) are marked; a larger set is left to CI's runners, and those CI finds moved are made after (Stage 618). LAND_RECORDS_MAIN_MOVED=0: as before. | train self_test_1008: marked where main moved a game file; not where it moved only tooling or the records' data; not twice |
| 3 | docs/WORKFLOW.md says the same. Pace, sessions and times still fail a branch's own gate as before. | lint |
