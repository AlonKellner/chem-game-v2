# TDD 574: the rate laws behind one interface (Stage 574)

T-FND-6 (`docs/roadmap/PACKS.md` §9), part 2 of 3 (part 1: Stage 552, the activity models; part 3: the caps, §5); R-PACK-3.
GAME_SPEC §7. **Nothing in the game changes:** every digest, session, record and picture stays as it is.

**In short:** a rated reaction goes by one of four laws: first order, at a surface (a solid's: its grains, its
nucleation), in solution, among gases. What each law did was written into `sim.cpp` as chains of `if`s over the law, in
the step (`react`), in what the guide reads as a step begins (`rate_driver`) and in a few smaller places. Each law now has
a file of its own behind one interface, as the activity models do, so that a law added later (T-GEN-5's defaults, a
pack's) is a file and a row, with no change to the code that asks.

## 1. Scope

**In:**

1. `native/core/src/rates.hpp`: what a law is asked (`Ask`: the cell as the step met it, the reaction, its affinity, the
   temperature and pressure, \|f\|), what it answers, and the list of laws (`rates.cpp`).
2. One file a law: `rate_first_order.cpp`, `rate_surface.cpp`, `rate_solution.cpp`, `rate_gas.cpp`. A law answers:
   - its **driver**, what the guide reads of it as a step begins (`rate_driver`);
   - its **extent** over the step (`react`), and for the surface law the sizes its grains grow to and the nuclei born;
   - its **properties**, asked elsewhere by comparing the law before: at a solid's surface (`surface`), of a solid's
     whole, each grain alike (`whole`), among a cell's gases (`gases`).
3. `sim.cpp`, `world.cpp` and `reaction_index.cpp` ask through the list alone, and name no law.
4. A test held to every law of the list (§3).
5. ~~The caps sized in play~~: moved to part 3, a stage of its own (§5).

**Out:**

| What | Where | Why |
|---|---|---|
| New laws, default kinetics | T-GEN-5 | This stage moves nothing |
| The lab's reading of a law (knobs, reports, the trust page, the aids) | T-PACK-7 | It names a law to a person; it does not run one |
| Kinetics' fields (`prefactor`, `nucleation`, ...) as a law's own parameters | T-PACK-8, the plugin interface | Their layout is the tables' and the save's |

## 2. The interface

`native/core/src/rates.hpp`, namespace `chem::rates`. A law is a row (`Law`) of function pointers and properties;
`laws()` lists them, `law_of(kind)` finds one (none for an equilibrium). `Simulation` keeps each rated reaction's law
beside it (`laws_`, made with the list in `take_reactions`, read back by `rated_law(r)`), so the step never searches.

| Asked | What a law answers |
|---|---|
| `driver(ask)` | Its rate as the step begins, in its own measure (a first order's 1/s, a surface's mol/m²/s, a solution's mol/kg/s), with \|1 − e^(−A/RT)\| in it: what the guide holds a step to by its change over the step |
| `extent(ask, seconds, sizes)` | The extent the step asks, quanta, in the affinity's way; the surface law also its grains' sizes before and after (Stage 509) |
| `nuclei(ask, per_second)` | Nuclei a second, where this way makes its solid from a supersaturated solution (the surface law alone); the barrier's limit (K3) stays in the step, which knows the reach |
| `surface` | At a solid's surface: its grains are what it works on, a stirrer's dissipation reaches it, it bears nuclei |
| `whole` | A reaction of a solid's whole (first order): each grain alike (Stage 509's `tend_particles`) |
| `gases` | Among a cell's gases: what a burner's mouth burns as the gas comes |

`Ask` carries the cell's state, the reaction, its meta, the affinity, its way, the temperature and pressure, \|f\|, the
dissipation (the caller's, for a surface law alone), the K6 and K4 bits, and the cell's fast equilibria.

**Order and arithmetic.** Each law's expressions were moved as they stood, in their order; `sim.cpp` computes what it
did before it asks (the pressure, the dissipation, the factor), so every value is the same to the bit.

**What names a law.** Only the laws' files, `rates.cpp`, and `species.cpp`, which makes a reaction and checks its
kinetics against what its law reads. `world.cpp` (a transform's grains), `reaction_index.cpp` (a nucleating reaction
keyed by its reactants) and `sim.cpp` ask the properties.

## 3. Tests

`native/tests/test_rate_laws.cpp`:

- **The list:** each law once, found by its kind; none for an equilibrium or none; each surface law bears nuclei and
  no other; every reaction the table rates goes by a law of the list.
- **Every law** (one added later too), asked of each rated reaction of the table, in a cell holding all it names, both
  ways, at 25 °C and 1200 °C: a driver finite and never negative; nothing in no time (but a cube root's rounding, a
  millionth of a quantum); never negative, more in more time, no more at half the affinity; nuclei never fewer than
  none; and a law that asks nothing in every cell fails.
- **The test fires on laws broken on purpose:** an extent in no time, one that turns back, one larger nearer its
  balance, one that asks nothing, a negative driver, negative nuclei.
- **Lists changed between steps** (K1): each rated reaction's law read back equals its own after each `retable`, and a
  simulation retabled runs as one built with the lists, to the bit.
- ctest `rates_behind_interface` (`tools/check_rate_interface.py`, with its self-test): no source of the core but the
  laws' own and `species.cpp` names a rated law.

## 4. How "nothing changes" is shown

| Check | Passes when | Found |
|---|---|---|
| `make sessions-check` | every digest the same | both sessions, the same output as the base's (ad9cd98bb), byte for byte |
| The experiments whose record main's merge moved (within resolution) | the same record as the base's | recorded by both builds to a scratch copy: demo, torricelli, dumas, emulsion, combustion, combustion_ideal, heating_curve, magnesium_oxide, bell_jar, digest for digest and reading for reading |
| Every experiment's strict run on the runners | every digest the base held, held | all 101 on b352a78b3: 92 the same, digest for digest; the other nine moved within resolution on the base already (main's merge, Stage 563's records), and are the base's, digest for digest, by the row above |
| `chem_tests` under the sanitizers | pass | pass, on the runners (ASan and UBSan, 748 entries, 0075fae19: the laws and their tests; the one line after it, the list cleared with the reactions', is held by the gate's tests) |
| The instructions a play retires, against the base's | within 1 % | 0.997 to 1.0001: demo 1.0001, standard 0.9970, rate 1.0001, iodine_clock 0.9993, crystal_violet 0.9985, combustion 0.9988, yield 0.9985, ammine 0.9996, heating_curve 1.0001, precipitate 0.9988; each the same end state in the same steps (`chem_tool pace X --no-samples`) |

## 5. Found

- **A list kept apart from the reactions must be made again with them.** `take_reactions` cleared the rated reactions
  but, as first written, not their laws: a second call (`retable`, when a lab's K1 or a reaction's own law makes one
  instant or inert between steps) appended the new laws after the old, and reaction r read the law of the reaction
  that had been r. Fixed (`laws_.clear()`), and held by the test that reads each reaction's law back. No experiment,
  bench or tutorial makes a reaction instant or inert, so no record met it; Stage 386's test of a retable checks the
  invariants alone, which a wrong law keeps.
- **The caps go to a stage of their own (T-FND-6 part 3).** The table holds 98 of the 128 particles and 6 of the 8
  liquids. Sizing them by the table reaches `thermo` and the activity models (another session's T-SEP stages hold
  them), needs a holder that keeps today's arrays inline and spills past them (an `excess::Mix` is made at every probe,
  left uninitialised but for its particles, Stage 64: a `std::vector` would allocate at each), particle indices wider
  than `uint8_t` (past 256), and a test table past both caps. This stage, a refactor of `sim.cpp`, had to land between
  Stages 567 and 571; the caps need their own measurement.

## Open

- T-FND-6 part 3: `MAX_PARTICLES` and `MAX_LIQUIDS` sized by the table in play, within 1 % of the instructions.

## 6. Phases

| Phase | What | State |
|---|---|---|
| A | Scope | done |
| B | The list and the four laws; `sim.cpp` through it | done |
| B2 | The caps sized in play, measured | moved to part 3 (§5) |
| C | The tests over the list | done |
| D | §4's checks, documents | done |
| E | The user's look | signed off (2026-12-18) |
