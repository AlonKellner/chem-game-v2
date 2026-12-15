# TDD 493: a train failed on its build leaves out the branch that brought the error (Stage 493)

Found from another session's question (Dense, 2026-12-14 22:00: can stage-474 be taken out of the train in flight?).
The user: "Approved, land and proceed". T-DEV. **In short:** no behaviour of the lab changes, and no record does. A
train that failed on its build (CI's build or Godot job), not its tests, has the branch that brought the compiler's
error left out at once; the rest make a train again. Before, it was halved.

## 1. What was found

- **Train 5123dd02b** carried six branches (465, 473, 474, 476, 481, 482) and failed on the Godot job's build:
  `../core/src/world.cpp:825:28: error: no member named 'fabs' in namespace 'std'` (stage-474: `std::fabs` with no
  `<cmath>`; the Godot job's build alone sees it). The conductor said "more failed than its entries (its build, the
  Godot suite, a shard): halved".
- **Halving costs rounds.** Six branches halve to three, then to one or two: some three more CI rounds (each 15 to 40
  minutes, 100 to 140 runner-minutes) before 474 is out, the five others waiting all the while.
- **Stage 337's culprit search** covers a train failed on its entries alone: it runs them on each merge here. A build
  that failed was never searched.
- **A compiler's error names its file and line.** In this train two branches changed `world.cpp` (474 and 482); the
  lines in error were written by 474's commits.

## 2. The design

- **`train.build_culprit`**, before Stage 337's search, in either lane (nothing is built here):
  - CI's failures of the train's run (`ci.run_failures`, kept once read); a run failed on its entries alone is left to
    Stage 337;
  - **`build_logs`**: the logs of its failed build and Godot jobs (at most 3), `gh run view --job --log-failed`;
  - **`compile_errors`**: the source files its errors name (`path:line[:col]: [fatal ]error:`), a path as the compiler
    wrote it (absolute, or relative to its build folder); **`named`** matches it to a repository file by its tail;
  - each carried branch's merge (`prefixes`), the files it changed (the merge before it to its own);
  - **one branch changed them:** the culprit. **More than one:** `blame_branches`, `git blame` of each line in error at
    the train's tip, each line's commit brought by one branch's merge (its second parent, not main); one branch for
    every line: the culprit. **Else** (none, a header another changed, a link's error that names no file): halved.
- **The culprit** is left out as Stage 337's is: out of the queue, told why (the files, the log kept as
  `land/train.build.<tip>.log`), the rest made a train again at once.

## 3. What was checked

- `tools/train.py --self-test` (`self_test_493`):
  - errors read from a Godot job's log, a relative and an absolute path; warnings and a link's error not;
  - a path matched by its tail, not by a longer or a sibling name;
  - one branch changed the file: it; two: blame's answer, or halved where blame gives none;
  - no error naming a file: halved; failed on its entries alone: left to Stage 337;
  - `build_logs`: only the failed build and Godot jobs' logs, by their ids.
- **The real train**, 5123dd02b on main's f8b207ff9, with its Godot job's log: `world.cpp` changed by stage-474 and
  stage-482; its lines 825 and 826 blamed to stage-474's commits: **stage-474**, the branch Dense found by hand.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Found: a build's failure halved | done |
| 2 | `build_culprit`, `build_logs`, `compile_errors`, `named`, `blame_branches` | done |
| 3 | Self-test; the real train | done |
| 4 | Docs | done |
