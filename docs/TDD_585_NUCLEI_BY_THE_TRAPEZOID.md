# TDD 585: a nucleation rate's nuclei borne by the trapezoid, its step held to what the trapezoid misjudges

Stage 585 (GAME_SPEC §3 "The step's length"; R-CORE-1, the user's 100x). Follows TDD 576 §2: ammine, the slowest
experiment at 100x, is held by three windows of short steps, the first its copper oxide's nucleation rate.

| Phase | What | Status |
|---|---|---|
| 585.1 | How far ammine's step 5 is from short steps at looser rate limits (`chem_tool pace --converge 1,r3,r10`) | Done |
| 585.2 | The nuclei a step bears by the trapezoid (`Simulation::close_rates`), its rate's change held to the trapezoid's error (`guide_after`) | Done |
| 585.3 | The kernel test: copper oxide nucleating from base, at long and short steps (`test_solution.cpp`) | Done |
| 585.4 | Every experiment against its record and against short steps (`tools/converge_survey.py`), main 9616dcbbe and the stage | Done |
| 585.5 | Records: five beyond their resolution, the user's approval | Approved (2026-12-19), re-made |
| 585.6 | The demo's notices: a reaction paying back what a long step took too much is not said to stop (§5) | Done |

## 1. What held ammine's step 5

Ammine's step 5 (water into its copper and ammonia) takes 332 of the guide's steps in a sample of ten lab seconds at
100x's cap, 236 of them held by the copper oxide in its beaker. Since Stage 175 a rated reaction's step is held to
the change of its driver, start to end, at 2 % of itself; since then the nuclei a second alike. The copper oxide
from base nucleates at a rate that grows some 18 % a second (2.5e10 to 1.5e11 a second between 10 and 20 s), so its
steps were 0.05 to 0.13 s; near 5.7 s, 4 ms.

The same ten seconds at the guide's rate limit three and ten times looser (on main):

| Scale | Steps | Held by | Worst reading off short steps (resolutions) |
|---|---|---|---|
| 1 (2 %) | 332 | copper oxide 236, hidden heat 69, sulfate ion 27 | 0.027 (the beaker's temperature) |
| r3 | 209 | | 0.03 |
| r10 | 180 | hidden heat 144, sulfate ion 27, copper oxide 9 | 0.034 |

Short steps' own spread is 0.01. The nuclei term was far stricter than the readings need.

## 2. The rule

A step bore its nuclei at its rate as the step began (`react`: `per_second * h` and the carried remainder): a rate
growing as e^(kt) was under-borne by kh/2 of the step's own nuclei. The extent of a rated reaction has had the
trapezoid since Stage 175: `close_rates` reads the driver again as the step ends and carries half its change into the
next step's remainder. The nuclei now have the same: half the change of their rate over the step, times the step, go
into `nucleation_remainder_` (a rate past threefold its first counted as threefold, as an extent's; a rate from
nothing half of what it came to). The remainder may now be below nought; the nuclei a step bears are never.

What the trapezoid misjudges of a rate growing as e^(kh) is (kh)^2/12 of the step's nuclei. The guide holds that to
half the rate's limit, which is what the first rate alone misjudged at the old limit (kh/2 at kh = 2 %). That is
kh <= sqrt(6 x 0.02) = 0.35. In the guide's linear share it is the rate's change over sqrt(6 x rate), not over the
rate. The share's weight is unchanged: the nuclei's count against the particles there.

Ammine's step 5 at 100x: **332 steps to 177**, the copper oxide holding 2 of them (the hidden heat 148, the sulfate
ion 27). Its worst reading from short steps went from 0.027 resolutions to 0.034.

**Ammine's worst sample is not this one.** At 100x its slowest sample is step 22 (384 steps: the crucible's hidden
heat as the acetone dries under suction, TDD 576 §3). Its worst lab seconds a CPU second at 100x are as they were.
What moved is its mean and its step 5.

## 3. The kernel test

`solution: a nucleation rate is borne by the trapezoid ... (Stage 585)`. The setup is copper hydroxide in 0.2 mol of
sodium hydroxide in 50 g of water, warmed from 20 C by an 80 C bath. Its cuprate's copper oxide nucleates at 1.6e11 a
second, then slower as the cuprate goes; at its fastest the rate falls by a third a second. Crystals after a minute:

| Steps | Crystals | Off the 0.01 s count |
|---|---|---|
| 0.01 s | 1.317e12 | |
| 1 s, the trapezoid | 1.361e12 | 3.4 % |
| 1 s, each step's first rate (the guide's rate limit nought: nothing measured) | 1.405e12 | 6.7 % |
| 0.25 s, the trapezoid | 1.336e12 | 1.5 % |
| 0.25 s, each step's first rate | 1.345e12 | 2.1 % |

The trapezoid halves the count's error at 1 s steps. What is left falls slower than the step, so it is not the
nuclei's integration: the cuprate the growing crystals take, and the crystals a step's nuclei add to them only as the
step ends. The test holds the trapezoid to under 0.6 of the first rate's error at 1 s, and within 5 % of the truth.

(`Simulation::set_guiding(false)` does not keep a step from being read again as it ends: `guide_rates_` is filled
whether or not the lab guides. The rate limit nought is the path with no rate measured.)

Two setups did not serve: copper sulfate cooling, fast or slow, starts too few crystals (18 in five minutes, 94 in an
hour) for any step to change their count.

## 4. Every experiment

**Against short steps** (`tools/converge_survey.py --remote linux --scales 1`, main 9616dcbbe and the stage): 80 of 90
experiments alike in every step and reading; the 34 with a point over one resolution beyond its spread are the same 34.
All steps 84,646 to 82,833 (-2.1 %).

| Experiment | Steps (main / 585) | Worst beyond the spread (resolutions) |
|---|---|---|
| alum | 5019 / 4409 | 2.33 / 2.33 |
| ammine | 3822 / 3363 | 3.26 / 3.25 |
| capillary | 320 / 258 | 0.00 / 0.00 |
| copper_cycle | 2258 / 2255 | 10.81 / 11.27 |
| demo | 2977 / 2977 | 1.29 / 1.29 |
| freezing_point | 2679 / 2541 | 0.70 / 0.70 |
| quota | 1095 / 1098 | 1.02 / 1.05 |
| solubility | 1978 / 1618 | 3.02 / 3.02 |
| torricelli | 518 / 517 | 11.47 / 7.84 |
| yield | 767 / 584 | 1.25 / 1.31 |

copper_cycle's, quota's and torricelli's points moved both ways with their steps alike (the funnel's pour and its
drained liquor: copper_cycle's step 10 8.04 to 5.28, its step 13 7.82 to 8.99; quota's steps 13–14 0.94 to 0.11, its
step 12 1.06 to 1.08; torricelli's evacuation 12.36 to 8.73): its pours' knife edges, no direction. Yield's pour
through its funnel takes 48 steps where it took 111, 1.28 resolutions from short steps where it was 1.35.

**Against the records** (every experiment's strict run, `chem_tool verify --check bench/verify`, on the runners):
86 the same, 11 within their resolution, 5 beyond.

Within (re-recorded as they are): freezing_ideal 0.236, freezing_point 0.61, ammine 0.251, seed 0.002, capillary
0.004, separating_funnel 2e-5, precipitate 0.014, solubility 0.0007, sulfate 0, demo 0.093, settle_or_spin 0. The demo
session (`bench/sessions/demo.jsonl`) moved within its resolution: 367 readings, the most by 0.928 of one.

Beyond (the user's approval):

| Experiment | Reading | Recorded | Now | Resolutions |
|---|---|---|---|---|
| alum | step 17: the crucible's pH | 1.2035 | 0.8560 | 34.75 |
| torricelli | step 2: the dish's mercury, g | 634.655 | 634.387 | 26.78 |
| copper_cycle | step 12: the funnel's temperature, C | 60.445 | 60.764 | 3.19 |
| yield | step 12: the funnel's water, g | 0.0225 | 0 | 2.26 |
| quota | step 15: the funnel's temperature, C | 35.274 | 35.375 | 1.01 |

Alum's crucible pH and torricelli's mercury are knife edges the records have met before: alum's ice bath and the
last of its film (TDD 404, TDD 419), torricelli's evacuation, where the survey reads the stage 3.6 resolutions nearer
short steps than main.

## 5. The demo's crystals said to grow twice

With the records re-made, the demo's notices (`test_demo_record.cpp`) heard "blue copper sulfate crystals are growing"
twice: the crystallization was said to stop at 8189 and to grow again the reading after. Its growth through the long
steps of the demo's last stage alternates, step by step, on main as on the stage (2.5e-5, 5.2e-5, 2.0e-5 ... mol a
reading): a step that took too much pays it back from the next (the trapezoid's carry, `close_rates`), which then
takes nothing. Near the end every other reading is nothing; Stage 514's rule takes one empty reading as no stop and two
as a stop, and on the stage two fell together once (main's end happened not to).

The rule now asks the reaction's carry too (`Lab::Impl` notices, `lab_step.cpp`): a reaction whose carry is a quantum
or more below nought is still paying back a long step, and goes on; it is said to stop once its carry is paid. A
reaction that stops at its balance, or with nothing to go with, carries nothing (`react` sets its carry to nought), so
its stop is said as before. Every experiment against its record after it, on the runners: all 102 the same (no stop notice of any record moved).

chem_tests under ASan and UBSan on the runners (`make remote-check AREA=core ASAN=1`): passed.

## 6. Open

- Ammine's worst sample at 100x is its step 22, the crucible's hidden heat drying under suction (TDD 576 §3).
- After this stage, ammine's step 5 is held by its beaker's hidden heat (148 of 177 steps).
