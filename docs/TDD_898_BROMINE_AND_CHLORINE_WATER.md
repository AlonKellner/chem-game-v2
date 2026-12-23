# TDD 898: bromine and chlorine water, and a halogen that displaces another

**Draft: the design and its checks, written before any of it is built.**

## 1. What it adds

- Dissolved Cl2 and Br2, each in balance with its gas (and bromine's liquid); HOCl, OCl-, HOBr, OBr-; Br3- (Cl3- if its enthalpy is found).
- Hydrolysis: X2 + H2O = HOX + H+ + X-. Displacement: Cl2 + 2 Br- = Br2 + 2 Cl-; Cl2 + 2 I- and Br2 + 2 I- alike, to iodine.
- Their colours, from measured spectra.

## 2. Its sources

The NBS tables (Wagman and others 1982, pp. 2-38, 2-47 to 2-51) for every species' enthalpy and entropy: one set, so every constant follows from it and none
is entered beside it. Displacement and hydrolysis are far faster than a step at bench strengths (Cl2 + Br- 7.7e9, Br2 + I- 6.85e5 1/(M s)); hydrolysis of
chlorine takes a few hundredths of a second: all as fast equilibria.

Published constants that differ from the set (told, none taken by its fit): chlorine's hydrolysis at zero ionic strength 3.94e-4 (Connick and Chia 1959)
against the set's 4.6e-4; bromine's 3.5e-9 (Beckwith 1996) against 6.2e-9.

## 3. The checks, their limits set here, before any is run

| Check | Source | Limit |
|---|---|---|
| Total chlorine dissolved under 1 atm, 10 to 60 C | IUPAC series 12 (1983), p. 333, recommended, +-2 % | 10 % |
| The same, measured, 15 to 25 C | Whitney and Vivian 1941, there pp. 342-343 | 10 % |
| Bromine in water at saturation, 25 C | Seidell 1919, p. 159, 34 g/L; Bray and Connolly 1910, 0.21 mol/L | 10 % |
| Bromine in KBr, 0.01 to 1 mol/L, 25 C | Seidell 1919, p. 159 | 15 % |

The set may rest partly on the older of these: how independent they are is not known. A check that misses is written known wrong.
