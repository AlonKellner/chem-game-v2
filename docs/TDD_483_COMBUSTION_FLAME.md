# TDD 483: combustion's pace, the spirit lamp's flame

GAME_SPEC §5 (the heat solve: "A rated reaction's heat over the step"), §13 (a spirit burner: what its fuel passes
through), §3 (the guide); R-CORE-1 (pace). After Stage 479, the slowest experiment by its steps: combustion, 27,789
steps at 100x, every sample of its burning 2,400 steps of 1/240 s (the guide's least).

## 1. What held the flame

`CHEM_GUIDE_TRACE=1 chem_tool pace combustion -v`: from "Light it" to "Cap it", every step held by the lamp's own
cell (cell 2, the flame's zone) by its hidden heat (note −2), its share 1.27 to 1.29 at 1/240 s throughout.

The zone holds 0.028 J/K at 1,316 K. `ethanol_combustion`, rated, puts 0.344 J into it a step of 1/240 s (83 W); the
heat solve conducts 0.293 J out. The hidden heat's limit is its largest floor, a hundredth of the difference that
drives its heat (954 K: 9.5 K): 0.344 / 0.028 = 12.3 K against 9.5 K, 1.29. The burning's heat grows with the step,
and so does the share: no step the lab allows met it.

`data/converge/combustion.json` (new): the lamp under the flask of water, lit, read at 30, 90 and 210 s.

| Run | Steps | Against 1/240 s (resolutions) |
|---|---|---|
| 1/120 s | 25,200 | 0.182 |
| 1/60 s | 12,600 | 0.533 |
| 1/30 s | 6,300 | 1.36 |
| guided | 50,397 | (at 1/240 s throughout) |

## 2. What was tried first

- **Stage 471's bound on the hidden note** (noted only where it would be met at the least): the steps barely fell
  (49,297), and the flask's water read 2.81 resolutions off. With the note off, the zone's temperature (note −1) and
  the wick's top's held instead: every step the guide grew kicked them by ten to twenty times their limit, which
  decayed over some eight steps, and the guide grew again. The zone, relaxing over some 90 steps and kicked every
  eight, stood 30 K cooler than at any fixed step, and gave the flask less.

## 3. The causes: two splits of the step

A probe of the zone and the wick's top every step (taken out):

| Fixed step | Zone (K) | Wick's top (K) |
|---|---|---|
| 1/240 s | 1,324.7 (1,320.1 without §4.1) | 738.8 |
| 1/120 s | (1,312.5) | |
| 1/60 s | 1,319.3 (1,297.6) | 593.5 |
| 1/30 s | (1,269.5) | |

- **The burning's heat all at once.** `react()` runs before the heat solve: the step's combustion lifts the zone by
  83·h / 0.028 K (12 K at 1/240 s, 50 K at 1/60 s), and the heat solve, exact over the step (`phi`, `psi`), conducts
  from that lifted start as if the heat had been there from its first instant. The zone stood 7.6 K cooler as the
  step began for each 1/240 s of its length.
- **The wick's fuel all at once.** The wick's top holds almost no liquid (two quanta): it is a pocket of vapour. Its
  step's fuel arrives by the drain after the heat solve, and the settling boils it at once, its latent heat taken
  from the vapour there: a longer step drops a bigger cold plug in. Its temperature is the step's own (739 K at
  1/240 s, 594 K at 1/60 s), and what it holds as a step ends is the fuel passing through.

## 4. The rules

### 4.1 A rated reaction's heat over the step, in a passing cell (§5)

The heat a passing cell's (§4.2) rated reactions released in the step (their extents, from `react()`, times their enthalpies at
the cell's temperature) is released over the step, as their extents are integrated over it: the heat solve starts the
cell at its temperature without that heat (`ts`) and takes the heat as a constant source in its flow (`f0 += Q / h`).
The links' heat is from `ts`; each node's change by its links alone has the source taken out (`ended −= Q / C`), so
the balance along the network's tree (Stage 116) and the bound (Stage 100) read what the links carried; the bound's
extremes take both temperatures; the extrapolation's entropy check leaves the source's own entropy out. In networks
the direct solve takes (up to 64 nodes; a larger one, edge by edge, keeps the heat at the start). Not a cell at a
phase change (its hidden heat foretold, Stage 178): the solve's capacity C / (1 − share) already takes what its
reactions take of the step's heat.

With it, at fixed steps: 1/120 s 0.105, 1/60 s 0.302, 1/30 s 0.785 resolutions (from 0.182, 0.533, 1.36).

### 4.3 Why a passing cell's alone

The source was first taken in every cell, and the guide's hidden note counted it foretold:

- **The note**: in freezing_point's ice bath, the heat conducted in and the melting's heat (rated, endothermic) cancel
  in `taken + sourced`, so the note fell: the bath's converge case (`data/converge/freezing_point.json`) took 886
  steps and read 3.15 resolutions off its 1/120 s run (main: 1,537 steps, 1.35). The note is as it was.
- **Every cell**: with the note as it was, six golden records moved past their resolution (the runners' strict
  runs): alum 1.21, copper_cycle 16.5, freezing_ideal 1.02, freezing_point 541, magnesium_oxide 14.8, separate
  9.55. None came nearer its converged run (`LAB_GUIDE_SCALE=0.1`, the guide's limits a tenth):

| Experiment | Main's record off the converged run | Every cell's source off it |
|---|---|---|
| copper_cycle | 38.6 | 40.1 |
| separate | 4.21 | 5.34 |
| freezing_ideal | 0.619 | 1.44 |
| magnesium_oxide | 10.8 | 8.69 |

  freezing_point's 541 is its tube's last ice: step 14 waits on 9.9 g of it, step 13 on the solution's first crystal,
  a nucleation steep in its supercooling, so a small change in the step's path takes the tube past it frozen whole. A
  probe of its two tubes in the salted bath, guided, read 4.78 resolutions off 1/120 s on main and 4.79 with the source.

A cell the guide measures holds its step to what its reactions change of it (the rated driver's rule, the hidden heat),
so their heat a step is small and the step's start is close enough; the flame's zone is passing, its step held by
nothing of it, and its burning's heat a step large. In a passing cell alone, every one of those six is digest for
digest as it was, and combustion reads as with the source everywhere (12,655 steps, 0.299 resolutions).

### 4.2 What a spirit burner's fuel passes through (§13)

The zone and the wick's top are `passing` cells (Stage 174's "the air between"): what they hold as a step ends is
the flow of the steps, a state of the step's length, and the guide does not measure them. What they heat (the flask,
its floor) and what they burn (the guide reads every other cell) it does. A lit lamp's step is held to 1/60 s at most
as before (`hand_longest`).

Guided, with both: 12,656 steps (from 50,397), 0.343 resolutions against 1/240 s (0.299 before §4.4).

### 4.4 The plume's air calibrated again

`plume_mol_s` (`data/flame.json`) is calibrated: what holds the burner's zone alone, radiating nothing, at ethanol's
adiabatic flame temperature, 2196 K (Stage 124). It had been set with the burning's heat all at the step's start, so
it made up for that split: with §4.1 the zone stood at 2222.3 K (`lab_tests.spirit.2` failed on the train; the
commit gate had left it to main's verification). Set again, 0.000898 → 0.000918 mol/s: 2196.09 K.

## 5. Tests

- `test_converge.cpp`: "the spirit lamp under a flask … at steps of 1/30 s as at 1/240 s" (Stage 483): 0.785
  resolutions (1.36 without §4.1).
- `test_converge.cpp`: "the spirit lamp in guided steps reads as at 1/240 s in a third of the steps" (Stage 483):
  12,655 steps of 50,400, 0.299 resolutions.
- `chem_tool converge`, every case guided against 1/120 s, and the goldens: §6.

## 6. Records

Every golden record's strict run on the runners (`make remote CMD='... verify {item} --modes strict --check
bench/verify' ITEMS=@experiments`): 76 the same, digest for digest; two moved, every reading within its resolution,
and are made again (CLAUDE.md, step 4):

| Experiment | Readings moved | The most moved |
|---|---|---|
| combustion | 85 | 0.771 of its resolution (the report's true mass of ethanol burned; 0.156 before §4.4) |
| combustion_ideal | 48 | 0.0668 of its resolution (0.0238 before §4.4) |

(both against main's records, the plume's air calibrated again)

The sessions (`make sessions`): the same. Shares: no record moved past them. Times (`data/times.json`, `make
times-record`): combustion's screen 112.2 → 99.7 s (4 → 3 minutes), combustion_ideal's 36.7 → 33.0 s.

### Pace (`data/pace.json`, `chem_tool pace combustion`, the slower of two)

| Cap | Steps | Most a sample | Worst (lab s / CPU s) |
|---|---|---|---|
| 10x | 27,994 → 7,843 | 2,400 → 656 | 23.5 → 58.9 |
| 100x | 27,789 → 7,438 | 2,400 → 656 | 24.6 → 68.4 |

(6,836 at 100x before §4.4: the flame, 26 K cooler, takes a twentieth sample to warm the flask.)

## 7. Open

- The wick's fuel is still dropped in a step at a time (§3): its top's temperature is the step's. Folding the feed and
  its boiling into the heat solve (the fuel a source of cold and of latent heat over the step) would make it its own;
  the flask reads within 0.3 resolutions at 1/60 s without it.
- The Bunsen that burns its gas (T-BURN-3) will have a zone of its own: the same two rules apply to it (§4.1 is the
  kernel's; §4.2 a line where its cells are made).

## Phases

| Phase | What | State |
|---|---|---|
| P1 | The flame traced: the hidden note at 1.29 at the least; the converge case | done |
| P2 | Stage 471's bound tried: a relaxation oscillation, 2.81 resolutions off | done (rejected) |
| P3 | The user's choices: an implicit flame, then a lit flame's step held | done (2026-12-14) |
| P4 | The burning's heat over the step (§4.1); the zone and wick passing (§4.2) | done |
| P4b | The source in every cell moved six goldens past their resolution, no nearer converged: a passing cell's alone (§4.3) | done |
| P5 | Tests; converge; the goldens | done |
| P6 | Records: combustion's and combustion_ideal's (within), times, pace | done |
| P7 | The user's look and sign-off | waiting |
