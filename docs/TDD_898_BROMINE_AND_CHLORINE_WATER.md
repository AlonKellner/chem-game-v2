# TDD 898: bromine and chlorine water, and a halogen that displaces another

**Draft: the design and its checks, written before any of it is built.**

## 1. What it adds

- Dissolved Cl2 and Br2, each in balance with its gas (and bromine's liquid); HOCl, OCl-, HOBr, OBr-; Br3- (Cl3- if its enthalpy is found).
- Hydrolysis: X2 + H2O = HOX + H+ + X-. Displacement: Cl2 + 2 Br- = Br2 + 2 Cl-; Cl2 + 2 I- and Br2 + 2 I- alike, to iodine.
- HOCl + 2 I- + H+ = I2 + Cl- + H2O, by itself: through Cl2 alone, of which water that is not acid holds next to none, the last of the
  acid went a quantum at a time. Fast: it was measured by pulsed accelerated flow (Nagy 1988, Purdue, abstract; its constant not read).
  The two iodide rows by chlorine came after the first gate: Year1's bench found chlorine water leaving iodide alone.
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

## 4. Its scope, narrowed before any check was run

- **No liquid bromine here**: a liquid needs its surface, its boiling and its mixing with every other liquid; a stage of its own. Bromine water, its vapour and
  the solutions need none. So bromine alone in water at saturation is not checked here (the liquid's stage does); the KBr row is, as the
  dissolved bromine at each strength over that in water, free Br2 held at water's own 34 g/L (its molality, not its activity), the same limit.
- Heat capacities and volumes of the ions and HOX: OBIGT (Shock and Helgeson 1988; Shock and others 1997), fetched 2026-12-23. Cl2(aq): its heat capacity alone
  is there, its volume 0 a placeholder, not used. Br2(aq) is not in it: both to be estimated, and said.
- From the NBS set at 25 C by hand: Cl2's Henry constant 0.059 mol/kg/bar, its hydrolysis 4.9e-4; Br2's 0.73 and 6.5e-9; Br3- 17; HOCl pKa 7.64;
  HOBr 8.53. (By its enthalpies and entropies, as the game takes them; by its Gibbs energies 4.6e-4, 6.2e-9, 7.55 and 8.58.)

## 5. What came out, the first run (2026-12-23; nothing moved after it)

- **Chlorine: all nine points inside 10 %**: ours over IUPAC's 0.96, 1.00, 1.02, 1.05, 1.05, 1.04 from 10 to 60 C; over Whitney and Vivian's 0.97, 0.99, 1.03.
- **Bromine in KBr: two of six miss 15 %, both too little**: 1.01, 0.99, 0.95, 0.89, 0.83 (missed), 0.77 (missed) at 0.01, 0.05, 0.1, 0.2, 0.5 and 1 mol/L.

### With pentabromide

Br5- stands on the same page of the NBS tables (2-50) and had been left out; put in as printed, nothing tuned. **This comparison is not blind**: it went in
after the misses above were seen. The check now compares a litre of solution with a litre of solution (before, ours was to a kilogram of water: by up to 1 %).

| KBr, mol/L | 0.01 | 0.05 | 0.1 | 0.2 | 0.5 | 1 |
|---|---|---|---|---|---|---|
| Ours over measured, first run | 1.01 | 0.99 | 0.95 | 0.89 | 0.83 | 0.77 |
| with Br5-, by the litre | 1.03 | 1.03 | 1.01 | 0.98 | 0.97 | 0.92 |

| Phase | State |
|---|---|
| The rows, their sources, the checks | done |
| Reach on the experiments (none holds a halogen but iodine), the gate | to do |
| Benches that show it (the displacement series) | another stage |
