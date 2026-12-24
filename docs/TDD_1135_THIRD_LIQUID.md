# TDD 1135: a trace of a third liquid moves nothing by more than a trace

Found by Pack in Stage 693, read by Watch, 2026-12-24 (the ledger's reported:1798095589).

## 1. The flaw

Salts in a mixture of liquids take Born's term at the mixture's dielectric constant (Stage 130). Ethanol and water's was read from its measured table **only where the two were alone**. With any
third liquid, however little, it was the liquids' mole-fraction mean, up to 11.9 higher (at x(ethanol) 0.4). The equilibrium solver starts each absent species at 1e-9 of a quantum, so it could
meet a third liquid that is not there and leave the table, where the affinity asked of the same cell stayed on it. One quantum of acetone in 1e12 of water and ethanol, 0.02 mol of sodium
chloride in a mole of them, moved ln a by as much as (the test's first run, before the mend):

| x(ethanol) | water | ethanol | Na+ | Cl- |
|---|---|---|---|---|
| 0.05 | 0.0050 | -0.0952 | -0.1582 | -0.0682 |
| 0.1 | 0.0124 | -0.1120 | -0.3539 | -0.1525 |

## 2. The mend

One formula for any number of liquids, no case of its own for two: the mole-fraction mean, and each measured pair's deviation from its own two's mean, at the pair's own fraction, times the square
of the pair's share of the liquids (Kohler's rule [@kohler1960ternary], read in [@djordjevic2013ternary]). Two liquids alone have a share of 1 and read the table. The table's ends are the pure
liquids' own values, so it is continuous there too. Its slopes, which carry each liquid's part of Born's term, are the formula's own derivative. No number is added or fitted.

**What it is not**: a measured dielectric constant of three liquids. No measurement of water, ethanol and a third was found that could be read, and the review that gives the rule reports it far
outside the uncertainty of measured permittivities of organic mixtures. It is the simplest continuous form that keeps the measured pair (`third_liquid_dielectric` in GAME_SPEC §20).

## 3. Tests

- `invariant: a trace of a third liquid leaves a salted mixture's activities as they were`: one quantum of acetone, five mixtures, each ln a within 1e-9. It failed before the mend.
- `invariant: salt in three liquids keeps Gibbs and Duhem`: sum n d ln a = 0 to 1e-5 of its terms, so the slopes are the formula's own.
- Stage 130's, unchanged: the measured table read back, the salts' solubilities, two liquids' Gibbs and Duhem.

## 4. What it moves

Eight experiments hold ethanol or acetone; their records were made again on GitHub's runners (113,487 readings of 101 experiments compared with main's). One moves beyond its instruments:
**`ammine`**, 540 readings. The other seven move by 0.13 of a resolution at most (`alum`), five of them by none that can be told.

The flaw was in that experiment for all to see since Stage 256 (2026-12-07), which set a bottle of acetone on its bench. Some of its vapour reaches the beaker: 9.4e-8 g of acetone when the 20 mL
of ethanol goes in (step 7), beside 16.3 g of ethanol and 21.0 g of water. That was a third liquid, so the whole beaker left the measured curve, and the salt stood in a solvent that the mean makes
more like water than it is.

| `ammine` | Before Stage 256 | Main | This stage |
|---|---|---|---|
| Crystals in the beaker, step 9, g | | 1.937 | 2.372 |
| Copper ammine left dissolved there, g | | 0.271 | 0.044 |
| The salt collected, g | 2.440 | 1.860 | 2.366 |
| The percent yield | 99.19 | 75.61 | 96.16 |
| Copper in the salt, % | | 25.86 | 25.86 |
| Copper in the flask, mol/L | | 0.011248 | 0.011249 |

The yield's record fell from 99.186 to 79.196 with Stage 256 and to 75.6 since. Stage 256 set the fall down to the recipe it changed (its §2d) and found it in reach of the teaching labs' 76 to
96 %. This stage changes one function and the yield is 96.16, so the acetone's trace was what held it at 75.6; what the recipe itself moved was not measured apart.

## 5. Is 96 % nearer the sources than 75.6 %? They do not say

Asked by Watch. The preparations found with a yield, beside the lab's (all volumes together, what the salt can stay dissolved in, per gram of copper sulfate's pentahydrate):

| Source | Pentahydrate, g | Ammonia + water + ethanol, mL | mL a gram | Ethanol, share of the volumes | Yield |
|---|---|---|---|---|---|
| Biltz and Hall 1909, §126 | 50 | 75 + 50 + 75 | 4.0 | 0.38 | "almost quantitative", said, not measured |
| Gluon's blog | 25 | 40 + 25 + 38 | 4.1 | 0.37 | 76 %, measured, one preparation |
| ChemistryStudent, Edexcel's practical | 1.5 | 2 + 4 + 6 | 8.0 | 0.50 | 81 %, a worked example's figures |
| IGNOU's manual | not read | not read | | | 96 %, seen in a search's result alone |
| Uttarakhand Open University, the lab's own recipe but its ammonia | 2.5 | 5 + 10 + 20 | 14 | 0.57 | left blank |
| **The lab** | 2.5 | 10 + 10 + 20 | 16 | 0.50 | 75.6 % on main, 96.2 % here |

- **No yield was found for the lab's own recipe.** It has twice to four times the liquor a gram, which leaves more of the salt in solution; it has more ethanol than two of them, which leaves less. The two do not
  cancel to anything known: no solubility of the salt in water, ammonia and ethanol was found.
- The lab loses nothing to a spatula, a filter paper or a beaker's wall, so its yield should stand at or above a careful preparation's of the same recipe. That favours the higher figure, and is no measurement.
- What decides for this stage is not the yield. Main's figure came from 0.09 ug of acetone's vapour moving the liquor 9.8 units of dielectric constant off its measured curve (67.2 for 57.4, at the beaker's x(ethanol) 0.233), and no yield makes that right.
- The salt's fall in ethanol stays Born's prediction from one solubility in water (docs/DATA_SOURCES.md, "Alum and the copper-ammonia salt"): weak, as it was.

**The settlings' corpus** (`native/tests/data/corpus/settled.jsonl`, Stage 149): 50 of its 1,534 kept settlings leave another state, 48 of `ammine`'s and 2 of `alum`'s; each line's outcome is made again from the same cell, as Stages 539's and 850's were. `ammine`'s cells hold water, ethanol and acetone: the most of any species is 0.15 mmol of dissolved ammonia (0.8 %). `alum`'s two hold two liquids, where the formula is the same curve: one takes 30 rounds for 28, one ends 194 quanta of water apart in 1.6e12. The other 1,484 are the same to the quantum.
