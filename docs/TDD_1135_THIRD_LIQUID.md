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
