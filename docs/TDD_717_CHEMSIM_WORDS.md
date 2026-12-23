# Stage 717: chemsim in words, and the lab's state from a save (T-HEAD-3)

**Stage:** 717 (2026-12-22; R-HEAD-1, T-HEAD-3), stacked on 711 (T-HEAD-2). The surface: Stage 710
(`docs/TDD_710_CHEMSIM_COMMANDS.md`, approved q195). How commands are spelled: the inbox's q202, A, on the user's behalf.
No behaviour of the lab and no record moves: the binary `chemsim` alone.

## What it adds

| Verb | What |
|---|---|
| `run SCRIPT` | a script in words too (`.chem`, §5 of 710); `--from SAVE` (on a save, from where it stood); `--until TIME` (the script cut where the lab's clock reads TIME: a `wait` shortened, a `wait_until`'s timeout; or the lab left to itself until then) |
| `step SAVE --for TIME` | the lab left to itself; the save after it to stdout, or `--save FILE` |
| `do SAVE COMMAND` | one command, in words or as JSON; the save after it as `step` |
| `read SAVE [ITEM...]` | what the instruments read, each with its resolution; `--json`: `chemsim-readings/1` |
| `show SAVE [ITEM...]` | each item's state and contents (the lab's report); `--json`: `chemsim-show/1` |
| `export SAVE\|RUN` | a save's notebook, or a run folder's (`run --out`), in one `--format`, to stdout or `--out FILE` |
| `diff SAVE SAVE` | what differs, item by item (the same digest: "the same lab"); `--json`: `chemsim-diff/1`. Exit 0 either way: a difference is an answer, not a failure |
| `help words [fields]` | the rule, the phrases, every command's fields |

**Commands in words** (`words.cpp`, q202 A): any command is its verb, then its fields by name as in its JSON
(`heat burner burner vessel flask`; `key=value` too; a yes-or-no field alone is yes). A value with a unit is turned into
the field's own, the unit the format gives the field (`lab/schema.hpp`: s, C, g, mL, mm, cm, nm, rpm, m/s, V, A, 1/s):
`90s`, `15m`, `1h`; `95C`, `368K`; `50mL`, `0.05L`; `2g`, `500mg`. A bare number is refused where the field has a unit
(the units it takes named). On top, the phrases of `phrases()`: one table the parser, `help words` and the tests read, a
new phrase one line (the inbox's ask). A line in no phrase and not of its verb's fields is refused, the verb's fields
named, and the phrases of that verb offered. `bench PATH` names a script's bench; `#` a comment; a JSON object is read as
it is. `check` reads a `.chem` by its lines (refusals by line number), `check --json` shows the session it means.

`read ITEM WHAT [as LABEL]` in a script is the lab's `record`: a reading put in the notebook. (`read SAVE` the verb reads
a save; the two are told apart by where they stand: a script's line or the command line.)

**chemsim split by subject:** `chemsim.hpp` (what the verbs share), `common.cpp` (files, `--data`, times, saves),
`data.cpp` (`version`, `species`, `reactions`, `check`), `lab.cpp` (`run` and the verbs on a save), `words.cpp`,
`chemsim.cpp` (`help`, the verbs' table, `main`).

## Evidence

- ctest `chemsim_*` (`native/tests/headless/chemsim.sh`): 13 of 13 pass. New: `chemsim_resume` (a lab saved and gone on
  with is the one that never stopped: `run --from` and `step` give the uninterrupted run's digest), `chemsim_until`
  (10 s and 1 min on the lab's clock), `chemsim_save` (read, show, export of a save and of a run folder, do: refused 1,
  wrong 2), `chemsim_words` (every phrase's example means its JSON, field for field, read from the binary's own
  table; `short.chem` runs to `short.json`'s digest; the refusals by line).
- Every help example still runs as written (`chemsim_examples`): `run`'s writes the save the others read.

## Left for later stages

- `shell`: T-HEAD-4. Lab folders, `runs`, `new`, `config`, `completion`, `data check`: T-HEAD-5. The manual and the
  packages: T-HEAD-6.
- JSON sessions printed back as words (`check --words`): with `new script` (T-HEAD-5).
- `--every TIME` on `run` (710 §4): readings at an interval; with T-HEAD-5's run folders.
- `run --from` with `--data`: a save opens on the build's own data only (`cg_lab_load`); a C API addition if wanted.

## Phases

| Phase | Status |
|---|---|
| step, do, read, show, export, diff; run --from, --until | done |
| Commands in words (q202 A) | done |
| Docs | done |
| Sign-off (inbox) | to ask |
