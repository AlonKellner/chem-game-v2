# TDD 346: a flake does not fail a train, and a stuck entry does not hold one (Stage 346)

C of the mechanisms the user was offered after Stage 337 ("retry once to tell flakes from regressions"), with two of
the sharding fixes folded in (the user, 2026-12-08: "That shard seems to be making everything wait for it. What can
we do to improve the sharding such that there's less waste?" ... "fold 1 and 2 into 345"; 345 was taken by another
session's worktree, so this is 346). Stacked on Stage 337 (its `train.py`).

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. What was found (2026-12-08)

- **A flake fails a train and halves it.** Stage 337 finds a failed train's culprit by running its new failures here;
  a flake does not fail here, so the train is halved as before: a round of CI for nothing.
- **A stuck entry holds its shard for the job's limit.** The 333+337 train's shard 5 ran over 35 minutes while its
  eleven others ended in 5 to 9 (the plan gave each 321 s). No ctest entry had a time limit but a `verify_keys`'
  900 s, and a shard's job may run 120 minutes: a hung entry holds the train, and every stage behind it, for two
  hours, and fails unnamed. With the user's approval the run was cancelled at 00:05: GitHub kept no log of the
  step cancelled while it ran (the job's log never appeared in 25 minutes of asking), so which entry hung is not
  known. A limit of its own fails the entry named, its log kept.
- **A new entry is planned blind.** The shard held 333's new `lab_tests.view.8`, planned at 0.6 s: an entry with no
  times of its own is planned by its binary's median. Its own branch's commit gate had timed it, but a train's gate
  takes only its stages' pre-lands' passes (Stage 285), never their times, and the pre-land is optional (Stage 306).
- Over the day's twelve-shard trains, the slowest shard took 1.3 to 1.5 times the median: 15 to 35 runner-minutes a
  train idle on finished runners, about a quarter of the shards' time. Sizing the shards (3) and showing the slowest
  (4) are left for the measurement stage (Open).

## 2. The design

### C. A failed entry runs once more before it counts

- `gate_cache.execute`: where `GATE_RETRY=1`, the entries that failed (`RETRY_MOST`, 20, at most: more is a breakage,
  not a flake) are run again at once (`run_ctest`, one ctest run, its own junit). One that passes then is a flake:
  "!! flaky" in the log, in the results (`flaky`, and in `ok` for the run's verdict), never cached as passed (it runs
  again next time). The run passes where every failure was a flake.
- On: CI's release tree (`tools/ci/gate_env.sh`), the train's local gates (`fast_tier`, `full_here`). Off: the
  sanitizers' tree (a memory error that shows now and then, as 313's overflow did, is a bug, not a flake), and a
  person's `make gate`.
- `merge-state` keeps a shard's flake out of the cache too, and says it in the summary.
- The train (`settle`, `flakes_of`, `note_flakes`): each flake of its gates (its local results and CI's run:
  `ci.py failures` gives `flaky`) is said against the stage that last changed its test (`owner_of`: its file,
  `test_source`, read on main), in `train.log`, `land/flaky.jsonl` and `make land-status` (the last day's).

### 1. Each entry's own time limit

- `gate_cache.write_limits`: before a run, each entry's limit is written at the end of the tree's
  `CTestTestfile.cmake` (`set_tests_properties(... TIMEOUT n)` after a mark, made again each run; cmake's next
  configure writes the file anew), which ctest reads over the test's own properties. The limit is `LIMIT_FACTOR`
  (10) times the entry's planned seconds, 300 s at least and 900 s at most (`GATE_LIMIT_*`); an entry with no cost,
  the most; one with a TIMEOUT of its own keeps it.
- The seconds: a CI shard's plan's (`plan["cost"]`: by CI's median times, Stage 308); a local run's `plan_costs`.
- On (`GATE_LIMITS=1`): CI's gates, both trees; the train's local gates. A stuck entry now fails in 5 to 15 minutes,
  named (a timeout), and is run once more (C): Stage 337 then finds its branch.

### 2. A stage's new entries planned by their own times

- `ci.py train-states` also reads each stage's newest finished commit gate (`stage.yml` on `stage-N`, its
  `gate-state-<tree>-commit` artifact) for its entries' times alone (a commit-level pass is not a full gate's).
- `gate_cache.union_history`: another state's recent seconds (`costs/<kind>.history.json` beside its
  `gate_cache.json`) taken for each entry this one has none of; ours kept. `union` (the pre-lands' and trains'
  states) takes theirs too. The plan's medians then hold a new entry's own time, and it gets a shard to suit.

## 3. Tests

- `tools/test_gate_cache.py`: `limit_of` (ten times, the floor, the ceiling, none); `write_limits` (each asked for
  and defined, a TIMEOUT of its own kept, the block written again, not added to); `execute`'s retry (a flake passes,
  two failures fail, a flake beside a failure fails, no retry asked, more than `RETRY_MOST`), a flake never cached;
  `merge_state` with a shard's flake; `union_history` (a new entry's times taken, ours kept, the same again nothing).
- `tools/ci.py --self-test`: `train_states` reads a stage's newest finished commit gate for times (a cancelled one
  passed over).
- `tools/train.py --self-test`: `test_source`, `owner_of`, `flakes_of` (local and CI's; a local failure does not ask
  CI), `note_flakes` (the log and `flaky.jsonl`).
- ctest itself: a limit written by `write_limits` stops a `sleep 20` entry at 2 s as a timeout.
- On CI (the branch's commit gate, run 48202659530): no limit was written. The runners' cmake writes a test's name
  quoted (`add_test("name" ...)`), this Mac's in brackets (`add_test([=[name]=] ...)`), and the first `write_limits`
  read only brackets. It reads both now (a test of each), and on that run's own `CTestTestfile.cmake` it gives each
  asked-for entry its limit and leaves `verify_keys.demo` its own 900 s.

## Open

- 3: the shards are already as many as the work needs (Stage 192's `shards_needed`: about `GATE_SHARD_S`, 240 s, each,
  12 at most; a train's work fills the twelve). Whether fewer, fuller shards would waste less, and 4 (the slowest shard
  and its slowest entries in the verdict): after the measurement stage.
- A flake is said, not tracked to its fix: `land/flaky.jsonl` is what a later stage would read.
