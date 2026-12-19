# TDD 576: the slowest experiments at 100x; a hidden heat foretold by its rate, a vapour held at its saturation over the step: built, measured, dropped

Stage 576 (GAME_SPEC §3, §5, §6; R-CORE-1, the user's 100x). Claimed for the bell jar's pace at 100x; on main
466ede7da it was the seventh slowest, and the stage went to the slowest, ammine.

**Outcome.** Two rules were built and measured against short steps over every experiment; neither was a clean gain
(§3, §4). The user dropped the code (2026-12-19). The game is as it was: what lands is this document. The code as last
measured: commits dbeccecd3 (the sink), aa4a32577 (the held vapour), da6911af7 (the held vapour alone).

| Phase | What | Status |
|---|---|---|
| 576.1 | Where the slowest experiments' time goes at 100x (§1, §2) | Done |
| 576.2 | Rule 1: a hidden heat no conducted heat fed, foretold by its rate as a sink in the heat solve (§3) | Built, dropped |
| 576.3 | Rule 2: a vapour over its own liquid held at its saturation over the step in the gas exchange (§4) | Built, dropped |
| 576.4 | Every experiment against its record and against short steps (`tools/converge_survey.py`), each rule | Done |
| 576.5 | The code dropped, the findings landed | The user's choice (2026-12-19) |

## 1. The slowest at 100x

`data/pace.json` on main 466ede7da, the worst sample's lab seconds a CPU second at 100x: ammine 12.2, alum 16.6,
copper_cycle 20.9, activity_series 22.2, torricelli 32.6, molar_volume 34.1, bell_jar 35.8.

**bell_jar** (sampled on Stage 571's tree). 62 % of its CPU is `Simulation::project` on its jar's air, a sealed cell: its
reactions one at a time to their last quantum (`reach`), each probe solving the sealed space's temperature and pressure
again. Counted over a strict run: 26,511 settlings that went into the rounds, 63,628 rounds, 215,910 probes, 62,325 of
them moved. Five equilibria take them all:

| Equilibrium | Probes | Moved |
|---|---|---|
| water_vaporization | 47,436 | 22,016 |
| neutralisation | 46,683 | 2,975 |
| carbon_dioxide_dissolution | 43,585 | 20,353 |
| carbonic_acid_dissociation | 41,628 | 16,980 |
| bicarbonate_deprotonation | 36,566 | 1 |

The water evaporates, and the carbon dioxide's two equilibria take a few quanta after it, round after round. What a
probe works out of the cell alone (its volume of mixing, `volumes_of`) is the same for every reaction at one version
of the cell: a memo of it would be digest for digest, some 5 % of bell_jar's CPU. Not built.

**ammine** is held by its steps, not by their cost: at the 100x cap a step costs some 16 ms of CPU and most of the run
takes the cap's 6 steps in a sample's 10 s (over 300 lab s a CPU s). Three windows do not:

| Window | Steps in 10 s | What holds them |
|---|---|---|
| steps 5 and 6 (water, deep blue) | 332 | the beaker's copper oxide nucleating from the base: its nucleation rate grows some 18 % a second, and a rate's driver may change by `GUIDE_RATE`, 2 %, a step (the nuclei's term of the rate check, Stage 175) |
| step 22 (dry on the suction) | 384 | the crucible's hidden heat: the wash's acetone evaporating into the air the pump draws through, 6 W from 5.2 J/K, 1.2 K a second, against `GUIDE_HIDDEN_KELVIN`'s 0.03 K: steps of 25 ms |
| steps 20 and 21 (the acetone wash) | 202 | the crucible's dissolved ammonia |

**alum**'s worst is its step 18 (until it has run through): the filtrate flask's potassium alum crystallizing, 335 of its
steps.

## 2. The drying cake

A test bench (filter crucible, 2 g of alum's crystals wet with 1.5 g of acetone, on a suction flask; 30 s at the 100x
cap) cools from 20 C to 4.2 C. On main its guided steps end 0.52 K warmer than short steps (the guide's limits a tenth,
no step over 1/120 s), 0.0097 g of acetone short of their drying, in 1,058 steps. The gap grows steadily from the
first seconds, and closes as the longest step does (no step over 50 ms: 0.11 K). Its cause: a long step's drawn air
takes at most what the crucible's gas held as the step began (the exchange's relaxation, `1 - e^(-rate h / n)`), though
the cell's settling holds that gas at the acetone's saturation all through the step. **Open**: main's drying on a
suction is 0.5 K warm after 30 s at long steps.

## 3. Rule 1: the hidden heat foretold by its rate

Stage 178 foretells a cell's hidden heat as a share of the heat conducted into it. Where none fed it (the crucible's
conducted heat ran out while it evaporated) nothing was foretold. The rule: the heat its equilibria took in the last
step, over the last step's seconds, taken by the heat solve over the step as a source of the other sign (Stage 483's),
and the guide counting only what the step took past it.

- ammine's step 22: 384 steps to 239; its worst sample at 100x 16.9 to 19.5 (now its step 5).
- The cake: 972 steps against main's 1,058, the same 0.5 K from short steps.
- Every experiment against its record (Linux): 54 the same, 39 within their resolution, 9 beyond.
- Against short steps (`converge_survey.py --scales 1`, the worst reading beyond the short steps' own spread, in
  resolutions, and the steps):

| Experiment | Main | Rule 1 (with rule 2) |
|---|---|---|
| gravimetric | 1.66, 5,256 steps | 0.94, 3,744 |
| separating_funnel | 3.71, 2,599 | 2.45, 2,551 |
| vinegar | 0.84, 482 | 4.33, 410 |
| dumas | 1.91, 2,486 | 2.39, 1,954 |
| titration | 1.56, 320 | 1.81, 268 |

vinegar's 4.33 is rule 1's alone (its flask's water after the end point, 40.529 g against 40.486 at short steps; 0.85
with rule 2 alone): a rate foretold from the last step misjudges a heat that changes from step to step.

## 4. Rule 2: the vapour held at its saturation over the step

In the gas exchange, an end that holds the vapour's own liquid in its cell is held at its fraction over the step: what
crosses is the relaxation of the other end's alone (the rate over the step where that is the room's), and where it is
more than the end's gas holds, the liquid evaporates first, as its evaporation's transform.

- The cake: 0.053 K and 0.0017 g from short steps after 30 s (main 0.52 K, 0.0097 g).
- Every experiment against its record: 31 the same, 68 within their resolution, 3 beyond: alum's ice bath by 445
  resolutions (4.45 g more ice at its drying), ammine's by 29.6, freezing_point by 1.13.
- Against short steps: gravimetric 1.66 to 1.44, the rest within a few hundredths of main, but **quota 1.03 to 7.61**:
  at its step 12 the filter funnel's hot liquor keeps 0.193 g of water at long steps against 0.269 g at short ones. The
  liquor drains through the paper within the step, and the rule holds its vapour at saturation as if it stood there
  all of it; at short steps it drains away before it evaporates. alum took 5,368 steps against 5,037.

Held right, the rule would need what leaves a cell's liquid by other ways within the step.

## 5. What is left

- ammine's limit is its step 5's nucleation rule (§1): a nucleation rate growing smoothly by a fixed share of itself
  each second is integrated by the trapezoid to second order, and 2 % a step is far inside what that needs.
- alum's is its filtrate's crystallizing (§1).
- bell_jar's probes (§1): digest for digest, some 5 %.
- Main's drying on a suction, 0.5 K warm after 30 s at long steps (§2).
