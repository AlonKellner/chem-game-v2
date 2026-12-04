# TDD 182: An item kind as its components (Stage 182)

The roadmap's T-LAB-5, its first part (`docs/roadmap/REDESIGN.md` §4, T-LAB; R-LAB-1): the five kinds of the
circuit, the electrode, the multimeter, the supply, the LED and the resistor, written as their components on the
lab's side. **Bit:** every digest, record, printed schema and refusal as it was. The screen's side (a kind's size,
jacks, picture, readout, presses) is Stage 183.

## 1. What was there

- **A kind in 18 to 24 files.** Each of the five was a chain of `if (kind == ...)` tests across `native/game`:
  - the bench's building (`lab.cpp`);
  - the circuit each step (`circuit_now`) and a lead's terminals (`terminal()`, their names written twice);
  - the view (`lab_views.cpp`), the report (`lab_report.cpp`), the conditions (`conditions.cpp`), a reading's stated
    error (`notebook.cpp`);
  - the footprint (`default_size`), the save's check of which kinds hold no cell (`lab_save.cpp`);
  - an electrode's tests in the commands (`cmd_stand`, `cmd_lead`, `weigh`) and the vessels (a rod in a bath);
  - the screen's ten files.
- **Table-driven already:** their state, save and digest (Stages 177, 181); the commands' names (Stage 180).

## 2. The user's choices (2026-12-04)

| Question | Choice |
|---|---|
| T-LAB-5's staging for the five kinds | **The lab's side first (182), the screen's next (183)**, each with the game as it was. |
| How R-LAB-1 is shown done | **A count and a lint:** the files a kind is written in, and ctest `lab_kinds` failing on a test of a kind outside its entry. |

## 3. Design

- **A kind's entry** (`native/game/src/kinds.cpp`, `KindDef`; `kind_def`, `is_rod`):
  - its name and footprint;
  - whether it holds a cell (a rod's metal) or takes the room's;
  - whether it is a rod (a terminal by its own id, standing in a vessel);
  - its terminals (`ports`, named after its id);
  - what it reads and what it is set to (a condition's `what`);
  - its components as functions:
    - `build`: a bench's item made one of it;
    - `circuit`: what it is in the circuit, its first terminal given;
    - `view` and `report`: its readouts;
    - `stated`: an instrument's stated error of a reading of its own.
- **The lab asks the entry.**
  - The bench's building, `terminal()`, `circuit_now()`, the view, the report, the conditions and their lists, a
    reading's stated error, `default_size` (`kind_size`) and the save's check each ask a kind's entry.
  - An electrode's tests in the commands and the vessels ask `is_rod`.
  - The circuit's elements are added item by item in the items' order, as before, so the circuit is the same to
    the bit.
- **Held** (ctest `lab_kinds`, `tools/check_lab_kinds.py`, with a self-test). It allows a test of one of the five
  only in:
  - its entry (`kinds.cpp`, `kinds.hpp`);
  - its components' own code (`lab_circuit.cpp`: a meter's reading, an element's current, the `stand` and `supply`
    commands);
  - the declarations (the enum and its names, the state's records, the formats' tables);
  - and, until Stage 183, the screen's files.

  It prints, kind by kind, the files that name it.

## 4. What it gives

| Kind | Files before (`native/game`) | Lab's side after | Screen's (183) |
|---|---|---|---|
| electrode | 20 | 3 (`kinds.cpp`, `lab_circuit.cpp`, `state_tables.cpp`) | 6 |
| multimeter | 18 | 2 | 6 |
| supply | 24 | 3 | 7 |
| LED | 18 | 2 | 6 |
| resistor | 18 | 3 | 6 |

## Phases

| Phase | Topic | Status |
|---|---|---|
| 182.1 | `kinds.cpp`: the five entries; the bench's building, the circuit, the terminals, the view, the report, the conditions, a reading's stated error, the footprint and the save's check from them; `is_rod` | Done |
| 182.2 | ctest `lab_kinds`; the docs; the gate; the pre-land; the user's sign-off | Done: "Approved, land 182 and proceed" (2026-12-04) |

## Open

- **The screen's side** (size, jacks, the picture's bodies, the readout, the presses, `locate`): Stage 183, where
  `lab_kinds` stops allowing the screen's files.
- **`holds_matter()`** says a meter, a supply, an LED and a resistor hold matter (they have no cell); its callers
  guard elsewhere. With the entries' `cell` it can say what it means: a behaviour to check before it changes.
- **The circuit components' code** (`lab_circuit.cpp`) still tests its kinds by name inside each component (a
  meter's reading asks that it is a meter); a component's own functions in the entry would take those away.
