# Stage 1112: three validation cases run on Stage 827's species

Three validation cases stood as species gaps; Stage 827 put their species in the engine (inbox question 985: run them).
No behaviour of the lab, no picture and no record moves. No engine value, reaction or species is changed.

## 1. The setups

Written from each case's entry in `docs/evaluation/cases.json` (the paper's procedure as read there). Nothing was run
before the freeze; no amount or time was chosen toward a result. Where the paper gives none, a round value was taken.

| Case | From the paper | Taken where it gives none |
|---|---|---|
| lead-chloride-solubility-25c (Lichty 1903) | excess precipitated PbCl2 in water, closed vessel, 25 C | 100 g of water, 5 g of PbCl2, stoppered flask, stirred 4 h |
| silver-iodate-both-sides-25c (Hill and Simmons 1909) | excess AgIO3 in water and in HNO3 of 0.125 to 1.00 mol/L, 25 C, stirred one or two days, from both sides | about 100 mL each with 1 g, stoppered, 24 h; "above" starts at 45 C and cools as it is stirred (the paper's supersaturation: "by warming, presumably") |
| saturated-hydrogen-tartrate-ph-25c (Bates et al. 1951) | excess KHC4H4O6 shaken with water at 25 C for about 2 h, then the pH read | 100 g of water, 3 g, stoppered flask, stirred 2 h |

Departures: no thermostat (a room at 25 C); the tartrate is read over its solid, not filtered; the acids' water and
HNO3 are 100 mL at handbook densities.

Readings. PbCl2: the salt gone from the weighed 5 g, per kg of water. AgIO3: the iodate in the water, per litre
(997.05 g of water), each side against its own value; the acid vessels are read and **not scored** (cases.json states a
U95 for the water value alone; chosen before the run). Tartrate: the liquid's pH.

U_c: the room and the vessel at 24.95 and 25.05 C. Baselines, written before the run: PbCl2 from Ksp 1.70e-5, no
complexes; AgIO3 the square root of Ksp 3.17e-8; tartrate (2.98 + 4.34) / 2.

## 2. The freeze

`evaluate.py freeze CASE --setup WHY` on GitHub's runners
(https://github.com/AlonKellner/chem-game-v2/actions/runs/51509708446), committed (c44f265b51) before the score: lead
chloride 848256fabae1, silver iodate 032480c3bc52, tartrate 0dbaf966bdc9. A tooling change for it: `--setup` asked for
the case's score before the mend, and a gap has none; it no longer asks where the frozen run was the gap alone
(`tools/evaluate.py`, its case in `tools/test_evaluate.py`). In that first run `test_evaluate.py` failed at its last
check alone (the published runs, not yet frozen); `evaluate.py check` after: 36 runs, 0 refused.

## 3. The score, once

https://github.com/AlonKellner/chem-game-v2/actions/runs/51510540128 (the same run replays each frozen session with
`chem_tool converge` to print every reading, the acid's among them).

| Case | Reading | Engine | Measured | U95 | U_c | E | Baseline's E |
|---|---|---|---|---|---|---|---|
| PbCl2 | mol/kg | 0.039500 | 0.03899 | 0.0006 | 0.00004 | +0.85, reproduced | -37.89 |
| AgIO3, from below | mmol/L | 0.17969 | 0.17682 | 0.005 | 0.0003 | +0.57 | |
| AgIO3, from above | mmol/L | 0.17984 | 0.17894 | 0.005 | 0.0003 | +0.18 (the case +0.42, reproduced) | +0.21 |
| tartrate | pH | 3.528 | 3.555 | 0.02 | 0.0002 | -1.34, not reproduced | +5.25 |

No half-step fault. The stirrer warmed each water by 0.02 to 0.11 K, too little to move a result. The "above" water held
twice the iodate at 45 C and came down to the "below" value, so both sides were approached. All three lie within Stage
827's tested temperatures and, for PbCl2, in water.

Silver iodate in nitric acid, not scored (g/L; engine from below and above, the paper's from below and above):

| HNO3, mol/L | Engine | Measured | Engine against measured |
|---|---|---|---|
| 0.125 | 0.0702, 0.0702 | 0.0852, 0.0876 | -18 %, -20 % |
| 0.250 | 0.0783, 0.0785 | 0.1084, 0.1065 | -28 %, -26 % |
| 0.500 | 0.0898, 0.0898 | 0.1394, 0.1433 | -36 %, -37 % |
| 1.00 | 0.1067, 0.1072 | 0.2065, 0.2069 | -48 %, -48 % |

## 4. For the user

- **§3 exclusion**: lead chloride and silver iodate are held by Stage 827's gate already (`docs/evaluation/VALIDATION.md`).
- **The acid values unscored**: scored with any U95 near the water's 2.7 %, the silver iodate case would not be reproduced.

## 5. Phases

| # | Phase | State |
|---|-------|-------|
| 1 | The three runs written and frozen | done |
| 2 | Scored once; `docs/evaluation/VALIDATION.md` | done |
| 3 | Sign-off | |
