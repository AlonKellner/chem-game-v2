# TDD 787: a stage gates what it reaches, briefly; the rest is main's

Tooling only: no behaviour of the lab and no record moves. (Built as Stage 777 on Stage 772, made again on main alone.)

## Why (the user, 2026-12-22)

"Reduce the amount of jobs which need to run per stage and move them to be on main." 2026-12-21 17:15 to 12-22 17:15: some
32,000 runner-minutes in 534 runs (`tools/ci.py`'s kept jobs, 85 % of the runs read, the rest at their workflow's mean):

| Workflow | Runs | Runner-min | Before a land | After this stage |
|---|---|---|---|---|
| remote (sessions' own) | 170 | 8,800 | smooth walks, sanitizers | neither (a stage's own few experiments walked) |
| stage (a branch's gate) | 175 | 7,100 | the commit tier | the same |
| preland, game trains | 42 | 6,800 | every entry reached | the commit tier where every branch passed its own gate |
| preland, tooling trains | 52 | 3,900 | every entry reached | the same tier (Stage 771: most have no train) |
| verify-main (sanitizers, long) | 48 | 3,500 | at every land while main is red | two hours apart at least |
| main (full) | 43 | 1,300 | | takes what the trains leave |
| smooth, smooth-blame | 2 | 870 | | every six hours, not daily |

Entries over 10 s were 85 to 88 % of the test time of four trains read by their shards' results.

Before, since 12-21 00:00: 801 runner-hours for 56 lands, **858 runner-minutes a land**; trains (preland) 251 of them.

| Phase | What | Test |
|---|---|---|
| 1 | `gate.yml`'s input `tier`; `preland.yml` sets it where the train's last merge says `Gate-Level: commit` (Flow's 775 says it) | `ci.py --self-test`: the commit gate's limits, the full level's passes |
| 2 | A train starts from its branches' own gates' passes, not their times alone (`train_states`) | `ci.py --self-test` |
| 3 | A stage's full smooth walk is refused without a reason; `smooth.yml` every six hours | `smooth_record.py --self-test` |
| 4 | A land on a red main starts `verify-main` two hours after the last began, and where none goes | `ci.py --self-test` |

## What main finds

An entry the tier leaves has no pass in the train's state, so `main (full)`, which starts from that state, runs it. A failure
is named with the stages landed since it last passed (`ci.py known`), a smooth row by `smooth-blame`. It is fixed forward.
Nothing is accepted by moving: a new SM1 row is fixed, a slower pace record is the user's to take.

## Measured

