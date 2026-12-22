# Stage 694: the user's tracks of 2026-12-21 in the roadmap

**Stage:** 694 (2026-12-22). Documents only: no behaviour of the lab and no record moves.

## 1. Why

On 2026-12-21 the user gave the inbox their new tracks ("I have other tracks I want to address at some point"), approved
the inbox's order and its ideas the same day, and added more through the day. The sessions took them up, but the
roadmap did not hold them: no requirement quoted the user, no row said whose each track is. The user's words in full:
`~/Library/Caches/chem-game-v2/inbox/user-tracks-2026-12-21.md`.

## 2. What changes

- `docs/roadmap/REQUIREMENTS.md`: the source **U13** (the user's message and what they added that day), and a section of
  twelve requirements, each quoting the user: R-TEX-1, R-3D-1, R-WIRE-1, R-LESSON-1 and 2, R-PLUME-1, R-SOUND-1,
  R-EVAL-1, R-AGENT-1, R-MISHAP-1, R-MORE-1, R-HEAD-1. Each status is held to main: R-EVAL-1 partly (Stages 681, 690),
  R-AGENT-1 partly (Stages 685, 686, 688), the rest open.
- `docs/roadmap/ROADMAP.md` §2: the tracks' rows (T-TEX, T-3D, T-WIRE, T-LESSON, T-PLUME, T-SOUND, T-EVAL, T-AGENT,
  T-MISHAP, T-HEAD), each with its owner. §5: every session's tracks, and the user's rule of 2026-12-21 that ten sessions
  become seven, then one in and one out. The tracks with no owner gain T-LESSON-2 (the puzzles built) and T-HEAD; T-CORE
  waits for the evaluation's first score for an owner.

## 3. What it leaves to others

- **The screen, its controls and HUD, rewind and the tutorials** (R-UI-1 to 6, T-UI-1 to 4) are Smooth's, added by Stage
  679. Agreed with Smooth 2026-12-22: 679 cites U13, and whichever of the two lands second keeps this stage's source line
  and drops 679's.
- **T-PUZ** (the engine's gaps the puzzles found) is Stage 677's; this stage's puzzle rows are T-LESSON so as not to meet
  it.
- **The headless build** (T-HEAD-1) has no owner: the user, 2026-12-21, "remember it for now, when we have a spare
  session slot we can start it".

## Checks

- Every quotation is copied from the user's file as written, their spelling kept.
- Every table row has its header's number of cells; `git diff --check` is clean.

## Phases

| Phase | Status |
|---|---|
| The requirements and the rows written | done, 2026-12-22 |
| The owners held to the inbox's list of 2026-12-21 | done |
