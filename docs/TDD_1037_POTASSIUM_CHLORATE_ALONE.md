# TDD 1037: Potassium chlorate alone (Stage 1037)

R-Y1-2, T-Y1-6: past its melting point potassium chlorate comes apart without a catalyst, in two stages. This stage holds the first:
2 KClO3 -> KCl + KClO4 + O2, a third of its oxygen. Stage 911 left it out for want of an open source; two reports are now read.

## Sources

- **A**: E. S. Freeman and W. K. Rudloff, *The catalysis of thermal decomposition and burning reactions of fuel-oxidant compositions*, 1968,
  AD0832051 (archive.org/details/DTIC_AD0832051). Fig. 10, p. 51: the pure salt at 480 °C, a line in 1/Wr against time.
- **B**: the same authors, *The catalytic activity of metal oxides on thermal decomposition reactions*, 1967, AD0814879
  (archive.org/details/DTIC_AD0814879). 51 kcal/mol for the start of the reaction, p. 110; Fig. 22, p. 69; Table 4, p. 71.

## The law, written before it was run

dx/dt = -k x^2, x the chlorate's share of the moles of it and what it makes (two solids for two, so the total holds).
From A's line, read off the plot: slope 0.2938 and intercept 3.851 (1/Wr x 100, 16 min the unit), so k(480 °C) = 7.95e-5 /s; carried by
B's 51 kcal/mol (213.4 kJ/mol): **k = 5.00e10 /s e^(-213.4 kJ/mol / RT)**. Nothing is fitted to B's runs.

## The limits, written before the check was read (2026-12-23)

- **Held**: the weight lost at 10 minutes at 535, 550, 555 and 560 °C in B's Fig. 22, turned into a second-order rate as the law's is:
  the law's rate within **25 %** of the measured, Stage 914's limit for a solid's measured rate, which Stage 911 took too.
- **Not wholly blind**: 535 °C had been compared by hand before this was written (about 9 mg by the law, about 8 in the figure), and
  the figure as a whole had been seen. The other three had not been read off or compared.
- A temperature past the limit is listed as known wrong. The limit is not moved, and neither constant is.
- **B's Table 4 is run and printed, not held**: its earliest rate is at a quarter of all the oxygen, three quarters through this stage, where
  most of the gas is the perchlorate's (by hand the law gives about a sixth of the rate there, at 535 and at 631 °C). The lab's perchlorate
  does not come apart yet.

## What is taken on trust

- k(480 °C) is read by eye off a small plot. A does not define Wr or state that run's sample: taken as the first stage's oxygen still to
  come, as B defines it for a whole reaction. The line starts at 26.0 mg, a third of the oxygen of 199 mg; B's Fig. 22 ends near 82 mg.
- The order is 2 by the authors' line ("approximately descriptive"); their own log-log plot gives about 2.3.
- The 51 kcal/mol was worked out taking first order; B finds the apparent energy falling as it gets hotter.

## The check, read after the above was committed (1204326289)

Fig. 22 read off a 4200-pixel rendering (10.2 pixels a mg), its first stage a third of its own final loss (82 mg). By hand; the lab's own run is the test's.

| °C | Lost in 10 min, mg | By the law, mg | The law's rate over the measured | |
|---|---|---|---|---|
| 535 | 8.4 | 8.9 | 1.10 | held |
| 550 | 6.7 | 12.7 | 2.66 | **known wrong** |
| 555 | 11.4 | 14.0 | 1.46 | **known wrong** |
| 560 | 15.0 | 15.2 | 1.04 | held |

The figure's 550 °C run loses less in its first ten minutes than its 535 °C run, so no law that rises with temperature meets all four.

**The lab's own run** (`native/tests/test_potassium_chlorate.cpp`): 1.095, 2.66, 1.45 and 1.034. **Table 4**, printed and not held: 0.10 to 0.20 of the
measured rate at all nine temperatures, 535 to 637 °C.

## What is built

- `potassium_perchlorate` (KClO4, a solid) and `potassium_chlorate_disproportionation`.
- A first-order law may go with its own solid's share too (GAME_SPEC §7, `share_order`), its extent exact over a step: 0.714888 gone at 560 °C
  in twenty minutes by 2 s steps and by 300 s steps. Its driver leaves the share out, as Stage 914's does: the first build had it in, the
  step's trapezoid (`close_rates`) took the share's fall off a second time, and 300 s steps gave 7 % less.
- Stage 911's test of three oxygen for two chlorate now takes off what comes apart without the dioxide (under 1e-4 at 330 °C); its precision is as it was.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The law and its limits, before the check was read | done |
| 2 | The rows, the law and its tests | done |
| 3 | The records | the sessions made again: the lists' layout |
