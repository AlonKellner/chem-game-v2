# TDD 148: The lab holds its tables (Stage 148)

The roadmap's T-LAB-0, toward R-LAB-1 (`docs/roadmap/REDESIGN.md` §4, T-LAB). A stage that changes no behaviour:
every digest stays. It is the base of model knobs (a lab on a variant table: T-KNOB-2), of a bench's reaction subset
and of a pack's species (T-ED-6).

## What was there

- **The lab layer read the core's built-in tables by name.** `chem::builtin_species()` and
  `chem::builtin_reactions()` were called at 52 places in 15 files of `native/game`: where a lab is built and loaded,
  in what measures a view (`conditions.cpp`), in the exports, the search, the calculator and the planner, in the
  bubbles and the walls, in the optical pass's scene, and across the screen's study aids.
- **A lab had no say in them.** `Lab::open` and `Lab::load` took a text and nothing else. The world held a pointer
  to its species table, and `Lab::Impl::table()` returned it, but most of the layer did not ask the lab.
- **A view carried names only.** `LabView` and `ItemView` name a species by its id as text; what read a view found
  the id in the built-in table.
- **`Lab::debug` read a reaction's note by its place** in the built-in list, and `ui_aids.cpp` took the
  pentahydrate's crystallization by its place.

## Design

- **`lab/tables.hpp`.** `lab::Tables` is what a lab is opened on: a pointer to a species table and a span of
  reactions. It owns neither. `builtin_tables()` is the build's own pair.
- **A lab on tables given.** `Lab::open(bench, why, tables)` and `Lab::load(save, why, tables)`; the two without
  tables pass `builtin_tables()`. `Ui::open` likewise.
  - The species table is the caller's to keep alive as long as its labs and their views (the built-in one is
    static).
  - The lab copies the reactions and keeps them in the order given (`Lab::Impl::own_reactions`); the simulation
    is made from a copy of that list, as it was from a copy of the built-in one. `Lab::tables()` is the lab's own
    pair, good while the lab lives.
  - **A reaction names its table** (`chem::Reaction::table()`), and the core passes over one of another table
    without a word (`Simulation`'s constructor, `World::transform`). So a lab refuses tables with no species table,
    and a reaction of another table, named. A variant table's reactions are made over it (`chem::Reaction::make`);
    a copy of the built-in list beside a copy of the built-in table is refused.
- **Copies of a lab are on its tables**: a supply's lab (`Lab::build`), a controller's trial, a save's trials and
  supplies, a refused command's rollback, the screen's (a guided step's trial, an undo, a reset, an experiment
  opened), `chem_tool pace`'s sample.
- **A view names its table.** `LabView::table` and `ItemView::table`, set by `Lab::view()` on the view, every item
  and every supply, by `Lab::Impl::item_view`, and on the views the lab reads itself by (a monitor's, a note's, a
  label's). They are the last member of each struct. No save, digest, report or export reads them.
- **`table_of(pointer)`** is the table a view names, or the built-in one where it names none, each such fallback
  counted (`table_fallbacks()`). A view made by hand (a test's, a demo's) names none. A lab's own paths never fall
  back: the test below holds the count still through them.
- **What reads a view reads by its table**: `measure`, `label`, `grams`, `purity`, `holds`, `search::keywords`, the
  notebook's exports, `CondReader::species`, the tutorial's and the notebook's checks of a quantity. An item is
  read by the table it names, else its view's.
- **What has no view in reach is given the table**: `valid(table, quantity, why)`, `goal_quantities(table)`,
  `mol_of(contents, species, table)` (a trailing pointer; none: the built-in one), `plan::makers(reactions, species)`
  and `plan::work_back(table, reactions, ...)`. A planner's step is an index into the reactions given.
- **Bubbles and walls.** `bubbles::Floor::table`, set where the lab makes a floor; `water_at`, `convection`,
  `saturation_pressure`, `boiling_point` and `walls::into_water` take a trailing table pointer. Each function finds
  its table once, so a root's sixty askings are one lookup.
- **The optical pass.** `OpticsRoom::table`, set by the screen from its view; `optics_compose` finds a substance's
  id in it. It is the struct's last member: the room's keys hash `x` to `h` and `bench` to `elsewhere` as bytes, and
  nothing reads the pointer into a scene, a key or a revision.
- **The built-in texts go by a reaction's id**: `written_terms` (a reaction as a student writes it) and
  `reaction_note` (what the game says of it). `Lab::debug` goes over the lab's own reactions and finds each note
  by id; the screen finds the pentahydrate's crystallization by its id, and shows no solubility page where the
  lab has none.
- **One file names the built-in tables**: `native/game/src/tables.cpp`. ctest `game_tables`
  (`tools/check_game_tables.py`) fails on a call of either anywhere else under `native/game`, comments apart.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 148.1 | `lab/tables.hpp`; `Lab::open`/`load`/`build` on tables, the lab's own reactions, `Lab::tables()`; every copy of a lab on its tables | Done |
| 148.2 | Views name their table; `conditions`, the exports, the search, the notebook, the tutorial read by it; `valid` and `goal_quantities` given theirs | Done |
| 148.3 | The planner and the calculator on the reactions given; bubbles, walls and the optical pass's room; the screen's study aids on the lab's | Done |
| 148.4 | ctest `game_tables`; `test_tables.cpp`; GAME_SPEC §13, CHANGELOG, ARCHITECTURE.md, CLAUDE.md | Done |
| 148.5 | The commit gate, the pre-land, the user's sign-off; the roadmap's row marked | Done: signed off 2026-12-03 ("Approved, land 148 and proceed") |

## Tests

- `tables: a lab on a species table and reactions of its own is the same lab, digest for digest through the
  pressure session; its views name its table (Stage 148)`: a copy of the built-in species table and its reactions
  made again over the copy; the pressure bench opened on the built-in tables and on the copies; the whole session
  played on both, the two digests equal after every command and equal to `bench/sessions/pressure.jsonl`'s; the
  reports, the saves and an item's debug the same text; each lab's `tables()` its own, each view's and item's
  `table` its lab's.
- `tables: a lab is refused a missing species table and a reaction of another table; the built-in texts are found by
  a reaction's id (Stage 148)`: both refusals, named; a lab on three reactions keeps three, in order; each built-in
  reaction's note is the one at its place (what `Lab::debug` read by position), found by id from a reaction of
  either table; a reaction that is not built in has no note and is written as its own terms.
- `tables: nothing a lab on tables of its own does falls back to the built-in table, through steps, signals, a
  trial, supplies, a save, the readings and the screen; a view made by hand does (Stage 148)`: `table_fallbacks()`
  held still through a flask boiled over a burner (the walls, the floor, the bubbles), a monitor on a species, a
  logger, a note, a goal, a species refused, a controller tuned by its trial, the view, the report, the debug
  panel, `measure`, `label`, `grams`, `purity`, `mol_of`, `keywords`, `reading`, `holds`, the notebook's exports,
  a save loaded and stepped beside the lab; the game's lab with its supplies, a copy taken, a command rolled back,
  a save loaded; and three frames of the screen over it with its optical scene. The check fires: `table_of(nullptr)`
  counts one, a hand-made view measured counts, the same view naming a table does not. (With the floor's table
  left unset in `lab_views.cpp` the count rose by 40 and the case failed.)
- ctest `game_tables` and `game_tables_self_test`: the lint, and that it fires on a call of either table, with or
  without its namespace, after a string, on a line with a comment; not in a comment, on another accessor, or in
  `tables.cpp`.
- Changed for a signature alone: `test_flames.cpp` (`valid`), `test_planner.cpp` (`makers`, `work_back`).

## Measured

- **No digest moved.** `make sessions-check`: both sessions reproduce their records digest for digest. The pressure
  session on a copy of the tables: the same digests, command for command.
- **The lab's own reactions:** 139 reactions of 264 bytes: 37 kB a lab (and each supply's lab), copied in 0.005 ms.
  Beside it, on this machine: the pressure bench opens in 2.5 ms and loads in 0.9 ms; the game's lab opens in
  146 ms.
- **The three cases** take 1.6 s together, the pressure session played twice among them.

## Open

- **A save does not say which tables it was made on.** A save made on one table loads on any table given, held
  only to the species' count. Saves by species id with the table's hash are T-LAB-1's.
- **Still global, by design of this stage:**
  - `chem::builtin::` ids (indices: good for any table that extends the built-in one), and with them water and steam
    in the bubbles, the metals and the indicators wherever the lab names one;
  - `chem::builtin_materials()` (the electrodes' metals: `lab.cpp`, `lab_circuit.cpp`, `lab_impl.hpp`) and the
    core's own `builtin_half_reactions()` (`circuit.cpp`, `invariants.cpp`);
  - the built-in texts, `builtin_reaction_notes()` and `builtin_written()`: found by a reaction's id, so a reaction
    that is not built in has no note and is written in its own terms;
  - the lab's embedded tables (`glass::find` and the like) and the generated optical data, `chem::optics::*(SpeciesId)`,
    read by the built-in ids; the long-wave media of the optical pass, made once by the built-in table
    (`builtin_table()`, uncounted);
  - the C API: `cg_species_*`, `cg_reaction_count`, and `cg_lab_open`, `cg_lab_load` and `cg_ui_open`, which open on
    the built-in tables (a host cannot name others yet);
  - `chem_tool study` (`study.cpp`, `tubes.cpp`: the core alone, no lab), `lab::converge` and the other hosts' opens;
  - everything in `native/core`.
- **A variant table's reactions must be made over it.** `Tables` holds a span of `chem::Reaction`, each naming its
  table; there is no helper yet that makes a list again over another table (the test's `Own` does it by
  `Reaction::make`). T-KNOB-2 will want one beside the variant table.
- **Lifetimes are the caller's.** A view's `table` is a bare pointer to the species table its lab was opened on: a
  view kept after that table is gone dangles. Nothing in the game makes a table but the build today.
- **The screen with an empty reaction list.** The calculator's reaction page takes a reaction by index
  (`calc_reaction_def`); on a lab with no reactions it has none to take. The paging is guarded; the page is not. A
  bench's reaction subset (T-ED-6) must decide what it shows. The planner's steps and the calculator's index are
  into the lab's list and are not re-read when the screen opens a lab on another list; the solubility page's rows
  are worked out once a screen.
- **Hand calls still fall back.** The demos' and `chem_tool`'s rooms (`prism_demo`, `bent_demo`, `frames.cpp`) and
  the tests' hand-made views and floors name no table and are read by the built-in one, counted. `mol_of` without
  its table (the tests' `Pupil::mol`) likewise.
