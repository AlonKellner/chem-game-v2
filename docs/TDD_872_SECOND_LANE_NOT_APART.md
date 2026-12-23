# TDD 872: the second game lane takes a train whether apart or not

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow's measure, 2026-12-23 01:15; inbox question 493)

848 turned two game lanes on at 00:20, but the second made no game train afterwards.

Stage 765's rule lets it take only branches apart from the first lane's train: no shared file, and no entry both reach by the impact map. Almost every game change reaches lab_tests, so at 01:15 none of the 10 queued game branches was apart from the 17 the game lane held.

The rule kept the second train's verdict from being voided by the first's land; it then had to be gated again (546 runner-minutes on 12-22, under full trains). Today:
- a commit-tier train costs about 93 runner-minutes for 10 stages;
- Gate's 846 keeps the gate cache's passes across a re-gate;
- the runners were idle at 01:13 (p90 wait 1.1 min, none queued).

| Phase | What | Test |
|---|---|---|
| 1 | SECOND_APART defaults to 0: the second game lane makes a train of its next branches (lane(), up to TRAIN_MOST), apart or not. Where the first's land reaches it, it is made again on the new main and gated again, as 743 designed. LAND_SECOND_APART=1: 765's rule. | train self-test |

To measure: the runner-minutes of the first such pair. If a re-gate costs more than a train, go back.
