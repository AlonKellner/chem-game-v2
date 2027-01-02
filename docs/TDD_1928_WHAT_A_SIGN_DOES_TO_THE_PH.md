# TDD 1928: what a reaction sign does to the pH

The fourth number of Stage 1923's set, for Screen's rows of the reactions.

## The rule

Chalk takes up H+, but how far that moves the pH depends on what else can give H+ back. The equilibria among the dissolved species
conserve sums C of them (`chem/components.hpp`). Near equilibrium each species follows its sums' potentials l at its ideal slope,
`dn_i = n_i sum_c C_ci dl_c`, and `sum_i C_ci dn_i` is what the sign added to sum c. That is one small symmetric system a vessel, solved
once for H+ less water; each sign is then a weighted sum of its changes. The amounts are the cell's speciation in real numbers: in lye the free
H+ is under a quantum.

Nothing is special-cased. A sign that is one of those equilibria (neutralisation, an acid giving up its H+) adds nothing to any sum, so it
moves nothing. Screen chose this over an arrow on neutralisation that would follow the pour (2027-01-02).

## What it leaves out

- The activity coefficients' own change: 6.5 % in 0.1 mol/kg hydrochloric acid, the worst measured.
- In a sealed vessel the speciation is its whole amounts; a strong base's H+ is then taken as a millionth of a quantum, which only its
  potential uses.

## Tests

`test_buffering_1928.cpp`: a pinch of hydrochloric acid put in the cell, its equilibrium solved again by the kernel and its pH read, against what this says:

| solution | kernel | told |
|---|---|---|
| 0.1 mol/kg hydrochloric acid | -4.08e-4 | -4.34e-4 |
| 0.1 mol/kg lye | -4.40e-4 | -4.34e-4 |
| acetate buffer, pH 4.69 | -1.7352e-3 | -1.7354e-3 |
| bicarbonate, pH 8.10 (a tenth of the pinch) | -1.646e-3 | -1.650e-3 |

Neutralisation and an acid's own dissociation move less than a millionth of what the same acid does alone; no water, no number.
`test_sign_effects_1923.cpp`: chalk in acid, against 2 r / (n ln 10) by hand with the H+ in the beaker, within a tenth.
