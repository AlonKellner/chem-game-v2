# Stage 1448: a rate law's molality is the activities' own

Found by Critic (2026-12-25, the review ledger's C-7; Chem's assignment: "the same molality as thermo.cpp's, one function; in water alone nothing may move").

## 1. Why

A solution law's rate is `k(T) Π m_j^{n_j}` per kg of solvent (GAME_SPEC §7), `m_j` a molality. The activities read a molality per kilogram of the liquids that hold what is dissolved, each by its own mass (`thermo.cpp`, `Mix::solvent`,
Stage 130: a liquid's `solvent_weight` its molar mass over water's; a liquid that dissolves nothing is not in it). The rate laws read their own: `rates::liquid_quanta`, every liquid's moles, times water's 18.015 g. The two agree in water alone
and nowhere else:

| the cell | the activities' m | the rate laws' m was | a rate first order in two species |
|---|---|---|---|
| 1 kg water | m | m | as it is |
| 1 kg water + 1 mol dodecane (dissolves nothing) | m | m / 1.018 | 0.965 of it (measured: 0.0038599 against 0.0040002) |
| 1 kg water + 1 kg ethanol | m / 2 | m / 1.391 | 2.067 times it (measured: 0.0020672 against 0.0010000) |

So an oil or mercury in a cell slowed every reaction in its water, and a reaction in a mixed solvent ran fast by the square (or its order's power) of the ratio.

## 2. The mend

`rates.cpp`: `liquid_quanta` is `solvent_quanta`, `Mix::solvent`'s own sum term for term (a liquid that dissolves, its quanta times its `solvent_weight`). The four laws' files and the film's `carried_as` (`rate_surface.cpp`: a kilogram of solvent)
read it. Water's weight is 1.0 exactly, so in water alone every product is the same to the bit.

No data moves. GAME_SPEC §7's solution law says which molality it reads.

## 3. Tests

`test_solution_kinetics.cpp`, "its molality is the activities' own" (limits written with the test, before the fix):

- a mole of dodecane beside the water: the molality, the rate and a step's extent equal the water's alone, exactly (`==`);
- a kilogram of ethanol beside the kilogram of water: the rate `k m_Cu m_NH3` of thermo's molalities, and the extent's own solution, to 1e-12.

On the old arithmetic four of its checks fail, at the table's numbers. The 290 test cases of the kinetics, rates, clocks, fronts and measured rows pass unchanged.

## 4. Records

None moved. Every experiment's record was held to this stage's build on the runners (`make remote CMD='make verify-check' OS=linux`, run 51846487604 on 5fea1b465f: every shard passed, no reading beyond its resolution). What the run lists is its base's own, the same in two other stages' runs of the same hour (1445's, 1456's): `entropy`'s 572 readings within 0.366 of their resolution, and the digests that moved with no reading moved. No experiment rates a reaction in a cell that holds a second liquid, so none could move; the law's change is held by its own tests (§3).
