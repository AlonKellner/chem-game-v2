# TDD 973: the smooth walk plays a piece of a frame once for all its tiles, and four walk at once

The checker alone: no behaviour of the lab or the screen, no record and no limit moves (GAME_SPEC §12.8, SM1).

## Why

Main's walk of every experiment took 33,551 s of walking at c699e243c (2026-12-23 02:40) and 75,395 s at bc1bd1ebc (08:40), for the
102 experiments both walked: 5.6 and 12.8 runner-hours a run, and it is set for every six hours. The frames played rose 22 %, the
frames the walk plays again in its halvings 141 %.

Walked at five commits between, `seed` and `kc` had the doubled count at each, the first of them Stage 679's land; one other stage, 822,
landed after the 02:40 walk and before it, and names failures. 679 draws the lab across the whole screen. That a thing drawn larger moves
more tiles is the likely reason, not measured by itself.

A frame that moved the picture by much is halved for two of its tiles at a time (`SmoothMeasure::follow`). Each two that went into a
piece already played for others played it again from the same mark.

## What

| Phase | What | Test |
|---|---|---|
| 1 | `SmoothWalk::refine` keeps the pieces played for a frame, by what each is a piece of, until the frame's halving ends; the next tiles are held to those pictures | the smooth tests (60 cases) |
| 2 | `again` in the walk's `--json`: pieces taken from those kept | - |
| 3 | `smooth.yml` and `remote.py`'s walks: four at once with `LAB_THREADS=1`, two at once before; a walk's end 4,500 s, 3,000 s before | `remote.py --self-test`; the walks below |

A piece kept spends nothing of the frame's budget, so a halving is given up later than before, never sooner.

## Measured

Main's checker and this one on main's data, both at once on one runner (run 51353854017). What was found is the same in every field for all six.

| Experiment | Seconds | Frames played again |
|---|---|---|
| seed | 247 -> 209 | 11,140 -> 3,220 |
| spectra | 139 -> 127 | 3,672 -> 1,432 |
| kc | 383 -> 313 | 19,914 -> 5,114 |
| quota | 1,423 -> 1,139 | 68,455 -> 25,543 |
| iodine_clock | 1,659 -> 1,474 | 39,911 -> 17,551 |
| titration | 1,980 -> 1,323 | 64,929 -> 13,281 |
| all six | 5,831 -> 4,585 (21 % less) | 208,021 -> 66,141 |

Profiled after it (`seed`, on the Mac), 97 % of the walk's time is reading samples of pictures, and 2 % playing pieces. Much of the main
thread's is waiting for threads started for a few samples each.

## Four at once

Eight walks (`kc` three times, `seed` three times, `spectra` twice) on each of two runners, in either order (run 51364923048):

| Runner | Two at once, two threads each | Three, one thread | Four, one thread |
|---|---|---|---|
| a | 755 s | 613 s | 540 s |
| b | 1,098 s | 834 s | 779 s |

29 % less on both. Over the 48 walks, an experiment came out the same each time in every field but `seconds`. Stage 732 found no gain in three at once, with three
walks in all: the longest set the time. A walk by itself takes some 1.4 times as long so. The longest known, `ammine`'s 2,683 s, might pass the
3,000 s after which a walk was cut, so it is cut at 4,500 s; nothing it finds hangs on that.

Together with the pieces: 0.79 x 0.71, a little over half the runner time, if main's whole walk gains as these did. Its next run will show it.
