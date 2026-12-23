# TDD 927: cream of tartar's solubility product by titration, and the common ion

The first-year experiment on potassium hydrogen tartrate (KHT), on Stage 827's data. No engine data changes.

| Phase | What | State |
|---|---|---|
| 1 | Design, sources, tolerances (before any engine run) | done |
| 2 | Bench, tutorial, experiments entry, sources entry | done |
| 3 | Tests: strict, free, at a person's pace, the report | next |
| 4 | verify, smooth, data gates | next |
| 5 | Docs | next |
| 6 | Sign-off | |

## 1. The design

Excess KHT stirred for 15 minutes at 25 C in 200 mL of water, of 0.0500 M KCl and of 0.100 M KCl; each filtered; 25.00 mL of
each filtrate titrated with 0.0500 M NaOH to phenolphthalein's first lasting pink (HT- + OH- -> T2- + H2O). One burette
filling serves all three (some 33 mL expected). In water s = c V / 25.00 mL = [K+] = [HT-] and Ksp = s x s; in KCl
[K+] = s + [KCl]. The pupil's [HT-] is all the titrated acid: the part of HT- that has passed a hydrogen on
(2 HT- <=> H2T + T2-) is titrated with it, and the card says so.

Sources (read 2026-12-23):

- Labflow, "Common Ion Effect" (course slides: KHT in 0.1 M KCl mixtures, filtration, 25.0 mL titrated with NaOH to
  phenolphthalein): https://storage-cdn.labflow.com/data/filedir/c1/d9/c1d95803ab5bcffbcb389ed5ed95d7c5d88ca5a0
- Moorpark College, Chemistry M01B, experiment 8 (the same method, there on potassium hydrogen phthalate: water against
  KCl at room temperature, the common ion): https://www.moorparkcollege.edu/sites/moorparkcollege/files/media/pdf_document/2020/chem_1b_expt8.pdf
- Noyes and Clement 1894 in Seidell, *Solubilities* (1919), p. 564, as Stage 827 cites it: 0.654 g of KHT in 100 g of
  solution at 25 C. It set Stage 827's constant, so no row is held to it: it is used only to estimate the titres below.

## 2. Truths and tolerances, set before any engine run

Each row's truth is what is in the pupil's own filtrate (s: hydrogen tartrate, tartrate and tartaric acid, mol/L; Ksp: its
potassium times that), so a row checks the pupil's readings and arithmetic. No row is held to a handbook value.

Each tolerance is the worst case of the measurement, the relative bounds added:

| Part | Bound | Relative |
|---|---|---|
| the base's label, 0.0500 M, to half its last figure | 0.00005 M | 0.10 % |
| the 25 mL pipette, ISO 648 class A | 0.03 mL | 0.12 % |
| the titre, a burette read to 0.05 mL | 0.05 mL / V | by the row |

The titres V are estimated from the handbook's solubility, s0 = 6.54 g/L / 188.18 g/mol = 0.0348 M, and in KCl from
s (s + c) = s0 s0: s = 0.0178 M at c = 0.05, 0.0109 M at c = 0.10; V = 25.00 s / 0.0500.

| Row | V, mL | Sum | Tolerance |
|---|---|---|---|
| s in water | 17.4 | 0.29 + 0.22 = 0.51 % | 0.0051 |
| Ksp = s x s | 17.4 | 2 x 0.51 = 1.01 % | 0.0101 |
| s in 0.0500 M KCl | 8.9 | 0.56 + 0.22 = 0.78 % | 0.0078 |
| s in 0.100 M KCl | 5.4 | 0.93 + 0.22 = 1.15 % | 0.0115 |

The KCl solutions' own concentration enters no row's number.
