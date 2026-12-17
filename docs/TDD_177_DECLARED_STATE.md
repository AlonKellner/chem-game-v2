# TDD 177: State declared once (Stage 177)

The roadmap's T-LAB-1 (`docs/roadmap/REDESIGN.md` §4, T-LAB; R-LAB-1), the first stage of the redesign's lab lane
(T-LAB-1, 2, 5, 4). **Bit:** every digest stays, and so does every printed schema of an authored format. The save
changes: it becomes `chem-save/2`, and `chem-save/1` still loads.

It is the base of T-LAB-2 (commands as entries, a digest by revision), T-LAB-5 (an item kind as its components:
R-LAB-1's "no edit to the lab's save, load, digest"), T-ED-2 (`Lab::bench()`, written from the same declarations),
T-EXP-2 (`chem-screen/1`) and T-ED-6 (saves by id).

## 1. What was there

- **The save was written and read by hand.**
  - `Lab::Impl::save` and `Lab::load` (`native/game/src/lab_save.cpp`, about 1,100 lines) did most of it.
  - Five pairs of helpers in four other files did the rest: `signals_json`/`signals_from` and
    `links_json`/`links_from` (`lab_controls.cpp`), `trash_json`/`trash_from` (`lab_trash.cpp`),
    `notices_json`/`notices_from` (`lab_step.cpp`), `goals_json`/`goals_from` (`lab_items.cpp`).
  - About 79 of `Item`'s 96 members and 43 of `Part`'s 44 are saved, each written once and read once in different
    places.
  - About 70 fields are written only when set. Eleven of those carry an "as before" comment naming their stage.
  - Each kind's fields hang off an `if (item.kind == Kind::X)`.
- **It named species and reactions by their place** in the tables:
  - a cell's `amount` and `particles` as dense lists, with the table's count beside them;
  - the reaction and nucleation remainders, the last step's flows and the notices' tallies, by reaction index;
  - `carried`, keyed by the species' index in its low 24 bits.

  The only identity check on load was that count. Any count up to the table's was taken, since the table only grows
  at its end (Stage 43).
- **It was checked by nothing but its `format`.** `chem-save/1` is not one of Stage 143's declared formats. A
  missing key threw, inside a try, and a number that was not one was refused.
- **The digest** (`Lab::digest`, `lab_report.cpp:624`) is a third hand-written path:
  - it reads state straight from memory, in an order of its own, with tag constants;
  - it names species by id (Stage 118), except in `carried`'s keys;
  - it leaves out positions, ids, kinds, the notebook, goals, notices and events.

  Its guards differ from the save's in three places: a notice part's `hold`, the per-kind parts' fields, and a
  carried edge's condition.
- **Two pieces of state were not saved:**
  - the oven's square (`Item::home_col`, `home_row`, Stage 85);
  - the C9 ledger (`Lab::Impl::supplied`, `retired`), so a loaded lab's ledger began again.

  Neither is in the digest.

## 2. The user's choices (2026-12-04)

| Question | Choice |
|---|---|
| Are state fields bound to their declarations (REDESIGN §6)? | **Bound.** Save and load are generated from the declarations. The loaders of authored files stay as Stage 143 left them (EDITOR §2.3's choice for loaders stands). |
| The digest | **Checked now, generated in T-LAB-2.** It keeps its code and bits. Each declared field says whether it is digested, and two checks hold the digest to that (§3, D6). T-LAB-2's digest by revision changes its form anyway, so the records are made again once, not twice. |
| What is declared | **All of the save:** items, parts, the bench's own state, cells, edges, remainders and flows. |
| The two pieces found unsaved | **Saved in this stage.** The save changes; no digest does. |

## 3. Design

- **A field declared once** (`native/game/src/state.hpp`, the lab's own). A `Field<S>` is bound to a member of
  `S`, or to a reader and a writer where the state is not one member: a piston's place, for instance, read from
  the world. It holds:
  - its key in the save;
  - its codec;
  - its default: written only when it differs from it, which is what "as before" was;
  - the item kinds it belongs to: a mask, in place of `if (item.kind == ...)`;
  - the stage that added it;
  - its digest class:
    - `digested`;
    - `not_digested` (where an item stands, ids, the notebook, events);
    - `derived` (not saved, and made again on load by a named step).
- **A record of a struct.** `Record<S>` is a list of fields. Its calls are `write(const S&, json&)`,
  `read(const json&, S&, why)`, and `schema()`, which returns a Stage 143 `Object` (`lab/schema.hpp`).
- **Codecs.** The repo's own encodings, moved and not changed:
  - a number by its bits (`bits` and `from_bits`);
  - a time in sixtieths or ticks (`time_json`, `put_ticks`);
  - an integer, a truth;
  - an enum by name;
  - a cell, an edge, an item;
  - a species by its id, a reaction by its id;
  - a record within a record, and a list of records. The liquids session's drops (T-LIQ-3, Stage 174) are a short
    queue per outlet.
- **The records** (`native/game/src/state_tables.cpp`):
  - `Item`, with its spirit burner and its thermal camera's settings;
  - `Part`, `Rig`, `Wire` and a control's setting;
  - a tubing, a lead, a trial, a binned element and an event;
  - the bench's own state: the clock's guide, the room, the readings' seed, the notebook, the notices' detector,
    the goals, the trash, the supplies, the ledger;
  - a cell, an edge, the remainders and the flows. These are read through `World`'s and `Simulation`'s own calls
    and built through `World::Builder`, so no kernel file changes.
- **`chem-save/2`.** Its head names the tables it was made on, by id:
  - `species`: its species' ids, in order. Every list by species in it follows that order: a cell's amounts and
    grains, what is carried (a key's low 24 bits), what the notices saw each item hold.
  - `reactions`: `rated` and `equilibria`, the reactions' ids in the order a simulation makes of the lab's own (those
    with a rate law, then the equilibria). Every list by reaction follows them: the remainders, the flows, the tallies.
  - `tables`: their hash (SHA-256 over the three lists, `lab::table_ids`).

  The body is `/1`'s, but an item's kind and place are by name. A save on the same tables is read as it stands.
  Laid in the lab's tables by id:
  - **Other species' tables** (more, fewer, or in another order): read by id. A species the save holds and the
    tables have not is refused by name.
  - **Other reactions:** refused, naming the first that differs. Laying them by id is T-ED-6's (Open).

  (First designed as a cell's amounts in an object keyed by id. The head's lists keep the body as compact as `/1`,
  keep one rule for every list, and make the migration from `/1` the head alone.)
- **The tables' ids.** `lab::table_ids(Tables)` gives the three lists and their hash.
- **Checked on load.** `chem-save/2` is one of Stage 143's formats. Its `Object` is made from the records
  (`Record::schema()`, `state::save_format()`), and its printed schema is `data/schema/chem-save-2.json`. `Lab::load`
  checks a save against it before reading (a `/1` after its migration).
- **`chem-save/1` loads.** `state::migrate_save` turns a `/1` save into `/2` before the check:
  - its count of species becomes the tables' first ids (the tables grow only at their end);
  - its reactions become the lab's own, as `/1` was read;
  - an item's kind and place become their names.

  A trial's copies are saves of their own and are migrated as they load. A supply keeps its bench, an authored
  format, and is built through the unchecked `Lab::build` as before.
- **The digest stays as it was** (Bit). D6 holds it to the declarations (`tools/check_lab_state.py`, ctest
  `lab_state_declared`, over `chem_tool state`):
  - **Every member is declared.** The lint reads the members of `Item` (its spirit burner, its camera's settings),
    `Part`, `Wire`, `Rig`, a control's setting, the bench's moments, a tubing, `Lab::Impl`, and the kernel's
    `CellMeta` and `Edge` from their headers. Each must be a field of a record, or named derived with what makes it
    again (`state::derived`). 48 were derived when the lint first ran: caches, a step's workings, the host's
    settings, what the world keeps itself (a cell's seal, the room's pressure).
  - **Digested is digested.** A field declared digested is one `Lab::digest`'s code reads (through its names for
    each record's instances: `item.`, `meta.`, `e.`, `p.`...), and one declared not digested is not.
  - **Its self-test:** a member added and declared nowhere, a declaration taken away, and a digest class made wrong
    either way are each found.
  - **First tried as a play:** each field of every bench's save changed, loaded, its digest compared. Whether a
    change moves the digest depends on the bench that holds it (a cell's `gravity` moved it in one and not another:
    a change alters what the load builds), and the 78 benches took up to 27 minutes a part. The digest's own code is
    what "the digest reads it" means, and checking that takes milliseconds.
- **What the digest does not read** (found by D6; for T-LAB-2's digest made from the records). It reads the
  world's matter and energy, the remainders, the parts and the trash, and not:
  - the world's structure: a cell's kind (reservoir, rigid, layer), its reservoir's temperature, its column, its
    frozen and retired marks; an edge's column, pump and frozen mark;
  - an item's references and settings (its mouth, the edge it heats, its joint, a burner's valve and full
    conductance, a balance, a spectrophotometer, a stopper's hold, a pour's settings);
  - the bench's moments (events, notices, the notebook, goals, control settings) and the supplies.

  A change of one shows in the digest once a step has acted on it. The records (`chem_tool state`) list each.
- **How it is shown the same.**
  - Until every field is declared (177.1 to 177.3), the records write `chem-save/1` **byte for byte**. They run
    beside the hand-written code, and their output is compared at every save the tests make.
  - Then the old code goes.
  - Then `/2` comes in one phase (177.4).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 177.0 | The spec: this document, GAME_SPEC §13's save, §13.8 and §18's D6 | Done |
| 177.1 | `state.hpp`: the codecs, `Field`, `Record`; the item's records (its spirit, its camera's settings); the items written and read from them, equal byte for byte to the hand-written `/1` at every save the tests make; the old item code gone | Done |
| 177.2 | Parts, rigs, wires and controls; the bench's own state; tubings, leads, notices, goals, trash, trials, supplies, events; the five helpers' pairs retired | Done |
| 177.3 | Cells, edges, remainders and flows: the whole `/1` save made from records, byte for byte | Done |
| 177.4 | `chem-save/2`: ids, the tables' hash, the check, its printed schema, `migrate_save`; the checked-in `/1` state and a `/1` demo load and digest as before | Done |
| 177.5 | D6: every member declared or derived, and each field's digest class as `Lab::digest` reads it (`tools/check_lab_state.py`, ctest `lab_state_declared`), with its self-test; the oven's square and the C9 ledger saved (`test_state.cpp`) | Done |
| 177.6 | ARCHITECTURE, CHANGELOG, the roadmap's T-LAB-1 row and R-LAB-1's; the gate; the pre-land; the user's sign-off | Done: "Approved, land 177 and proceed" (2026-12-04) |

## Open

- (Met by Stage 544: a save on other reactions is matched by their ids and opens.) **A save on other reactions** is refused. Laying its lists by reaction in another table's order (the remainders,
  the flows, the tallies, by the ids in its head) is for when a bench or a pack brings reactions of its own (T-ED-6).

- **The digest made from the records** comes in T-LAB-2, as a digest by revision. `carried`'s keys, which hold a
  species' index, go to ids with it.
- **`lab::stated` repeats `lab::reading`'s precedence** by hand (Stage 145's session's note). It is a reading, not
  state: T-LAB-5's, where an instrument's reading and its stated error come from one component.
- **`Lab::bench()` (T-ED-2) and `chem-screen/1` (T-EXP-2)** are to be written from these records.
