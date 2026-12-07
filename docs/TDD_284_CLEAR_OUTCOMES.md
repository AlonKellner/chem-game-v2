# TDD 284: outcomes that cannot be misread (the parallel sessions' dev pains, part 2)

The user (2026-12-07): "investigate if there are any other dev pains left you could solve to make the work of parallel
agent sessions more efficient and smooth"; approved with Stage 283 first. This stage takes what the sessions read
wrong, or learned late, from the tools' own output.

## 1. What the sessions reported

| session | what | cost |
|---|---|---|
| cd (264) | `make pre-land > log; echo $?` in the background: the task's "exit code 0" was the echo's; CI's full gate had failed (`lab_tests.experiments_e.1`); the branch merged on | a CI run (22 min) and 15 min chasing the wrong cause |
| 55 (256) | a remote ASan run's shards 2 and 3 failed at 18 min; `gh run view --job --log` said "still in progress" until the last shard ended | about 10 min |
| 55 (256) | `make verify-record` said per experiment only "within resolution" or "approved": a script of its own over the readings to fill the TDD's table | about 25 min |
| 55 (256) | the goldens step failed on a re-record not staged, meant | a gate (5 min) |
| 55, 0a | `make check TC=`/`LTC=` with a comma in the filter matched nothing (doctest splits at commas) and passed | a few minutes, twice each |

## 2. The change

- **The pre-land's last line** (`tools/land.py` `verdict_line`): `PRE-LAND OK: stage-N at <merge>: the local fast
  tier ok, CI's full gate ok (<run>)` or `PRE-LAND FAILED: stage-N (<result>): <what failed>`: the failed ctest
  entries from the local tier's log (`failed_entries`), the run of a failed CI gate, the files of a conflict, the
  readings moved. A refresh's (in the background) prints none.
- **A failed pre-land said at every make** (`tools/train.py` `pre_banner`, Stage 277's banner): `!! PRE-LAND FAILED:
  ... at HH:MM: fix it on the branch, then make pre-land`, while the branch stands at the tip it tested and the
  branch is not on its way in a train; not after three days.
- **A failed shard's log at once** (`tools/remote.py` `early_logs`): while a remote run goes on, each job that failed
  has its log fetched as soon as it ends (GitHub serves a finished job's log while its run is still going;
  `gh api --allow-escape-sequences .../jobs/ID/logs`), into the run's `wip/remote/<run>/early/`, and its failed
  entries said (`failed_in`).
- **`make verify-record` names what moved**: a record re-made within its readings' resolutions, or approved, prints
  its table (each reading moved and by how much of its resolution, `lab::record_table`), as a refused one did.
- **The goldens step's hint**: `bench/` changed and not staged: a re-record meant is `git add bench`.
- **A doctest filter that matches nothing fails** (`tools/doctest_run.sh` under `make check TC=/LTC=/LSF=`): "no test
  case matched the filter: doctest splits -tc and -sf at commas; write a comma as ?".

## 3. Verification

- `tools/land.py self-test`: `failed_entries` on ctest's summary; `verdict_line` OK only for a pass, a failure naming
  what failed (ctest `land_self_test`).
- `tools/train.py --self-test`: the banner says a failed local tier or CI gate while the branch stands at its tested
  tip; not a passed, a running, or a moved one (ctest `train_self_test`).
- `tools/remote.py --self-test`: `failed_in` on a shard's log with the runner's timestamps; checked on a real failed
  shard's log (run 47800672273: `lab_tests.demo_record.1`, `lab.14.*`, `optics.11.*`, `record.1`).
- `tools/doctest_run.sh`: a filter with a comma, 0 cases, exit 1 with the hint; a filter that matches, its own exit.

## What was done

| phase | what | state |
|---|---|---|
| 1 | the pre-land's verdict line; its banner | done |
| 2 | early logs of failed shards | done |
| 3 | verify-record's table; the goldens hint | done |
| 4 | doctest filters matching nothing fail | done |
