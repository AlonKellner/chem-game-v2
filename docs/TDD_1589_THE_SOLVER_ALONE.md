# Stage 1589: the solver, alone (T-CORE-5, first half)

Design settled 2026-12-25 by Chem, read by Critic the same day. A stage that changes no behaviour: the step goes on
calling `EquilibriumSolver::open()`; what is added stands beside it until T-CORE-6. No record may move.

## 1. What it is for

A cell's fast equilibrium is one solve for open cells only (Stages 152, 158, 160). Sealed and pressed cells still settle by
sweeps; the solve's slope is an ideal mixture's, patched by three rules where activity coefficients turn fast; a mixture's
amount is a logarithm, so one that is born or goes takes many rounds. This stage gives the solver the exact slope, amounts
that can reach nought, and the sealed and pressed standings.

## 2. The activities' slopes (GAME_SPEC §10)

`excess::Model::slopes`: the second derivatives of each model's excess Gibbs energy by the amounts, over RT, per quantum, at
the mixture's temperature. Exact, by hand, for every model that moves an activity:

- **Pitzer**: F's second derivatives by the molalities (Debye and Hueckel, pairs, theta, psi, E-theta with its two layers),
  then the solvent's rows by Gibbs and Duhem; past the temperature terms' range by the chain rule through n_eff.
- **A neutral solute**, **Born**: their few lines. Born's is exact but at the points of a pair's dielectric table, where
  the table bends.
- **NRTL**: one liquid by differentiation. Liquids that stand apart: each species' potential is one in all of them, so the
  strata's changes solve one small linear system. (The design took central differences there; this is exact.)
- **Redlich and Kister**: volumes alone, no activity: nothing.

## 3. Tests, and their limits (set before any run)

| Test | Limit | Where the limit comes from |
|---|---|---|
| Slopes against central differences of the activities | 1e-6 of the largest | the differences' own error at a step of 1e-5 |
| Slopes symmetric; each row over the amounts | 1e-10; 1e-10 | one Gibbs function (Maxwell; Gibbs and Duhem), with room for rounding |
| Self-test: one entry doubled | caught by all three | |
| Corpus, open: none unsolved | 0 of its open lines (five are, before this stage) | a solver that replaces the old settling has nothing behind it |
| Corpus, sealed and pressed: none unsolved, entropy not under the settling's | 0; -2e-8 J/K | the open test's own bound (whole-number rounding) |
| At the answer, by the step's own `AffinityProbe` | no reaction can go by `species_count + 1` quanta | P1 as it stands |
| Films (under 1e9 quanta): rounds | p90 at most 13 | the beakers' p90 today: a film may cost no more than a beaker |
| One cell at 1, 1e-3, 1e-6 of its amounts and energy | amounts scale to 0.1 quantum; the same phases | the problem is of degree one; 0.1 is `REST` |
| Self-test: an answer with one phase left out | caught | |
| Every session's digest | unchanged | no behaviour changes |
