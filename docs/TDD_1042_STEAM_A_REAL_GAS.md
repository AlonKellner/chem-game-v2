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

## The scope widened (the inbox, 2026-12-23, after the first gate)

The first gate failed T1 (a transform left a cell with less entropy, 2.46e-8 J/K, the pressure session) and T2 (1.9e114
J/K, `study flow`: B(T) read near nought kelvin). The first is structural: with B(T) in G and not in H and S, the solve's
rest (equal potentials at the temperature its energy gives) is not the model's own entropy's maximum at fixed H, by
n p (B/T^2 - B'/T) times its temperature's step. No tolerance mends it. And the Lewis rule (each gas's own B at the whole
pressure) is wrong for a dilute vapour: steam in air at 20 C would take ln phi = -0.054, its pressure over water 5.6 % high
(the real enhancement is about 0.4 %). The inbox's answer, both in this stage:

1. The residual enthalpy and entropy from the same B(T) as G, every gas's enthalpy first folded into one function. T1
   holds exactly, never by a tolerance.
2. The second virial mixture rule: ln phi_i = (2 sum_j y_j B_ij - B_mix) p / R T, B_mix = sum y_i y_j B_ij, with a
   cross term B_ij not known taken as nought (the other gases ideal). Pure steam reads as before.

## Limits, set before the run

- (the widened scope, written before its numbers) T1 and T2 hold exactly, as they are.
- Water's latent heat at 100.00 C and 101.325 kPa within 0.05 kJ/mol of 40.65 kJ/mol (the steam tables' 2256.4
  kJ/kg, IAPWS-95, times 18.015 g/mol).
- Pure water still boils within 0.05 K of 100.00 C at 101.325 kPa.
- Steam over water in air at 20 C: its partial pressure's rise over the pure vapour's, told (the simplification, listed:
  about +0.25 % against the real enhancement factor's +0.4 %).

- Steam's `B` at 325, 375, 400, 500 and 1000 K within 0.005 cm³/mol of Harvey and Lemmon's Table 5 (their two decimals).
- Pure water boils within 0.05 K of 100.00 °C at 101.325 kPa. At 47 kPa (79.86 °C) and 200 kPa (120.21 °C) the same 0.05 K
  is asked; a miss is listed known-wrong with its reason.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | the row, its reader, `second_virial`, the fugacity in the activity, the saturation and the forming test | done |
| 2 | the gate tests: Table 5, the boiling point | running |
| 3 | records made again (every experiment with steam in it moves) | |

## Found

- The first gate test bisected the boiling point to the solve's last bit, and its solve failed at 373.1672036 K and
  101.325 kPa, within 3e-6 K of the solve's own boiling point (100.017 °C): the steam there is a few thousand quanta, and
  the rounds move tens of quanta a round (the temperature's step 1e-11 K), so no round comes to rest ("no rest in 64
  rounds of the same phases"). It is the solve's floor at an exact phase boundary, not the virial term's (the rounds there move noise;
  the ideal gas's boundary was not probed this finely before). The gate asks its limit on either side (99.95 and 100.05 °C), and the
  bisection that tells the other pressures stops at 0.005 K.

## Open

- **The solve at a phase boundary's last microkelvin** (found above): a cell held within a few microkelvin of its own
  boiling point can fail to rest. Not seen in a record; a candidate for the solve's rest test (a move under the
  quanta its energy's rounding can carry).

- **The enthalpy's residual term** (the inbox's follow-up stage): steam's enthalpy keeps no `(B − T dB/dT) p`, so its
  latent heat at 100 °C is 40.87 kJ/mol against the real 40.65 (0.5 %), and its G and H are inconsistent by that term.
  First the 34 places that each compute a gas's enthalpy from `hf + cp` fold into one function, then the term is added
  there once. Claimed after 838.
