# TDD 181: The digest made from the records (Stage 181)

The roadmap's T-LAB-2, its second part (`docs/roadmap/REDESIGN.md` §4, T-LAB; R-LAB-1, R-DEV-1). **Every digest
changes, once; no reading does.** The session records' digests and the three in `test_state.cpp` are made again,
with the user's approval, and the records' readings say that nothing a player could read moved.

## 1. What was there

- **A digest written by hand** (`Lab::digest`, `lab_report.cpp`, about 280 lines): one SHA-256 fed field by field,
  in an order of its own, with tag constants. It read the world's matter and energy, the remainders, the parts, the
  trash and the trials.
- **It did not read the world's structure.** Stage 177's D6 found what it missed: a cell's kind, volume and column;
  an edge's column, pump and frozen mark; an item's links and settings (its mouth, the edge it heats, a burner's valve
  and full conductance, a stopper's hold, a balance, a spectrophotometer, a pour's settings); the room's pressure;
  the last step's flows. A change of one showed in the digest only once a step had acted on it.
- **Its reading was held to the declarations by reading its code** (`tools/check_lab_state.py`'s static check, its
  table of the code's names for each record's instances): a new record needed a line there (Stage 174's did).

## 2. The user's choices (2026-12-04)

| Question | Choice |
|---|---|
| T-LAB-2's digest (at Stage 177, again at 180) | Made from the records; every digest made again once, the readings shown. |
| What the new digest reads | **All state but where things stand and names**, what happened, a camera's display and the save's own head. |

## 3. Design

- **The digest is the records written for it.** `state::Ctx::digest` writes only the fields declared digested
  (`Record::write`, `some`), and `Lab::digest()` (`lab_save.cpp`) is the SHA-256 of that text: the save's world
  (`saved_of`) and its bench, as a save writes them.
- **What it reads is what is declared** (`state_tables.cpp`). Not digested:
  - where things stand: an item's square, footprint, place, outbox slot and oven's square, a viewer's probe, a part's
    square, circuit and a circuit's grid, the bench's grid;
  - names: an item's id and label, a cell's name, a tubing's id, a writer's words;
  - what happened: events, notices, the notebook, goals, the controls' log (G1) and the names' counts, the C9
    ledger, a vessel handed in;
  - a thermal camera's display;
  - the save's own head: its format, build, tables and their hash.

  Everything else is read, the old digest's blind spots among it.
- **Its forms, where a save's would cost.**
  - A list of numbers is written by its places whose bits are not all nought, with its length. The remainders by
    cell and reaction were 9,000 strings of bits, nearly all nought.
  - A list of whole numbers (amounts, grains, the flows) is written the same way.
  - The signals are written as their parts, wires and rigs; the trash as its elements and its parts. A circuit part
    is not written: a circuit is where parts are kept, as where things stand (so parts kept in a circuit digest as
    they would loose, as before).
  - A trial's copies are written as their own digests.
- **Its cost.** 0.61 ms for the demo near its end, against 0.29 ms for the digest it replaces (4.6 ms before the
  sparse forms). `Lab::command` takes two where the clock runs fast; a session one a command.
- **D6, simplified.** A field declared digested is read by the digest by construction, so the lint's static
  reading of the digest's code and its table of names go. The lint keeps every member declared or derived.

- **Tests restated.** Three tests held that an instrument "changes nothing in the world" by equal digests of a lab
  with it and one without (a balance, a thermal camera, a spectral viewer). The digest now reads the lab's
  equipment, so they compare the world: the save but its bench and build (`world_of`). What they claim is unchanged.

## 4. What moved

- **Every digest.** The demo's record (26) and the pressure session's (18), `make sessions`: by their readings,
  **0 moved**, the most by 0 of a resolution (`chem_tool bench SESSION --check RECORD`, exit 3: within). The three in
  `test_state.cpp` (the `/1` saves held to the labs they load to): their new values beside the old.
- **Nothing else:** every lab and session test as it was but those named above.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 181.1 | The digest mode, `Lab::digest` from the records, the classes as chosen, the sparse forms; the old digest gone; the lint's digest check gone | Done |
| 181.2 | The records made again: the evidence (every reading within its record), the user's approval, `make sessions`; `test_state.cpp`'s digests | Done: 0 readings moved in either session; the records and `test_state.cpp`\'s digests made again |
| 181.3 | ARCHITECTURE, CHANGELOG, the roadmap's T-LAB-2 row; the gate; the pre-land; the user's sign-off | Done: "Approved, land 181 and proceed" (2026-12-04) |

## Open

- **A cell's part cached by its revision** (the roadmap's "by revision"): not needed at this cost, and not safe on
  `World::revision` alone, which a cell's meta (its mixing, its piston) can change without.
- **A save's head in the digest:** a lab on other tables, with the same amounts by place, digests the same; its
  species' and reactions' ids are the save's head, not read.
