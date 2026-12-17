# TDD 562: the last of a liquid goes

GAME_SPEC §6 (A vessel's walls), §8 (A cell's equilibrium as one solve). Every experiment's equilibrium solves were counted:
those asked twice of one state, and those that give up.

## 1. The count

Of 86 experiments with a play, few solve a state twice (alum 12 % of its rounds, gravimetric 11 %, the rest next to none). Four
spend most of their rounds, or many, on solves that find no answer:

| Experiment | Rounds in solves that give up | Their share of its computing time |
|---|---|---|
| magnesium_oxide | 87 % | 38 % |
| combustion | 66 % | 24 % |
| combustion_ideal | 65 % | 25 % |
| dumas | 23 % | 5 % |

After them the demo (7 %) and redox_titration (3 %); the rest none.

## 2. Why they give up

One cause in all four: the cell's answer is dry. The spirit burner's gas at 870 K holds a microgram of ethanol, the Dumas
flask's vapour one quantum of acetone, the burned magnesium's steam nine quanta of water round one magnesium ion. The solve
knows a mixture's species by its logarithm, so each round takes a share of the liquid and none takes the last: after 24 rounds
the flask's acetone stood at 1e-260 mol. The step's own settling then took the reactions in turn, and where ions held the liquid,
or one quantum was left, it left that: the same solve failed again at the next step.

## 3. The rule

Where a round would take every liquid there by more than five powers of e, the cell is tried once without it (GAME_SPEC §8).

Over the three plays the trial answered 70,550 times. The rounds it replaced, run on beside it, would have found an answer in
none of them.

## 4. Readings beyond their resolution

| Reading | Recorded | Now | Why |
|---|---|---|---|
| torricelli, the jar's gas as the column is back over 750 mm | 40.4 °C | 56.5 °C | the rule below |
| torricelli, the jar's gas as the column falls under 100 mm | 7.3 °C | 2.4 °C | the same |
| torricelli, the dish's mercury then | 634.17 g | 634.66 g | the same |
| bell_jar, the jar's gas, pumped down | 11.0 °C | −2.3 °C | the same |
| bell_jar, the beaker's water once it has boiled and cooled | 29.64 °C | 29.98 °C | the same |
| magnesium_oxide, the crucible as its wait for 400 °C ends | 401.5 °C | 400.6 °C | the step it is read at |

**The jars.** Torricelli's held three quanta of water, 5e-11 g. The dish in it met that as a pool: its base's contact was water's wherever the
jar held any liquid at all, and 400 g of mercury drew the gas's heat through it. From the same 97.4 °C the gas lost 0.22 K a
step with the three quanta and 0.11 without. Stage 548 had mended a vessel's own wall and its mouth; what stands in a vessel
now meets its liquid by the same measure. With that rule alone, on the old solver, the jar reads 56.1 °C.

The bell jar held the same three quanta as it was pumped, and its beaker of warm water heated its gas through them. Its gas cools
as it expands, and now less heat comes to it. The rule alone gives each of its readings; the solve alone leaves its digest as it
was. Nine of its readings move beyond their resolution and eight of Torricelli's, all of them of the jar, or of the dish or
beaker in it.

**The crucible.** The two plays stand within 0.002 K of each other as it climbs to 331 °C. The wait ends at the first step past
400 °C, and a step there is 0.9 to 1.25 K: 399.5, 400.4 in one play, 399.4, 400.8 in the other.

## 5. What it gives

Instructions, 1e9:

| Experiment | Stage 561 | Now |
|---|---|---|
| magnesium_oxide | 139.3 | 36.2 |
| combustion | 87.4 | 61.1 |
| combustion_ideal | 42.3 | 28.7 |
| dumas | 497 | 443 |
| torricelli | 4.28 | 3.83 |
| demo | 37.3 | 37.2 |

## 6. Tests

Each fails without its rule.

- `test_equilibrium.cpp`, "a cell whose liquid goes whole is answered without it": the three cells of §2 answered dry in 2 or 3
  rounds, the magnesium a hydroxide; water under its steam and ethanol that boils in part keep their liquid.
- `test_crucible_lab.cpp`, "a speck of water in a beaker heats what stands in it no more than none": 40 g at 80 °C in a wide beaker
  for a minute, 78.877 °C dry and 78.875 with a speck (76.89 without the rule), 62.4 in 100 g of water.

## 7. Records

The demo's session, made again: 354 readings moved, the most by 0.0002 of its resolution (the condenser, 54.2213 °C).

The experiments', each against its record on Linux, on main at Stages 553 and 554: 91 of 99 as they were. combustion_ideal, combustion,
demo, dumas and heating_curve moved within their resolution (the most 0.78 of one, the Dumas bath's water, 763.398 to 763.390 g);
torricelli, bell_jar and magnesium_oxide beyond it (§4), approved by the user (2026-12-17). All eight are made again on the Mac.

Made again on main at Stage 441 (vapour on cold walls), the user's approval asked again for what moved otherwise: torricelli and
the bell jar's pumped-down air as before; the crucible 400.63 to 401.25 °C (the first step past 400 °C, now on the other side);
the bell jar once it has boiled, beaker 28.99 to 29.22 °C, its air 28.54 to 29.09 °C, 4.06 to 4.20 kPa, the beaker's pH 6.88 to
6.83 (it had risen, 6.84 to 6.90, before Stage 441), read as the water passes under 30 °C with 1e-8 g of carbon dioxide left in
it. Approved 2026-12-17. The demo's session again, the most by 0.18 of a resolution; alum's points and pace parts again.

## 8. Open

- A vessel's mouth reads a speck by its share of the vapour over it (Stage 548), so a liquid that ions keep counts as wet again
  once the vapour too is nearly gone. On the old solver that moved the crucible's reading by 0.17 K.

## Phases

| Phase | What | State |
|---|---|---|
| P1 | The count; the cells that give up | done |
| P2 | The solve without its liquid | done |
| P3 | What stands in a vessel | done |
| P4 | Tests | done |
| P5 | Every experiment against its record on Linux; ASan (every shard); the gate | done |
| P6 | Records: eight experiments, the demo's session; no time or pace moved; bell_jar's shares measured on main after the land | done |
| P7 | The user's sign-off | signed off 2026-12-17, with the three records beyond their resolution |
