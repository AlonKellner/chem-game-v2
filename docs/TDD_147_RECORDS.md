# TDD 147: Records in two kinds (Stage 147)

The roadmap's T-DEV-1 and R-DEV-1 (`docs/roadmap/REDESIGN.md`, Stage 146). The user, 2026-12-02, asked how the
redesign should treat the sessions' records, whose every digest moves with a change in a last digit:
> "Split them": "A session's record becomes its measured results with tolerances (your Stage 116 rule: within an
> instrument's resolution). Bit digests remain for determinism checks only. A kernel stage then asks your approval
> only when a measured result actually moves, with an evidence table."

## What was there

- **A session's record** (`bench/sessions/NAME.jsonl`) is the state's digest after each command. Any change to the
  physics moves every digest from the first step it touches. `demo.jsonl` was re-recorded 44 times in 17 days.
- **Each record's results** (`NAME.results.txt`, Stage 118) are what `chem_tool run` prints at the session's end. A
  merge's re-record (`tools/land.py rerecord`) took the merged build's record on its own only where every line
  **equalled** main's or the branch's.
- **Readings in resolutions** existed for the converged steps (`lab/converge.hpp`, Stage 116): what instruments read
  of each vessel after each command, and two runs compared by the largest difference in resolutions.
- **The rule** (CLAUDE.md, step 4): a changed record is a behaviour change, approved before it is re-recorded. So a
  change no instrument could tell asked for the same approval as one that moved a result.

## Design

- **A record keeps two files.** The digests, as before; and beside them `NAME.readings.jsonl` (`lab/record.hpp`): a
  line a command, each reading by its name as `[value, resolution]` (`[value, resolution, true]` where the
  resolution is a share of the value).
  - The readings are `converge_readings`' (a vessel's temperature to 0.1 C, its pH to 0.01, its pressure to
    0.1 kPa, its conductivity to 0.5 %, each substance's mass in each phase to 0.01 g), the resolutions the user
    approved for the converged steps;
  - and each warning's and danger's time, by its place among them, to a second (`RECORD_NOTICE_SECONDS`, a design
    value: a person timing an event by the lab's clock).
- **Two records are compared reading by reading** (`record_compare`): each difference in the reading's resolutions
  (a relative one's of the larger of the two values; a reading only one side has is nought on the other). It gives
  the largest, how many are beyond one resolution, and every reading that moved, the largest first. Records of other
  commands are not compared.
- **`chem_tool run` and `bench`** write the readings with `--record`. `--check` ends:
  - **0** where the session reproduces its digests;
  - **3** where a digest differs and every reading is within its resolution of the record's;
  - **1** where a reading is beyond it, the commands differ, or the record has no readings beside it.

  Where it is not 0 it prints the readings that moved: the command, the reading, both values, the difference in
  resolutions.
- **What the digests are for now.** A stage that says it changes no behaviour holds them, as before
  (`make sessions-check`, the `goldens` gate, D4). They prove a refactor is one.
- **What the readings are for.** Where a stage moves a digest:
  - every reading within its resolution: `make sessions` makes the record again without asking, and the table it
    prints goes in the stage's TDD;
  - a reading beyond: the table goes to the user, and `make sessions APPROVED=1` follows their approval.
- **A merge's re-record** (`make pre-land`) holds the merged build's readings to main's and the branch's, each
  within its resolution of one side's (`readings_moved`). Where a side has no readings yet (a branch from before
  this stage), it is held line by line as before.
- **The C API** gains `cg_lab_readings`: `chem_tool run` plays a session through the C API alone, and the record's
  readings are the lab's to state, in one place.

## What the readings do not hold

- **What stands outside a vessel**: the tray's spill, a balloon's size, a burner's state. The results' text beside
  the record still shows them, and a stage's diff of it.
- **A warning's words.** Its time is held; the numbers in its text ("at 139 kPa") are readings the vessels' own
  lines hold.
- **The picture.** The optical pass has its own records (O4 against the truth).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 147.1 | `lab/record.hpp`: the readings, a record's line, the comparison and its table; `cg_lab_readings` | Done |
| 147.2 | `chem_tool run`/`bench`: `--record` writes the readings, `--check` judges by them (0, 3, 1) | Done |
| 147.3 | `make sessions` re-records within the readings without asking, beyond them only approved; `tools/land.py`'s re-record by the readings | Done |
| 147.4 | The sessions' readings recorded (their digests unchanged); tests; GAME_SPEC §13 and D4, CLAUDE.md, WORKFLOW.md, ARCHITECTURE.md | Done |
| 147.5 | The commit gate, the pre-land, the user's sign-off; the roadmap's rows (R-DEV-1, T-DEV-1) marked | Done: signed off 2026-12-03 ("Approved, land 146 and 147 and proceed") |

## Tests

- `record: what a session's record holds is what instruments read of each vessel and when the lab warned; the
  session's own record is its readings (Stage 147)`: the pressure session played, its readings' names, values and
  resolutions; the record kept beside its digests equal to the run's, reading for reading.
- `record: a reading moved within its resolution is told as within, one beyond it as beyond, each named; a record
  of other commands is not compared (Stage 147)`: the comparison's self-test on doctored records (0.04 C within a
  tenth; 0.3 C and a hundredth of a conductivity beyond; a reading gone; a warning that was not there; a command
  short; another command).
- ctest `session_record` (`tools/test_session_record.py`): `chem_tool bench --check` on the pressure session and
  doctored copies of its record: 0, 3 with nothing moved, 3 with one reading named, 1 with two named (one a danger
  2.5 s early), 1 with no readings beside the record.
- ctest `land_refresh` (`tools/land.py self-test`): a merged build's readings within a resolution of the branch's,
  equal to main's, neither's, a relative reading 1 % off, a reading gone, records of other lengths.

## Measured

- **The digests did not move.** `make sessions` on this branch: both sessions reproduce their records digest for
  digest; `demo.jsonl`, `pressure.jsonl` and both `.results.txt` are unchanged.
- **The readings' size:** `demo.readings.jsonl` 63 kB for 26 commands, `pressure.readings.jsonl` 23 kB for 18.
- **The pressure session played unchecked** (what `make sessions` and the landing judge by) takes 1 s.

## Open

- **A test that holds a digest written in its source** (three in `test_lab.cpp`) still fails on any change of a
  last digit, with no reading to judge it by. Left as they are: they are there to prove a state is the same.
- **The readings' resolutions are one set for every vessel**, the converged steps'. A vessel read by a finer
  instrument on its bench (an analytical balance to 0.1 mg) is still held to 0.01 g here. Stage 145's
  `lab::stated` knows each instrument's own; a record by those would follow a bench's instruments.
