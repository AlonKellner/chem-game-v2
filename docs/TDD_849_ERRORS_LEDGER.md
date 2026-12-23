# TDD 849: one ledger of what is red, stuck or wasting

Tooling only: no behaviour of the lab and no record moves.

## Why (the user, 2026-12-22)

"How come it took us so long to find out something was wrong? I expect it to be clearly obvious, if something is wrong -
we should know it, we should track and monitor errors, and they should be investigated actively". That evening no stage
that changes the game landed from 20:10 to past 23:45. A train whose shards had failed read "queued" on GitHub while
one job waited; gates hung for over an hour; branches sat out of the queue. Each sign was in some file or run, and
nobody read them all.

## What

`tools/errors.py`, `make errors`: every open error with its owner, its age, when it was first seen and what to do next.
Its kinds and their sources are in its head. It reads what the repository keeps already and asks GitHub through
`tools/ci.py`'s shared reader alone. The state: `~/Library/Caches/chem-game-v2/errors/ledger.json` (open) and
`closed.jsonl`.

- **Once.** An error is new once. It closes when its signal is absent from two reads running; a source that could not be
  read closes nothing, and one unread for 30 minutes is itself an error.
- **Due.** New: its owner is told (`told`). No answer in 30 minutes, or no progress in two hours after one (`ack`): the
  Inbox. What blocks every land or makes main red: the Inbox at once. `ack --hours H`: what it waits on is known.
- **Little noise** (its first half hour). A failed gate or a branch left out is due after 10 minutes: its own wait tells
  its owner first. A remote run's failure is dropped once the branch moved on. One cause is one line.
- **Waiting costs no model.** `make errors WAIT=1` reads every 150 s and ends when something is due.
- **Measured.** `errors.py measures`: the time from an error's start to seen, seen to told, start to fixed.
- **A run is judged by its jobs.** A train or a verification of main's with a failed job is red, whatever its run's
  status says.

`tools/ci.py known_failures` read the last 15 completed runs of each of main's verifications. On 2026-12-22 the newest
33 of verify-main.yml were cancelled, so it said main had no known failure while `lab_tests.ghost.1` was red, and
Stages 787's and 789's gates were blamed for it. It reads 100 now and keeps 15 of those that finished.

## What its first read found (2026-12-22 23:54)

28 errors. Among them: Stage 703's gate asked and cancelled 13 times on one commit (Flow, Stage 852); verify-main without a
finished run since 09:33 (Flow); main red on ghost.1 with nothing saying so (Wall, Stage 683, moved to the front); a remote
run 11 hours old; ten signed stages neither queued nor landed, most because `make land` had refused them for a conflict
and left no record of it. And by hand, a local run that had waited 8 h 39 min for slots in no queue (`local_hung` since; Dev,
Stage 856), and a self-test's race that failed two gates and was a fault of the conductor's (Flow, Stage 855).

## Checks

- `errors.py --self-test` (ctest `errors_self_test`): every kind fires on its signal and not beside it (the kinds in the
  tool's head are the kinds tested); whose a branch is; the ledger's life (new once, told, late, unread, closed).
- `ci.py --self-test`: 33 cancelled runs over a failed one hide nothing.

| Phase | What | State |
|---|---|---|
| 1 | errors.py, its self-test, make errors | done |
| 2 | known_failures past cancelled runs | done |
| 3 | Docs | done |
| 4 | Sign-off, land PRIORITY=1 | |
