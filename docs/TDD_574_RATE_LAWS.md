# TDD 574: the rate laws behind one interface, the caps sized in play (Stage 574)

T-FND-6 (`docs/roadmap/PACKS.md` §9), part 2 of 2 (part 1: Stage 552, the activity models); R-PACK-3. GAME_SPEC §7.
**Nothing in the game changes:** every digest, session, record and picture stays as it is.

**In short:** a rated reaction goes by one of five laws: first order, at a surface (a solid's: its grains, its
nucleation), in solution, among gases, and none. What each law does is written into `sim.cpp` as chains of `if`s over
the law, in the step (`react`), in what the guide reads as a step begins (`rate_driver`) and in a few smaller places. Each
law gets a file of its own behind one interface, as the activity models did, so that a law added later (T-GEN-5's
defaults, a pack's) is a file and a row, with no change to the code that asks. Then the two caps the activity models
are compiled with, 128 dissolved particles and 8 liquids a table, are sized by the table in play.

## 1. Scope

**In:**

1. `native/core/src/rates.hpp`: what a law is asked (`Ask`: the cell as the step met it, the reaction, its affinity, the
   temperature and pressure, the step's seconds), what it answers, and the list of laws.
2. One file a law: `rate_first_order.cpp`, `rate_surface.cpp`, `rate_solution.cpp`, `rate_gas.cpp`. A law answers:
   - its **driver**, what the guide reads of it as a step begins (`rate_driver`);
   - its **extent** over the step (`react`), and for the surface law the sizes its grains grow to and the nuclei born;
   - its **properties**, asked elsewhere today by comparing the law: whether a solid's grains are what it works on,
     whether its particles follow its amount, whether it reads a cell's gas.
3. `sim.cpp` asks through the list alone, and names no law but where it builds the list.
4. A test held to every law of the list (§3).
5. **The caps sized in play** (a phase of its own, B2): `CellMixtures`, the activity models' mixture and its partial
   volumes hold as many particles and liquids as the table has, not 128 and 8. Taken only where its cost, measured by
   the instructions a play retires, is within 1 % of main's; otherwise the caps stay and the measurement goes in §5.

**Out:**

| What | Where | Why |
|---|---|---|
| New laws, default kinetics | T-GEN-5 | This stage moves nothing |
| The lab's reading of a law (knobs, reports, the trust page, the aids) | T-PACK-7 | It names a law to a person; it does not run one |
| Kinetics' fields (`prefactor`, `nucleation`, ...) as a law's own parameters | T-PACK-8, the plugin interface | Their layout is the tables' and the save's |

## 2. The interface

| Asked | What a law answers |
|---|---|
| `driver(ask)` | The rate's size as the step begins, in quanta of extent a second, with |1 − e^(−A/RT)| in it |
| `extent(ask, seconds)` | The extent the step asks, quanta, in the affinity's direction; the surface law also its grains' sizes after |
| `nuclei(ask)` | Nuclei a second (the surface law; nought for the others) |
| `grains`, `particles_follow`, `reads_gas` | Its properties |

**Order and arithmetic.** Each law's expressions are moved as they stand, in their order: a digest depends on the last bit.

## 3. Tests

- Over every law of the list, at a cell of each law's own: its extent over a step short against its rate is its driver
  times the step, within 1e-6; its extent and driver are nought at its balance and change sign with its affinity; a law
  asked of a reaction of another law answers nothing. A law that answers nothing in every cell fails too.
- The test fires on a law broken on purpose.
- ctest `rates_behind_interface`: no source of the core but the laws' own compares a reaction's law, but where the list
  is built.

## 4. How "nothing changes" is shown

| Check | Passes when |
|---|---|
| `make sessions-check` | every digest the same |
| Every experiment's strict run on the runners | every digest the same (not merely within resolution) |
| `chem_tests` under the sanitizers | pass |
| The instructions a play retires, against main's | within 1 % |

## 5. Found

## Open

## 6. Phases

| Phase | What | State |
|---|---|---|
| A | Scope | done |
| B | The list and the four laws; `sim.cpp` through it | |
| B2 | The caps sized in play, measured | |
| C | The tests over the list | |
| D | §4's checks, documents | |
| E | The user's look | |
