# TDD 1169: a goal on a bench vessel, held for a time (puzzle system 2)

The puzzles' jugs ("the three cups of salt water into the jug marked salt water") and their held-for goals ("hold the tube at exactly 0 °C ... for five minutes": 16, 19, 20, 30, 35) need goals judged on a vessel of the bench where it stands, and goals met only once they have held for a time. The design is the inbox's answer to q1084 (2026-12-24): goals stay in data, and time is the lab's.

| Phase | What | Test |
|---|---|---|
| 1 | A game goal's `"item"`, a vessel of the bench, is judged where it stands. Its slot shows the goal and takes no hand-in; a submit with no slot never chooses it. An item that is not a vessel of the bench is refused at the bench's opening. | lab_tests `goals: a goal on a bench vessel ...`, `goals: a bench's goal naming no vessel ...` |
| 2 | `"for_s"`: met once its terms have held that long without a break, on the lab's clock. `since` (the ticks since they hold, -1 while not) is saved with the goal, not digested. A break starts it again. A save mid-hold is met at the same moment. | the same |

Goals are history, not state (GAME_SPEC §13.5): the sessions' records and digests do not move.
