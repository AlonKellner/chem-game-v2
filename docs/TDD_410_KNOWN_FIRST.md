# TDD 410: a branch's commit gate runs its known failures first (Stage 410)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361): CI's runner-hours. This stage changes only how a branch's
commit gate on CI starts. Every digest, record and session is as it was.

## 1. What was found

The branch commit gates (stage.yml) of the 24 h to 12-10 23:00: 164 runs, 65.2 Linux runner-hours, the largest of
CI's workflows. By the commit each gated:

| Commit | Runs gated | Runner-h | Failed | Runner-h failed |
|---|---|---|---|---|
| code | 56 | 38.9 | 23 | 18.3 |
| main merged | 17 | 13.2 | 7 | 6.1 |
| a subject naming docs | 11 | 7.6 | 5 | 4.0 |
| a sign-off | 8 | 5.1 | 3 | 2.5 |

The 64 runs Stage 275/364 skips (versions, sign-offs, documents over a gate that passed) took 0.1 runner-h. What the
stage was asked to measure was small: documents alone are skipped already, and a sign-off is gated only where the
gate before it failed.

**The failures held the most.** 38 gated runs failed (30.9 runner-h):
- 8 on the runner's setup (4.3 runner-h; the mirror's empty index, Stage 406);
- 30 on entries (26.6 runner-h).

Of the 33 runs that failed on entries, 23 came right after a run of the same branch that had failed on entries
(19.6 runner-h), and 22 of those failed again on an entry the run before had failed on. A branch being fixed pushes
often (small commits, as the workflow asks), and each push ran every shard to learn again what its known failures
had already said.

## 2. The design

- **`tools/ci.py branch-failures BRANCH [TREE]`** (`branch_failures`) finds the branch's newest finished stage.yml run
  that gave a verdict (runs skipped, cancelled, or without a verdict job are passed over) and returns:
  - nothing, where that verdict passed, or where it failed on more than entries (a runner's setup, the build, the
    self-tests in a train's shape, a shard that left no results);
  - else the entries it failed on (`run_failures`), 30 at most, as a ctest regex.
- **gate.yml's build job, a branch's commit gate (core):** after the kit and the self-tests, the step "the branch's
  known failures first" runs those entries (`ctest -R`, three at once, 900 s each at most; ctest brings in their
  fixtures).
  - If one fails, the build job fails: no shard starts, and the verdict fails, its summary naming them.
  - If they pass, the shards run as before (those entries again among them: a few seconds).
- **What it costs a branch:** while its known failures still fail, the run says nothing of its other entries. The
  run before said them; a push that fixes the known ones runs every shard.
- **Untouched:** trains, main's gates and verification, remote runs. The Godot job runs beside the build as before.

## 3. Tests

- `ci.py --self-test` (`branch_failures`):
  - the newest verdict's entries, sorted; a cancelled run and a run with no verdict passed over;
  - the run's own id left out;
  - a passed verdict since: none;
  - a failure on a runner's setup, or on no entry: none;
  - 40 failed entries: 30.
- **Live:**
  - `ci.py branch-failures stage-316`: "failed on 6 entries (run 48601258754)", their regex; ctest on main's build ran
    the five that exist (`pace_quota` was a pre-399 entry) in 12 s;
  - `stage-382`: none, its gate failed on the build job's self-tests;
  - `stage-405`, `stage-408`: none, passed.
- **The workflow parses** (YAML), and the branch's own commit gate runs the step (none: its last gate passed).
- **End to end, on a throwaway branch** (`stage-410-probe`, deleted after):
  - its first push failed at the self-tests in a train's shape (a broken `apt_install.sh`): "failed on more than
    entries", no known failures;
  - its second (`verify_golden.dilution` failing on purpose, through `check_pace --from`) ran every shard: red on
    that entry, 29 runner-minutes (run 48676792243);
  - its third, a document over the red gate, found "failed on 1 entries (run 48676792243)", ran
    `verify_golden.dilution` in the build job (1.1 s), failed it and stopped: no shard, the verdict red, 3
    runner-minutes (run 48679819131).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 410.1 | the measure (§1) | done |
| 410.2 | `branch-failures`, the step in gate.yml | done |
| 410.3 | after the land: branch gates stopped at their known failures, and the runner-hours of red gates, a week against §1's | after the land |
