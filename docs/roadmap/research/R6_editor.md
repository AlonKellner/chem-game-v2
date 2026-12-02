> **Research notes, Stage 141 (2026-12-02).** Gathered by a research agent for the roadmap set (`../README.md`) and kept
> as written: not reviewed line by line. Claims marked [unverified] or (verify) were not confirmed at their source;
> nothing here enters `data/` until its row is verified (`docs/DATA_SOURCES.md`). File:line references are to main at
> e4a9352 (GAME_SPEC 0.137.1).

# R6: An authoring editor for chem-game-v2 (research)

Tree read: `.claude/worktrees/stage-139` at `e4a9352` (main after Stage 134, GAME_SPEC 0.137.1). All paths below are relative
to that tree. Nothing was built or run. External sources are given as URLs. Note: the web-search budget ran out partway
through; Beyond Labz, Labster, ChemCollective, Model ChemLab, PhET, Factorio and Minecraft were covered before that, and
the schema-library pages were fetched directly. General modding editors (Bethesda Creation Kit, Steam Workshop,
Paradox) are described from general knowledge and are marked so.

---

## 0. Summary

- **Every loader is hand-written over nlohmann::json 3.11.3** (`native/extern/nlohmann/json.hpp:3`; `using json` at
  `native/game/src/lab_impl.hpp:42`, `conditions_json.hpp:16`, `tutorial.cpp:17`). None uses `NLOHMANN_DEFINE_TYPE` or
  `from_json`. Keys are read ad hoc with `at` / `value` / `contains` / `number(j, key, fallback)`.
- **How strict they are differs.** Conditions, check objects, step objects, editor patterns, part and rig patterns,
  and play steps reject unknown keys. The bench (top level and items), the tutorial's top level, report and result
  items, the catalogue entries and **every lab command** ignore unknown keys. `number()`
  (`lab_impl.hpp:421`) also falls back silently when an optional key has the wrong type: `"loss": "0.3"` gives 0.5
  with no error. An editor cannot rely on the loader to catch a typo in a bench or a command.
- **No schema exists.** The fix that keeps the loader and the schema from drifting: one C++ descriptor per format
  (key, type, required, range, units, doc, which kinds it applies to). The descriptor drives a generic strict key
  check inside the loader and emits JSON Schema 2020-12 from `chem_tool schema`. A ctest compares the emitted schema
  with a checked-in `data/schema/*.json` (a golden), and a second ctest fails when the loader reads a key the
  descriptor does not declare. Libraries that derive a schema from structs exist (reflect-cpp
  `rfl::json::to_schema<T>()`, glaze `glz::write_json_schema<T>()`), but adopting one means rewriting every loader. The
  descriptor table is the smaller step.
- **What stays C++-only:** the 66 commands, the ~45 condition keys, the expression language, item kinds, glassware
  shapes, lamp gases, and the species and reaction tables (compiled in by `chem_datagen`, with a `static_assert`
  balance proof). The core can already build a `SpeciesTable` and `Reaction`s at run time (`SpeciesTable::make`,
  `Reaction::make` check balance at run time too). So run-time species and reactions are *feasible*. Four things stand
  in the way: species ids are `std::string_view` into static storage; a save stores a species *count* and relies on
  "tables grow only at their end"; `builtin_species()` is a process-wide singleton read everywhere; and the optics
  (absorption spectra), solution and liquid data per species are compiled in too.
- **Recommended editor shape:** a native in-game editor drawn by the existing `Ui` (as the part, goal and notebook
  editors are), driven by the same commands a player uses ("author by arranging, then save state": the Beyond Labz
  model), and emitting `chem-bench/2` + `chem-tutorial/1`. It must be tested through `Ui::locate` like everything
  else. A Godot editor plugin is ruled out by the thin-host rule (the GDScript budget is at exactly 300/300 lines).
  A separate tool is a reasonable *later* companion (a validator CLI: `chem_tool check-pack`), not the editor.
- **Automatic testing of authored content:** the `pupil` harness (`native/tests/support/pupil.hpp`) already plays a
  tutorial to its end three ways, from its own gestures alone. Generalising it into `chem_tool verify <pack>` (strict,
  person-paced, free, plus every `one_of` choice and the ends of each `[lo, hi]` range) gives a "publishable" gate.
- **The hidden truth leaks** five ways: the always-on debug panel, `cg_lab_report`/`cg_ui_report`, the tutorial card's
  "now 1.509 g" for species checks, the monitor or part editor offering what a vessel holds, and the bench file
  itself (the `one_of` list + seed are deterministic). A "sealed" mode is needed for assignments.

---

## 1. Every key each loader reads

### 1.1 Bench: `chem-bench/2` (`Lab::open`, `native/game/src/lab.cpp:29-707`)

Parse: `json::parse(bench_json, nullptr, true, true)`, **comments allowed** (`lab.cpp:32`). Format must be
`chem-bench/1` or `chem-bench/2` (`lab.cpp:37-41`). `/1` is a 12x4 grid of cells (`lab.cpp:43-48`). Any exception is
turned into "the bench is malformed: ..." (`lab.cpp:568-571`).

**Top level**

| key | type / default | where | validation |
|---|---|---|---|
| `format` | string, required | 37 | `chem-bench/1` or `/2` |
| `note` | string | not read by Lab::open | ignored (stripped by `converge.cpp:76` for a session's commands) |
| `room` | object, required | 59 | see below |
| `readings` | `"truth"` (default) or `"instruments"` | 103-110 | string, one of two |
| `seed` | unsigned integer, default 0 | 111-117 | `is_number_unsigned` |
| `grid` | `[cols, rows]`, default 56x30 (`lab_impl.hpp:556`) | 118-124 | each >= 1 |
| `items` | array, required | 126 | see below |
| `goals` | array of `{id, name, slot, terms}` | 663-683 | id non-empty; name string; `slot` 1-6 (`lab_items.cpp:422`); `terms` 1-8 (`lab_items.cpp:368-406`); no shared id or slot, and the id differs from every item's |
| `setup` | array of commands | 692-705 | each must run (`Lab::command`), else "the bench's setup ...: why" |
| `template` | bool (internal) | 631 | set by the loader for a supply's one-item bench |

**`room`**: `celsius` (required, `lab.cpp:60`); `kpa` (default 101.325, must be 1-1000, `63-67`); `air_mol` (default
1000, `71`); `co2_ppm` (default `ROOM_CO2_PPM`, must be 0-100000, `74-78`).

**Item, every kind**: `id` (required, unique, and must not be `"tray"`, `128-136`, `570-574`) and `kind` (required, `133`).
An item **without `at` is a supply** (a template in the cabinet; `138-145`). It is built later as a one-item bench in
the same room, with `readings`/`seed` copied (`636-660`). `at` is `[col,row]` and must stand on the grid, clear of
others (`157-165`). `size` is `[w,h]`, each >= 1 (`149-156`); the default comes from `default_size(kind, volume_ml,
coolant, glassware)` (`lab_impl.hpp:443+`).

**Item kinds** (the closed set is in the error message at `lab.cpp:280`; the full list includes `lamp`, `oven`,
`spirit_burner`):

| kind | keys read (default) | lines |
|---|---|---|
| `lamp` | `gas` (must be one `data/lamps.json` has lines for: H, He, Hg, Ne), `on` (false) | 173-188 |
| `oven` | `celsius` (110), `conductance` (0.3), `on` (true) | 189-198 |
| `spirit_burner` | `fuel_g` (30; must fit 0.9 of its bottle), `glass_g`, `radiant_fraction` (from `flame::spirit()`) | 199-245 |
| `burner` | `celsius` (required), `conductance` (required) | 246-252 |
| `viewer`, `thermal` | none | 253-258 |
| `balance` | `model` (default: the first of `data/instruments.json`, must exist) | 259-269 |
| `spectrophotometer` | `nm` (600; within the model's range) | 270-279 |
| `vessel`, `balloon`, `stopper` | see below | 281-564 |

**vessel / balloon / stopper**

- `label` must be a string (`285-289`). `celsius` is read for a vessel only, and must be > 0 K and < 5000 K
  (`168-172`).
- stopper: `hold_n` (30), `bore_mm` (0), `bore_length_mm` (30), `lid_mm` (0); non-negative, and a bore needs a length
  (`291-302`).
- balloon: `capacity_ml` (3000) (`303`).
- vessel: `volume_ml` (required, `304-305`); `glassware` (must exist at that nominal size, `glass::find`, `307-317`;
  with glassware, `wall_mm`/`floor_mm` are refused, `318-321`).
  - thermometer glassware: refuses `contents`/`layers`/`sides`/`one_of` and comes filled with mercury (`322-330`,
    `478-482`).
  - syringe: `plunger_ml` (0 to nominal), `capped` (`331-341`).
  - chamber (bell jar): `capped` (`342-344`).
- `layers`: an array, top down, only with glassware (`360-368`). At most 1 + the layers built; no `contents` beside it
  (`455-463`).
- `sides`: `{share (0.5, strictly 0-1), left: [...], right: [...], divider (false), held (false)}`. Not with `layers`,
  not on a syringe (`371-399`).
- `wall` (required, a wall species: `401-405`) and `wall_g` (required, `406`).
- `loss` (0.5). Refused when the wall species owns its outside (Stage 53, `421-425`).
- `wall_mm`, `floor_mm` (0, non-negative, `446-451`).
- `contents` | `one_of` (mutually exclusive, `483-488`). `one_of` is a non-empty list of contents objects, one picked
  by `instruments::share(seed, id+":one_of")` (`488-503`).
- `coolant`: `{celsius, conductance}`, both required (`553-557`).
- **contents object**: `{ <species id>: {mol | g, particles?} }`. `mol` or `g` is a number or `[lo, hi]`, drawn once
  from `seed` with the key `item.id + ":" + species` (`lab_impl.hpp:425-439`). The species must exist and must not be
  a wall species (`510-514`). A layer under the top holds no gas (`515-518`). `particles` is an integer (`521-523`).
  Unknown keys inside an amount are ignored. With `mol` absent, `g` is required: a missing one throws and becomes
  "malformed".
- After the items: amounts must fit the integer range (`572-575`); the bench must settle to its fast equilibria
  (`build_settled`, `577-581`); syringes and bell jars must fit (`585-600`); thermometer stems must be laid (`603-613`);
  each supply's template must open (`616-662`).

**Data survey** (74 benches in `data/benches/`). Top-level keys used: format, note, readings (35, all "instruments"),
seed (39), grid, room, items, goals (1), setup (4: `tubing`, `heat`, `attach`, `tube`, `stand`). Item keys used: id,
kind, glassware, volume_ml, wall, wall_g, at, label, contents, model, nm, celsius, conductance, hold_n, loss,
capacity_ml, wall_mm, floor_mm, coolant, plunger_ml, capped, sides, gas, fuel_g, one_of (5), bore_mm, bore_length_mm,
lid_mm, layers. Kinds: vessel 410, burner 25, balance 19, spectrophotometer 8, stopper 7, lamp 4, balloon 3, viewer 3,
thermal 1, oven 1, spirit_burner 1. Amount keys: g 311, mol 210, particles 62. 11 amounts are `[lo, hi]` ranges.
Never used in data: `size`, `on`, `glass_g`, `radiant_fraction`, `sides.divider`/`held` (only in tests).

### 1.2 Tutorial: `chem-tutorial/1` (`Tutorial::open`, `native/game/src/tutorial.cpp:340-509`)

Parse: `json::parse(text, nullptr, false)`. **No comments, and no exceptions** (`341`).

| key | rule | lines |
|---|---|---|
| `format` | `chem-tutorial/1` | 346 |
| `title` | default "Tutorial" | 352 |
| `steps` | non-empty array | 353-394 |
| `fails` | checks (`text` = what went wrong) | 395 |
| `goal` | checks, all must hold at the end | 395 |
| `report` | items (below) | 399-455 |
| `results` | items (below) | 456-504 |
| `bench`, `note` | **not read** (in data, `bench` is a relative path for people: `data/tutorials/vacuum.json:5`) | - |

Unknown top-level keys are ignored.

- **Step** (strict keys: `part`, `title`, `text`, `why`, `checks`, `play`; `361-370`). Requires `title`, `text` and
  `checks`, and the checks must be non-empty (`376`). `part` carries on to later steps until another names a part
  (`371`). `play` is a list of gestures; `null` or absent means none, and then every check of the step is a wait
  (`380-392`). The data has 35 `"play": null`.
- **Check** (strict keys: `text`, `when`, `wait`; `193-208`). `wait` is a bool.
- **Gesture**, exactly one key (`226-242`): `{"click": target}`, `{"drag": [what, to]}` or `{"type": text}`. A target
  is any non-empty string. **It is not checked against the `Ui::locate` vocabulary at open**: a misspelled target is
  found only when a play misses it (`Play::missed`, `play.cpp:122-128`) or a pupil REQUIREs it (`pupil.hpp:47-49`).
- **Report item, choice form** (`400-427`): `{label, choices: [{label, truth}] (>= 2), single?, why?}`; `predict` is
  refused here. Each choice's `truth` must evaluate now, or fail only for a reason that is allowed (division by zero,
  "has none now", "not defined"; `416-422`).
- **Report item, numeric form** (`428-454`): `{label, unit?, truth, tolerance > 0, ideal?, relative?, why?,
  predict?}`. `truth` is validated the same way (`447-453`). A non-number `ideal` is silently dropped (`438`).
- **Result** (`456-504`): `{label, quantity: {item, what, measure?}, show?: [start|least|most|now]}` (default
  `["now"]`), or `{label, item, species, show?: [g|purity|gas_share|crystals]}` (default `["g"]`).
- **Bench validation at open**: every item a condition names must be on the bench, among its supplies or among its
  tubings (`conditions_json.cpp:13-26`). Species must be in the tables (`:46-48`); goals must be the bench's
  (`:213-219`). Truth expressions must name what is there (`tutorial.cpp:418,449`).

Survey (68 tutorials): 772 steps; 660 with `play`; gestures: click 1222, drag 461, type 195. Report items 139 (31
choice), results 66.

### 1.3 Condition keys (`CondReader::cond`, `native/game/src/conditions_json.cpp:150-334`; struct `conditions.hpp:100-133`)

**Strict: an unknown key fails** ("a condition has no key ...", `:308`).

- Item and place: `item`, `place` (cabinet | bench | on | under | outbox | in), `stands_in`, `probe_on`, `on`,
  `under`, `drains_to`, `selected`.
- Notebook: `logging`, `recorded`, `recorded_count` (int >= 1), `noted`, `noted_count`, `noted_value`.
- Flags: `submitted`, `stirred`, `lit`, `capped`, `pumping`, `caught_up`, `divided`, `burst`, `conserved`, `broken`,
  `goals_met`.
- Goals: `slot` (1-6), `goal` (must be a bench goal).
- Numbers: `valve_at_least`/`valve_at_most`, `above_c`/`below_c`, `liquid_above_ml`/`liquid_below_ml`,
  `above_g`/`below_g`, `purity_above`, `speed_at_least`.
- Species: `species` (must exist; needs one of above_g / below_g / purity_above, and the reverse), `holds_only` (list
  of species).
- Comparison: `quantity: {what, measure? (default "g"), item?}` with strict keys; `compare` (above, below, at_least,
  at_most, reaches, between, outside; `conditions.hpp:52`); `value` | `values: [lo, hi]` (two values for
  between/outside, `:268-281`). A quantity needs an item (`:282-284`).
- Signals: `part: {id, kind, what, measure, item, compare, value_at_least, value_at_most, watching, signals, ringing,
  rang}` (strict, `:53-95`); `wire: {from, to}` (at most two keys; **the names are not validated**); `rig: {from, item,
  control, on_at_least, on_at_most, off_at_least, off_at_most, on_leaves, off_leaves, change}` (strict, `:97-134`;
  `item` is not checked against the bench, because a timer made in play may be named).
- Logic: `all`, `any` (non-empty lists), `not` (one condition).
- Rules across keys: a per-item key needs `item` (`:286-290`).
- Tutorial-only keys (`tutorial.cpp:105-153`, through `extra_key`): `predicted` (int >= 1), `calculated` (string:
  mass, moles, solution, dilution, reaction, plan; **not validated against that list**), `lights_at_most`,
  `lights_at_least` (0 < x <= 1), `editor: {editing, item, what, measure, control, compare, value_at_least,
  value_at_most}` (strict, `156-191`).

Survey of keys used in data (counts): item 731, quantity/compare 272, value 211, below_g 125, species 195, recorded
105, under 90, all 71, values 61, recorded_count 60, on 57, stirred 49, place 40, above_c 34, logging 28,
valve_at_* 27-28, below_c 26, noted 26, predicted 25, not 22, conserved 18, part 15, speed_at_least 15, editor 12,
submitted 12, noted_count 9, liquid_*_ml 8, noted_value 8, any 5, probe_on 5, stands_in 5, calculated 5, slot 4,
goal 3, capped 3, pumping 3, caught_up 3, burst 2, lit 2, rig 2, drains_to 1, wire 1, holds_only 1, selected 1,
divided 1, lights_* 1.

**The truth expression** (`notebook.hpp:33-38`, parser `notebook.cpp:~120-315`): numbers (with exponent), `+ - * /`,
parentheses, unary minus, `log10( )`, `ln( )`, `sqrt( )`, and quantities `item.what[.measure]` (measure defaults to
`g`). Division by zero is refused, and a non-finite result is refused.

### 1.4 Catalogue: `chem-experiments/1` (`Ui::experiments`, `native/game/src/ui.cpp:513-604`)

- The top level needs `format` and a non-empty `experiments` array (`516-520`). `note` is ignored.
- Entry: `id` and `title` (strings, required), `summary`, `keywords` (a list of strings, `535-547`), and either
  `bench` (inline object, or a path read by the host's `read`) with an optional `tutorial` (object, path or `null`),
  or `scene` (`"prism"` | `"tubes"`, with no bench and no tutorial; `565-571`).
- Ids are unique (`575-580`). **Every entry is opened now, and the whole catalogue is refused if one fails**
  (`586-597`). There is no other per-entry metadata (no version, author, prerequisites, group or difficulty).
- Data: 75 entries (73 with bench+tutorial, 2 scenes); keys used are only id, title, summary, bench, tutorial, scene.
- Companion: `chem-progress/1 {format, done: [ids]}` (`ui.cpp:624-645`). Progress is keyed by the experiment id
  alone, so a renamed id loses progress.

### 1.5 Lab commands (`Lab::Impl::run`, `native/game/src/lab_commands.cpp:6-2580`; entry `Lab::command`, `2582-2602`)

A command is `{"do": name, ...}` (`8-11`). **Unknown keys are ignored**; an unknown `do` gives "there is no command"
(`2577-2579`). A command that names a supply none of whose copies is out takes one out, and is rolled back from a save
if refused (`2593-2600`, `2620-2628`). While something is in the trash, only some commands run (`14-21`). Keys per
command, extracted per dispatch block (line = the `if (what == ...)`). A helper may read a little more.

| line | command(s) | keys |
|---|---|---|
| 22 | wait | seconds |
| 27 / 52 | wait_until | rings, timeout / item, species, below_g, above_g, below_c, above_c, timeout |
| 102 | take | supply, at |
| 135 | place | item, at |
| 228 | move | items, by |
| 325 | part | kind, at, in, id |
| 359 | scrap | part |
| 372 | sense / unsense | part, item |
| 406 | set | part, seconds, level, item, contains, says, writes, what, measure, target, speed (gentle/normal/fast), compare, values, value |
| 543 | wire / unwire | from, to |
| 573 | rig / unrig | from, item, control, on, off, change |
| 642 / 711 | circuit / uncircuit | parts, id / circuit |
| 759 | reset | timer |
| 767 | ack | alarm |
| 782-785 | stow | item (an item or a part) |
| 808 / 865 / 885 | trash / empty_trash / restore | item / none / item |
| 933 / 993 | heat / unheat | burner, vessel / burner |
| 1025 | weigh / insert | vessel, onto |
| 1121 | unweigh / remove | balance / spectrophotometer |
| 1139 | tune | spectrophotometer, nm |
| 1153 | holder | spectrophotometer, celsius |
| 1174 | stand | item, in |
| 1270 / 1288 | blank / tare | spectrophotometer / balance |
| 1301 | flame_test | burner, from |
| 1354 | valve | burner, to |
| 1379 | light / snuff | burner |
| 1407 / 1425 | stir / divider | vessel, on |
| 1451 / 1459 | hold, invert / unpour | item, over / item |
| 1470 / 1493 | cap / pump | item, to / item, on |
| 1517 / 1605 | pour / pour, tip | from, to, rate, all, ml, about, gentle / from, to, all, ml, species, g, about |
| 1734 | probe | viewer, at, on |
| 1781 | frame | item, home, room |
| 1807 | thermal | item, reflected_c, markers |
| 1866 | plunger | item, free, lock, ml |
| 1914 / 1959-1967 | tubing / untube, tube | path, fill, closed, id, bore_mm / tubing, item, to |
| 2045-2050 / 2225 | attach / detach | item, to / item |
| 2282 | note | label, value, unit |
| 2296 | record / log / unlog / erase | entry, label, every |
| 2345 | fill | item, from |
| 2407 / 2427 | under / undrain | item, of / of |
| 2439 | goal / ungoal | name, terms, slot |
| 2480 | submit | item, slot |

That is 66 command names. A bench's `setup` may use any of them.

### 1.6 Session `chem-session/1` (`native/hosts/headless/run.cpp:100-230`)

`{format, note, bench (a path relative to the session), script: [command + optional "note"]}`. The runner strips
`note` (`152-154`), runs each command through `cg_lab_command`, and records `{i, do, step, digest}` per line
(`161-167`). `--record`/`--check` compare with the golden records in `data/bench/sessions/`. A refused command or
unconserved totals fail the run.

### 1.7 Play `chem-play/1` (`native/game/include/lab/play.hpp:13-25`, `Play::read` `native/game/src/play.cpp:50-101`)

Strict keys per step: `to` (a locate name or `[x,y]`), `frames` (int >= 1), `button` (click, right, down, up), `mark`,
`do` (a command object), `zoom` (> 0), `shot`, `type`. Anything else fails "a step's ... is not read" (`95-97`).

### 1.8 Others an editor touches

`chem-save/1` (`lab_save.cpp:35-...`, the load at `:360+`) stores `build` and a **species count**, and accepts a save
made with fewer species ("the tables grow only at their end (Stage 43)", `lab_save.cpp:~379-384`).
`chem-pictures/1`, `chem-picture-keys/1` (`ui.cpp:259-319`): supply pictures keyed by `RENDERER_KEY` and a picture key.
A missing picture can be captured at run time (`cg_ui_set_capture_ahead`, `chem_api.h:340-357`), so user content does
not *need* a build step for pictures.

### 1.9 Every validation that exists today (inventory)

1. JSON well-formedness and format string, per loader (above).
2. The bench: structural and range checks listed in 1.1; species exist and are not walls; glassware exists at that
   size; balance model exists; lamp gas exists; amounts fit int64 quanta; the world settles (`build_settled`);
   plungers and stems fit; each supply opens alone; goals are well-formed; setup commands run.
3. The tutorial: strict step, check, condition and gesture shapes; items, species and goals named exist; truth
   expressions parse and name what exists; result quantities are valid (`valid(Quantity)`, `conditions.hpp:49`).
4. The catalogue: unique ids, and every bench and tutorial opens.
5. The play: strict keys at read; a missed target and a refused command are reported while playing.
6. The data tables (build time): `chem_datagen` refuses unbalanced reactions, unknown species, bad formulas and
   kinetics inconsistencies (the ctest list `DATAGEN_REFUSALS`, `native/CMakeLists.txt:384-399`), plus a
   `static_assert(all_balanced(...))` in the generated C++ (`datagen.cpp:997`).
7. Data provenance: `tools/check_sources.py` (ctest `data_sources` + `data_sources_self_test`). Every numeric leaf under
   `data/` must match an entry in `data/sources.json` (measured: tests + doc phrases; calibrated: why + doc; design:
   why). Stale entries, missing tests, missing doc phrases and wildcards that hide new items all fail
   (`check_sources.py:1-12`). Today: 331 entries (166 measured, 74 calibrated, 91 design), 17 of them for benches and
   tutorials, mostly `design` with `**` globs (e.g. `benches/complexes.json/**`).
8. The run-time invariants (GAME_SPEC §18) on every checked step. A tutorial's `conserved` check and the
   experiments' tests read `view().conserved`.

**Gaps an editor must close:** the unknown keys listed above; wrong-typed optional numbers (`number()` fallback); gesture
targets; `calculated` values; `wire` names; `rig.item`; the report's unit and its semantics; an empty `label` on a
vessel under `readings: instruments` (it would show nothing); a tutorial whose steps are impossible (only playing it
finds this).

---

## 2. Draft JSON Schema outlines (2020-12; abbreviated)

```jsonc
// chem-bench/2
{ "$id": "chem-bench/2", "type": "object", "required": ["format", "room", "items"], "additionalProperties": false,
  "properties": {
    "format": { "const": "chem-bench/2" }, "note": { "type": "string" },
    "room": { "type": "object", "required": ["celsius"], "additionalProperties": false, "properties": {
      "celsius": { "type": "number" }, "kpa": { "type": "number", "minimum": 1, "maximum": 1000 },
      "air_mol": { "type": "number", "exclusiveMinimum": 0 }, "co2_ppm": { "type": "number", "minimum": 0, "exclusiveMaximum": 100000 } } },
    "readings": { "enum": ["truth", "instruments"] }, "seed": { "type": "integer", "minimum": 0 },
    "grid": { "type": "array", "prefixItems": [{ "type": "integer", "minimum": 1 }, { "type": "integer", "minimum": 1 }], "items": false },
    "items": { "type": "array", "items": { "$ref": "#/$defs/item" } },
    "goals": { "type": "array", "items": { "$ref": "#/$defs/goal" } },
    "setup": { "type": "array", "items": { "$ref": "chem-command/1" } } },
  "$defs": {
    "square": { "type": "array", "prefixItems": [{ "type": "integer" }, { "type": "integer" }], "items": false },
    "amount": { "type": "object", "additionalProperties": false, "oneOf": [{ "required": ["mol"] }, { "required": ["g"] }],
      "properties": { "mol": { "$ref": "#/$defs/numberOrRange" }, "g": { "$ref": "#/$defs/numberOrRange" }, "particles": { "type": "integer", "minimum": 0 } } },
    "numberOrRange": { "oneOf": [{ "type": "number", "minimum": 0 }, { "type": "array", "prefixItems": [{ "type": "number" }, { "type": "number" }], "items": false }] },
    "contents": { "type": "object", "propertyNames": { "$ref": "chem-species-ids" }, "additionalProperties": { "$ref": "#/$defs/amount" } },
    "item": { "type": "object", "required": ["id", "kind"],
      "properties": { "id": { "type": "string", "minLength": 1, "not": { "const": "tray" } }, "kind": { "enum": ["vessel", "balloon", "stopper", "burner", "lamp", "oven", "spirit_burner", "viewer", "thermal", "balance", "spectrophotometer"] },
        "at": { "$ref": "#/$defs/square" }, "size": { "$ref": "#/$defs/square" } },
      "allOf": [
        { "if": { "properties": { "kind": { "const": "vessel" } } }, "then": { "$ref": "#/$defs/vessel" } },
        { "if": { "properties": { "kind": { "const": "burner" } } }, "then": { "required": ["celsius", "conductance"] } },
        { "if": { "properties": { "kind": { "const": "lamp" } } }, "then": { "required": ["gas"], "properties": { "gas": { "enum": ["H", "He", "Hg", "Ne"] }, "on": { "type": "boolean" } } } }
        /* oven, spirit_burner, balance (model enum from data/instruments.json), spectrophotometer (nm range), stopper, balloon ... */ ] },
    "vessel": { "required": ["volume_ml", "wall", "wall_g"],
      "properties": { "glassware": { "$ref": "chem-glassware-ids" }, "volume_ml": { "type": "number", "exclusiveMinimum": 0 },
        "wall": { "$ref": "chem-wall-species" }, "wall_g": { "type": "number", "exclusiveMinimum": 0 }, "label": { "type": "string" },
        "celsius": { "type": "number", "exclusiveMinimum": -273.15 }, "loss": { "type": "number", "minimum": 0 },
        "contents": { "$ref": "#/$defs/contents" }, "one_of": { "type": "array", "minItems": 1, "items": { "$ref": "#/$defs/contents" } },
        "layers": { "type": "array", "minItems": 1, "items": { "$ref": "#/$defs/contents" } },
        "sides": { "type": "object", "required": ["left", "right"], "properties": { "share": { "type": "number", "exclusiveMinimum": 0, "exclusiveMaximum": 1 },
          "left": { "type": "array", "minItems": 1, "items": { "$ref": "#/$defs/contents" } }, "right": { "$ref": "#/$defs/vessel/properties/sides/properties/left" },
          "divider": { "type": "boolean" }, "held": { "type": "boolean" } } },
        "plunger_ml": { "type": "number", "minimum": 0 }, "capped": { "type": "boolean" },
        "coolant": { "type": "object", "required": ["celsius", "conductance"] }, "wall_mm": { "type": "number", "minimum": 0 }, "floor_mm": { "type": "number", "minimum": 0 } },
      "not": { "anyOf": [{ "required": ["contents", "one_of"] }, { "required": ["contents", "layers"] }, { "required": ["layers", "sides"] }] } },
    "goal": { "type": "object", "required": ["id", "name", "slot", "terms"], "properties": { "slot": { "type": "integer", "minimum": 1, "maximum": 6 },
      "terms": { "type": "array", "minItems": 1, "maxItems": 8, "items": { "$ref": "#/$defs/term" } } } } } }
```

Not expressible in a schema, so semantic validation stays in C++: the footprint on the grid and no overlap; the world
settles; glassware at that nominal size; the plunger within the nominal; layers <= the column's cells; the spirit
fuel fits; the thermometer comes filled; `loss` refused for a wall that owns its outside; the supply opens alone. The
editor should run the real `Lab::open` on every edit, with the schema only for structure and autocomplete.

```jsonc
// chem-tutorial/1
{ "type": "object", "required": ["format", "steps"], "additionalProperties": false,
  "properties": { "format": { "const": "chem-tutorial/1" }, "title": { "type": "string" }, "bench": { "type": "string" }, "note": { "type": "string" },
    "steps": { "type": "array", "minItems": 1, "items": { "type": "object", "required": ["title", "text", "checks"], "additionalProperties": false,
      "properties": { "part": { "type": "string" }, "title": { "type": "string" }, "text": { "type": "string" }, "why": { "type": "string" },
        "checks": { "type": "array", "minItems": 1, "items": { "$ref": "#/$defs/check" } },
        "play": { "type": ["array", "null"], "items": { "$ref": "#/$defs/gesture" } } } } },
    "fails": { "type": "array", "items": { "$ref": "#/$defs/check" } }, "goal": { "type": "array", "items": { "$ref": "#/$defs/check" } },
    "report": { "type": "array", "items": { "oneOf": [{ "$ref": "#/$defs/reportNumber" }, { "$ref": "#/$defs/reportChoice" }] } },
    "results": { "type": "array", "items": { "oneOf": [{ "$ref": "#/$defs/resultQuantity" }, { "$ref": "#/$defs/resultSpecies" }] } } },
  "$defs": {
    "check": { "type": "object", "required": ["text", "when"], "additionalProperties": false, "properties": { "text": { "type": "string" }, "when": { "$ref": "chem-condition/1" }, "wait": { "type": "boolean" } } },
    "gesture": { "oneOf": [ { "type": "object", "required": ["click"], "additionalProperties": false, "properties": { "click": { "$ref": "chem-locate-name" } } },
      { "type": "object", "required": ["drag"], "additionalProperties": false, "properties": { "drag": { "type": "array", "prefixItems": [{ "$ref": "chem-locate-name" }, { "$ref": "chem-locate-name" }], "items": false } } },
      { "type": "object", "required": ["type"], "additionalProperties": false, "properties": { "type": { "type": "string", "minLength": 1 } } } ] },
    "reportNumber": { "required": ["label", "truth", "tolerance"], "properties": { "label": { "type": "string" }, "unit": { "type": "string" }, "truth": { "$ref": "chem-expression" },
      "tolerance": { "type": "number", "exclusiveMinimum": 0 }, "relative": { "type": "boolean" }, "ideal": { "type": "number" }, "why": { "type": "string" }, "predict": { "type": "boolean" } } },
    "reportChoice": { "required": ["label", "choices"], "properties": { "single": { "type": "boolean" }, "why": { "type": "string" },
      "choices": { "type": "array", "minItems": 2, "items": { "type": "object", "required": ["label", "truth"] } } } } } }
```

```jsonc
// chem-condition/1 (strict); every key optional, at least one present; see 1.3 for the list
{ "type": "object", "minProperties": 1, "additionalProperties": false, "properties": {
  "item": { "$ref": "chem-bench-item-id" }, "place": { "enum": ["cabinet", "bench", "on", "under", "outbox", "in"] },
  "quantity": { "type": "object", "required": ["what"], "additionalProperties": false, "properties": { "what": { "type": "string" }, "measure": { "type": "string" }, "item": { "type": "string" } } },
  "compare": { "enum": ["above", "below", "at_least", "at_most", "reaches", "between", "outside"] },
  "value": { "type": "number" }, "values": { "type": "array", "prefixItems": [{ "type": "number" }, { "type": "number" }], "items": false },
  "all": { "type": "array", "minItems": 1, "items": { "$ref": "#" } }, "any": { "type": "array", "minItems": 1, "items": { "$ref": "#" } }, "not": { "$ref": "#" }
  /* ...the other ~40 keys... */ },
  "dependentRequired": { "compare": ["quantity"], "above_g": ["species"], "below_g": ["species"], "purity_above": ["species"] } }
```

```jsonc
// chem-experiments/1
{ "required": ["format", "experiments"], "properties": { "format": { "const": "chem-experiments/1" }, "note": { "type": "string" },
  "experiments": { "type": "array", "minItems": 1, "items": { "type": "object", "required": ["id", "title"],
    "properties": { "id": { "type": "string" }, "title": { "type": "string" }, "summary": { "type": "string" }, "keywords": { "type": "array", "items": { "type": "string" } },
      "bench": { "oneOf": [{ "type": "string" }, { "$ref": "chem-bench/2" }] }, "tutorial": { "oneOf": [{ "type": "string" }, { "type": "null" }, { "$ref": "chem-tutorial/1" }] },
      "scene": { "enum": ["prism", "tubes"] } },
    "oneOf": [{ "required": ["bench"], "not": { "required": ["scene"] } }, { "required": ["scene"], "not": { "anyOf": [{ "required": ["bench"] }, { "required": ["tutorial"] }] } }] } } } }
```

```jsonc
// chem-command/1: a discriminated union on "do" (66 values); one $def per command with its keys from 1.5
{ "type": "object", "required": ["do"], "properties": { "do": { "enum": ["wait", "wait_until", "take", "place", "..."] }, "note": { "type": "string" } },
  "allOf": [ { "if": { "properties": { "do": { "const": "pour" } } }, "then": { "required": ["from", "to"], "properties": { "ml": { "type": "number" }, "all": { "type": "boolean" }, "rate": { "type": "number" }, "about": { "type": "boolean" }, "gentle": { "type": "boolean" } } } } /* ... */ ] }
// chem-session/1: { format, note?, bench: path, script: [chem-command/1 + note?] }
// chem-play/1: { format, steps: [{ to: string | [x, y], frames: int >= 1, button: click|right|down|up, mark, do: chem-command/1, zoom > 0, shot, type }] } (additionalProperties false)
```

**Dynamic enums** (`chem-species-ids`, `chem-wall-species`, `chem-glassware-ids`, balance models, lamp gases, locate
names) should be generated from the compiled tables. The C API already lists species and reactions
(`cg_species_count`/`cg_species_get`, `cg_reaction_*`, `chem_api.h:80-88`), so `chem_tool schema` can fill the enums
from what is built.

### 2.1 One C++ description, so the loader and the schema cannot drift

Options, in order of cost:

1. **A descriptor table in C++** (recommended). `lab/schema.hpp`: `struct Key { const char *name; Type type; bool
   required; double lo, hi; const char *unit, *doc; KindMask kinds; }` and a table per format and item kind (and per
   command, per condition key). It is used three ways:
   - **Strictness**: a generic `check_keys(json, table, why)` called at the top of each loader rejects unknown and
     wrong-typed keys. This fixes the silent `number()` fallback and the command typos.
   - **Schema**: `chem_tool schema <format>` emits JSON Schema 2020-12 with the dynamic enums filled from the
     compiled tables.
   - **Editor**: the in-game editor builds its fields from the same table (label = `doc`, unit, range for a nudge,
     as the part editor's `scales()` does, `conditions.hpp:44`).

   Drift tests (ctest):
   - (a) the emitted schema equals the checked-in `data/schema/*.json` (a golden: a change is a format change and
     needs approval, as the goldens do);
   - (b) every `data/**` file validates against it (Python `jsonschema` in a tool test, like `check_sources.py`);
   - (c) **a loader cannot read an undeclared key**: wrap the json in a recording accessor during tests, or grep
     `"key"` literals per loader as the extraction in 1.5 did, and diff against the table.

   (c) is what makes drift impossible rather than unlikely.
2. **X-macros** (`#define BENCH_KEYS(X) X(room, Object, required) ...`). The same idea, less readable, but it can
   generate both the parse code and the schema. The loaders' cross-key rules (e.g. `loss` vs a wall that owns its
   outside) still need hand code.
3. **A reflection library.** reflect-cpp: `rfl::json::to_schema<T>()`, emits 2020-12 with `$defs`, descriptions via
   `rfl::Description<"...", T>` (https://rfl.getml.com/json_schema/). glaze: `glz::write_json_schema<T>()`, with
   `minimum`/`maximum`/descriptions via `glz::json_schema` specialisations
   (https://stephenberry.github.io/glaze/json-schema/). Either means rewriting every loader into structs. The loaders
   also interleave building with parsing (a bench builds cells as it reads), so they would need a parse-then-build
   split. Heavy; and a new vendored dependency. (Neither page states its minimum C++ standard; glaze's examples use
   C++20 designated initialisers, and recent glaze releases may need C++23. Check before adopting: the repo is C++20.)
4. **Schema first, generate C++.** A `data/schema/*.json` source compiled into the descriptor table by a
   datagen-like step. This fits the repo's "precompute before runtime" habit, but conditional schemas (`if/then`) are
   awkward to turn into C++.

The repo's existing precedent for "one source, two consumers" is `chem_datagen` (data -> C++ tables + `builtin_ids.hpp`)
and `native/game/shader/optics_pixel.glsl` (one source for the GPU and the CPU). Option 1 matches that style.

---

## 3. What remains C++-only

| Capability | Where | Data-driven today? |
|---|---|---|
| Item kinds (11) and their physics | `lab.cpp:173-564` | no; closed set |
| Glassware shapes and sizes | `data/glassware.json` -> `glassware_data.hpp.in` (compiled) | data, but build-time |
| Instruments (balance models, gauge, spectro) | `data/instruments.json` -> compiled | build-time |
| Lamp gases | `data/lamps.json` -> compiled | build-time |
| Default footprints | `default_size`, `lab_impl.hpp:443+`, with glassware names hard-coded | code |
| Commands (66) | `lab_commands.cpp` | code |
| Condition keys (~45) and tutorial-only keys | `conditions_json.cpp`, `tutorial.cpp:105-153` | code |
| Report expression language | `notebook.cpp` | code |
| Result `show` kinds | `tutorial.cpp:477-501` | code |
| Locate names / gestures | `ui.hpp:208-240` (the vocabulary), `Ui::locate` | code |
| Species, reactions, solutions, liquids, flow, optics spectra | `data/*.json`, `data/optics/*.csv` -> `chem_datagen` -> `builtin_tables.cpp`, `builtin_optics.cpp`, `builtin_flow.cpp`, `builtin_ids.hpp` (`native/CMakeLists.txt:97-115`) | build-time |
| Scenes (prism, tubes) | `ui.cpp:565-571` | code |

### 3.1 Could species and reactions load at run time, safely?

**What helps:**

- The core's safety does not rest on the build. `Reaction::make` refuses an unbalanced reaction at run time; "an
  unbalanced one cannot be constructed" (`species.hpp:13-14`, `:429-440`). `SpeciesTable::make` is a run-time
  factory (`species.hpp:401`). The generated `builtin_species()` itself calls `SpeciesTable::make` at first use
  (`datagen.cpp:1002-1013`); `builtin_reactions()` calls `Reaction::make` per reaction (`:1016-1026`). The
  `static_assert(all_balanced(...))` (`datagen.cpp:997`) is a *second*, compile-time proof, not the only one.
- `Simulation` takes its reaction list per instance: `Simulation(World, std::vector<Reaction>)` (`sim.hpp:133`). The
  lab passes `builtin_reactions()` (`lab.cpp:582`). So a per-bench reaction set (a subset, or extra reactions) is
  already possible in the core's API.
- `chem_datagen`'s parsing (formula -> atoms, `parse_equation`, the "written" check, kinetics consistency,
  `datagen.cpp:179-819`) is ordinary C++ and could become a library called at run time.

**What blocks it:**

1. **Storage.** `SpeciesDef::id`/`formula` and `ReactionDef::id` are `std::string_view` (`species.hpp:182-183`,
   `:341`), pointing into constexpr arrays. Run-time defs need owned strings: a `SpeciesTable` that owns an arena.
2. **One global table.** `builtin_species()` is a process-wide singleton read directly by the bench loader
   (`lab.cpp:51`), the condition reader (`conditions_json.cpp:46-48`), the save loader (`lab_save.cpp:~374`) and the
   views. A pack's species would need a table per lab (`Lab` owning a `SpeciesTable` = builtin + the pack's), with
   every `builtin_species()` call replaced by the lab's.
3. **Identity in saves and digests.** A save records `species` = the count, and accepts fewer ("the tables grow only
   at their end (Stage 43)", `lab_save.cpp:~379-384`). Cells store amounts by index. Two packs appending species would
   collide by index. Run-time species need saves keyed by species *id* (or a pack-qualified id plus a table hash), and
   the digest (D1/D2) would need the table's hash in it.
4. **Hard-coded ids.** `builtin_ids.hpp` gives `builtin::water` etc. (water alone is used 58 times; 40 distinct ids in
   10 files of core/game). These stay valid only while the built-in species keep their indices, so pack species must be
   appended after the built-ins and never reorder them.
5. **Everything else keyed by species is compiled too:** Pitzer pairs, Born radii, diffusion (`solutions.json`),
   liquids and NRTL pairs (`liquids.json`), flame colours, and the **absorption spectra** (`data/optics/*.csv`, 39
   files, embedded by `builtin_optics.cpp`, and part of `RENDERER_KEY`, `native/CMakeLists.txt:169-181`). The rule
   "everything physical is spectral" means a pack species without a spectrum is drawn without colour; a pack spectrum
   changes the renderer key, so supply pictures re-capture.
6. **Provenance.** Each number in `species.json`/`reactions.json` needs a `sources.json` entry with tests for measured
   values. A run-time species from a user has no gate test.

**Verdict.** Feasible in steps, and the safety argument holds (conservation is enforced by `Reaction::make` at run
time, and by the invariants every checked step). Proposed order:

- (i) **Per-bench reaction subsets first** (disable reactions; cheap, no new identity).
- (ii) **Pack species as *fictional* reagents** ("unknown acid X", custom pKa): ChemCollective's most-used authoring
  feature (§5). They are appended, id-keyed in saves, with an `origin: "design"` provenance and no claim to the world.
- (iii) **Pack reactions** over existing and pack species, balanced by `Reaction::make`.
- Keep built-in data build-time and gated. A pack must never *override* a built-in species or reaction (the gate
  tests would no longer hold the values).

---

## 4. The editor's design space

### 4.1 Three shapes

| | In-game native editor (`Ui`) | Separate tool | Godot editor plugin |
|---|---|---|---|
| Fits "native first, thin Godot" | yes: logic and tests native, drawn by the same `DrawList` | yes if native (a `chem_tool` mode or a web page) | **no**: an `EditorPlugin` is a `@tool` GDScript/C# script in `addons/` (https://docs.godotengine.org/en/stable/tutorials/plugins/editor/making_plugins.html). It escapes `gdscript_budget` only because `addons/` is excluded (`tools/check_gdscript_budget.py:15-17`), which would break the rule's spirit. The budget is at 300/300 now (`engines/godot/tools/*.gd`) |
| Testable through `Ui::locate` and pupils | yes, as every screen feature is (`native/tests/game/test_ui.cpp`) | separately | GUT only |
| Who can use it | players and instructors in the shipped game | developers and instructors with the tool | developers with Godot |
| WYSIWYG of the real optics, layout, supplies | exact (it *is* the game) | needs the renderer | needs the game running |
| Reuses existing widgets | the part, goal and notebook editors (`ui_editor.cpp`, `ui_notebook.cpp`): text fields, nudges, pick lists, `KeyText`/`KeyBackspace`/`KeyEnter`/`KeyEscape` (`ui.hpp:69-70`) | none | Godot's inspector |
| Cost | the largest UI work | medium | small, but off-architecture |

**Recommendation:** an in-game native editor, with a native validator CLI beside it.

**Authoring a bench by arranging it.** The game can already set out a bench from Supplies with `take` / `place` /
`move` / `stand` / `attach` / `tube` / `heat`, and a bench may replay commands as `setup` (`lab.cpp:692-705`). An
"author" mode would:

- start from an empty bench (or any experiment's);
- show the full cabinet of every glassware and species, as a supply palette;
- let the author arrange things by the player's own gestures;
- serialize the arrangement as `items` (+ `setup` for what has no item key: tubing, stands, attachments).

This is Beyond Labz's "save state" model: "Configure the virtual lab the way you want, then save a hyperlink to that
exact setup" (https://beyondlabz.freshdesk.com/support/solutions/articles/63000017187). A `Lab::bench()` that writes the
*current* lab back as `chem-bench/2` is the missing primitive. `chem-save/1` exists, but it is the whole state, not an
authorable bench.

**Authoring a tutorial by recording it.** The author plays the experiment once. Each gesture is recorded as a step's
`play` (the screen already knows each gesture's locate name: the tutorial matches gestures against them in strict
mode). The editor proposes a check per step from the state after it (a place, a quantity crossing a value). The
author edits the text, why, checks, fails, report and results in panels built from the descriptor table (§2.1).
Recording guarantees that targets are valid locate names, the gap in §1.2.

**Item properties** (contents, ranges, `one_of`, label, temperature, readings, seed) go in an item inspector panel,
drawn like the part editor. Ranges and `one_of` get a "roll another seed" button showing what a student would get
(through instruments, not the truth).

### 4.2 Testing an authored experiment automatically

How the repo does it today (`native/tests/support/pupil.hpp`):

- `Pupil(bench, tutorial, strict)` opens a `Ui` with the bench and tutors it (`:37-43`).
- **`follow_through(p, wait_s)`** (`:279-299`): for each step, play `tutorial()->gestures()` at once (click, drag or
  type through `Ui::pointer`/`key` at `Ui::locate`d points), CHECK that `ui->message()` is empty, then `watch` until
  the step moves or the run ends, at most `wait_s` of lab time per step, frames of 1/3 s. Failed => FAIL with the
  card's failure.
- **`play_as_person(p, wait_s)`** (`:305-336`): 1.5 s before each gesture, the pointer moved frame by frame
  (`p.person(g)`). The lab must not fail and messages stay empty. Then frames of 0.75 s + 0.5 s, with the card read
  every half second, until the step passes. REQUIRE the lab's ticks under the limit, and **FAIL if the clock stands**
  (a step waiting for a gesture its own gestures did not make, `:325-327`).
- Free mode is `Pupil(..., false)` + `follow_through` (`test_experiments.cpp:224-228`).
- `completed(p)` (`test_experiments.cpp:198-205`) REQUIREs `Complete`, CHECKs `view().conserved` and "Tutorial complete"
  drawn. The per-experiment tests then assert the chemistry (e.g. "the flask falls below 10 kPa").
- Coverage: 63 experiments have all three modes, 4 have two. `demo` is played in `test_tutorial.cpp:38,90`. Each
  experiment's `wait_s` is hand-chosen (600 to 7200 s).
- GAME_SPEC §13.7 states the contract: "each played through the screen to its end, strict, strict at a person's
  pace, and free".

**For user content**, a `chem_tool verify <pack>` (native, engine-free, also a C API call so the in-game editor's
"test" button runs it):

1. **Static**: the schema (structure) + `Lab::open` + `Tutorial::open` + catalogue open (every validation in §1.9).
2. **Lint**:
   - every gesture target resolves at its step (play strict, `Play::missed`);
   - every item, species and goal named exists;
   - under `readings: instruments` every vessel has a label;
   - every report truth evaluates at the end;
   - `tolerance` is not smaller than the instruments' resolution can support (warn);
   - no check reads a hidden quantity (see 4.5).
3. **Play to the end** in the three modes, with a generous default `wait_s` (the largest existing is 7200 s) and the
   lab's invariants checked. Fail on: a step not passing in time, the clock standing, a refused gesture, an invariant,
   a run failed by its own `fails`, `conserved` false.
4. **Across unknowns**: for each `one_of` entry, and for each `[lo, hi]` range at lo, mid and hi (seeds chosen to hit
   them; the draw is `instruments::share(seed, key)`), play strict and check the run still completes. Then check that
   the report's `truth` is within tolerance of an answer computed from *instrument* readings, not the truth: the
   reference student's answer. This is what makes an "unknown" assignment trustworthy; the repo does this by hand for
   `qualitative` ("each of the twelve salts answers its own tests and none of the others'",
   `test_experiments_e.cpp:218`).
5. **Record a golden**: the strict run's digests as a `chem-session/1`-like record, so a later engine change that
   alters the pack's outcome is detected (the same D1 mechanism as `make sessions-check`). A pack carries its record;
   a game update re-verifies installed packs and flags those whose record differs.
6. **Cost**: the in-tree experiments run as many ctest entries in parallel. One pack's three modes should fit in
   seconds to a minute; run them as a background job in the editor.

### 4.3 How `data/sources.json` rules apply to user content

The rule (CLAUDE.md, "Fetched data is documented and held to its source"; `check_sources.py:1-12`): every number in
`data/` is **measured** (tests + doc phrases), **calibrated** (why + doc) or **design** (why: "a choice of the game,
not a claim about the world"). Benches and tutorials today are almost all `design` with `**` globs (17 entries).

For packs:

- **Amounts, sizes, positions, temperatures and tolerances in a bench or tutorial are `design` by nature**: what an
  instructor chose to set out. A pack carries its own `sources.json` (the same `chem-sources/1` format), and the
  validator requires at least a `design` reason per file (one `**` entry with a sentence, as in-tree benches do).
  Cheap, and it keeps the habit.
- **Physical data in a pack** (a fictional species' ΔHf, S°, Cp, pKa, spectrum; a pack reaction's kinetics) must be
  marked `design` ("fictional reagent") or `measured` with a citation. A pack **cannot** add a `measured` entry that
  the in-tree gate holds (there is no gate test for it). So pack data is shown as "authored, not verified" in the
  game (a badge), and a `measured` claim is shown as "cited by the author, not verified by the game".
- **A pack may never change a built-in number.** That is what keeps the gate's guarantees (the measured tests in
  `native/tests/test_measured.cpp`) true for every pack.
- **Promotion to the main repo**: a pack becomes in-tree content only through the normal stage workflow: its numbers
  get real sources entries, and its verify run becomes `test_experiments*.cpp` cases.

### 4.4 Packs: sharing, versioning and format migration

Today there is no pack concept. Content is `data/experiments.json` + paths, read by the host through a `read` callback
(`ui.cpp:550-563`; Godot reads `res://data/experiments.json`, `native/hosts/godot/chem_lab.hpp:119`). Progress is keyed
by experiment id (`chem-progress/1`).

**Proposed `chem-pack/1`.** A folder or zip containing:

- `pack.json`: `{format: "chem-pack/1", id (reverse-DNS or author/name), version (x.y.z), title, author, license,
  game: {min_spec: "0.137"}, formats: {bench: 2, tutorial: 1, experiments: 1}, species?/reactions? (if §3.1 lands)}`;
- `experiments.json` (`chem-experiments/1`, paths relative to the pack);
- `benches/`, `tutorials/`;
- `sources.json`;
- `verify/` (the golden record of §4.2 step 5);
- `pictures.json` (optional: a cache keyed by renderer).

Rules:

- **Ids namespaced** by pack: `pack:id`, so packs and progress do not collide. Progress becomes
  `{done: ["pack:id@version"...]}` or keeps the id and records the version.
- The Godot host reads packs from `user://packs/`; the host remains a file reader.
- **Versioning** (Factorio's model, https://lua-api.factorio.com/latest/auxiliary/mod-structure.html):
  - a pack `version` "number.number.number";
  - a game compatibility field (`factorio_version` marks one major version, and "a mod is not automatically
    compatible with newer major releases");
  - dependencies with prefixes (`!` incompatible, `?` optional; useful for a pack that builds on another's species).
  - Minecraft's `pack.mcmeta` `pack_format` (and later min/max format ranges) is the same idea: one integer per
    format generation (https://www.schemastore.org/minecraft-pack-mcmeta.json).
- **Format migration.** The format strings already carry a generation (`chem-bench/1` vs `/2`, both still loaded:
  `lab.cpp:37-48`). Rules to adopt:
  - (a) loaders keep reading every past generation, *or* a pure function `migrate(bench/1 json) -> bench/2 json` runs
    first, so the loader knows only the newest. The editor always saves the newest.
  - (b) every format bump comes with a migration and a fixture test of an old file.
  - (c) behaviour changes that keep the format (Stage 134 changed every bench to 56x30 without a format change: the
    in-tree benches were rewritten by `tools/taller_bench.py`) need a declared migration too. Factorio's JSON
    migrations rename prototypes on load, and Lua migrations alter state; "each save records which migrations have
    been applied" (https://lua-api.factorio.com/latest/auxiliary/migrations.html). For this game, a per-pack
    `migrations` list applied by spec version would let out-of-tree packs follow changes like Stage 134 that today
    only `tools/*.py` applies in-tree.
  - (d) a species or reaction rename in `data/` breaks packs, so built-in ids become a public API (deprecate, never
    remove; keep aliases).
- **Sharing**: a zip is enough at first; a published artifact or Workshop-like catalogue later. Integrity: hash the
  pack and record the hash in progress, so a changed pack does not inherit "done".

### 4.5 Closing the hidden-truth leak

Leaks found:

1. **The debug panel** is always available: `paint_debug` draws the "debug" button unconditionally
   (`ui_reports.cpp:459-461`), and it shows true composition by design (GAME_SPEC §13.6; "The debug panel still shows
   the truth", GAME_SPEC.md:3091; "its truth is in the debug panel and the report", :3112). Debug's "export" hands out
   the whole `chem-save/1` (amounts of everything).
2. **The C API**: `cg_lab_report`/`cg_ui_report` return the report with the truth (`chem_api.h:118`, `:419`), as does
   `cg_lab_save` (`:126`). The host (or a curious player with the Godot console) can read it.
3. **The tutorial card**: checks show "the value it waits on ('now 1.509 g')" (GAME_SPEC §13.2; `now_of`,
   `conditions.cpp:987`). A check on a species' mass in an unknown leaks its amount live.
4. **Monitors, controllers, goals and checks read the truth**, and "a sensing part's editor offers what a vessel
   holds" (GAME_SPEC.md:5062, a known gap since Stage 50).
5. **The bench file itself**: `one_of` lists the candidates. The pick is `share(seed, id+":one_of")` (`lab.cpp:498`)
   and a range is `lo + (hi-lo)*...` from the seed (`lab_impl.hpp:426-431`). Anyone with the file can compute the
   answer offline. The report's `truth` expression in the tutorial reveals what is measured.

Proposed:

- A bench or experiment flag `"sealed": true` (or a pack-level assignment mode). The UI then:
  - hides "debug" and "export";
  - formats the card's `now` through `reading()` (instruments) or hides it for species;
  - restricts part and monitor pick lists to instrument quantities (finishing the Stage 50 gap);
  - makes `cg_*_report` and `cg_lab_save` return redacted views (or require an instructor key).
- For distributed assignments:
  - **don't ship the answer**: the pack holds a *public* bench with `one_of`/ranges and a seed *per student* (seed =
    hash(student id, assignment salt)), and the grader recomputes the truth by reopening the bench with that seed;
  - or ship the bench with its contents encrypted under an instructor key, decrypted in native code only (weak
    against a determined student, since the native code holds the key, but enough for a class);
  - grading happens where the truth is (the instructor's tool: `chem_tool grade <pack> <seed> <answers>`), not in the
    student's client.

  ChemCollective's autograded labs do this: "randomly generated unknown solutions", with web forms that "grade
  students' answers ... and provide feedback for common student errors" (https://chemcollective.org/autograded).
- Hiding is an authoring property ChemCollective exposes directly as toggles: "Solution viewer off ... so students
  can't see the concentration", "If the pH meter is turned off, students must use indicators", precise transfer off,
  volume readout off (https://chemcollective.org/teachers/modifyingactivities). Beyond Labz does the same per
  assignment ("turn off or on certain functionality ... like access to a pH meter, or to limit access to the spectral
  library"). The equivalent here would be bench keys that disable instruments or readouts (`"instruments": {"ph":
  false, ...}`), a natural extension of `readings`.

---

## 5. Comparable products' authoring

| Product | What instructors author | How | Source |
|---|---|---|---|
| **ChemCollective Virtual Lab** (CMU) | stockroom solutions, species (including invented ones: "proteins and drugs and acids with custom pKa's"), reactions, the problem text, which tools are on (solution viewer, pH meter, precise transfer, volume readout) | an authoring tool, now "being revamped"; staff build activities on request. Data: `species` (id, name, enthalpy, entropy, molecularWeight, state, density, colour), `solutions` (stockroom tree: name, volume, species amounts), `reactions` (`SPECIES_REF` id + coefficient, equilibrium only), `spectra` (bands: wavelength, width, ε), `assignment` text, `configuration` (viewers, transfer modes). Formerly XML, now JSON in the HTML5 version | https://chemcollective.org/teachers/modifyingactivities ; https://ryanpdwyer.github.io/vlab-example/vlab-md ; https://chemcollective.org/assets/modules/about_us/pdf/research/bcce04-nsdl.pdf ; tutorial: https://www.youscribe.com/catalogue/documents/savoirs/science-de-la-nature/authoring-tool-tutorial-new2-521243 (thermo data per compound needed: ΔH°, S° from CRC) |
| ChemCollective autograded | randomized unknowns per student, auto-graded numeric answers with feedback for common errors, step-by-step help | web forms over the Virtual Lab | https://chemcollective.org/autograded |
| **Beyond Labz** | "Save State" links of an arranged lab; assignment toggles (pH meter, spectral library); "Custom Assigned Unknowns" | configure in the lab, save a link; Assignments menu | https://beyondlabz.freshdesk.com/support/solutions/articles/63000017187 |
| **Labster** | quiz questions only: edit/remove/add multiple-choice questions at fixed points in a fixed simulation; locked once students have played; cannot publish without quiz questions | Customized Quiz Editor in the LMS | https://help.labster.com/en/articles/8094476-introduction-to-labster-s-customized-quiz-editor ; https://help.labster.com/en/articles/8184729-customized-quiz-editor-faq ; https://www.labster.com/blog/simulation-quiz-editor-customization-personalization |
| **PhET** | no content authoring; per-sim URL query parameters (screens, locale, gameLevels, defaults); PhET-iO/"Studio" for licensed customization through a wrapper | URL parameters; PhET-iO API | teacher guides e.g. https://phet.colorado.edu/files/teachers-guide/acid-base-solutions-html-guide_en.pdf ; https://phet-io.colorado.edu/devguide |
| **Model ChemLab** | User-Defined Labs (UDL): documentation, chemical data, reaction formulas, option settings; one distributable file holding text and simulation; authoring in the Pro edition only | the Lab Wizard | https://www.modelsciencecom.baremetal.com/docs/LabWizardTutorial.pdf ; https://modelsciencecom.baremetal.com/products.html |
| **Factorio** (modding reference) | prototypes and data; versioned mods with dependencies and migrations | info.json, migrations folder | https://lua-api.factorio.com/latest/auxiliary/mod-structure.html ; https://lua-api.factorio.com/latest/auxiliary/migrations.html |
| **Minecraft data packs** | data-driven recipes, loot, etc. | `pack.mcmeta` with `pack_format` | https://www.schemastore.org/minecraft-pack-mcmeta.json |
| General editors (from general knowledge; not re-verified this session, search budget spent) | Bethesda Creation Kit, Paradox, Steam Workshop: in-engine authoring tools, a load order of data files that may override, a publish button with versioned uploads | - | - |

**What instructors actually author** (from the above):

1. **Unknowns**: a stockroom with a hidden concentration or identity, randomized per student (ChemCollective
   autograded, Beyond Labz Custom Assigned Unknowns). This game has `one_of` + ranges + seed, but one seed per bench,
   not per student.
2. **Tool restrictions**: which instruments and readouts students get (all four products). Here only
   `readings: truth|instruments`, plus which supplies are on the bench.
3. **Problem text and questions**: the assignment description, numeric answers with tolerance, multiple choice
   (Labster's whole authoring surface). Here: step `text`/`why`, `report` (numeric with tolerance, choices, predict).
4. **Invented reagents**: custom acids with a given pKa, colours and spectra (ChemCollective). Here impossible without
   C++/datagen (§3.1).
5. **Saved arrangements**: "set it up, then share the link" (Beyond Labz). Here: a bench file; no in-game way to
   produce one.
6. **Problem sets / assignments**: a sequence of activities, each graded, put into an LMS (Labster via LMS; ALEKS and
   Connect). Here: the catalogue and `chem-progress/1`, without grouping, due dates, or a per-student seed.

Observation: none of these products asks instructors to write step-by-step *checks* of the lab state. That is this
game's distinctive (and hardest) authoring surface. Recording checks from a played run (§4.1) is what makes it
practical.

---

## 6. Concrete gaps and suggested first steps (for the design doc)

1. **The descriptor table + strict keys + `chem_tool schema` + drift ctests** (§2.1). No UI. It makes every later
   step safer.
2. **`Lab::bench()`**: the lab as it stands written back as `chem-bench/2` (items + setup), round-trip tested
   (open(bench(lab)) digests equal lab's at step 0).
3. **`chem_tool verify`**: the pupil harness promoted from tests into a library (`native/tests/support/pupil.hpp`
   moved under `native/game` as `lab/verify.hpp`), with the three modes, the unknown sweep and the golden record;
   exposed in the C API.
4. **The sealed mode** (§4.5) and per-student seeds.
5. **The in-game author mode**: a supply palette, an item inspector, a tutorial recorder, and text panels from the
   descriptors. Tested via `Ui::locate` and a person-paced play (`data/plays/`).
6. **Packs** (`chem-pack/1`, `user://packs/`, namespaced ids, version + game compatibility + migrations).
7. Later: per-bench reaction subsets, then fictional species and reactions (§3.1).
