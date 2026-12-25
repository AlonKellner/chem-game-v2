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

The new test holds the ratio of two ions' limits, so a factor common to both would pass it; the absolute size is held
by copper's own row (Wilke, Eisenberg and Tobias's measured limiting current, `measured*`), whose `|ν|` is 1. The two
together are the proof.

The limit is taken from the first dissolved species of a side (so it was before this stage). No couple in
`data/electrodes.json` has two on one side (zinc, copper, hydrogen, water to hydrogen, oxygen, water to oxygen,
triiodide: a gas on a side with a dissolved species sets that direction's limit to nought first), so the rule is not
reached today; a couple that has (permanganate with its hydrogen ions) would need the least of them.

## 4. Records

Every experiment's record held to this build on the runners (`make remote CMD='make verify-check' OS=linux`, run
51846482390 on 901be49fd): **no reading moved beyond its resolution**; the train makes the digests again at the land.

| Experiment | Readings moved | The most, of its resolution | Why |
|---|---|---|---|
| `iodide_electrolysis` | 22 | 0.0008 | iodide's limit at the anode, a third of what it was; its current is held far under it |

The change is in `circuit.cpp` alone: an experiment with no circuit cannot move by it. The same run names 76 more
digests as moved, 74 with no reading moved, `entropy` (572 readings, the most by 0.366 of its resolution) and
`oxygen_chlorate` (121, by 0.0017): none holds a circuit, and `entropy` moves by the same 572 readings in Stage 1456's
run (51846484091), another change on another base. They are the branch's base against the runners (main 2d4ae6d7e4,
whose records the trains since have made again), not this stage's.
