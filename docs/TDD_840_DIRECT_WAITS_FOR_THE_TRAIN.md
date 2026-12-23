# TDD 840: a direct land waits for the game train it would void

Tooling only: no behaviour of the lab and no record moves.

## Why (Gate, 2026-12-22 23:20)

A game train's verdict holds over a land only where that land's change is apart from the train's (carried_over).
Otherwise it is made again and gated again. A game branch landed alone (Stage 771) while a game train gated voided the train twice in an hour:
- 123541c1f (702, 652, 704) passed at 23:02, all 28 jobs and 188 runner-minutes, and was made again for 797, landed alone at 22:51;
- f76fcb28d, the first game train at the commit tier, was voided by 820 (native/game/src/verify.cpp, native/CMakeLists.txt), landed alone at 23:18.

| Phase | What | Test |
|---|---|---|
| 1 | The direct lane tries a game branch only if it is apart (Stage 765's test, the impact map) from every game train gating, its stacked one too; one not apart, or not known, waits and is said once. Tooling branches are tried as before. | self_test_840 |
