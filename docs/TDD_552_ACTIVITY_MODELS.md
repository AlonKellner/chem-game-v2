# TDD 552: the activity models behind one interface (Stage 552)

T-FND-6 (`docs/roadmap/PACKS.md` §9), part 1 of 2; R-PACK-3. GAME_SPEC §10. **Nothing in the game changes:** every digest,
session, record and picture stays as it is.

**In short:** how a mixture departs from an ideal one is worked out by four models (Pitzer for salts in water, Born for
salts in mixed solvents, NRTL for liquids that mix, Redlich and Kister for the volume they take). All four are written
into `thermo.cpp` beside everything else a cell's state implies. Each gets a file of its own behind one interface, so
that another model (a liquid pair estimated, T-GEN-9; a salt with no data, T-GEN-8; a pack's) is a file and a row, with
no change to the code that asks.

## 1. Scope

**In:**

1. `native/core/src/excess.hpp`: the mixture (`Mix`), a model's interface, and the list of models.
2. One file a model: `excess_pitzer.cpp`, `excess_born.cpp`, `excess_nrtl.cpp`, `excess_redlich_kister.cpp`; and
   `excess.cpp`, which asks the list, keeps what was worked out (Stage 383's memo) and gives the excess heat.
3. `thermo.cpp` asks through it alone, and names no model.
4. A test held to every model of the list, so that one added later is held too (§3).

**Out, and where it goes:**

| What the roadmap's row names | Where | Why |
|---|---|---|
| The rate laws | Part 2, once Stage 441 is on main | 441 rewrites the same functions of `sim.cpp` (`surface_steps`, `rate_driver`, `react`) |
| Caps sized in play (128 particles, 8 liquids) | Part 2 | It changes the layout of what every step reads, so its cost has to be measured by itself. The table stands at 90 particles and 7 liquids |
| ln γ's slopes in composition | With their first reader, the solver (T-GEN-4) | Nothing reads them today. The solver's Newton takes an ideal mixture's slope. Pitzer's are the long ones, and unread code is held by no experiment |

## 2. The interface

A model is one excess Gibbs energy. What it gives is that energy's derivatives, so that the activities, the heat and the
density of a solution come from one function, and a column's state of rest is the thermodynamic one:

| Asked | What a model adds to the mixture |
|---|---|
| `in(table)` | Whether the table has its parameters. A knob that leaves a model out empties them (`SpeciesTable::idealised`), as now |
| `at_25` | ln γ of each particle and the solvent's share at 25 °C, with their slope and curve in temperature: what the excess heat is |
| `at_kelvin` | What it adds at the mixture's own temperature |
| `volume` | Each particle's and each liquid's partial molar volume of mixing |

A fifth question, `apart`, is NRTL's alone: the liquids a mixture parts into, where they will not mix.

**Order.** The models are asked in the list's order, which is today's, because sums of floating-point numbers depend on it.

## 3. Tests

- Over every model of the list, at seven mixtures: each species' ln γ, its slope and curve in temperature and its partial
  volume are the derivatives of one energy by that species' amount, within 1e-6 (Gibbs and Duhem's relation is the same
  statement). A model that gives nothing in any of the mixtures fails too: it needs one it speaks of.
- A table without a model's parameters gets exactly nothing from it. A mixture's volume is its species' partial volumes
  over their amounts. A listed part of the particles gives what the whole does, to the bit.
- The test fires on a model broken on purpose.
- ctest `excess_behind_interface`: no source of the core but the models' own reads a model's parameters. Two do by their
  nature: `species.cpp` makes the table, `invariants.cpp` works two liquids' equilibrium out apart from the model.

## 4. How "nothing changes" is shown

| Check | Passes when | Found |
|---|---|---|
| `make sessions-check` | every digest the same | both sessions, digest for digest |
| Every experiment's strict run on the runners | every digest the same (not merely within resolution) | all 92, digest for digest |
| `chem_tests` under the sanitizers | pass | pass |
| The instructions a play retires, against main's | within 1 % | 0.5 to 0.8 % more, the same state after the same steps |

The plays timed: titration 1.0068, demo 1.0057, standard 1.0065, heating_curve 1.0070, yield 1.0060, ammine 1.0068,
mixtures 1.0071, oil_and_water 1.0047, partial_molar_volume 1.0080 times main's instructions.

## 5. Phases

| Phase | What | State |
|---|---|---|
| A | Scope | done |
| B | The mixture and the list; Pitzer out of `thermo.cpp` | done |
| C | Born, NRTL, Redlich and Kister | done |
| D | The tests over the list | done |
| E | §4's checks, documents | done |

Signed off by the user on 2026-12-17.
