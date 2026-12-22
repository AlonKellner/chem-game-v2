# The editor: authoring experiments without C++

**Requirements:** R-ED-1 to R-ED-8 (`REQUIREMENTS.md`).
**Status** (2026-12-21): built, §3's steps 1 to 6 (T-ED-1 to T-ED-5, Stages 143 to 245); step 7 (T-ED-6) in part.
**Stage:** 141 (2026-12-02).
**Research** (every loader's keys, draft JSON Schemas, comparable products): `research/R6_editor.md`.

The user, 2026-12-02: "An editor is a very strong idea and is a strict requirement".

The earlier answer it endorsed: a bench editor, a tutorial editor, and documented, validated JSON, so a professor can
build their own experiments, unknowns and quotas to fit a syllabus.

## 1. What an experiment is made of today

(As of Stage 141, before the stages of §3: strict keys and the JSON Schemas are Stage 143's.)

An experiment is three files:
- **a bench**, `chem-bench/2`, loaded by `Lab::open` (`native/game/src/lab.cpp:29-707`). Its keys are `format`,
  `note`, `readings`, `seed`, `grid`, `room`, `items`, `goals` and `setup`;
- **a tutorial**, `chem-tutorial/1`, loaded by `Tutorial::open` (`tutorial.cpp:340-509`). It has steps with checks,
  plays, a report and results;
- **a catalogue entry** in `data/experiments.json`.

On top of these:
- **Supply pictures**, captured by `chem_tool capture`.
- **A `data/sources.json` entry** for every number. Benches and tutorials are `design`, by 17 glob entries.
- **Tests by convention**, in `native/tests/game/test_experiments*.cpp`. 63 experiments are played in all three
  modes, and 4 in two.

**How strict the loaders are.** Every loader is hand-written over nlohmann::json 3.11.3, and their strictness
differs:
- **Unknown keys rejected:** conditions, checks, steps, the part and rig patterns, and play steps.
- **Unknown keys ignored:** the bench (top level and items), the tutorial's top level, report items, catalogue
  entries and all 66 lab commands.
- **Wrong types ignored:** an optional number of the wrong type silently takes its default
  (`number()`, `lab_impl.hpp:421`). `"loss": "0.3"` gives 0.5 with no error.

**There is no JSON Schema.** The formats are described in prose in GAME_SPEC §13.

**What needs C++ today:**
- the 66 commands and about 45 condition keys;
- the report's expression language;
- the 11 item kinds and their physics;
- glassware shapes and lamp gases (data, but compiled);
- species, reactions, solution data, liquids and spectra, compiled by `chem_datagen` with a `static_assert` proof of
  balance.

## 2. Decisions

### 2.1 A native editor, drawn by the game's own screen

- **The editor lives inside the game.** It is an author mode drawn by `Ui`, like the part, goal and notebook editors
  (`ui_editor.cpp`, `ui_notebook.cpp`), and tested through `Ui::locate` and person-paced plays like every screen
  feature.
- **A Godot editor plugin is out.**
  - The host is thin by rule.
  - The GDScript budget is at 300 of 300 lines (`engines/godot/tools/*.gd`, ctest `gdscript_budget`).
  - A plugin escapes the budget only because `addons/` is excluded (`tools/check_gdscript_budget.py:15-17`). That is
    a loophole, not a permission.
- **One build for everyone** (the user, 2026-12-02; §2.7). The editor ships in it. There is no teacher mode (the
  community pivot, 2026-12-06: `COMMUNITY.md`).
- **A separate tool comes later**, as a validator beside the editor (`chem_tool verify`, `chem_tool schema`), never
  as the editor.

### 2.2 Author by doing, not by typing JSON

- **A bench is authored by arranging it.**
  - An author mode starts from an empty bench, or from any experiment's.
  - It offers the whole cabinet (every glassware and species) as a supply palette.
  - The author arranges it with the player's own gestures.
  - The missing primitive is `Lab::bench()`: the lab as it stands, written back as `chem-bench/2`. That is `items`,
    plus `setup` commands for what has no item key (tubing, stands, attachments).
  - It is round-trip tested: `open(bench(lab))` digests as the lab at step 0.
  - This is Beyond Labz's "save state" model
    ([source](https://beyondlabz.freshdesk.com/support/solutions/articles/63000017187)).
- **A tutorial is authored by recording it.**
  - The author plays the experiment once, and each gesture becomes a step's `play`. The screen already knows each
    gesture's locate name.
  - The editor proposes a check per step from the state after it.
  - Recording closes a gap the loaders leave: a tutorial's gesture targets are not validated against `Ui::locate`
    names when it opens.
- **None of the comparable products asks instructors to write step-by-step checks of the lab's state.** These are
  ChemCollective, Beyond Labz, Labster, PhET and Model ChemLab (`research/R6_editor.md` §5). It is this game's
  hardest authoring surface, and recording is what makes it practical.
- **An item inspector** edits:
  - contents, ranges `[lo, hi]`, `one_of`, label and temperature;
  - `readings` and the seed.

  A "roll another seed" button shows what a player would get, through the instruments and not the truth.
- **Text panels** edit the text, why, checks, fails, report and results. Their fields come from the descriptor table
  (§2.3), with labels, units and ranges.

### 2.3 One description per format: loader, schema and editor cannot drift

- **The table.** `lab/schema.hpp` holds `struct Key { name, type, required, lo, hi, unit, doc, kinds }`, one table
  per format, per item kind, per command and per condition key. It is used three ways:
  1. **Strictness:** a generic `check_keys(json, table)` at the top of each loader rejects unknown and wrong-typed
     keys. This fixes the silent fallback and the ignored command typos.
  2. **Schema:** `chem_tool schema <format>` emits JSON Schema 2020-12, with enums filled from the compiled tables.
  3. **The editor's fields:** label, unit and nudge range, as the part editor's `scales()` does (`conditions.hpp:44`).
- **Drift tests (ctest):**
  - The emitted schema equals a checked-in `data/schema/*.json`, so a change is a format change and needs approval,
    like the goldens.
  - Every file under `data/` validates against it.
  - **A loader cannot read an undeclared key:** a recording accessor wraps the json in tests and is diffed against
    the table.
- **Why not a reflection library.** reflect-cpp and glaze would mean rewriting every loader and splitting parsing from
  building, plus a new dependency. The repo's precedent for "one source, two consumers" is `chem_datagen` and
  `optics_pixel.glsl`.

### 2.4 Every authored experiment is verified by playing it

`chem_tool verify <pack>` generalises the test harness `native/tests/support/pupil.hpp`, moved into
`native/game` as `lab/verify.hpp`. It is also a C API call, so the editor's "test" button runs it:
1. **Static.** The schema, then `Lab::open`, `Tutorial::open` and the catalogue's own checks.
2. **Lint.**
   - Every gesture target resolves at its step.
   - Every named item, species and goal exists.
   - Every vessel has a label under `readings: instruments`.
   - Every report truth evaluates at the end.
   - Warning: a tolerance tighter than the instruments' resolution can support.
   - Error: a check that reads a hidden quantity.
3. **Played to its end in three modes:** strict, at a person's pace, and free. The invariants are checked, and the
   run fails on a step that never passes, a standing clock, a refused gesture or `conserved` false.
4. **Across the unknowns.**
   - Every `one_of` entry, and every range at its low end, middle and high end, played strict.
   - The report's truth must lie within tolerance of an answer computed from **instrument readings**: the reference
     student's answer.
   - This is what makes an unknown assignment trustworthy. The repo does it by hand today for `qualitative`
     (`test_experiments_e.cpp:218`).
5. **A golden record.** The strict run's digests are kept with the pack. A game update re-verifies installed packs
   and flags those whose outcome moved, as `make sessions-check` does for the built-in sessions.

### 2.5 Sources for authored content

- **Benches and tutorials are design by nature.** A pack carries its own `sources.json`, and the validator requires
  at least one `design` reason per file.
- **Physical data in a pack** (a fictional species, a pack reaction's kinetics) is `design` ("a fictional reagent")
  or `measured` with a citation. The game shows it with a badge: authored, not verified, or cited by the author.
- **A pack changes an official number only by a declared patch** (rewritten 2026-12-14, the user's decision;
  `PACKS.md` §4; it was "a pack never overrides a built-in number"). The patch names the value and its source, the
  provenance says "patched by", and the set of packs is part of a level's identity. Every measured gate test
  (`native/tests/test_measured.cpp`) runs on the official set alone, so it stays true.
- **Promotion into the repo** goes through the normal stage workflow, with real sources and test cases.

### 2.6 Packs

**Simplified 2026-12-06 (T-ED-5, `COMMUNITY.md` §5):** a level pack is a zip of `experiments.json` with its benches
and tutorials, and optionally its replays, read from `user://packs/`, each level with its identity (§2.7). The fuller
design below is the later direction.

**Since 2026-12-14 that later direction is `PACKS.md`** (T-PACK): the same `chem-pack/1`, now holding species,
reactions, vessels, instruments, effects, knobs and code as well as levels.

`chem-pack/1` is a folder or a zip:
- `pack.json`: id, version x.y.z, title, author, license, the game version it needs, and the format generations;
- `experiments.json`, `benches/` and `tutorials/`;
- `sources.json`;
- `verify/`, the golden record.

Rules:
- Ids are namespaced (`pack:id`), so progress and content cannot collide.
- Packs are read from `user://packs/`; the host stays a file reader.
- **Migrations.** Every format bump comes with a pure migration function and a fixture test of an old file. Behaviour
  changes that keep the format (Stage 134 re-laid every bench at 56 × 30 using `tools/taller_bench.py`) ship as
  declared migrations, so packs outside the repo follow them too. This is Factorio's model
  ([mod structure](https://lua-api.factorio.com/latest/auxiliary/mod-structure.html),
  [migrations](https://lua-api.factorio.com/latest/auxiliary/migrations.html)).
- **Built-in species and reaction ids become a public API:** deprecated with aliases, never removed.
- **A pack's hash is recorded with progress**, so a changed pack does not inherit "done".

### 2.7 Limitations a file declares: a level's rules (the user's design, 2026-12-02; levels as challenges, 2026-12-06)

**Since Stage 231 the limits are called rules on the screen**, and a level is a challenge (`COMMUNITY.md` §3). The
2026-12-02 design below stands but for its last two parts and its integrity paragraph, rewritten for the community
pivot (marked).

The user, 2026-12-02:
> "The game is a sandbox, where some things may be loaded from a file, but student builds shouldn't be limited in
> general, only on specific files which specify a limitiation for the game engine to apply. The sandbox editor should
> even allow the player to introduce the limitations, that's how professors should create the files they hand to
> students, and the students in turn can do the same if they know how. The most I'll allow is a teacher mode for the
> game/editor, which may be enabled in settings, but that's only if the teacher features will clutter the student
> experience."

So the design has four parts:
- **One build, a sandbox, unlimited by default.** There is no separate student or instructor build. Everything
  (debug panel, exports, the editor, the truth) is available unless the file in play says otherwise.
- **Limitations are data in a file.** A bench, tutorial, experiment or pack may declare `"limits": {...}`, and the
  engine applies them while that file is open and no longer. The limits are:
  - `debug: false`: no debug panel and no truth export;
  - `readings: "instruments"`: this exists today;
  - `instruments: {"ph": false, ...}`: an instrument or readout withheld;
  - `card_values: false`: a tutorial card shows no live value for a hidden quantity;
  - `sensing: "instruments"`: parts and monitors sense only what an instrument could;
  - `report_truth: "after_check" | "never"`;
  - `knobs: "fixed"`: the feature knobs are locked as the file sets them;
  - `speed_most`;
  - `supplies`: the cabinet limited to the file's list.

  The same descriptor table that validates the formats (§2.3) lists them, so each has a schema, a doc line and an
  editor field.
- **The editor authors rules like anything else.** Anyone makes a level by building the bench, recording the
  tutorial, and ticking rules in the inspector.
- **A player edits a copy, which is another challenge** (rewritten 2026-12-06; was "a student may untick them" and "a
  teacher mode, only if needed"). There is no teacher mode.
  - Playing a published level holds its rules: the settings' rule switches are shown locked.
  - To allow more, the player edits the level, or chooses "edit a copy": the author mode opens on a copy, under a new
    id in "Yours", which records `from: {id, sha256}` (the level it came from and that level's identity).
  - Any edit changes a level's identity, even rolling another seed. So an edited level is another challenge.

**What the rules do and do not protect** (rewritten 2026-12-06). Because any player can edit a file, rules shape the
challenge: they keep the answer out of view while it is played. They are not security. **What stands in place of
security is the level's identity** (`COMMUNITY.md` §3): a journal records the level's files and their SHA-256 at
each open, so anyone loading a replay sees whether it was the published challenge, an edited copy of it, or a level
they do not have. A player who strips the rules from a file has played another level, and the replay says so.
(Was: integrity from a seed per student, consistency grading and verification by replay on the instructor's side;
the seed per student retired in Stage 231, the grading dropped.)

**The five places truth shows today.** Each becomes one of the limits above:
1. The debug panel is always available (`ui_reports.cpp:459-461`), and its export hands out the whole `chem-save/1`.
2. `cg_lab_report`, `cg_ui_report` and `cg_lab_save` return the truth (`chem_api.h:118,419,126`).
3. A tutorial card shows the live value it waits on ("now 1.509 g", `conditions.cpp:987`).
4. Monitors, parts and the part editor read the truth. This is a known gap since Stage 50 (GAME_SPEC.md:5062).
5. The bench file itself: `one_of` and ranges come from one seed, so the answer is computable offline. Hiding cannot
   answer this one; in a community game it need not (a level's seed is its bench's, the same challenge for
   everyone).

A file's rules are recorded in the journal, with the level's identity (T-COM-1), so whoever watches a replay sees
what it was played under.

### 2.8 Species and reactions without a rebuild (later)

**Since 2026-12-14 this is planned as stages:** `PACKS.md` §9's T-FND-1 (species by id), T-FND-2 (tables loaded in
play) and T-PACK-2 (the bake); a fictional reagent with estimated properties is `GENERAL_LAWS.md`'s T-GEN-12.

- **What already works.** It is safe in principle: `Reaction::make` refuses an unbalanced reaction at run time, so the
  build's `static_assert` is a second proof, not the only one. A `Simulation` already takes its own reaction list
  (`sim.hpp:133`).
- **What blocked it at Stage 141** (lifted in part since, by Stages 148, 470 and 478: a table owns its names, its
  spectra and its electrodes, and is read in play; a set still holds the build's species first, until T-FND-4):
  - Ids are `string_view`s into static storage.
  - `builtin_species()` is a global singleton read everywhere.
  - A save stores a species count and assumes the table only grows at its end.
  - Spectra, solution data and liquid data are compiled per species, and the spectra are part of `RENDERER_KEY`.
- **The order:**
  1. Per-bench reaction subsets: disabling reactions is cheap and needs no new identity. **Done: Stage 386** (a
     bench's `laws`: a reaction rated, instant or inert).
  2. Fictional reagents ("unknown acid X", a custom pKa and spectrum), appended, keyed by id in saves, and marked
     design. This is ChemCollective's most-used authoring feature. **Open** (T-GEN-12).
  3. Pack reactions over existing and pack species. **Open** (T-PACK-2; Stage 478 reads them in play, no pack yet).
- This shares its first step with the organic track's species identity by id (`UPPER_YEARS_ORGANIC_BIO_POLYMER.md`
  §2). Do it once, for both.

## 3. Order of work

1. **The descriptor table:** strict keys, `chem_tool schema` and the drift ctests. No screen work, but every later
   step is safer. **Done: Stage 143** (T-ED-1).
2. **`Lab::bench()`**, round-trip tested. **Done: Stage 198** (T-ED-2).
3. **`chem_tool verify`**: the harness moved into `native/game`, the unknowns' sweep and the golden record, exposed
   in the C API. **Done: Stages 199, 203, 204** (T-ED-2). A pack's own golden records are T-PACK-4's.
4. **File-declared limits and per-student seeds** (§2.7). **Done: Stage 214** (T-ED-3); the seeds per student retired in
   Stage 231, the limits kept as a level's rules.
5. **The author mode:** the palette, the inspector, the tutorial recorder and the text panels. Tested by `Ui::locate`
   and a person-paced play in `data/plays/`. **Done: Stages 220, 227, 230, 234, 237, 240** (T-ED-4).
6. **Packs:** simplified (§2.6): a zip of levels, `user://packs/`, each level's identity. **Done: Stage 245** (T-ED-5).
   Versions and migrations later (T-PACK-1, T-PACK-14).
7. **Later:** reaction subsets, then fictional species and reactions (§2.8; T-ED-6). **Partly: Stage 386** (the
   subsets)**; left: fictional reagents (T-GEN-12), a pack's species and reactions (T-PACK-2).**

## 4. Open

- **Questions for the user:**
  - *Answered 2026-12-02:* one sandbox build; limits only from the files that declare them; the editor authors them;
    a teacher mode only as a setting, and only if teacher features would clutter the student's screen (§2.7).
    *Amended 2026-12-06:* no teacher mode; a published level's rules are held while it is played; a player edits a
    copy, which is another challenge.
  - ~~Is "authored, not verified" an acceptable state for pack physics, or should packs be limited to built-in
    species?~~ *Answered 2026-12-14:* a pack carries its own physics, each value with its provenance (`PACKS.md`).
- Who hosts packs? A zip is enough at first.
