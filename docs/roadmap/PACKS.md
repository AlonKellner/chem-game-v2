# The engine and its packs (T-PACK, T-FND)

**Stage:** 466 (2026-12-14), docs only. The user asked for the track and approved its plan on 2026-12-14. Each
stage's scope is still the user's when it is taken. Requirements: `REQUIREMENTS.md`, R-PACK-1 to R-PACK-7 (source
U8). Stages: `ROADMAP.md`, T-FND-1 to T-FND-7 and T-PACK-0 to T-PACK-14.

It describes main at 43d2fd9b (GAME_SPEC 0.461.0). **Status** (2026-12-21): of the foundations, T-FND-1, 2, 3 and 5 are
done and T-FND-6 but for its slopes; T-FND-4 and T-FND-7 are open; of the packs, T-PACK-0 alone is done (§9).

## 1. The ask

The user, 2026-12-14:

> The engine should have a modding oriented attitude, where the community may create code and data addins/plugins
> for the engine. The game itself should be separated into parts, where some are the core engine and logics which
> are not extensible or unchanging, and the others are the data, code and extras which are introduced by ourselves,
> based on data or anything else. These extra code and data should be treated as if they are community added
> features. For example, materials and their properties, or rendering effects and textures, or reactions and their
> data, or interactions between cells and new properties, and whatever you think could be reasonably treated as an
> extension to the basic generalized laws and properties that must be common to all chemical simulation systems.

The first half of the ask (general mechanisms where no data exists) is `GENERAL_LAWS.md`.

**The user's decisions** (2026-12-14):
1. **Code a player downloads runs as sandboxed wasm.** The community may also send pull requests that are bundled
   as native code. An automation accepts one that keeps a predefined structure and standard. Anything else (engine
   code, official content) goes through the normal review.
2. **Base data may be overridden,** as declared patches.
3. **Rendering: general primitives first.** Per-pixel source from outside comes later.
4. **Four layers** (§3). Official content is bundled and on by default. Community content accepted by the
   automation is bundled and off by default.
5. **Data is always one of these units, ours too.** "Vessels and instruments are definitely usually" such units.
6. **Every unit has a knob and a preset of its own,** beside any knobs it declares.

**The word: "pack", and "plugin" for a pack's code.** The user asked whether "mod" is the right word, and confirmed
this one at Stage 466's sign-off (2026-12-14: "'pack' it is"). Why:
- "Mod" says a change made from outside to a finished game. Here malachite is one, so the word misleads.
- The game has the word and the machinery already: level packs (`lab/pack.hpp`, `user://packs/`, `chem_tool pack`),
  and `EDITOR.md` §2.6 designed `chem-pack/1` with `pack.json` and `pack:id` ids. A pack of levels alone stays what
  it is today.
- "Mod" stays an everyday word for a community pack, in no format or file name.

## 2. What the game holds (main at 43d2fd9b)

Changed since: species are named by id and isomers can stand side by side (Stage 470); tables load in play and
`cg_lab_open_on` takes a set (Stage 478); the activity models and the rate laws stand behind one interface each, compiled
in (Stages 552, 574); 49 knobs, not 42.

| Area | Today |
|---|---|
| Tables | Embedded at build by `chem_datagen`; no loader in play. Ids are `string_view`s into static storage. A species is unique by formula and phase, so isomers cannot exist (T-ORG-1). Optics are a generated `switch (species.index)` |
| The kernel's extension points | Closed. `Kinetics::Law` is an enum; The activity models stand behind one interface since Stage 552 (`native/core/src/excess.hpp`), compiled in; the step's parts are `STEP_PARTS[]`, 17 member pointers; the invariants are `check_all`'s hand list. T-CORE-5's and T-CORE-7's "one interface" are built, as T-FND-6 (Stages 552, 574) |
| The lab's extension points | Compile-time tables. `Kind` is an enum of 15; ten are entries of components (`kinds.cpp`, `ui_kinds.cpp`), five are not yet (Vessel, Bag, Burner, Tray, Stopper). `Item` is one flat struct of about 100 members. `COMMANDS[]` holds private members of `Lab::Impl`. State records bind to fixed structs. A glassware shape is a branch of an if-chain (`glassware.cpp`). A knob mirrors `enum class Knob` |
| Species named in the lab | 57 uses of generated ids: the room's air, a thermometer's mercury, the spirit burner's ethanol, the bridge's potassium nitrate, glass, water's bubbles. The Bunsen's methane is not a species |
| The renderer | One per-pixel source of 10,131 lines, run by the GPU and the CPU. The scene is a hand-packed table whose offsets are typed twice (T-REN-1 unbuilt). Body kinds are told apart by float thresholds. Flame, fog and an absorbing gas already share one "field in a cone" path |
| Packs | Levels only (Stage 245): a zip of `experiments.json`, benches, tutorials and replays, read from `user://packs/`. A level's identity is a SHA-256 over its files (Stage 236). `EDITOR.md` §2.6's fuller design is unbuilt |
| The C API | 127 functions; callbacks only as host services. `cg_lab_open` takes no tables. No dynamic loading, scripting or registry anywhere |

## 3. Four layers

| Layer | What | Where | By default | Reviewed by | Its code runs |
|---|---|---|---|---|---|
| 1. The engine | What every chemical simulation shares: conservation through the three primitives, a cell's equation of state and its solver, a rate's form (a kinetic factor times an affinity), transport, the circuit, the tracer, the invariants, determinism; the lab's framework (commands, declared state, schema, journal, save); the pack loader | `native/` | — | normal review | native |
| 2. Official packs | Everything with concrete data or content, made or adopted by the maintainers: malachite, iodine, the standard glassware, the instruments, the burners, the effects, the first-year levels; and `general`, the general laws' parameter sets (`GENERAL_LAWS.md`) | `packs/official/<id>/` | on | normal review | native |
| 3. Community packs, bundled | Contributed by pull request and accepted by the automation: materials not officially added, vessels, instruments, effects, levels | `packs/community/<id>/` | **off** | the automation | native, through the sandbox |
| 4. Community packs, downloaded | A zip a player adds | `user://packs/` | off until enabled | nobody | wasm, interpreted |

- **With no pack the engine is the knobs' ideal limits.** `SpeciesTable::idealised()` is what it does when no model
  is registered. It builds and passes its tests so (ctest `engine_no_base`).
- **A community pack becomes official** by the maintainers' normal review, never by the automation.
- **Official packs are cut small enough that one knob means something:** by chemical family and by apparatus set.
  The cut is drawn from the data's own dependency graph at T-PACK-10.

## 4. A pack

`chem-pack/1`, a folder or a zip:

| Part | Holds |
|---|---|
| `pack.json` | id, version, title, authors, licence, the engine API it needs, its dependencies |
| Content, by type | species, reactions, solution and liquid data, electrode couples, optical media; glassware, instruments, item kinds, effects; knobs, about texts; benches, tutorials, experiments, plays, replays |
| `patches/` | declared overrides of another pack's values |
| `knobs.json` | the knobs it declares (§5) |
| `sources.json` | every number's source and licence, as `data/sources.json` holds the game's today |
| Gates | measured cases as data: conditions, the reading, its resolution, its source (T-PACK-4) |
| `verify/` | its levels' golden records |
| A plugin | optional code (§6) |

- **Ids are namespaced** (`pack:id`). Today's ids keep their bare names as aliases: an id is an interface
  (`REDESIGN.md` §3).
- **The pack set is identity.** The ordered set (id, version, SHA-256) is part of a level's identity (Stage 236),
  the journal and the save. A replay says which packs it needs.
- **The bake.** A pack set is merged, validated and resolved once: tables, then the estimators, families and
  anchors of `GENERAL_LAWS.md` §3, then the reaction set's components, then a tables hash. Bundled packs are baked at
  build; a player's set is baked once and cached by its hash. The same bits on every platform.
- **Patches.** A pack may change another pack's value only by a listed patch with its source. Two packs patching one
  value are reported; the player's order decides. Provenance says "patched by". An official pack's gates run on the
  official set alone. (This replaces `EDITOR.md` §2.5's "a pack never overrides a built-in number".)
- **Enabled or not** is the pack manager's: whether a pack's ids exist at all (the cabinet, the bake).
- **A missing pack is warned of, never refused** (the user's rule): a save carries the rows of the foreign species
  it holds.

## 5. Knobs by layer

**A knob lives in the layer that supplies what it switches.** A thing is off if its own knob, its pack's knob or its
category's knob is off: the strictest wins, as an item's knobs do over its bench's today. Today's 42 knob ids and
nine presets are kept.

**The engine's knobs,** there with no pack loaded:

| Kind | Off is | Today's knobs of this kind |
|---|---|---|
| One per engine process (the mask Stage 266 gave each part of the step) | that process's limit: a conductance of nought or without end | `loss.room`, `exchange.diffusion`, `exchange.buoyancy`, `mixing.column`, `mixing.diffusion`, `mixing.sides`, `mixing.settling`, `mixing.sedimentation`, `pressure.head`, `reaction.heat`, `wall.capacity`, `wall.conduction`, `wall.film`, `kinetics.instant` |
| One per category of what packs supply (an interface, or a class of the resolution chain) | the engine's ideal default for the whole category, whatever packs are there, now or later | `activity.electrolyte`, `activity.liquids`, `volume.expansion`, `volume.compressibility`, `volume.mixing`, `surface.capillarity`, `reading.error`, `reading.resolution`, `reading.tolerance`; new: every estimate to its ideal default |
| The lab framework's own | — | `reading.hand` |

**A pack's knobs:**
- **Declared knobs,** each bound to one thing the pack supplies (a model, a process, a law's term, an effect, a group
  of rows). Of today's: `burner.losses`, `burner.exhaust`, `piston.losses`, `probe.capacity`, `reading.lag`,
  `stir.heat`, `pump.efficiency`, `safety.burst`, `reading.wavelength`, `boil.floor`, `activity.born`,
  `conductivity.onsager`, `kinetics.nucleation`, `kinetics.secondary`, `kinetics.bubbling`, `kinetics.salt_effect`,
  `mixing.jet`. Which pack holds each, and whether the surface law is the engine's or `general`'s, is T-FND-6's and
  T-PACK-7's to settle.
- **One knob for the whole pack, and one preset ("without this pack"),** made for it.
  - Off masks the pack's links of the resolution chain. Its species and items stay: a vessel cannot lose what it
    holds, and a knob writes no state (`FEATURE_KNOBS.md` §2). Each value falls to the next link: another pack's, an
    estimate, the ideal default.
  - So `general`'s knob off is the listed chemistry alone, and a material pack's knob off is that material on the
    general laws alone.
  - **It is a fourth kind of knob, `source`,** beside `process`, `model` and `observation`. Off is a fallback, not an
    ideal limit. The ideal presets ("textbook") never include one. The shares (Stage 332) keep their reasons to the
    first three kinds; a pack's share of a result is reported apart.
  - A knob over table values is the bench's, switched between steps as Stage 362's variant table is.
- **Engine presets name categories,** so "textbook" and "ideal solution" cover a pack added later.

## 6. One plugin interface

`chem_pack.h`: plain C, structs prefixed by their size as `chem_api.h`'s are, calls in batches (arrays of cells, not
a call a cell).

**What a plugin may implement:** a rate law; an excess-Gibbs model; an estimator; a reaction family; a process of
the step with its links; a kind of link; an item's component (its build, step, reading, view and commands); a
baker (a solve run at the bake, as `chem_flamegen` and `chem_glassgen` are today); an export's writer; an
invariant's check.

**A plugin proposes, the engine disposes.** A plugin reads the views it is given and returns extents. Only the
engine calls `transfer`, `transform` and `conduct`, and it refuses an extent that runs uphill. Conservation and the
second law hold under any pack, and a pack's fault is reported, never fatal.

**Three ways to run one plugin, the same bits each way:**

| Tier | Layer | How |
|---|---|---|
| Direct native | official packs | compiled with the repo's flags (no fused multiply-add, no libm) |
| Sandboxed native | community packs, bundled | the plugin's wasm module compiled ahead to native (wasm2c or an AOT compiler), its memory apart |
| Interpreted wasm | downloaded packs | a sandbox with fuel and memory limits; its only imports the host's table |

- **The twin gate:** every bundled plugin is also built as wasm, and the sessions' digests are equal native and
  wasm, on the Mac, Linux and the web. It runs in main's verification, not at every land.
- **Never on the frame's thread unbudgeted.** Plugins run with the steps (Stage 164's thread) under a fuel budget.
- **A process declares to the guide** what drives it and what it reads. A process that moves matter every step
  without that makes steps short or lets them drift (Stage 441 met it: 195 steps for 78).

## 7. Rendering: general primitives

A pack adds an effect as an **instance** of a primitive, with data, formulas and fields baked ahead. The kinds of
body are the engine's, constants generated at build from the scene's one description: a run-time table in the
per-pixel source costs the GPU lanes. So the pass does not compile again when the pack set changes.

| Primitive | Instances today | Carries |
|---|---|---|
| A field medium | a flame's four channels, steam's cloud, an absorbing gas | channels with emission, absorption and scattering rows; harmonics for a flicker |
| A particle lattice | bubbles, flocs | a closed form of the clock: birth, size, rise; culled by box |
| A bend field | shimmer, a graded column's bent rays | an index's gradient; a path of its own for a body with none |
| A print layer | graduations, deposited crystals, a coat's drops and frost | strokes and textures on a surface, a block per ring |

- **One scattering law.** A field medium and a particle lattice both pass through Stage 457's `diffused(τ′, r)`.
- **Each primitive declares which of its rows are shape and which are colour.** A change of shape traces rays again;
  a change of colour re-colours. The kept beams and the zoom's tables key on that split (T-REN-ZOOM).
- **Each body has a stable id and its own frame,** not its index in the packed table.
- **A merge is kept only where it costs nothing,** by the mean frame, turn about, fitted and zoomed in. A merged
  tracer was slower before (TDD 83: 36.9 ms against 23.5). Where a merge costs, the effect keeps its own path under
  the one description.
- **Spectra come from the optics registry** filled at the bake, keyed by id. The renderer's key reads a body's rows,
  not the pack set: a pack that changes no body moves no key and no picture.
- **A wet powder's colour is mixed in play** (cached by ratio): it depends on the liquid's index, which follows its
  composition.

## 8. The standard and the automation

- **`docs/PACK_STANDARD.md`** says what a pack must be. **`tools/pack_check.py`** checks it: its structure and
  schema; its ids; every number's source and licence; a plugin that includes the interface alone, with no libm, no
  threads and no file; its budgets (the bake's time, a step's cost); its gates and golden records; the twin; the
  any-combination survey with it on. Each check is proven to fire on a broken pack.
- **`.github/workflows/pack-pr.yml`:** a pull request that stays inside one `packs/community/<id>/` is checked and
  queued on the land train. Anything else waits for the normal review.
- **It moves no official record:** a community pack is off by default, so the official goldens are checked with it
  shipped and off. A pull request that would move an official reading beyond its resolution stops at "records" for
  the user, as any land does.
- **Records are the Mac's.** A pack's own records are sent with it and only checked on the runners (Stage 263). A
  community pack's experiments add nothing to an official stage's `make records`.

## 9. The stages

**Bit:** every digest stays. **Δ:** readings move. A stage number is claimed as each starts (`make claim`).

### The foundations both tracks stand on (T-FND)

| Label | Scope | Bit/Δ | Size | Needs |
|---|---|---|---|---|
| T-FND-1 | **Species by id** (T-ORG-1): ids in equations, uniqueness by structure and phase, descriptors (`smiles`, groups, roles). **Stage 470:** ids, `smiles` and `form`, isomeric ions; a group scheme comes with the estimator that reads it (T-GEN-1, T-GEN-2), roles with T-FND-4. **Done: Stage 470.** | Bit | M | — |
| T-FND-2 | **Tables loaded in play:** datagen's parsing and its derived scans (a wall's pair for every condensed species with its own gas) as an engine library used at build and in play; owned ids; optics, solutions, liquids and electrodes keyed by id; `cg_lab_open` takes a table set. The embedded tables are that loader's output. Its own proof: every session's digest and `make verify-check` unchanged. **Stage 478** (`docs/TDD_478_TABLES_IN_PLAY.md`): `chem_tables` (`chemdata::load_tables`), a table's media, electrodes and names its own, a reaction's texts, `cg_tables_*` and `cg_lab_open_on`, `chem_tool --tables`; left to T-FND-4 and T-PACK-6: the lab's species named by index, the named optics that are no species. **Done: Stages 478, 504.** | Bit | L | T-FND-1 |
| T-FND-3 | (Stage 510) **Provenance:** every value's class, source and pack; `estimated` and `licence` in `sources.json` (T-LIC-1) and `tools/check_sources.py`; `chem_tool tables --provenance`; the trust page and about cards read it. **Done: Stage 510** (T-LIC-1's licences: chosen by the user, 2026-12-21; their files are left)**.** | Bit | M | T-FND-2 |
| T-FND-4 | **Roles, not names, in the core:** the solvent, the proton and hydroxide, the electron's reference, a wall's material; "the first liquid is water" lifted. A liquid stays a phase. **Open.** | Bit | M | T-FND-1 |
| T-FND-5 | **Cost by what a cell holds, shown on a table ten times the size** (T-CORE-2's rest): a synthetic table of 2,000 species in the pace gate; composing a frame no dearer either. Stage 525 (`docs/TDD_525_COST_BY_WHAT_IS_HELD.md`, ctest `table_cost`). **Done: Stage 525.** | Bit | M | — |
| T-FND-6 | **Rate laws and excess-Gibbs models behind interfaces** (the interface parts of T-CORE-5 and T-CORE-7): today's five laws, Pitzer, NRTL, Born and Redlich–Kister as registered implementations. A model gives its excess Gibbs energy **with its slopes: ln γ and its slopes in composition, partial molar volumes, the total excess volume, from the one model the density comes from.** Liquid and particle caps sized in play. A pure refactor, never inside another track's stage. **Part 1, Stage 552** (`docs/TDD_552_ACTIVITY_MODELS.md`): the activity models. **Part 2, Stage 574** (`docs/TDD_574_RATE_LAWS.md`): the rate laws. **Part 3, Stage 575** (`docs/TDD_575_CAPS_IN_PLAY.md`): the liquid and particle caps sized in play (98 of 128 particles and 6 of 8 liquids in use), within 1 % of the instructions on ten of twelve plays (the emulsion 1.9 %); a cell's liquid kinds stay 8. The slopes in composition come with their first reader (T-GEN-4). **Partly: Stages 552, 574, 575; left: the slopes of ln γ in composition** (meant to come with T-GEN-4; its Stage 563 brought none)**.** | Bit | L | Stage 463 landed; before T-SEP-3 |
| T-FND-7 | **Processes, kinds of link and invariants as registries:** `STEP_PARTS[]` ordered by declared constraints, the parts' order and the checks' ids as they are; `StepFlows`' rows by process; `check_all` a named table with each check's self-test; a process declares to the guide what drives it and what it reads. **Open.** | Bit | M | Stage 463 landed |

### Packs (T-PACK)

| Label | Scope | Bit/Δ | Size | Needs |
|---|---|---|---|---|
| T-PACK-0 | **The tracks' documents.** Stage 466 (`docs/TDD_466_GENERAL_LAWS_AND_PACKS.md`). **Done: Stage 466.** | — | S | — |
| T-PACK-1 | **`chem-pack/1`:** `pack.json`, namespaced ids with today's as aliases, dependencies, a fixed load order; today's level pack read as one; the pack set in the level's identity, the journal and the save; the three places and their defaults; `chem_tool pack check`, `list`. **Open.** | Bit | M | — |
| T-PACK-2 | **The bake** (§4), cached; bundled packs baked at build; the engine starts with none. **Open.** | Bit | L | T-FND-2, T-FND-3, T-PACK-1 |
| T-PACK-3 | **Patches:** declared overrides, conflicts reported, "patched by" in provenance. **Open.** | Bit | S–M | T-PACK-2 |
| T-PACK-4 | **Gates as data:** a measured case run by `chem_tool verify`; `data_sources` per pack. **Open.** | Bit | M | T-PACK-1 |
| T-PACK-5 | **The lab's registries** (T-LAB-5's rest; two or three stages): `Kind` a registry; Vessel, Bag, Burner, Tray and Stopper as components; a component's own state record, commands and schema variants. **Open** (T-LAB-5's first parts, Stages 182 to 185, came before it; the five kinds are still not components)**.** | Bit | L | — |
| T-PACK-6 | **Vessels and instruments as data:** a shape a revolved path in `glassware.json`, `chem_glassgen` a baker; an instrument a declared quantity with its resolution; the cabinet's tabs, the palette and the about texts from what each pack declares. **Open.** | Bit | M–L | T-PACK-5 |
| T-PACK-7 | **Knobs by layer** (§5): the catalogue a registry (the `Knob` enum gone); today's 42 assigned, their ids kept; presets naming categories; a knob and a preset made for every pack, of the kind `source`; the chain and the registries honouring a mask, switched between steps; K0 for a pack's processes; the settings' and the inspector's rows by pack. **Open.** | Bit (every knob on) | L | T-PACK-2, T-FND-6, T-FND-7 |
| T-PACK-8 | **The plugin interface** (§6; two stages, the kernel's then the lab's): the official models, laws, processes, components and bakers moved behind it; ctests `packs_only_api`, `packs_no_libm`. **Open.** | Bit | L | T-FND-6, T-FND-7, T-PACK-5 |
| T-PACK-9 | **The sandbox:** a wasm runtime chosen by measurement (its size, its licence, the web); limits; NaNs made canonical; the twin gate; the sandboxed-native tier. **Open.** | Bit | L | T-PACK-8 |
| T-PACK-10 | **The game cut into official packs:** first the cut, on paper; then, in stages that move no file, the lab's named species into roles and data and the tests split (`engine_tests` on a synthetic pack, each pack's tests its own); then **one move** of `data/` and content code into `packs/official/`, at a quiet time, on one train, every record byte for byte; ctest `engine_no_base`. **Open.** | Bit | L | T-PACK-2, T-PACK-6 to T-PACK-8, T-FND-4 |
| T-PACK-11 | **Rendering primitives** (§7; three stages): the scene from one description (T-REN-1), then the primitives, then the optics registry and the bakers. **Open.** | Bit (`make pass-ab`; the census before and after) | L | T-FND-2; Stages 441, 457, 460 and 465 landed; before T-REN-ZOOM's sixth stage |
| T-PACK-12 | **The standard and the automation** (§8). **Open.** | — | M | T-PACK-4, T-PACK-9, T-PACK-10 |
| T-PACK-13 | **The pack manager on the screen:** the three groups (official, community, yours), enable, order, conflicts, each pack's measured and estimated counts and its knobs; "needs pack X" in the replay library. **Open.** | — | M | T-PACK-2, T-PACK-7 |
| T-PACK-14 | **The proof, and later:** a first content stage delivered only as a pack (the halogens, T-Y1-6), with a template; a first pull request through the automation; then per-pixel modules from packs (after T-REN-LEAN-1) and migrations across engine versions (`EDITOR.md` §2.6). **Open.** | — | M each | T-PACK-12 |

### The order

- **At once, side by side:** T-FND-1 and T-FND-5 (core); T-PACK-1 and T-PACK-5 (lab).
- **Once Stage 463 is on main:** T-FND-6 (before T-SEP-3) and T-FND-7.
- **Once Stages 441, 457, 460 and 465 are on main:** T-PACK-11's first stage, between the frame's and the zoom's
  stages.
- **Then:** T-FND-2 → T-FND-3 → T-GEN-1 → T-GEN-3 → T-GEN-4 opens the general laws; T-PACK-2 → T-PACK-3 → T-PACK-7
  opens data packs and their knobs.
- **Milestones:** *any combination* (T-GEN-1 to 6, 8, 11) · *the game is its packs* (T-PACK-10, `engine_no_base`) ·
  *community packs* (T-PACK-9, 12, 13 and 14's proof).
- **After T-PACK-10 every new content stage lands as a pack.** Engine stages keep the normal workflow.

**The move of `data/` (T-PACK-10) is one stage,** because each piece of a move rebuilds every worktree, misses the
shared result cache and conflicts with every open branch:
- The records' own files stay where they are, or move last in a stage of their own: `bench/verify/*`,
  `data/times.json`, `data/pace.json`, `data/shares.json`. Their paths are written into `tools/land.py`,
  `tools/train.py`, `tools/merge_records.py`, `tools/records_fan.py`, `tools/check_pace.py`, `tools/shares.py` and
  `.gitattributes`.
- Git picks a merge driver by a file's path, so an old path kept as an alias cannot work. The new paths' driver
  lines go into `.gitattributes` and `tools/setup_git.sh` before a file moves, held by `tools/test_merge_drivers.sh`.

## 10. What the other sessions said (2026-12-14)

Seven sessions were at work on the machine. Each was sent the parts of the plan that touch it and asked what it
holds, what collides, and what in its findings should change the plan. All seven answered.

| Session | Holds | What it said | What it changed |
|---|---|---|---|
| The dev cycle (Stages 447 to 462) | the train, the claims, the records | The move in pieces is the plan's largest cost; the records' paths and the merge drivers (§9). The twin gate and the survey must not run at every land: a train's full gate is some 112 runner-minutes. A pack's pull request that moves a golden must stop at "records". Records are the Mac's | One move. The twin and the survey in main's verification or nightly. §8's rule on records. Its planned impact map by experiment is keyed by the layout the move leaves |
| Condensation (Stage 441, T-LIQ-17) | a vapour's dew and frost on a cold wall | Its coat is one more body kind by a threshold, a print layer of two textures. Datagen makes a wall's pair for each condensed species with its gas. A process must tell the guide what drives it. Notices flicker near a balance. A generated vapour needs saturation that reads to −20 °C | 441 lands before T-PACK-11. T-FND-2's loader runs datagen's scans. T-FND-7's declaration to the guide. T-GEN-2's gate at a cold wall; T-GEN-4's notices |
| The frame (Stage 464) | the census toward 120 frames a second | T-REN-1 between its stages, not under one. Kinds as compile-time constants. Time every merge turn about, by the mean frame. A pack that changes no body moves no key. Composing must not grow with the table. No wasm on the frame's thread | §7 as written; §6's thread; its census before and after each stage of T-PACK-11 |
| Haze and flocs (Stages 316, 457) | flocs; a haze by two fluxes, a powder under a liquid | `diffused` is a scattering layer's law, not a shape's. A wet powder is mixed in play. Solids need an index too; a third powder class. A sediment as strata (T-LIQ-20) before many precipitates | 457 lands before T-REN-1. §7's one law. T-GEN-10's classes and indices |
| Separation (T-SEP; Stage 460) | the column, its drift, a solution's index | What the excess-Gibbs interface must return, or a column's rest state stops being the thermodynamic one. An estimated volume can flip a solute's direction in a field. Reuse 460's index model. Keep "apart" as the strata's flag. A shared bend costs 1 to 7 % where nothing bends | T-FND-6's slopes, before T-SEP-3. T-GEN-8's gate. T-GEN-9's flag. §7's bend with a path for no gradient |
| The zoom (T-REN-ZOOM; Stage 465) | the zoom's cost, kept beams keyed by body | T-REN-1 after 465 and before its sixth stage. A frame's work follows the vessels' area on the screen (173 to 3,967 pixels read a frame from fitted to 6x). Stable ids and a body's own frame. Shape rows against colour rows | §7's ids, its split, its timing zoomed in (`data/plays/zoom.json`); T-GEN-10's shape key |
| The pace (Stages 450, 463) | the guide, `react()`, alum and the bell jar | Stage 463 is the mechanism default kinetics needs. Screen candidates cheaply; a margin for an estimate's error. Anchors shift what was fitted together. A pack's knob off is a fallback, not an ideal limit | T-FND-6 and 7 after 463. `GENERAL_LAWS.md` §3.3 and §3.4. §5's fourth kind of knob |

**Rules for every stage of the three tracks:**
- A stage that rewrites a shared file mechanically (T-FND-6 in `thermo.cpp`, T-FND-7 in `sim.cpp`, T-REN-1 in the
  per-pixel source) is Bit, does nothing else, is announced through `make claim`'s topic, and lands between the
  stages of the sessions that hold that file, not under one.
- No Δ stage of T-GEN lands while another session's Δ stage on the same experiments is on the train.

## 11. What every stage keeps

Beside `REDESIGN.md` §3:

- **The engine builds and passes its tests with no pack.**
- **A lab with every knob on and only the official packs enabled is the game as shipped.**
- **Conservation and the second law hold under any pack:** a plugin proposes, the engine disposes.
- **The same bits:** the bake on every platform; a plugin in each of its three tiers.
- **Every number in every pack has a source and a licence.**
- **Ids are an interface:** today's species, reaction, kind and knob ids are kept or aliased.
- **A missing pack is warned of, never refused.**

## 12. Decisions that come at their stages

Each is the user's.

| Stage | Decision |
|---|---|
| T-PACK-0 | ~~The word: "pack" and "plugin", or another~~ **Decided 2026-12-14:** "pack" |
| T-PACK-9 | The wasm runtime |
| T-PACK-10 | The cut of official packs; when `data/` moves |
| T-PACK-12 | **A stage's sign-off against the automation.** Today no stage is complete without the user's sign-off. Recommended: a community pack is not a stage; it is off by default, moves no official record and needs no sign-off; whatever would move one stops for the user |
| T-PACK-12 | **How the automation's native code runs.** Recommended: through the sandbox, never direct native. Nobody reviewed it, and it ships in the release |

## Open

- **A sandboxed plugin's cost** is not measured: interpreted wasm is taken to be several times slower than native,
  and wasm compiled ahead to be near it. T-PACK-9 measures both before either tier is offered.
- **The web build** runs the game as wasm already (Stage 251). How a plugin's module runs there (beside the game's,
  by the browser, or inside it) is T-PACK-9's to find.
- **Per-pixel source from a pack** waits for the source in modules (T-REN-LEAN-1) and a way to run a pack's source
  on the CPU for the truth. It is not designed here.
- **Where packs are hosted** is not decided. A zip is enough at first (`EDITOR.md` §4).
