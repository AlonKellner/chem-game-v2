# TDD 577: a coat that takes up what it grew all together (built, and dropped)

Stage 577 (GAME_SPEC §12.3 "Drawn as it was until it moves visibly"; R-GPU-5, T-GPU-5). Findings only: nothing in the game
changes. TDD 570 §4 left Open why Boiling points of mixtures missed some 30 % of a 120 Hz display's refreshes while it
boiled: its tubes' dew, growing a ring at a time, had the pixels about each ring traced again before they settled. This stage
had each coat take up what it grew all together, at most every quarter second (the user's choice of the interval); timed
against main as it had become, it gained nothing, and the user dropped it.

| Phase | What | Status |
|---|---|---|
| 577.1 | The interval, measured (§1) | Done |
| 577.2 | `coat::taken`, built (§2) | Built, dropped |
| 577.3 | Timed against main (§3) | Done: no gain |
| 577.4 | The user's choice | Signed off as findings: the code dropped (2026-12-18) |

## 1. The interval

Each coat taking up what all its rings grew at once, at most every so long: one paced play of mixtures each (a temporary
switch in composing, on Stage 570's branch with main to Stage 569):

| Taken up at most every | Refreshes missed while it boils | Half seconds that stutter |
|---|---|---|
| 250 ms | 2.19 % | 7 of 73 |
| 500 ms | 4.24 % | 12 |
| 1 s | 3.03 % | 6 |
| 3 s | 3.62 % | 7 |

The play these were set against, 30 %, was timed before Stage 568 had merged; the same tree without the switch was not timed.

## 2. What was built

`coat::taken(was, now, px_cm, screen_ms, taken_ms)`: `coat::held`'s block, taken up only where 250 ms of the screen's clock had
passed since the coat last took any up (`OpticsPrint::coat_taken_ms`); a first block, or another coat (its head told apart), at
once. It failed `lab_tests.threaded.6`: the scene made with the lab on its own thread is the scene made without it, frame by
frame, and with the thread a state reaches the screen at another frame, so a coat took it up at another time. A take-up by the
lab's steps would have kept that.

## 3. Timed against main

Main at Stage 570's land (5a8aeba29: Stages 568, 569, 571, 574, 563, 538 with it), two turns each, the display waited for:

| Mixtures, waiting on the lab | Main | Stage 577 |
|---|---|---|
| Refreshes missed | 8.06 %, 9.92 % | 10.10 %, 6.62 % |
| Half seconds that stutter | 27, 28 of 73 | 25, 20 |
| A frame | 9.06, 9.25 ms | 9.27, 8.92 ms |
| Composing a frame | 3.20, 3.11 ms | 3.30, 3.21 ms |

Main had come down from 30 % to 8 to 10 % without it: Stage 568 has rings half as far as one told apart drawn anew with it
(GAME_SPEC §12.3), so a coat's rings already change together. What is left is no one thing: a frame of 9.1 ms is the
processor's 3.2 ms and the passes' 6, one after the other, and no frame's processor part is over 8.33 ms.

## 4. Lessons

- Time a change against main as it is on the day, before asking for a choice built on an older baseline (TDD 494's lesson
  again): the 30 % had been mended by a stage that landed between the measurement and the question.
- Whatever paces the picture by the screen's clock must leave the threaded and plain scenes alike (`test_threaded.cpp`).
