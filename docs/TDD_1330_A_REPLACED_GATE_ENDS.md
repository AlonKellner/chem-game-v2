# TDD 1330: a replaced tip's gate is cancelled

Tooling only: no behaviour of the lab, no limit and no record moves. The inbox's follow-up to Stage 1325 (request 1337).

A branch queued again at a newer tip has a gate of its own asked there. The older tip's gate judged nothing any more, yet
ran to its end: it held runners while up to 30 jobs waited, and GitHub runs one gate a branch at a time (`stage.yml`,
`concurrency`), so the new one waited behind it.

| What | Where | Test |
|---|---|---|
| When the conductor asks a gate on a branch's new tip, the unfinished ones it asked on that branch's older tips are cancelled, and the log says so | `train.py`: `replaced_cancelled`, `ci.py`: `cancel_replaced` | `self_test_852`, `self_test_857` |
| The gates asked are kept on disk, as Stage 852 meant: they never were, as the line read a variable set just above it | `train.py`: `ask_gate` | `self_test_852`, as the conductor calls it: fails without the mend |

What is left alone:

- A gate a session asked itself (`make gate`), as only those the conductors asked are on the list.
- A gate on an older tip that still judges the new one (documents alone since): then no new gate is asked, and nothing
  is cancelled.
- The gate of a branch taken out of the queue whose tip did not move: it may come back at that tip, its verdict needed.

`LAND_CANCEL_REPLACED=0`: a replaced tip's gate runs to its end, as before.
