# Stage 883: a refusal that asking again cannot change says so plainly

Watch, 2026-12-23: 102 runs were refused the Mac's slots in an hour. Nothing was broken; nearly all came from three
scripts asking again every minute. Stage-720's script asked 15 times for a run of 475 s, which is refused at any wait.
Sessions write such loops because a refusal keeps no place in the queue and does not say whether asking again could
help. Tooling only: no behaviour of the lab and no record moves. No limit changes.

## What

`tools/slots.py`, at both refusals (before the wait, and after waiting too long):

- **Never here.** Where the run alone (its estimate; not a build's, which is a guess at its compiler cache) is over
  `LOCAL_MOST_S`, the refusal says: "never starts here: the run alone is about N s, over LOCAL_MOST_S, whatever the
  wait; asking again does not help". Then it gives the exact GitHub line (the run's `--hint`, as `make check` gives
  it) and nothing else: no `LOCAL=only` offered first.
- **Asked again.** The third refusal of the same key from the same worktree within ten minutes (`AGAIN_S`,
  `AGAIN_N`, from `slots/history.jsonl`) says: "refused 3 times here in 10 min; asking again does not help: the
  machine is full", and gives the same GitHub line.

Every other refusal reads as before.

## Checks

`slots.py --self-test`, `self_test_883`:

- `refused_again` counts this worktree's refusals of the key in ten minutes, not older ones, not another worktree's,
  and not a run that ran;
- `plainly` says "never starts here" for a 475 s test and nothing for a build, and "refused 3 times" at the third;
- the refusal then prints the hint's exact line and not `LOCAL=only`.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `refused_again`, `plainly`, `refuse(plain=)` | done |
| 2 | Self-test, docs | done |
| 3 | Sign-off (the inbox), land PRIORITY=1 | |
