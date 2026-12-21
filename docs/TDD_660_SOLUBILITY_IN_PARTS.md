# TDD 660: solubility's golden record played in parts (Stage 660)

The inbox, on the user's behalf (2026-12-21, question 102): "the flaky verify_golden.solubility: it flaked at 20:20
yesterday and 10:32 today on the train. Find why a golden check varies run to run ... and fix it, or give it a hold
with a reason." Nothing in the game changes: no digest, no reading, no record but the new points.

## 1. Why it flaked

It never varied. Each of the three flakes the train logged was the same thing: the entry cut at its time limit, 900 s
(`tools/gate_cache.py`, `LIMIT_MAX_S`), and passed when run once more alone.

| Train | CI run | First run | Run once more, alone |
|---|---|---|---|
| 284a4d538 (12-20 02:16) | 50566174202 | timeout, 900 s | passed, 612 s |
| 5b3f21bd3 (12-20 20:20) | 50669099754 | timeout, 900 s | passed, 652 s |
| f87410d5f (12-21 10:32) | 50771776660 | timeout, 900 s | passed, 802 s |

`verify_golden.solubility` is one entry: the strict play of the whole experiment (6,267 s of the screen's clock at a
person's pace, data/times.json), held to its golden record, with its pace and its time. Alone on a runner it takes 10 to
13 minutes; beside the shard's others (three jobs to a runner, shard 3 the slowest, 25 to 30 minutes) it passes 15.
The limit is the most any entry is given, so its cost raised it no further.

## 2. The way: Stage 299's parts

An experiment named in `bench/verify/parts.json` has its strict run split at points its record's run stood at
(`bench/verify/ID.points.jsonl`, N − 1 of them, splitting its CPU evenly), each part an entry of its own
(`verify_golden.ID.K`, from point K − 1 to point K) beside its person run (`verify_golden.ID.person`); its pace in as
many parts (`data/pace.json`, `make pace-parts`). Alum has been so since Stage 299 (4 parts). Solubility now is too, in
3: each part under 3 minutes on a runner, a fifth of the limit (§3).

Nothing else is new: the land, the train and the merge drivers already hold any experiment's points (their self-tests
use `ksp: 2`); a record made again makes its points again (Stage 462).

## 3. Measured

The points: two, at the CPU's shares 0.333 and 0.667, both in a wait (`make verify-record`'s way, solubility alone:
9.2 min here, its record's two runs); the golden record and its readings byte for byte as they were. Pace's parts:
2,454, 2,173 and 2,484 steps (the whole's 7,173).

| Entry | This Mac (4 at once) | A runner (3 at once, run 50790461309) |
|---|---|---|
| `verify_golden.solubility` (before) | | 612 to 802 s alone; cut at 900 s beside a shard's others |
| `verify_golden.solubility.0` | 167 s | 170 s |
| `verify_golden.solubility.1` | 157 s | 106 s |
| `verify_golden.solubility.2` | 164 s | 168 s |
| `verify_golden.solubility.person` | 363 s | 286 s |

The longest, the person run, is under a third of the limit: nothing need go to `tools/ci/main_only.txt`.

## 4. Phases

| Phase | What | State |
|---|---|---|
| A | The cause: the three flakes read, each a cut at 900 s | done |
| B | `parts.json`: solubility 3; its points and its pace parts recorded; the golden record and every reading as they were | done |
| C | The entries timed on the runners; signed off by the inbox, on the user's behalf (request 103) | done |
