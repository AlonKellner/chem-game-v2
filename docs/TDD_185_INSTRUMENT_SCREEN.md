# TDD 185: The instruments' screen side as their components (Stage 185)

The roadmap's T-LAB-5, its fourth part (`docs/roadmap/REDESIGN.md` §4; R-LAB-1): the screen's side of the balance,
the spectrophotometer, the spectral viewer and the thermal camera, as Stage 183 wrote the circuit's kinds'. **Bit:**
every picture, readout, view, digest and record as it was (851 lab, session and lint entries; 57 optics entries).

## 1. The user's choice (2026-12-04)

The instruments after the circuit's kinds, the lab's side (Stage 184) then the screen's (this).

## 2. Design

- **Their screen entries** (`ui_kinds.cpp`), with what the instruments needed added to `UiKind`:
  - `stand` (`KindStand`): what stands on it, the commands that set it on and take it off, the command's word for
    the thing (a vessel, a cuvette), whether anything may stand there (a balance's pan: a spirit burner, an
    electrode too);
  - `slider` (`KindSlider`): the spectrophotometer's wavelength;
  - `screen`: an instrument's screen on its body (the viewer's, the camera's: `locate`'s `screen:`);
  - `bare`: its label is its id alone, no temperature;
  - `record`: the one reading its record button offers (the spectrophotometer's absorbance);
  - `KindBody::index`: the camera's own hidden bit and frame.
- **The screen asks** the entries, and the lab's where it says it (`kind_takes`: a kind that takes a command, by its
  lab entry's `commands`; `stand_kind` by its `under`): the viewer's probe, the camera's frame and buttons, the
  balance's tare, the spectrophotometer's buttons, what stands on them and how high, the drops.
- **The code moved, unchanged** but for `ui.` before a member and one loop variable renamed; every float expression
  as it was.
- **Held:** ctest `lab_kinds` allows the screen's files none of the nine kinds; `test_ui_kinds.cpp` holds every lab
  entry to a screen entry, a stand to its lab entry's `under` and commands, a record to a reading the lab entry reads.

## 3. What it gives

| Kind | Files that name it (`native/game`) |
|---|---|
| balance, spectrophotometer, viewer, thermal camera | 2: `kinds.cpp`, `state_tables.cpp` |
| multimeter, LED | 2: `kinds.cpp`, `lab_circuit.cpp` |
| electrode, supply, resistor | 3: and `state_tables.cpp` |

Nine of the game's kinds are their two entries, their state record and (the circuit's) their circuit code.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 185.1 | The four screen entries; `stand`, `slider`, `screen`, `bare`, `record`; the screen's tests of the four moved; `lab_kinds` without its allowance; `test_ui_kinds.cpp` | Done |
| 185.2 | The docs; the gate; the pre-land; the user's sign-off | Done: "Approved, land 185 and proceed" (2026-12-04) |

## Open

- **The other kinds** (vessel, bag, burner, tray, stopper): T-LAB-5's later parts.
- Stage 182's and 184's Open stand.
