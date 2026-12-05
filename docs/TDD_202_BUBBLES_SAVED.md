# TDD 202: The bubbles' stirring, saved (Stage 202)

GAME_SPEC §7 (A surface's transport), §13 (Save and load), §18 D2. **No behaviour changes in a run played straight
through: every digest and record as it is.** A lab loaded from a save now goes on as the lab it was saved from.

## 1. What was wrong

Reported by the stage-200 session (screen replay's seek from a checkpoint, T-EXP-4): the cost play (`data/plays/
cost.json` on `data/benches/lab.json`) played 480 frames, then `Lab::copy()` against `Lab::load(save())`. Their
saves and digests were equal; the first whole step had the same length and another digest, and the guide's reason
differed ("flask carbon_dioxide" for the copy, "flask malachite" for the load). Every later step differed.

The cause is Stage 92's: the gas a cell's rated reactions make in a step rises through its liquid as bubbles, and
what they stir the liquid by (W/kg) is added to a stirrer's in the next step's transport to a surface
(`Simulation::bubbling_`, written as `react()` ends, read by `react()` and Stage 175's `rate_driver`). It lived in
the simulation from step to step and was in no save. A copy carried it; a load began at none, so malachite fizzing
in acid dissolved slower in the loaded lab's first step. With it zeroed in both, the case passed on main: it was
the only difference.

## 2. What changed

- `Simulation::bubbling()` and `restore_bubbling()`; `SavedLab::bubbling`, declared in the save's `remainders`
  record (`state_tables.cpp`: written by its bits where any cell bubbles, since 202); gathered by `saved_of` and
  restored as a lab loads (`lab_save.cpp`). A save made before it reads as no bubbling, as it always did.
- `data/schema/chem-save-2.json`: the field (`make schema`). An older save loads; nothing else of the format moves.

## 3. What it shows

- `test_copy.cpp`, a new case: magnesium fizzing in hydrochloric acid (the surface law, its hydrogen stirring the
  acid), thirty steps, then the lab, its copy and a lab loaded from its save take the same steps, digest for digest.
  It fails without the restore (the loaded lab's digest differs from its first step) and passes with it.
- The stage-200 session's case (480 frames of the cost play, then twelve whole steps of a copy and a load): every
  step's digest equal.
- Both sessions reproduce their records digest for digest: no cell of theirs bubbles where a record is taken, so the
  field is not written there.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 202.1 | The cause found (a probe zeroing the stirring in both labs); the field declared, gathered, restored; the test | Done |
| 202.2 | Every test (release: 1706 of 1706); the schema; the gate; the pre-land | Done |
| 202.3 | The user's approval of the schema's new field and sign-off | Done: "Approved, land 202 and proceed" (2026-12-05) |

## Open

- A D2 sweep that copies and loads every experiment's lab at several points of its play, so the next unsaved member
  of the simulation is found by the gate, not by a replay. Stage 188's copy cases cover the demo, the free lab and a
  controller's trial; none had a surface reaction making gas.
