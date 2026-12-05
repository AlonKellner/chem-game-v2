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

- **The state.** `Ui::Impl::author` holds the file (JSON), its name if kept, whether it changed since, the palette's
  supplies added to it (their names on the screen's bench), and the lab's stamp at the last fold.
- **Entered** from the experiments' list: `menu:author:new` (the palette's empty bench: the game's grid and room, no
  items) or `menu:author:<id>` (that entry's bench, `Ui::author`). The file is opened with its limits taken off (they
  stay in the file). The author's bar replaces the clock's buttons: the name field, "keep" and "leave".
- **The clock is held.** `paused` is set every frame while authoring; the speed, check and reset buttons do nothing
  and are not located.
- **After a gesture** (`author_settle`, each frame once nothing is in hand and the lab's stamp moved): the lab is
  written as items (`Lab::bench`'s items form), the palette's untaken supplies are stripped and the file's limits put
  back (`without_palette`), and that is the file, opened again. A refusal (time passed: "arranging passes no time:
  that is for play"; a file that does not open) puts the file before the gesture back and says why. Because the
  screen opens the lab again after each gesture, a fold sees at most a gesture's commands.
- **Cabinet, outbox, trash** (`author_drop`): a file item dropped on the cabinet loses its `at` (one of the bench's
  supplies); on the outbox or the trash it leaves the file (`items` only: a `setup` that names it is refused by the
  opening, said). A copy not yet in the file goes as in play.
- **The palette is the bench's supplies** (a change from the plan, which had the screen's own list built on demand):
  `data/palette.json` (`bench`, 44 `items`, the `jars` rules) and `lab::palette(table)` give 115 entries: every kind,
  every glassware size, and a jar of each of 71 species. `with_palette` appends them to the file's supplies, each
  renamed past the file's ids (`burner` to `burner2`). Measured: the 71 jars and their templates open in 0.08 s, each
  template once a process (Stage 188's cheap copies), so the palette is built with the bench; the entries are made
  once per species table (`palette_entries`, a static cache). So every gesture, the search, the pictures and the
  carry are the cabinet's own, unchanged.
- **Keeping** (`author_keep`): a name typed (`[A-Za-z0-9_-]`, 1 to 40; not one of the game's ids) queues
  `experiments.json` (the authored catalogue, the entry added or replaced) and `<name>/bench.json`
  (`take_authored`, `cg_ui_take_authored`); the entry is listed at once under "Yours" (`parse_catalogue`, shared with
  `Ui::experiments`; `join_catalogue`). The Godot host writes them under `user://authored/` and reads its
  `experiments.json` at start (`cg_ui_authored`, its benches read beside it).
- **Leaving** with changes not kept asks once ("leave?"); left, the bench as authored is opened to play (limits
  applied) and the list shown. Any other lab opened (`begin` for any reason but "author") ends the authoring.
- **Locate names:** `menu:author:new`, `menu:author:<id>`, `author:name`, `author:keep`, `author:leave`; every other
  name as in play (the palette's entries are `item:<name>` in the cabinet).
- **Small things the play needed:** a play's typed text maps `\n`, `\b` and `\u001b` to Enter, Backspace and Escape;
  `scroll_to` bounds its notches by items and supplies; `Pupil::where` with no tutorial.

### 3.3 What 220 does not do (the later parts)

- No inspector: contents, ranges, `one_of`, labels and temperatures are edited by the inspector. 220's palette jars carry
  the design values.
- No tutorial, goals' text or catalogue fields beyond the title (the recorder, the text panels).
- No "test" button (the text panels' stage).

## 4. Tests (`native/tests/game/test_author.cpp`, 12 cases; `native/tests/capi/smoke.c`)

- **D14, the items form:** every bench of `data/benches` with its supplies taken onto free squares and its items
  moved (78 taken, 489 moved, 78 folded whole, 48 digests compared): the same items at the same squares holding the
  same, the fixed point, the digest where no copy was taken; the fold stopping at heat with the rest kept; numbered
  copies and places; a copy taken into the hand and put down, and one never put down; the refusals.
- **D14's self-test:** a fold that drops a `move` writes another text and opens to an item on another square.
- **The palette:** every kind, every glassware size, a jar of every species a jar can hold, opened as a bench's
  supplies; renamed past the file's ids and stripped again but for what was taken.
- **The screen:** a new bench from the list, entries dropped, moved, sent away, kept, listed under Yours, played and
  authored again, through a host reload (`authored`); an experiment's bench with its limits kept; a refused tip undone
  and said; leave asking once; bad names; another lab ending the authoring. All through `Ui::locate`.
- **At a person's pace:** `data/plays/author.json`, played frame by frame by `lab::Play`, the file checked at each mark
  and the kept files read back.
- **The C API:** `cg_lab_bench_items`, `cg_ui_authored`, `cg_ui_author`, `cg_ui_authored_bench`,
  `cg_ui_take_authored` (smoke.c).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 220.0 | The spec (GAME_SPEC §13.11, D14), this TDD | Done |
| 220.1 | `Lab::bench`'s items form, `cg_lab_bench_items`, `chem_tool run --bench --items`; D14's lab tests | Done |
| 220.2 | The author mode: entered, the clock held, the file and its reopening, gestures folded, the outbox, refusals | Done |
| 220.3 | The palette: `data/palette.json`, `lab::palette`, its design values in `data/sources.json`, as the bench's supplies | Done |
| 220.4 | Keeping: the name, `cg_ui_take_authored`, `cg_ui_authored`, the host's `user://authored/`, "Yours"; the play | Done |
| 220.5 | Docs (CHANGELOG, ARCHITECTURE, ROADMAP, REQUIREMENTS), the gate, the pre-land, the user's sign-off | Awaiting sign-off |

## Open

- **Authoring is not resumed.** The author mode is not in the screen's resume state nor in the journal: a game
  closed while authoring opens in play, the file as last kept.
- **A journal of an authored bench** is replayed only where the catalogue it is read with holds the bench: the
  replay reads the game's catalogue, not `user://authored/`.
- **The palette's pictures** are captured as supplies' are, a few a frame, the first time a process shows them; not
  built ahead (`make pictures` covers the game's benches only).
- **The gas jars are open conical flasks**: the gas mixes with the room's air as any open vessel's does. A stoppered
  jar waits for the inspector.
- **The schema's words for ids** still say "unique among items and supplies"; `Lab::open` now lets an item bear a
  supply's name (§3.1).
- **The menu's heading** was shortened to make room for "author a new bench".
- **The Godot host's writing** of `user://authored/` is not in the GUT suite: the files and their reading are tested
  natively and through the C API.
