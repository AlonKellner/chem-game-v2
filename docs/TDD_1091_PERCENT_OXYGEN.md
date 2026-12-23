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

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The source and the tolerances | done |
| 2 | Bench, tutorial, catalogue, sources, test | |
| 3 | The runs: test, verify, record | |
| 4 | Sign-off | |
