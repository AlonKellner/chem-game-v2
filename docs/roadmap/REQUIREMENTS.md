# Requirements

**Stage:** 141 (2026-12-02). The community pivot (Stage 231, 2026-12-06; U6) dropped, rewrote or moved the teaching
rows and added the community's (R-COM-*).

Every requirement the roadmap set plans, each with:
- **a stable id**, which stages cite in their TDD documents;
- **its source**;
- **what meets it**;
- **today's status:** met, partial or unmet, against main at e4a9352 (GAME_SPEC 0.137.1);
- **the document that plans it.**

A requirement is closed only by the user's sign-off on the stage that meets it, and its row is then updated.

## Sources

- **U1:** the user, 2026-12-02. They asked for the document set, and named the GPU knob, the feature knobs, the
  editor ("a strict requirement"), tools without lessons, the missing and additional experiments (reverse osmosis),
  the upper years' blind spots, extensive exports and replays, and "the rest of your ideas".
- **U2:** the answer of 2026-12-02 that U1 endorsed ("The rest of your ideas were good, so include them"). Its
  ideas: authoring, per-student unknowns and grading, LMS, replay, theory against reality, a lecture mode, a trust
  page, data export, deployment and accessibility, timetable fit, group work, a molecular view.
- **U3:** the user's answers, 2026-12-02, after reading the set:
  - "The goal is for this game to be open source for now, but if that proves bad for the purpose of using some critical
    data - I'm open to suggestions".
  - Per-reading noise is fine "as long as we also add a randomness seed which makes CPU sessions fully deterministic
    (or at least optionally fully deterministic)".
  - Instrument-only spectra: "Yes".
  - The game is a sandbox: limits only from files that specify them, which the editor lets anyone author, with a
    teacher mode in settings only if teacher features would clutter the student's screen (quoted in `EDITOR.md`
    §2.7).
- **U4:** the user, 2026-12-02 and 2026-12-03, asking for the redesign (`REDESIGN.md`) and choosing its terms: the
  kernel's speed and generality first; "at least 10x possible" in every scene (2026-12-01, Stage 132); session
  records split into measured results and determinism digests; stages on main one at a time; a roadmap stage that
  touches the kernel waits for the redesign stage it stands on.
- **U5:** the user, 2026-12-03, asking for "a set of visual and behavioral improvements to this game, centered
  around liquids and their effects, animations and textures", and their answers the same day:
  - the stream's centre may fall vertically, but "the liquid should always meet the first target vessel surface
    exactly on the center. If needed, the pouring vessel will move to make sure that happens"; at the lip it joins
    the surface by "exactly the same manner and mechanism as the overflow surface tension";
  - bubbles and drops at their simulated size;
  - an animation is "a deterministic function, which given a timestamp and the parameters produces a frame, without
    the need to calculate the full progression up to that point", in simulated time, cyclic if that helps;
  - "smooth changes to the flame parameters should result with smooth visual changes", and "the same should be true
    for bubbles and all animation types";
  - "the surface is never truely flat. Don't over do it, but find good enough approximations which will look good."
- **U6:** the user, 2026-12-06, the community pivot (`COMMUNITY.md` §1): the class features "out of hand"; a
  community sandbox instead, with replays, levels to edit and load (goals, tutorial-like instructions), side-by-side
  replays and comparisons, local feature toggles, many players' replays loaded at once and navigated, nothing tied to
  a class such as grading. Their decisions: the class layer retired (Stage 231), the lab report kept, toggles as game
  settings first, levels as challenges.
- **C:** `docs/CURRICULUM.md` (the user, 2026-11-24): the first-year canon and its principles.

## GPU quality (`GPU_QUALITY.md`)

| Id | Requirement | Source | Met when | Status |
|---|---|---|---|---|
| R-GPU-1 | A quality knob with OFF and several steps of increasing cost | U1 | A player setting OFF, LOW, MEDIUM, HIGH, ULTRA, MAX (and Automatic) changes the pass's cost monotonically, measured per tier | Unmet. One runtime dial (`optics_budget`, no measurable effect) and one environment variable (`LAB_RAY_POINTS`) |
| R-GPU-2 | OFF: the GPU does basically nothing; placeholders are drawn | U1 | No RenderingDevice work; vessels and instruments drawn flat by the CPU | Met (Stage 244). With no pass (no RenderingDevice, or its shaders compiling) the screen draws every body flat on the CPU (`ui_flat.cpp`): vessels, their layers and liquids in the colour of the room's light through them, flames, screens' pictures; a thermal camera's screen a dark rectangle (TDD 244, Open) |
| R-GPU-3 | At OFF the spectral probe and every instrument work on the CPU, efficiently | U1 | Every probe and instrument reading at OFF equals its reading at HIGH, within the probe's existing CPU budget | Met (Stage 244). A flat screen composes in its own draw, once a frame, so every probe reads with its own budget; a flat probe's counts equal a passed one's exactly (`test_flat.cpp`) |
| R-GPU-4 | MAX renders as much as possible within the frame rate on the strongest GPU a player will reasonably find | U1 | MAX defined on an RTX 4090/5090-class GPU, held by the governor at the display's refresh | Unmet |
| R-GPU-5 | The default keeps the frame rate on the user's M3 Pro | U1 | `cost.json`'s marks within 8.3 ms on the M3 Pro, measured | **Unmet. Measured 2026-12-02: stirring 20.8 ms, pouring 10.4 ms, settled 6.9 ms (a CPU floor). Stage 171: stirring 11-13 ms. Stage 187 (a governor of the rays' budget): pouring 13 ms, stirring 10-12, the steaming bath seen close 64 ms (181). Stage 201 (a lean pass): settled 7.0, the bath seen close 13 at the floor's budget, 29 to 55 governed; Stage 216: the governor holds the floor there** |
| R-GPU-6 | Each tier is measured and accepted (O4 against its own truth; the eye) | derived | §5 of the document passes per tier | Unmet |

## Feature knobs (`FEATURE_KNOBS.md`)

| Id | Requirement | Source | Met when | Status |
|---|---|---|---|---|
| R-KNOB-1 | Every simulated phenomenon is a knob, all on by default; a lab with every knob on is unchanged | U1 | The catalogue's knobs exist; every golden unchanged | Unmet. Only `frozen`, `held` and `readings` exist |
| R-KNOB-2 | Any phenomenon can be simulated in isolation | U1 | Each knob's isolation test passes, and the invariants hold under the sampled combinations | Unmet |
| R-KNOB-3 | Some knobs are set per vessel | U1 | Process knobs on an item's cells | Unmet |
| R-KNOB-4 | Some knobs are set per area on screen | U1 | Areas of bench squares resolve knobs per item; a model knob in an area is a shadow lab | Unmet |
| R-KNOB-5 | A theory-against-reality view | U1, U2 | A shadow lab under a preset, its readings beside the real ones; each reason's share measured in the report | Unmet. The report's `ideal` and `why` are typed by hand |
| R-KNOB-6 | Side-by-side runs | U1, U2 | Two labs in lockstep by the clock, identical when no knob differs | Unmet. Controller trials are the precedent |

## The editor (`EDITOR.md`): a strict requirement

| Id | Requirement | Source | Met when | Status |
|---|---|---|---|---|
| R-ED-1 | An in-game editor for benches (arrange, then save) | U1, U2 | `Lab::bench()` round-trips; the author mode saves a `chem-bench/2` | Met. `Lab::bench()` round-trips (Stage 198, D8); the author mode arranges a bench and keeps it as a `chem-bench/2` of clean items (Stage 220, D14; its inspector, recorder and panels: T-ED-4's later parts) |
| R-ED-2 | Tutorials and lessons authored by recording a played run, with checks, reports and results edited in panels | U1, U2 | A recorded tutorial plays to its end in three modes | Met: recorded, its checks proposed and ticked, played back strictly before it is kept (Stage 234); its texts written and the whole tested in three modes (Stage 237); its report and results in the panel's tabs, their quantities picked, each truth's value at the last test's end (Stage 240) |
| R-ED-3 | Unknowns, seeds, quotas and reports are authored | U2 | The inspector edits ranges, `one_of`, seeds and goals, and previews a player's draw | Partial. The inspector edits ranges, `one_of`, the seed and its roll, readings and limits, and shows the file as a player opens it (Stage 230; "as played" since Stage 231); goals written by the outbox's editor in the author mode, the report's questions in the tutorial's panel (Stage 240); quotas still by the file |
| R-ED-4 | No C++ for content; every format validated against a schema that cannot drift from its loader | U2 | The descriptor tables, strict keys, `chem_tool schema`, and the drift ctests | Partial (Stage 143): every authored format is checked strictly against `lab/schema.hpp`'s tables, its JSON Schema printed (`data/schema/`), and ctests hold the data, the schemas and the loaders to the tables. Species, reactions and new conditions still need C++ or a rebuild |
| R-ED-5 | Authored content is verified automatically | derived | `chem_tool verify` plays three modes and the unknowns' sweep, and records a golden | Partial. `chem_tool verify` (Stage 199) checks any catalogue's experiments and plays each in the three modes; the reference answer, the lints and the unknowns' sweep (Stage 203) hold the 14 experiments with unknowns at every point; each experiment's golden record (Stage 204) holds its outcome after every change. A pack's own records wait on packs (T-ED-5) |
| R-ED-6 | Levels are shared as packs (simplified 2026-12-06, U6: a zip of `experiments.json` with its benches and tutorials, optionally its replays) | U2, U6 | Packs read from `user://packs/`, each level with its identity (R-COM-1, Stage 236); `COMMUNITY.md` §5 | Unmet |
| R-ED-7 | A file can keep the truth from view while it is played; what was played does not rest on hiding | U2, U3, U6 | File-declared limits (a level's rules) cover the five places truth shows; a replay says which challenge it played (R-COM-1) | Partial. File-declared limits (Stage 214) cover the screen's places: the debug panel and its export, the cards' live values, monitors and parts (`sensing`), the report's truth; the C API and saves keep the truth (the user's choice). Seeds per student (Stage 214): retired in Stage 231; grading by consistency and by replay: dropped 2026-12-06 (U6). The level's identity in its replays: Stage 236 (T-COM-1) |
| R-ED-8 | One sandbox build, unlimited by default; limits (on the screen, rules) only from the files that declare them; anyone can author them in the editor. Rewritten 2026-12-06 (U6): no teacher mode; a published level's rules are held while it is played, and a player who wants more edits a copy, which is another challenge (`EDITOR.md` §2.7) | U3, U6 | `"limits"` in the formats' descriptor tables, applied while the file is open, authored in the inspector; "edit a copy" (T-COM-1) | Partial. `"limits"` in the formats (Stage 214), applied while the file is open, the strictest of its files, called rules on the screen (Stage 231); authored in the inspector (Stage 230); held with "edit a copy": T-COM-1 |

## Exports and replay (`EXPORTS_AND_REPLAY.md`)

| Id | Requirement | Source | Met when | Status |
|---|---|---|---|---|
| R-EXP-1 | Exports of the bench's collected data: notebook CSV and JSON with uncertainty, plots as SVG, spectra as CSV, snapshots | U1, U2 | Each export through the C API, written by the host | Partial (Stage 145): the notebook as JSON, CSV and wide CSV with each reading's instrument, error, resolution and GUM uncertainty; the plot as SVG; spectra as CSV; through the C API, written by the host. Not yet: the snapshot offered on the screen, PNG plots |
| R-EXP-2 | A record of the student's activity that replays exactly | U1, U2 | `chem-journal/1`; D5 holds; the gate replays a recorded play | Met (Stage 186): the lab layer of `chem-journal/1`, recorded by the screen and the host; D5 held on plays through the screen; ctest `chem_tool_replay` records a play and replays it. The screen layer (input, frames) is R-EXP-3's |
| R-EXP-3 | A visual replay with seeking | U1, U2 | `Ui::open_replay`, checkpoints, `chem-screen/1` | Met (Stage 200): the screen's layer of `chem-journal/1` (inputs, frames), `lab::ScreenReplay` (D9: every lab record reproduced through a screen; seeking by the replay's copies at each checkpoint), the journal kept with the player's approval as the game closes, the menu's replays with a bar (play, speed, scrub, back). Seeking from a checkpoint's save holds too (D2 mid-reaction, Stage 202) |
| R-EXP-4 | The report and a lab-report document exported | U2 | `chem-report/1`; Markdown and HTML with the procedure generated from the journal | Met (Stages 145, 205, 206). (Stage 145): the report as `chem-report/1` JSON, CSV and Markdown (a truth only once checked). (Stage 196) The answers, predictions and checks kept with the screen's work (`chem-screen/1`) and resumed. (Stage 205) The lab-report document in HTML, Markdown and LaTeX, its procedure written from what the journal kept of each command, saved in the formats the player chooses where the player says. **Met** (Stage 206): Word too, its figures Word's own charts from the data |
| R-EXP-5 | **Rewritten 2026-12-06 (U6):** many players' replays loaded at once and navigated, and watched and compared side by side. Was: analytics for the instructor, from replays (U2) | U2, U6 | The replay library (T-COM-3, R-COM-3), side-by-side replays (T-COM-4, R-COM-4) and comparisons (T-COM-5, R-COM-5) | Unmet as rewritten. The old wording's stages retired in Stage 231 (the class layer; `docs/TDD_231_COMMUNITY_PIVOT.md`); what they met, kept for the record: Met (Stages 211, 218, 222): `lab::analytics` and `chem_tool class`: each submission verified and read by its replay, the outcome (items, truths, checks, the tutorial) and the timeline (screen, active and lab time, steps, first reading, refusals, warnings) as `class.html`, `class.csv`, `items.csv` (D11). (Stage 218) The game's instructor mode: the class read by replay over the bench, each student watched from any step or event (D13). (Stage 222) The class's mistakes by experiment, the instruments each student used, and each procedure's deviation from a reference (a student marked, `reference.zip`, else the tutorial played) (D15) |
| R-EXP-6 | Grades in the LMS | U2 | The offline submission bundle; then LTI 1.3 AGS and Deep Linking through a service that verifies by replay | **Dropped 2026-12-06, Stage 231: the community pivot** (U6). The bundle retired in Stage 231; LTI (T-EXP-7) dropped. Was: Partial (Stage 205): the offline submission bundle (`chem-submission/1`, a zip: the journal to the press's mark, the lab report, the exports, a manifest of hashes) made by the notebook's "submit" and verified by replay (`chem_tool submission`, D10). Not yet: the LTI service (T-EXP-7) |

## Tools for what is taught without a bench (`TEACHING.md` §2)

| Id | Requirement | Source | Met when | Status |
|---|---|---|---|---|
| R-TOOL-1 | Error-analysis tools: significant figures, % error, statistics, CI, propagation, fits with errors, outliers, t-tests | U1 | `TEACHING.md` §2.1's table, gated on NIST StRD; readings vary by repeatability noise | Partial. An unweighted `fit_line` with R²; no noise |
| R-TOOL-2 | A molecular-level view (the micro-view lens, §15) | U1, U2 | Built per `TEACHING.md` §2.2 (prediction first, its omissions listed) | Unmet (specified only) |
| R-TOOL-3 | Tools for structure and identification (models and VSEPR, §16 identification) | U1 | After the species identity change | Unmet |
| R-TOOL-4 | **Later:** lessons on these concepts, in the progression or in their own format | U1 ("might come as a later stage") | Recorded; not planned now | Deferred by the user |

Constraint on R-TOOL-1 to R-TOOL-3: tools only, with no teaching yet (U1). R-TOOL-1's repeatability noise is approved (U3) under R-SEED-1.

## Experiments

| Id | Requirement | Source | Met when | Status |
|---|---|---|---|---|
| R-Y1-1 | Every first-year canon experiment | U1, C | The 54 shipped, each played in three modes | **Partial: 43 shipped, 3 partial, 3 in progress, 5 missing** (`EXPERIMENTS_FIRST_YEAR.md` §1) |
| R-Y1-2 | Other reasonable experiments, reverse osmosis among them | U1 | `EXPERIMENTS_FIRST_YEAR.md` §2's list shipped, or cut by the user | Unmet |
| R-Y2-ORG | Second-year organic labs | U1, U2 | `UPPER_YEARS_ORGANIC_BIO_POLYMER.md` §4 | Unmet. Isomers cannot exist |
| R-Y2-AN | Second-year analytical labs | U1 | `UPPER_YEARS_ANALYTICAL_PHYSICAL.md` §2.1–2.4 | Partial. Titrations, EDTA and Beer exist; no statistics or chromatography |
| R-Y2-INORG | Inorganic labs | U2 | `UPPER_YEARS_ANALYTICAL_PHYSICAL.md` §2.7 | Partial. Complexes and colours exist (Stages 81, 130) |
| R-Y3-PHYS | Physical chemistry labs | U1 | `UPPER_YEARS_ANALYTICAL_PHYSICAL.md` §2.5–2.6 | Partial. Azeotrope, Kohlrausch, surface tension, Clausius–Clapeyron and Balmer exist |
| R-Y3-INSTR | Instrumental analysis | U1 | Spectral instruments, chromatography, electroanalysis | Unmet |
| R-Y3-BIO | Biochemistry labs | U1 | `UPPER_YEARS_ORGANIC_BIO_POLYMER.md` §3–4 | Unmet |
| R-Y3-POLY | Polymer labs | U1 | `UPPER_YEARS_ORGANIC_BIO_POLYMER.md` §3–4 | Unmet. Molar mass is capped near 1074 g/mol |

## Teaching (`TEACHING.md`)

Retired as a direction on 2026-12-06 (Stage 231, U6; `COMMUNITY.md`). The rows keep their ids; each says whether it
is dropped, rewritten, moved to the community area or kept.

| Id | Requirement | Source | Met when | Status |
|---|---|---|---|---|
| R-TEACH-1 | Per-student unknowns; copying defeated | U2 | Seeds from course, assignment and student; consistency grading; grading by replay (not by hiding: R-ED-8) | **Dropped 2026-12-06, Stage 231: the community pivot** (U6); the seed per student retired in Stage 231 (a level's seed is its bench's). Was: Partial. A seed per student from course, assignment and student (Stage 214: a file opts in, the id asked once); consistency grading and grading by replay wait on T-TEACH-1 |
| R-TEACH-2 | Reports graded automatically, two ways (consistency and accuracy), with a switchable significant-figures check; answers and attempts kept | U2 | `TEACHING.md` §3 | **Dropped 2026-12-06, Stage 231: the community pivot** (U6). The answers and checks kept by Stage 196 stay (a level's closing questions). Was: Partial. One tolerance against one truth; (Stage 196) the latest answers and checks kept (`chem-screen/1`), attempts not yet (T-TEACH-1) |
| R-TEACH-3 | **Rewritten 2026-12-06 (U6):** many players' replays loaded at once and navigated, side by side (see R-EXP-5). Was: analytics | U2, U6 | R-EXP-5 (T-COM-3, T-COM-4, T-COM-5) | Unmet as rewritten. The analytics that met the old wording (Stages 211, 218, 222) retired in Stage 231 |
| R-TEACH-4 | A lecture and demo mode | U2 | `TEACHING.md` §5's eight features | **The mode dropped 2026-12-06, Stage 231** (U6: T-TEACH-2 dropped). Its "jump to the next event" and a recorded demo moved to the replay library (T-COM-3, R-COM-3); its side by side to T-COM-4 and T-KNOB-3. The speed range exists |
| R-TEACH-5 | Accessibility: colour never the only sign; click twins for drags; a screen-reader tree; keyboard play | U2 | `TEACHING.md` §6, tested at a person's pace | Unmet. Moved to the community area 2026-12-06 (T-COM-A11Y, `COMMUNITY.md` §6) |
| R-TEACH-6 | Localisation, with decimal commas and generated names | U2 | `TEACHING.md` §7, Spanish first | Unmet. Moved to the community area 2026-12-06 (T-COM-L10N, `COMMUNITY.md` §6) |
| R-TEACH-7 | Deployment to players' machines, including those without compute | U2 | OFF on every path; installers; a web build at OFF | Partial. (Stage 239) Packages for macOS, Windows and Linux, each started once on its runner (`release.yml`, `tools/package.py`; unsigned, artifacts only). (Stage 244) A machine without Vulkan or D3D12 falls back to OpenGL and draws the room flat (OFF). (Stage 251) A web build at OFF: the page opens its lab in a headless Chromium on every release run (`chem-game-<v>-web.zip`, artifacts only; `make web-serve`). Met but for signing and publishing. Moved to the community area 2026-12-06 (T-COM-DEPLOY, `COMMUNITY.md` §6) |
| R-TEACH-8 | A trust page per experiment, generated | U2 | `TEACHING.md` §9; a ctest that every experiment has one | **Met (Stage 223).** `lab::trust::page` writes each experiment's page from `data/simplifications.json` (GAME_SPEC §20 as data, each row tagged with what it touches), `data/sources.json`, `data/instruments.json` and its tutorial's `why`; `chem_tool trust` and the experiments' list's "how far to trust it"; ctest `chem_tool_trust` and `lab_tests.trust` (D16). The knobs' parts (what is on, each reason's share, the GPU tier) wait for T-KNOB-3 and the GPU knob |
| R-TEACH-9 | Timetable fit: each experiment's expected time stated, parts resumable | U2 | Times measured by the person-paced tests | **Met (Stage 229).** Each experiment's time at a person's pace (`data/times.json`, held by `verify_golden`), in the list and on the trust page; save and load resume |
| R-TEACH-10 | Group work: a shared seed and notebook | U2 | `TEACHING.md` §10 | **Dropped 2026-12-06, Stage 231: the community pivot** (U6); what met it retired in Stage 231 (`seed: per_group`, D17; the merged notebook; the class by group). Was: Met (Stage 229) |
| R-TEACH-11 | Pre- and post-lab items | U2 | `predict` as pre-lab (exists); a post-lab item set | **Dropped 2026-12-06, Stage 231: the community pivot** (U6). `predict` stays, as a level's question. Was: Partial |

## Community (`COMMUNITY.md`)

The user's 2026-12-06 asks (U6). Constraint on all of them: nothing tied to a class, such as grading.

| Id | Requirement | Source | Met when | Status |
|---|---|---|---|---|
| R-COM-1 | **A level is a challenge:** its identity (its id and a SHA-256 over its files as played); playing it as published holds its rules; to allow more, a player edits a copy, which is another level (`from: {id, sha256}`); a replay says whether it was the published challenge or an edited one | U6 | The journal's screen work carries `level: {id, title, sha256, from?}` beside its files; "edit a copy" in the author mode; a replay of another player's level plays from its own files on any machine (`COMMUNITY.md` §3) | Met (Stage 236, `docs/TDD_236_LEVEL_IDENTITY.md`, GAME_SPEC §13.12, D20): the identity, the screen's work's `level`, a copy's `from`, the replay's bar says which challenge; the rules held as published (Stage 214's limits). A kept copy carries its tutorial with Stage 234 |
| R-COM-2 | **Local feature toggles, as game settings:** a panel of the player's preferences (graphics quality, the frame governor, export formats, the clock's thread); the rule switches apply in the free lab and the player's own levels, locked in a published one | U6 | The settings panel, kept in the host's settings (T-COM-2) | Met (Stage 238) but graphics quality: the settings panel (name, thread, governor, journals, export formats) kept as chem-settings/1; the rules set in the free lab, the player's own levels and open benches, held in a published challenge. The GPU knob (R-GPU-1) a later stage |
| R-COM-3 | **The replay library:** many players' replays loaded at once (a folder, several journals), listed by player, level (challenge or copy), length, outcome and rules; sorted and filtered; opened at a chapter; "jump to the next event" | U6 | T-COM-3 | Met (Stage 243): the library (a folder of others' added, kept in the settings; a level played a row: player, level and its standing, length, outcome, rules; sorted, filtered; chapters; "next step"). Several journals chosen at once (not a folder): not yet |
| R-COM-4 | **Side-by-side replays:** two replays across the screen, one transport, synced by the lab's clock or by step | U6 | T-COM-4 | Unmet |
| R-COM-5 | **Side-by-side comparisons:** two runs' plots overlaid, their readings at one moment, the step where they part | U6 | T-COM-5 | Met (Stage 249): two of the library's rows compared: each read by playing it (D25); their steps aligned and where they part; their notebooks' plots overlaid; their readings at one moment, on the clock or as a row of the steps begins; either watched from there |

## Liquids, bubbles and flames (`ROADMAP.md`, T-LIQ)

| Id | Requirement | Source | Met when | Status |
|---|---|---|---|---|
| R-LIQ-1 | **A liquid's surface is a shape, never truly flat:** a meniscus at the glass; a small amount pooled as a flat blob at the centre, in a vessel and on the tray; a bulge held over a brim | U5 | Closed forms from the liquid's tension, density and contact angle, traced by the pass; a pool grows into a level surface with no jump | Partial. **Stage 165** (signed off 2026-12-03, `docs/TDD_165_SURFACE.md`): the meniscus at the glass and a pool on an upright vessel's level floor, in the picture. **Stage 172**: a little liquid gathers as a pool on any glass (a vessel turned, a round bottom). Left: the bulge over a brim (T-LIQ-4), the tray (T-LIQ-4), the simulation following a pool |
| R-LIQ-2 | **A pour starts at the lip and ends on a surface:** tension holds the liquid at the lip of a tilted vessel; let go, one smooth curve from the flat surface into the stream; its centre falls onto the centre of the first liquid or solid surface below, the vessel moving to make it so; its width changes as it falls | U5 | The stream from the lip's outer edge, on the target surface's centre, at every rate; outlets' streams drawn | Met but for drops. **Stage 172** (signed off 2026-12-04, `docs/TDD_172_LIP_STREAM.md`): a dry lip holds a puddle's thickness; a hand pours at a hand's pace; the stream one body with its vessel's liquid, as deep as the lip is wet where it leaves and a thread as it falls, onto the middle of the first surface under it; outlets' streams. Left: its breaking into drops (T-LIQ-3) |
| R-LIQ-3 | **Drops:** by its viscosity and tension a slow or thin stream is drops, "both in animation and in simulation, each drop should have a finite volume of liquid in it"; dripping apparatus | U5 | A drop's volume by its outlet and liquid, held to measured drop weights; matter moved drop by drop | Met: signed off by the user (2026-12-05, after four looks), layered liquids poured left to a stage of their own. **Stage 174** (`docs/TDD_174_DROPS.md`): one model of what leaves a lip or a tip: a stream's lengths and drops alike are in the air for their fall and land when it is over; a tip under its stream's rate delivers by the drop (a burette's 0.043 mL, a lip's 0.07 mL); the screen draws only what is in the air, smooth at a hundredth of the clock's speed; a hand's full pour takes five seconds of the lab's clock from the press, its moves to the lip and back half a second of the screen's |
| R-LIQ-4 | **Over the brim:** a thin layer holds above the brim, "a low arc"; when tension fails, a thin coat runs down the outside until it joins a liquid, or gathers at the vessel's bottom and pours or drips to the next surface | U5 | The brim's hold in the overflow; the coat's matter and its way down simulated and drawn | Unmet. Overflow goes at once to an unseen tray |
| R-LIQ-5 | **Bubbles as a moving texture:** born where the simulation makes them, at its size, rising at its speed, changing size as it says, gone at the top or at size zero, as many as it counts; a texture on the scatter, stronger at the bubbles; it does not act on the simulation | U5 | The texture a closed form of the simulation's values; its mean the haze of today | Met by Stage 233 (`docs/TDD_233_BUBBLE_TEXTURE.md`), awaiting the user's look: each source's bubbles (the floor's steam, a reaction's gas, an electrode's plume) a closed form of the lab's clock and the state's number, size and rise, on a lattice fixed in the vessel; at their true size; the haze's mean kept, so instruments read what they read; through the vessel's volume (more through its middle); a pixel cached as two colours and shown at the phase by a line between them (through a coloured vessel or a lens in front, and in the thermal view, alike) |
| R-LIQ-6 | **A flame's shape from a simple simulation** (no chemistry): one or two channels of concentration, each given an emission and an absorption spectrum; a flicker, a pressure's change of shape | U5 | The channels read by the pass; a flame's totals as its state gives them | Unmet. One cone, one emission, no absorption in the visible |
| R-LIQ-7 | Steam, fumes and smoke over a vessel | U5 (an idea taken) | A cloud's amount from what the simulation sends out of the mouth | Unmet. Nothing is drawn over a vessel |
| R-LIQ-9 | **Layered liquids pour as layers:** the top layer pours first and is seen to (the stream and its drops its colour), the next as the boundary reaches the lip, the vessel's motion smooth through it | U5 (2026-12-05, Stage 174's fourth look) | The stream's contents the layer at the lip; the hand's motion swept through a layer's end | Met by Stage 208 (`docs/TDD_208_LAYERED_POURS.md`): the stream and its drops of what left (the layer at the lip), the next layer's colour down it from the lip; what is in the air at the frame's clock; the bands at the surface's shape. Signed off by the user, 2026-12-05 |
| R-LIQ-10 | **A pool becomes a level surface with no transition:** "as if the pooling actually reach the vessel edges and just continues as a real liquid would"; pooling and the meniscus "compromise together without a real transition", not one effect switched for another; a reasonable approximation, not full realism; a vessel with a round bottom the test | U5 (2026-12-05) | One shape for every amount in an upright vessel, its edge sliding along the glass; swept by volume in a round-bottomed vessel with no step in shape | Met by Stage 215 (`docs/TDD_215_ONE_SURFACE.md`), signed off by the user 2026-12-05: upright, one surface at every amount, its edge's foot sliding along the glass from the floor's middle to the brim, the angle between dry and wetted glass by the glass's slope, the middle never falling; the round-bottomed flask (ISO 1773, 250 mL) the test. Stage 226 (`docs/TDD_226_ONE_SHAPE_TURNED.md`), signed off by the user 2026-12-06: the same shape at every turn, two feet sliding apart along the glass from where it is lowest; no step as a vessel tips (H3 at a milliradian and over the whole turn) |
| R-LIQ-8 | **Every animation is a closed form and is smooth:** a function of simulated time and its parameters, with no progression computed; a smooth change of a parameter is a smooth change on the screen, for every animation type; true sizes | U5 | One test with a row for each animation: every parameter swept, each step under the eye's threshold | Partial. Stage 165: a surface's shape swept by volume, turn and composition (H3). Stage 233: the first animation, the bubbles: the phase the lab's clock at the frame's; their row of the sweep (rate up and down to nothing, size, rise, depth, steam's end: no step more than six times the median, `test_bubble_texture.cpp`) |

## The redesign (`REDESIGN.md`)

| Id | Requirement | Source | Met when | Status |
|---|---|---|---|---|
| R-CORE-1 | **100x is possible in every experiment** while no hand is at work (the user, 2026-12-03: "I expect to reach x100 for all experiments"; 10x until then, Stage 132) | U4 | Every experiment's and session's worst pace sample at the 100x step's cap at 100 of the lab's seconds a second of the screen or more: 278 a second of the CPU where the steps have 3 ms of a frame, 133 where they have a thread of their own beside the frame (three quarters of it, Stage 164), 100 where they have a whole core (`docs/TDD_132_SPEED.md`'s measure), held by the pace floors in the gate | Unmet. After Stage 154, by the 10x cap's samples: 10 of 71 experiments at 100x or more, 22 at 30 to 100x, 33 at 10 to 30x, 6 under 10x (ammine 0.6x, alum 2.6x, bell_jar 3.2x, copper_cycle 3.9x, activity_series 7.1x, peroxide 9.0x). No sample is taken at the 100x cap yet (T-DEV-4). After Stage 164, by the recorded floors at the 100x cap (`data/pace.json`, the slowest of three surveys): 24 of 72 at 100x or more on the frame's thread, 38 of 72 with the steps on their own (`docs/TDD_164_STEPPER.md`). After Stage 166 (a gas held by who reads it, `docs/TDD_166_GAS_SHARE.md`), survey for survey: 34 of 72 on main, 38 here, with the steps on their own thread. After Stage 168 (a step's cost, `docs/TDD_168_STEP_COST.md`: the same steps for a fifth to a third fewer instructions): 43 to 48 of 72. Stage 173 (`docs/TDD_173_CONVERGED_AT_100X.md`) measures the other half of it, what a scene reads at 100x against short steps (`tools/converge_survey.py`): 52 of 72 experiments within an instrument's resolution at every point, 20 with a point beyond; the amount's share tenfold costs nothing in 22 experiments and is what keeps 28. Stage 175 (`docs/TDD_175_RATES_MEASURED.md`: a rated reaction's driver read at both ends of its step, the trapezoid's, in place of every amount about it held to a fiftieth): on that measure 163,978 steps to 140,275, 19 experiments with a point beyond a resolution. Stage 178 (`docs/TDD_178_HEAT_FORETOLD.md`: a boil's heat foretold in the heat solve, the rated reactions asked again after the step's heat): 137,478 steps to 130,952 at the same points, 18 experiments with a point beyond a resolution, the points beyond one 287 to 159. Stage 195 (`docs/TDD_195_GAS_SHARE_BY_READER.md`: a gas 6 % a step, 2 % under a pump and as a vapour over its liquid): 129,625 steps to 116,746, the same 18 experiments beyond a resolution. Stage 213 (`docs/TDD_213_WHAT_THE_HIDDEN_HEAT_HELD.md`: a cell's rated reactions together, a step's stirring its mean): 115,282 steps to 114,682, points beyond a resolution 191 to 176, 26 experiments with one to 25 |
| R-CORE-2 | A step's cost follows what is active: what a cell holds, the links a process has, the islands that are not at rest | U4 | A bench at rest costs no step; a step's cost does not grow with the species table or with links of other kinds, measured | Unmet. Every process scans every cell or edge; about 70 loops scan every species |
| R-CORE-3 | The same bits on arm64, x86-64 and wasm, on one thread and on several | derived (R-EXP-2, R-COM-3, R-KNOB-6, R-TEACH-7) | One build's session digests equal across the architectures and thread counts, checked | Partial. No fused multiply-add and no libm in the core since Stage 0; no thread runs in a step. (Stage 191) A second architecture checked, never a gate (`.github/workflows/determinism.yml`, Linux x64 on libc++): every session differs from its record from its first command, every reading within its instrument's resolution (the lab's libm calls); one thread and four the same |
| R-LAB-1 | A new item kind is its declarations and few files | U4 | A kind added as a list of components, its state, commands, step, picture and readout in one place, with no edit to the lab's save, load, digest or command dispatch | Partial. Stages 182, 183: the circuit's five kinds each two entries of components (the lab's, the screen's), held by ctest `lab_kinds`. Stage 177: an item's state is its record's fields, so the save and load need no edit (D6 finds a member declared nowhere); the digest (T-LAB-2), commands (T-LAB-2) and a kind as components (T-LAB-5) are to come. Stage 110's two kinds touched about 27 game files |
| R-DEV-1 | A session's record holds its measured results within each instrument's resolution; a digest proves determinism alone | U4 | A change that moves no result beyond resolution re-records nothing; one that does comes with a table of each result before and after | **Met by Stage 147** (signed off 2026-12-03): each record's readings beside its digests (`lab/record.hpp`); `chem_tool bench SESSION --check RECORD` ends 0, 3 within, 1 beyond; `make sessions` and a merge's re-record by them (`docs/TDD_147_RECORDS.md`) |

## Cross-cutting and housekeeping

| Id | Requirement | Source | Met when | Status |
|---|---|---|---|---|
| R-DOC-1 | The curriculum documents state the present | derived | CURRICULUM.md's status and EXPERIMENTS_ROADMAP's stale headings point here, and say they are stale | Partial: the pointers landed with Stage 141 (signed off 2026-12-02); a rewrite of CURRICULUM.md's status section is not done (it still says 8 elements) |
| R-SEED-1 | A seed makes every CPU session fully deterministic, at least optionally, including each reading's repeatability noise. The seed is in the save, the digest and the journal | U3 | Noise drawn from (seed, the reading's key, its index); a session started with a given seed replays to the same digest; a session may start from a fresh seed, which is then recorded | Partial. The bench `seed` exists and is saved and digested (`lab.cpp:111`, `lab_report.cpp:561`); no noise and no fresh-seed mode |
| R-LIC-1 | The game is open source; every datum's licence permits it, or the datum is kept out of the repo | U3 | A licence chosen for the code and the data; a `licence` field on every `data/sources.json` entry, checked by ctest `data_sources`; restricted data only as an optional download | Unmet. No licence file; `sources.json` records sources, not terms |
