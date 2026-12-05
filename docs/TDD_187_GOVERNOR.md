# TDD 187: The frame's ray budget held to what a frame costs (Stage 187)

GAME_SPEC §12.3 (the rays' budget), §18 (O34). The roadmap's T-GPU-4, and the governor of
`docs/roadmap/GPU_QUALITY.md` §4 (T-GPU-2's, its first part); R-GPU-5. The user, 2026-12-04: "170 first, then T-GPU-4";
2026-12-05, after the measurements below: "Governor, then render scale".

## 1. What was measured

**Le Chatelier's bath seen close** (`data/plays/tubes.json`, its `close` mark, zoomed 1.25⁸): some 150,000 pixels in
bodies, twelve times the whole view's. They never settle under the frame's budget of rays (300,000 points: they ask
some 3 million), and the frame costs what the budget buys. On the GPU (M3 Pro, `make pass-cost`, windowed, ms a frame):

| The rays' budget (`LAB_RAY_POINTS`) | 30,000 | 75,000 | 150,000 | 300,000 |
|---|---|---|---|---|
| close | 50 | 82 | 113 | 170 |
| restart (ten frames, every history started again) | 24 | 30 | 46 | 81 |
| settled (the whole view) | 14.1 | 11.2 | 11.4 | 11.6 |

About 40 ms of the close-up is not the budget's. The CPU's count (`LAB_RECOLOUR_FRAMES`, every 8th pixel, scaled to the
screen; the tallies in `~/Library/Caches/chem-game-v2/wip/stage-187/diag187.patch`): every one of its 151,000 pixels
is stepped every frame (each still asks); 58,000 change their key a frame (the bath's colour changes at every other
frame: a vessel's key holds its liquid's rows to the bit) and re-read their kept beams; 3,400 beams are traced
(levels crossing their grains at the zoom, Stage 171); of 2.4 million meetings of rays with surfaces, the corrections
take 2.0 million.

**What was tried and not kept**: a vessel's key holding its colours as Stage 137 holds its colour tag (a hundredth of
each row): re-keyed pixels 58,000 to 15,000 a frame, the close-up 171 to 161 ms, the rest within a millisecond or so.

**The marks after a zoom timed a moving view**: a view moves for `Ui::VIEW_QUIET_MS` (120 ms of the clock) after its
last change, tracing nothing (Stage 42), some 2 ms a frame; `whole`'s 60 frames were some 55 such (a frame-by-frame run,
`LAB_PLAY_SERIES=1`), and whether a run's were depended on its stalls (Stage 170's "28 to 3 ms", `docs/TDD_170_ROUTES.md` §6).

## 2. The design

- **`lab::Governor`** (`lab/governor.hpp`): a host gives it each frame's time (from the frame before: Metal gives the
  pass no timestamps) and its CPU's part (the screen, the scene, the pass sent, the list painted), and traces the next
  frame's rays under the points it returns (`OpticsCompute::set_ray_points`).
  - **Lowered** after two frames in a row miss the target (a refresh at 120 Hz, a tenth over: `SLACK`) while the
    CPU's part keeps it: by the frame's share of the target (to a half at most, a tenth at least), never under
    30,000 points (`FLOOR`).
  - **A cut is judged**: where the four frames after it are shorter by less than a quarter of what it would buy a
    frame that is all rays, it is taken back and the budget held for 120 frames (a settled bench re-keying, the CPU's
    steps: what no budget shortens).
  - **Raised** by a quarter after eight frames that keep the target; the wait doubled (to 128) when a raise is
    followed soon by a cut, halved when one holds, back to eight at the ceiling.
  - A frame over a second (a shader's first compile) tells it nothing.
- **The C API**: `cg_ui_set_governor(target_ms, ceiling)` (off as opened), `cg_ui_frame_cost(frame_ms, cpu_ms)` (the
  next frame's budget), `cg_ui_governor_lowered`. The Godot host turns it on at a refresh of 120 Hz, its ceiling the
  rays' budget (`LAB_RAY_POINTS`'s where given); `LAB_GOVERNOR=0`: off, the pass's own cost timed.
- **A play's step at rest** (`"rest": true`, `chem-play/1`): its frames begin once the view is at rest; the frames
  until then are given unmarked (`Play::WAIT_MOST` at most). Every play's mark after a zoom is one (`complexes`,
  `mercury`, `nested`, `thermal`, `tubes`, `tubes_free`, `viewer`).
- `LAB_PLAY_SERIES=1` prints each mark's budget frame by frame beside its times.

## 3. Invariants and tests

- **O34** (`lab::check_governor`, `test_governor.cpp`): on a GPU whose frame is a fixed part and a part in proportion
  to the budget, from the ceiling: nine frames in ten keep the target where the floor can; the mean budget at least six
  tenths of the most that keeps it (the ceiling where the rays cost nothing); the budget within its bounds, and never
  lowered for a CPU's frame. Loads as measured: a settled bench, a stir, a heavier stir, the zoomed bath, a CPU's frame,
  a settled bath re-keying. Its self-test fires on a governor that raises at every frame it keeps, on one that lowers
  for the CPU, and on one that keeps a cut that buys nothing.
- A stall teaches it nothing; one slow frame lowers nothing; off at no target; the zoomed bath gone, back at its
  ceiling in 88 frames.
- `capi_c_smoke`: off as opened; two frames of 40 ms lower the budget.
- `test_play.cpp`: a step at rest waits for the view (a clock of the test's own), then gives its own frames.

## 4. What it changes

The picture settles to what it did: the rays find the same, over more frames where a frame is heavy. On the GPU (M3
Pro, windowed, `make pass-cost`, ms a frame; governor on and `LAB_GOVERNOR=0`, the plays with the marks at rest):

| Play, mark | off | on, round 1 (no cut judged) | on (cuts judged) |
|---|---|---|---|
| the tubes, settled | 14.5 | 17.2 | 13.2 |
| close (zoomed) | **181** | 58 | **64** |
| whole | 37.1 | 24.9 | 26.0 |
| carried | 13.1 | 14.1 | 13.7 |
| set down | 27.1 | 21.8 | 21.8 |
| restart | **89.9** | 24.7 | **23.2** |
| the cost play, pour | 12.8 | 13.3 | 13.0 |
| rest | 7.6 | 7.7 | 8.3 |
| stir | 12.0 | 10.4 | 12.1 |
| fast | 8.4 | 8.8 | 8.9 |
| infrared | 7.1 | 7.1 | 8.3 |
| restart | 15.0 | 7.3 | 14.5 |

- **Round 1's settled bath** (17.2): its frames 14 to 25 ms whatever the budget (re-keying, the CPU's steps), the
  governor sat at its floor and the bath's pixels settled the slower: what judging a cut is for (the budget's series,
  `LAB_PLAY_SERIES=1`). With cuts judged it stays at its ceiling there, 13.2.
- **The cost play's last run** had the display's refresh in it (its settled frames 8.33 ms to the hundredth: the window
  synchronised, `play.gd` asks it not to be) and its stir's frames alternating 33 and 6 ms for some 150 frames (the
  lab's steps; a load of 16): two misses in a row came late, and its stir is the run's. Its restart's ten frames start
  from where the mark before left the budget (round 1's at the floor, the last at its ceiling).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 187.1 | The close-up measured: the budget's share, the CPU's count, a key held to its colours (not kept) | done |
| 187.2 | `lab::Governor`, O34 and its self-test | done |
| 187.3 | The C API, the Godot host; a play's step at rest | done |
| 187.4 | A cut judged by the frames after it | done |
| 187.5 | The frames' cost on the GPU (§4) | done |
| 187.6 | The docs; the gate; the pre-land; the user's sign-off | Done: "Approved, land 187" (2026-12-05) |

## Open

- **The zoomed bath stays at some 50 ms**: past the budget, its 150,000 pixels' own work (each stepped, a third
  re-keyed, levels at the zoom retraced). The user's next: a zoomed view traced on a coarser grid (T-GPU-3's render
  scale), "Governor, then render scale".
- **What a player is shown**: whether the governor holds the budget down now (`cg_ui_governor_lowered`; GPU_QUALITY
  §4.4), with T-GPU-2's tiers.
- **The probes and the thermal camera** read rays under a share of the wall clock (`ui_readout.cpp`), not this budget.
