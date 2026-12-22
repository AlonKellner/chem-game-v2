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
factor is `1 + (D_HA / D_H+) m_HA / m_H+`: for 0.105 M acetic acid 11.8. An ammonium salt carries its hydrogen ions as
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
| 731.2 | Every golden checked; the moved records made again, their readings listed | |
| 731.3 | Jones 1972 through Year1's run | |
| 731.4 | ASan, the commit gate | |
| 731.5 | The sign-off | |
