# TDD 904: a lone branch's train that failed on a golden entry, with records that come out the same, is not run again

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 05:05)

stage-780 rode alone. Its train 2900ff61c failed at 04:54 on verify_golden.torricelli alone.

The entry holds the golden record, the times and the pace. The record was the same, digest for digest; what failed was its pace (all_steps 629 against 568 and 10 %).

Stage 618 made the train again with torricelli's records made on its tip (9e54e6729). They came out the merged build's, digest for digest, and CI ran in full again and failed on the same lines.

| Phase | What | Test |
|---|---|---|
| 1 | make_train: a branch alone, made again for the records its CI failed on (MOVED_ALONE), starts no early CI run. Where points_once makes nothing (its records are the merged build's, digest for digest), the branch is left out as "records" with the why: the entry's pace or time failed. There is no CI run again. A train of several, or one where something was made again, as before. | train self_test_904 |

Not done: telling a pace failure from a moved reading in CI's log before the first remake (Watch's 2). That needs the job's text, which ci.run_failures doesn't return.
