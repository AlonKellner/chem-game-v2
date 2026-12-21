# TDD 671: a supply from the cabinet is the hand's at its click (Stage 671)

Stage 588's fix-forward (the inbox, 2026-12-21: main's carry records). GAME_SPEC §13.1, §12.3 "What moves is shown
where it is", §18 O50; R-SMOOTH-1.

## 1. Why

Main failed `carry_record` after Stage 588 landed (run 50823635509 on 433820b9f): of the carried play's seven marks, one,
"across", was over its row where the moved bottle is over another body (`over_share` 4.72 % against 2.54,
`over_jump_share` 10.26 against 9.02). Run again on the runners: main's tip 433820b9f fails so (run/HEAD/33ea9315a), and
9a2a8ca72, just before 588, holds all seven (run/HEAD/cf34380fe); between them only 588 changes the game. The GPU's
record of the same play (`bench/carry/carried_gpu.json`, `make carry-gpu`) failed on the same mark: `share` 2.21 %
against 1.7, `share_worst` 20 against 8.79, `jump_share` 3.93 against 3.33 at e51bafa77, and holds at 14576b6b5, before
588 (Artifact's runs).

The entry had not run since the screen changed: its ctest labels key it on `data/`, `bench/carry` and
`tools/carry_record.py` alone, though it runs `chem_tool`. Dev's Stage 668 keys every such entry on the binaries its
command names (no change to `native/CMakeLists.txt` here).

**The cause.** Stage 588 made an item with no rise to make the hand's only once the pointer has moved it (`hand_follow`:
`gone > 0`), so that a burner clicked for its valve stays under its gauze. That rule also held a supply taken from the
cabinet (its fresh copy). In the carried play the dichromate is clicked out of the cabinet and rests 20 frames,
unmarked, before "across" carries it. Before 588 its change to the hand's layer and the hand's ease came in those
frames. After 588 they came in the first frames of "across", over the cabinet's jars, which made that mark worse.

## 2. The change

`hand_follow` (`ui_compose.cpp`): a supply taken from the cabinet (its copy while it is fresh, `fresh_copy`, or the box
itself) is the hand's at its click, as before 588. What stands on the bench, on or under something still waits for the
pointer to move it (Stage 588).

Tests (`test_smooth_screen.cpp`): a supply taken from the cabinet is on the hand's layer from its first frame, the pointer
still (Stage 671); Stage 588's burner clicked under its gauze holds as before.

## 3. What it was held to

| Check | Before (main 433820b9f) | After |
|---|---|---|
| `carry_record` (runners) | "across" worse (run/HEAD/33ea9315a) | all seven marks hold, no re-record (run/stage-671/6ebaead56) |
| `make carry-gpu` (this Mac) | "across" worse | all seven marks hold, no re-record |
| SM1, all 93 experiments | main's records | no row of its own (run/stage-671/20906b160; below) |

**The walk's rows.** Held to `bench/smooth/`, the full walk on 671's code finds 15 rows new or worse, in 11 of the 93
experiments (`demo` 31, `heating_curve` 10, `mixtures` 11, `alum` 4, 5 and 18, `separating_funnel` 14, `ammine` 5 and 6,
`extraction` 26 and 27, `specific_heat` 6, `hardness` 2, `quota` 6, `iodine_clock` 12). None is 671's: main without 671
finds each of the 15 by the same amount, in as many tiles and frames (run/HEAD/a248c0c95). They are main's own, against records not made again
since. No record is written here.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The cause, the change, its tests | done |
| 2 | The carry records held, CPU and GPU; the full SM1 walk | done |
| 3 | Docs, the gate, the sign-off, the land | in progress |
