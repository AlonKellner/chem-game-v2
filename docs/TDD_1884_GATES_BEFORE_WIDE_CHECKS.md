# TDD 1884: a gate that waits goes before wide checks and commands

Tooling only: no behaviour of the lab, no digest and no golden moves. The Judge, 2027-01-02T01:5xZ: "gates waiting 22 minutes cost more than anything else now ... If asks' gates can be
put before the wide checks by a small change in the tool, that is worth a stage."

## What held the runners

Jobs of the 96 newest runs, 2027-01-01T23:45Z to 01:45Z, by whose they were (40 runners):

| Kind | Runner-minutes | Running at 01:45Z | Queued at 01:45Z |
|---|---|---|---|
| main: its full run, its verification, its walks | 1,401 | 12 | 32 |
| branches' gates | 446 | 10 | 7 |
| trains | 265 | 1 | 8 |
| sessions' checks by file, and fail-first | 265 | 7 | 7 |
| sessions' commands, and wide checks | 301 | 9 | 16 |
| other | 33 | 0 | 0 |

No gate or train of a superseded tip ran on. Main's runs keep to a share of their own; what waits behind a share wants no runner and delays nobody. GitHub starts a job in the order it was
asked and knows no priority, and a gate asks three times (decide, build, shards), each time at the end of the queue. So what is pushed while a gate waits goes before its next job. The
sessions' commands were never held, being one job each, and the wide checks only beside a train.

## What is built

| Phase | What | Test |
|---|---|---|
| 1 | `commit_gate.gates_waiting`: how many runs of `stage.yml` GitHub calls queued (nothing of theirs on a runner); one question | `remote_hold.py --self-test` |
| 2 | `remote_hold.behind_gates`, asked before `turn` (which is as it was): while one waits, what this Mac's keeper holds is held on, `GATES_MOST_S` (15 min) at most by each run's own time, then in turn whatever waits | the same: with no train about; past the 15 min; by the keeper's own look, held and then pushed |
| 3 | `remote.py submit`: a command of one job is given to the keeper too where a gate waits. A check by file or by case is not: an ask wants it as much as its gate. With no gate waiting, or GitHub not answering, all is as before; `REMOTE_PRIORITY=1` goes past | the same (`gives_way`) |

The keeper runs main's tools, so it holds from this stage's landing on; a worktree gives it its commands once it has merged main.

## Changed lines of main's tests

None taken out or changed: `remote_hold.py`'s played GitHub answers one question more.

## Not known

How much sooner a gate ends. To be read with `python3 -I tools/ci.py waits` a day after the landing, against the 14 to 21 minutes of 2027-01-02T01:20Z to 01:45Z.
