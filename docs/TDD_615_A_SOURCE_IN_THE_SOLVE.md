# TDD 615: a reaction far from its balance is a source the heat solve sees (Stage 615)

GAME_SPEC §3 (The step's length), §5 (Conduction); R-CORE-1. On Stage 589. The user's choice through the inbox
(question 22, 2026-12-20: "A").

## 1. Why

Stage 589 gave what lies in a vessel its walls' heat. magnesium_oxide's pace rose past its margin: 9196 steps where it
took 6985, its slowest minute 2400 steps where it took 661 (re-recorded with the user's approval, inbox request 9). The
cause is not a cell held at a phase change, as 589 first thought. A probe of the guide in that minute
(`CHEM_GUIDE_TRACE`, and the hidden-heat note's parts) found the crucible held to 1/240 s by its hidden heat from 30 s on:

| t | step | the heat its oxidation gave a step | the drive | what held it |
|---|---|---|---|---|
| 49 s | 0.061 s | 0.080 J | 0.7 K | 0.1 J (`hidden_joules`) |
| 90 s | 0.007 s | 0.080 J | 21 K | 0.1 J |
| 111 s | 1/240 s | 0.34 J | 121 K | 1 % of the drive |

The magnesium's burning (a rated reaction, 602 kJ per mole of oxide) was hidden from the heat solve: react() puts it in the
cell before the heat, and the guide holds a step's hidden heat to what 0.1 J makes of the cell's temperature, or 1 % of
the difference that drives its heat. Since 589 the crucible's contents sit within kelvins of their walls, so neither
allowance is large, and the burning's rate climbs (148 kJ/mol) until the flare.

## 2. What changed

- **A source the solve sees** (`conduct_heat_once`): Stage 483 released a passing cell's (a flame's zone) rated reactions'
  heat over the step as a source in the solve. A cell the guide measures now has the same for its rated reactions far
  from their balance: an affinity past `FAR_FROM_BALANCE` (4.6) RT, where its rate's factor (1 - e^-A/RT) is within a
  hundredth of 1 whatever a step's heat does to it. Their heat is taken from this step's own extents: nothing foretold.
- **The guide counts it as seen** (`guide_after`): the hidden-heat note's heat is the cell's reactions' less what the solve
  took as a source (`sourced_`, the step's own; no state).
- A phase change, a boil, a balance a rated reaction follows is left as it was (its affinity a fraction of RT): its
  extent follows the heat, and what the guide weighs of it is its lag (Stage 178).

## 3. Tried

1. **The floors weighed by what the links carry off within the step** (1 - (1 - e^-x)/x, x = G h / C), for every hidden
   heat: magnesium_oxide 6249 steps, but the ice baths, the boil over a burner and alum's drying read beyond their tests'
   bounds, and the crucible's converge 14 resolutions (base 1.0): the floor guards a phase change's lag (Stage 178 §3.3).
2. **That, for far reactions alone**: the phase changes as before; the crucible still 14 resolutions. At a step of 0.4 s
   its links carry 40 % of the burning's heat within the step (x 0.76): the solve misjudged it.
3. **A floor on the carried share** (0.1, 0.3): 0.3 holds the converge (5 resolutions) at 7565 steps. A fitted number:
   not taken (the inbox, question 22).

## 4. Measured

Every experiment on the runners against the records made on Stage 589's land: 71 to the bit, 30 within their
resolutions, two beyond (demo, magnesium_oxide). The records and sessions made again; the moved readings listed for
the user (`make approvals`, 35 to 37).

| Experiment | Steps | Slowest minute | Steps at 100x |
|---|---|---|---|
| magnesium_oxide | 9196 → 6421 | 2400 → 532 | 6808 → 3922 |
| activity_series | 1521 → 801 | 463 → 141 | 1268 → 482 |
| combustion, copper_cycle, ammine, hydrogen_volume, demo | within 1 % | as they were | within 1 % |
| flames, gravimetric, calorimeter, specific_heat, quota, yield, torricelli | the same | the same | the same |

activity_series's magnesium in acid (the acid cell `a1`, held by its hidden heat for 430 of its slowest minute's steps)
is the same law: magnesium dissolving, far from its balance, its heat a source.

| Reading | Before | Now | Resolutions | Why |
|---|---|---|---|---|
| magnesium_oxide, step 10–11: the crucible at its flare | 1213.77 °C | 1217.23 °C | 34.6 | the burning's heat taken over the step: the flare is reached nearer short steps (the crucible's converge 0.55 resolutions where 1.0) |
| demo, steps 17–29: the flask | 63.87 °C | 63.98 °C | 1.13 | the same, the flask's own reaction's heat |

No experiment's measured quantity moves beyond its resolution: magnesium_oxide's mass gained, the oxide's formula, are
within theirs.

The converge of the crucible (Stage 497's test): heated, 827 guided steps against 19201 at 1/240 s, 0.55 resolutions at
most (2100 steps, 1.0 before); flared, 858 against 192001 at 1/1920 s, 3.4 (3958, 1.8 before; its bound 15).

## 5. Found

- The guide's ice baths, a boil over a burner and alum's drying (Stage 178's and 479's tests) failed in a first run of
  this form: the binary was 3's (a stale `lab_tests`: `make core` does not build it; `make check` does). Built again,
  every converge and guided test passes.
- **T1 and a source** (the sanitizers' sweeps: 13,257 of 16,347 random reacting worlds' traces): conduction left a
  sourced cell past its network's extremes as the heat began, 0.013 K over in one, 5 K under in another (an endothermic
  reaction far from its balance, cooling its cell below its neighbours over the step). The solve's own bound takes each
  cell's temperature with and without its source (Stage 483); T1 took only the first. The step's trace now carries the
  solve's sources (`StepTrace::sourced`), and T1 takes both. Random worlds had no passing cell, so Stage 483's flames never
  met it.
- **M3's order** (`kinetics: halving the step...`): malachite's decomposition, far from its balance, its heat now a source
  over the step: its splitting with the conduction is second order, the error 3.6 and 4.4 times less at half the step
  where it was 2. The test holds it to 4 within 20 %.

## Open

## 6. Phases

| Phase | What | State |
|---|---|---|
| A | The probe, the cause, three forms tried | done |
| B | The source in the solve, the tests | done |
| C | ASan; every experiment on the runners; the pace on the burning ones; records | done |
| D | The inbox's sign-off | done (request 52) |
