# TDD 1225: the engine's version and a model's identity (Stage 1225)

T-MODEL-2 of `docs/roadmap/MODELS.md` (Stage 1204's design; the user approved it on 2026-12-24, inbox q1128): §3.2 (the
check at load), §4 (what an engine version promises), §5 (numbering and the check), §6 (what a save, a journal, a level
and a record carry), §10's T-MODEL-2 row. On Stage 1207 (T-MODEL-1, `docs/TDD_1207_MODEL_SWITCH.md`): its manifest, its
dev model and its menu. GAME_SPEC §4.1 "A model", §13 "Save and load", §13.7 "Models", §13.9 "The lab journal", §18 D5.
Requirements: R-MODEL-1 and R-MODEL-5, both partly met (`docs/roadmap/REQUIREMENTS.md`).

**No record and no digest moves on the official model:** a save on the official names no model, so its bytes are as
before; a lab's digest reads no field this stage adds (§5).

## 1. What was built

| What | Where | Held by |
|---|---|---|
| **The engine's version,** 1.0: `ENGINE_MAJOR`, `ENGINE_MINOR`, `ENGINE_VERSION`, with the rule for moving each written beside them | `native/core/include/chem/version.hpp` | `test_model_identity.cpp`'s first case; `tests/capi/smoke.c` (ctest `capi_c_smoke`) |
| **`cg_engine_version`** (plain C, "1.0") | `native/capi/include/chem_api.h`, `src/chem_api.cpp` | `capi_c_smoke` |
| **A model's `engine`,** required in `chem-model/1` ("MAJOR.MINOR"), and §5's rule: read by an engine of its own MAJOR and of its own MINOR or more (`chemdata::engine_reads`, with why: "needs engine 2.x; this is 1.0", "needs engine 1.1 or later; this is 1.0"). Both shipped models declare 1.0 (the official's in code; `data/models/dev/model.json`, its number a design entry in its `sources.json`) | `chemdata/model.hpp`, `src/model.cpp` | the first case |
| **A model's identity: the SHA-256 of its files' bytes** (§2). The official's is made by `chem_datagen` from the files `load_tables` reads, and embedded (`chem::builtin_model_sha256`); a manifest's is its bytes with its own `"hash"`'s digits read as 0s. A manifest may record its hash (`"hash"`, 64 lowercase hex digits); the dev model records its own | `lab/sha256.hpp` (`files_sha256`, `manifest_sha256`), `native/datagen/datagen.cpp` | the second case: known answers for both forms (Python's `hashlib` gives the same); the files read from `data/` hash to the embedded identity; the dev model's recorded hash is its files' |
| **The check at load** (§3.2), as far as data-only models go: a model this engine does not read is listed "cannot be chosen: needs engine 2.x; this is 1.0" and a press says so; one whose data `chem_tables` refuses at its first choice is listed from then on with the reader's words; one whose files no longer give the hash it records is listed "(modified since it was made)", opens, and the choice says "It is modified since it was made." | `native/game/src/ui_models.cpp` (`read_models`, `choose_model`, `InstalledModel::modified`) | the third case, at a person's pace (`Pupil::person`) |
| **The model a lab is on:** `TableSet::model` (`chemdata::ModelName`: engine, id, version, hash; set by `load_model`), carried by `lab::Tables::model` (null: the official) and kept by the lab (`opened_model`); `model_of`, `model_words`, `same_model`, `model_warning` | `chemdata/tables.hpp`, `lab/tables.hpp`, `tables.cpp`, `lab_impl.hpp`, `lab.cpp` | every case below |
| **The save names its model** where it is not the official (`"model"`: the engine that made it, the model's id, version and hash; declared, not digested). Opened on another (a save with none: the official, any version), it opens and says so once: "The save was made on dev 2026.12.24.1 (engine 1.0); it opened on official 2026.12.24.1: readings may differ." | `state_tables.hpp/.cpp` (`SavedLab::model_*`), `lab_save.cpp` | the fourth case |
| **A save's species the tables lack: left out and told,** no longer refused (MODELS.md §6): each list's rows of it with it; "The save holds unobtainium, which this model has not: left out, and the lab opened from here as a new world." | `lab_save.cpp` (`to_tables`) | `test_lab.cpp`'s "a save that is not one" (its unobtainium case, turned) |
| **The journal names its engine and model** in its header (`engine`, `model`: id, version, hash) | `journal.cpp`; `chem-journal/1` (`schema_tables.cpp`'s `model_named`) | the fifth case |
| **A replay on the model chosen,** compared under its own id alone: `Replay::open(journal, why, tables)` loads its labs on them; made on another model (another id) or on other tables, it plays to its end, says "Made on dev 2026.12.24.1 (engine 1.0), played on official 2026.12.24.1 (engine 1.0): readings may differ, and none is compared." (`warning()`, `compares()`) and fails on nothing it recorded. A journal of other tables, refused until now, opens so. Made on the same id with another version, other files or another engine, it is compared, the difference said beside it ("...: its readings are compared."): the official model's files change with every stage that changes `data/`, and a journal of it must still fail on a moved digest, never pass uncompared (Pack's review). `chem_tool replay` prints the warning and "played (not compared)", and exits 3 when nothing was compared, so no gate passes on an uncompared replay; the screen's failure export replays on its lab's own tables | `journal.hpp/.cpp`, `hosts/headless/replay.cpp`, `ui_resume.cpp` | the fifth case; `test_journal.cpp`'s "one of other tables" (turned) |
| **A level names its model:** the editor's kept bench holds `"model"` (id, version, hash) where the lab is not on the official; a bench with none is the official's, any version (no level's identity moves, D20). One opened on another model opens, and the top bar says so for 12 s ("The level was made on dev 2026.12.24.1; it opened on official 2026.12.24.1: readings may differ.") | `level.hpp/.cpp` (`level_model_warning`), `ui_author.cpp` (`author_keep`), `ui_menu.cpp` (`open_experiment`); `chem-bench/2`'s `model` | the sixth case |

## 2. The identity, by bytes

- **The form** (`lab::files_sha256`): each file in the byte order of its path: the path, a 0 byte, the file's length (8
  bytes, little-endian), its bytes. In Python: `h.update(p.encode() + b'\0' + struct.pack('<Q', len(b)) + b)`.
- **The official model's files** are those `load_tables` reads from `data/` (the species, the reactions, the solutions,
  the liquids, the electrodes, the estimators, the flow law, the media and the tables they name), read by
  `chem_datagen` through a reader that keeps each as it is read. The test reads them again from `data/` and holds the
  two equal, so a file the reader starts reading is in the identity at once.
- **Across platforms:** the repository checks every text file out with LF (`.gitattributes`, Stage 212), and the hash
  reads bytes, never a parsed number: the same checkout gives the same identity on the Mac, Linux and wasm.
- **A manifest's own hash** (`lab::manifest_sha256`): its bytes with the hex digits of its first `"hash"` member read as
  `0`s (one inside a text, `\"hash\"`, is not its own). A manifest with none is hashed as it is. To make the dev model's
  again after an edit: `python3 -c "import hashlib,re,sys; t=open(sys.argv[1]).read(); print(hashlib.sha256(re.sub(r'(\"hash\": \")[0-9a-f]{64}', lambda m: m.group(1) + '0'*64, t, count=1).encode()).hexdigest())" data/models/dev/model.json`;
  the second case fails with the hash made again where it was not.
- **The tables' hash is not it** (MODELS.md §5): `cg_tables_hash` is over ids, and the dev model has the official's.

## 3. How a stage moves the engine's version

`chem/version.hpp` says it, beside the numbers:
- **MINOR** where the engine adds a field an old model need not have, adds an interface or an implementation, or changes
  a law's form inside the interfaces so that readings move.
- **MAJOR** (MINOR back to 0) only where an assumption (MODELS.md §3.1) or an interface changes.
- The stage changes the two numbers and `ENGINE_VERSION`, the first case's and `smoke.c`'s expected values, says so in
  its TDD and its CHANGELOG entry. The shipped models' `engine` stays the least they need: a MINOR moved leaves them read;
  a MAJOR moved needs each migrated (MODELS.md §4).

## 4. The tests

`native/tests/game/test_model_identity.cpp` (lab_tests), six cases:

| Case | What it holds |
|---|---|
| the engine's version | 1.0, its string its numbers; `engine_reads`: 1.0 read, 1.1 and 2.0 refused with their words, 0.9 and malformed refused; both shipped models declare 1.0; a manifest without `engine`, with one malformed, or with a malformed `hash` refused |
| a model's identity | known answers for `files_sha256` and `manifest_sha256`; a `"hash"` inside a text not its own; the files `load_tables` reads from `data/` hash to `chem::builtin_model_sha256`; the dev model's recorded hash is its files'; the dev set names its model |
| the screen's models, at a person's pace | a catalogue naming the dev model (its patch's `to` changed, its hash left) and a model needing engine 2.0: the list shows "cannot be chosen: needs engine 2.x; this is 1.0" and the dev model "(modified since it was made)"; the 2.0 model pressed: not chosen, the message why; the dev model pressed: chosen, said modified, its identity its files' as they are, aluminium's heat capacity 30 |
| a save | made on the dev model: names it; on the official warned (the sentence, whole) and opened, its digest the same; on the dev model, no word and the same save again; the screen opens it with the word on its message line; a save on the official names no model, and is warned of on the dev model; a save naming a model needing engine 2.0 opens on the official, warned |
| a journal | recorded on the dev model, its header naming engine and model; replayed on the dev model: compared, every digest and save held; on the official: warned (the sentence, whole), played to its end, not failed, its lab ending elsewhere (its digest another); an official journal, and one with no model (an older one), compared on the official; on the dev model warned and not compared |
| a level | a bench with no model: no word on the official, "made on official (any version)" on the dev model; one naming the dev model: no word on it, warned on the official; one recording a hash: held by it; a bench naming its model opens |

Results: see §7.

## 5. What did not move

- **The save on the official** names no model: the field is written only off the official, so every save, resume point
  and record point (`bench/verify/*.points.jsonl`) made on the official is byte for byte as before.
- **The digest** reads only fields declared digested (D6); the save's `"model"` is declared not digested.
- **A journal's header** gains `engine` and `model`; no record holds a journal's text (the sessions' records and the
  golden records hold digests).
- **The official model's tables** are the build's as before; `builtin_tables.cpp` gains one function.

## 6. Decisions

- **The engine named in a save and a journal is the engine that made it** (this one: `chem::ENGINE_VERSION`), not the
  least the model needs: a replay's digests are compared under the same engine MAJOR.MINOR (MODELS.md §6).
- **A save on the official names nothing** (§5): "the official, any version", as a level with none is (D20). So an
  official save of another build of the official is not warned of; it is the official, and its tables' ids are held as
  since Stage 177.
- **The level's model lives in its bench,** as MODELS.md §6 writes it, where the editor keeps it; the author's file in
  memory is left as it was (the kept bench's copy names it), so an authored bench is folded as before.
- **A level's word is on the top bar,** as a model chosen is said, not the message line: a person playing on the dev
  model is told once and not stopped.
- **The check of a model's data** is at its first choice (some 40 ms a model), not as the list is read: from then on it
  is listed with the reader's words and cannot be chosen.
- **Under another model a replay compares nothing,** a command's outcome and a run's ticks too: either may differ where
  the readings do.

## 7. Results

On GitHub's runners (Linux; this Mac's slots were full):
- **The new cases and the cases this stage turned:** `test_model_identity.cpp` 6 of 6 (137 assertions; the official
  model's files: 74), `test_journal.cpp` 11 of 11, `test_model_switch.cpp` 4 of 4 (the cup's highest 36.5 C on the
  official, 37.3 C on the dev model, as Stage 1207 measured), `test_lab.cpp`'s "a save that is not one" (run
  51638913319). `test_state.cpp`'s second case refused the unknown species until it was turned too.
- **After main was merged into stage-1207 and it into this:** every case of `model_identity`, `model_switch`, `journal`,
  `lab`, `level`, `screen_replay`, `schema`, `library`, `resume`, `author`, `ui` (56), `packs`, `settings`, `puzzles`;
  `game_tables`, `lab_state_declared` and their self-tests: 193 entries, every one passed but `state.2` (above; run
  51644983833). Then, with `state.2` turned: `state` (6 of 6), the `*_no_engine` and `*_no_libm` ctests,
  `godot_adapter_includes`, `data_sources` (and its twin and self-test), `capi_c_smoke` (the engine's version),
  `chem_tool_replay` and every `datagen_*`: 40 entries, every one passed (run 51648221050).
- **The schemas** were written by `chem_tool schema --write` on the runners (`chem-bench-2`, `chem-experiments-1`,
  `chem-journal-1`, `chem-save-2`); `lab_tests.schema` holds them.

## 8. Left over

- **A golden record's header** (MODELS.md §6) is not written: a header line in `bench/verify/<id>.jsonl` moves every
  record's file, and records per model are T-MODEL-3's.
- **The land writing the official model's version** when a model file changes, and its ctest (MODELS.md §5, §10's row):
  not built here; `OFFICIAL_VERSION` stays in code.
- **A screen replay** (`ScreenReplay`) opens its labs on the build's tables, as before; it compares no digest, and a
  save made on another model says so on its message line.
- **Registrations** (§3.2's second row) wait for T-MODEL-4.
