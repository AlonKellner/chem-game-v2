# TDD 204: An experiment's golden record (Stage 204)

The roadmap's T-ED-2, its last part (`docs/roadmap/EDITOR.md` §2.4 step 5; R-ED-5): each experiment's strict run kept
as a record, and held to it after every change. **Bit:** every digest, record and format as it was; new records.

## 1. What was there

- `chem_tool verify` (Stages 199, 203) played each experiment and passed or failed it; nothing kept what a run came
  to, so a change that moved an experiment's outcome while every check still held went unseen.
- The two sessions (`data/sessions/`) have golden records (`bench/sessions/NAME.jsonl`: a digest after each command;
  Stage 147 their readings beside them, `lab/record.hpp`), re-recorded on the merged build at each land.

## 2. The user's choices (2026-12-05)

| Question | Choice |
|---|---|
| How often a record is taken | **After each tutorial step** (fewer, a step a frame or the like, if that proves slow) |
| Which runs | **Strict, at the bench's seed:** one record per experiment; the other modes and the sweep's points pass or fail only |
| Where it is checked | **A long-tier ctest per experiment and make targets** (`verify-check`, `verify-record`), with the sessions' rule |

## 3. Design

- **The record** (`VerifyOptions::record`; `VerifyRun::digests`, `readings`): as each step of the strict run passes,
  a line of its digest (`{"i", "do": "step N: its title", "step", "digest"}`) and a line of what instruments read
  (`lab/record.hpp`'s `record_readings`: each vessel's temperature, pH, pressure, conductivity and each substance's
  mass by phase, each with its resolution; the warnings' times). Its last line is the report's: each truth and answer
  read to its tolerance (a move within it leaves a student's verdict as it was), each choice's truth to 1.
- **Held to it** (`golden_compare`): the same digests, line for line, is the same run (0). Otherwise the readings are
  compared line by line (`record_compare`): every one within its resolution of the record's is the outcome as it was
  (3, a pass); one beyond it is a change in behaviour (1), as is a record of other steps.
- **Files:** `bench/verify/ID.jsonl` and `ID.readings.jsonl`, for each experiment with a tutorial.
- **`chem_tool verify --record DIR | --check DIR`** (the strict run alone unless `--modes` is given): 0 every record
  the same digest for digest; 3 one moved with every reading within its resolution; 1 a reading beyond it, a record
  missing, or a run failed.
- **ctest `verify_golden.ID`**, one per experiment with a tutorial (read from `data/experiments.json` at configure):
  passes on 0 or 3. Each takes as long as its strict run, so the gate cache leaves them to the long tier (main's
  verification, `make gates`).
- **`make verify-check`** (all of them); **`make verify-record`** makes the records again in one pass (`chem_tool
  verify --record`, each held to the one kept first): one that moved beyond its resolution is kept until the user
  approved (`APPROVED=1`, `--approved`); an experiment with no record yet is recorded.
- **Merging:** `bench/verify/*.jsonl merge=keep` (ours kept; `tools/setup_git.sh` registers it). Held by readings, a
  record needs making again only where what a player reads moved, so the land does not replay the catalogue (the
  sessions' re-record does, at about a minute; the catalogue's strict runs are some twenty); the merged build's
  `verify_golden` entries judge it in main's verification.

## 4. Tests

- `lab_tests.verify`: the golden record's self-test: dilution recorded (a line a step, the report's last), held to
  itself (0), a digest changed with its readings (3), a reading moved two resolutions (1), a record a step longer (1);
  the person's and free runs record nothing.
- ctest `verify_golden.*` (72, one per experiment with a tutorial; the long tier).

## 5. The records made

- 72 experiments with a tutorial (the catalogue's 79 less its scenes), 144 files, 3.3 MB; the largest ammine's
  readings (437 KB: 111 gestures' steps, each with every vessel's substances).
- Taken after each step, they cost nothing a run notices (a digest and the readings a step; dilution's run is the same
  second with them); the user's fallback (fewer records) was not needed.
- **The checks** (`ctest -R verify_golden`, under `tools/qos.sh utility`, four at a time): all 72 pass, 840 s of wall
  clock, 2,860 s summed; 35 under 10 s each (the fast tier may take them, within its budget), the longest solubility
  461 s, ksp 280 s, alum 278 s, dumas and hardness 153 s.
- **Recording** is one pass (`--record` holds a kept record to the run first, keeping one that moved beyond its
  resolution until `--approved`): the first, with no records, played the catalogue twice before this.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 204.1 | The record in the strict run; `golden_compare`; `--record`, `--check`; the ctests, make targets, the merge driver | Done |
| 204.2 | The catalogue's records made; their cost; docs; gate; pre-land; sign-off | Done (main merged: Stages 205, 206); the user's sign-off next |

## Open

- **Packs** (EDITOR §2.6): a pack's records kept with it, and a game update re-verifying installed packs.
- **The other modes and the sweep's points** keep no record (the user's choice); a drift only at an unknown's extreme
  is found by the sweep's pass or fail alone.
