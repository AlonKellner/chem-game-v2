# TDD 964: a passed train held is seen in 20 minutes

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 11:55)

957's train was made again at 10:57, and Stage 892 protected its set in the tools-2 lane. 957 boarded again in the tools lane, passed at
11:13, and waited for the tools-2 lane's protected train: itself. 960, 952 and 953 passed and waited behind it. Nothing landed from 11:16
to 11:55. The conductor wrote "passed; held", so nothing looked stalled to the ledger (`land_stalled` takes two hours). Flow mends the
hold itself.

953's gate failed meanwhile on `alarms_self_test`, 300 s twice, where it takes 0.2 s. The stacks showed it in `git rev-list` from a
made-up commit (`dddd...`). A gate's clone holds no blobs, so git takes any object it lacks for one it may fetch. Reproduced here on
such a clone: git asks GitHub for it twice ("not our ref", 1.1 s); with `GIT_NO_LAZY_FETCH=1` it asks nobody (0.03 s). Why the asking
took minutes on that runner is not known.

| Phase | What | Test |
|---|---|---|
| 1 | `land_held`: the conductor's log says a train passed and is held, with no end, for 20 min | errors_self_test: one held 40 min, one 5, one ended, one of 4 h (a conductor ended says no end), an empty queue |
| 2 | `alarms.lands_since_of` fetches nothing (`GIT_NO_LAZY_FETCH=1`) | alarms_self_test's own time on a runner |

Four holds of 20 to 38 minutes on this day were real waits for another lane's train; they would each have been said once, to Flow.
