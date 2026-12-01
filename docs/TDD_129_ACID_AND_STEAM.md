# TDD 129: The acid at its temperature, steam in NIST's form (Stage 129)

## The request

The user, 2026-12-01, after Stage 128 (whose relative checks found the gaps): "Fix the two model gaps": sulfuric
acid against Staples (1981) above 1 mol/kg, and steam's diffusion in air against NIST TN 2279's fit above 420 K.

## What was found

- **The acid's gap was the test's.** `testing::settled` (native/tests/tables.hpp) took a state to its fast equilibria
  in an insulated cell. The acid put as its ions forms bisulfate, which absorbs 16 kJ/mol: 5 mol/kg settled 16 K cold,
  and at the colder K₂ further dissociated (its quotient read at 25 °C: 0.0148 for the data's 0.0103). Settled at
  25 °C, Pitzer, Roy and Silvester's parameters as published meet Staples' Table 42 (read from the scan,
  srd.nist.gov/jpcrdreprint/1.555648.pdf, p. 797) within 1.1 % in γ to 3 mol/kg and 3.2 % at 5, φ within 2 % to 5:
  Staples' own statement of that model ("φ within 0.006 up to m = 5"). A prototype (the same Pitzer sums, checked
  against the C++ to every digit at its speciation) with Pitzer's unsymmetrical mixing (Eθ) for HSO₄⁻ and SO₄²⁻
  came out worse (4.1 % at 5), and is left out.
- **Two surface laws had been fitted through the cold acid** (Stage 63): copper oxide's (Majima) and malachite's
  (Nicol). Fitted again through the acid at the temperature, the same way: Majima's half order between 0.2 and 0.8 M
  0.5049 in H⁺ (0.5027), 70.251 kJ/mol (70.22), 1.7211e8 (1.6937e8); Nicol's 0.65 between 0.1 and 0.2 M 0.6822
  (0.6812), 55.408 kJ/mol (55.372), 5.2755e7 (5.186e7). Each within 1e-4 of its source at the source's conditions
  (Majima's order had fallen 0.3 % off with the acid at its temperature).
- **Steam's diffusion.** A power of the temperature alone (1.87, the fit's local power at 298 K) left NIST's fit 1.35 %
  at 450 K and far more in a flame. The law takes NIST's own form, `D298 (T/298.15)^n exp(−B (1/T − 1/298.15))`, with
  an optional `inverse_t_k` (B) for a gas that has one (steam's 84.181 K, its n 1.620); the table's 0.254 cm²/s at
  298 K kept (0.58 % over the fit's own 0.2525, within NIST's 2–3 %). At a spirit flame's 2170 K steam diffuses 0.78
  of what it did, so the burner's plume (calibrated to 2196 K, Stage 124) is calibrated again: 0.000898 mol/s for
  0.000916 (its owner, chem-game-v2-67, agreed the method).

## Goldens

The two sessions' records move; what they measure barely does (`tools/land.py results`, before and after):
- the pressure session: every result as before; its digest moves from its second command (the room's evaporation);
- the demo: 43,444 adaptive steps for 43,659; the pentahydrate 10.057797 g for 10.057796; the submitted beaker's water
  26.693218 g for 26.690999 (2.2 mg less evaporated over 3.8 hours at 19.5 °C); nothing else.
- re-recorded with the user's approval; again on main's Stage 111 (its exchange order-independent), against main's
  record the same: the beaker's water 26.674920 g for 26.672781 (+2.1 mg), the air's N₂ and O₂ in the sixth digit,
  the simulated end a second later, the pentahydrate as main's; the burner's 2196 K held at 0.000898 mol/s.

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | Staples' Table 42 read; the model prototyped; the cause found (the test's insulated settle) | done |
| 2 | `settled` at its temperature; the acid's claim stated as it holds | done |
| 3 | the oxide's and malachite's laws fitted again | done |
| 4 | steam in NIST's form; the burner's plume calibrated again | done |
| 5 | goldens: the evidence, the user's approval, re-recorded (and on Stage 111) | done |
| 6 | signed off by the user, 2026-12-01: "Approved, land and proceed" | done |

## Open

- None. (Stage 111 landed first; on it the burner's calibration held: 2196.03 K at 0.000898 mol/s.)
