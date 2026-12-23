# TDD 797: the Godot suite ends

The Godot host headless and its suite's runner; no behaviour of the lab, no record and nothing a player hears moves.

## Why (2026-12-22)

Since Stage 715 landed (14:37 UTC) the Godot suite hung on CI's runners in 13 of about 75 runs begun from 15:00 to 19:10; none of
93 in the five hours before. About 700 runner-minutes, each hang holding its branch's gate up to the job's two hours. In the
log read to its end every test had passed and Godot had not exited.

| Phase | What | Test |
|---|---|---|
| 1 | Headless, the sound's player is made and not played (nobody hears it); `LAB_SOUND=1` plays it all the same, `LAB_SOUND=0` makes none | `test_the_optical_pass_lies_between_the_two_flat_layers` (the player is there); the suite run 48 times each way (below) |
| 2 | The lab leaving the tree stops its sound and lets go of its playback before the player is freed (Sound's reading of 715: the reference was held past it); a player's game quits by it too | the suite, played, 48 times (below) |
| 3 | `run_tests_parallel.sh`: the suite at most `SUITE_MOST_S` (300 s; it takes some 20), and one stopped by it fails, its last lines said | the script |

## Measured

