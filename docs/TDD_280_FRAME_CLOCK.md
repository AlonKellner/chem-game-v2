# TDD 280: a play's frames on the screen's clock

GAME_SPEC §12.3 (the view's rest), the exposure (Stage 90). Asked for by the user (2026-12-07), from Stage 253's Open:
a study that plays a play with `rest`, or waits for the view's rest, ran on the machine's clock. Its frames then
differed from run to run, and twice in Stage 253 that sent a study the wrong way. **Every digest, record, session and
picture is as it was.**

## 1. What read the machine's clock in a frame

| What | Where | Kind | In 280 |
|---|---|---|---|
| The view's rest after a zoom or pan (`VIEW_QUIET_MS`, 120 ms) | `Impl::view_moving`, `set_view` | the screen's time | its frames' seconds |
| The probes' scene, made again every `READING_EVERY_MS` (100 ms) | `src/ui_readout.cpp` | the screen's time | its frames' seconds |
| The display's exposure step (Stage 90) | `optics_compute.cpp` (host) | the screen's time | the seconds the host gave the frame |
| The lab's step budget (`set_budget`; the host's `LAB_STEP_BUDGET_MS`) | `ui.cpp`, the step loops | a cost | the machine's, as before |
| The probes' and the colour reader's rays (`PROBE_BUDGET_MS`, `COLOUR_BUDGET_MS`) | `src/ui_readout.cpp` | a cost | the machine's, as before |

The screen already kept its own clock (`Impl::clock`: the seconds each `Ui::frame` was given, summed); a replay already
read its view's rest from it (Stage 200). Now every screen does (`Impl::screen_ms`). A host gives its frames the
display's seconds, so live play is as it was. A play's frames are given 1/120 s each (`chem_tool study pass`, the
Godot host's `cg_ui_frame` while a play runs, the tests), so its view rests after the same frames on any machine and
under any load, with no tool setting a clock. `Ui::set_clock` now sets only what a frame's work costs.

The host's exposure stepped by the machine's time between two runs of the pass; it now steps by the seconds the host
gave the frame (`OpticsCompute::set_frame_seconds`, from `ChemLab::frame_seconds_`; the side passes and the demo too).

## 2. Tests

- **New**: `test_play.cpp`, "play: a play's frames are the screen's clock's, not the machine's ... (Stage 280)".
  - The same play (a zoom, its rest, a carry, a pour) is run twice: once with the machine's clock standing, once with
    it leaping a second a frame.
  - Every frame must match: its mark, whether the view moves, whether a scene was made, and the scene's table.
  - The view must move for the zoom's 4 frames and the 13 after it.
  - On the machine's clock (`screen_ms` returning `clock_ms()`) it fails: the standing clock never lets the view rest,
    and the play runs 400 frames instead of 129.
- **Moved onto frames**: two tests moved their own clock without frames.
  - Stage 42's O20 (`test_view.cpp`): its +200, +50 and +200 ms are now frames of those lengths.
  - Stage 187's play at rest (`test_play.cpp`): its machine clock now leaps a second a frame, and the view still rests
    after 14 frames of 1/120 s.
- `make pass-ab BASE=origin/main`: **same bits**, 230 marks of 13 plays in double and single precision. The study
  already ran on a frame clock of its own, which it still sets; that clock now matters only for the probes' rays.
- Stage 273's colour reader (`lab_tests.a11y_colour`, 6 cases) passes on the merge; its ray budget is a cost, on the
  machine's clock.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 1 | The view's rest and the probes' scene on the screen's clock; tests | done |
| 2 | The host's exposure by the frame's seconds | done |
| 3 | The cost play on the GPU, run to run | Open (§4) |
| 4 | Docs | done |

## 4. Open

- **The host's cost play, run to run.** Peer 69 found the cost play's `rest` mark on the GPU at 15, 22 and 36 ms of
  passes over three runs of the same source (governor off). That mark is at 1x, after a pour, with no view moving, so
  of this stage's changes only the exposure step reaches it. Here, three runs gave one windowed run (the headless
  warm-up hit its time limit twice on a loaded machine; a warning that the GPU was shared was the slots check's
  mistake, fixed by Stage 272): `rest` 38.5 ms a frame, against 43.3 in the one other whole run.
  69's runs give the same 8,975 listed pixels and no jobs at `rest` on every run, while the corners and the full
  pass take 15 to 53 ms. So the work that varies is not the listed count. Next to read: rays and band steps per frame
  (`LAB_COUNT`), run to run.
- **What a frame's work costs, in a play.** In a host the lab's step budget and the probes' rays still go by the
  machine's time. At 1x the budget seldom binds, but the cost play clicks 600x (`fast`), and from there how far the
  lab gets each frame depends on the machine. Taking a play's frames' steps whole, as a replay does (Stage 200), would
  make the host's plays repeatable at speed. But `make pass-cost`'s frame times at that mark would then include every
  step. Not done; to measure, then for the user.
