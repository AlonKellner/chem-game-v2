# TDD 361: the dev cycle's KPI, hours wasted per landed stage (Stage 361)

The user, 2026-12-09: "Please create a script or some rigoruous method of measuring the efficiency/waste of the dev
cycle. Your goal is to optimize for that measurment, that's KPI."

**In short:** tooling only. Every digest, record and session stays as it was.

## 1. The measure

`tools/dev_kpi.py` (`make kpi`; `make kpi-trend` its history) over a window, the last 72 hours by default:

    KPI = (DELAY + CI + LOCAL) / the stages landed in the window        hours; lower is better

- **DELAY:** for each stage landed in the window:
  - Its wait runs from its branch's first queuing (`land/queue.log`) to its land (the train's log, "landed ...").
  - Less its **floor:** the tests' own minutes on the slowest shard of the train that landed it (CI's jobs, Stage
    348's `run_cost`, its shards' step "run"). That is what the suite needs, given its shards. The build, the
    runners' waits, the shards' setting up and everything before CI is above the floor.
  - What is above the floor is broken down:
    - **left out:** out of the queue until it was queued again, by the train's reason (conflict, records, build,
      version) or "by hand";
    - **failed trains:** time it rode trains that failed, from each one's making to its verdict;
    - **the train that landed it:** its making (merges, records, the estimate: from the train's line to its push),
      its CI beyond the floor (the build, the runners' waits, the shards' setting up, the slowest shard past the
      floor), its landing (the verdict to the push to main);
    - **the queue:** the rest (waiting for a train ahead to finish).
- **CI:** runner-hours whose result bought nothing:
  - cancelled runs;
  - superseded runs (`tools/ci.py`'s `classify`, Stage 298: a passed gate on a merge that never landed);
  - trains' runs that failed (their every shard is run again on the next train).
  - Whatever a run cost when it was used (a branch's gate, the landing train) is not waste here. Its share shows in
    DELAY through the floor.
- **LOCAL:** hours this machine's runs waited for its slots (`tools/slots.py`'s history). The train's own waits are
  left out, since they are already in DELAY.

**Why one sum:** each part is an hour of something lost: a stage not yet on main, a runner busy for nothing, a
session waiting on this machine. The user weighs the two that matter most alike ("prioritize reducing CI resource usage
waste and not just merge speed, both are important"), so the parts count alike and are always said apart too.

**What it leaves out**, said so it is not mistaken for all the waste:
- a session's own time on bookkeeping (merging main by hand, records made again by hand): not logged as time;
- a failed run on a branch or a `remote` run that failed for the tooling's sake, not the code's: it is counted as
  used (a failure is usually what a gate is for, and the logs do not tell the two apart);
- main red after a land (its verification; counted since Stage 368, `docs/TDD_368_MAIN_RED.md`), and the sessions'
  waits for the user.

**Its records:** `make kpi` appends each measure to `~/Library/Caches/chem-game-v2/kpi/history.jsonl` (the KPI, its
three parts, DELAY's parts in hours). A stage that claims to cut waste measures it before and after.

## 2. The baseline (2026-12-09)

Over the 44 hours the logs cover (12-07 16:27 to 12-09 12:34, recorded; `make kpi` asked for 72, the window is clamped to
what both the train's log and the queue's log hold, so no run or wait is counted for a stage that cannot be measured):

**2.42 hours wasted per landed stage** (51 landed): delay 1.51 + CI 0.42 + local 0.49.

| Part | Hours | A stage |
|---|---|---|
| Delay: from queued to landed | 84.4 | 1.65 |
| of it the floor (the tests' own time) | 7.6 | 0.15 |
| **Delay above the floor** | **76.8** | **1.51** |
| queue (waiting for a train ahead) | 28.0 | 0.55 |
| left out by hand (288: pulled back for a Linux-only hang, 16.7 h) | 17.5 | 0.34 |
| the landing train's CI beyond the floor (build, runner waits, setting up) | 16.2 | 0.32 |
| left out for a conflict (265: 7.0 h) | 7.2 | 0.14 |
| failed trains | 5.1 | 0.10 |
| left out for its version (336: 1.5 h) | 1.6 | 0.03 |
| the landing train's making | 1.2 | 0.02 |
| **CI that bought nothing** (of 442.7 runner-h) | **21.6** | **0.42** |
| superseded (passed, never landed) | 8.3 | |
| cancelled | 7.6 | |
| failed trains | 5.7 | |
| **Local: waits for this machine's slots** (58 runs refused after a wait) | **24.8** | **0.49** |
| the GPU (windowed runs, pictures) | 13.0 | |
| builds | 6.3 | |
| gates, tests | 4.4 | |

CI's whole cost, used or not, was 442.7 runner-hours: 8.7 a landed stage (the commit gates 113, main's verification
102, the trains 93, `remote` 73, main 53). It is said beside the KPI, not in it: what a run is used for is not waste
by this measure's rule, and a cut there is a choice of what to check, for the user.

**Two errors the measuring found in what was measured before:**
- `tools/ci.py`'s `classify` (Stage 298) judged a stacked train's run (`land/train2`, Stage 309) as a branch's
  pre-land: a passed one was "superseded" by the next train2 run though it landed. Three landed trains were counted
  as waste (e146f8bdb, b1f87daad, b2cfaaaf7). Fixed; `ci.py usage` was wrong the same way.
- A 72-hour window reached back before the land queue's log: the CI and waits of those hours (the old per-branch
  pre-lands, 81 runner-hours "superseded") were counted against stages it could not measure, 4.38 instead of 2.42.
  The window is now clamped to what the logs cover, and says so.

## 3. Also in this stage

- **`tools/remote.py`'s item directories** (Chem, 2026-12-09: "about 2 h of runner rounds"). An item with a ':'
  (`corpus.py`'s `session:demo`) named its `$OUT` with the colon. `actions/upload-artifact` refused it, and the whole
  shard showed as "died before it ran", every other item's files lost with it. `out_name` now maps what the upload
  refuses (`" : < > | * ?`, CR, LF, `\`, `/`) to `_`, with the item's hash where the name changed.

- **`tools/ci.py`'s `classify`:** a stacked train's run (`land/train2`) is a train's (above).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 361.1 | `tools/dev_kpi.py`: the logs read, DELAY by part, CI's waste, LOCAL; `make kpi`, `kpi-trend`; ctest `dev_kpi_self_test` | built |
| 361.2 | The baseline measured and recorded; the window clamped to the logs' cover | built (§2) |
| 361.3 | `remote.py`'s `out_name`; `ci.py`'s `classify` for `land/train2` | built |
| 361.4 | The user's sign-off | |

## 5. Tests

- ctest `dev_kpi_self_test`, on a synthetic train log, queue log, runs and slot history:
  - the train log's lines (made, verdict with its run, landed, left out), a date past now being last year's;
  - a stage that rode a failed train: its wait, floor and failed part;
  - a stage left out for a conflict and queued again: its left-out time;
  - a branch not landed: not counted;
  - CI's waste: cancelled, superseded and a failed train counted, a used run not;
  - the local waits: the train's left out, a window's edge, a refused run counted;
  - the KPI's sum; no stage landed, no KPI;
  - the logs' cover: the later of the train log's first line and the queue's first change.
- ctest `ci_self_test`: a stacked train's runs (`land/train2`): the landed one used, the one stacked on a train that
  did not land superseded.
- ctest `remote_self_test`: `session:demo` named without its colon, apart from `session_demo`; no slash.

## 6. Open

- The KPI is measured, not yet held: no gate fails on it. Each stage that claims to cut waste brings its before and
  after.
- Main red was left out: Stage 368 (`docs/TDD_368_MAIN_RED.md`) adds it, RED, as the KPI's fourth part.
