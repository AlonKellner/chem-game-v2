# The roadmap set: what is missing, what is required, and the way there

**Stage:** 141 (2026-12-02). This set records what the game still lacks:
- to serve a first-year chemistry student completely;
- to serve the second and third years;
- to serve the professor who teaches them.

It also records the requirements the user set on 2026-12-02, and proposed stages to meet them. It describes main at
e4a9352 (GAME_SPEC 0.137.1). Nothing in it is built yet; each stage that builds a part updates its rows.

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
| `EDITOR.md` | The in-game editor, validated formats, verification of authored work, packs, limits a file declares |
| `EXPORTS_AND_REPLAY.md` | Data exports, the exact activity journal and its replay, the instructor's view, the LMS, privacy |
| `TEACHING.md` | Tools without lessons, assessment, lecture mode, accessibility, localisation, deployment, the trust page |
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
| "The rest of your ideas were good, so include them" | R-TEACH-1 to R-TEACH-11 | `TEACHING.md` |
| "Refactor and optimize this repo in a way which will make it more sustainable and scalable for its long term ambitious goals" (2026-12-02; approved 2026-12-03) | R-CORE-1 to R-CORE-3, R-LAB-1, R-DEV-1 | `REDESIGN.md` |

## Where things stand

| Area | Met | Partial | Unmet |
|---|---|---|---|
| GPU knob (6) | — | — | all six. **Measured: stirring 20.8 ms against 8.3 ms on the M3 Pro** |
| Feature knobs (6) | — | — | all six |
| Editor (8) | — | R-ED-3, R-ED-4 (strict formats, Stage 143), R-ED-5 | five |
| Exports and replay (6) | — | R-EXP-1, R-EXP-4 (Stages 145, 205, 206) | four (R-EXP-6 partly: Stage 205's bundle) |
| Tools (4) | — | R-TOOL-1 | R-TOOL-2, R-TOOL-3; R-TOOL-4 deferred by the user |
| First year (2) | — | R-Y1-1: 43 of 54 shipped, 3 partial, 3 in progress (Stages 110/139/140, 138), 5 missing | R-Y1-2 |
| Upper years (7) | — | R-Y2-AN, R-Y2-INORG, R-Y3-PHYS | R-Y2-ORG, R-Y3-INSTR, R-Y3-BIO, R-Y3-POLY |
| Teaching (11) | R-TEACH-3 (Stages 211, 218, 222), R-TEACH-8 (Stage 223), R-TEACH-9 and R-TEACH-10 (Stage 229) | R-TEACH-1, R-TEACH-2, R-TEACH-4, R-TEACH-11 | three (R-TEACH-5, R-TEACH-6, R-TEACH-7) |
| The redesign (5) | R-DEV-1 (Stage 147) | R-CORE-3 (no fused multiply-add, no libm; one architecture checked) | R-CORE-1 (100x in every experiment: 10 of 71 there, 6 under 10x), R-CORE-2, R-LAB-1 |
| Housekeeping and cross-cutting (3) | — | R-DOC-1 (pointers landed with Stage 141; the status rewrite is not done), R-SEED-1 (the bench seed exists) | R-LIC-1 |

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
   features would clutter the student's screen (`EDITOR.md` §2.7).
9. Is "authored, not verified" acceptable for a pack's physics, or should packs keep to built-in species?

**Exports (`EXPORTS_AND_REPLAY.md` §8)**
10. Should the screen layer always be recorded, local only by default?
11. ~~Should `-ffp-contract=off` be set so journals replay across architectures?~~ **Closed (Stage 146):** it is set,
    on every target, since Stage 0 (`native/cmake/fp.cmake`), with `-fno-fast-math`; no golden changes. What is not yet
    done is a check on a second architecture (R-CORE-3).
12. Should the spectrophotometer export only what was measured, or gain a scan?
13. Should the notebook's 2000 cap rise, or should a count of drops be kept?
14. Should the report's truth be visible in a student's export?
15. LMS: the offline bundle first, then an LTI service? Who hosts it?
16. Is the clock rewind on a supply copy's rollback intended?

**Teaching (`TEACHING.md` §11)**
17. ~~Should statistics wait for repeatability noise?~~ **Answered:** per-reading noise is fine, as long as a seed makes
    the CPU simulation fully deterministic, at least optionally (R-SEED-1; `TEACHING.md` §2.1).
18. Should the web route be OFF only, or should the pass be ported to a fragment shader?
19. Is a colour-blind filter acceptable only as a labelled post-filter?
20. Which language comes first, if any, before the tools and the editor?

**First year (`EXPERIMENTS_FIRST_YEAR.md` §5)**
21. Should the bench-only experiments wait for the editor, as its first use?
22. Is the vanishing cross worth particle scattering, or is a turbidity readout enough?
23. Which of the additions to keep (radioactivity is proposed out of scope)?

**Upper years**
24. ~~Commercial or closed-source?~~ **Answered:** open source for now; the user is open to suggestions if that blocks
    critical data. The suggestion is in R-LIC-1 and `UPPER_YEARS_ORGANIC_BIO_POLYMER.md` §5.
25. ~~Instrument-only spectra?~~ **Answered: yes.** UV, mid-IR and high-resolution spectra shown on instruments only.
26. Are estimated thermodynamics allowed, under an `estimated` class?
27. For gels: chemistry and flow only, or a mechanics stage?
28. Is a rigid membrane acceptable as a declared simplification?

## Keeping it true

- **A stage that meets a requirement** updates its row in `REQUIREMENTS.md`, marks its line in `ROADMAP.md`, and
  cites the requirement's id in its TDD document.
- **A new requirement** from the user gets an id here first.
- **A research note is kept as it was gathered.** A value from it enters `data/` only once its row in
  `docs/DATA_SOURCES.md` is verified, with a gate test at the source's conditions (`CLAUDE.md`).
