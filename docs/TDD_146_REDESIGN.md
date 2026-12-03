# TDD 146: The redesign, planned (Stage 146)

The user, 2026-12-02:
> "This repo is messy and has many wide spread inefficiencies. I want to refactor and optimize this repo in a way
> which will make it more sustainable and scalable for its long term ambitious goals. [...] find clever and elegant
> models, ideas and concepts which would make this game's simulation advanced, realistic, efficient and optimized
> like no other. Analyze the problem theoretically, practically, in implementation, and in conception. [...] Plan
> this redesign, refactor and optimization."

Then, while it was planned: "do consider the work on the roadmap, which is currently progressing in a parallel
session"; and, turning the first plan back: "read the current repo state and the work on active unmerged worktrees,
to make sure you took everything related to consideration". The plan was approved on 2026-12-03 ("Proceed").

## The user's choices (by question, 2026-12-02)

- **Rules that may be relaxed where it pays:** no threads inside a step; homogeneous cells; processes applied in
  sequence; fixed quanta of 1e-12 mol. (The design keeps the quanta: the fast reactions reach every whole-number
  point of what they conserve, so nothing finer is needed.)
- **Records:** split into measured results held within each instrument's resolution, and digests for determinism.
- **Delivery:** stages on main, one at a time, each signed off, the game working throughout.
- **Order:** the kernel's speed and generality first.
- **The roadmap:** a stage that touches the kernel waits for the redesign stage it stands on; the rest proceeds.
- **Stage 132:** narrows to its survey, its pace floors, the guide's estimator and the lab's passes. (On 2026-12-03
  the user chose, in that session, to close it with its gate entry and one more closure change.)

## Design

- **No code changes.** Documents only, so GAME_SPEC's version stays 0.145.0 and no record moves.
- **`docs/roadmap/REDESIGN.md`** is the design: what is wrong today, the conception, what every stage keeps, the
  stages, their order with the rest of the roadmap, the decisions that come at their stages, how a stage is shown
  right, and what is open.
- **`docs/roadmap/REQUIREMENTS.md`** gains five requirements under the source U4: R-CORE-1 (10x possible in every
  scene, on one thread), R-CORE-2 (cost follows what is active), R-CORE-3 (the same bits across architectures and
  thread counts), R-LAB-1 (a new item kind is its declarations), R-DEV-1 (records in two kinds).
- **`docs/roadmap/ROADMAP.md`** gains the tracks T-DEV, T-CORE, T-LAB and T-REN, and names on each kernel-touching
  row the redesign stage it stands on (T-KNOB-1 and 2, T-Y1-3, 4, 7 and 8, T-ORG-4, 5 and 7, T-AP-2 and 3, T-ED-6).
  Rows that had landed say so (T-Y1-9; Stage 110).
- **Two corrections to the set**, agreed with the session that wrote it:
  - `EXPORTS_AND_REPLAY.md` §2.1 and §8 and the README's question 11 said the build set no `-ffp-contract`. It has
    set `-ffp-contract=off -fno-fast-math` on every target since Stage 0 (`native/cmake/fp.cmake`). The question is
    closed; the check on a second architecture is R-CORE-3's.
  - A journal's `run` record holds the clock's ticks it ran, not a count of steps.

## How the plan was made

- **Three surveys of main at e4a9352** (the kernel; the lab, the renderer and the hosts; the repository, its build,
  tests, tools and documents), read by agents and checked against the code.
- **A review of the first design against the code and the data**, which turned it at twelve points. Among them:
  the order follows Stage 132's survey, not the cost of settling; integer species stay the state; heat, flow and the
  circuit stay three solves; layers stay cells.
- **Computed for it from `data/reactions.json`:** the 91 equilibria over 107 species have rank 72 (19 are
  combinations of others), leaving 35 components; the Smith normal form's factors are all 1, so whole extents of
  the reactions reach every whole-number point of what they conserve.
- **A second reading at main 45b6f40**, after eight stages had landed overnight, of the landed work (Stages 110,
  132's first part, 136, 138, 141, 143, 144, 145), the two active branches (`stage-132`, `stage-139`) and the whole
  roadmap set. It took out waits the first plan had put on stages that do not touch the kernel, set every speed
  figure to the current survey, and added what the roadmap asks every stage to keep (`REDESIGN.md` §3).
- **The peers' answers, 2026-12-03:**
  - Stage 132's session: it closes with `closure.cpp`'s `root_of`, a test of a tube at rest, and the pace gate
    entry; `sim.cpp`, `thermo.cpp` and `conduit.cpp` are done from its side. Its three cases of a dependent reaction
    set are tests (`docs/TDD_132_SPEED.md`, Found), kept for the solver's corpus.
  - The electrochemistry session: Stage 139 was paused at 139.2 and goes on to 139.4 by the user's choice of the
    same day; 139.3 and 139.4 touch `species.hpp`, `circuit.hpp`, `strata.cpp`, `world.hpp`; Stage 140 adds element
    kinds after it. It asks for T-LAB-5's component shape before
    139.5 (the supply).
  - Stages 143's and 145's session: agrees with both corrections; what is fragile under T-LAB-1 and T-LAB-5 is in
    `REDESIGN.md` §4.
  - No session objects to Stages 146 to 149.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 146.1 | The surveys, the design, its review, the second reading | Done |
| 146.2 | The peers told; their answers taken in | Done (the renderer's session has not answered yet) |
| 146.3 | `REDESIGN.md`, the requirements, the tracks, the corrections, this document and the CHANGELOG entry | Done |
| 146.4 | The commit gate, the pre-land, the user's review | Done: signed off 2026-12-03 ("Approved, land 146 and 147 and proceed") |

## Open

- **Lane B waits for Stage 139.4** (`REDESIGN.md` §8): T-CORE-2 and T-CORE-8 need Stage 139's changes to the core on
  main.
- **The renderer's session** has not yet said whether one description of the scene risks Metal's compile time, or
  collides with its Stage 142.
- The rest of what is open is the redesign's own: `REDESIGN.md` §8.
