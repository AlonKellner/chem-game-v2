# TDD 906: no branch on two trains at once; land-status through the hook

Tooling only: no behaviour of the lab and no record moves.

## Why (Gate, 2026-12-23)

stage-893 was carried twice:
- 04:07: on the tools lane's train c6feab21b, stacked on fbea045b7 (892).
- 04:16: 892 landed and a new conductor took over. Its tools-2 lane took 893 alone (03680be0b), because the lane's lock named the train below and not the stacked one.

893 landed at 04:19 in c6feab21b. 03680be0b then landed again at 05:15 as an empty merge (1a88ce99d), costing 28 runner-minutes.

Gate also found that Stage 741's hook refused `make land-status` in the foreground: the `\b` after `land` matched before the hyphen.

| Phase | What | Test |
|---|---|---|
| 1 | lane_noted: a stacked train's branches are written into its lane's lock beside the train's below, so a conductor that takes over (lane_elsewhere) leaves them to it. | train self_test_906 |
| 2 | settle: where every branch of a passed train is on main already (an ancestor, or its merge changes nothing: 877), nothing is landed again. Its branches are told landed and leave the queue (landed_meanwhile). | train self_test_906 |
| 3 | tools/session_hooks.py: LONG ends in `(?![\w-])`, so `make land-status` goes through, and the land target itself is still refused in the foreground. | session_hooks self-test |
