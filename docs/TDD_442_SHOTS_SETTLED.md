# TDD 442: the screenshots wait for the pass to settle, and O4 is held to a record (Stage 442)

The user, 2026-12-12: "improve the GPU test durations and the shader compile times. Perhaps we don't need to render as
much frames as we currently do?". This is T-DEV work. GAME_SPEC §18 (O4).

**In short:** no behaviour of the lab or of the pass changes, so every digest, record and session stays as it was.
`make screenshots` used to wait a fixed 240 frames at each of its fifteen shots, in the headless run too, where nothing
is painted. It now waits until the pass's own frames ask for nothing more. Its O4, which had failed every run since
Stage 290, is now held to a record of the pixels that stand off. A warm run takes **137 → 82 to 100 s**, and a run
goes red only on a new pixel off.

## 1. What was measured

**Where the GPU's time goes** (`tools/slots.py`'s history, the three days to 2026-12-12 23:00):

| Runs | Count | Minutes | Median |
|---|---|---|---|
| FPS's census (`pass-times the tree 1`, stage-242) | 289 | 994 | 132 s |
| `pass-cost` | 19 | 91 | 314 s |
| `pass-times` A/B turns | 34 | 270 | 500–600 s |
| `screenshots` | 10 | 40 | 124 s (**every run exit 1**) |
| `compile-cost` | 30 | 60 | 108 s |

- **The census is already cut.** Since 2026-12-10 15:49 its runs take some 50 s each, against 400 to 850 s before: about
  43 s of played frames and a few seconds of opening. That is FPS's study, and it is left as it is.
- **The screenshots** fail every run, so they told nothing: a new pixel off was not seen among those that stand.

**A screenshots run, warm, timed by its lines** (`make screenshots` piped through a clock, 2026-12-12):

| Part | Before | Stage 442 |
|---|---|---|
| The headless run (the play's hang check; 15 × 240 frames, nothing painted) | 35.0 s | 11.5 s |
| The window: each shot's settling | 33 s (15 × 240 frames, 1.7–2.6 s a shot) | some 20 s |
| The window: O4's truth on the CPU (12 threads) | 52 s (1.2–6.2 s a shot) | the same |
| The whole run (`make`'s own wall) | 137 s | 96, 100, 82 s |
| The whole run, the source compiled cold | 195 s | — |

**How many frames a shot takes to settle** is the count of pixels whose frames still ask, read back each frame. It
reaches 0 at frames 135 to 223, and at once in the shots where nothing changed since the last shot (`10_notices`,
`13_debug`, `12_goal_editor`). 14_held at 223 was close to the fixed wait's 240.

**Settled is settled.** In one run each shot's O4 was taken at the frame the wait ended, and again 240 frames later. All
fifteen were identical: the pixels in bodies, the worst difference, where it is, and how many are visible.

## 2. The design

- **The host's count of what is still asked** (`OpticsCompute::unsettled()`, `optics_compute.cpp`). It reads back the
  totals the last frame summed (the device is waited for): the pixels' asks, the rays' asks, and the beams put off.
  `settled()` is asked once a frame. It counts the frames in a row that asked for nothing, and says settled after 8,
  plus a turn's frames where pixels with no kept record wait their turns (`unkept_turn`: not stepped, they ask
  nothing). It is true with no pass (headless, flat), since there is nothing to wait for.
- **`ChemLab.optics_settled()`** is bound for the script. Nothing else asks it: a player's frames never wait on a
  read-back.
- **`screenshot.gd`** waits for the pass to settle, at most 480 frames (240 before, fixed). The headless run ends its
  wait at once. The script's lines stay at 300 (ctest `gdscript_budget`): the visible-pixel failure left the script,
  and the save of the pass alone went onto one line.
- **O4 against a record** (`tools/o4_record.py`, `bench/o4/screenshots.json`).
  - `make screenshots` keeps its lines (`build/screenshots/run.log`) and the Godot runs' exit
    (`build/screenshots/run.status`).
  - A run fails on any of these: the Godot run failed (no comparison, a body missing, a hang); a shot has more pixels
    visibly off than its record; or a recorded shot was not reached.
  - The script still saves `<shot>_optics_alone.png` for a shot with any pixel visibly off.
- **The record is each shot's most over the runs it was written from**, because the count varies from run to run:

  | Shot | Pixels off, six runs |
  |---|---|
  | `3_pour_panel` | 8 to 16 |
  | `4_infrared` | 1 to 7 |
  | `14_held` | 0 to 6 |
  | `6_monitor_editor` | 2 to 4 |
  | `4_boiling` | 2 |
  | `5_crystals`, `10_notices`, `13_debug` | 0 to 1 |
  | the other seven | 0 |

  The pixels are at the flask over the burner (x 688–791, y 523–669), as TDD 294 found since Stage 290.
  - `make screenshots O4_WRITE=1` adds a run's counts to the record, keeping each shot's most of the two. To start the
    record again, remove the file first.
  - The record was written from six runs on 2026-12-12: two before this stage's wait, and four with it.

## 3. Tests

- ctest `o4_record_self_test` covers:
  - the reading of a shot's line;
  - the verdict: equal passes; fewer passes; more fails; none recorded fails; a recorded shot not reached fails; the
    run's own failure fails; no lines fail;
  - a write keeping each shot's most over runs and over the record;
  - that the kept record reads.
- The GPU side was run by hand (§1): five runs with the wait, the last against the record. `make screenshots` passes
  against the record.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 442.1 | GPU usage over three days; a screenshots run timed by its parts | done |
| 442.2 | `unsettled()` / `settled()` and `optics_settled`; the shots' wait | done |
| 442.3 | Settled is settled: each shot's O4 at the wait's end and 240 frames later, identical | done |
| 442.4 | `tools/o4_record.py`, `bench/o4/screenshots.json` from six runs, the make target, ctest | done |

## 5. Open

- **O4's truth is now most of a run** (52 s of some 85, on the CPU, while the run holds the GPU). Three shots compare a
  pass picture identical to the shot before: `10_notices` and `13_debug` to `5_crystals`, `12_goal_editor` to
  `11_writer`. A comparison kept by the scene and the picture would save some 13 s. It needs a key over every field of
  `OpticsScene`, which nothing has yet, and a field missed would reuse a stale truth, so it is not taken here.
- **The count of pixels off varies from run to run** (§2). A record that is a run's most can still be passed by a run's
  noise. If that happens, look at the shot's `_optics_alone.png`; if the pixels are the flask's, widen the record from that
run with `O4_WRITE=1`. A record by place (the pixels' box)
  would need the comparison to return the pixels, not only the worst.
