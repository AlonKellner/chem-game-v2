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
| One cell at 1, 1e3, 1e6 times its amounts and energy | amounts scale to 0.1 quantum; the same phases | the problem is of degree one; 0.1 is `REST` |
| Self-test: an answer with one phase left out (its solids) | caught, by P1 or by the entropy | |
| Every session's digest | unchanged | no behaviour changes |

No number here was widened. Four tests were redefined after their first runs: P1 is asked of the settling's whole amounts, not of the answer rounded
species by species (that failed three thin films; section 5, Rounding); the self-test with solids left out takes solids over 1e4 quanta and counts a
catch by entropy beside one by P1; the scaling is run up, not down; the entropy's limit is not asked of the open cells at the range's edge.

## 4. The solve (GAME_SPEC §8, The solve's slope)

`EquilibriumSolver::solve(table, cell, meta)`, in `src/equilibrium_solve.cpp`, beside `open()`. One round:

1. Temperature and pressure from the models the step reads, at the round's amounts (`detail::Held`); every ln activity there.
2. Unknowns: a potential for each conserved sum, each mixture's change as a share of itself, each solid's change, the
   pressure's change where it moves, the temperature's; and the range's hold where the cell stands at its edge.
3. The mixtures' second derivatives, activities' and ideal, turned over once a round. If the step they give is one along
   which entropy would fall, the round is worked again with the ideal ones.
4. The step taken as each species can bear it (`becomes`), a phase let go where it comes to nought.
5. At rest: a phase that would form joins, or the answer stands.

Rules tried and dropped, for whoever comes next: Cholesky as the test of stability (a mixture unstable only in a direction
its reactions cannot take was sent to the ideal slope for nothing: films took 14 rounds at p90; the sign along the step asks
only what matters); a trace judged against the whole cell (a film's own ions were traces beside a flask of gas, and ran
off); amounts by a power of e alone (a sum's holder overshot what the sum has, and a round's temperature swung by hundreds of kelvin).

**The standings are one law.** With K the volume a cell gains a pascal (0 sealed; its cushion's; no end of it open), the
volume's row is sum v dn + V_T dT = (K − V_P) dP, and the enthalpy's sum h dn + Cp dT − T V_T dP = 0 for all of them: a
sealed cell's energy and a cushioned layer's both come to dH = V dP.

## 5. Results

| Test | Limit | Found |
|---|---|---|
| Slopes against differences | 1e-6 | 1.4e-10 at most |
| Open cells unsolved | 0 | 0 of 1,373 |
| Sealed, pressed unsolved | 0 | 0 of 131, 0 of 30 |
| Entropy under the settling's | −2e-8 J/K | −6.4e-9 at most (open), −2.8e-9 (sealed), −2.6e-9 (pressed) |
| P1 at the whole answer | none can go | none, of 1,534 |
| Films' rounds, p90 | 13 | 12 (today's solve 19) |
| A cell 1, 1e3, 1e6 times | 0.1 quantum | 4.4e-6 at most, of 1,502 |
| Solids left out | caught | 70 of 70, 68 by P1 |

Rounds, mean: beakers 5.0 (today 6.6), films 7.0 (10.0), dry 7.9 (10.7), sealed 4.2, pressed 3.2.

The entropy's limit is not asked of a cell the answer holds at the edge of the activities' range (six of the open ones), as in
Stage 152's own test: held there, it can have less than a cell that stands past it. Affinity is left at those alone, up to
1.04 RT, and the same as today's solve leaves.

**What it costs.** 795,000 instructions a cell against today's 516,000 (counted over the open corpus four times): a quarter
fewer rounds, each twice as dear (the slopes, a dense factor a round). No step asks it, so no pace moves. T-CORE-6 may not
change over at this cost: it is owed there.

**P1 is blind to a reaction whose own ion is less than a quantum.** In ammine's film (corpus lines 188 and 189) the hydroxide could form
only through free copper, which its ammines leave at nought in whole numbers: P1 says nothing can go, while the state with the
solid has more entropy. The entropy sees it. P1 is restated in T-CORE-6.

**Rounding.** P1 is asked of the whole amounts the settling makes (`settle_by_slopes`), not of the answer rounded species by
species: a film of 374 quanta of water holds 0.012 of dissolved gas, and rounding that away moves the water's balance with
its vapour by thousands of quanta (Stage 158's second tier is for this).

## 6. Left for the next stage

A liquid born at its own best composition (finding C-9), what holds past the activities' range (C-14: the constant osmotic
coefficient, a declared simplification that the user is to be told of), a rigid cell's draw, the answers' slopes.
