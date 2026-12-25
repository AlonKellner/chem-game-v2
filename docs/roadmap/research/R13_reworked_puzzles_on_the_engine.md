# R13: the reworked puzzles, tried on the engine

**Stage:** 677 (2026-12-21). What the rework after the user's comments added to `../PUZZLE_WALKTHROUGHS.md`, played by script through
`chem_tool bench` (Stage 672's build). Nothing was played on the screen. `R11_scripts/a21.py` to `a24.py` run it again (`R11_scripts/h.py`
says how). Puzzle numbers are the new ones.

## Readings

| Puzzle | The wrong idea | The way through | Script |
|---|---|---|---|
| 1, 2 Oil on water | 35 mL poured off: 22.6 g of oil and 5.4 g of water | 28 mL poured off: 21.7 of 22.6 g of oil, no water | a23 |
| 5 What nothing takes | | barium sulfate (sand's stand-in): 1.00 g whole in water, 0.99 g in acid, also at 90 °C | a24 |
| 6 Chalk out of salt | poured at once: 0.98 to 0.99 g of chalk goes over | stood 5 min, 2 s of pouring: 39.9 of 40 mL out, all 1.00 g of chalk kept, 0.12 mL left on it. 3 s: 0.64 g goes | a23 |
| 13 Water three ways | | 30 mL boiled empty in 415 s at 100 °C; a tube of 10 g frozen in ice and salt at −21 °C | a22 |
| 15 The empty flask | | 68 mL into the balloon at 90 °C, 0.1 mL after cooling to 20 °C | a22 |
| 21 Freeze it | ice alone: the tube stays at 1.6 °C, no ice in 30 min | salt in the ice: bath −23 °C, the tube all ice | a22 |
| 22 Cold without ice | 10 g of table salt in 30 mL: 18.1 °C | 10 g of saltpetre: 9.6 °C (4 g left undissolved) | a22, a24 |
| 23 Chalk out of salt, with acid | acid on the pile: 0 g of chalk | 30 mmol of caustic soda into 30 mmol of acid: 30.8 °C, pH 5.5; then the pile: 1.00 g of chalk, all salt dissolved | a22 |
| 24 Use the acid up | 100 mL of water into the acid: a 0.5 g crumb all eaten | 3 g of chalk: 2.0 g left, pH 6.1; filtered, a 0.1 g crumb whole | a22 |
| 25 Two piles | shared by the water (3.3 and 16.7 mL): 0.67 g left in the small cup | halves: both 0 g | a22 |
| 27 Three bases, three waters | | a tube of 2 mL of the cup, 2 mL of acid, a crumb: base, the crumb whole (pH 9.7); water, eaten | a22 |
| 36 Chalk off rust | strong acid alone: 0 g of rust | 60 mmol of sodium acetate into 50 mmol of acid: pH 4.6; the chalk gone, 0.50 g of rust on the paper | a24 |
| 37 Clean chalk | | barium sulfate (sand's stand-in) 1.00 g on the first paper; soda water: 0.92 g of chalk, none of it | a24 |
| 43 Iron in acid | | **not met:** 0.2996 of 0.3 g of iron after 30 min in 0.4 M acid; copper 0.3 g whole, as it should be | a22 |
| 44 Red copper | | 2.5 g of blue crystals dissolved, 2 g of barium sulfate filtered off; 0.5 g of iron: 0.53 g of copper after 1 h, 0.57 g and no iron after 3 h. 0.56 g: 0.55 g of copper and 0.08 g of iron left after 1 h; 0.62 g: 0.12 g of iron left | a22, a23 |

## What the engine lacks for them

- **Sand** (silicon dioxide): no such species. Barium sulfate stood in (5, 37, 44). `ROADMAP.md`, T-PUZ-4.
- **Iron dissolving in acid**, with hydrogen (43, F). Really iron dust fizzes in dilute hydrochloric acid within minutes. T-PUZ-5.
- **A wet solid holding liquid** (8). Settled chalk kept 0.12 mL of 40 mL, and paper keeps none (R11). Real settled sand holds about a third of
  its volume as water, and a filter cake about as much. T-PUZ-6.
- **Iron in copper water is slow:** hours on the engine, minutes with real iron dust. 44 works, but slowly; noted, not a roadmap row.
