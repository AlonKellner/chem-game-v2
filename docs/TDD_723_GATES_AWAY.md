# Stage 723: gates to GitHub's runners when this Mac's slots are full

Tooling only: no behaviour of the lab and no record moves.

## Why

The inbox, for the user (2026-12-22): "the bottleneck has moved to this Mac". At 10:33 UTC GitHub ran 22 jobs (Pro's
limit is 40, Stage 722), while all 10 of this Mac's slots were held, 7 runs waited for them and the load was 29.6 on
12 cores. A local commit gate takes 6 slots. The user's priority: sessions, not resources, are the bottleneck. So a
gate (and any run over a minute) goes to GitHub when the slots are full, and local runs stay for quick checks.

## What

- `tools/slots.py run --away COMMAND`: where the slots would not be free within `SLOTS_AWAY_WAIT_S` (20 s) and the run
  is a gate or expected (its history) to take over `SLOTS_AWAY_S` (60 s), it leaves the queue at once and runs COMMAND
  (`goes_away`, `go_away`; logged with `away`); a run that would have been refused past `LOCAL_MOST_S` (its wait and
  length, or a wait given up) goes too. `LOCAL=here` keeps it here as before; `LOCAL=gpu|only` never go.
- `tools/remote.py gate [--no-wait]` (`gate_away`): CI's commit gate (`stage.yml`) on the worktree as it stands:
  - a clean tree: HEAD's own (its verdict, on HEAD's commit, is the one a land reads later);
  - edits not committed: a snapshot commit (HEAD its parent; the branch and the index untouched; no request file);
  - asked on the branch where its pushed tip is that commit; else pushed to `gate/<branch>/<sha9>` and asked there (the
    branch itself never moves: a train may carry it; no workflow runs on a push to `gate/`), waited for, its failures
    said, and the ref deleted (also where it could not be asked); `--no-wait` leaves it to `remote.py prune`, which now
    deletes ended `gate/` refs as it does `run/` refs.
- `commit_gate.ask_here` takes a branch and a commit (the gate ref's).
- The Makefile: `make gate` names `tools/remote.py gate`; `make check TC=|LTC=|LSF=` names `make remote-check` with the
  same filter. A full `make check` and `make quick` are unchanged (the first is refused past five minutes as before;
  `quick` already sends its rest to the runners).

## Checks

- `slots.py --self-test`: `goes_away`'s rule (a gate or a run over a minute, slots not soon free, an away command, not
  held here) and `self_test_away`: a holder takes both of two slots, a gate with `--away` runs its away command (its
  exit code returned), leaves the queue; with `LOCAL=here` it stays (refused past its bound, the away not run).
- `remote.py --self-test` (`self_test_723`): clean and pushed, asked on the branch with nothing pushed; clean and not
  pushed, HEAD to a gate ref and the ref deleted; edited, the snapshot's gate, failed and said; not asked, the ref
  deleted all the same; not waited for, the ref left; main has no branch gate.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `slots.py --away`, its rule and self-test | done |
| 2 | `remote.py gate`, its self-test, `prune` of gate refs | done |
| 3 | The Makefile's gate and check filters; docs | done |
| 4 | Sign-off (the inbox) and land | |
