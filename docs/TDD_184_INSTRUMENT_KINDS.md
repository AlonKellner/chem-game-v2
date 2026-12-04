# TDD 184: The instruments as their components, on the lab's side (Stage 184)

The roadmap's T-LAB-5, its third part (`docs/roadmap/REDESIGN.md` §4; R-LAB-1): the balance, the spectrophotometer,
the spectral viewer and the thermal camera written as entries of components on the lab's side, as Stage 182 wrote
the circuit's kinds. **Bit:** every digest, record, report, view, schema and refusal as it was (847 lab and session
tests). Their screen's side is Stage 185.

## 1. The user's choice (2026-12-04)

After Stage 183, T-LAB-5 for the instruments next (over T-LAB-4's cheap copies and the vessels'), lab first, screen
next, as for the circuit's kinds.

## 2. Design

- **Their entries** (`kinds.cpp`), with what the instruments needed added to `KindDef`:
  - `under`: a vessel stands on it, at `lift_cm` (a balance's pan, a spectrophotometer's well). It replaces
    `stands_under(Kind)`'s list; `lift_on` replaces the tubing's lifts.
  - `matter`: it holds matter of its own (`holds_matter`; the circuit's kinds keep its old answer, true, and the
    burner, not yet an entry, its false).
  - `a`: what a refusal calls it ("a balance").
  - `commands`: the commands that act on it (`kind_taking`, `Lab::Impl::instrument`).
  - `words`: its search words.
  - Components: `measure` (a quantity it reads: a balance's `reads_g`; a spectrophotometer's absorbance, nm and
    holder), `step` (each step: the spectrophotometer's holder, run by `step_kinds`), `release` (after a command: a
    viewer's and a camera's probes). `stated` now takes the item's view.
- **What moved:** the bench's building, `default_size`, the view (the room's temperature for every kind without a
  cell, once), the report, the conditions (`measure` first, then the circuit's kinds' reads, else none), a reading's
  stated error, the save's check (`!cell` alone), the probes' release, the search's words, the refusals' names.
- **`kind_def(Kind)`** is a table by the enum: `holds_matter` and `stands_under` ask it of every item each step.
- **Held:** ctest `lab_kinds` with the four added; the screen's files may name only these four until Stage 185.
  `test_ui_kinds.cpp` sets the four aside until their screen entries come.
- **The screen** kept a spectrophotometer's record buttons to its absorbance: `ui_reports.cpp` asks its branch before
  the entry's reads (which are three).

## 3. What it gives

The four instruments are named, outside the screen's files, in `kinds.cpp` and their state record alone.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 184.1 | The four entries; `under`, `lift_cm`, `matter`, `a`, `commands`, `words`; `measure`, `step`, `release`; every lab-side test moved; `lab_kinds` | Done |
| 184.2 | The docs; the gate; the pre-land; the user's sign-off | Done: "Approved, land 184 and proceed" (2026-12-04) |

## Open

- **The notebook states absorbance** by the quantity before it finds the item (it answers for an item gone): not a
  test of a kind; moved, that case would change.
- **The screen's side** of the four: Stage 185.
