# TDD 1132: a train made again for a rider taken out keeps its rest first, as one main moved past does

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-24 06:25)

At 05:58 the game train of ten was given up (Stage 1035) because 1079's land had taken it out. Unlike a train main moved past, it wrote no record (train.protected.json, the proven set). So 1027 boarded game-2 beside it and landed at 06:16 over data/pace.json, and the remake 395ca48ad was voided again: about 80 minutes of ten stages.

| Phase | What | Test |
|---|---|---|
| 1 | settle's taken-out path keeps the rest as `moved_ends` does: `protect` (Stage 892: other lanes' passed trains don't land over it; Stage 1122: they board nothing over it) and `proven_kept` (Stage 887: its lane's next train). Not for a stacked train or an empty rest. LAND_OUT_KEEPS=0: as before. | train self_test_1132 (@beside) |
