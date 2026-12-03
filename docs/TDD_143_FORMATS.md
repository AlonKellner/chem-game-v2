# TDD 143: Formats, declared once (Stage 143)

GAME_SPEC §13.8. The roadmap's first track, T-ED-1, for R-ED-4 (`docs/roadmap/REQUIREMENTS.md`: "every format
validated against a schema that cannot drift from its loader"). Taken after the user signed off Stage 141 on
2026-12-02 ("Approved, land and proceed"). The editor's later stages (T-ED-2 to T-ED-4) build on the same tables.

## Design

- **One description per format.** `lab/schema.hpp` declares a `Key` (its name, the types it takes, required or not,
  a line of help, a unit, a range, its words, the object or elements it holds, a fixed length) and an `Object` (its
  keys, its variants chosen by one key such as an item's `"kind"` or a command's `"do"`, its free names such as a
  contents' species). `schema_tables.cpp` holds the six formats: `chem-bench/2` (with `/1`, the same keys),
  `chem-tutorial/1`, `chem-experiments/1`, `chem-play/1`, `chem-session/1` and `command` (66 commands).
- **Three readers of one description.**
  - **The check.** A file is checked whole before its loader reads it: `Lab::open`, `Lab::command`, the tutorial's,
    the play's and the catalogue's readers, and `chem_tool run` on its session. It refuses an unknown key (with the
    nearest declared one: `colour_: not a key of a thing (did you mean "colour"?)`), a value of the wrong type, a
    number outside its range, a word not of its list, a list of the wrong length, and a missing required key. Each
    refusal names where: `items[3].parts[0].kind`. The loaders are unchanged: what passes the check is what they
    already read.
  - **JSON Schema.** `chem_tool schema FORMAT` prints JSON Schema 2020-12 from the same tables. `make schema` writes
    all six into `data/schema/`, for editors and outside tools. Each object is closed (`additionalProperties: false`),
    a variant is a `oneOf` branch with its key a `const`, and a unit goes in the description.
  - **The editor** (T-ED-4) will draw its panels from the same tables.
- **What is held, by ctest.**
  - Every authored file under `data/` is of its format: 181 benches, tutorials, plays and sessions, and the
    catalogue.
  - The files in `data/schema/` are what the tables print now. A changed format shows up as a changed file, reviewed
    as a golden is.
  - Every declared key stands as a string literal in the loaders' sources, so the description cannot declare a key
    nothing reads.
  - The check's own refusals, message by message, on a small format made in the test.
- **What is not held.** Saves, progress and pictures are written by the game, not by an author. They are read as
  before, and an old save still loads (`Lab::build`, unchecked, rebuilds a save's supplies). Species and reactions
  are checked by `chem_datagen` at build time.
- **Ranges only where the code holds them.** A valve, a cap and a rate run 0 to 1, a slot 1 to 6, `every` 1 to
  3600 s, a room's pressure 1 to 1000 kPa. No word list where the data defines the words (glassware, lamp gases,
  walls, balances): those are checked by the loader against the data, as before.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 143.1 | The inventory of every key every loader reads (bench 91, commands 66, tutorial, catalogue, play and session 166) | Done |
| 143.2 | `lab::schema`: the check and its messages; the six tables | Done |
| 143.3 | The loaders check first (`Lab::open` and `Lab::build`, `Lab::command`, tutorial, play, catalogue, `chem_tool run`); the data's unread keys removed | Done |
| 143.4 | `chem_tool schema`, `make schema`, `data/schema/`; the drift tests | Done |
| 143.5 | Documents, the commit gate and the pre-land, the user's sign-off (2026-12-03: "Approved, land and proceed") | Done |

## Measured

- The tables print 69 definitions across the six formats. `data/schema/` is about 13,000 lines.
- 182 authored files pass the game's check. They also pass an independent validator (Python's `jsonschema` 4.26,
  Draft 2020-12) against the printed schemas. That validator found one printer fault, fixed here (Found).
- An unknown key planted in 245 random objects across the benches was refused by the printed schema every time.

## Found

- **Unread keys in the data.** Four lamps and the drying oven carried a `label` that no loader read (a lamp's gas is
  on its glass, and so is the oven's name). They were removed. Behaviour is unchanged.
- **The loaders threw on a wrong type.** A `do` or `format` that was not a string, or a number given as a string,
  threw out of the loader. A wrong type read by `number()` fell back to its default silently. The check now refuses
  both by name.
- **A key that is an object or a string** (an experiment's `bench` and `tutorial`: inline, or a file's path) was
  printed as a `$ref` beside its types. In 2020-12 that holds a string to the object's keys too. It is now an
  `anyOf` of the reference and the other types.
- **Stage 110 landed first** (main at 8639b013e): its electrode and multimeter items, its `lead`, `unlead` and
  `bridge` commands, a tubing's `gel` and a tubing liquid's `molal` were added to the tables at the land. The
  galvanic bench's electrodes and meter carried `label`s that no loader reads (the loader returns before them, as
  for the lamps): removed. A stage that adds a key adds it to `schema_tables.cpp` and runs `make schema`.
- **Messages the check now gives first.** Nine tests named the loaders' own wording for a refusal that the check now
  catches before them: an unknown command, a valve over 1, a missing square, a part's kind, a notice's level, a
  tutorial's place or comparison, a thermal camera's frame, a goal's slot. They now read the check's message, which
  names the key and lists the words. One hint is gone: a `part` of kind `circuit` was told "a circuit is made of
  parts", and is now told the part kinds there are. A key mistyped for a variant's (`go` for `do`) is named with the
  key it was meant for.
- **Notes.** A session's script entries take `note` (the runner strips it), and a tutorial's `bench` is read only by
  the file's reader. Both are declared and exempt from the drift test's literal search.

## Open

- **Words compiled into the tables.** An item's kinds and a command's names are written in the tables, not taken
  from the code that dispatches them. The drift test catches a key with no reader, but not a new command added
  without its table entry. The check refuses that command, so the gap shows the first time it is used.
- **Reports and results** take the union of their two forms' keys, and `set` and `wait_until` take the union of
  theirs. A key of one form given in the other passes the check, and the loader ignores it.
- **The condition reader's needs.** A condition that names an item is checked for its keys, not for whether the item
  exists. That is still the loader's check, at the step it runs.
