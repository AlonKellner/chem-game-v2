# TDD 1057: a branch is behind only one queued ahead of it

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 19:57; the inbox: bring the general rule)

Two branches were each held behind the other. 780 was queued at 14:57 behind 880 and 914. 880 was taken out at 19:21 and queued again at 19:57, behind 780 and 939. 780's old "behind 880" came alive again with 880's return. Neither is made on the other, so Stage 1043 did not clear it. 911, behind 880 alone, was held for nothing new.

| Phase | What | Test |
|---|---|---|
| 1 | train behind_looked_at, each round: a "behind" on a branch queued after this one (its "at" later; one that left the queue and came back is queued anew) is dropped and said. Two branches cannot each be ahead of the other, so there is no cycle. LAND_BEHIND_AHEAD=0: kept, as before. | train self_test_1057 |
