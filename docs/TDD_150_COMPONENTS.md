# TDD 150: Components (Stage 150)

The redesign's T-CORE-4, its first part (`docs/roadmap/REDESIGN.md` §2, §4; R-CORE-1). The step's fast equilibria
are to be solved as one problem a cell, in what the cell's fast reactions conserve. This stage finds what that is,
from the reactions alone, and holds the table to the property the solve needs.

## What was there

- **The fast equilibria are taken one reaction at a time** (`Simulation::project`), with a joint solve in the
  reactions' extents beside it (`solve_together`). A set of reactions that says some things twice has no one answer
  in extents: the joint solve tests for a combination by pivots, and Stage 132 found two ways that test failed
  (alum's hydroxide dropped as dependent in turn; the ammine salt's combination kept after its parts had left).
- **What the reactions conserve was nowhere computed.** Each dissolved species carries a `basis` written by hand
  (Stage 64: its master species), used for a retired formula unit; nothing checked it against the reactions.

## Design

- **`chem/components.hpp`: `components_of`**, of a span of reactions or of a matrix (a row a reaction, a column a
  species). In whole numbers throughout, so the same on every platform; a number that would pass `int64` refuses the
  set (`ok` false) rather than wrap. It gives:
  - **`rank`, `independent`**: the reactions taken in order, each cleared of those kept before it; one that comes to
    nothing is a combination of them and is left out.
  - **`conserved`**: for each species that leads no kept reaction, the sum with that species and what cancels it in
    each kept reaction. As many as the species named less the rank, independent, each of whole numbers with no common
    factor. A basis over the rationals of everything conserved.
  - **`factors`, `whole`**: the invariant factors of all the reactions together (Smith's normal form, by row and
    column steps that keep the lattice the reactions span). All 1: whole extents of the reactions reach every
    whole-number change that keeps the conserved sums.
- **Why the factors matter.** The solve to come finds a cell's equilibrium in real numbers and must leave whole
  amounts. With every factor 1 the nearest whole point that keeps the components is always some whole extents of the
  reactions, so rounding leaves nothing over. A factor of 2 would leave points the reactions cannot reach.
- **Nothing reads it in the step yet.** `Simulation` is unchanged; no behaviour changes.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 150.1 | `components_of`: the independent reactions, the conserved sums, the invariant factors | Done |
| 150.2 | Tests: small sets worked by hand; the table's fast reactions held to `whole` | Done |
| 150.3 | GAME_SPEC §8 (Components), `CLAUDE.md`, `docs/ARCHITECTURE.md`, CHANGELOG | Done |
| 150.4 | The commit gate, the pre-land, the user's sign-off; the roadmap's row marked | Done: signed off 2026-12-03 ("Approved, land and proceed") |

## Tests

- `components: of small sets: how many reactions are independent and which, what they conserve, their invariant
  factors (Stage 150)`: a chain a → b → c with its sum; 2 a → b; a leading number the others do not divide; a reaction
  written twice over beside itself once (together they reach every point, the doubled one alone every second);
  factors that divide in turn (2 and 3 on separate species give 1 and 6); no reaction; rows of other lengths and
  numbers past `int64` refused.
- `components: the table's fast reactions: some are combinations of others, each conserved sum is kept by every one,
  and their whole extents reach every point that keeps them (Stage 150)`: on the built-in reactions of the
  equilibrium law. It holds `whole`, that the conserved sums number the species less the rank, that each is unchanged
  by every reaction (those left out too), that the sums are independent, and that the independent reactions alone
  conserve the same.

## Measured

- **The table today** (main at 897955940): 91 fast reactions over 107 species; 72 independent (19 are combinations of
  others); 35 conserved sums; every invariant factor 1. The same numbers a separate whole-number computation in
  Python gave from `data/reactions.json` while the redesign was planned (`docs/TDD_146_REDESIGN.md`).
- The test of the table's reactions makes 3,195 checks in 4 ms (the whole derivation, its invariant factors among it,
  within that).

## Open

- **The conserved sums are a basis over the rationals, not the species' hand-written `basis`.** A sum here may mix
  species in a way no chemist would name (it is whatever the order of the species gives). T-CORE-5 chooses the basis
  the solver works in; whether it is these rows or the masters of `SpeciesDef::basis`, checked against these, is its
  decision.
- **Datagen does not call it yet.** The table is held to `whole` by a test, not refused at build time. A reaction
  set given in play (a bench's subset, a pack's reactions, a knob that makes a rated reaction instant) will need
  the same check where it is given.
- **T-CORE-4's two changes in behaviour are not in this stage:** water's ionisation from one source (pH moves by
  about 0.01), and the guide watching components rather than the species the equilibria hold. Each is its own stage,
  with its readings for the user.
