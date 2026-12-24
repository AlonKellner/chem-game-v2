# TDD 1060: a stage made on a signed stage that left by conflict carries it

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 19:58)

959's tip held 956's and 965's queued tips whole, with their conflict against main already settled in it, and rode train cb2bf1a86 so. That train was made again at 19:57, after 956 and 965 had left the queue by "conflict". Then 959, 978, 980 and 1011 were held as made on stages not queued (Stage 687), and three stages lost a train they were already on.

Stage 687's hold is for work that is unsigned or not there. A stage below that is signed and held whole by the branch above is neither.

| Phase | What | Test |
|---|---|---|
| 1 | train carried_below: a stage under a boarding branch, not queued, carried by that branch where: it left by a conflict (its state's train or train_left), the inbox signed it, and its last queued tip (train_tip) is an ancestor of the branch's tip. It counts as aboard in by_below, said once. LAND_CARRY_BELOW=0: held, as before. | train self_test_1060 |
