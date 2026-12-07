# TDD 268: cells by role, each walk over its role's list (T-CORE-8, part 3)

GAME_SPEC §4.9. This is the last part of the redesign's T-CORE-8 (`docs/roadmap/REDESIGN.md`), for R-CORE-2:
- 266: the step's parts, the process on each ledger entry, and masks;
- 267: links by kind;
- 268: cells by role.

The physics knobs (T-KNOB-1, Stages 269 to 271) stand on all three.

**No behaviour changes.** Every digest, record and session is as it was. Each list is walked in index order, the order
the whole scan met the cells in.

The user's choice for this stage, on 2026-12-07, was "roles and lists", the same shape as 267:
- a role derived from the existing fields;
- each role's list kept in index order by the world;
- each process walks its role's list;
- `CellMeta`'s fields stay as they are (not split into arrays).

## 1. What T-CORE-8 asks, and this stage's share

`REDESIGN.md` §4, T-CORE-8 asks for "typed links, cell roles". Today:
- a cell's role is spread over `CellMeta`'s flags: reservoir, rigid, layer, the column's volume, the plunger's area,
  the tube's index, passing, the split share, gravity, surface;
- the processes that want one role scan every cell and test those flags.

This stage names each role and lists each role's cells, so a walk reads its own cells and no others. A knob's scope
(269) and the invariants can name a role too.

## 2. Decisions

**The role follows from the cell.**
- `cell_roles(CellMeta)` reads the fields that give each role (§4.9's table).
- No field is added, so nothing new is saved: a load makes the roles from the cells, as a build does.
- A cell may hold several roles. "Matter" is every cell that is not a reservoir, so each cell holds exactly one of the
  two.
- **The elastic role is the test the gas tree made for its roots.** That test was "no reservoir, not rigid, not a
  layer". Frozen stays outside the role: it is state that a command changes between steps, and the walk asks it as
  before.

**Lists are exact, in index order.**
- `World::cells_of(role)` holds the indices of the cells of that role, in ascending order.
- They are kept at the places a role's field is written:
  - a cell made: `add_cell`, which also makes gravity's and the surface's reservoirs; `add_layer_under`; `add_tube`;
  - a field changed: `set_piston` (set and taken off), `set_side`, `unsplit`, `adopt_tube`;
  - a build makes them all (`cast_all`).
- The other writes to `CellMeta` touch no role's field. These are the seals, a layer's pressure, a column's volume
  resized (it stays above nought), the masks, the mixing and the heights. `disconnect` and `set_conduit` roll the
  metas back to before their seals, which changes no role either.
- `roles_kept()` checks the lists against those a build would make. The random sweep asks it after every step of
  every world held off at random, beside `links_kept()`.

**Each walk walks its role.**
- The rated reactions (`react`) walk the matter list, and so does the heat a cell's equilibria hid (`foretell_hidden`'s
  `came`).
- The plungers walk the piston list: `move_open_pistons` (which returns at once where the list is empty) and the
  closure's rounds.
- The rigid list serves three walks:
  - the overflow;
  - the gas tree's sealed groups;
  - the closure's tops (`top_of` asks rigid first).
- The gas tree's roots walk the elastic list.
- The layers' own equilibria walk the layer list.
- `find_columns`' heads walk the column list.
- `gravity_cell` and `surface_cell` walk the own list.
- Each walk keeps its other tests: frozen, sealed, pressed, held off, the closure's `top_of`.

**What stays as it was.**
- The guide's walks read every cell's amounts and revisions. They are no one role's, so they stay as they are.
- The build's checks of a saved world (`World::Builder::build`) read every cell once, before the lists exist.
- cd's Stage 264 (`spill_to`) has not landed. When it lands, a cell's spill destination is a field the overflow reads
  of a rigid cell: it adds no role, and the overflow's walk is already the rigid list.

## 3. What was measured

| Check | Result |
|---|---|
| `test_roles.cpp`: each role's cells kept | A built world's lists: reservoirs, matter, elastic, rigid, column. Then a layer made, split and joined again; a plunger set and taken off; a tube made (with gravity's and the surface's reservoirs, the world's own). After each change, every list matches a scan of every cell, and a copy keeps them |
| `test_roles.cpp`: a step keeps them | A world of every role stepped 20 times: `roles_kept` after each step |
| `test_sweeps.cpp`: the parts held off at random (2000 worlds, 60 steps each) | `roles_kept` after every step. Every check holds |
| Every `chem_tests` entry (the commit gate) | Passed: no digest, flow or result moved |
| `chem_tests` under ASan and UBSan (Linux's runners) | Every shard passed (37.5 min) |
| `make verify-check`, `make sessions-check` (this Mac) | Every golden record and session the same, digest for digest |

## A fix to main

- Main's verification at 285d0e479 failed on the Windows smoke. Stage 266's `test_masks.cpp` called `std::any_of`
  without `<algorithm>`. Apple's and Linux's libraries reach it through other headers; Windows' does not.
- The include was added here, after the sign-off, so the stage's land would fix main. Stage 278 landed the same fix first; the merge keeps one. `test_roles.cpp` includes `<optional>`
  for the same reason.

## Open

- A role for a vessel's wall (its rings and facings) would let the heat knob H1 name "the outside edges" by role. The
  rings are the lab's cells: no field of `CellMeta` says a cell is a wall. The knob's resolver (269) masks them from
  the lab, which knows them.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | GAME_SPEC §4.9 | done |
| 2 | The core: `CellRole`, `cell_roles`, the lists and their keeping, each walk over its role | done |
| 3 | Tests: `test_roles.cpp`, `roles_kept` in the masked sweep | done |
| 4 | Records: every digest, record and session as it was; `chem_tests` under the sanitizers on Linux | done |
| 5 | The user's sign-off | signed off 2026-12-07 ("Approved, land 268"); T-CORE-8 complete; next, Stage 269: the first physics knobs |
