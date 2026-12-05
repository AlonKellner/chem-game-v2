# TDD 216: The governor under a load that misses every other frame (Stage 216)

GAME_SPEC §12.3 (The budget is held to what a frame costs), §18 (O34). The roadmap's T-GPU-4; R-GPU-5. The user,
2026-12-05, after Stage 201 left it Open: "Fix the governed close-up next".

## 1. What was wrong

Stage 201 left Le Chatelier's bath seen close at 13 ms a frame at the floor's budget of rays, ungoverned, but from 29
to 55 ms governed, run to run, on the same code (`docs/TDD_201_LEAN_PASS.md` §6). Its frames alternate: a lab step's
(the tubes' colours change, every pixel of the bath re-coloured: 50 to 70 ms at 150,000 points, some 25 at 38,000) and
one between (some 5 ms, whatever the budget).

Stage 187's governor lowered the budget only after two frames **in a row** missed the target; a frame kept reset the
count. A load that misses every other frame never makes two in a row: the budget stood wherever it was when the
alternation began, and so the close-up's cost was the luck of its first frames. Its judge of a cut read the median of
the four frames after it, halfway between the quick frames and the slow.

## 2. The design

- **Misses are counted over the last ten frames** (`Governor::WINDOW`): two of them (`MISSES`) lower the budget, by
  what they missed by on the mean. A steady load is lowered after two frames as before; one slow frame lowers
  nothing; a load that misses every other frame, or one in three, is lowered. Ten is O34's own measure: nine frames in
  ten keep the target. A frame of the CPU's, and one while a futile cut is held, count as not missed; a cut and a
  raise empty the window (the misses before were another budget's).
- **A cut is judged by the frames after it that still miss**, on their mean, against the misses before it: a load that
  misses every other frame is judged by its slow frames. None of the four missing: the cut bought the target.
- `Rules::in_a_row`: Stage 187's count, for O34's self-test.

## 3. Invariants and tests

- **O34** (`lab::check_governor`, now with a periodic load: one frame in `period` costs base + per_k a thousand points,
  the rest `light_ms` whatever the budget), `test_governor.cpp`:
  - the zoomed bath re-coloured every other frame (13 ms + 0.31 a thousand points, 5 ms between, as measured after
    Stage 201): lowered to the floor within a second;
  - a load the floor keeps, heavy every other frame and one in three (2 ms + 0.1): nine frames in ten keep the target,
    its mean budget at least six tenths of what keeps it;
  - a re-colouring every other frame that no budget shortens (20 ms, 5 between): left at its ceiling (each cut judged
    futile and taken back);
  - Stage 187's loads as they were.
- **Self-test**: the governor counting misses only in a row, on the load the floor keeps heavy every other frame: 240
  of 480 frames keep the target, and O34 fires.
- One slow frame lowers nothing; two in the last ten do, a quick one between (`test_governor.cpp`, the stall's case,
  restated: Stage 187 asked two in a row).

## 4. Measured

On the GPU (M3 Pro, windowed; `make pass-cost PLAY=build/close.json`, Le Chatelier's bath seen close, its `close` mark
of 360 frames, governed; `LAB_PLAY_SERIES=1`). Both rules on one build, three pairs back to back (a temporary switch
for Stage 187's rule, not kept). **The machine was busy** (load 30 to 48: main's verification under the sanitizers,
another session's checks), and every frame was slower than in Stage 201's runs (the settled bench 16 to 20 ms a frame
where it was 7), so the times compare the two rules with each other, not with Stage 201's.

| ms a frame, the close mark | Stage 187's rule (in a row) | the window |
|---|---|---|
| run 1 | 93.2 | 73.5 |
| run 2 | 87.9 | 74.4 |
| run 3 | 157.6 | 58.0 |

What the budget did (run 3, thousands of points, the mark's first frames on): the window's 143, 72, 36, 30 within 16
frames, then the floor to the mark's end; Stage 187's 300 for some 120 frames, then 150. The settled, zoom and restart
marks within a run's noise of each other.

## 5. Open

- The close-up's own cost at the floor's budget: Stage 201 measured 13 ms a frame on a quiet machine (ungoverned, the
  rays' budget 1 point); a lab step's frame there some 20 ms, over the target whatever the budget. The governor holds
  the floor and can do no more: what is left is the re-colouring's (`docs/TDD_201_LEAN_PASS.md` §6).
- The times above again on a quiet machine.

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | Misses over a window, a cut judged by its slow frames; O34 under a periodic load and its self-test | done |
| 2 | Measured on the GPU, both rules on one build | done (a busy machine) |
| 3 | The user's sign-off ("Approved, land 216", 2026-12-05) | done |
