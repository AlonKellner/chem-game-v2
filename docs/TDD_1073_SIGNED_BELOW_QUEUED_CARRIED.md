# TDD 1073: a stage made on a signed stage waiting in the queue carries it

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 21:40)

956 was queued again at 21:14 at a8b1c6186, which is only a merge of main. Its own gate then ran, for up to 90 minutes. 959, 978, 980 and 1011, which hold 956's signed tip whole, rode train 744aa778b. When it was made again as 65ac2e08d they were left off, "made on Stage 956, not landed: held until it does" (Stage 687). Merging main, as asked, cost them a train. Stage 1060 carried a signed stage below only where it had left the queue by a conflict.

| Phase | What | Test |
|---|---|---|
| 1 | train carried_below: a stage below that is queued but not boarding now (its own gate runs, it is behind another) is carried by the branch above where its signed head, the newest signed sign-off's, is an ancestor of that branch's tip. Its newer tip lands after, or leaves as on main (Stages 869, 877). A stage boarding itself rides as before. LAND_CARRY_QUEUED=0: held, as before. | train self_test_1060 |
| 2 | train signed_branches: {branch: the head its newest signed request names}. | train self_test_1060 |
