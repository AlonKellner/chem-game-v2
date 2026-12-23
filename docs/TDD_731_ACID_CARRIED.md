# TDD 731: a weak acid's hydrogen ions carried to a metal as the acid

T-PUZ-5's first stage (A1; the inbox on the user's behalf, 2026-12-22, question 239 A: two general stages, no fitting;
A2 the mixed potential after it). Year1's evaluation (`docs/evaluation/`, Stage 707) found magnesium in 0.105 M acetic
acid twelve times slow: 5.3 mL of hydrogen in ten minutes where Jones (1972, Royal Holloway thesis, Table 33, 300
r.p.m.) measured 62.3 (U95 8).

## 1. Why

The surface law (GAME_SPEC §7) carried a metal's acid to it as its free hydrogen ions alone. In 0.105 M acetic acid
those are 1.4 mM; the rest of the acid, 0.104 M, crosses the film undissociated and gives its hydrogen ion up where the
metal has used the free ones. Transport set the rate (the surface's step is far faster), so the rate was the free
ions' alone.

## 2. The law: Stage 563's, widened

Stage 563 carried iodine as triiodide by Olander's film (1960): each side of the film at the fast binding's
equilibrium, the bound's difference crossing by its own diffusion. Its gap is multiplied by
`1 + (D_bound / D) · L K / ((1 + K c)(1 + K c_eq))`. It was held to a molecule that dissolves whole. Stage 731 holds it
to any species carried alone on its side of the film (`fellows == 1`, charged too), wherever a fast equilibrium binds it
one to one with none of the reaction's other species. For a hydrogen ion used at a metal (`c_eq` about nought) the
factor is `1 + (D_HA / D_H+) m_HA / m_H+`: for 0.105 M acetic acid 11.8.

**K as the cell holds it.** The binding's constant is the cell's own `m_bound / (m_binds m_carried)`: its fast
equilibrium is settled with every activity, and that ratio is what each side of the film is at. The ideal constant (from
the Gibbs energies alone, as Stage 563 took it) is used only where one of the three is absent. For a charged pair the
ideal one is far off: hydrogen sulfate's is some twenty times the cell's in copper_cycle's 0.42 mol/kg sulfate, and
with it magnesium dissolved in the acid thirteen times as fast where the cell's ratio gives 1.8: copper_cycle's
magnesium was used up by the acid before the copper was all put out (0.0136 g of copper ion left; 0.0008 with the
cell's ratio, as before Stage 731). Iodine's triiodide, Stage 563's own, is a pair of like charge: its ratio is near
its ideal constant. An ammonium salt carries its hydrogen ions as
ammonium the same way; a strong acid's are bound by nothing, as before. No number is new: every D and K is the
table's.

## 3. Tests

- `a weak acid brings its hydrogen ions to a dissolving metal undissociated ... (Stage 731)` (`test_displacement.cpp`):
  magnesium in 0.105 M acetic acid, its transport with the cell's fast equilibria over that without them, 11.83
  against Olander's 11.82 (within 1 %), between 10 and 14; the surface's step unchanged; in hydrochloric acid the same
  to a part in a million.
- Jones 1972 through Year1's run (`tools/evaluate.py`, once Stage 707 is on main): the hydrogen in ten minutes.
- Every golden on the runners; chem_tests under ASan.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 731.1 | The law and its kernel test | Done |
| 731.2 | Every golden checked; demo, quota (its pace floor: 204 steps at 100x) and copper_cycle made again, their readings listed; the demo session; copper_cycle's shares pending | Done |
| 731.3 | Jones 1972 through Year1's run | |
| 731.4 | ASan, the commit gate | |
| 731.5 | The sign-off: the user's (request 303, "Approved, proceed with the recommendation"; quota's slower floor taken) | Done |

## 5. For Puzzle: the iron and sand puzzles (T-PUZ-4, T-PUZ-5)

The inbox (2026-12-22): Puzzle builds both puzzles on what the measured metals do.

- Pure iron in hydrochloric acid at 25 C corrodes at 0.5, 2.3, 9 and 20 A/m² at 1, 3, 4.8 and 6 M (McCafferty and
  Hackerman 1972, J. Electrochem. Soc. 119, 999: their corrosion currents). So 10 µm iron dust (0.076 m²/g) in 1 M acid
  dissolves at some 0.04 g an hour a gram: a day or more for a gram, fizzing visibly from the start, never "fizzing
  away within minutes". Stronger acid (6 M: some 40 times), warmth and finer dust speed it. The game's iron follows
  this once T-PUZ-5's second stage (A2, the mixed potential) lands; before it, Diki 2021's mild steel, some nine
  times as fast.
- Magnesium in acid is as fast as transport brings the acid (Roald 1950), and in a weak acid as its undissociated acid
  brings it too (this stage).
- Sand: Stage 727, `quartz` (white, inert, 2.65 g/cm³; a jar in the cabinet).

- Made again on main of 2026-12-23 (after 675's water and air properties were queued): ammine moved again, 4493 readings, 23 beyond resolution, the most by 7.39 (land first, approve after: `make approvals`); activity_series, fizz, molar_volume, precipitate, rate, rates and separate within resolution; times.json one row a second faster.
