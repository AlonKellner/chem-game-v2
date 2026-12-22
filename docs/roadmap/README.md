# The roadmap set: what is missing, what is required, and the way there

**Stage:** 141 (2026-12-02). This set records what the game still lacks:
- to serve a first-year chemistry student completely;
- to serve the second and third years;
- to serve the professor who teaches them.

It also records the requirements the user set on 2026-12-02, and proposed stages to meet them. It was written
at e4a9352 (GAME_SPEC 0.137.1); each stage that builds a part updates its rows, and Stage 672 held every row to what
had landed by 2026-12-21.

**Since 2026-12-06 the game is a community sandbox, not a classroom tool** (below, "The pivot"; `COMMUNITY.md`). The
professor's lines above are history: the class layer is retired, the requirements it raised are dropped or rewritten.

## The pivot (2026-12-06)

The user judged the class features out of hand, and asked for what a community game has: replays; levels to edit and
load, with goals and tutorial-like instructions; side-by-side replays and comparisons; local feature toggles; many
players' replays loaded at once and navigated; nothing tied to a class, such as grading.
- **Retired in Stage 231** (T-COM-0, `docs/TDD_231_COMMUNITY_PIVOT.md`): submissions, the analytics and the class
  panel, seeds per student and per group, merged notebooks.
- **Kept:** the journal and replays, the author mode, tutorials and goals, the limits (now a level's rules), verify
  and the golden records, the exports and the lab report with every writer, the trust page and each level's time.
- **Dropped** (never built): grading, attempts, post-lab sets (T-TEACH-1), LTI (T-EXP-7), the lecture mode
  (T-TEACH-2).
- **Next:** the T-COM tracks, a level as a challenge first (`COMMUNITY.md` §3, §4).

## How to read it

| Document | Read it for |
|---|---|
| `REQUIREMENTS.md` | Every requirement with a stable id, its source, what meets it, and today's status. **Start here** |
| `ROADMAP.md` | The proposed stages by track, their dependencies, the milestones, a first sequence |
| `EXPERIMENTS_FIRST_YEAR.md` | The 54-experiment canon, one by one: shipped, partial, in progress, missing. The experiments the canon did not hold (reverse osmosis among them) |
| `UPPER_YEARS_ORGANIC_BIO_POLYMER.md` | Organic, biochemistry, polymers: the identity blocker and the path |
| `UPPER_YEARS_ANALYTICAL_PHYSICAL.md` | Analytical, physical and inorganic labs: statistics, the membrane, spectral instruments, chromatography |
| `GPU_QUALITY.md` | The GPU knob from OFF to MAX, with the M3 Pro's measured costs |
| `FEATURE_KNOBS.md` | Every phenomenon on, off or alone; theory against reality; the shadow lab |
| `COMMUNITY.md` | **The community area (2026-12-06):** why the pivot, what is kept from the class era, a level as a challenge, the T-COM tracks, packs simplified, accessibility, localisation and deployment |
| `EDITOR.md` | The in-game editor, validated formats, verification of authored work, packs, a level's rules (limits a file declares); a player edits a copy |
| `EXPORTS_AND_REPLAY.md` | Data exports, the lab report, the exact activity journal and its replay (the instructor's view and the LMS: retired or dropped in Stage 231), privacy |
| `TEACHING.md` | Tools without lessons (kept) and the trust page (kept); the classroom direction, **retired 2026-12-06**: assessment, analytics and lecture mode dropped or retired; accessibility, localisation and deployment moved to `COMMUNITY.md` |
| `BURNERS.md` | **Approved (2026-12-14):** flames that look better (converged, measured spectra, soot modelled, lighting what is around them), a Bunsen that burns its gas, gas and air apart and a flame's limits, more burners and torches; the ideas of 2026-12-08 kept (T-BURN) |
| `SEPARATION.md` | **Approved (2026-12-12):** separation in a field: one law for a true solution's gradient, a sol, grains and drops; the bench centrifuge and the ultracentrifuge; volumes that mix, the head, potential energy; experiments for the first to third years (T-SEP) |
| `GENERAL_LAWS.md` | **Approved (2026-12-14):** any combination of materials simulated reasonably where no data exists: a resolution chain per value, estimators, reaction families, anchors, all at the bake; how "reasonable" is measured (T-GEN) |
| `PACKS.md` | **Approved (2026-12-14):** the game as an engine and its packs, ours included: four layers, `chem-pack/1`, knobs by layer, one plugin interface in three tiers, rendering primitives, the standard and the pull-request automation; the foundations both tracks stand on; what the sessions at work said (T-PACK, T-FND) |
| `SMELL.md` | **Approved (2026-12-19):** what the air smells like, shown around the cursor and over the picture: any compound's smell predicted from its structure, a mixture's by odour thresholds, a trained mapping to a few parameters of an animated look, intensity as opacity and pleasantness as a mark; the research first (candidates, a cross-validated ranking, a blind gallery), the game's modes after the user's verdict (T-SMELL) |
| `REDESIGN.md` | The redesign under all of it (Stage 146): one equation of state for a cell, three solves on shared links, a lab of declared parts; what every stage keeps; which roadmap stages stand on which of its stages |
| `research/R1`–`R8` | The research notes behind each document, with sources, kept as gathered (not reviewed line by line) |

## The user's points, and where each one went

| The user, 2026-12-02 | Requirements | Document |
|---|---|---|
| A GPU knob, from OFF (placeholders; probes still work on the CPU) up to the most the strongest reasonable GPU can render, with the default keeping the frame rate on the M3 Pro | R-GPU-1 to R-GPU-6 | `GPU_QUALITY.md` |
| Feature knobs, all on by default, each runnable in isolation, some per vessel or screen area, for theory against reality and side-by-side runs | R-KNOB-1 to R-KNOB-6 | `FEATURE_KNOBS.md` |
| "An editor is a very strong idea and is a strict requirement"; then one sandbox build with limits only from files (the answers) | R-ED-1 to R-ED-8 | `EDITOR.md` |
| The answers: open source for now; per-reading noise with a determinism seed; instrument-only spectra approved | R-LIC-1, R-SEED-1 | `REQUIREMENTS.md`, `UPPER_YEARS_ORGANIC_BIO_POLYMER.md` §5, `TEACHING.md` §2.1 |
| Tools to apply lessons such as error analysis, not lessons yet; lessons may come later | R-TOOL-1 to R-TOOL-4 | `TEACHING.md` §2 |
| The missing first-year experiments, and other reasonable ones such as reverse osmosis | R-Y1-1, R-Y1-2 | `EXPERIMENTS_FIRST_YEAR.md` |
| The second and third years' blind spots: organic, biochemistry, polymers | R-Y2-ORG, R-Y3-BIO, R-Y3-POLY | `UPPER_YEARS_ORGANIC_BIO_POLYMER.md` |
| Advanced analytical and physical chemistry experiments | R-Y2-AN, R-Y2-INORG, R-Y3-PHYS, R-Y3-INSTR | `UPPER_YEARS_ANALYTICAL_PHYSICAL.md` |
| Extensive exports of the bench's data and of the activity's replay | R-EXP-1 to R-EXP-6 | `EXPORTS_AND_REPLAY.md` |
| "The rest of your ideas were good, so include them" | R-TEACH-1 to R-TEACH-11 (the class's: dropped or rewritten 2026-12-06) | `TEACHING.md` |
| The community pivot (2026-12-06): replays, levels to edit and load, side by side, settings, many players' replays; nothing tied to a class | R-COM-1 to R-COM-5; R-EXP-5, R-TEACH-3 rewritten; R-EXP-6, R-TEACH-1, R-TEACH-2, R-TEACH-10, R-TEACH-11 dropped | `COMMUNITY.md` |
| Gravity and acceleration on separation and equilibrium with entropy; a centrifuge; density-settling experiments of the first to third years; a true solution's continuous gradient "simulated correctly" (2026-12-12) | R-SEP-1 to R-SEP-8 | `SEPARATION.md` |
| "A realistic sandbox with open extensibility": general mechanisms where no data exists, fitted data still the source of truth; an engine, and data and code "treated as if they are community added features" (2026-12-14) | R-GEN-1 to R-GEN-4, R-PACK-1 to R-PACK-7 | `GENERAL_LAWS.md`, `PACKS.md` |
| "Start the torch/burner track, making flames look better, and making torches and burners more realistic and extensive" (2026-12-14) | R-BURN-1 to R-BURN-4 | `BURNERS.md` |
| "A new feature of smell visualization": a trained, "semantic and meaningful mapping from smell space to the parametric visualization space", a cursor mode and an overlay mode on one core mechanic (2026-12-19) | R-SMELL-1 to R-SMELL-6 | `SMELL.md` |
| "Refactor and optimize this repo in a way which will make it more sustainable and scalable for its long term ambitious goals" (2026-12-02; approved 2026-12-03) | R-CORE-1 to R-CORE-3, R-LAB-1, R-DEV-1 | `REDESIGN.md` |

## Where things stand

As of 2026-12-21 (Stage 672), by the status of each requirement in `REQUIREMENTS.md`, which says why. What is left, by
track and by who holds it, is `ROADMAP.md` §5.

| Area | Met | Partial | Unmet | Dropped or deferred |
|---|---|---|---|---|
| GPU quality (6) | R-GPU-2, R-GPU-3 | R-GPU-1, R-GPU-5 | R-GPU-4, R-GPU-6 | — |
| Feature knobs (6) | R-KNOB-3, R-KNOB-4 | R-KNOB-1, R-KNOB-2, R-KNOB-5, R-KNOB-6 | — | — |
| The editor (8) | R-ED-1, R-ED-2, R-ED-6, R-ED-8 | R-ED-3, R-ED-4, R-ED-5, R-ED-7 | — | — |
| Exports and replay (6) | R-EXP-2, R-EXP-3, R-EXP-4, R-EXP-5 | R-EXP-1 | — | R-EXP-6 |
| Tools for what is taught without a bench (4) | — | R-TOOL-1 | R-TOOL-2, R-TOOL-3 | R-TOOL-4 |
| Experiments (9) | — | R-Y1-1, R-Y2-AN, R-Y2-INORG, R-Y3-PHYS | R-Y1-2, R-Y2-ORG, R-Y3-INSTR, R-Y3-BIO, R-Y3-POLY | — |
| Teaching (11) | R-TEACH-3, R-TEACH-8, R-TEACH-9 | R-TEACH-5, R-TEACH-7 | R-TEACH-6 | R-TEACH-1, R-TEACH-2, R-TEACH-4, R-TEACH-10, R-TEACH-11 |
| Community (5) | R-COM-1, R-COM-2, R-COM-3, R-COM-4, R-COM-5 | — | — | — |
| Liquids, bubbles and flames (14) | R-LIQ-3, R-LIQ-4, R-LIQ-5, R-LIQ-11, R-LIQ-12, R-LIQ-9, R-LIQ-10 | R-LIQ-1, R-LIQ-2, R-LIQ-6, R-LIQ-7, R-LIQ-13, R-LIQ-8, R-SMOOTH-1 | — | — |
| Separation in a field (8) | — | R-SEP-1, R-SEP-2, R-SEP-3, R-SEP-4, R-SEP-5, R-SEP-6, R-SEP-7 | R-SEP-8 | — |
| Burners and torches (4) | R-BURN-2 | R-BURN-1, R-BURN-3, R-BURN-4 | — | — |
| The general laws (4) | — | R-GEN-1, R-GEN-2, R-GEN-3 | R-GEN-4 | — |
| The engine and its packs (7) | — | — | R-PACK-1, R-PACK-2, R-PACK-3, R-PACK-4, R-PACK-5, R-PACK-6, R-PACK-7 | — |
| Smell (9) | — | R-SMELL-1, R-SMELL-2, R-SMELL-3, R-SMELL-4, R-SMELL-8, R-SMELL-9 | R-SMELL-5, R-SMELL-6, R-SMELL-7 | — |
| Radioactivity (1) | — | — | R-RAD-1 | — |
| The redesign (5) | R-CORE-3, R-DEV-1 | R-CORE-2, R-LAB-1 | R-CORE-1 | — |
| Cross-cutting and housekeeping (3) | — | R-DOC-1, R-SEED-1, R-LIC-1 | — | — |

## What the findings changed

These are the facts that shape the designs, found while writing the set:
1. **The GPU's per-pixel budget changes nothing measurable.** The beams' ray budget decides the cost in motion:
   stirring takes 20.8 ms at 300,000 rays and 7.9 ms at 37,500.
   - A CPU floor of 6.9 ms holds whatever the GPU does.
   - Pouring costs about 10 ms of CPU.
   - The default the user asked for needs both a governed ray budget and a cheaper CPU frame (`GPU_QUALITY.md` §1.3).
2. **The spectral probe and the thermal camera read only when the GPU pass runs** (the other instruments are computed by the lab, but their screens are drawn only by the pass). So OFF, and every machine without compute (the
   web, Chromebooks, old PCs), starts with decoupling them (T-GPU-1).
3. **Model knobs (activity models, expansion) cannot differ between vessels of one lab.** The entropy check would
   fire on an honest pour. Theory against reality for a model is a second, "shadow" lab (`FEATURE_KNOBS.md` §3).
4. **The engine cannot hold two species with one formula and phase.** No isomers, so no organic, sugar or polymer
   lab, until species are named by id (T-ORG-1).
5. **Repeated readings are identical.** Instruments have a fixed seeded offset and no repeatability noise.
   Statistics need noise, which moves the goldens (T-TOOL-1).
6. **A replay can be exact.** The frame budget decides only how many steps a frame runs, never what a step is.
   Logging each run's options and every command reproduces the digest (`EXPORTS_AND_REPLAY.md` §2).
7. **The editor must be native.** The GDScript budget is at 300 of 300 lines (`EDITOR.md` §2.1).
8. **Hidden unknowns leak five ways today** (`EDITOR.md` §2.7).
9. **What holds a scene under 10x is mostly the number of its steps, not their cost** (Stage 132's survey): a rate
   against the fast equilibria that refill what it uses, and the guide watching a trace the equilibria hold. Both
   are the kernel's structure, not a scene's (`REDESIGN.md` §1, §2).
10. **The build has forbidden fused multiply-adds since Stage 0** (`native/cmake/fp.cmake`), so a journal can replay
    across architectures (Stage 146's correction to question 11).

## Open questions for the user

Four were answered by the user on 2026-12-02 (8, 17, 24, 25), and are marked so. One was closed by a fact (11). The
rest stay open.

Gathered from the documents. Each is repeated, with its context, in the document named.

**GPU (`GPU_QUALITY.md` §7)**
1. Should HIGH's deferral of inner reflections while a pixel moves count as a change of picture?
2. Should OFF draw vessels as flat shapes only, or from empty-glassware pictures captured ahead?
3. Should a tier change that crosses code variants show OFF while it compiles, or happen only at restart?
4. Is a cloud GPU acceptable for calibrating MAX?

**Knobs (`FEATURE_KNOBS.md` §10)**
5. Per-vessel model knobs are not offered; a shadow lab replaces them. Agreed?
6. Should a shadow lab be drawn as a second bench (twice the GPU for its area), or shown as readouts and plots?
7. Are presets fixed, or may an authored bench define its own?

**Editor (`EDITOR.md` §4)**
8. ~~Should the editor ship in the student build?~~ **Answered:** one sandbox build, unlimited by default; limits come
   only from the files that declare them, authored in the editor by anyone; a teacher mode in the settings only if teacher
   features would clutter the student's screen (`EDITOR.md` §2.7). **Amended 2026-12-06:** no teacher mode; a
   published level's rules are held, a player edits a copy (another challenge).
9. ~~Is "authored, not verified" acceptable for a pack's physics, or should packs keep to built-in species?~~
   **Answered 2026-12-14 (U8):** a pack carries its own species, reactions and code; every value says where it came
   from, and an official value is changed only by a declared patch (`PACKS.md` §4).

**Exports (`EXPORTS_AND_REPLAY.md` §8)**
10. Should the screen layer always be recorded, local only by default?
11. ~~Should `-ffp-contract=off` be set so journals replay across architectures?~~ **Closed (Stage 146):** it is set,
    on every target, since Stage 0 (`native/cmake/fp.cmake`), with `-fno-fast-math`; no golden changes. What is not yet
    done is a check on a second architecture (R-CORE-3).
12. Should the spectrophotometer export only what was measured, or gain a scan?
13. Should the notebook's 2000 cap rise, or should a count of drops be kept?
14. Should the report's truth be visible in a student's export?
15. ~~LMS: the offline bundle first, then an LTI service? Who hosts it?~~ **Dropped** with the LMS (2026-12-06).
16. Is the clock rewind on a supply copy's rollback intended?

**Teaching (`TEACHING.md` §11)**
17. ~~Should statistics wait for repeatability noise?~~ **Answered:** per-reading noise is fine, as long as a seed makes
    the CPU simulation fully deterministic, at least optionally (R-SEED-1; `TEACHING.md` §2.1).
18. Should the web route be OFF only, or should the pass be ported to a fragment shader?
19. Is a colour-blind filter acceptable only as a labelled post-filter?
20. Which language comes first, if any, before the tools and the editor?

**First year (`EXPERIMENTS_FIRST_YEAR.md` §5)**
21. ~~Should the bench-only experiments wait for the editor, as its first use?~~ **Answered 2026-12-21 (the inbox, on the
    user's behalf; request 120, T-Y1's order):** no: they are its second step, built as benches and tutorials as now.
22. ~~Is the vanishing cross worth particle scattering, or is a turbidity readout enough?~~ **Answered 2026-12-21 (the
    inbox, request 120):** scattering: T-Y1-5's cross is drawn by the light the particles scatter.
23. ~~Which of the additions to keep?~~ **Answered 2026-12-21 (the user):** "Keep all the additions except radioactive
    decay. I do expect radioactivity in general to be simulated further down the road, but it may be at a later stage."
    Radioactive decay is T-RAD's (a later track).

**Upper years**
24. ~~Commercial or closed-source?~~ **Answered:** open source for now; the user is open to suggestions if that blocks
    critical data. The suggestion is in R-LIC-1 and `UPPER_YEARS_ORGANIC_BIO_POLYMER.md` §5.
25. ~~Instrument-only spectra?~~ **Answered: yes.** UV, mid-IR and high-resolution spectra shown on instruments only.
26. ~~Are estimated thermodynamics allowed, under an `estimated` class?~~ **Answered 2026-12-14 (U8):** yes, as the
    fallback under every measured value, each estimator scored against what is measured (`GENERAL_LAWS.md` §3).
27. For gels: chemistry and flow only, or a mechanics stage?
28. Is a rigid membrane acceptable as a declared simplification? (Open: T-Y1-3's design goes to the inbox as a question
    first, agreed with Pack; request 120.)

## Keeping it true

- **A stage that meets a requirement** updates its row in `REQUIREMENTS.md`, marks its line in `ROADMAP.md`, and
  cites the requirement's id in its TDD document.
- **A new requirement** from the user gets an id here first.
- **A research note is kept as it was gathered.** A value from it enters `data/` only once its row in
  `docs/DATA_SOURCES.md` is verified, with a gate test at the source's conditions (`CLAUDE.md`).
