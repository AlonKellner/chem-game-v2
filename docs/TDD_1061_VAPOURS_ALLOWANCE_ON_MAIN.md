# TDD 1061: vapour's accepted pace allowance is on main ahead of Stage 827

`data/pace.json` alone: no behaviour of the lab and no record of it moves.

Since Stage 881 (foam) landed on 2026-12-23 at 19:17 main itself fails `make pace-hold` on one row: vapour at 100x, `work_most`
1.46 of its record, about 90.1 M instructions against the 89.8 M allowed (85,524,827 and the check's 5 %). The conductor's
hold read it so at deb38a1b2 and d240a6a80. A land that runs the check on a tree with that main in it is taken out of the
queue for main's fault: 1040 (citations) passed the check at 19:20 and failed it at 19:46, that main merged between.

| | before | here |
|---|---|---|
| vapour, `owed`, `x100`, `work_most` | 85,524,827 | 86,190,476 (90.5 M with the 5 %) |

- The number is the one the inbox accepted on the user's behalf for Stage 827 (request 729, 2026-12-23), and the two lines
  are 827's own, so the two merge. The inbox accepted them for main with 881 in it, ahead of 827, the same evening, under
  the pace authority the user gave it.
- It is owed still: Stage 998 cuts the row to about 48 M.
- It is not widened again: if 827 on top of 881 passes 90.5 M, its train says so and it goes to the inbox.

Test: `tools/check_pace.py --self-test`; the conductor's hold on main after the land.
