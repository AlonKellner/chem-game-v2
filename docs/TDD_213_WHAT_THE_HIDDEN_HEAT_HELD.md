# TDD 213: What the hidden heat held (Stage 213)

GAME_SPEC §7 (A cell's reactions together), §6 (The turning's energy), §3 (The step's length). The redesign's
T-CORE-3 and T-CORE-9 (`docs/roadmap/REDESIGN.md`), a second part after Stage 178; R-CORE-1. **Two behaviour
changes**:
- a cell's rated reactions take their rates from the cell as the step began, not one after another;
- a stirrer stirs a step by its dissipation's mean over the step, not by its end's.

Every guide limit is as it was.

## 1. Why, and what the stage found instead

The user chose (2026-12-05) "phase changes first": Stage 178's Open item, that **a rated phase change is not
foretold** to the heat solve (an ice bath, a crucible's drying, a condenser), as the step's lever. The guide's
`hidden` limit holds such a cell's step short. The reasoning was that, once its heat is foretold, the limit can
loosen and long steps read as short ones.

The evidence did not bear this out:

- **The split survey** (8 experiments, each limit loosened alone at the 100x cap, Linux run 14997c0f3)
  - freezing_point, heating_curve, gravimetric, demo, copper_cycle, alum, magnesium_oxide and dumas are held by
    `hidden`, the heat a step's processes took unforetold. None is held by `pinned`, the foretold share's bound.
    `pinned` is named so in the guide's trace from this stage on: species note −3.
- **Every rated reaction's heat foretold** at the share its balance would take as the step ends (a probe,
  `CHEM_FORETELL_RATED`, run 91eba9e70): no reading moved anywhere. alum alone took fewer steps, 10410 to 10156.
- **Loosening `hidden` tenfold** still read the baths 2 to 6 resolutions off. The error was not in the heat
  solve.

What the limit was in fact guarding were two first-order splittings. Each was found by following one cell's budget
by process and edge at long and short steps (`CHEM_DEBUG_CELL`):

1. **The stirrer's step-end dissipation.** The swirl spins up as `dE/dt = P − E/τ` (τ 1.5 s). `set_stirring` gave
   the world the swirl's value at the step's end for the whole step. A stirred cup's ice (a sphere's heat by the
   dissipation to a quarter power, Stage 71) melted a quarter faster over a first long step. heating_curve's cup at
   h10 read 1.75 resolutions off, and 0.09 with the mean. freezing_point's stirred step at h10 went from 3.35 to
   2.03, which is what scale 1 reads.
2. **A cell's rated reactions one after another** (Lie splitting). `react()` ran them in turn, each reading the
   cell as the last left it. Salt on an ice bath: the salt dissolves first; the melting then reads a brine a whole
   step saltier and leads short steps by half a step's dissolving. The error is in proportion to the step:
   freezing_point step 2 at h10 read 5.90 resolutions off, h10 with half the share 3.28, a quarter 1.58.
   - Foretelling all rated heat changed nothing (5.89).
   - `p0` (nothing foretold) changed nothing.
   - `r0` (no rate measured) was worse (7.95).
   - With each rate read from the cell as the step began: 0.16 (h10), 0.02 (scale 1). Short steps carried the
     bias too: their bath's water moved 20.9897 g to 20.9881 g.

## 2. What changed

- **A cell's rated reactions go together** (`Simulation::react`, `rate_driver`). Once a reaction of a cell transforms
  it, the cell as the step began is kept: its state, its `Thermal` and its mixtures. The later reactions' rates are
  read from that kept cell:
  - their drivers;
  - their nuclei;
  - the driver Stage 175's trapezoid reads the step's end against.

  What each may take is read from the cell as it now stands: its reactants, its affinity's end, the activity
  model's range. A reaction whose affinity as the step began had the other sign (the cell has crossed its balance
  since) reads the cell as it stands, as before. The second pass after the heat (Stage 178) reads the cell as it
  stands, as it did.
- **A step's stirring is its mean** (`lab_pouring.cpp`'s `set_stirring`). The swirl goes exponentially toward what
  the turning holds it at, `toward = P·τ`, and the world is given its mean over the step:
  `toward + (E₀ − toward)(1 − e^(−Δt/τ))/(Δt/τ)`, divided by τ and capped at `swirl_most`, in place of the end's
  value. A step of 1/60 s moves the number by under half a percent.
- **Tools**:
  - `pace --converge`'s scales multiply in a row (`h10s0.5`, `h10r0`, `h10p0`).
  - `CHEM_PACE_SERIES_ITEM`: the series' reading of one item.
  - `CHEM_DEBUG_CELL`: a cell's heat by process and edge each step, to stderr.

## 3. Tests

- `native/tests/game/test_guided.cpp`, **"a cell's rated reactions go together over a step: salt on an ice bath melts
  it at long steps as at short ones"**:
  - The bench: an ice bath of 110 g in 2000 grains with 15 g of water, 40 g of salt tipped in. After 10 s at the
    lab's own steps, at three times the limits, and at short steps (0.1, capped at 0.5 s), the bath's water agrees.
  - Built: within 0.00016 g and 0.0007 g. One after another: 0.0095 g and 0.031 g, past the test's 0.002 and
    0.005.
- **"a stirrer spinning up stirs a step by its mean over the step: ice melting in a stirred cup reads at long steps as
  at short ones"**:
  - The bench: a foam cup of 100 g of water at 40 C, 20 g of ice in two cubes tipped in and stirred. Its water after
    10 s agrees within 0.00013 g and 0.0002 g. With the step's end: 0.0023 g and 0.0069 g.

## 4. What moved

### Every experiment (`tools/converge_survey.py`, all 72, at the 100x cap: the limits as built, and three times)

Main 11726477 against the stage, Linux (runs 7c1977945 and 5e24fce95). Ten seconds from each point, against short
steps and their spread:

| | main | Stage 213 |
|---|---|---|
| Steps over all points, limits as built | 115,282 | 114,682 |
| Points beyond a resolution | 191 | 176 |
| Experiments with a point beyond | 26 | 25 |
| Steps, limits three times | 105,455 | 105,664 |
| Points beyond, limits three times | 207 | 195 |

| Experiment | Steps (×1) | Worst (resolutions, ×1) | Points beyond (×1) | Worst (×3) |
|---|---|---|---|---|
| freezing_point | 2826 → 2290 | 2.28 → 0.91 | 14 → 0 | 3.01 → 1.40 |
| hydrate | 3379 → 2995 | 0.17 → 0.18 | 0 → 0 | 0.17 → 0.18 |
| separate | 669 → 598 | 28.54 → 26.23 | 3 → 3 | 28.54 → 26.23 |
| alum | 10410 → 10329 | 2.41 → 2.41 | 93 → 93 | 3.73 → 3.73 |
| ammine | 4494 → 4866 | 28.57 → 37.16 | 17 → 16 | 28.97 → 37.16 |
| copper_cycle | 3751 → 3855 | 1.26 → 12.34 | 3 → 3 | 9.22 → 132.66 |
| solution_heat | 1415 → 1416 | 0.09 → 0.09 | 0 → 0 | 0.10 → 0.18 |
| magnesium_oxide | 12983 → 12983 | 2.72 → 2.74 | 2 → 2 | 4.84 → 4.87 |

Every other experiment is as it was. ammine and copper_cycle are discussed in §4.2: a hand's pour and a funnel's
drain are timed by the step count, not by the clock.

### 4.2 The golden records

macOS's full check (run 5e7b81d5d) moved eight experiments' records beyond a resolution, the demo's digests, and
pace_ammine's floor (most steps 516 against 403 + 10 %, its hand's pour). The sessions are as they were. Every other
record moved within its resolution.

Each of the eight was played on Linux four ways, whole readings recorded:
- main and the stage;
- each as built and at a tenth of every limit (`LAB_GUIDE_SCALE=0.1`).

Three of them were played again at 0.01 and 0.001 as well (runs ceb443633, 9571bf786, 7ae73d3e6, 27674b6f0;
`judge.py` in the stage's wip). The columns are worst reading / readings beyond one resolution:

| Experiment | Main as built vs short steps | Stage as built vs short | The record's worst move | Judged |
|---|---|---|---|---|
| separate | 474 / 50 | 482 / 66 | the mix's pH at step 6: 4.82 to none | **Better**: at 0.01 and 0.001 the mix is poured out (no pH) and the funnel holds 37.7504 g; the stage as built reads both exactly, main 4.82 and 37.55 g |
| copper_cycle | 200 / 197 | 198 / 176 | the funnel's uS/cm at step 14: none to 118,429 | **Better**: short steps read 115,500 to 115,900; main as built read none |
| freezing_point | 33.2 / 61 | 32.5 / 56 | the bath's water at step 10: 31.26 to 31.23 g | Slightly better (short: 31.13 g) |
| magnesium_oxide | 1959 / 24 | 1961 / 24 | the crucible at step 11: 2913 to 2912 C | As it was |
| alum | 3032 / 435 | 3644 / 448 | the dish at step 27: 515.7 to 502.3 C | Timing: short steps moved too (499 to 532 C); as far from them as before |
| ammine | 443 / 283 | 752 / 308 | the flask's ethanol at step 18: 21.29 to 23.76 g | Timing: a hand's pour seeded by the step count (short: 22.70, 21.52 g); worse by count |
| hydrate | 55 / 2 | 86 / 2 | the dish at "until it is white": 488.8 to 511.8 C | **Worse**: both converge to 491.8 C at 0.01 and 0.001; main as built is 3 K short of it, the stage 20 K over. Its dehydration is a chain of rated reactions in one cell (pentahydrate, trihydrate, monohydrate, anhydrous); read from the start, each link waits a step for the last, and the until ends later |
| solution_heat | 8.4 / 4 | 6.2 / 4 | the stirred beaker's uS/cm at step 8: 4041 to 3810 | **A model change** (below) |

**What moves at every step length.** Two readings move the same at every scale down to 0.001. Lowering the lab's
least step (1/240 s) to 1/3840 s does not move them either. Each is a beaker a moment after its stirrer starts,
with the salt just begun to dissolve:

- **solution_heat's warm beaker**, 4041 to 3810 uS/cm (6 %, 11 resolutions): the stirring's mean.
  - The stirrer spins up over its first steps. The step's end gave twice the mean dissipation on the first step,
    and the anhydrous salt's first dissolving read it.
  - The mean is the exact integral of the swirl's law over the step, so the stage is the right one by construction.
- **separate's stirred mix at step 2**, 203.6 to 165.5 uS/cm (19 %, 37 resolutions): reading rates from the step's
  start.
  - The pentahydrate's dissolving and the cell's other rated reactions run in one cell.
  - One after another, the later ones read ions the first had already made in that step.

These moves do not shrink with the step down to the lab's floor, so short steps cannot judge them. They are where
the two schemes differ by design.

**In all**, over the eight experiments' readings beyond a resolution of their short steps: main 1,056, the stage
1,084. separate's and copper_cycle's large misses are mended, hydrate's until is worse, and the rest is timing.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 213.1 | The split survey: which limit holds which cell; every rated heat foretold (a probe): nothing moved | Done |
| 213.2 | The stirred cup: a step's stirring its mean | Done |
| 213.3 | The salted bath: a cell's reactions together; their two tests | Done |
| 213.4 | Every experiment surveyed, main against the stage; the golden records against short steps | Done |
| 213.5 | The sanitizer build (the kernel's 541 entries, run 6bf324122); the gate (all but the demo's record, and main's own `author.7`) | Done |
| 213.6 | The user's approval (2026-12-05); the golden records made again on macOS (run 80dbab256: the eight above beyond a resolution, the rest within), the sessions (run dc49add24), the pace floors (the slowest of three local surveys); main merged (Stages 224, 227, 229: every time in `data/times.json` as it was); the gate | Done |

## Open

- **A rated phase change foretold** is still not done. It moved nothing (§1), so the `hidden` limit was left as
  it was. Loosening it is the next measure, now that the two splittings that read as hidden heat are gone.
- **A chain of rated reactions in one cell** (hydrate's dehydration, pentahydrate to anhydrous by three links) read
  from the step's start: each link waits a step for what the last made. hydrate's "until it is white" ends 20 K
  hotter than short steps at the lab's own steps (§4.2). One after another, the chain went through in a step and
  ended 3 K early. Rates for a chain want an implicit step over the cell's rated reactions together (T-CORE-7).
- **gravimetric's crucible at three times the limits** (3.27 resolutions) takes about 5 % less heat at long steps:
  a small cell against a strong link to the bench below it. This is Stage 178's Open item on the solve's bound at
  the step's end.
- **A dry vessel's buoyant exchange** (`lab_vessels.cpp`, ~786) runs while any quantum of liquid is in it (`wet`).
  copper_cycle's funnel at long steps crosses that threshold a step earlier or later, and the readings of what it
  holds swing. This needs a graded share, not a switch.
- **A hand's pour and a drain are timed by the step count**: a pour's miss is seeded by the step's index, so a
  stage that changes the number of steps moves a pour (ammine, copper_cycle). This is timing, not accuracy, but
  the survey reads it as distance.
- **The spirit lamp's wick and zone** read about 0.65 % of the flask's warming apart at 1/60 s (the hand's step) from
  1/240 s, 10 % at 0.1 s: the fuel drains into the wick after the step's heat. A later stage.
- magnesium_oxide's crucible, alum's dish, the titrations' end points and quota at three times the limits: as they
  were, beyond a resolution.
