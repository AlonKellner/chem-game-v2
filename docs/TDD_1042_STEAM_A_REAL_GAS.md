# Stage 1042: steam a real gas, so water boils at 100.00 °C at one atmosphere

The inbox, 2026-12-23 (q882 A, q883 A): Stage 838 (a vessel's gas a cell of its own) showed that the kernel boiled pure
water at 100.44 °C at 101.325 kPa. On main an open vessel's top holds air, so its steam is dilute and water read 100.02 °C;
with the gas in its own cell, a liquid layer boils in pure steam and read 100.47 °C (a 1 mol/kg salt solution 101.43 °C),
so `boiling_point`'s steps passed early and its report found no plateau.

Worked out first (q883): the cause is not the constant heat capacities. With NIST's Shomate rows for water and steam the
boiling point moves only from 100.436 to 100.424 °C. It is steam's non-ideality: at 100 °C and 1 atm its fugacity is
about 1.5 % under its pressure. Steam's second virial coefficient gives 100.017 °C at 1 atm, 79.80 °C at 47 kPa (steam
tables 79.86) and 120.30 °C at 200 kPa (120.21).

## What

- A gas's `virial` (`data/species.json`): `B(T) / (1 dm³/mol) = Σ a_i (T / 100 K)^b_i`, up to four terms, carried by the
  table reader and the generated table into `SpeciesDef::virial_a`, `virial_b`; `chem::second_virial(def, T)` (m³/mol).
- Its fugacity coefficient, `ln φ = B p / (R T)`, the Lewis rule in a mixture, in:
  - a gas's activity (`log_activity`), wherever its mixture's temperature is known (`Mix::gas_kelvin`): the solve, the
    affinities, the entropy;
  - a vapour's saturation fraction (`saturation_fraction`), by the gas's `B p` in its standard part;
  - whether a gas the cell does not hold would form (the solve's test of the gases that could be there).
- Steam's row: Harvey and Lemmon 2004 (Eq. 6, Table 4), cited in `data/sources.json` and `docs/DATA_SOURCES.md` ("Steam
  as a real gas").

## Limits, set before the run

- Steam's `B` at 325, 375, 400, 500 and 1000 K within 0.005 cm³/mol of Harvey and Lemmon's Table 5 (their two decimals).
- Pure water boils within 0.05 K of 100.00 °C at 101.325 kPa. At 47 kPa (79.86 °C) and 200 kPa (120.21 °C) the same 0.05 K
  is asked; a miss is listed known-wrong with its reason.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | the row, its reader, `second_virial`, the fugacity in the activity, the saturation and the forming test | done |
| 2 | the gate tests: Table 5, the boiling point | running |
| 3 | records made again (every experiment with steam in it moves) | |

## Open

- **The enthalpy's residual term** (the inbox's follow-up stage): steam's enthalpy keeps no `(B − T dB/dT) p`, so its
  latent heat at 100 °C is 40.87 kJ/mol against the real 40.65 (0.5 %), and its G and H are inconsistent by that term.
  First the 34 places that each compute a gas's enthalpy from `hf + cp` fold into one function, then the term is added
  there once. Claimed after 838.
