# TDD 220: The author mode, its palette, and a bench kept (Stage 220)

The roadmap's T-ED-4, its first part (`docs/roadmap/EDITOR.md` §2.2, §3 step 5; R-ED-1); GAME_SPEC §13.11, D14.
T-ED-4 is split in four (the user, 2026-12-05):

| Stage | Part |
|---|---|
| 220 | The author mode, its palette, and a bench kept |
| later | The item inspector |
| later | The tutorial recorder |
| later | The text panels and the "test" button |

**Bit:** no lab behaviour moves; every digest, session record and golden record stays as it was. What is added:
- `Lab::bench`'s items form;
- the screen's author mode;
- two C API calls and the host's `user://authored/`.

## 1. What was there (the survey, 2026-12-05)

- **`Lab::bench()` (Stage 198, D8)** writes the bench as opened, with every command taken since in its `setup`.
  It is exact, but it is a list of gestures. A bench arranged from the free lab carries its whole cabinet and a
  `take` per copy.
- **Supplies** are built at open: a template per supply (`lab.cpp:697`). A picture of each is captured by the
  screen. The free lab (`data/benches/lab.json`) offers 50 hand-picked supplies.
  - There are 16 kinds of bench item (the schema's variants) and 16 glassware kinds (`glass::offered()`).
  - There are 212 species: 148 aqueous, 47 solid, 11 gas, 6 liquid.
- **Nothing in the screen** calls `bench()`, holds the clock for arranging, or writes an authored file.
- **The host** writes files the screen queues, once a frame (exports, journal, submission). It reads the catalogue
  beside its own file.

## 2. The user's choices (2026-12-05)

| Question | Choice |
|---|---|
| The split | Four stages: 220, then three more, each numbered as it starts |
| The file an arrangement writes | Clean items with their squares; only what has no item key stays in `setup`; supplies nobody took are dropped (the palette is not the bench's) |
| The palette | Everything, built on demand: every kind, every glassware size, every species' jar |
| Where authored files go | `user://authored/<name>/`, listed in the experiments' menu under "Yours", played and authored again |

## 3. Design

### 3.1 The items form (`Lab::bench(why, BenchForm::items)`)

- **The fold.** The commands the lab took since it opened are folded, in order, into the bench as opened:
  - a `take` of a supply onto a square becomes the supply's spec as an item, with the copy's id and `at`;
  - a take into Storage followed by a `place` of the copy on a square becomes the same (the screen's press takes a
    supply into the hand first, and its drop places it);
  - a `place` or a `move` to a square becomes that item's `at`.
- **Where the fold stops.** The first command that cannot be folded stops it: tubing, a stand, an attachment, or a
  supply whose template holds more than one item. A copy taken into Storage and never put on a square ends the fold
  before its take. That command and every one after it stay in
  `setup`, so the fold is never reordered past a command that reads where things stood.
- **Exactness.**
  - Opened, the items form holds the same items at the same squares, each holding the same: its temperature and
    every species' amount, within a relative 1e-9.
  - The digest is the same only where no copy was taken. A bench makes its items before its own tray, and a copy is
    made after it, so the cells are numbered differently. A copy taken is also in the ledger of what came out of
    supplies (C9), and an item the bench made is not. Found by the test: lab.json with one beaker taken, its save
    diffed.
  - Where things stand is not digested, so a folded `move` keeps the digest.
  - D14 holds these claims and the fixed point.
- **A bench's item may bear a supply's name**, as the first copy taken out of it does (`beaker` beside the supply
  `beaker`). `Lab::open` refused that before. Now an id is unique among the items, and among the supplies. No bench
  of the game had one, so none opens otherwise.
- **The refusals are the bench's** (`bench_after_time`, `bench_of_loaded_lab`).
- **Exposed** through `cg_lab_bench_items` and `chem_tool run SESSION --bench FILE --items`.

### 3.2 The author mode (`Ui`, `ui_author.cpp`)

- **The state.** `Ui::Impl::author` holds:
  - the file, as JSON;
  - its name, if it was kept;
  - whether it has changed since it was kept;
  - the palette's list and its built entries.
- **Entered** from the experiments' list:
  - `menu:author:new` opens an empty bench: the default grid and room, no items;
  - `menu:author:<entry id>` opens that entry's bench.

  The file is opened with its limits taken off (they stay in the file). The screen shows the author's bar in place
  of the top bar's clock: the name field, "keep" and "leave".
- **The clock is held.** The speed is 0, the step is never asked for, and pause is shown shut.
- **A gesture.** Its command goes through `act()` as in play. Then `lab->bench(why, items)` gives the new file, and
  the lab is opened from it again (`Ui::open_bench`'s path, through `entry_bench`/`bench_as` as everywhere).
  - If the bench refuses (time passed) or the file does not open, the lab before the gesture is put back and the
    reason is said as a notice.
  - Because the screen opens the lab again after each gesture, `arranged` holds at most one command at a fold.
- **Outbox.** Dragged to the outbox, an item is taken out of the file (`items` and nothing else) and the file is
  opened again. If a `setup` command names it, the opening refuses, and that refusal is said.
- **The palette** replaces the cabinet column in author mode. It is the screen's own list (`lab::palette(tables)`,
  `palette.hpp`), not the lab's supplies:
  - every bench kind's minimal spec (the schema's variants);
  - every glassware kind at every capacity it is offered in;
  - a jar of every species (§13.11's design values).

  Each entry is a spec. Its picture is captured the first time it is shown, at most one a frame, through the
  cabinet's existing `capture_one`. The cabinet's search filters it.
- **Dropping a palette entry:**
  - on a free square, an item there;
  - on the cabinet column, a supply.

  Its id is its name, numbered as copies are. The file is opened again.
- **Keeping.**
  - "keep" asks a name (it is prefilled with the one kept before), then queues two files: `<name>/bench.json`, and
    `experiments.json` (the whole authored catalogue, the new entry added or replaced).
  - The host writes them under `user://authored/` (`cg_ui_take_authored`).
  - At start the host reads `user://authored/experiments.json` (`cg_ui_authored`, with a reader beside it). The
    menu lists those entries under "Yours".
- **Leaving.** "leave" returns to the menu. With unkept changes it reads "leave unkept" and asks once more.
- **Locate names:**
  - `menu:author:new`, `menu:author:<id>`
  - `author:keep`, `author:leave`, `author:name`
  - `palette:<entry>`
  - the cabinet: `cabinet`
  - every other name as in play

### 3.3 What 220 does not do (the later parts)

- No inspector: contents, ranges, `one_of`, labels and temperatures are edited by the inspector. 220's palette jars carry
  the design values.
- No tutorial, goals' text or catalogue fields beyond the title (the recorder, the text panels).
- No "test" button (the text panels' stage).

## 4. Tests (`native/tests/game/test_author.cpp`)

- **D14, the items form:**
  - every bench of `data/benches` with each supply taken onto a free square and each bench item moved;
  - the fixed point;
  - the digest equal where the bench has no setup of its own;
  - the fold stopping at a tubing, with the commands after it kept.
- **D14's self-test:** a fold that drops a `move` is caught.
- **The screen:**
  - author new;
  - a palette entry dropped on a square and on the cabinet;
  - an item moved, and one dragged to the outbox;
  - a tip refused with "arranging passes no time";
  - keep: the queued files;
  - "Yours" listed and authored again;
  - leave unkept;
  - all through `Ui::locate`.
- **At a person's pace:** `data/plays/author.json`, played by `lab::play`. It is checked by the plays' pace check.
- **The palette:** every entry's spec passes the bench schema and opens alone (the list's own check).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 220.0 | The spec (GAME_SPEC §13.11, D14), this TDD | Done |
| 220.1 | `Lab::bench`'s items form, `cg_lab_bench_items`, `chem_tool run --bench --items`; D14's lab tests | |
| 220.2 | The author mode: entered, the clock held, the file and its reopening, gestures folded, the outbox, refusals | |
| 220.3 | The palette: `lab::palette`, its jars' design values in `data/sources.json`, pictures on demand, drops | |
| 220.4 | Keeping: the name, `cg_ui_take_authored`, `cg_ui_authored`, the host's `user://authored/`, "Yours"; the play | |
| 220.5 | Docs (CHANGELOG, ARCHITECTURE, ROADMAP, REQUIREMENTS), the gate, the pre-land, the user's sign-off | |

## Open
