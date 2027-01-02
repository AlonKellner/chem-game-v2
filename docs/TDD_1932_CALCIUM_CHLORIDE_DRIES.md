# TDD 1932: calcium chloride boiled dry loses its water

`reported:1798852285` (Year1; an ask by 2027-01-12 20:00Z; puzzle 42 waits on it): 0.01 mol of CaCl2 in 40 g of water, boiled dry in a silica
dish over a burner, ends as the tetrahydrate and stays it at 636 °C. Being built; what follows is read and computed, nothing is in the tables yet.

## 1. The cause (by reading the data)

The hexa-, tetra- and dihydrate pass into one another only through the solution (`..._precipitation`). Once the water has gone no solid can give
off steam, and there is neither a monohydrate nor an anhydrous salt. The law is there (Stage 1196, nickel sulfate): first order, held back by its steam.

## 2. What is sourced

- Heats of formation, NBS 1982 (Table 94, read on the page): CaCl2 -795.8, .H2O -1109.2, .2H2O -1402.9, .4H2O -2009.6, .6H2O -2607.9 kJ/mol; CaCl2's S
  104.6 and Cp 72.59 J/mol/K (JANAF 104.602, 72.856).
- Rates, Kato, Hotta and Koga 2024 (doi 10.1039/D4CP00790E, Table 2, dry nitrogen, linear heating, 300 to 500 um grains): .2H2O to .H2O 72.5 kJ/mol, 1.16e8 /s;
  .H2O to CaCl2 81.5 kJ/mol, 1.06e9 /s; each with its own f(a), so first order with these is an approximation to be held against their curves.
- The line of .2H2O and .H2O at 12 mbar of steam, Eberbach and others 2025 (Cryst. Growth Des. 25, 5679), between: .H2O takes up water at 59 °C, stands for
  12 h at each of 61 to 67 °C; .2H2O gives up one water at 81 °C. So 60 to 81 °C.
- Not had: the lines as measured (Lannung 1936, doi 10.1002/zaac.19362280102; Pitzer and Oakes 1994, doi 10.1021/je00015a035). They replace what is estimated here.

## 3. The dihydrate's entropy is in the way

The tables make a hydrate's entropy from its solubility through the game's own activities. The dihydrate's comes out at 136 J/mol/K. CaCl2's own is 104.6, and a
crystal's water commonly adds about 40 (Latimer's rule of thumb; its source is to be read before it is used), so about 185 is expected; Stage 1196's estimator by volume says 216 +- 27.
It matters as soon as the salt can dry: with 136 the dihydrate and the dry salt would be in balance with 12 mbar of steam, a room's, near 20 °C,
so crystals on the bench would dry by themselves. With 185 to 195 that is at 59 to 69 °C.

So the two lower salts cannot only be added: the dihydrate's entropy comes first. Section 5 has its cause.

## 4. The monohydrate's heat does not fit the measured line

With NBS's -1109.2 the step .2H2O to .H2O takes 51.9 kJ. With 40 to 45 J/mol/K a water, its line at 12 mbar is then at -1 to 22 °C, not at the 60 to 81 °C that
was seen (section 2); no entropy near the usual brings it there. The sum of both steps, 123.4 kJ, does fit (59 to 69 °C, their mean). So the heat of the
monohydrate alone is in doubt, not the dihydrate's or the dry salt's. Sinke, Mossner and Curnutt (1985, J. Chem. Thermodyn. 17, 893; title and citation seen, not read)
measured the lower hydrates' heats of solution again and found a third-hydrate (Eberbach 2025 says so); NBS's table is of 1968. Until a newer
value is read, the monohydrate's heat is an estimate set within the bracket, and said to be one.

## 5. The cause of section 3: the water's activity in a very strong solution

The tetrahydrate and the dihydrate meet at 45.5 °C in a solution of 11.73 mol/kg. By the tables' own energies the water's activity there is 0.0055, as over air of 0.55 %
humidity. Put 0.12 to 0.22 there instead and the dihydrate's entropy is 188 to 198 J/mol/K, where section 3 expects it.

Calcium chloride's Pitzer terms (Pitzer and Mayorga 1973) are fitted to some 2.5 mol/kg (to be read again) and used here to 14. Their osmotic coefficient goes on rising: 3.4
at 7 mol/kg, 5.3 at 11.73, 6.2 at 14 (25 °C, by hand). Pitzer and Shi (1993, J. Solution Chem. 22, 99; the abstract, read at OSTI 6709122) find it constant, within
the uncertainty, from about 7 mol/kg to saturation, 25 to 100 °C. Held so, the water's activity at 11.73 mol/kg is about 0.12 at 25 °C by the same hand sum.

**The kernel's present hold is not this.** A pair `held` (Stage 563; GAME_SPEC §10) past an ionic strength of 10 is taken with the solvent made up toward the edge. The
ions' coefficients then stand still, and the water's own excess dies away as the share's seventh power: its osmotic coefficient goes toward 1, not on at 3.4. At 11.73
mol/kg that limit is a water activity of 0.53, against 0.12 with the coefficient constant and the 0.0055 of today: wrong the other way.

So a second form is needed: past its edge a pair's osmotic coefficient stays what it was there. By Gibbs and Duhem the ions' ln gamma then rises by (phi - 1) ln(m / m_edge),
so it is still one function of the amounts, and its derivatives (the slopes of Stage 1589 too) are exact. To be settled: a smooth edge; what a mixture does (the edge by ionic strength, as now);
a film drying, where m has no end and ln gamma rises only as a logarithm. Refitting the four numbers instead was thought of and is not taken: a polynomial in m fitted to 14 mol/kg runs away past it, as a film dries.

Then the three hydrates' entropies follow from their curves, and the drying steps go in.
What moves with it: every bench with more than 7 mol/kg of calcium chloride, its boiling point and how far it dries in air. Each is looked at.

## The law past the edge: its form (2027-01-02, in the kernel since)

With `H(n, p)` a pair's own excess (Pitzer's), `n` the solvent, `p` the salt, `n_edge` the solvent that puts it at its edge and
`n_eff = (n^8 + n_edge^8)^(1/8)` as `excess_of` has it:

    G_ex / RT = H(n_eff, p) + nu p (phi_edge - 1) ln(n_eff / n)

It is one function of the amounts, of the first degree in them, so Gibbs-Duhem and the second law hold as they do for `held`. Well past
the edge the osmotic coefficient is `phi_edge` and `ln gamma` rises by `(phi_edge - 1) ln(m / m_edge)`; well under it, it is the model's own. `held` is its
first term alone, and so ends at an osmotic coefficient of 1.

Calcium chloride at 25 C with the game's own numbers, its edge at 7 mol/kg (ionic strength 21), derivatives by differences:

| mol/kg | phi, the fit | phi, this | water's activity, the fit | this |
|---|---|---|---|---|
| 3 | 1.763 | 1.765 | 0.751 | 0.751 |
| 6 | 2.961 | 2.994 | 0.383 | 0.379 |
| 7 | 3.367 | 3.249 | 0.280 | 0.293 |
| 9 | 4.177 | 3.361 | 0.131 | 0.195 |
| 11.73 | 5.281 | 3.366 | 0.035 | 0.118 |
| 30 | 12.461 | 3.367 | 0.000 | 0.004 |

This shows the form does what Pitzer and Shi's abstract says, not that 3.37 is right: no measured activity past 7 mol/kg is at hand. Near the edge
it moves a solution by up to 3.5 % in phi (at 7 mol/kg), which reaches fits made through the game's activities. Open: a mixture's share of
the second term (by the pair's weight), `phi_edge` with temperature, and `slopes_of`'s second derivatives.

## In the kernel, and what it does to the hydrates (2027-01-02)

`test_excess_models.cpp`: six mixtures under, at and past the edge, a film, mixed salts and ethanol, at 25 and 67 C: the activities are one energy's, the slopes theirs,
within 1e-6. The game's osmotic coefficient is 3.35 at 9 mol/kg and 3.32 at 30; water's activity at 11.73 mol/kg 0.120.

The hydrates' entropies follow from their solubilities, as before, with nothing fitted to them anew (J/mol/K):

| | before | now | expected (section 3) |
|---|---|---|---|
| hexahydrate | 351.8 | 351.7 | |
| tetrahydrate | 251.8 | 266.1 | |
| dihydrate | 136 | 184.6 | 185 to 198 |

Where each step would stand under a room's 12 mbar, by heats and entropies at 25 C alone: 6 to 4 at 40.4 C, 4 to 2 at 59.7 C, 2 to the dry salt (NBS's) at 59.4 C. Over the dihydrate at 21 C
the dry salt's steam is 0.65 mbar, so its crystals no longer dry on a bench.

Open: the dihydrate is at the low end. Eberbach's bracket for 2 to 1 is 60 to 81 C, and the mean of both steps must not lie under the first, or the monohydrate would never stand. 59.4 is just under it. The
solubility curve's own error and the edge (from "about 7") move it by more than that; neither is turned to make it fit before the error is reckoned.

## The edge by a measured table (2027-01-02 12:30Z; takes the place of the numbers at 7 mol/kg above)

Staples and Nuttall (1977, J. Phys. Chem. Ref. Data 6, 385; NIST's reprint), Table 26, recommend the osmotic coefficient at 25 C to 10 mol/kg: it levels off at 3.16 to 3.18 from
8 mol/kg. Edges of 6, 6.25 and 6.5 mol/kg were tried against that table by hand sum (2.96, 3.06, 3.16 at the level); 7 gives 3.35. The edge is 6.5 mol/kg, ionic strength 19.5. It was
chosen by this table alone, before the hydrates were worked out with it. The game is within 2.5 % of the table from 1 to 10 mol/kg (the most, 1.9 %, at 6), and 3.14 at 11.73 mol/kg, 3.11 at 30;
water's activity at 11.73 is 0.137. The table's text is a scan's: 7 mol/kg is read as Table 27 repeats it (3.083, which agrees with Table 26's water activity of 0.3115; its phi
is scanned 3.0633), and 6.5 is left out, its scanned phi not fitting its neighbours.

| | entropy, J/(mol K), edge at 7 | edge at 6.5 | expected |
|---|---|---|---|
| hexahydrate | 351.7 | 352.4 | |
| tetrahydrate | 266.1 | 269.6 | |
| dihydrate | 184.6 | 190.6 | 185 to 198 |

Under 12 mbar, by heats and entropies at 25 C alone: 6 to 4 at 38.0 C, 4 to 2 at 57.4 C, 2 to the dry salt (NBS's) at 64.9 C. The steps are in order, and the last is inside Eberbach's
60 to 81 C for 2 to 1. Over the dihydrate at 21 C stand 0.45 mbar. The error stays as large as said above (1 kJ or 3 J/K moves a step about 2.7 C), and the table is for 25 C only: the
activity at 40 to 60 C rests on Pitzer and Shi's abstract.

## What was built, and the reported scene (2027-01-02 13:00Z)

- **Species** `calcium_chloride_monohydrate`, `calcium_chloride`; **reactions** the two losses (first order, Kato and Koga 2024's measured rates) and each salt's crystallization.
- **The monohydrate** is set as section 4 says: entropy 147.6 J/(mol K), halfway between its neighbours'; heat -1099.8 kJ/mol, so that it and the dihydrate stand together under 12 mbar at 62.5 C. The last water
  then goes at 67.4 C. The range that satisfies both (the first step at 60 C or over, the last one hotter) is some 5 C wide.
- **The scene** (`test_calcium_boiled_dry_1932.cpp`): 0.01 mol in 40 g of water, a silica dish, half a flame. It boils at 101 C, is dry in the eighth minute, 1.110 g of the dry salt, and is dry yet after 20 minutes' cooling.
- **Left out**: the dry salt takes no water back from damp air (one with a tenth of monohydrate takes 1 % more in an hour); a real one grows wet. A law for it is wanted for nickel's and copper's salts too.

## The second gate: the temperature terms at the same edge (2027-01-02 15:30Z; its numbers take the place of those above)

The gate found the dihydrate's solubility wrong, +40 % at 45.5 C and -28 % at 100 C (17 % allowed, `test_solubility.cpp`): only the 25 C terms had the pair's edge. Their slope and curve in T were still held at
ionic strength 10, 3.3 mol/kg, as every salt's, and the heat of dilution near saturation (11.7 to 14.2 mol/kg) was cut short by as much. I had run the excess's tests and the stage's own here, not the solubility's.
They go by the same formula at the same edge now. A sum apart from the kernel, by differences of G, gave the fault to within a point (+41.1, -27.6) and the mend 8.9 % at most; the kernel reads:

| % off the measured | | | | |
|---|---|---|---|---|
| hexahydrate | 0 C +2.6 | 10 C +1.1 | 20 C -2.6 | 25 C -5.1 |
| tetrahydrate | 30 C +4.5 | 35 C +1.3 | 40 C -1.5 | 45.5 C -7.7 |
| dihydrate | 45.5 C +8.2 | 60 C +1.3 | 80 C -4.6 | 100 C -6.5 |

Nothing was fitted to get them. The entropies from them: hexahydrate 351.6, tetrahydrate 271.8, dihydrate 205.6 J/(mol K); the last is over the 185 to 198 expected by a rule of thumb. Under 12 mbar, by the numbers at 25 C:
6 to 4 at 35.5 C, 4 to 2 at 46.4 C, both of the last waters at a mean of 79.4 C.

Eberbach's paper read again: under 12 mbar, 12 h at each temperature, the monohydrate is the stable one from 67 down to 61 C and the dihydrate forms at 59 C. So their balance is at about 60 C, and the 81 C at which
the first water left on heating (0.1 K/min) is the crystal's lag, not the line, as section 2 took it. The last water is gone at 110 C. The monohydrate is set by the first alone, at 60 C: entropy 155.1, halfway between
its neighbours', heat -1102.7 kJ/mol. The last water then stands at 99 C, under the 110 seen, which nothing set. With the temperature terms at 10 that step had come out at 67 C, far under what was seen.

Its cost where no calcium chloride is (2027-01-02 16:10Z): the flame test's step in `qualitative` at 100x came to 184.36 M instructions, over its limit of 184.34 (182.6 to 183.9 M in the stages before). The law looked
for a pair with an edge among every pair, at each asking; the table lists those once now, as it is made (`SolutionDef::edged_pairs`). 183.67 M, 0.996 of the limit; the values are the same to the last digit printed.
