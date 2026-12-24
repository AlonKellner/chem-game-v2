# TDD 1141: a branch whose train passed at its tip boards though its own gate failed there

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-24 07:05)

1028's train e18f3763b passed CI at 06:33 and was held for the game train of ten (Stage 892). When the ten landed at 06:54 it was made again, and at boarding 1028 was taken out for its own gate's changelog_form on the same tip, 022f2a8c4. That was a heading a merge had kept wrong; the train's merge got it right. A stage lost a passed train and about 40 minutes.

| Phase | What | Test |
|---|---|---|
| 1 | A train whose CI passed keeps its branches' tips (train.passed_tips.json, 12 h, the newest 400). At boarding, an own gate that failed on a tip so kept is answered by that train: its full tier ran every entry the commit gate runs, on the branch merged. The branch boards, and is said once a tip; the train's own CI judges it again. LAND_TRAIN_ANSWERS=0: as before. | train self_test_1141 (@beside) |
