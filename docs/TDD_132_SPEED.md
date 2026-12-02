# TDD 132: Speed across the board (Stage 132)

GAME_SPEC §3 ("To come: speed across the board"). The user, 2026-12-01, at Stage 101's sign-off: "document a later
stage where we'll optimize the speedup across the board, trying to find weak points among all scenes, and make x10
at least possible in all of them, including this particular scene with the issues and optimizations you suggested,
as well as other specific optimizations for particular scenes, but also general optimizations to make it generally
faster across the board". Chosen next after Stage 134 landed (2026-12-02).

## What "10x possible" is

A host gives the lab's steps a budget of the CPU's time in each frame (GAME_SPEC §13.1, Stage 36): the Godot host 3
ms of a 120 Hz display's 8.3, so 0.36 s of steps in a second of the screen. At 10x a second of the screen is ten of the
lab's, run in steps of at most 1/6 s (a frame's span at its speed). So **a scene can run at 10x where its steps run
the lab ten seconds in 0.36 s of the CPU: a capacity of 27.8 of the lab's seconds a second of the CPU, or more**, at
the 10x step's cap. The step's cost is measured on the machine the gates run on (an Apple M-series laptop); the
survey says which.

## Design

- **The survey** (`chem_tool study pace <experiment>`; `tools/pace_survey.py` runs every one side by side and writes
  the table): an experiment's bench and its tutorial, followed through with its own gestures (as the tests' pupil
  does: `lab::perform`, the pupil's gestures moved into the game layer so the tool and the tests share them), the
  lab waited on a third of a second's frame at a time. At each step's start, and every minute of the lab's time while
  it is waited on, **a sample**: the lab copied (saved and loaded: it goes on exactly as it would), and ten of its
  seconds run at the 10x step's cap, timed: the CPU's seconds, the steps, their mean length, and what limited them
  (the guide's last measure: a temperature, an amount, hidden heat; or the cap; or an event). An experiment's
  capacity is its worst sample's, with that sample's step and what limited it. The sessions likewise, a sample at
  each command.
- **The gate entry**: each experiment's and session's worst capacity held against a floor (the survey's table as data,
  `data/pace.json`), so a change that slows a scene fails the gate; the floor 27.8 where the stage has brought it there.
- **General and particular remedies** as the survey finds them (GAME_SPEC §3's list: what every step pays, computed
  only where what it depends on changed; the bell jar's); each with its measured gain. A change to the guide's limits
  is recalibrated against `chem_tool converge` and shown to the user.
- **Held**: every golden record, every converge case, the invariants on every step.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 132.1 | `lab::perform` (the pupil's gestures in the game layer), `Lab::guide_reason`, `chem_tool study pace`, `tools/pace_survey.py`; the table | |
| 132.2 | General remedies (what every step pays), measured | |
| 132.3 | Particular remedies (the scenes the table finds under 27.8: the bell jar first), measured | |
| 132.4 | The gate entry (`data/pace.json`'s floors), documents, the commit gate and the pre-land, the user's sign-off | |

## Measured

**The first survey** (2026-12-02, main at e4a935266 with Stage 132.1's tools; `python3 tools/pace_survey.py --jobs 6`,
the thread's CPU time, an Apple M-series laptop). Each experiment's worst sample: the speed a host's step budget then
allows (the lab's seconds a second of the CPU times 0.36), its steps in ten of the lab's seconds and their cost, and
what the guide measured most often. 68 experiments; **33 under 10x**:

| experiment | speed | steps / 10 s | ms a step | where | what held its steps |
|---|---|---|---|---|---|
| ammine (alone, 75 samples, 41 min) | 0.3x | 377 | 26.5 | step 8 (Into the ice bath) | tetraammine copper sulfate (Stage 130: salts in water and ethanol) |
| precipitate | 0.5x | 2271 | 2.95 | step 5 (It turns black) +60 s | copper tetrahydroxo, copper oxide |
| copper_cycle | 1.0x | 2400 | 1.48 | step 4 (It turns black) +64 s | copper hydroxide, copper oxide |
| alum | 1.1x | 2400 | 1.41 | step 19 (Dry on the suction) +5109 s | aluminium hydroxo ion, crucible hidden heat |
| peroxide | 1.1x | 2018 | 1.65 | step 4 (its syringe on) | the syringes' hidden heat |
| siphon | 1.4x | 2161 | 1.16 | step 3 (Draw the air out) | the syringe's hidden heat |
| gravimetric | 1.6x | 1922 | 1.17 | step 21 (Until it is dry) +1433 s | the crucible's hidden heat |
| bell_jar | 2.2x | 821 | 1.98 | step 3 (It boils, and cools) | the jar's hidden heat, the beaker's nitrogen |
| molar_volume | 2.6x | 2326 | 0.59 | step 3 (The syringe on its mouth) | the syringe's hidden heat |
| thermometer | 2.9x | 136 | 8.98 | step 4 (Into the hot water) | the thermometer's hidden heat, its T |
| activity_series | 3.2x | 491 | 2.30 | step 3 (A metal in each) | hidden heat, magnesium ion |
| hydrogen_volume | 4.8x | 1765 | 0.43 | step 4 (Collect it) | the syringe's hidden heat |
| redox_titration | 4.9x | 288 | 2.56 | step 19 (Nearly there) | sodium ion, tetrathionate |
| vinegar | 4.9x | 388 | 1.89 | step 13 +140 s | acetic acid, hydroxide |
| dumas | 5.0x | 692 | 1.43 | step 9 +740 s | the flask's hidden heat |
| ksp | 5.3x | 289 | 2.36 | step 15 | chloride ion |
| quota | 5.3x | 754 | 0.89 | step 14 (Drained) | copper sulfate trihydrate in the funnel |
| buffer | 5.4x | 555 | 1.19 | step 4 | hidden heat, sodium acetate |
| combustion | 6.0x | 2400 | 0.25 | step 7 +120 s | the wick's hidden heat |
| demo | 6.5x | 757 | 0.73 | step 29 (Boil it down) | the beaker's and the condenser's hidden heat |
| conductivity, magnesium_oxide, carbonate_curve, yield, standard, syringes, mixtures, torricelli, hardness, standardise, titration_curve, antacid, titration | 7.1x to 9.5x | 63 to 2161 | 0.24 to 7.3 | | an ion at a titration's end point; hidden heat; the cap with costly steps (syringes 6.6 ms, mixtures 7.3 ms) |

Two kinds: **too many steps** (about 2000 in ten seconds: the guide's least step, 1/240 s, held by a small cell's hidden
heat (a syringe's, a crucible's, a wick's) or by a solid the equilibria refill), and **costly steps** (the thermometer's
9 ms, the syringes' 6.6, the mixtures' 7.3). At 10x, ten of the lab's seconds have 0.36 s of the CPU: 60 steps at the
cap may cost 6 ms each. ammine's survey took longer than its 1800 s (measured alone: below).

## Found

- **A save made after a vessel is stood in a full bath, before the next step, did not load** ("a rigid cell's solids and
  liquids do not fit in it": the survey's dumas, its flask in its bath, the tutorial's clock held after the stand). The
  stand shrinks the bath's room by what the flask displaces (1157 to 776 mL for 801 mL of water); the next step's
  overflow spills the excess into the tray. The running lab holds that state between the command and the step; the
  load refused it (D2: a save loads and goes on exactly). Now a saved world's build (`World::Builder::set_saved`, the
  save's loader alone) accepts an open rigid cell over-full where the world has somewhere to spill (a sealed or frozen
  one is refused as before): its next step spills exactly as the original's. A new bench still holds what fits. Test: `bath: a brim-full beaker saved the moment a tube is stood in it ... (Stage 132)`.

## Open
