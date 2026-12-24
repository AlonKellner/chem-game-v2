# Engines and models (T-MODEL)

**Stage:** 1204 (2026-12-24), docs only. The user asked for the track on 2026-12-24. Each stage's scope is still the
user's when it is taken. Requirements: `REQUIREMENTS.md`, R-MODEL-1 to R-MODEL-5 (source U15). Stages: `ROADMAP.md`,
T-MODEL-0 to T-MODEL-5, then T-PACK-1, T-PACK-2 and T-PACK-10 as `PACKS.md` §9 writes them.

It describes main at 04e59c01 (GAME_SPEC 0.1198.0). **T-MODEL is T-PACK seen from the release's side:** the engine is
`PACKS.md`'s layer 1, and a model is a versioned set of the official packs, layer 2 (§2).

## 1. The ask

The user, 2026-12-24:

> This track is about the concrete release of the game. I want to have chemistry model versions. This is independent
> of the launcher/wrapper versions and the engine versions. Engine versions should change slower than model versions.
> Think of it like this: Engine is about the chemical laws, and Model is about reproducing experiments and using data.
> Engines should change slowly as I said, and should have some backwards compatibility, but Models might change every
> single day. This means that the game should support running an experiment with different model versions, without
> rebuilding or reinstalling anything. Just to make it clear, I am talking about the support of this feature, it will
> require an intense refactor, maybe as large as Pack's refactor, but I do not talk about starting to publish actual
> Engine and Model versions. We are in a development stage and we don't need to publish anything. It's just about the
> support. In fact, I want you to have the official model, and a secondary model, just for development reasons. The
> difference between them should be something isolated and clear, like a shift to the constants of a single compound,
> or something like that. Then, it should be possible for me to start the game and switch the Model seamlessly.

And the same day, on where the line between them runs:

> The Model might have code and not just data in it if it fits the separation, the real idea here is that it doesn't
> change the assumptions made by the Engine.

What follows from the two:
- **Three version lines,** each moving on its own: the build (the launcher or wrapper: the Godot host, `chemsim`), the
  engine, the model (§5).
- **The line between engine and model is the engine's assumptions,** not data against code (§3). A model may carry
  code that keeps them.
- **Support, not publishing.** No engine or model is published. The official model and the dev model ship with the
  game; a person may add one by a folder (§8).
- **A switch with no rebuild and no reinstall,** from the running game (§7).

## 2. An engine and a model, on the packs' layers

| | The engine | A model |
|---|---|---|
| `PACKS.md` layer | 1, the engine | 2, the official packs, as one versioned set |
| What it is | The chemical laws' forms and what every simulation shares: conservation through the three primitives, a cell's equation of state and its solver, a rate's form (a kinetic factor times an affinity), transport, the circuit, the tracer, determinism, the invariants; the lab's framework (commands, declared state, schema, journal, save); the interfaces a model fills; the loaders | Everything that reproduces experiments: the species and their constants, the reactions, the solution and liquid models' parameters, the media, the apparatus' data; the estimators' parameters and the families; the code that fills an interface (a rate law, an activity model, a fitted correlation, a process); the records it is held to |
| Changes | Slowly, with backwards compatibility (§4) | Every day if need be |
| Version | `MAJOR.MINOR` (§5) | A date and a counter, and a hash of its files (§5) |
| Where | `native/` (the core, the lab's framework, `chem_tables`) | today `data/` and the model's code in `native/`; after the cut `models/official/` as packs (§10) |

**The resolution chain** (`GENERAL_LAWS.md` §3.1) splits the same way. Each value is resolved once: a patch, a measured
value, a calibrated value, an estimate, the ideal default.
- **The model supplies the first four links:** its patches, its measured and calibrated rows, its estimators and their
  parameters.
- **The engine supplies the order of the chain and its last link,** the ideal default, which is what the engine does
  with no model (`engine_no_base`, `PACKS.md` §3).
- **The dev model is a first link:** one declared patch on the official model (§9).

**Community packs** (layers 3 and 4) stay packs added over a model. A pack names the engine it needs, as a model does,
and may name the model it was made against; on another model it is warned of, never refused.

**The build** is the third line. It is the host and its launcher (the Godot project, `chemsim`), and the version CHANGELOG
and GAME_SPEC carry today (§5). A build embeds one engine and ships one or more models.

## 3. The engine's assumptions, and what is checked when a model is loaded

**A model may hold anything, code too, that keeps the engine's assumptions.** This is `PACKS.md` §6's "a plugin
proposes, the engine disposes": a model's code reads the views it is given and returns extents, and only the engine
calls `transfer`, `transform` and `conduct`.

### 3.1 The catalogue

| # | The assumption | Held by | A model may not |
|---|---|---|---|
| A1 | **Conservation through the three primitives** (§4.3): elements, mass, energy and charge kept exactly, in integers | C1 to C8, N1, J1, J4, W1, W2, Z1 | change state but through an extent the engine applies |
| A2 | **The second law:** every process runs down its own driving force; entropy does not fall | T1, T2, J2, E1, WD1 | return an extent that runs uphill (the engine refuses it, reports it, and carries on) |
| A3 | **A state is well defined:** every species it holds has data, a positive heat capacity, a temperature over nought; no NaN or infinity | T3, S1, C6 | leave a species it adds without the rows the engine reads |
| A4 | **The same bits** on every run and platform: portable math (`chem::portable`, no libm, no fused multiply-add), a fixed order of work | D1 to D4, ctests `tables_no_libm`, `*_no_engine` | read a clock, a thread's order, a file or libm |
| A5 | **The interfaces:** the tables' formats (`chem-*/N` and `data/schema/`), the activity models' interface (Stage 552), the rate laws' (Stage 574); later the processes', links' and invariants' registries (T-FND-7) and `chem_pack.h` (T-PACK-8) | the formats' schemas; each interface's tests | reach past an interface into the engine |
| A6 | **The invariant catalogue** (GAME_SPEC §18) itself | `check_all`, each check's self-test | remove or loosen a check. It may add checks of its own: its gates (below) |
| A7 | **The ideal limits:** every knob off is its ideal limit, and a category off is the engine's ideal default, whatever the model supplies (`PACKS.md` §5) | K0, the knobs' tests | make a knob's off state anything but its limit |

The catalogue is GAME_SPEC §18's engine rows, named once. K1 ("table-derived values agree with literature") is no
assumption: it is the official model's gate, and a model has its own gates (T-PACK-4's measured cases as data).

### 3.2 The check at load

| What | Checked against | Where it fails |
|---|---|---|
| **The engine it declares** (`engine: MAJOR.MINOR`) | §5's rule | the model is listed with the reason ("needs engine 2.x; this is 1.4") and cannot be chosen. A save made on it opens on the official model, warned |
| **Its registrations:** each piece of code it names, by interface and version (`rate:salt_effect/2`, `activity:pitzer/1`) | the interfaces this engine has and the implementations this build holds (§8) | as above, naming the registration |
| **Its data's schema** | `chem_tables`' refusals (Stage 478: a reaction that does not balance, a species named that there is not, a number out of range), the formats' schemas | as above, with the reader's words and the file's name |
| **Its identity** | the SHA-256 of its files, against the hash its manifest records, if it records one | **warned:** "modified since it was made"; it opens |
| **Its self-tests and gates** | a registration's own self-test, and the model's gates (a measured case: conditions, the reading, its resolution, its source) | at the bake (T-PACK-2), once per model hash and cached; until the bake, by `chem_tool model check` and on CI for the shipped models. A failed gate is warned, never refused: the model is the person's to try |

**And in play, as now:** every invariant of §18 is checked by the engine, whatever the model (a debug build asserts, a
release build reports and continues). A model's fault is reported, never fatal.

## 4. What an engine version promises

- **Within one MAJOR, the assumptions and the interfaces are kept.** So a newer engine of the same MAJOR runs an older
  model: every field it reads, every registration it names, means what it meant.
- **MINOR moves** when the engine adds a field an old model need not have (it takes the engine's default), adds an
  interface or an implementation, or changes a law's form inside the interfaces so that readings move. Readings may move
  across a MINOR; the record says on which engine it was made (§6).
- **MAJOR moves only when an assumption or an interface changes:** a field an old model lacks becomes required, a field's
  meaning changes, an interface's call changes, an assumption is added or redrawn.
- **An old model is not migrated silently.** Across a MAJOR, a migration (`EDITOR.md` §2.6, T-PACK-14) may read an old
  model into the new shape, saying so.

## 5. Numbering, and the check between them

| Line | Its version | Moves when | Today |
|---|---|---|---|
| The build | GAME_SPEC's `0.N.0` | every stage's land (`tools/land.py`) | as it is: the build's version and the design's |
| The engine | `MAJOR.MINOR`, from 1.0 at T-MODEL-2 | §4: the tables' shape or the laws change | none: implied by the build |
| A model | a date and a counter, `2026.12.24.1`; its identity a SHA-256 over its files, in order of their paths | the official model: every land that changes a model file or the model's code | none: implied by the build |

- **A model declares `engine: MAJOR.MINOR`,** the least engine it needs.
- **An engine reads a model whose MAJOR equals its own and whose MINOR is its own or less.**
- **The official model's version moves with every stage that changes its data or its code;** the engine's only when the
  tables' shape or the laws change. A stage that changes only the host moves neither.
- **The land writes them,** as it writes GAME_SPEC's version today: the model's date and counter when a model file
  changed (judged by the files, as `tools/docs_only.py` judges a stage docs-only), the engine's only by a stage that says
  so. A ctest holds it: a changed model file with no new model version fails, and so does a changed interface with no
  new MAJOR.
- **The hash, not the version, is identity.** Two models with one version and other files are two models: the hash
  says so. The version is for a person to read.
- **The tables' hash is not enough.** `cg_tables_hash` is over the species' and reactions' ids, as a save names them. The
  dev model has the official model's ids, so the same tables' hash: a model's identity is the hash of its files' bytes.

GAME_SPEC's `0.N.0` stays the build's. Until the cut (§10) the engine and the model are in one tree, so a land may move
all three; the build's moves every time, the other two only by the files they hold.

## 6. What a save, a journal, a level and a record carry

| What | Carries | On another model |
|---|---|---|
| **A save** | the engine's version; the model's id, version and hash; the tables' ids and their hash (as since Stage 177) | **warned, never refused.** It opens on the model chosen, saying which it was made on. A species the model lacks is named; until a save carries the rows of its foreign species (T-PACK-1, `PACKS.md` §4) it is left out and said so: the lab opened is a new world, and conservation holds from it |
| **A journal** | the same, in its header, beside `build`, `tables`, `host` and `arch` | warned; replayed on the model chosen. Its digests are compared only under its own model and engine MAJOR.MINOR; under another a replay says "made on official 2026.12.24.1, played on dev: readings may differ" and compares nothing |
| **A level** | the model it was made with (id, version) in its bench, written by the editor. A bench with none is "the official model, any version", so no level's identity moves (D20) | warned at open ("made on official 2026.12.24.1"); it opens |
| **A golden record** | the engine's version and the model's id, version and hash, in a header of its own | held only to a run under the same model and engine; another is not compared |

**This changes two refusals of today into warnings,** as the user's rule asks ("warn, don't refuse"):
- `native/game/src/journal.cpp`: "the journal is of other tables than this build's" refuses a journal whose tables'
  hash is not the build's;
- `native/game/src/lab_save.cpp`: "the save was made with other data: it holds ..." refuses a save holding a species the
  tables lack.

**Records and pace belong to a model.** Each experiment's golden record (`bench/verify/<id>.jsonl` and its readings), its
convergence records (`data/converge/`), its pace rows (`data/pace.json`), its times (`data/times.json`) and its shares
(`data/shares.json`) are what one engine did with one model. Recommended:
- **The official model holds every record,** in the files where they are now. Nothing moves for it.
- **A model besides it holds records only where it differs from the official:** its reach, the experiments whose benches
  hold what its patches touch, in `bench/verify/models/<model>/`. Elsewhere its digests are the official's, and no copy is
  kept.
- **Pace, times and shares are the official model's alone.** Another model's cost is the official's within the noise
  where it patches constants, and is measured when its own code is added (T-MODEL-4).
- **The dev model's records are checked in main's verification, not at every land.** A land moves official records only,
  as now.

## 7. A switch with a bench open

**Recommended for the first stage: a fresh open of the same bench on the new model,** saying so on the screen: "The
bench opened again on the dev model (official 2026.12.24.1 with aluminium's heat capacity +20 %). The run before is in
its journal." The journal of the run so far is closed and kept; a new one starts, naming the model.

**Carried state later, as an option:** the save reopened on the other model, each species it lacks warned of. Saves
already load on any set holding their species (`Lab::load(save, why, tables)`, Stages 177 and 478), so the mechanism is
near. Why it is not first:
- **What is derived from the conserved integers jumps.** A cell's energy is kept, and its temperature is derived from
  its energy and its heat capacities. With aluminium's heat capacity 20 % higher, the lump's temperature falls at the
  switch, at once: against the smoothness invariant (UX8, SM1), and confusing to read.
- **A species the model lacks** has nowhere to go until a save carries foreign species' rows (T-PACK-1, `PACKS.md` §4).
- **Readings mix models.** A journal's first half on one model and its second on another compares with nothing.

A fresh open is the path the screen takes already when an experiment is chosen, so it is a declared change at once, as
that is.

## 8. Several models in one install

| Where | What | Listed as |
|---|---|---|
| **Embedded in the build** | the official model's tables (the build's, made by `chem_datagen` from `data/`) | "official 2026.12.24.1", first; opened with no reading |
| **Beside the game** (the export's resources, `res://models/<id>/`; beside `chemsim`'s binary, `models/<id>/`) | the dev model, and any other model the build ships | by its `model.json`'s id, version, title, and what it changes |
| **`user://models/<id>/`** | a model a person adds: a folder or a zip | under "yours", off until chosen |

- **`model.json`** (`chem-model/1`): id, version, title, `engine`, its base (none, or a model it patches), its files or
  packs, its patches, its registrations, its hash. The official model's is generated at build from `data/`.
- **The host lists the folders and hands the library their texts;** the library reads no files (§14, Stage 478). A
  model is read through `chem_tables` (`cg_tables_add`, `cg_tables_load`) and opened with `cg_lab_open_on`; the screen
  gains its own opening on a set (Stage 478's open item: `cg_ui_open` is on the build's tables alone).
- **The embedded tables are the official model's.** Stage 478's loader reads any model from its files, the official's
  too, bit for bit the embedded ones.
- **Until T-FND-4, a model begins with the build's species, in their order** (`lab::begins_as_builtin`): it may add
  species and change their numbers, not leave one out or reorder. The dev model keeps it.
- **Until the bake, a model is read at each open** (some 40 ms for `data/`); T-PACK-2 caches it by its hash.

**A model's code is switched with no rebuild too:**
- **Registrations are chosen at open, not compiled per model.** The official models' code is compiled into the build,
  each implementation registered under a versioned name (`activity:pitzer/1`, `rate:salt_effect/2`); a model's manifest
  names the ones it uses, and the lab is built on those. An old implementation stays in the build while a shipped model
  names it.
- **A model that names code the build lacks** is listed with the reason and cannot be chosen, until sandboxed wasm
  (T-PACK-9) runs a model's own code from its folder.
- **The first stage is data only** (T-MODEL-1); the model is not designed as data only. Code by registration is
  T-MODEL-4, on the interfaces Stages 552 and 574 built.

## 9. The dev model

**The official model and one declared patch: aluminium's heat capacity, +20 %, shown by the specific heat experiment.**

| | |
|---|---|
| The compound | solid aluminium, `aluminium` (Al, s) in `data/species.json` |
| The constant | its heat capacity `thermo.cp`, 24.2 J/mol K, constant in temperature: one number, one source (`data/sources.json`: the CRC Handbook, 84th ed., Al 24.20 J/mol K at 25 °C) |
| The shift | +20 %: 24.2 to 29.04 J/mol K (0.897 to 1.076 J/g K) |
| The patch | `{"at": "species.json/species/aluminium/thermo/cp", "from": 24.2, "to": 29.04, "why": "the dev model: a declared change for development (the user, 2026-12-24)"}`, its number a `design` entry in the dev model's own `sources.json` |
| The experiment | `specific_heat` ("A metal's specific heat", Stage 111): a foam cup's constant, then an unknown metal lump heated in a boiling bath and dropped into the cup's water. By the bench's seed (111) the lump is 30 g of aluminium |
| The reading that moves | **the cup's highest temperature after the lump** (step 17, "The highest temperature"), 36.72 °C on the official model from 32.70 °C; and the report's "the metal's specific heat" answer, 1.016 J/g K |
| On the dev model (estimated from the record's own numbers; T-MODEL-1 measures it) | the rise from 4.02 K to some 4.77 K: the highest temperature some 37.47 °C, 0.75 K higher, over seven times the thermometer's 0.1 K resolution. The answer some 1.22 J/g K |

**Why this one:**
- **One number, one experiment, one reading.** The reading depends on aluminium's heat capacity directly: the lump's heat
  is m c (T_bath − T_final), and the cup's rise is that heat over the water's and the cup's.
- **Isolated.** Only two benches hold solid aluminium: `specific_heat` and `alum` (0.50 g of foil dissolved in
  potassium hydroxide, where its heat capacity moves a digest and next to no reading). No session (`data/sessions/`)
  holds it. So the dev model's reach is two experiments.
- **The ids are the official's,** so `begins_as_builtin` holds and a save moves between the two with nothing missing.
- **A person sees it:** the same steps, the cup a degree warmer, the report's number a fifth higher.

**What it shows of the design.** The tutorial's truth for the specific heat is written with aluminium's constant in it
(`data/tutorials/specific_heat.json`: `"truth": "(24.2 * cup.aluminium.mol + ...) / ..."`). On the dev model the
answer, some 1.22 J/g K, is held to the official model's 0.897: 36 % off, past the item's 20 % tolerance, so the report
would mark a correct run wrong. **A level's truth must read the model,** not repeat its numbers: T-MODEL-1 gives report
expressions the tables' constants (a species' heat capacity, its molar mass) and writes this truth with them. Then the
dev model's truth is 1.076 and the answer 13 % over it, as the official's is.

**Other picks weighed:**
- **Calcium hydroxide's solubility product** (`ksp`): it is not one constant in the data but its formation enthalpy and
  entropy together, and its titration reads it through the common-ion half too.
- **Copper sulfate's solubility** (`solubility`): a curve of several measured points, not one number.
- **Carbon dioxide's Henry's constant** (`henry`): carbon dioxide is in the room's air on every bench, so the reach is
  every experiment.

## 10. The stages

**Bit:** every digest of the official model stays. **Δ:** readings move. A stage number is claimed as each starts.

| Label | Scope | Bit/Δ | Size | Needs | Meets |
|---|---|---|---|---|---|
| T-MODEL-0 | **This document,** R-MODEL-1 to 5, the roadmap's rows. Stage 1204 (`docs/TDD_1204_MODEL_VERSIONS.md`). | — | S | — | — |
| T-MODEL-1 | **The switch:** `model.json` (`chem-model/1`); the official model's manifest made at build from `data/`; the dev model as one declared patch (§9), applied by `chem_tables` at load (the smallest of T-PACK-3's patches: a path, a value, why); the screen opened on a model (`cg_ui_open` on a set, Stage 478's open item); a model menu on the screen (the installed models, the current one marked) that reopens the bench fresh and says so (§7), the model named on the screen while it is not the official; report expressions that read the tables' constants, and `specific_heat`'s truth written with them; a person-paced UI test (`test_ui.cpp`: open the experiment, switch to the dev model, play to the highest temperature, read it higher; switch back, read the official's). Data only | Bit | M–L | — (Stage 478 landed) | R-MODEL-2, R-MODEL-4 |
| T-MODEL-2 | **The version check and the identity:** the engine's `MAJOR.MINOR` (from 1.0) in `chem_api.h` (`cg_engine_version`); a model's `engine` and §5's rule; the check at load (§3.2); the model's id, version and hash in the save, the journal, a level written by the editor and a record's header; the journal's and the save's refusals made warnings (§6); a replay comparing digests only under its own model; the land writing the model's version and a ctest holding it (§5) | Bit | M | T-MODEL-1 | R-MODEL-1, R-MODEL-5 |
| T-MODEL-3 | **Records per model:** `chem_tool verify ID --model M`; a model's reach found from its patches; `bench/verify/models/<model>/` for the dev model's two experiments; `make records MODEL=`; the dev model's records in main's verification; pace, times and shares the official's (§6) | Bit | M | T-MODEL-2 | R-MODEL-5 |
| T-MODEL-4 | **A model's code by registration:** the activity models (Stage 552) and the rate laws (Stage 574) registered under versioned names and chosen by a model's manifest; a registration's self-test at load; a model's gates by `chem_tool model check`; the processes when T-FND-7 makes them a registry | Bit | M | T-MODEL-2; T-FND-6 (done but its slopes), T-FND-7 for processes | R-MODEL-3 |
| T-MODEL-5 | **Every model table read in play** (what T-FND-2 left): Stage 478 reads the species, the solution model, the reactions, the electrodes and the species' media. Still embedded alone: glassware, instruments, walls, boiling, drops, the surface, flames and lamps, grains and flocs, the centrifuge, the estimators' parameters, the named optics that are no species (a surface, an emitter: T-PACK-6's). Each read by `chem_tables` and carried by the table set, so a model may change any of them | Bit | L | T-MODEL-1; T-PACK-6 for the named optics | R-MODEL-2, R-PACK-2 |
| T-PACK-1 | **`chem-pack/1`** as `PACKS.md` §9 writes it; for models: a model is an ordered set of official packs, `model.json` naming them by id, version and hash | Bit | M | — | R-PACK-1, R-PACK-4 |
| T-PACK-2 | **The bake** as `PACKS.md` §9 writes it; for models: each model baked once and cached by its hash, its gates run there; the shipped models baked at build | Bit | L | T-FND-2, T-FND-3, T-PACK-1 | R-PACK-1, R-PACK-2 |
| T-PACK-10 | **The cut** as `PACKS.md` §9 writes it; for models: `data/` and the model's code into `models/official/` as packs, the engine with none (`engine_no_base`); the records' files stay where they are (`PACKS.md` §9's rule) | Bit | L | T-PACK-2, T-PACK-6 to T-PACK-8, T-FND-4 | R-PACK-1, R-MODEL-3 |

**The order:** T-MODEL-1 → T-MODEL-2 → T-MODEL-3 gives the user the switch, then its identity, then its records.
T-MODEL-4 and T-MODEL-5 may go side by side after T-MODEL-2. The deep cut is T-PACK's own stages, in `PACKS.md` §9's
order; T-MODEL adds to each what a model needs of it, and takes no T-PACK stage from its owner.

**What every stage keeps** (beside `PACKS.md` §11 and `REDESIGN.md` §3):
- **The official model is the game as shipped:** every digest, record and pace row of today, byte for byte.
- **The engine's assumptions hold under any model** (§3).
- **Another model, an older engine or a missing species is warned of, never refused.**
- **Nothing is published.** The models ship with the build; a person adds one by a folder.

## 11. The user's answers (2026-12-24, inbox question 1128)

"Recommendations approved, fresh reopen is seamless enough". All four stand as recommended below: the MAJOR.MINOR rule,
a fresh reopen at a switch, aluminium's heat capacity +20 % seen in `specific_heat`, and a second model's records only
where its patch reaches.

### The questions as they were asked

| # | Question | Recommended |
|---|---|---|
| 1 | **The compatibility rule** | An engine reads a model of its own MAJOR and of its own MINOR or less; MAJOR moves only when an assumption or an interface changes (§4, §5) |
| 2 | **At a switch: a fresh open or the state carried** | A fresh open of the same bench first, saying so; the state carried later as an option, since what is derived from the conserved integers (a temperature) would jump at the switch (§7) |
| 3 | **The dev model's patch** | Aluminium's heat capacity +20 %, shown by `specific_heat`'s highest temperature, some 0.75 K higher (§9) |
| 4 | **Golden records per model, or the official's alone** | Per model, but a model besides the official holds records only for its reach (the dev model's two experiments), checked in main's verification; pace, times and shares the official's alone (§6) |

## Open

- **The engine and the model share one tree until the cut** (T-PACK-10): much of the model's code is in `native/core`
  today (the correlations, the activity models' implementations), and 46 places in the lab name the build's species by
  index (T-FND-4). Until then a stage that changes them moves the model's version and the build's together.
- **A level's truths that repeat the model's numbers** are found by T-MODEL-1 for `specific_heat` alone. A survey of every
  tutorial's truths (literal constants of species) comes with it or after.
- **Where a person gets a model** is not designed: a folder or a zip is enough while nothing is published.
