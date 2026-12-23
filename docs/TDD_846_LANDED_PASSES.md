# TDD 846: a gate does not run again what has just passed

Tooling only: no behaviour of the lab, no limit and no record moves. An entry is still run wherever none of its keys passed.

## Why (2026-12-22, 23:24)

Stage 840 changed `tools/train.py`; its train ran 2,626 entries in 24 shards. Of the 2,390 its first 22 shards ran (334
minutes of CPU), 2,163 (102 minutes) had passed at the very same keys six minutes before, in Stage 820's own gate or in the
trains before it. Two causes:

1. Stage 820 landed alone, on its own gate. A gate joined the states of its train's branches and of the newest trains; a
   stage landed alone is in neither, and main's own gate had not ended.
2. `gate_cache.union` put each joined state's keys (up to 32 an entry) before the others and cut at 32, so the last state
   joined was the only one left. A train of ten "added 1,588,213 passes" and kept a small part.

| Phase | What | Test |
|---|---|---|
| 1 | `union`: an entry's keys by turns, each state's newest first, at most `UNION_KEEP` (64) | `tools/test_gate_cache.py` |
| 2 | `ci.train_states`: the own gates of the four newest stages on main joined too | `tools/ci.py --self-test` |

## Replayed on that train's entries

| The states joined | Entries not run again, of 2,390 | CPU minutes, of 334 |
|---|---|---|
| as it was | 0 | 0 |
| phase 2 alone | 320 | 10 |
| phase 1 alone | 474 | 15 |
| both | 2,163 | 102 |

What is left (some 230 minutes) had passed nowhere on that binary: the long entries, which the commit tier (Stages 787 and
845) leaves to main.
