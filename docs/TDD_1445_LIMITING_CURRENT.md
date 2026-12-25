# Stage 1445: an ion's limiting current by its own coefficient

Found by Critic (2026-12-25, the review ledger's C-5; Chem's assignment): an electrode's limiting current left out the reacting ion's coefficient in its half-reaction.

## 1. Why

A couple's current is capped by its ion reaching the surface (GAME_SPEC §12, Stage 110): the ion's flux by free convection, `N = D c Sh / h` mol/m²/s (Wilke, Eisenberg and Tobias's correlation), and Faraday's law at the surface, which gives the
current that flux can feed. A half-reaction of `n` electrons that takes `|ν|` of the ion passes `n / |ν|` electrons an ion, so `i_L = n F D c Sh / (|ν| h)`.

`circuit.cpp` had `n F D c Sh / h`: right where one ion takes all the couple's electrons (Cu²⁺ + 2 e⁻, Zn²⁺ + 2 e⁻, I₃⁻ + 2 e⁻), and too high by `|ν|` elsewhere:

| half-reaction | way | ion | n / \|ν\| | was |
|---|---|---|---|---|
| 2 H⁺ + 2 e⁻ → H₂ | reduction | H⁺ | 1 | 2 (twice) |
| I₃⁻ + 2 e⁻ → 3 I⁻ | oxidation | I⁻ | 2/3 | 2 (three times) |

GAME_SPEC's own formula had the same gap, so no test held the coefficient.

## 2. The mend

`circuit.cpp`, the interface's limits: `convected(species, nu)` divides the couple's electrons by the ion's coefficient. One rule for every half-reaction in `data/electrodes.json`; where `|ν| = 1` the arithmetic is the same to the bit (a division
by 1.0). GAME_SPEC §12's line reads `i_L = n F D c Sh / (|ν| h)`.

No data moves: the correlation's `a` and `p`, the ions' diffusion and the couples are as they were. The declared simplification `electrode_limiting_current` (no migration factor) stands as written.

## 3. Tests

`test_electrolysis.cpp`, "an ion's limiting current is n F D c Sh / (|nu| h)": on one rod in one liquid two ions' limits share the height, the viscosity and the density difference, so their ratio is the law's alone,
`(n₁/|ν₁|) m₁ D₁^(1−p) / ((n₂/|ν₂|) m₂ D₂^(1−p))`, `p` the correlation's power. Held to 1e-9 (a limit written with the test, before the fix: the two sides are one formula):

- hydrogen ions against copper ions on a copper cathode in 0.1 mol/kg copper sulfate with 0.5 mol/kg sulfuric acid: the limits' ratio was 37.8246 against the law's 18.9123 (twice); it is 18.91232093447863 against 18.912320934478632;
- iodide (the anode's limit) against triiodide (the cathode's) on graphite in potassium iodide with triiodide: 15.4378 against 5.1459 (three times); it is 5.145931636220967 against 5.145931636220969.

The law is read from the liquid as the circuit's step met it (a snapshot before that step). The test's first form read the liquid after the step, which the step's own reactions had moved by 4e-8 of its hydrogen ions: the test's reading
was mended, its limit of 1e-9 kept.

The 226 test cases of the circuit, electrolysis and the measured rows (`circuit*`, `electro*`, `measured*`) pass unchanged: Wilke, Eisenberg and Tobias's own row holds copper's limit, whose `|ν|` is 1.

The roadmap's owners table names Critic for T-EVAL (Year1's handover, 2026-12-25).

## 4. Records

Listed here once the gate has run them (a current held by hydrogen ions' or iodide's reaching the rod moves; where neither is near its limit the change is the limit's term in Butler and Volmer's law).
