# TDD 927: cream of tartar's solubility product by titration, and the common ion

The first-year experiment on potassium hydrogen tartrate (KHT), on Stage 827's data. No engine data changes.

| Phase | What | State |
|---|---|---|
| 1 | Design, sources, tolerances (before any engine run) | done |
| 2 | Bench, tutorial, experiments entry, sources entry | done |
| 3 | Tests: strict, free, at a person's pace, the report | **open: three rows outside their tolerances (§3)** |
| 4 | verify, smooth, data gates | run: verify fails on §3's rows; 11 SM1 rows (§4); `data_sources` passes |
| 5 | Docs | done, to follow what §3 comes to |
| 6 | Sign-off | |

## 1. The design

Excess KHT stirred for 15 minutes at 25 C in 200 mL of water, of 0.0500 M KCl and of 0.100 M KCl; each filtered; 25.00 mL of
each filtrate titrated with 0.0500 M NaOH to phenolphthalein's first lasting pink (HT- + OH- -> T2- + H2O). One burette
filling serves all three (some 33 mL expected). Each filtrate has its own pipette: the lab's pipette keeps what crystals it
draws, and with one pipette the third delivery left 0.6 uL in it, past `ksp`'s empty check (0.0005 mL). In water s = c V / 25.00 mL = [K+] = [HT-] and Ksp = s x s; in KCl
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

## 3. What the pupil reads: outside the tolerances

The strict run (the person's the same to 4 figures). No tolerance, truth or bench quantity was changed after it.

| Row | Pupil | Truth | Off | Tolerance |
|---|---|---|---|---|
| s in water, mol/L | 0.03508 | 0.034859 | +0.63 % | 0.51 % |
| Ksp | 0.0012306 | 0.0012151 | +1.27 % | 1.01 % |
| s in 0.0500 M KCl | 0.0199 | 0.019658 | +1.23 % | 0.78 % |
| s in 0.100 M KCl | 0.01372 | 0.013614 | +0.78 % (within) | 1.15 % |

Where the excess comes from, in umol (base 0.050003 M):

| Flask | 25 mL of dissolved salt | Tartrate in the flask | Na+ run in | Crystals carried | Past the salt |
|---|---|---|---|---|---|
| A | 871.46 | 875.22 | 877.69 | 3.76 (0.43 %) | 2.47 |
| B | 491.44 | 495.10 | 497.86 | 3.66 (0.74 %) | 2.76 |
| C | 340.35 | 342.11 | 343.35 | 1.76 (0.52 %) | 1.24 |

- **Crystals.** The open filtrates cool by evaporation (to 24.8 C), so KHT crystallizes in them (7.6, 5.3 and 4.2 umol
  left in the beakers at the end) and the pipette draws some up. The truth counts what is dissolved; the titration counts
  both.
- **The last drop.** The flasks end at pH 9.3 to 9.7 with 1.2 to 2.8 umol of base past the salt: up to about one drop
  (0.05 mL = 2.5 umol). The tolerances count 0.05 mL on the titre once, and the burette's own reading error takes from it.
- Saturation is reached: each flask after its 15 minutes held within 0.3 % of what it held at the end (0.034905 and
  0.034834, 0.019741 and 0.019698, 0.013660 and 0.013620 mol/L).
- Against the handbook: s in water 0.03486 mol/L, 0.3 % over Noyes and Clement's 0.0348 (which set the constant, so
  this is no check).

## 4. verify and smooth (GitHub's runners, run 51286429290)

- verify: strict, person and free play all 73 gestures (about 1785 s of the lab's clock) and fail on the first row of §3.
- SM1: 11 rows, none recorded standing:
  - 3 at the second and third pours and the funnels away (steps 5, 7, 10): a saturation flask's cloudy slurry whitens at
    once (8 to 11 on the eye metric).
  - 3 as phenolphthalein goes into each titration flask (steps 18, 19): the liquid at the flask's foot shows or goes at
    once (9 to 10).
  - 5 at the three end points (steps 24, 29, 34): the pink changes at once (8 to 32).
  - `ksp`'s own record (`bench/smooth/ksp.json`) stands rows of these last kinds.
- With Stage 764 merged (main, 9415bee33; run 51300492847): 7 rows. The end-point pinks are gone; left: a slurry's cloudy top band as its funnel is set on (in_water, kcl_a, kcl_b, lab 900-910 s), a filtrate's first drops in flask_a (916 s), a thin film at each titration flask's foot as indicator goes in (1021 s). All the screen's drawing (Screen, 2026-12-23: its to fix in one stage of its own); none recorded; the stage waits on it.

## 5. The three rows and Chem's Stage 951

Before Stage 951 the lab crystallised cream of tartar from the cooling open filtrates at once (a salt on demand, no nucleation
barrier); the pipette drew crystals up (3.8, 3.7, 1.8 µmol) and "s in water", "Ksp" and "s in 0.0500 M KCl" read +0.63 %,
+1.27 % and +1.23 % against their tolerances of §2 (0.51 %, 1.01 %, 0.78 %). The inbox (question 618) had them off the report and
on the known-wrong list until 951. With Stage 951 merged (`potassium_hydrogen_tartrate_crystallization`: a first crystal at
Gerbaud's measured rate) no crystal forms in any filtrate, pipette or flask, and every row is inside the tolerance set before
any run, unchanged: s in water +0.10 %, Ksp +0.20 %, s in 0.0500 M KCl +0.16 %, s in 0.100 M KCl +0.47 % (runs 51330314770,
51330340746). The three rows are back as first written; the known-wrong entry is gone. The stage lands after 951.
- Seen, not held: each filtrate holds 0.5 to 0.7 % more than its stirred flask did at 15 minutes, the flasks some 1 % under
  the values before 951 (likely the flasks cooling onto their crystals while the clear filtrates keep theirs); the rows' truths
  are the filtrates', so they are not touched by it.
