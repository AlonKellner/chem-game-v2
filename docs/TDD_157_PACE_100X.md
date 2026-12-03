# TDD 157: The pace at the target's step (Stage 157)

GAME_SPEC §3 (Speed across the board, the floors); the roadmap's T-DEV-4 (`docs/roadmap/ROADMAP.md`, `REDESIGN.md`).
The user raised the target to **100x in every experiment while no hand is at work** (R-CORE-1, Stage 156,
`docs/TDD_156_SPEED_TARGET.md`) and chose that this session take the pace's part (2026-12-03: "Take it"). A stage that
changes no behaviour of the game: every digest, and every pace record's 10x figures' steps, stay.

## What was there

- **A sample ran at the 10x step's cap** (1/6 s, Stage 132). At 100x a frame is 1.67 s of the lab's, and a step may be
  that long where the guide allows it: a sample capped at 1/6 s says nothing of 100x where its steps stand at the cap
  (18 experiments, Stage 156: mixtures, lechatelier, syringes, flames, calorimeter and others at 60 to 67 steps).

## Design

- **A second sample at each point** (`pace.cpp`'s `sample(..., speed)`): the same copy of the lab, ten of its seconds
  at the 100x step's cap (1.67 s), checked as the screen checks at 100x (the first step of each 1.67 s frame, Stage
  154). The JSON keeps its 10x figures as they were and gains `x100`, of the same form (its worst, where, what held
  its steps, its steps, its cost by part).
- **The record beside the 10x one** (`data/pace.json`'s `x100` for each experiment, `tools/check_pace.py --record`).
- **Held alike** (`check_pace.py`): the steps at 100x's cap no more than a tenth over the record, the CPU no less than
  half of it, or half of 277.8 (100x) where the record is past it. The survey's table gains a column, and its last line
  the experiments under 100x.
- "While no hand is at work": a sample is taken after a step's gestures are made (a pour's command runs whole), or
  every minute of a wait; a hand held at work (a held pour) would hold its steps at 1/60 s at either cap.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 157.1 | `sample` at a speed's cap; `x100` in the JSON; `check_pace.py` and `pace_survey.py`; self-tests | Done |
| 157.2 | The survey at both caps, `data/pace.json`'s `x100`, the documents; the gate, the pre-land, the user's sign-off | Done (signed off: "Approved, land") |

## Measured

**The survey** (2026-12-03, main at 2ad1ebbc with this stage; `tools/pace_survey.py --jobs 6`, six side by side): 72
experiments, every one complete, every 10x figure's steps the same as its record. **At 100x's cap: 20 at 100x or more,
23 at 30x to 100x, 24 at 10x to 30x, 5 under 10x** (ammine 0.7x, alum 3.3x, bell_jar 4.0x, copper_cycle 4.3x,
activity_series 9.1x); peroxide 11.4x, precipitate 15.2x, quota 15.3x, redox_titration and the demo 16.8x, yield 17.3x,
combustion 17.5x. Where a scene's steps were the guide's least (a solid through a refilled solute, a crucible's or a
lamp's hidden heat, an ion at an end point), the longer cap changes nothing: its figure at 100x's cap is its 10x
figure, and the redesign's tracks are what move it. Where they were the 10x cap, the steps fall to about a tenth
(boyle 561 to 102). `data/pace.json` recorded again with `x100` beside the 10x figures.

## Found

- **The pace entries in the sanitizers' tree** (main's verification at ff5c3c59, found by chem-game-v2-c2): every tree
  registered a `pace_<id>` for each experiment, the sanitizers' too, where a CPU several times slower than the release
  build the record was taken on fell under 24 experiments' floors (and ammine's entry took 18 minutes). A speed is the
  release tree's to hold, and its steps are held there: a sanitizer's tree registers `pace_self_test` alone.
