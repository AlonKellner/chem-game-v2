# TDD 311: the frame census — every experiment as a person plays it, against 8.3 ms

GAME_SPEC §19 (the performance budget, R-GPU-5: 120 fps); the roadmap's T-GPU-5 (a profile first). What the user
asked after Stage 303 (2026-12-08): "the most effective way to bring rendering speeds back under the 8 ms budget for
the majority of cases; I want 120 fps if possible". The answer agreed was a census first, then the scene composed
only where something changed (Stage 312). This stage is the census: a way to measure, its measurement, and what it
says Stage 312 should be. No behaviour of the game changes: every digest, record, session and golden is as it was
(a play's new step is read only by plays that name it).

## 1. What was missing

Every frame measurement so far is of a bench play (`data/plays/cost.json`, `viewer.json`, `tubes.json`): a few
scripted marks, mostly at rest or carrying, on four benches. No measurement said what a player's frames are across
the game's experiments, nor which part of a frame is over the budget where it is. Stage 272 found the bench plays'
frames CPU-bound (the scene composed, `plain_pour`); Stage 290 then opened every experiment fitted, closer, and the
tubes' 304 showed that a fitted view costs more of the GPU.

## 2. What was built

- **A play's `person` step** (`lab/play.hpp`, chem-play/1): `{"person": S}` plays the tutorial open on the screen as
  `chem_tool verify`'s pupil plays it at a person's pace (`lab::play_as_person`: reading, reaching, gestures at a
  hand's speed, waits on the lab), for at most S seconds of the screen, on the play's own frames. The pupil runs on a
  thread of its own and the two take turns (a mutex and a condition): it acts only inside `Play::next`, while the
  play waits for it; each frame it asks for is owed and paid by the host's frames (`Play::next(ui, seconds)`: the
  host's 1/120 s under a play, Stage 280), so the host's frame loop draws every frame the person sees. A frame is
  marked "<mark>: acting" or "<mark>: waiting" (the pupil asked for a frame of more than 1/60 s: the lab waited on).
  At its seconds, or when the play is replaced, the pupil's thread ends at the next frame it asks for (`Stopped`).
  The step has no gestures of its own: one with a pointer, button, text, key, zoom or command is refused.
  `Play::person_ended()` says how it ended ("" the tutorial complete, "stopped", or the pupil's reason).
- **`data/plays/census.json`**: the template: the game opened, the experiments' menu, the experiment's row clicked
  (fitted and strict, as a player opens it), 60 frames, then `{"person": 120}`.
- **`make census`** (`tools/census.py`; ONLY=, CENSUS_S=, READ=1): each experiment with a tutorial (74) played from
  the template in a window on the GPU, the governor on (`tools/pass_times.py --governed`, `LAB_PLAY_SERIES=1`: every
  frame's milliseconds, its CPU's four parts and the rays' budget), each run its own turn of the GPU's queue
  (`tools/slots.py gpu`), and before each a wait while another game window is open (at most 3 h). The tables: each
  experiment's frames, mean, the share over 8.33 ms, the share whose CPU's part alone is over, the CPU's parts (the
  game's frame, the scene composed, the pass sent, the list painted) over every frame and over those over; by phase
  (opening, acting, waiting). Where the person stopped short of the tutorial's time (`data/times.json`) it says so.
  `READ=1` re-reads the kept logs.
- The host's series prints tenths of a millisecond (it printed whole ones); `play.gd`'s frame bound 6,000 → 60,000
  (a census play is some 14,600 frames); `pass_times.py --limit S`.
- **A GPU run's snapshot dated when it is taken** (`tools/gpu_snapshot.py`, Stage 286's): a GNU `cp` first on the
  PATH has no `-c`, so every snapshot was a full `copytree`, which keeps the project's own date; a project not
  changed for a day was then pruned as stale by any other session's GPU run while this one played from it
  ("Invalid project path", or the game's directory gone under it). The census lost four experiments to it on the
  evening of 2026-12-08 (re-run). Now the system's `/bin/cp -c` (a clone) and the snapshot's date set at once.

## 3. The census

Apple M3 Pro, 1920×1080, 2026-12-08, the tree at 52c337cd (main at 7cdfc030 merged), every experiment up to 120 s
of the screen (14,550 frames at 1/120 s), the governor on, vsync off: a frame's milliseconds are from one `_process`
to the next. 74 experiments, 785,302 frames. Four were re-run alone (two lost to the snapshot's pruning, two that
overlapped a game window); `standardise`'s person stopped at 97 s of its 112 (a wait it did not see end: not a frame
matter).

| Phase | Frames | Mean ms | Over 8.33 | CPU's part alone over | CPU's parts (game/composed/sent/painted), mean | the same, over the budget |
|---|---|---|---|---|---|---|
| opening | 11,100 | 8.6 | 38 % | 2 % | 0.6 / 1.8 / 0.0 / 1.3 | 0.6 / 1.9 / 0.0 / 1.1 |
| acting | 417,930 | 7.2 | 24 % | 3 % | 0.2 / 2.8 / 0.0 / 0.8 | 0.2 / 3.8 / 0.0 / 0.9 |
| waiting | 356,272 | 9.4 | 46 % | 9 % | 0.0 / 3.6 / 0.1 / 0.7 | 0.1 / 4.8 / 0.1 / 0.8 |
| all | 785,302 | 8.2 | 34 % | 5 % | 0.1 / 3.1 / 0.0 / 0.7 | 0.1 / 4.4 / 0.1 / 0.8 |

A display at 120 Hz hands out whole refreshes, and the governor keeps a frame within a tenth over the target
(`Governor::SLACK`: 9.17 ms). By how far over:

| ≤ 8.33 ms | 8.33–9.17 | 9.17–16.7 (a refresh missed) | > 16.7 (two or more) | at the governor's floor | the CPU's part alone past 9.17 |
|---|---|---|---|---|---|
| 66 % | 7 % | 21 % | 6 % | 1 % of frames (3 % of those past 9.17) | 3.8 % of frames (14 % of those past 9.17) |

**By experiment** (the share of frames within 9.17 ms): 16 of 74 keep 95 % or more, 21 keep 90 %, 31 keep 80 %, 62
keep half. The full table is `build/profile/census.json` (`make census READ=1`); the extremes:

| Experiment | Frames | Mean ms | Over 8.33 | CPU alone over | composed, mean / over the budget (ms) |
|---|---|---|---|---|---|
| ksp | 14,550 | 15.6 | 84 % | 74 % | 11.0 / 12.2 |
| redox_titration | 14,550 | 13.7 | 66 % | 41 % | 8.8 / 11.3 |
| lechatelier | 8,852 | 9.7 | 59 % | 43 % | 6.0 / 7.8 |
| activity_series | 14,550 | 12.4 | 75 % | 32 % | 6.5 / 7.3 |
| dumas | 14,550 | 12.6 | 83 % | 30 % | 5.7 / 6.5 |
| vinegar, titration, titration_curve | 8,638–14,550 | 9.1–10.2 | 43–63 % | 10–12 % | 4.3–5.2 / 5.2–6.1 |
| fizz | 13,850 | 12.6 | 73 % | 0 % | 1.0 / 1.0 |
| hydrogen_volume | 14,550 | 11.8 | 67 % | 0 % | 2.3 / 2.4 |
| thermometer | 14,550 | 11.5 | 63 % | 0 % | 2.7 / 2.8 |
| molar_volume | 14,550 | 10.1 | 63 % | 0 % | 2.2 / 2.3 |
| beer, rates, electroplating, crystal_violet, spectra | 7,082–14,550 | 3.2–6.9 | 0–2 % | 0 % | 1.6–2.7 |

## 4. Two causes

**(a) The scene composed, on the CPU.** In eight experiments (ksp, redox_titration, Le Chatelier, activity_series,
dumas, vinegar, titration, titration_curve) the CPU's part alone is over the budget in 10 to 74 % of frames, and the
scene's composing is 4 to 12 ms of it. Over every experiment it is 3.1 ms a frame (4.4 on the frames over), the
largest of the CPU's parts by far; the game's own frame (its steps on their thread, Stage 164) is 0.1 ms, the pass
sent nothing, the list painted 0.7. What composing nothing would bring: between 14 % of the frames past 9.17 ms
(those whose CPU's part alone is past it: the CPU and the GPU's frames overlapped) and 56 % (those that come under
with the composing's milliseconds taken away: the two in series). Stage 312 measures where between.

**(b) GPU work the governor's rays do not reach.** In the other experiments the frames over the budget are the
GPU's, and the governor is not at its floor: 3 % of the frames past 9.17 ms are at 30,000 points, the mean budget
221,000. The governor cut, found the frames no shorter, and held (Stage 293's hold: a cut that bought nothing is
not tried again yet), rightly: in fizz, cut from 188,000 to 75,000 points, its frames went on alternating long and
short (19 and 12 ms, then 16 and 3). Of the frames past 9.17 ms, 60 % come in runs of such frames, 14 % in a long and
short pair (one frame waiting on the GPU, the next not).

Fizz's census play timed pass by pass (`make pass-times TURNS=1 PLAY=build/census/plays/census_fizz.json`: the
governor off, each pass ended and waited for; a mark's median, ms), at the host's budget and at 75,000 points:

| Its waiting frames (12,900) | the screen | corners | lean | full | parts apart | meter | sum | pixels listed |
|---|---|---|---|---|---|---|---|---|
| 300,000 points | 0.77 | 1.29 | 3.74 | 8.42 | 12.90 | 0.44 | 19.45 | 10,519 |
| 75,000 points | 0.74 | 1.28 | 3.54 | 6.53 | 1.30 | 0.43 | 13.85 | 4,161 |

The rays' budget reaches the parts read apart (12.9 → 1.3 ms) and little else: at a quarter of the rays, 12.5 ms
of passes are left, the full pass 6.5 ms over 4,161 listed pixels and the lean pass 3.5 over the screen. A waited
mark reads high after heavy frames (TDD 304 §4: the player's own frames, governed, are 12.6 ms on the mean), so
these say where the time is, not what a player waits. While fizz waits its gas bubbles rise and burst; which of the
full pass's per-pixel work they make (Stage 233's bubbles, the re-keyed pixels under them) is not split here.

## 5. What Stage 312 should be

Two stages, in this order (the user's choice to make, §8):

1. **Stage 312 as agreed: the scene composed only where something changed** (T-GPU-5, `REDESIGN.md` §4). It is
   the one cause common to many experiments that the CPU can measure, deterministic and testable without a GPU
   (the composed scene's bytes the same, whether made whole or in part), and it is the whole frame in ksp,
   redox_titration, Le Chatelier and activity_series. Its gain on a player's frames is measured by `make census`
   on its own experiments (ONLY=) against this census, which settles §4 (a)'s 14 to 56 %.
2. **Then the GPU's fixed work, split by pass in the GPU-bound experiments** (fizz, hydrogen_volume, thermometer,
   molar_volume, seed, mountain, siphon, bell_jar, mixtures): `make pass-times` on each one's census play, at the
   host's budget and a quarter, as fizz's above; a change chosen by what one pass or feature holds across them.
   Fizz's says the full pass's per-pixel work over a few thousand pixels, not its rays.

Neither touches the rays the governor already holds, nor the picture.

## 6. Invariants and tests

No invariant changes (the game's behaviour is not changed). `native/tests/game/test_play_person.cpp`:

- "a person step plays the open tutorial to its end as verify's person does, on the play's own frames, acting and
  waiting by turns": capillary and divider played to Complete on the play's frames, their seconds those of
  `data/times.json` (capillary 1,168 frames, 9.73 s against 9.7; divider 1,328, 11.07 s against 11.1); capillary's
  person waits, divider's never.
- "a person step stops at its seconds…": stopped at 3 s (360–361 frames, "stopped"); a play replaced while its
  person acts; with no tutorial open, "no tutorial open".
- "a person step has no gestures of its own": the refusals.
- "the census's play opens capillary from the experiments' menu as a player opens it, then plays its tutorial to its
  end as a person": `data/plays/census.json` on the catalogue, strict, both acting and waiting frames.

ctest `census_self_test` (the series' formats the host prints, the play made from the template, the tables from a
log); `gpu_snapshot_self_test` gains a project dated two days back, its fresh snapshot not pruned. The new lab test
file passed under ASan on Linux (`make remote-check ASAN=1`).

## 7. Open

- The CPU's and the GPU's parts of a frame: in series or overlapped. §4 (a)'s 14 to 56 % is that question.
- The three experiments main gained while the census ran (Stage 302's `combustion_ideal`, `freezing_ideal`,
  `thermometer_ideal`, the shadow lab's pairs) are not in it: `make census ONLY=` plays them.
- `standardise`'s person stopped at 97 s of its 112: the census's play gives 120 s; a wait longer than the person's
  patience (verify's own limit), not looked into.

## 8. Phases

| Phase | What | State |
|---|---|---|
| 311.1 | A play's `person` step (the pupil on its own thread, the play's frames), its tests | built |
| 311.2 | `make census` (`tools/census.py`), the template, the host's series in tenths, its self-test | built |
| 311.3 | The census on the GPU, every experiment; a GPU snapshot dated when taken | done (§3, §4) |
| 311.4 | The GPU's fixed work split by pass (fizz) | done (§4) |
| 311.5 | The user's look at the findings, and the choice of Stage 312 | signed off ("Sign off and land 311, then start 312", 2026-12-08): 312 as §5 (1) |
