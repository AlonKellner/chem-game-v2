# TDD 1207: the dev model, switched to on the screen (Stage 1207)

T-MODEL-1 of `docs/roadmap/MODELS.md` (Stage 1204's design, approved by the user on 2026-12-24): §7 (a switch with a
bench open), §8 (several models in one install), §9 (the dev model), §10's T-MODEL-1 row. GAME_SPEC §4.1 "A model",
§13.7 "Models", "A report's truth reads the model". Data only: no model's code is chosen (T-MODEL-4).

**On the official model nothing moved:** `specific_heat`'s truth is written with the tables' constants now and gives
its value to the bit; its golden record made again on the runners is the same, line for line (§5).

## 1. What was built

| What | Where | Held by |
|---|---|---|
| **A model's manifest,** `chem-model/1`: id, version (a date and a counter, `2026.12.24.1`), title, summary (what it changes, in words), base, patches. Refused, with why: another format, a key not its own, an id not lowercase, a version no date and counter, a base other than the official, a patch not `{at, from, to, why}` with finite numbers | `native/tables/include/chemdata/model.hpp`, `src/model.cpp` (`read_model`) | `test_model_switch.cpp`, the manifest's case |
| **The official model** is the build's tables, opened with no reading; its manifest is made in code (`official_model()`, `OFFICIAL_VERSION`) until T-MODEL-2 writes the version at the land | `chemdata/model.hpp` | the screen's case: listed first, `[current]` |
| **A patch applied at load** (the smallest of T-PACK-3's: a path, a value, why): the base's file read, the number at the path (a file, then keys; an array's objects by id, symbol, name or half, as `data/sources.json`'s patterns) set, the file written back (nlohmann's ordered JSON: every other value the same double, every key in its order); every other file the base's own. A `from` the base does not hold is applied and warned of (MODELS.md §10: warned of, never refused); a path naming nothing, or no number, is refused | `chemdata::patched`, `chemdata::load_model` | the manifest's case; the dev model's case (every species as the build's but aluminium's heat capacity and molten aluminium, §1.1) |
| **The dev model:** the official and one patch, `species.json/species/aluminium/thermo/cp` 24.2 to 29.04, why "the dev model: a declared change for development (the user, 2026-12-24)" | `data/models/dev/model.json` | the dev model's case |
| **Its numbers in its own registry:** a design entry for `to` and one for `from` (the official's value it replaces) in `data/models/dev/sources.json`; `data/sources.json` stays the official model's | `tools/check_sources.py` (`models`, `check_models`), `native/hosts/headless/provenance.cpp` | ctest `data_sources` (and its self-test: a model's new number, a model's folder with no registry), `data_sources_twin` |
| **The catalogue names the models installed beside the official** (`"models": ["models/dev/model.json"]`), so the host passes nothing new: the screen reads the manifests through the catalogue's reader and keeps the reader, to read a model's files when it is chosen | `data/experiments.json`; `lab::schema` (`chem-experiments/1`'s `models`), `data/schema/chem-experiments-1.json`; `Ui::experiments`; `cg_ui_experiments` (its reader by value) | the screen's case |
| **The screen's "models":** a panel of the experiments' list, as the packs' is: the installed models, the official first, the current one `[current]`, each with its summary and its patches; one chosen opens the bench again, fresh, on its tables (the reset's opening, `open_again`: its tutorial from its first step, its report anew, a pair a pair again) and says so on the top bar for 12 s of the screen's clock ("The bench opened again, fresh, on the dev model (official 2026.12.24.1 with aluminium's heat capacity +20 %)."; not the message line, which a refusal keeps until the next gesture); every lab opened after is on it (labs open on their screen's lab's tables, Stage 148). While it is not the official the top bar names it under the experiments' button ("model: dev 2026.12.24.1"). A model whose manifest is refused is listed with why and cannot be chosen. Its sets are read once and kept while the screen lives (`tables_kept`, made before the lab, gone after it) | `native/game/src/ui_models.cpp`; `ui_impl.hpp`; `ui_press.cpp` (`open_again`, the reset's body); `ui_menu.cpp`, `ui.cpp` (`Ui::locate`: `menu:models`, `models:<id>`), `ui_a11y.cpp` (its names and role); `Ui::model()` | the screen's case |
| **Report expressions read the model:** `cp(id)` (a species' heat capacity, J/mol K) and `molar_mass(id)` (g/mol) from the lab's own tables; `specific_heat`'s truth written with them | `native/game/src/notebook.cpp` (`evaluate`); `data/tutorials/specific_heat.json` | the expressions' case; §5 |

### 1.1 The patch's reach in the set: molten aluminium

The set makes molten aluminium of the solid's `"melts"` (Stage 582): its enthalpy and entropy are the solid's carried
from 25 °C to its melting point by the solid's heat capacity, and then the melting's. So the patch moves them too,
its enthalpy of formation from 5,914 to 8,989 J/mol and its entropy from 31.16 to 36.68 J/mol K. That is the model, not a leak: a heat capacity 20 % higher takes more heat to the melting point. Every
other species is the build's to the bit (the dev model's case holds it). No bench melts aluminium.

## 2. Where the dev model lives, and why there

`data/models/dev/` (its `model.json` and `sources.json`):
- **Packaged and read in play with nothing new:** `make godot-data` copies `data/` into the Godot project whole, and the
  export takes `data/*`; the catalogue's reader (`ChemLab::read_beside_catalogue`, `chem_tool`'s, the tests') reads a
  path beside `data/experiments.json`, so `models/dev/model.json` and the official's files (`species.json`, ...) are
  read as the experiments' are.
- **`data_sources` and the data's checks still pass:** a model's folder (`data/models/<id>/`) is held to its own
  `sources.json`, as `data/` is to `data/sources.json`, by both readers of the registry (`tools/check_sources.py`, and
  `chem_tool tables --provenance`, which `data_sources_twin` holds to it): the official's values are `data/` but
  `data/models/`. A model's folder with no registry, or a number of it with no entry there, fails.
- MODELS.md §8 places a shipped model "beside the game" (`res://models/<id>/`). A folder outside `data/` would need a
  copy rule, an export filter and a reader of paths outside the catalogue's folder; `data/models/` needs none of them.
  T-PACK-10's cut moves the official into `models/official/` in any case.

## 3. Measured: the highest temperature and the report on both models

The person-paced test (`test_model_switch.cpp`, the screen's case), on GitHub's runners:

| | the official model | the dev model | the official again |
|---|---|---|---|
| the cup's highest temperature (step 17) | 36.5 °C | 37.3 °C | 36.5 °C (within 0.05 K of the first) |
| the specific heat worked out from the notebook | 0.990 J/g K | 1.209 J/g K | |
| the report's truth (`cp(aluminium) mol / g`) | 0.8969 J/g K | 1.0762 J/g K | 0.8969 J/g K |
| marked | right (within 20 %) | right (within 20 %) | right |

MODELS.md §9 estimated the dev model's highest at some 37.47 °C and its answer some 1.22 J/g K, from the strict
record's 36.72 °C. A person's pace reads the cup's highest a little later than the strict run (36.5 against 36.72 on
the official model); on it the dev model reads 0.8 K higher (eight times the thermometer's 0.1 K), the answer 22 %
higher, 12 % over the dev model's truth as the official's is 10 % over its own: both marked right (tolerance 20 %).
Run: https://github.com/AlonKellner/chem-game-v2/actions/runs/51614742005.

## 4. The test

`native/tests/game/test_model_switch.cpp` (lab_tests), four cases:

| Case | What it holds |
|---|---|
| `a model: the dev model is the official model's files with its one patch applied ...` | the manifest read; the set read from `data/` with the patch: aluminium's heat capacity 29.04, every other species' heat capacity, enthalpy, entropy, molar volume and molar mass the build's but molten aluminium's enthalpy and entropy (higher, §1.1), the same reactions; no warning |
| `a model's manifest: refused where ...` | each refusal of `read_model`; a patch naming no species, or no number, refused by `patched`; a `from` the base does not hold applied and warned of; a file no patch names read as the base's own |
| `a report's expression reads its lab's tables ...` | `cp(aluminium)` 24.2 exactly on the build's tables and 29.04 on the dev model's; `molar_mass(aluminium)`; an unknown species and an unclosed call refused |
| `the screen's models: specific_heat played at a person's pace ...` | the experiment opened from the list at a person's pace (`Pupil::person`: read, reached, pressed) and played as a person plays it (`play_as_person`); its highest read and its report typed and checked; the list's "models" opened, the official `[current]`, the dev model listed with its summary and its patch; the dev model chosen: the bench opened again fresh (its first step, nothing noted, the cup empty), said, the model named on the top bar; played again, its highest higher by over half a kelvin, its report right; the official chosen again: its highest as at first, its report right, no model named |

## 5. The proof that nothing moved on the official model

- **The truth to the bit:** `cp(aluminium)` reads the build's table, whose heat capacity is `data/species.json`'s 24.2
  (the same double the literal was), and the expression multiplies and adds in the same order; the iron, copper and
  lead terms are naught on this bench either way. The expressions' case holds `cp(aluminium) == 24.2`.
- **The golden record:** `make verify-record ID=specific_heat` (on the runners): every reading byte-identical, 0 readings moved; its digest lines move from step 1. The same digests move with this stage's data reverted (the truth and the catalogue's `models` key; `chem_tool verify specific_heat --check bench/verify`, run 51616839363) and for `vacuum`, an experiment this stage does not reach (digests from step 4, 0 readings moved): the drift is main's records against the runners (main's verification failed at 89e57e771), not this stage, and no record is made or committed here (runs 51611741418, 51614619286, 51616839363). The report's line holds
  `the metal's specific heat truth` 0.8968942257801497 as before.
- **Nothing else reads the change:** the catalogue's new key is read by the screen alone; a lab opens on the build's
  tables as before until a model is chosen.

## 6. The truths survey (literal species constants in the other tutorials)

Each tutorial's report truths (`data/tutorials/*.json`) read for numbers that are a species' constant written in. Only
`specific_heat`'s is mended here (the scope); the rest are listed for the stages that take them. Expressed with
`molar_mass(id)` or `cp(id)` (or a constant the expressions do not read yet: a density, a vapour pressure), each would
follow a model that changes it.

| Tutorial | Truth (report row) | Constants written in |
|---|---|---|
| `alum` | the alum collected, the percent yield, the alum heated, the water it gave off, waters a formula | water's molar mass 18.015; burnt alum's 258.2067 |
| `ammine` | the salt collected, the percent yield | tetraamminecopper(II) sulfate monohydrate's molar mass 245.745 |
| `antacid` | what a gram of it neutralises | sodium bicarbonate's molar mass 84.007 |
| `combustion`, `combustion_ideal` | the heat the water took; the enthalpy of combustion; its share | water's heat capacity in 0.4184 (100 g x 4.184 J/g K, in kJ/K); ethanol's molar mass 46.068; the table's enthalpy 1367 |
| `dumas` | the unknown's molar mass | acetone's 58.08, cyclohexane's 84.16 |
| `hardness` | its hardness, as calcium carbonate | calcium carbonate's molar mass 100.09 |
| `magnesium_oxide` | the magnesium; the oxygen it took up; moles of magnesium per mole of oxygen | magnesium's 24.305, oxygen's 15.999 |
| `separating_funnel` | the blue solution you got back | copper sulfate's molar mass 159.6 |
| `yield` | the percent yield of copper hydroxide | copper hydroxide's molar mass 97.56 |
| `triiodide` | the iodine in each funnel's water; the share; the constant | water's density 998.2 g/L, cyclohexane's 778.6 g/L |
| `henry`, `hydrogen_volume` | P V; the CO2 dissolved; the molar volume; R | water's vapour pressure at 20 °C, 2.34 kPa |
| `calorimeter` | the heat of neutralisation | -55.84 and 8.054 kJ/mol (the neutralisation's and the bisulfate's heats) |
| `standard_addition` | iron in the sample's cuvette, by the standards | 1.467, the dithiocyanate's absorptivity over the thiocyanate's |

Beside them, 96 truths in 39 tutorials are a number alone (a literature value the official model reproduces: `beer`'s 10.23,
`heating_curve`'s 334, `vinegar`'s 4.76, ...): on another model each holds the official's, as `specific_heat`'s did. A
model that moves one needs its truth worked out from the lab, or the model's own value (T-MODEL-3's reach).

## 7. Decisions

- **Choosing a model is a fresh open of the same bench** (MODELS.md §7), by the reset's own path (`open_again`, the
  reset now calls it): the tutorial from its first step, the report anew. Carried state is a later option.
- **The journal says `choose`** for the lab placed on another model (its words are the schema's; no new one). The
  journal does not yet name the model, and a replay of a run that switched would place its labs on the build's tables:
  T-MODEL-2 (the model's id, version and hash in the save, the journal and a record).
- **A model's sets are kept while the screen lives,** each read once: a lab's species table is its set's, and labs the
  screen made (a resume point's, a pair's) may stand on it.
- **The reader is kept by the screen** (`Ui::experiments`): `cg_ui_experiments` captures the host's `read` and `user`
  by value, as `chem_tool`'s catalogue readers now capture their folder; the host's reader (`ChemLab`) lives as long as
  its screen.
- **The model is named under the experiments' button,** in the top bar's margin under its buttons: every place in the
  bar is taken.
- **A model patches the official alone** until packs (T-PACK-1): its base's files are the catalogue's folder, `data/`.

## 8. Left over

- **The exported game, not checked:** `data/optics/` holds `.gdignore` in the Godot project (Stage 212), which Godot's
  export may leave out; if it does, a model chosen in an exported game is refused with why ("its base has no
  data/optics/..."), and the list says so. The project run from the editor (`make run`), `chem_tool` and the tests
  read it. The bake (T-PACK-2) lifts it in any case.
- **REQUIREMENTS.md's R-MODEL-2 and R-MODEL-4:** Stage 1204 landed while this was built; after main was merged both rows
  say what this stage meets (R-MODEL-4 met; R-MODEL-2 partly: embedded models only, `user://models/` is T-MODEL-5).
- **`make schema` was not run** (the Mac's slots were busy): `data/schema/chem-experiments-1.json` was edited by hand to the
  generator's form for the new `models` key; the schema ctest compares the two.
- **GAME_SPEC's version** is not moved here (the land writes it).
- T-MODEL-2 (the version check and the model in the save and journal), T-MODEL-3 (the dev model's records: its reach is
  `specific_heat` and `alum`).
