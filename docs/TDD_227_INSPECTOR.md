# TDD 227: The author mode's inspector: contents, label, temperature (Stage 227)

The roadmap's T-ED-4, its second part (`docs/roadmap/EDITOR.md` §2.2; R-ED-1); GAME_SPEC §13.11 "The inspector", "A
vessel holds no more than its volume"; D14 extended. After Stage 220 (`docs/TDD_220_AUTHOR_MODE.md`).

**Bit:** no lab behaviour moves for any bench of the game; every digest, session record and golden record as it was.
What is added: the inspector on the screen, the jar's amount as a function, and one refusal at opening (no bench of the
game is overfilled: the test opens every one).

## 1. What was there (the survey, 2026-12-05)

- **The bench format** (`schema_tables.cpp:67-130`):
  - a vessel's `contents` is `{species: {g | mol, particles}}`, where `g` and `mol` may be `[lo, hi]`;
  - `label`, and a vessel's `celsius` (none: the room's);
  - `layers`, `sides` and `one_of` hold the matter instead of `contents` (exactly one of the four, `lab.cpp:507-553`).
- **No lab command** sets an item's contents, label or temperature in place. The author mode's edits of the file
  (Stage 220's `author_drop`) change `author.file` and open it again (`author_reopen`).
- **Widgets.** The part editor's field and nudges (`paint_editor`, `ui_readout.cpp:426`; `scales()`,
  `conditions.cpp:674`: g 1/0.1/0.01, mol 0.01/0.001/0.0001). The goal editor's species list
  (`goal_quantities`, `conditions.cpp:686`). The bench supply's typed volts and amps in the readout (`type_supply`,
  `supply_rects`, `ui_controls.cpp:256-282`): the nearest precedent for a field in the readout.
- **The readout** (`paint_readout`, `ui_readout.cpp:110`) shows a chosen item's title, controls, label, temperature,
  pressure and its species' rows.
- **Opening does not refuse an overfilled vessel**: a 50 mL beaker given 500 g of water opens.

## 2. The user's choices (2026-12-05)

| Question | Choice |
|---|---|
| Scope | Two stages: 227 the contents (add, remove, the amount in g or mol typed or nudged), label and temperature; a later one the unknowns (ranges, `one_of`, the seed and its roll, `readings`) |
| Where | In the readout: in the author mode, the chosen item's readout is its inspector |
| A species added | At its jar's amount (the palette's: 5 g solid, 100 g liquid, 0.025 mol aqueous with no water, 0.01 mol gas) |
| An amount that overfills | Refused with the lab's own reason; the value before stays |

## 3. Design

### 3.1 The lab: a vessel holds no more than its volume

- `Lab::open` refuses a bench whose vessel, as built, holds solids and liquids of more than its volume: the reason
  `overfilled` ("\"{id}\" holds {ml} mL of solids and liquids: more than its {volume} mL"), in `reasons.hpp`'s
  catalogue. A balloon's and a stopper's matter is not checked (a balloon stretches; a stopper's is its wall).
- General: every bench, not only the author's. The test opens every bench of `data/benches` and every experiment's.

### 3.2 The jar's amount (`palette.hpp`)

- `jar_amount(table, species)`: the amount spec a jar of it holds (`{g, particles}`, `{g}`, `{mol}`), by its phase,
  from `data/palette.json`'s `jars`; `palette()` builds its jars with it (the same values: the palette's test holds).
  An aqueous jar's water is the jar's, not the amount's.

### 3.3 The inspector (`ui_inspector.cpp`)

- **Shown** in the author mode for a chosen bench item of the file (an item with `at`) whose kind holds matter (a
  vessel, a balloon, a stopper), in the readout in place of what play shows of it: its title, then its fields.
- **The label:** a field (`inspect:label`), free text typed; Enter keeps it, Escape leaves it; empty removes the key.
- **The temperature** (a vessel): a field (`inspect:celsius`) and its nudges (`inspect:celsius:nudge:k`, k in -2..2:
  1 and 10 C); the room's when the file has none ("room"); typed, as a number.
- **The contents:** a row a species of the file's `contents`, in the file's order:
  - its formula and phase, its amount as a field (`inspect:amount:<species>`), its unit (`inspect:unit:<species>`:
    g to mol and back, by its molar mass), its nudges (`inspect:nudge:<species>:k`, `scales()`'s three steps each
    way), its "x" (`inspect:remove:<species>`);
  - an amount above 0 (typed 0 or less: refused, "an amount above 0: take a species out by its x");
  - a range's amount shown as "lo to hi" and not edited, its "x" kept (the unknowns' stage edits it);
  - `particles` kept as the file gives them (a solid's grains).
- **Adding a species:** a field (`inspect:add`) typed; the species of the table a jar can hold (the palette's rule)
  whose id, formula or name match it (`lab::search::matches`, ranked by `rank`), the first eight as rows
  (`inspect:add:<species>`); pressed, the species is in the contents at its jar's amount (one already there: no
  change, its row's field focused).
- **An item whose matter is in `layers`, `sides` or `one_of`:** its label and temperature edited; its matter shown
  and not edited ("its layers / sides / alternatives: the unknowns' stage").
- **Each edit** (a field's Enter, a nudge, a unit, an "x", an add) is a new file: opened again as an author gesture
  is (`author_reopen`); refused (an overfill, any reason opening gives), the file before it stays and why is said
  (`message`). The item stays chosen (by its id).
- **Typing** goes to the inspector's field first while one is focused (`type_inspector`, before `type_author`'s
  name). A press elsewhere ends the field (its text dropped).

### 3.4 What 227 does not do

- No ranges, `one_of`, seed, roll or `readings` (the unknowns' stage); no inspector for a cabinet supply (taken onto
  the bench, inspected, and put back); no edit of a wall, its mass, the glassware or its size.

## 4. Tests

- **The lab** (`lab_tests.inspector`): an overfilled vessel refused by name; every bench of `data/benches` and every
  experiment's bench opens as before.
- **The palette:** `jar_amount` gives the palette's own jars.
- **The screen** (`lab_tests.inspector`, through `Ui::locate`): a beaker from the palette, its label typed, its
  temperature typed and nudged, water added by the search and its amount typed and nudged, the unit turned, a salt
  added and removed; an overfilling amount refused with the file as before; a range shown, not edited; an item of
  layers or `one_of` (an experiment's) shows its label and temperature fields alone. After each edit the file is the
  lab on the screen (D14).
- **At a person's pace:** `data/plays/inspector.json`, played frame by frame by `lab::Play`.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 227.0 | The spec (GAME_SPEC §13.11, D14), this TDD | Done |
| 227.1 | `Lab::open` refuses an overfilled vessel (`overfilled`); every bench opens | |
| 227.2 | `jar_amount`; the inspector's state, rects, `locate` names and painting | |
| 227.3 | The edits: label, temperature, amounts, units, removal; typing; refusals | |
| 227.4 | Adding a species by its search | |
| 227.5 | The person-paced play; docs (CHANGELOG, ARCHITECTURE, ROADMAP); the gate, the pre-land, the user's sign-off | |

## Open
