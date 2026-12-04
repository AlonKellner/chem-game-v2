# TDD 183: The screen's side of an item kind as its components (Stage 183)

The roadmap's T-LAB-5, its second part (`docs/roadmap/REDESIGN.md` §4; R-LAB-1): the five circuit kinds (an
electrode, a multimeter, a supply, an LED, a resistor) on the screen's side, as Stage 182 made them on the lab's.
**Bit:** every picture, readout, digest and record as it was.

## 1. What was there

The screen tested each of the five by name in ten files:
- its drawn size (`ui_geometry.cpp`) and its parts' rectangles (`ui_impl.hpp`);
- its jacks (`jacks_of`, a chain by kind; their names a third copy of the lab's terminals);
- its body in the picture (`ui_compose.cpp`), its readout (`ui_readout.cpp`), its report's readings
  (`ui_reports.cpp`);
- an electrode dragged onto a vessel or a balance (`ui_press.cpp`), the leads (`ui_leads.cpp`), `locate`'s names
  (`ui.cpp`), the supply's set buttons (`ui_controls.cpp`).

## 2. The user's choices (2026-12-04)

As for Stage 182: the lab's side first, the screen's next, each with the game as it was; R-LAB-1 shown by the files
a kind is written in and ctest `lab_kinds`.

## 3. Design

- **A kind's screen entry** (`native/game/src/ui_kinds.hpp`/`ui_kinds.cpp`, `UiKind`; `ui_kind`, `ui_kinds`):
  - its drawn size;
  - its jacks on its drawn rectangle, named as its lab entry's ports;
  - its body in the picture (`KindBody`: what compose makes a body with);
  - its readout's lines (`KindReadout`);
  - what a drag of it onto another item does (the electrode's: stand in a vessel, or onto a balance's pan).

  The code was moved, not rewritten: every float expression is as it was.
- **What the lab's entry already says, the screen asks it:** a rod (`rod_kind`), a kind's settings
  (`settable_kind`: the supply's set buttons), what it reads (the report's readings).
- **Held:**
  - ctest `lab_kinds` no longer allows the screen's files (only `ui_kinds.cpp`/`.hpp` beside Stage 182's).
  - `test_ui_kinds.cpp`: the lab's and the screen's kinds are the same; each kind's jacks are its lab entry's ports,
    none twice, and a rod has none; every entry has a size, a body and a readout.
- **`Ui::Impl` named publicly**, incomplete outside `native/game/src` (an entry's functions take it), as `Lab::Impl`
  was at Stage 177.

## 4. What it gives

| Kind | Files before (Stage 182's count) | After: its entries, its circuit code, its state record |
|---|---|---|
| electrode | 20 | 3 (`kinds.cpp`, `lab_circuit.cpp`, `state_tables.cpp`) |
| multimeter | 18 | 2 (`kinds.cpp`, `lab_circuit.cpp`) |
| supply | 24 | 3 |
| LED | 18 | 2 |
| resistor | 18 | 3 |

The screen's entry (`ui_kinds.cpp`) is where a kind's picture lives. A new circuit kind is its two entries, its data
and its bench (R-LAB-1, for the circuit's kinds). 847 lab and session tests as they were.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 183.1 | `ui_kinds.cpp`: the five screen entries; the size, the jacks, the bodies, the readouts, the drop, the leads, `locate`, the set buttons from them; `lab_kinds` without the screen's allowance; `test_ui_kinds.cpp` | Done |
| 183.2 | The docs; the gate; the pre-land; the user's sign-off | Done: "Approved, land 183 and proceed" (2026-12-04) |

## Open

- **`test_ui_kinds.cpp`** reaches the screen's internal header by a relative path (`../../game/src/ui_kinds.hpp`),
  as no other test does: a test of the entries themselves.
- **The other kinds** (a vessel, a burner, a balance, the instruments, the stopper, the tray) are still tests by name:
  T-LAB-5's later parts, kind by kind.
- **Stage 182's Open stands:** `holds_matter()` for the cell-less kinds; the circuit components' code testing its own
  kinds inside each component.
