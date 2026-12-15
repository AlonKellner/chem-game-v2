# TDD 478: tables loaded in play (Stage 478)

T-FND-2 of the packs' foundations (`docs/roadmap/PACKS.md` §9), after Stage 470's species by id (T-FND-1). The user
asked for it on 2026-12-14 ("Start T-FND-2, tables loaded in play"). GAME_SPEC §4.1 "A table set", §13 "A lab's
tables", §14. Meets part of R-PACK-2.

**The lab is as it was** on the build's tables: every session digest for digest, every golden record as it was (§5).
One thing moved, below anything a player or an instrument reads: 735 of the embedded optical tables' 287,855 numbers
by at most two units in their last place (§6).

## 1. What was in the way

The tables existed as generated C++ alone. `chem_datagen` was one program of 2,156 lines that read `data/`, refused
what was wrong, derived what is derived and printed source. Nothing else could read the data's files, so a species
or a reaction more needed a rebuild.

The core could already make a table in play (`SpeciesTable::make`, `Reaction::make`) and a lab could already be
opened on tables of its own (Stage 148). What could not follow such a table was everything kept beside it by the
build's index:

| What | How it was kept | Who read it |
|---|---|---|
| What a species does to light | `chem::optics::spectrum(species)` and its like: generated `switch (species.index)` functions | the scene (23 calls), a cloud's tint, the spectrophotometer's sample |
| The electrodes: half-reactions, materials, their couples, the convection at one | `chem::builtin_half_reactions()`, `builtin_materials()`, `builtin_convection()`: lists of the build | the core's circuit, `World`'s electrode check, invariant J2, the lab's kinds, circuit and save |
| A reaction's texts (what it says, why, how it is written) | lists beside the built-in reactions, found by a reaction's id | the lab's notices, the debug panel, the reports |
| Names | `string_view`s into the generated source | everything: a table made from a file's text would have pointed into text that was gone |
| A half-reaction's table | a pointer to the table it was made over | `on_metal`: a copy of the table (a variant table, Stage 362) left it pointing at the first |

## 2. What the stage does

| Rule | Where | Held by |
|---|---|---|
| **The data's reader is a library** (`chem_tables`, namespace `chemdata`): `load_tables(files, why)` makes a `TableSet` (the species table, the reactions, each with its texts, the electrodes, the media) or refuses with the reason datagen gave. Files reach it through a `Reader` (a function from a name to a text): a folder (`directory`), a host's texts, later a pack's zip | `native/tables/` (`chemdata/tables.hpp`; `src/tables.cpp`: species, solution model, reactions, electrodes; `src/media.cpp`: optics) | `test_table_set.cpp`; ctests `datagen_refuses_*` (the same refusals, now the library's) |
| **`chem_datagen` is that reader and a printer.** The embedded tables are the loader's output | `native/datagen/datagen.cpp` (2,156 lines to 595) | §5: the generated tables against the base's |
| **A table carries what goes with it:** `SpeciesTable::media()` (what its species do to light, by its own index) and `SpeciesTable::electrodes()` (half-reactions, materials, convection), each given once and shared by the table's copies | `chem/species.hpp`, `chem/optics.hpp` (`Media`, `MediaDef`), `core/src/media.cpp` | `test_species.cpp` (three cases); `test_table_set.cpp` |
| **A table owns its names:** `SpeciesTable::make` copies every name its rows view into one text the table and its copies share | `core/src/species.cpp` | `test_species.cpp`: the texts it was made from overwritten |
| **A half-reaction knows its metal's side of itself;** it points at no table | `HalfReaction` (`solid_`) | `test_species.cpp` |
| **A reaction carries its texts** (`Reaction::texts()`), kept by a reaction made again of it (a variant table's, a bench's law). One with none is said by the built-in texts of its id, as since Stage 148 | `chem/species.hpp` (`ReactionTexts`); `lab/tables.hpp` (`written_terms`, `reaction_note`) | `test_table_set.cpp`; `test_tables.cpp` (Stage 148's, unchanged) |
| **The core and the lab read them by the table they work on,** never the build's: the circuit, the electrode check, J2; the scene, a cloud, the spectrophotometer, the kinds, the save | `core/src/circuit.cpp`, `world.cpp`, `invariants.cpp`; `game/src/optics_scene.cpp`, `cloud.cpp`, `spectro.cpp`, `lab_views.cpp`, `kinds.cpp`, `lab_circuit.cpp`, `lab_save.cpp`, `lab_step.cpp`, `lab_knobs.cpp` | ctest `game_tables` (`tools/check_game_tables.py`, extended: no call of the build's per-species optics, electrodes or texts under `native/game` outside `tables.cpp`) |
| **A lab opens on a set through the C API:** `cg_tables_new`, `cg_tables_add` (a file's name and text: the library reads no files), `cg_tables_load`, `cg_tables_species_count`, `cg_tables_reaction_count`, `cg_tables_hash`, `cg_tables_free`; `cg_lab_open_on(tables, bench)`. The lab keeps its set alive | `chem_api.h` | `capi_c_smoke`; ctest `chem_tool_tables_in_play` |
| **`chem_tool run\|bench SESSION --tables DIR`** plays a session on a set read then from a folder | `hosts/headless/run.cpp` | ctest `chem_tool_tables_in_play`: the pressure session against the record the build's tables made |
| **A lab is opened on a set that begins as the build's:** the build's species first, id for id in their order, the set's own after them; else refused with the first out of place | `lab::begins_as_builtin` (`lab/tables.hpp`), `Lab::Impl::take_tables` | `test_table_set.cpp`: a species put first, two swapped |
| **The reader computes as the kernel does:** `chem::portable`, never libm | `native/tables/` | ctest `tables_no_libm`; `tables_no_engine` |

## 3. Decisions

- **What is the table's and what is the build's.** A species' optics go with its table. The named things that are no
  species (a surface such as steel, an emitter, a wall's material, a scatterer, a flame's long-wave rows) are the
  lab's furniture: they stay the build's (`chem::optics::surface(name)`) until vessels and instruments are data
  (T-PACK-6). The observer (CIE 1931, D65) and the conduit's law (`data/flow.json`) are the engine's and stay
  embedded; the library reads them for datagen alone (`load_observer`, `load_flow`).
- **Two readings of the build's media remain in the lab, both named:** the long-wave range's water and glass
  (`lwir_media()`, Stage 148's exception) and the colour reader's samples (`colour.cpp`, by `builtin::` ids). Both
  go through `lab::builtin_table().media()`.
- **Attached, not a member.** The media and the electrodes are large and read-only; a table holds each by a shared
  pointer, so the lab's copies and variant tables cost nothing more and cannot drift from the table they were made of.
- **The texts on the reaction, not beside the list.** A list beside the reactions has to be found again by id from
  every place that holds a reaction; a reaction with its texts cannot lose them. The built-in list stays for a
  reaction that carries none (a table made by hand in a test).
- **Portable math in the reader.** The reader ran `std::exp`, `std::log` and `std::cos` at build (a Gaussian band,
  a contact angle). Read in play those differ by platform in the last place, so a set read on Linux would not be the
  Mac's. It uses `chem::portable` now, as the lab does since Stage 257. This is what moved the embedded optics (§6).
- **A zero is nought.** `data/species.json` writes two heat capacities as `-0.0` (phenolphthalein's and methyl red's
  neutral forms). Printed and compiled, the build's table held `+0.0`; read in play it held `−0.0`. The reader adds
  `0.0` to each thermodynamic number, so both are `+0.0`. Found by the bit comparison of §5.
- **Numbers in the classic locale.** A table's cells were read by `std::stod`, which follows the program's locale: a
  host with a decimal comma would have read other numbers. They are read through a stream in the classic locale.
  (JSON's numbers are nlohmann's, which already are.)
- **A file that is not JSON is refused by its name.** The parser's own words named no file: enough for a build, not
  for a set a player's folder gives.
- **The host hands texts over.** The C API's rule is that the library reads no files (§14): a host adds each file by
  name. `chem_tool` reads a folder's `.json` files and its `optics/` folder.
- **A set is not state,** as a table was not (Stage 148): a save names its species and reactions by id and their
  hash, and loads on any set that has them.

## 4. A set the build does not have

`test_table_set.cpp` reads the data's files with three of them changed as they pass through the reader: two gases
(nitrogen dioxide and dinitrogen tetroxide, with their formation enthalpies, entropies and heat capacities), the
equilibrium between them with its own notice and explanation, and a band the brown gas absorbs.

- The set loads: 220 species, 145 reactions; the build's species keep their places and the two come after them.
- The build's own tables refuse the bench (they know no such species); a lab on the set opens it.
- A flask of 4 mmol of the dimer, left open 20 s and stoppered, holds 1.980 mmol of the brown gas and 1.912 mmol of
  the dimer among 14.38 mmol of gas at 24.90 °C and 101.42 kPa after two minutes: `p(NO2)² / p(N2O4)` = 0.14453911
  bar against `exp(−ΔG/RT)` = 0.14453911 from the set's own numbers. Nitrogen is kept to 1e-9, every invariant
  checked.
- The debug panel says the set's explanation. The brown gas absorbs by the set's media (the build's have nothing at
  its index).
- Its save loads on the set and is refused on the build's tables.

Its numbers are a test's, not the game's: they enter no file of `data/`.

## 5. The proof that nothing moved

| What | How | Result |
|---|---|---|
| The generated tables | `chem_datagen` of the stage's base and of the stage, built with the build's flags, each run on `data/` | `builtin_ids.hpp` and `builtin_flow.cpp` the same bytes. `builtin_tables.cpp` the same bytes from its first species to the end of its reactions (species, ions, the solution model, the liquids, the reactions) but in two lines, where a heat capacity written `-0.0` is printed `0` for `-0` (the same number once compiled: §3); after them its electrodes are in a new form (§2). `builtin_optics.cpp` in a new form: compared value by value below |
| Every optical value | a dump of each species' kind, spectrum, lines, fine rule, index, density, extinction, refraction and long-wave rows, every named entry and the observer (287,855 numbers), from the base's functions with the portable math and from the stage's `Media` | the same bits |
| A set read in play against the build's | `test_table_set.cpp`: every field of every species, the solution model, every reaction and its rate law, the texts, the electrodes, the media, each number by its bits | the same (after §3's zero) |
| The sessions | `make sessions-check`; `test_table_set.cpp` plays both on a set read in play against their records | both reproduce their record, digest for digest, either way |
| Benches with electrodes and a spectrophotometer | `test_table_set.cpp`: galvanic cell, electroplating, Beer's law, Kc, stepped side by side on a set and on the build's tables | digest, report and save the same |
| The golden records | every experiment's strict run against its golden record, on the runners (`make remote-check RE=verify_golden`: Linux against the Mac's records) | all 82 entries passed |
| The commit gate | `make gate` | passed: the core, ctest's fast tier, the Godot suite, the goldens |
| The sanitizers | on the runners, under ASan and UBSan: the kernel's tests (`make remote-check AREA=core ASAN=1`) and the tables' lab cases (`LTC="table set*,tables*" ASAN=1`) | passed: 688 entries, and the lab cases |

## 6. What did move

The reader's change from libm to `chem::portable` moved 735 of the 287,855 embedded optical numbers: 352 of the
species' spectra, 135 of the surfaces', 248 of the emitters'. Each by at most two units in its last place (the
largest relative change 3.9e-16). No digest reads them (a lab's state holds no spectrum); a spectrophotometer's
reading and a pixel do, eight or more orders below their resolutions. The gate's entries and both sessions passed on
them before anything else of the stage was written.

## 7. Phases

| Phase | What | Status |
|---|---|---|
| 478.1 | The portable math in the reader, measured alone: the tables' bytes, the gate, the sessions | Done |
| 478.2 | The core: a table's names owned, its media and electrodes attached, a reaction's texts, a half-reaction without its table; the circuit, the electrode check and J2 by the table | Done |
| 478.3 | `chem_tables`: `load_tables`, the media, the observer and the flow law; `chem_datagen` a printer of it | Done |
| 478.4 | The lab by its table: the scene, clouds, the spectrophotometer, the kinds, the circuit, the save, the texts; `tools/check_game_tables.py` extended | Done |
| 478.5 | The C API (`cg_tables_*`, `cg_lab_open_on`) and `chem_tool --tables` | Done |
| 478.6 | Tests: `test_table_set.cpp` (six cases), `test_species.cpp` (three), `capi_c_smoke`, ctests `chem_tool_tables_in_play`, `tables_no_libm` | Done |
| 478.7 | The proofs of §5; the commit gate here and CI's on the first commit; every golden record and the sanitizers on the runners | Done |
| 478.8 | The user's sign-off | — |

## Open

- **A set's first species are the build's, in the build's order.** The lab still names species by the build's
  index in 46 places (`builtin::water`, the room's air, a thermometer's mercury, a burner's fuel, glass). So a set a
  lab is opened on holds the build's species first and in order, its own after them, and a lab refuses one that does
  not (§2). A set can add; it cannot yet leave out or reorder. Roles in place of names are T-FND-4's, and the lab's
  named species T-PACK-10's first part.
- **An isomer added by a set makes a formula ambiguous for every equation that used it.** `C2H6O(l)` names ethanol
  while ethanol alone has it (Stage 470); a set that adds dimethyl ether as a liquid would have every such equation
  refused until it names ethanol by id. Names looked up pack by pack are T-PACK-1's.
- **The named optics, the observer and the flow law are the build's** (§3). A pack's surface or lamp is T-PACK-6's
  and T-PACK-11's.
- **Closed by Stage 504** (`docs/TDD_504_REFRACTOMETER_BY_TABLE.md`)**: the refractometer (Stage 474) read the build's
  media.** Its `refraction.cpp` was queued to land beside this
  stage, written before a table had media, and is let through by name (`PENDING` in `tools/check_game_tables.py`). On
  the build's tables its reading is the same; a set's own species has no index there. To move to `table.media()`, and
  the exception out, once both are on main.
- **No screen opens on a set yet:** `cg_ui_open` is on the build's tables. The pack manager and the bake (T-PACK-2,
  T-PACK-13) bring it; the bake is also where a set is cached by its hash rather than read at each open (reading
  `data/` takes some 40 ms on this machine).
- **A set is read whole.** Merging several packs' files, patches and provenance are T-PACK-2, T-PACK-3 and T-FND-3.
- **The build's free functions stay** (`chem::optics::spectrum(species)`, `chem::builtin_materials()`): the core's
  tests and the tools call them. They answer by the build's table's media and electrodes, so there is one copy.
