# Stage 858: the silver chloride validation case's setup made the paper's

No behaviour of the lab and no record moves: one validation case's run. (The inbox, signing Stage 844 off, request 456:
"Sizing the ammonia volume from the measured solubility is setting a value from the experiment own number, which the user
rules out however small. Mend its setup to the paper own stated procedure ... by freeze --setup, both scores logged.")

## What changed (docs/evaluation/runs/silver-chloride-in-ammonia-25c.*)

| | Before | After (the paper's procedure) |
|---|---|---|
| Ammonia | 0.2030 mol in 96.5 g of water, the litre reckoned with the 0.0147 mol of AgCl that dissolves (the result) | 0.1991 mol in 96.609 g of water: 100.000 g, 0.1000 L at 1.00 g/mL, 1.991 mol/L made up first |
| Excess | 8.6 g, "some four times what dissolves" (sized from the result) | 10.0 g, a round excess |
| Vessel | an open conical flask (a simplification) | the flask stoppered (the palette's stopper), as the paper's closed vessel |

Frozen by `evaluate.py freeze --setup` with E −1.10 before; scored once on GitHub's runners against main's chem_tool
(run 51206399511): E −1.05, engine 0.133322 against 0.147 (U95 0.013). Not reproduced, as before; headline unchanged.

## Phases

| # | Phase | State |
|---|-------|-------|
| 1 | The run mended, frozen, scored; `evaluate.py check`: 36 runs, 0 refused | done |
| 2 | Sign-off | the inbox, on the user's behalf, 2026-12-23 (inbox request 470) |
