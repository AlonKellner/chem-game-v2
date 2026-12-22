# TDD 795: the train's re-run scripts take the slots first

Tooling only: no behaviour of the lab and no record moves.

## Why

A direct land (Stage 771) and a carried tooling train (Stage 656) re-run here the scripts that both changes reach:
about 30 s on 2 slots. They queued behind the Mac's other runs, and after 60 s a run is refused.

At 19:06 on 2026-12-22, Gate's 787 was refused this way (train-recheck waited 181 s behind times-record and shots).
It went by a train, about 100 runner-minutes and half an hour, for a 30 s check.

| Phase | What | Test |
|---|---|---|
| 1 | `recheck_here` runs its scripts with `SLOTS_FIRST=1` (Stage 792): ahead of every queued run, over the cap after 10 s. `LAND_RECHECK_FIRST=0`: queued, as before. | `train --self-test`: the re-run is asked with SLOTS_FIRST |
