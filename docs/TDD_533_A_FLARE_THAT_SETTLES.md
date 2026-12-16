# TDD 533: a flare that settles with its step

GAME_SPEC §7 (a solid's grains), §11 (a gas burned as its mouth brings it); R-CORE-1. Found by Stage 515: magnesium oxide's
experiment, played at fixed steps, read its flare at 2,912 °C at 1/240 s and 2,879 at 1/1920 s, on main as there.

## 1. What held it from settling

Traced every 0.02 s at 1/240, 1/480, 1/960 and 1/1920 s, what the crucible holds through the burn:

1. **The oxygen left standing.** In the flare the metal's surface burns what oxygen the crucible holds in some 3 ms (340 a
   second). A step of 1/240 s asks 1.4 times what is there and takes it all, and `burned_in` (Stage 507) read that as
   burning at once: the mouth brought what a crucible with no oxygen in it draws. It holds 0.3 to 0.9 µmol.
2. **The metal's grains.** Past some 2,000 °C the nitride made as it caught gives its magnesium back. About its balance it
   went to and fro from step to step, and each return was counted as new crystals of the metal's grain (Stage 490's rule, for
   ice in its water): 3,900 grains became 15,538 at 1/240 s, 10,631, 7,351 and 6,550 at shorter steps, and more grains are
   more surface.

## 2. The rules

1. **A law of the first order in its gas, at its own rate** (§11). `k h` is what the law asks over what is held, past one too.
   The cell is then found holding what it held over `k h`, where that is past one: the step's worth it burned came in over it.
   Laws of other orders (ethanol's, 0.15) are read as in Stage 515: they run their gas out.
2. **New crystals start in a fluid** (§7). What another solid gives back of a solid comes on the grains there are, as the
   growth law that rates it has it.

## 3. Against short steps

The experiment by its script, the crucible as the lid goes back on and as the last metal and nitride has gone, °C:

| Step | Flare, until now | Now | Oxide, until now | Now |
|---|---|---|---|---|
| in play (guided) | 2,910.40 | 2,861.98 | 1,675.19 | 1,621.39 |
| 1/240 s | 2,911.85 | 2,862.73 | 1,660.05 | 1,617.79 |
| 1/480 s | 2,904.28 | 2,861.27 | 1,637.76 | 1,615.91 |
| 1/960 s | 2,886.43 | 2,861.30 | 1,628.34 | 1,614.06 |
| 1/1920 s | 2,879.27 | 2,860.55 | 1,624.01 | 1,612.98 |

In play it is at the flare's end in 5,329 steps, 7,117 until now.

## 4. Tests

- `test_converge.cpp`, "magnesium's flare burns as hot at steps of 1/240 s as at 1/1920 s": 2.4 °C apart, 1.2 at 1/480 s, 0.7
  in guided steps.
- Stage 497's flare is held to 1/1920 s (1/480 read 2.9 °C off it): 0.9 °C in guided steps.
- Every case of `chem_tests` passes.

## 5. Open

- **A crucible burning slowly under its lid** reads 0.7 °C off short steps at 1,022 °C in guided steps, 0.2 until now (both
  settle on one answer, 1,022.25 and 1,022.27). Taking the gas held at its mean over the step reads that case to 0.01 °C and
  the flare 16 off at 1/240 s; split at a rate, at the mouth's, or at the steady level, no form read both. Stage 497's limit
  for it is 8 resolutions, 2 until now.

## 6. Records

Every golden record but one is as it was, digest for digest (on the merge with Stage 532, heating_curve's is made again too,
0.29 of a resolution at most: 0.003 g of its ice). **magnesium_oxide** moves beyond its resolution (538), approved by the
user: the flare
2,861.98 °C for 2,910.40, the burnt crucible 1,621.39 for 1,675.19.

What the experiment finds is as it was: one magnesium an oxygen, MgO, 0.2500 g of metal and 0.1646 g of oxygen taken up.

## Phases

| Phase | What | State |
|---|---|---|
| P1 | The burn traced at four steps; the two causes | done |
| P2 | The two rules, each measured alone | done |
| P3 | Tests; the goldens; the sanitizers | done: CI's gate, 696 kernel entries under the sanitizers |
| P4 | The user's look, the record's approval, sign-off | signed off 2026-12-16 |
