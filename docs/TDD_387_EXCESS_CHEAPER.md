# TDD 387: each excess cheaper (Stage 387)

Stage 383 kept a whole mixture's excess for a cell asked again within a step. Every other evaluation still pays the
whole of Pitzer's model with Stage 341's layers: an affinity probe, a surface's Newton steps, the solve's subsets.
This stage makes that cost per evaluation smaller. The user approved it on 2026-12-10, when 383 was signed off: "I
approve of your recommended idea", that is, a cheaper pass, with the bits moving within resolution and the golden
records made again.

**Behaviour:** the bits move, within resolution everywhere except two places, both knife edges that a 1e-14 change
tips (§4): alum's golden record, and the debug test's supersaturated copper sulfate flask. The user decided both
(2026-12-10): alum's record made again; the debug test's flask at 0.2 mol, the solver's two openings a later stage.

## 1. Where an excess's time went

A Time Profiler trace of `chem_tool pace solubility`, attached for 20 s to 383's build, line by line:

- `excess_pass` alone held about 27 % of the samples, `pow` about 2 %.
- E-θ's integral J (`mixing_j`, Harvie's 21-term Chebyshev series in z = 4 x^0.2 − 2, or (40 x^−0.1 − 22) / 9 above
  x = 1) was most of `excess_pass`'s own time:
  - each pass evaluates it at three charge products (z_i z_j, z_i², z_j²);
  - each evaluation is a power and two chains of 21 dependent multiply-adds. Few instructions, many cycles.
- The demo's passes (counted once by hand): 71 a step. Each loops over 71 of the table's particles on average, of
  which 6 are present, in 2.3 layers.

## 2. The changes

### J from a table (`thermo.cpp`: `mixing_j_series`, `j_table`, `mixing_j_table`, `mixing_j_at`)

- J's series apart from x / 4 − 1, T(y), is kept in a table in y = ln x:
  - nodes every 1/32 from x = e^−10 to e^6 (513 nodes);
  - each node holds T and its first five derivatives in y.
- The derivatives are the series' own:
  - Clenshaw's recurrence differentiated in z: b_k^(m) = m b_k+1^(m−1) + z b_k+1^(m) − b_k+2^(m);
  - then the chain rule in y. With w = dz/dy and dw/dy = k w (k is 0.2 below x = 1, −0.1 above),
    dⁿT/dyⁿ = Σ_m c_nm k^(n−m) T^(m)(z) w^m, where c_n+1,m = c_n,m−1 + m c_n,m (Stirling's numbers of the second kind).
- The two fits meet at x = 1. The node there is kept for each fit, so a cell always uses the fit it lies in. At
  x = 1 itself the lower fit is used, as the series does.
- A read is quintic Hermite interpolation:
  - T from T, T′, T″ at both ends of its cell; T′ from T′, T″, T‴;
  - for the slope and curve layers, T″ and T‴ in the same way.
- A pass takes one log, ln x_one = ln(6 A_φ √I). Each product's y is that plus ln(z_i z_j), from a small table of
  logs. Past the table's range, the series is evaluated directly.
- Built once, at first use (a function-local static): 513 evaluations of the series.

### The layers analytic

- E-θ's slope and curve in A_φ come from x J′, x² J″ and x³ J‴ in closed form. Until now they were central
  differences at A_φ (1 ± 1e-3): two more evaluations of the series per product.
- With S the sum over products c J, dS/dA = Σ c x J′ / A and d²S/dA² = Σ c x² J″ / A². E_I's sum of x J′ gives
  Σ c (x J′ + x² J″) / A and Σ c (2 x² J″ + x³ J‴) / A².
- x² J″ = D2 − D1 and x³ J‴ = D3 − 3 D2 + 2 D1, where Dn is J's n-th derivative in ln x. The x / 4 terms cancel.

### A pass over the particles present

- `excess_pass` sums and differentiates only the particles with an amount.
- An absent particle adds nought to every sum, and no pair, triple or E-θ term reaches it. Its ln γ is a function of
  its charge alone: 0 + dF/dI z²/2 + dF/dZ |z|. That is worked out once per charge (−4 to 4) and written to each
  absent particle.
- The same expressions in the same order, so the same bits: the demo's session gave its record digest for digest
  with this alone (the table out).

## 3. Tests

- `test_mixed_electrolytes.cpp`, "the unsymmetrical mixing integral's table is its series within 1e-13, and its
  layers the series' own derivatives":
  - every cell of the table, three points a cell, plus x = 1, x = 1 ± 1e-12, the table's ends and past them;
  - the worst found: J 7.1e-15, x J′ 7.1e-15, x² J″ 3.1e-14, x³ J‴ 2.6e-13;
  - the series is `mixing_j`'s, bit for bit;
  - its x² J″ and x³ J‴ against five-point differences of x J′ and x² J″ in ln x, within 1e-9 (relative) at eight
    points from x = 0.003 to 300.
- Stage 321's J check values (Pitzer's x = 1, its closed form) are untouched: `unsymmetrical_mixing` is still the
  series.
- Stage 341's layer tests (`*temperature*`, `*excess*`, `solution*`: the heats of dilution and solution against
  their sources, Gibbs and Duhem, the edge's smoothness) pass on the analytic layers.

## 4. Records

- Sessions, made again:
  - demo: 476 readings moved, the most by 3.5e-5 of its resolution;
  - pressure: 58 readings moved, the most by 1.7e-8.
- Golden records, checked on GitHub's runners (Linux, bit for bit the Mac's since Stage 257):
  - every experiment but alum the same, or within resolution: divider, magnesium_oxide, freezing_ideal and
    thermometer_ideal the same; copper_cycle by 8.3e-4 of its resolution; ammine by 0.36;
  - alum beyond: 2,304 readings moved. The dish at step 26 reads 495.0 °C against 530.4 °C recorded, and the ice
    bath's ice and water by about 3 resolutions.
- Alum is Stage 257's known chaos: any change in the last bit moves it by percents (TDD 257, "What is left is chaos,
  not a mistake"). Its records were made again then with the user's approval.
- `lab_tests.debug.2`'s crystals case: 0.3 mol of copper sulfate in 50 g of water (6 mol/kg, I ≈ 24) is solved
  at opening.
  - 383's build: the solve settles at 0.044 mol of Cu(OH)₂ and some brochantite, and the test reads "no crystals
    yet".
  - With the table: the solve takes the pentahydrate in first (0.26 mol, about what the solution holds past
    saturation at 20 °C), and the test reads "growing on 1 crystals".
  - Not the table's error: during the case the table and the series never differ by more than 1e-12.
  - A knife edge in the equilibrium solver: at rest it takes in, one at a time, whichever absent solid is furthest
    past its saturation, so which one comes first depends on the path. On the series alone, one of fifteen nudges of
    J of 1e-14 (x-dependent) tips it the same way; on the table, every one of fourteen tips it back.
  - At 0.2 mol (about three times saturated) and 0.15 mol, "no crystals yet" holds on the table and under all
    fourteen nudges. The user's choice: the test's flask at 0.2 mol, the solver's two openings a stage of its own.
- The settlings' corpus (`native/tests/data/corpus/settled.jsonl`), harvested again as Stage 341's was
  (`tools/corpus.py --to ammine=21`: the 80 plays on the runners, the sample selected here): 1,548 lines from 71
  experiments, 1,411 open. Its solves ended a quantum or a few from the old lines'. The solver on it is within its
  floors (`equilibrium.3`): 9 not solved, 918 of the 1,402 solved within 2 quanta (341's, 912).
- Alum's pace parts (`data/pace.json`, `make pace-parts`), from its new golden record: 12,149, 4,108, 3,780 and
  7,715 steps of 27,388.
- The person's times (`make times-check`, on the runners) and the shares (`shares_drift`) hold as they were.
- `displacement.8`, the hydroxide's blackening at a minute: 0.0961 at steps of 1/120 s, 0.0981 at 1/480 s (341's 0.0996
  and 0.0980). The coarse step's ramp moved, the fine one's held. Its bound between them is now 0.003, where 0.002 had
  been met by 0.0004.
- Alum's report, played strict on this Mac: every result within 0.009 of its resolution (the alum collected 6.99044
  → 6.99035 g, the alum heated 1.09041 g as it was, the yield 79.518 → 79.517 %, the waters a formula 11.6973). What
  moved beyond is the dish's temperature in the heating and the ice bath's split, not a result. The user approved
  the record made again (APPROVED=1).
- ASan (core, Linux) found `mixing_j_series` making the coefficients' next row after the last (one past the array, a
  read and a write). Every output was worked out before it; stopped at the last order, every digest is as it was.

## 5. Measured

This Mac (M3 Pro). Instructions are from `/usr/bin/time -l` of `chem_tool pace ID`, the same on any load. CPU
seconds are user time, 383 and 387 run side by side.

| | 383 | 387 | change |
|---|---|---|---|
| solubility, instructions | 1,251.8 G | 1,157.2 G | −7.6 % |
| ksp, instructions | 485.1 G | 470.7 G | −3.0 % |
| demo step (`chem_tool bench`) | 3,817,154 | 3,637,352 | −4.7 % |
| solubility, CPU s | 119.5 | 101.2 | −15 % |
| rates, CPU s (alternated, twice each) | 17.6, 17.6 | 15.2, 15.8 | −12 % |

The cycles fall further than the instructions: the series was latency-bound. In ksp the excess is now about 11 % of
the time. The rest is the screen's refresh, the glass's level, the checks and conduction.

## 6. Phases

| Phase | What | State |
|---|---|---|
| P1 | profile 383's evaluations, line by line (xctrace) | done |
| P2 | J's table and the analytic layers; the pass over particles present | done |
| P3 | tests; sessions made again (within resolution) | done |
| P4 | golden records checked: alum, and debug.2's flask, beyond (knife edges); the user's decisions; records made again | done |
| P5 | the corpus, pace parts; every ctest entry on the runners; ASan on the core (Linux, after its fix) | done |
| P6 | the user's look | waiting |

## Open

- **The solver's two openings of a very supersaturated solution** (debug.2's flask). The equilibrium solver at rest
  takes in one absent solid at a time, the one furthest past its saturation, so a 1e-14 change can pick another
  solid. In 383 that left Cu(OH)₂ in an acidic copper sulfate solution. A stage of its own: every candidate solid
  taken in together, or the solve's end state checked for one that is less stable. *Closed by Stage 403: not the
  order solids join in, but the solve's 64 rounds in all, run out at the 64th or not by the last bit
  (`docs/TDD_403_ROUNDS_BY_PHASES.md`).*
- Alum's chaos (Stage 257's Open) remains: any last bit moves it.
