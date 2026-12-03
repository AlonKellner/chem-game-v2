# TDD 164: The lab's steps on a thread of their own (Stage 164)

GAME_SPEC §13.1 (The steps on a thread of their own), §19. The redesign's T-CORE-14 (`docs/roadmap/REDESIGN.md`);
R-CORE-1. **No behaviour of the lab changes**: no digest, no record, no golden moves. What changes is where a
frame's steps are run, and so how many of them a frame of the host holds.

## 1. What was there

A frame of the screen (`Ui::frame`) ran its steps itself, on the host's one thread, under a budget of the CPU's time
(Stage 36: the Godot host's 3 ms of a 120 Hz display's 8.3), and then the scene, the draw list and the optical pass
were made. So the lab's steps had 0.36 of a second of the CPU for every second of the screen, whatever the machine,
and a second core stood idle. Since Stage 160 the pace of most experiments is their steps' cost, not their number:
by the recorded floors (`data/pace.json`, the slowest of three surveys) 24 of 72 experiments reach 100x at the 100x
step's cap with that share.

## 2. Design

The survey before the stage (2026-12-03) weighed three forms: (a) the frame's steps run beside the frame's painting
and are joined before anything else touches the lab; (b) a free-running thread with a queue of commands and
published snapshots (about 125 places where the screen asks the lab and expects its answer at once would be
reworked); (c) steps run ahead and rolled back (wants cheap snapshots, T-LAB-4). This stage is (a).

- **The stepper** (`Ui::Impl::work`, `launch`, `step_batch`): one thread a screen, started at the first frame that
  asks. A threaded frame (`Ui::set_threaded`, `cg_ui_set_threaded`) computes what it owes as it always did, hands it
  over as a batch (`Impl::Batch`) and returns. The stepper runs `Lab::run` in the pieces `Ui::frame` runs them in
  (whole steps, the frame's first checked, an alarm stops them, the budget's pieces).
- **Collected by whoever asks** (`Impl::collect`, `finish_batch`). Every method of `Ui` but those a host paints
  with first waits for the batch, at the end of its step, and then does what a frame does after its steps: an
  alarm's ring, the view made again, the tutorial's following, what is owed to the next frame. The screen's every
  use of its lab goes through one handle (`Impl::Held`) that collects first, so nothing of the screen can reach the
  lab while the stepper has it; the lab's tables, which stand as opened, are read without waiting.
- **What never waits**: `draw()`, `optics()`, `view()`, `scene_view()`, `view_moving()` (and the C API's
  `cg_ui_playing`, `cg_ui_play_shot`). They are made of the screen's own view of the lab as the frame's steps
  began (the last collection's view; made again before the steps are asked where the lab was changed behind the
  screen, by a command given to `lab()` itself): a picture shows the lab a frame late. `Ui::waits()`
  (`cg_ui_waits`) counts the collections that found a batch running, so a host and the tests can see that painting
  asked nothing.
- **The stepper's stack** is a first thread's (8 MB, by `pthread` where there is one), not the half megabyte macOS
  gives a thread a library starts: the steps are the same code on either thread.
- **While painted, the view stands** (`Impl::Painting`). If something painted does ask the lab (only the debug
  panel's lines do), the batch is waited for but what the screen makes of it is left until the painting is over:
  the view a painting reads is never made again under it. (Found by the threaded run of the suite: a collection in
  the middle of `compose()` replaced the view it was reading.)
- **A tutorial's frames.** Without the thread a tutorial's frame advances the lab a second at a time and follows the
  tutorial after each. On the stepper, after each second the tutorial is asked, of the lab's view made there,
  whether it would make anything of it (`Tutorial::settled`: its step done, a failure); if so the batch ends for
  the screen's thread to follow it, and if not what it tracks of the view is kept (`Tutorial::sampled`,
  `Tutorial::merge`). Under no budget the collecting thread, having followed, runs the rest of the frame at once,
  so the frame holds what it held.
- **The same steps** (D1). The steps are `Lab::run`'s, whole, with the frame's `longest`, on one thread one after
  another (§3: no threads inside a step). Under no budget a frame holds exactly the steps it holds without the
  thread. Under a budget, how many a frame holds was always the machine's.
- **The budget is a floor, the thread's most a ceiling** (`set_threaded(on, most_ms)`). The steps have the budget
  whoever waits, as on the screen's own thread; past it they go on while nobody waits for the lab, in pieces of a
  millisecond's steps at most (`PIECE_MS`: what the screen then waits), until they have had `most_ms`. The first
  form ended the steps wherever the screen asked: a screen whose frames come one upon another (no display's beat, or
  frames that run over it) asks at once, and its frames held one piece each, the checked step, fewer than without
  the thread. Found in `chem_tool study speed`'s scene of a controller at its trials.
- **The host** (`native/hosts/godot/chem_lab.cpp`). Threaded wherever there is a second core (`LAB_THREADED=0` in
  the environment: as before). What asks the screen of its lab each frame (progress, pictures, exports) is asked
  before `cg_ui_frame`; after it only the scene and the draw list are made. The budget stays 3 ms; the most on the
  stepper is three quarters of the display's frame (6.2 ms at 120 Hz, 12.5 at 60): the screen's thread is busy
  with its frame meanwhile, and the last quarter is for a step that runs over and for the screen to take its lab
  back before the next frame's input, so a frame is not made late by its steps. A frame asked by hand
  (`ChemLab::frame`: a tool's, a test's) runs its steps before it returns, as it did.
- **The stepper is scheduled as the screen's thread is** (macOS: the user-interactive class): its work is the
  frame's own.
- **`LAB_THREADED=1`** in the environment turns the thread on for every screen of a process: how the screen's own
  tests are run threaded.

## 3. What it gives

- The steps' share of a second of the screen at 120 Hz: 0.36 to 0.75 (2.1 times); at 60 Hz, 0.18 to 0.75. The
  redesign's row said "a whole core, 2.8 times": that is form (b)'s figure. Form (a) leaves the stepper idle from
  the end of its most to the next frame's launch.
- The screen's own thread gives its lab a few tenths of a millisecond a frame (the wait for the last steps' end,
  their view made) in place of 3 ms and more: the frame has that for its painting.
- **Measured** (`CHEM_SPEED_AT=100000 chem_tool study speed`, its two last rows a scene: frames on a 120 Hz beat,
  the clock asked for more than the steps can give; 240 frames; a machine other sessions were also using, so the
  figures move by a third from run to run). Steps a frame, and the screen's thread's time on its lab a frame:

  | scene | 3 ms on the screen's thread | on the stepper (3 ms, to 6.2) |
  |---|---|---|
  | dissolving, stirred | 11.3 steps, 3.45 ms | 24.4 steps, 0.39 ms |
  | boiling into the condenser | 12.1 steps, 3.36 ms | 20.5 steps, 0.40 ms |
  | poured by hand | 20.0 steps, 3.15 ms | 45.5 steps, 0.12 ms |
  | decomposing | 17.4 steps, 3.19 ms | 17.9 steps, 0.15 ms (the clock asked was reached) |
  | dissolving, monitored (a controller at its trials: a step is 5 to 10 ms) | 10.8 steps, 10.7 ms | 7.8 to 12.2 steps, 8.4 to 9.0 ms |

  With the thread's most set to the budget (3 ms on either thread) the two rows hold the same steps (8.8 and 8.8;
  5.5 and 5.9): the thread itself costs the steps nothing.
- By the recorded floors, at the 100x step's cap: 24 of 72 experiments at 100x or more with 0.36 of the CPU, 38 of
  72 with 0.75 (`tools/pace_survey.py` prints both counts). The 34 under it, from the least: ammine 4, alum 8,
  bell_jar 9, activity_series 19, copper_cycle 19, peroxide 25, combustion 31, torricelli 33, quota 34,
  magnesium_oxide 36, ksp 38, thermometer 40, buffer 41, standard 44, demo 47, antacid 56, redox_titration 59,
  molar_volume 60, carbonate_curve 60, prepare 64, divider 65, yield 69, dumas 71, iodide_electrolysis 71,
  conductivity 72, gravimetric 72, freezing_point 75, heating_curve 77, vinegar 87, hydrogen_volume 89, iodine_clock
  92, specific_heat 96, solution_heat 99, hardness 100.
- The pace gate's floors (`data/pace.json`) are in the lab's seconds a second of the CPU and do not move.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 164.1 | The spec (§13.1, §19); `Tutorial::settled`, `sampled`, `merge`; the stepper, the batch, `collect`, `Held`, `Painting`; `Ui::set_threaded`, `waits`; `test_threaded.cpp` | Done |
| 164.2 | The C API (`cg_ui_set_threaded`, `cg_ui_waits`; the C smoke test); the Godot host (threaded, its budget, its frame's order); `pace_survey.py`'s second count | Done |
| 164.3 | The screen's whole suite threaded (`LAB_THREADED=1`); the thread sanitizer over the screen's tests; the budget as the steps' floor and the thread's most; the study's row; the host measured | Done |
| 164.4 | The gate, the pre-land, the user's test and sign-off | Done (signed off: "Approved, land 164 and proceed") |

## Verified

- **`native/tests/game/test_threaded.cpp`** (six cases). Under a budget of three steps and a most of eight (a clock
  of the lab's own steps) a frame asked at once never holds fewer steps than the frame on the screen's own thread,
  nor more than the most; left alone, it holds the most. A free bench's frames hold the same steps on the stepper,
  frame for frame, at 1x and at 600x; the screen is painted while a frame's steps run and nothing it is painted
  with waits (`waits()` unchanged), and a pointer's move, a reading, a command each find the steps run; the optical
  scene made every frame while the lab changes is the scene made without the thread, and the debug panel's lines,
  asked while painted, wait for the steps and leave the view standing; an experiment followed strict with its own
  gestures ends with the same steps and the same digest; under a real budget a tutorial completes, and a screen
  closed with a frame in flight closes clean. The C smoke test: painting does not wait, the next call does, a
  screen is closed with its steps in flight.
- **The whole of the lab's suite with the thread on** (`LAB_THREADED=1 ctest -R "^lab_tests|^capi|chem_tool"`, 976
  entries). First run: 962 passed, and two crashed (`cost.4`, `kept.1`: the collection inside `compose()`, fixed
  by `Impl::Painting` and by reading the lab's tables without waiting). After the fixes three entries differ, each
  by what the design says and none by what the lab does:
  - `walls.8`: the first frame's picture is of the lab as its steps began (the haze just as the stirrer stopped);
    every frame after is the unthreaded run's, step for step.
  - `speed.2`: under a budget a frame's steps end where the screen asks for its lab, so a budgeted frame read at
    once holds fewer steps than an unbudgeted one.
  - `tubing.9`: the test keeps a `Lab &` over its frames and commands through it, which `Ui::lab()` now says not to
    do with the thread on (a reference kept over a frame does not wait).
- **The thread sanitizer** (`native/build-tsan`, `-DCHEM_SANITIZE=thread`): `test_threaded.cpp` and the C smoke
  test, and with `LAB_THREADED=1` `test_ui`, `test_debug`, `test_cost`, `test_kept`, `test_notices`, `test_speed`:
  no race reported.
- **The host's frames** (`make pass-cost`, `data/plays/cost.json`, the window's marks, a frame's mean in ms; the
  thread on, then `LAB_THREADED=0`): settled 6.70 and 6.97, carry 6.71 and 7.01, pour 9.88 and 10.03, rest 10.03
  and 10.17, stir 20.47 and 20.96, fast 10.92 and 10.84, infrared 8.67 and 9.10. The play's frames are the optical
  pass's, its steps few: the thread costs a frame nothing. What it gives the clock is the study's table above, and
  the screen's "keeping" figure in the user's own test.
- **The Godot host's suite**: 15 of 15. Its first run with the thread failed one
  (`test_frames_advance_the_clock_and_keep_every_total`: a frame asked by hand was cut at its first step by the
  next call): a frame asked by hand runs its steps before it returns.
- `speed.2`, of the three entries above, holds again with the thread on since the budget became the steps' floor.

## Open

- **A whole core** wants form (b): the stepper running through the frame's boundary, commands queued to it and the
  view published by it. The quarter of a frame left idle here is its gain, and the view made on the stepper's
  thread (it is made on the screen's at each collection now).
- **The web build** has one thread: its steps keep their 3 ms of a frame, and R-CORE-1's measure there is 278 of the
  lab's seconds a second of the CPU.
- **The debug panel** asks the lab for its lines while painted, so with it open a frame waits for its steps where it
  is painted (correct, and slower: a frame's steps end early).
