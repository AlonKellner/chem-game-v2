# TDD 1091: The percent oxygen in potassium chlorate (Stage 1091)

R-Y1-2, T-Y1-6: a first-year experiment on Stage 911's chemistry. No species, reaction, rate or kernel change.

## The source

Two first-year lab manuals, read 2026-12-23; their amounts and times are taken, none of their text.

- **The procedure and heating**: College of the Sequoias, Chemistry 010 laboratory manual (adopted Summer 2021), "To determine the
  percentage of oxygen in potassium chlorate": a crucible and cover weighed, about 1.5 g of KClO3, the cover slightly ajar, heated gently
  8 min and strongly 12 min, cooled and weighed, heated strongly 10 min more, cooled and weighed again.
  https://www.cos.edu/en-us/Governance/Academic-Senate/Faculty-Enrichment-Committee/Documents/New%20Chem%2010%20Lab%20Manual.pdf
- **The catalyst and the constant mass**: MHCC CH 104, "Percent Potassium Chlorate in a Mixture": 0.5 to 0.8 g of MnO2 in the crucible,
  heated until two successive weighings are within 5 mg. https://mhchem.org/104/pdf104Labs/PercentKClO3.pdf

The bench: Stage 111's porcelain crucible, lid (its bore the lid ajar), burner and analytical balance; a jar of each solid. 1.5 g of
KClO3 and 0.5 g of MnO2. The manual's drying of the dioxide is left out: the lab's is dry.

## Tolerances (fixed before any run)

Five weighings: W1 crucible and lid, W2 with the dioxide, W3 with the chlorate, W4 after the first heating, W5 after the second.

The analytical balance reads to 0.0001 g with a linearity of 0.0002 g, so one weighing is within 0.00025 g and a difference of two within
0.0005 g. It reads a conventional mass (OIML D 28; air 1.2 kg/m3 against weights of 8000 kg/m3): 1.5 g of KClO3 (2.346 g/cm3) reads
1.5 x 1.2 x (1/2346 - 1/8000) = 0.00054 g light, the loss on going to KCl (0.913 g, 1.988 g/cm3, 0.00041 g light) 0.00013 g.

| Row | The pupil's | The truth | Tolerance | Arithmetic |
|---|---|---|---|---|
| potassium chlorate | W3 - W2 | 122.548 x (mol KCl + mol KClO3 in the crucible) | 0.001 g | 0.0005 + 0.00054, rounded down from 0.00104 |
| oxygen lost | W3 - W5 | 47.997 x mol KCl in the crucible | 0.001 g | 0.0005 + 0.00013 = 0.00063, rounded up to the balance's row above |
| percent oxygen | 100 x (W3 - W5) / (W3 - W2) | 100 x 47.997 / 122.548 = 39.17 | 0.43 points | 100 x 0.001 / 1.5 = 0.067, plus 39.17 x 0.001 / 1.5 = 0.026, plus the manual's constant mass, 100 x 0.005 / 1.5 = 0.333 |

A row that misses goes to the known-wrong list (data/simplifications.json) and is not widened.

Also held by the test, not on the card: the dioxide in the crucible at the end is what was tipped in (to 1e-9 g), and under 5 mg of
chlorate is left.

## Results (2026-12-24)

Followed strict (`test_first_year_oxygen_chlorate.cpp`). Weighings, g: 29.9895, 30.5243, 31.8825, 31.3510, 31.3510.

| Row | The pupil's | The truth | Off by | Tolerance |
|---|---|---|---|---|
| potassium chlorate, g | 1.3582 | 1.35869 | 0.0005 | 0.001 |
| oxygen lost, g | 0.5315 | 0.53214 | 0.0006 | 0.001 |
| percent oxygen | 39.133 | 39.166 | 0.033 points | 0.43 points |

All within; nothing for the known-wrong list. The fourth and fifth weighings are the same to 0.0001 g. The dioxide in the crucible
is what was tipped in (0.53481 g, to 3e-11 g); no chlorate is left. `chem_tool verify`: ok strict, person and free (about 5800 s of
the lab's time). Typing 1.5 took 1.36 g, the hand's error.

**How fast it goes.** At a quarter valve the crucible reads 556 °C at the end of the 8 minutes and 0.13 mg of the 1.36 g is left; full
flame holds it at 636 °C. So the oxygen is all off within the gentle heating, and the strong and second heatings only confirm it.
Both temperatures are far past the 260 to 339 °C the rate was measured in (Stage 911's line, extrapolated), and real chlorate would
be molten there (356 °C), which the game leaves out (`potassium_chlorate_decomposition_rate`).

Runs: test https://github.com/AlonKellner/chem-game-v2/actions/runs/51468064859, verify
https://github.com/AlonKellner/chem-game-v2/actions/runs/51470296833, record
https://github.com/AlonKellner/chem-game-v2/actions/runs/51471187773.

Not made here: the Mac's records (times, pace, points, shares) and the smooth walk. The commit gate on the runners at 4991e7497
fails `pace_covered` alone, for want of the new experiment's pace record
(https://github.com/AlonKellner/chem-game-v2/actions/runs/51471752858): the Mac's records are made before the land.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The source and the tolerances | done |
| 2 | Bench, tutorial, catalogue, sources, test | done |
| 3 | The runs: test, verify, record | done |
| 4 | Sign-off | |

## The keys' slider (its own gate, verify_keys.oxygen_chlorate)

Step 9 asks a burner's valve opened to about a quarter, its check a range (0.15 to 0.4) and a wait of 8 minutes. The
keys' player pressed the valve's arrow a stop at a time toward 0.25; at the first stop inside the range the step's asks
were all met and its wait begun, and its next press was refused ("Not now: wait for the lab"). A person stops there, as
the pointer's one drag ends on its value: the keys' player's slider now stops where the step's asks are met and its lab
waits (`Pupil::keys`, native/game/src/verify.cpp). No card changed; the game's refusal is as before.

## After Stage 1037 (potassium chlorate alone)

Stage 1037 added chlorate's uncatalysed path, 2 KClO3 -> KCl + KClO4 + O2, which runs beside the catalysed one at the
crucible's heat. The report's truths counted only chloride and chlorate: they now count the perchlorate too, every
potassium and every oxygen kept (the chlorate taken, 122.548 × (KCl + KClO3 + KClO4) mol; the oxygen lost, 47.997 × KCl
− 15.999 × KClO4 mol). A formula's accounting made whole, no value moved toward an answer. On main with 1037 (run
51583230133): the oxygen lost 0.5283 g against its truth 0.52889 (was 0.5315 against 0.53214); the percent 38.90 against
39.17 (its tolerance 0.43, set before the first run); the crucible 635.8 °C (was 635.9). The perchlorate left behind is
the low result a real lab sees where chlorate does not all come apart; it is not decomposed further (Stage 1037's).
