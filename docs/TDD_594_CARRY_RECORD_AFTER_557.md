# Stage 594: main's carry record after Stage 557 (fix forward; GAME_SPEC §12.3 "What moves is shown where it is", §18 O50)

Nothing in the game changes. `bench/carry/carried.json`, Stage 578's record of how torn the carried play's moves are
shown, is made again on main's tip, with the user's approval (2026-12-19).

## 1. The cause

Since Stage 557 a vessel taken up comes nearer to the eye over 0.15 s, a little larger each frame; until then it was
nearer in one frame. The pass carries a moved body's picture only where it is as wide and as high as it was (TDD 578 §3;
its Open: "a body that changes size on its way is not carried until it has its size"). So the frames of a vessel coming
into the hand are traced afresh, not carried, and two marks of the play are more torn than their rows: ctest
`carry_record` (the long tier) failed on main from 9bba4c5c5, and with it every train whose change reached it (found by
the sessions of Stages 572 and 565).

## 2. Measured (`make carry-check`, main 28317c381)

| Mark | Mean, recorded → now (%) | Worst frame (%) | Most ghosts |
|---|---|---|---|
| close (zoomed, the bottle taken up and carried) | 4.52 → 4.37 | 9.43 → 11.83 | 19 → 13 |
| set down | 4.75 → 5.33 | 20.51 → 20.51 | 1 → 2 |

The other five marks are as recorded, to the digit. O50 holds in every straight move, as before; the pour and its
upright, turned in hand, are measured and not held (TDD 578), and are as recorded.

## 3. Open

- A body whose size eases (557's nearness) could be carried scaled, from the anchor's resampling (TDD 578 Open). The rows
  would come back under the old ones.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | `make carry-record` on main's tip, APPROVED=1 (the user, 2026-12-19) | done |
| 2 | The commit gate; landed at once (every train failed it) | |
