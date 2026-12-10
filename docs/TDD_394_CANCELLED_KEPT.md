# TDD 394: a cancelled gate keeps what its finished shards passed (Stage 394)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): CI's waste (runs cancelled). This stage
changes only the tools. Every digest, record and session is as it was.

## 1. What was found

A gate's passes reach the gate state only through its `verdict` job (gate.yml: `merge-state`, then the state saved
to the Actions cache and as an artifact). The verdict does not run in a cancelled run (`!cancelled()`, Stage 209: a
newer push replaced it, so no verdict rather than a failure). The shards a cancelled run had finished uploaded their
results, but nothing merged them, so the next run on that ref ran those entries again.

Since 12-08, the jobs of cancelled runs, by workflow, in runner-minutes:

| Workflow | Runs | Shards finished (passed) | Shards cut | Builds | Godot |
|---|---|---|---|---|---|
| preland.yml (trains, pre-lands) | 12 | 194 | 172 | 119 | 86 |
| main.yml | 7 | 292 | 120 | 174 | 122 |
| remote.yml | 2 | — | 125 | 13 | — |
| stage.yml (branch gates) | 50 | 0 | 0 | 0 | 0 |

- **Branch gates cost nothing here.** They are cancelled while they wait (Stage 192's debounce), before any job
  starts.
- **Trains' and main's runs are the waste.** 486 runner-minutes of shards had finished and passed, and their passes
  were never kept.

## 2. The design

- **`gate.yml`'s `kept` job** runs only in a cancelled run whose build passed (`cancelled() &&
  needs.build-linux.result == 'success'`). It is not a verdict and names no check. It:
  - restores the gate state as the verdict does;
  - downloads the shards' results that exist;
  - merges them (`gate_cache.py merge-state`, with no plan: a shard that never finished is no failure, its entries
    simply not passed);
  - saves the state to the Actions cache (the same key as a verdict's) and as the run's `gate-state-<tree>-<level>`
    artifact.
- **The next run on the same ref** restores the newest cache of its family: main's next gate, the next train on the
  same `land/train*` ref, a branch's next gate.
- **`tools/ci.py`'s `train_states`** (Stage 298: a land's gate from the newest trains' states) reads cancelled train
  runs as well as passed ones. A train on another train ref (the stacked `land/train2`, whose cache scope is its own)
  then takes them too. Runs are de-duplicated by id.
- **Soundness.** A pass is a pass of its key, whether its run was cancelled later or not. Only entries that
  finished and passed are recorded; what failed or never ran is not.

## 3. Tests (`tools/ci.py --self-test`, ctest `ci_self_test`)

- `train_states` takes a cancelled train's state, the newest, before a passed one.
- The workflow job is read back from the YAML: its condition, its steps.

The live check is the next cancelled train or main run: its `kept` job, then the next run's plan with the kept
entries unchanged.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 394.1 | gate.yml's `kept`; `train_states` over cancelled trains | done |
| 394.2 | after the land: a cancelled run's `kept`, the next run skipping its passes | after the land |
