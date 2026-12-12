# TDD 426: a column's potential energy in the ledger (Stage 426)

T-SEP-7 of the separation track (`docs/roadmap/SEPARATION.md` §6; `docs/TDD_418_SEPARATION_TRACK.md`). The user
approved it on 2026-12-12 ("Approved, proceed", on the proposal to take game work on T-SEP); Dense, who holds the
track, gave T-SEP-7 to this stage and keeps T-SEP-5. GAME_SPEC §6 "Its weight", §18 Z1, §20.

## 1. The ask

- **What is missing.** A column's potential energy is not in the ledger (§20 `no_gravitational_energy`): a solid
  sinking through water, a denser liquid overturning under a lighter, gives up energy that warms nothing; a stir that
  mixes a stratified column raises its potential energy out of nothing (§20 `stirring_column_mixing`: "the joules
  raised are not taken from the liquid's heat").
- **Why now.** T-SEP-8 (the solution's gradient) orders dissolved matter in a field, and T2 (the second law) needs
  the energy of that ordering booked; in a centrifuge (T-SEP-3) the energies are a few thousand times larger.

## 2. Design

1. **The column's potential energy** (`Simulation::column_potential`, `src/strata.cpp`): Σ over its cells (its top's
   condensed matter the uppermost) of each one's solids' and liquids' mass (never gas, never a wall:
   `condensed_kg`) times the mean of ψ over its solution's volume. ψ(h) = a₀ h + w₂ (H h − h²/2) J/kg, h over the
   floor by the vessel's shape (`height_of`, a split side's at its share), H the surface as the bracket began, a₀
   and w₂ Stage 420's field on the top: g h under standard gravity, bit for bit. A solid takes no height (the
   column's heights are its solutions': `column_m3`), so it lies in its solution. The mean is Gauss and Legendre's
   three points: exact for a cylinder in a linear field.
2. **The bracket.** `stratify(col)` takes it after its `n < 2` return, with each cell's `matter_revision`, and
   `weigh_column` takes it again just before the column is sized at its pressure or its top resized. The difference,
   to a quantum, crosses gravity's edges, shared by heat capacity (`Simulation::thermal`) among the cells whose
   matter changed (largest remainders, the first on a tie; none with a heat capacity: the top).
3. **Gravity's edges.** `World::weigh_columns` (in `begin_step`, between steps, after `grow_columns`; in a thermal
   world) gives every column's top and layer gravity's edge, the reservoir made with the first (Stage 94's `weigh`);
   nothing where the topology is as it was when it last ran.
4. **The trace and Z1.** `StepTrace::weighed` (`Weighed`: the top, the energies before and after, the weight, each
   cell's share). Z1 holds the weight to the energies' difference to half a quantum, the shares adding to it, each
   the way it goes, each owed its cell; the cell's gravity transfers against what it is owed, as before.
5. **No knob.** A ledger's term, not a process: what it moves is a cell's heat, by a millionth of a kelvin a step in
   a beaker. With a knob, every experiment's shares (`data/shares.json`) would be measured again for a reason that
   moves nothing a reading resolves. (The track's "every new process is a knob": the user may overrule.)
6. **§20.** `no_gravitational_energy` keeps what falls through the room (a pour's 0.2 J); `stirring_column_mixing`
   loses its unbooked joules; `column_weight_between` (new): what a reaction, a heating or a sizing does to the
   heights between two brackets is not booked.

## 3. Verification

- `native/tests/test_column_weight.cpp` (Stage 426):
  - every column's top and layer has gravity's edge; a world with no column has no reservoir; still water, no row;
  - copper oxide (3.98 g) sinking from 100 mL of water into 50 mL of copper sulfate solution under it: 857.73 µJ
    booked, its weight times the fall from the water's middle to the solution's 857.72 µJ; gravity's reservoir gave
    it, the cells took it;
  - in a field ten times gravity's, ten times the weight (to 1e-6); with w₂ = 4000 s⁻², the closed form's ratio
    (to 1e-4);
  - two layers stirred at 1 mW for six steps: gravity took 19.98 µJ of Linden's 0.2 × 6 s × 1 mW = 20 µJ (Stage 49's
    measured efficiency, now in the ledger);
  - Z1 fires on a trace corrupted in each part of a row.

- **The first gate** found a lab exported and loaded back not its own digest (`lab_tests.debug.4`): the live lab
  never had gravity's reservoir, as `World::add_cell` refuses while a command's transfers wait in the step's ledger
  (`stepping()`); the loaded one, its ledger empty, made it. `weigh_columns` makes it as `add_layer_under` makes a
  layer, between steps (an empty reservoir changes no total). The column-weight test with a command's transfer
  waiting fails without it.
- **The records** (`make sessions`, `make records`; within resolution, no approval asked):
  - the demo's and the pressure session's digests moved, every reading as it was (0 moved);
  - 24 experiments' golden records: 12,537 readings moved, none by its resolution; the most, ammine's bath water,
    138.6628 → 138.6552 g (0.76 of its 0.01 g, its known chaos: Stage 254's Open); 110 by over a tenth;
  - pace: alum's parts' steps 11860/4441/4200/6523 → 11500/4652/4020/6881 (the whole 27,024 → 27,053); times as
    they were; no golden record moved past its shares (`shares pending: none`).
- **Its cost** (instructions retired, `chem_tool run`, main's build at 42248aae against this stage's): the demo
  session 71.20e9 → 71.91e9 (+0.99 %), the pressure session 8.84e9 → 8.95e9 (+1.23 %): two passes over each column a
  step.
- **The train's fix** (CI run 48999132695, 12-12 17:03): Stage 420's `chem_tests.column.19` held a column stirred at
  2 g with twice the turning to one at g with half, amount for amount, to the bit. The exchanges are still the same,
  but the column's weight is now booked as its cells' heat in proportion to the field: about 31 uJ more at 2 g here,
  which moves the cells' equilibria by 1 to 4 quanta in 1e9 to 1e13. The test now holds them to 16 quanta plus 1e-8
  of each amount; its name says "to a few quanta". The local gate had passed it from its cache.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 426.1 | spec (§6 Its weight, §18 Z1, §20), the kernel, the tests | done |
| 426.2 | the gates; the records (digests moved, every reading within its resolution) | done |
| 426.3 | docs: CHANGELOG, ARCHITECTURE, the roadmap's T-SEP-7 and R-SEP-7 rows | done |
| 426.4 | the user's sign-off (2026-12-12: "Approved, land and proceed"; no knob, as proposed); the land | done |

## 5. Open
