# TDD 342: a gas's trace is held by its cell's gas (Stage 342)

Alum's experiment (`data/experiments.json`, alum) took the most steps of any experiment. Its dish cooled after the
flame at 4 ms steps for minutes of the lab's time.

**Behaviour:** a gas that is a trace of its cell's gas no longer sets the step's length by its own share.

## 1. The cause

- A gas in a cell is guided by its own share a step (Stage 195: 6 %; 2 % for a vapour over its own liquid). Where a
  mouth makes up the gas, the share is of its fraction of the gas (Stage 166).
- The bench's open beaker of ethanol (the spirit burner's fuel) scents the room. As the dish cools, its mouth draws
  the room's air in, and with it two parts per million of ethanol. The same mouth lets a third of that out again each
  step.
- That trace changed by about a third of itself each step, so the guide cut the step until it changed by 6 %. No
  reading resolves it: a gas reading needs milligrams, and the dish's ethanol was nanograms.
- A liquid had the same problem until Stage 256, which measured a liquid's trace by its cell's matter
  (`GUIDE_TRACE`). A gas had no such measure.

## 2. The fix

- `GUIDE_GAS_TRACE` = 1e-4 (`sim.hpp`): a gas under a ten-thousandth of its cell's gas changes by its share of that
  part a step, not of itself (`Simulation::guide_after`, `sim.cpp`). The cell's gas is the more of before and after,
  whatever its mouth.
- Its fraction is held the same way where a mouth makes up the gas.
- The room's carbon dioxide (four hundred parts per million) and what a reaction makes are well above the part, and
  keep their own share.
- GAME_SPEC §3, "The step's length".

## 3. Tests

- `test_guided.cpp`, "guided: a gas's trace is held by its cell's gas: … (Stage 342)":
  - Setup: a dish of 20 g of water at 80 °C cools for 120 s in a room of 10 mol of air, which an open beaker of 16 g
    of ethanol scents.
  - It takes fewer than 120 steps: 78 here, against 185 before this stage and 14400 at short steps.
  - Its temperature is within 0.05 °C of the short steps' run, and its water within 2 mg.

## 4. Convergence: every guide limit at a tenth

The guide's limits are a trade of steps for accuracy. A scratch branch (never landed) ran alum, ammine and quota with
every limit at a tenth and checked them against the records.

- "340" is the record before this stage.
- "342" is this stage's run on the same code.
- "tight" is this stage with every limit at a tenth.

| Experiment | Reading | 340 | 342 | tight |
|---|---|---|---|---|
| alum | the flamed dish, °C (step 26) | 511.8 | 522.6 | 497.5 |
| alum | the ice bath's water, g (step 28) | 451.334 | 451.348 | 453.294 |
| ammine | the ice bath's water, g (step 23) | 138.044 | 138.542 | 138.452 |
| ammine | the ice bath's water, g (step 22) | 120.925 | 121.463 | 121.209 |
| quota | the beaker, °C (step 10) | 37.408 | 37.254 | 37.712 |

- At the default limits, the readings that move most under tighter limits are the ice baths' melt and a dish in the
  flame. That error was there before this stage: 340 is as far from the tight run as 342.
- This stage brings ammine's bath closer to the tight run. Quota's beaker is moved off by 0.15 °C more.
- Alum's flamed dish is moved off by 11 °C more, at about 500 °C. Its reading changes fast in the flame, and when a
  step ends decides it.
- The tight run is not itself shown converged: a run at a hundredth would take past this machine's five minutes for
  alum alone.

## 5. Records

The user approved re-recording them (2026-12-09):

- **Golden records**, `bench/verify/`: alum (and alum's points), ammine, quota. Made last on Stage 340's final records
  (340 merged after Stage 344 landed): those three beyond resolution as before; battery, carbonate_curve,
  crystal_violet, electroplating, iodide_electrolysis and yield moved within it (the most 0.51 of a resolution).
- **Pace**, `data/pace.json`: alum's parts, on 340's points then this stage's: [13994, 4860, 4371, 7624] steps on
  340, [14114, 4140, 4274, 5575] now (28103 against 30849: 9 % fewer).
- **Shares**, `data/shares.json`: ammine's and quota's measured again on the runners (`make shares-record`).
- **Alum's whole run** (`chem_tool pace alum`, on 340 and on this stage, the same main under both): 31195 steps
  before, 28174 now (100x's cap: 19475 → 16529). The guide's most frequent reason at 340, "dish ethanol_vapour"
  (1156 samples' worst step), is gone; the first three now are the flask's alum, the beaker's potassium sulfate and
  the crucible's acid. Its mean lab seconds a CPU second rose from 32.0 to 35.4.
- **Sessions:** unchanged.

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | `GUIDE_GAS_TRACE` in the guide; the test | done |
| 2 | Convergence: every limit at a tenth, on the runners | done |
| 3 | Golden records and alum's parts made again (approved) | done |
| 4 | The user's look | waiting |

## 7. Open

- The ice baths' melt is the readings' largest error under the default limits (2 g in alum's bath, beyond its
  resolution against a tighter run). It predates this stage.
