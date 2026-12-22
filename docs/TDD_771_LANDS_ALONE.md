# TDD 771: a branch whose own gate passed lands alone

Tooling only: no behaviour of the lab and no record moves.

## Why (12-22, the inbox's question at 17:07: the runners are the bottleneck)

- The trains used 5,343 runner-minutes today in 54 CI runs: 99 a train, 17 of their 32 minutes waiting for runners.
- 49 stages landed, 23 of them tooling.
- Each branch's own gate (stage.yml, commit level, about 35 runner-minutes) passed first. The train then gated the same
  change again at the full level.
- Of the 23 branches queued at 17:10, 15 had a passed own gate, and 2 more failed on main's known red alone.
- Decided on q322: lever A (tooling) by the inbox; lever B (the game) by the user, "Recommendation approved": main's
  verification is the backstop, and failures are fixed forward.

| Phase | What | Test |
|---|---|---|
| 1 | `direct_land(e, kind)`: own gate passed (or failed on main's known failures alone) on the commit judged; `carried_over(kind, judged, its merge-base, main)` holds; made on main by `prepare` in its own scratch (`train-3`, `train-tools-3`), no file differing from what was judged but main's moves, the versions and documents; the scripts both reach run again here (2 slots); then `settle` lands it as a passed train | `self_test_771`: passed and holding: landed; a gate running or failed, a verdict that does not hold, a script failing here, a stray file: by a train |
| 2 | The conductor tries queued branches in a worker of its own ("direct", beside the lanes), oldest first, none a lane carries, none red, each claimed while tried; a branch told it does not hold is not tried again on the same main. A tooling script both changed (`tools/*.py`) counts as one main moved: its readers run again here. `LAND_DIRECT=0`: none; `LAND_DIRECT_GAME=0`: tooling alone; `LAND_TOOLS_BOTH=0`: a script both changed gates again | `self_test_771`; `train --self-test`, the conduct cases unchanged |
| 3 | `gated_reached` lists the direct scratches too | (in 1) |

A game branch's points in doubt are still re-made on its tip on the Mac (`make_train`), as a train's are.
