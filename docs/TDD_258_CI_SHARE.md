# TDD 258: the sanitizers' CI share written where `.ci` is not yet

Main's verification failed at 16d48c9b0 (Stage 251's land; `main.yml`, run 47686793695): both of `main (asan)`'s
build jobs (`build-linux`, `macos`) died in their `plan` step, and the verdict found no plan to download.

## 1. What was found

- `tools/remote.py share OS BUILD .ci/share.txt` (Stage 224) opened `.ci/share.txt` for writing without making `.ci`.
- `.ci` exists on a runner only once something is put in it before that step: in `gate.yml` the first is
  `actions/cache/restore` of `.ci/gate-state` (and the `state-run` artifact, when given). A restore that finds no
  entry (none saved yet for that tree and level, or evicted from the repository's cache) leaves no directory, and the
  write fails: `FileNotFoundError: [Errno 2] No such file or directory: '.ci/share.txt'`. The release tree's jobs had
  their entries; the sanitizers' did not at that run.
- Nothing of the game's: tooling alone. No digest, record or session is read or moved.

## 2. The change

- `write_share(out, share)`: the share as `gate_cache.py`'s `--regex @OUT`, its directory made first. `gate_share`
  writes through it.
- `remote.py --self-test` (ctest `remote_self_test`): a share written into a temporary directory's `.ci/share.txt`,
  `.ci` not there; read back as the regex, and an empty share as `^$`. Without the directory made, the self-test
  fails with the runner's error.

## 3. What was measured

| Check | Result |
|---|---|
| `remote.py --self-test` | ok; with the `makedirs` taken out, `FileNotFoundError ... .ci/share.txt` as on the runners |
| CI's full gate on the pre-land's merge (fab8eb46a) | ok, 19.5 min |
| main's verification before the land (5c4c0698a, Stage 254's land) | the same failure: both `main (asan)` jobs, `.ci/share.txt` |
| main's verification after the land | (main.yml on the land's commit) |

## What was done

| Phase | Work | State |
|-------|------|-------|
| 258.1 | The cause from the run's log; `write_share`; the self-test; docs | done |
| 258.2 | The commit gate; the pre-land; the land; main's verification green | done: signed off by the user, 2026-12-06 |
