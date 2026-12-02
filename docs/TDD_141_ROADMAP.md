# TDD 141: The roadmap set (Stage 141)

The user, 2026-12-02, after asking what is left for a first-year student, for the second and third years, and for a
professor:
> "Please plan the creation of an in depth document, summarizing and deep diving into missing elements and
> requirements not yet met, as well as the future roadmap to reach those requirements."

They added points that shape it: a GPU knob from OFF to MAX; feature knobs; an editor ("a strict requirement");
tools without lessons; every missing first-year experiment plus others such as reverse osmosis; the upper years'
blind spots; exports and replays; and "the rest of your ideas".

The user's choices for how it was made:
- the set lives in the repo, under `docs/roadmap/`;
- its research ran as eight parallel agents;
- the GPU document rests on fresh, time-limited measurements on the M3 Pro.

## Design

- **No code changes.** Documents only, so GAME_SPEC's version stays as main has it (0.137.2 at the land; the audit read e4a9352, 0.137.1) and no golden moves.
- **The set is `docs/roadmap/`:**
  - `README.md` is the entry point: the user's points mapped to requirement ids, a status table, the findings, and
    every open question.
  - `REQUIREMENTS.md` holds 53 requirements with stable ids (50, and 3 from the user's answers).
  - `ROADMAP.md` holds the tracks, stages, milestones and dependencies.
  - Eight design and gap documents.
  - `research/R1`–`R8`, the research notes as gathered, each headed as such.
- **Pointers.** `docs/CURRICULUM.md`'s status section (stale since 0.45.0) and its appendix, and
  `docs/EXPERIMENTS_ROADMAP.md`'s head and its stale 8d heading, point to the set. `CLAUDE.md`'s Key References name
  it.

## The user's answers (2026-12-02, after reading the set)

- **Open source for now**, open to suggestions if that blocks critical data. The suggestion: licences for code and
  data, a `licence` per source, and restricted libraries only as optional downloads (R-LIC-1, T-LIC-1).
- **Per-reading noise is fine** with a seed that makes CPU sessions fully deterministic, at least optionally
  (R-SEED-1, in T-TOOL-1).
- **Instrument-only spectra: yes** (T-AP-1, T-ORG-6).
- **One sandbox build.** Limits come only from the files that declare them, and the editor lets anyone author them. A
  teacher mode lives in the settings, only if teacher features would clutter the student's screen (R-ED-8;
  `EDITOR.md` §2.7). The sealed-mode design became limits declared by files, with integrity from per-student seeds,
  consistency grading and replay.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 141.1 | Research: curricula, organic and bio and polymer, analytical and physical, GPU, knobs, editor, exports, teaching (eight agents; several ran out of web search near the end and marked their claims) | Done |
| 141.2 | Measurements on the M3 Pro: the screen budget and the ray budget swept on `cost.json` and `tubes.json` | Done |
| 141.3 | The documents, the pointers, a review of the set against the code | Done |
| 141.4 | The commit gate, the pre-land, the user's review | Done: signed off 2026-12-02 ("Approved, land and proceed") |

## Measured

Main at e4a9352; `make native`. Each run was windowed, with vsync off, under `perl -e 'alarm 120'`, on the built-in
120 Hz display. The script was `engines/godot/tools/play.gd` with the budget set first; it was kept in the session's
scratch, not in the repo. The tables are in `docs/roadmap/GPU_QUALITY.md` §1.3.

- **The screen pass's budget, 2 to 64 points a pixel:** no frame changed beyond noise on either play.
- **The beams' ray budget (`LAB_RAY_POINTS`):**
  - stirring: 7.85 ms at 37,500 rays; 11.67 at 75,000; 20.5–20.9 at 150,000 and above;
  - Le Chatelier's bench zoomed close: 9.84 ms at 75,000; 102 at 300,000; 218 at 1,200,000.
- **A settled frame takes 6.9–7.3 ms at every setting.** It is CPU, as TDD_96 found. Pouring takes about 10 ms at
  every setting.

## Found

- **The GPU's per-pixel budget, the only runtime dial the host exposes, does not bind on today's benches.** The ray
  budget, set only by an environment variable, is the motion dial.
- **The user's M3 Pro misses 8.3 ms** while stirring (20.8 ms) and pouring (10.4 ms) at today's settings.
- **The spectral probe and the thermal camera read only inside the GPU pass's compose**, and every instrument's screen is a GPU body. With no pass, the probe and camera stop and no screen is drawn.
- **Model knobs cannot differ between vessels of one lab:** T2 would fire on an honest pour.
- **The engine cannot hold isomers:** species are keyed by formula and phase.
- **Repeated instrument readings are identical:** a seeded offset, no repeatability noise.
- **The screen's play can be journaled exactly:** with `whole = true` the budget decides only how many steps a frame
  runs.
- **Hidden truth leaks five ways.**
- **The GDScript budget is at 300 of 300.**

## Open

- **The research's unverified values** are marked in `docs/roadmap/research/`. None enters `data/` until its row in
  `docs/DATA_SOURCES.md` is verified and gated.
- **The 28 open questions** are in `docs/roadmap/README.md`, for the user to answer stage by stage.
- **The worktree's folder** is named `stage-139`: the stage was renumbered to 141 when the peers reported 139 and 140
  held. The branch is `stage-141`.
