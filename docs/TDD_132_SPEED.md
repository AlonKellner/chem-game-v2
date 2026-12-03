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
| 132.1 | `lab::perform` (the pupil's gestures in the game layer), `Lab::guide_reason`, `chem_tool pace`, `tools/pace_survey.py`; the table | Done (landed first, 2026-12-02) |
| 132.2 | General remedies (what every step pays), measured | Done: the guide's two changes, the closure's budget, `solve_together` (landed first, 2026-12-02); a tube's roots kept, a vessel's shape kept, the joint solve's combinations |
| 132.3 | Particular remedies (the scenes the table finds under 27.8: the bell jar first), measured | The thermometer and ammine (the costly steps); the rest by the redesign (the user, 2026-12-02 and 2026-12-03: docs/roadmap/REDESIGN.md's T-CORE tracks) |
| 132.4 | The gate entry (`data/pace.json`'s floors), documents, the commit gate and the pre-land, the user's sign-off | Done: `tools/check_pace.py`, a `pace_<id>` entry each (the user, 2026-12-03: "Gate entry and close"; signed off: "Approved, land") |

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

**The guide's two changes** (132.3, for the user's approval: they move the demo session's record), each case of
`data/converge` guided against its run at 1/120 s (the largest difference after any command, in instruments'
resolutions; the steps):

| case | before | steps before | with both | steps |
|---|---|---|---|---|
| demo | 0.632 | 187,576 | 0.664 | 20,893 |
| heating_curve | 7.43 | 1,792 | 8.01 | 1,793 |
| hydrogen_volume | 0.0385 | 15,037 | 0.338 | 1,975 |
| syringes | 2.05 | 113 | 2.05 | 97 |
| freezing_point, iodine_clock, lechatelier, rate, seed, sides, solution_heat | as before | as before | as before | as before |

(`syringes` at 2.05 and the demo's 187,576 steps against Stage 117's 0.04 and 53,538: both before this stage's
changes, see Found.) The survey with both: **24 of 68 under 10x** (33 before): precipitate 0.5x to 2.4x, copper_cycle
1.0 to 2.6, peroxide 1.1 to 4.4, the siphon, gravimetric, molar volume, hydrogen volume, syringes, titration and
standardise past 10x. The demo session: its record moves from command 8 (the same in 14,224 steps, 14,313 before;
its crystals 10.057972 g, 10.057793 before; its water 26.675609 g, 26.674920).

**The costly steps** (after the first land; `chem_tool pace`, the worst sample's speed, the machine shared with other
sessions' gates, so a few tenths either way):

| scene | before | after | what |
|---|---|---|---|
| thermometer | 2.7x | 8.0x | a vessel's shape less what stands in it kept (asked three times a step: a fifth of it); a tube's rate roots kept by every bit of their arguments (a Jacobian's column asks every crossing away from its node again exactly: a third of them); a stretch's friction factor once for its two ends; Churchill's join by squaring and its root by its series where the smaller is under 0.38 of the larger; a root's bracket from the law's proportion; a node's bracket by the secant (a ghost's pressure moved kilopascals between rounds, and four-fold reaches from a millionth of it took ten tries) |
| ammine (steps 7 to 9, its salt crystallising in ethanol) | 0.6x | 5.7x to 7.8x | the joint solve: a reaction left out as a combination taken back when those it combined leave, and which is one told on the scaled slopes (below); NRTL's pair weights kept; the mixed solvent's dielectric constant once a probe, not twice; the joint solve's loops over its reactions' species alone |

**The survey after the costly steps** (2026-12-03, `tools/pace_survey.py --jobs 6`, six side by side, so each a little
slower than alone: the thermometer 5.6x here, 8.0x alone): **22 of 68 under 10x** (24 before). Precipitate 2.4x to 7.3x
(the joint solve's two fixes); ammine's worst is now its washing (step 16, 1.3x: copper hydroxide forming in the wash,
2,364 steps); alum 1.6x (the crucible's hidden heat, 2,400 steps); copper_cycle 1.8x (copper tetrahydroxo, 2,400
steps); bell_jar 3.2x; activity_series 4.1x; peroxide 5.2x; thermometer, buffer, quota 5.6x to 5.8x; ksp,
redox_titration, vinegar, carbonate_curve, precipitate, conductivity, demo 6.1x to 7.7x; combustion, antacid,
standardise, yield, magnesium_oxide, hardness 8.2x to 9.6x. Most of what is left is too many steps (the guide's least,
1/240 s, held by a solid that grows or goes through a refilled solute, a crucible's or a lamp's hidden heat, an ion at a
titration's end point), not their cost: the guide's limits, for the user.

**The record** (2026-12-03, after the slope start and main merged: 69 experiments, **22 under 10x**, the machine shared
with main's sanitizer run): `build/pace_survey5.json`, recorded as `data/pace.json` by `tools/check_pace.py --record`.
Its floors: each experiment's guided steps (all its samples', and the most in one) no more than a tenth over, its worst
sample's CPU no less than half the record's (or of 27.8); a ctest `pace_<id>` each (ammine's the longest, 7 minutes).

## Found

- **The demo's guided steps grew 3.5 times since Stage 117** (187,576 against 53,538): 140,000 of them in its boiling
  down held to 1/240 s by Stage 125's rule (a rated reaction that asked more than twice what it took shortens the step
  by took/asked), where the anhydrous salt's crystallisation asked from a solution that held none of a reactant and
  took nothing: took/asked is 0, so the guide went to its least, at every step, though no shorter step gives it
  anything. The rule now holds only where the reaction took something (its growth from a solute the equilibria
  refill, Stage 125's case, as before): 20,893 steps, 0.664 resolutions.
- **A small cell's hidden heat**: the hidden-heat limit, 0.03 K (or a share of what drives the heat), held cells that
  hold almost nothing (a syringe's air at 0.08 J/K, a crucible's last film) to 1/240 s, where a misjudged few
  millijoules reach nothing else. The limit is now also what 0.1 J makes of the cell's temperature
  (`GUIDE_HIDDEN_JOULES`; a cell under 3.3 J/K only): at 0.1 J every converge case as before but hydrogen_volume
  (0.338, within a resolution); 1 J and 5 J gained little more (the siphon 24.5x, 26.8x, 28.6x).
- **A closure that closes at no span length, under a long guided step** (found by the 0.1 J floor, which changed a
  thermometer's run: `thermometer_lab.2` took 112 s, 1.4 before): one step of 3.15 s, at 438 s, missed at every span
  and was halved, as Stage 116 halves a long step, to 1/480 s everywhere: 2,047 halvings, 2,048 misses, 128 s for the
  step (Stage 102's Open, a closure that stalls, is likely the same). Now a step takes no more than 32 halvings (a rescue
  where one part of a span is hard halves as finely as before), and a step whose closure missed has the guide take the
  next an eighth as long: that step 1.4 s, the test 2.2 s; the sessions unchanged. Test: `thermometer lab: stood in
  cold water and then in hot, its closure takes a few dozen halvings ... (Stage 132)` (32 in all; 2,047 in one step
  before).
- **The conductivity titration's line through the readings past its end point** began at 1.3 times the end point:
  with the burette filled by hand a little higher (the pour drawn by the step it is made at), the run's end at 22 mL
  left no reading past it. From 1.15 times (where the readings already rise as a line): crossing at 11.70 mL, the truth
  11.81.
- **`chem_tool converge`'s lengths**: "1/120" was read as 1 s (atof); fractions are now read.
- **The syringes case at 2.05 resolutions** (Stage 117: 0.04), before this stage's changes: Open.

- **A save made after a vessel is stood in a full bath, before the next step, did not load** ("a rigid cell's solids and
  liquids do not fit in it": the survey's dumas, its flask in its bath, the tutorial's clock held after the stand). The
  stand shrinks the bath's room by what the flask displaces (1157 to 776 mL for 801 mL of water); the next step's
  overflow spills the excess into the tray. The running lab holds that state between the command and the step; the
  load refused it (D2: a save loads and goes on exactly). Now a saved world's build (`World::Builder::set_saved`, the
  save's loader alone) accepts an open rigid cell over-full where the world has somewhere to spill (a sealed or frozen
  one is refused as before): its next step spills exactly as the original's. A new bench still holds what fits. Test: `bath: a brim-full beaker saved the moment a tube is stood in it ... (Stage 132)`.

- **Copper hydroxide and its ammine traded with ammonia's protonation for two hundred rounds** (ammine, its salt
  crystallising from ethanol; 805,630 rounds of the fast equilibria in its first nine steps): the joint solve leaves
  out a reaction that is the others' combination (copper hydroxide dissolving as its ammine: its precipitation reversed
  and the ammines' formations); free copper ion was a trace, so those others left the system as well, and nothing in it
  held the solid. Each round the solid's own reach moved it and the joint moved ammonia's protonation back, a tenth
  closer each round. Now a reaction left out as a combination is taken back once one of the reactions it was a
  combination of leaves (203,766 rounds).
- **And a reaction taken for a combination that was not one** (found by the first: alum, acid on hot aluminate, P1 after
  1,024 rounds): what counted as no pivot was measured against the whole system's largest slope. A trace's slope is
  its amount's inverse, 1e12 times a plentiful species', so a row of plentiful species stood under a millionth of a
  millionth of it: aluminium hydroxide's three reactions were left out in turn, the last (aluminate's protonation) no
  combination of what was left, nothing held the solid, and bisulfate traded with it round after round. Now which
  reaction is a combination is told on the slopes scaled by their diagonal (each entry then at most 1 in size), the
  solve itself as before (where both tests agree, the same to the bit; the sessions unchanged). Measured against its
  own row alone, the test missed true combinations once a large row had been subtracted from a small one (copper's
  complexes: neutralisation 25,809 J/mol from its balance).
- **Ammine's "about 20 mL poured" asked for 20.4 mL or more**: its beaker held 40.93 mL with 19.95 g of water, and its
  check was the beaker's water under 10 g; a hand's pour misses by up to a tenth, drawn by the step it is made at, and
  the steps before it changed (the joint solve above): 19.63 mL poured, 10.38 g left. Stage 138 on main had made it
  under 12 g meanwhile (taken at the merge); this stage had 11.5 g
  (17.4 mL or more).
- **A ghost's first reach by its last slope** (kept, the user's choice, 2026-12-03: "Allow quanta"): the thermometer
  about 24x alone (16x beside the main's sanitizer run). A tube lying at rest in water then lets a quantum cross at its
  mouths now and then (2e-8 Pa of drive, inside the closure's tolerance of about seven quanta's volume): `capillary: a
  tube of air lying under water` counts the crossings under the tolerance's volume apart (0 before; 4 of them now,
  2.2e-13 kg in all, held under a millionth of the tube's water) and holds the rest to 6 as before (5).
- **Main's verification after the first land** (`lab_tests.experiments.135`, copper_cycle followed free, waited at
  37.44 mL of 40): the acid's check read the beaker's volume, which its boiling to black moves with the guide's steps.
  Fixed the same way here and in Stage 144 (by chem-game-v2-8d: the bottle poured from); Stage 144's landed first and
  is taken at the merge.

## Open

- **Landed in two parts** (the user, 2026-12-02: "Approved, land and proceed to the next costly steps optimization"):
  the survey, the guide's two changes and the closure's budget first (0.137.2, "part 1"); the costly steps and the
  pace floors second ("part 2": `tools/lint_changelog.py` takes a stage's parts, each named).
- **What is left under 10x is the redesign's** (the user, 2026-12-02 and 2026-12-03, `docs/roadmap/REDESIGN.md`): too
  many steps, not their cost. Titration end points (the guide watching components, T-CORE-4); the refilled solute's
  group, ammine's wash, alum, copper_cycle, precipitate, quota (rated kinetics with the equilibria inside the step,
  T-CORE-7; one equilibrium solve a cell, T-CORE-5/6); the crucible's, the lamp's, the bell jar's and the condenser's
  hidden heat (heat sources and heat in enthalpy form, T-CORE-3/9). Each is measured on this stage's table, and held by
  its floors.
- **Where the fast equilibria's code is not of one mind** (two molalities; the joint solve at a temperature where the
  settling holds an energy; the range's liquid unweighted): `docs/TDD_152_EQUILIBRIUM.md` §1.9, the redesign's.
- **The syringes converge case at 2.05 resolutions** (Stage 117: 0.04), from before this stage.
