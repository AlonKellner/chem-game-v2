# TDD 415: a runner's failure costs a job, not a train (Stage 415)

The roadmap's T-DEV track. The user asked for twofold gains on the stage's landing path that keep every test and do
not lengthen main's red (2026-12-12: "Approved, proceed"). This stage changes:

- how the train acts on a CI run that failed on its runners;
- how a Linux runner gets its packages.

Every digest, record and session is as it was.

## 1. What was found

In the 48 hours to 12-12 10:47, 7 of about 25 trains failed. Three failures were the branches':

- 369's shimmer;
- 386's `model_knobs.3`, twice;
- 404's `shares_drift`.

Four were the runners'. A shard's setup-linux exited 100 (apt's mirror) before any test ran:

| Train | Carried | CI | What followed |
|---|---|---|---|
| b3f5002dc | 377 | 14 min, 86 runner-min (shards 5, 7: apt) | a new train, bedbf5e4c |
| bedbf5e4c | 377 | 18 min, 112 runner-min (shard 8: apt) | 377 **out of the queue**, queued again by hand |
| e68c011e6 | 387 | 26 min, 108 runner-min (shard 0: apt) | a new train, 0ca706773, with 402 (26 min) |
| 1752cbe45 | 405 | 21 min, 106 runner-min (shard 1: apt, after 406's retries) | a new train, a9d268a0f, with 404 |

Two faults lay behind this.

- **The re-run was thrown away.** A train of one whose run failed had its failed jobs re-run (`rerun_failed`), and
  `settle` returned. The branch was still queued, so the conductor made the same train again: a new merge commit,
  pushed to `land/train`.
  - `preland.yml`'s concurrency (`cancel-in-progress`) cancelled the re-run. Every one of the four runs' second
    attempts shows its shards "cancelled" at "Set up job".
  - The new train then ran every entry again, 1,500 to 2,300 of them.
  - A train of two or more was halved instead: its culprit search found no entry to look for.
- **Every job asked the mirror.** Each of a train's 12 shards ran `apt-get update` and `install` (Stage 406: three
  tries, 15 s apart). Once the mirror was down for longer than that, a shard was lost. FPS's remote run lost a
  shard to the mirror's 403 the same way (12-12).

A third waste was found on the way: a map that was never fetched.

- **What happened.** impact.yml ran on 12-12 at 02:31. Main had been mapped already, so its decide step made no map
  and the run ended a success with no artifacts.
- **The effect.** `tools/impact.py fetch` takes the newest successful run. It found no map and said so ("the map not
  fetched (run 48919660408's artifacts)"), so every gate on the runners since then keyed every entry by its binary.
  407's train ran 2,313 entries of 2,476; with the map, the trains of 12-10 that touched the lab ran 1,500 to
  2,100.

## 2. The design

- **What counts as the runners' failure** (`tools/ci.py`: `SETUP_STEPS`, `run_failures`' `infra`). All three must
  hold:
  - no entry failed;
  - every job that failed did so in a step that makes its runner ready: "Set up job", checkout, setup-linux,
    merge-main, a cache's restore, an artifact's download;
  - the shards that left no results are at most those that failed so.

  A build's failure, a kit that would not unpack, a shard lost past its setup and any failed entry are not
  `infra`.
- **The train re-runs and waits** (`tools/train.py`: `infra_failed`, `rerun_wait`, `RERUNS`).
  - When the run failed on its runners alone, the train runs `gh run rerun RUN --failed` on the same run and waits
    for its verdict there. Until the re-run shows as under way, the old attempt's "failed" is not taken as the
    verdict (at most `RERUN_LEAVE_S`, 180 s).
  - The train then settles on the new verdict, whatever it carries: landed, or failed as before (halved, or the
    culprit out).
  - Only once a train: a second failure is acted on as any failure is.
  - The first attempt's failures, kept by `run_failures`, are dropped, so the culprit search reads the re-run's.
- **A test's failure is not re-run.** A train of one that failed on an entry leaves the queue at once. Its shards
  already ran each failed entry once more (Stage 346, `GATE_RETRY`), and 386's re-run failed the same entry again.
- **The packages' files are kept** (`tools/ci/apt_install.sh`: `APT_DEBS`; setup-linux).
  - setup-linux restores a directory of `.deb` files from GitHub's cache. The key is the runner's image
    (`ImageOS`, `ImageVersion`) and a hash of the package list. Where the directory's `packages` names this list,
    the files are installed with `dpkg -i` and no mirror is asked.
  - Otherwise apt installs from the mirror (Stage 406's tries), downloading into the directory
    (`Dir::Cache::archives`), and writes `packages`. The job then saves the cache.
  - A dpkg that fails falls back to the mirror.
  - GitHub's cache is per branch, with main's readable by every branch: main's runs keep the files for everyone.
    A new image asks the mirror once a branch.

- **The newest map, not the newest run** (`tools/impact.py`'s `fetch`, `FETCH_RUNS`). The fetch looks through
  impact.yml's 5 newest successful runs and takes the newest that holds a map. One already taken stops the search;
  a run with no artifact, or none with a map, is passed over and named.

## 3. Tests

- `tools/ci.py --self-test` (ctest `ci_self_test`), `infra`:
  - true where a shard failed in setup-linux, or at "Set up job";
  - false for a build's failure, a failed entry beside a setup failure, a kit's unpacking, a shard lost after its
    setup, and a run with no failure at all.
- `tools/train.py --self-test` (ctest `train_self_test`), `self_test_415`:
  - `rerun_wait` takes the old attempt's "failed" only past its leave;
  - a tip is re-run only once; a refused re-run is no re-run;
  - `settle` on a train of two that failed on its runners re-runs once and settles on the second verdict (here
    halved), where before it would halve at once;
  - a test's failure is not re-run, and a train of one leaves the queue;
  - a local tier's failure is never the runners'.

  With `settle`'s check taken out, the test fails.
- `tools/ci/apt_install.sh --self-test` (ctest `apt_install_self_test`), with a fake apt and dpkg:
  - the first job asks the mirror and keeps the image's missing packages' files;
  - the next installs them with the mirror down;
  - other packages than those kept ask the mirror;
  - a failed install names no packages;
  - a failed dpkg asks the mirror;
  - an image with every package installs nothing.
- `tools/test_impact.py` (ctest `impact_keys`): the fetch goes past two newer runs that hold no map to the
  one that does, and with no run holding a map it fails, said.
- **On GitHub's runners** (415's own train, run 48967705354, on `land/train-tools`, a scope with no files kept yet):
  - its build job found no files, asked the mirror and saved them (`debs-ubuntu26-20261129.15.1-...`);
  - its Godot job, at the same moment, also asked the mirror, and its save was refused ("another job may be
    creating this cache"), a warning only;
  - its shard, after the build, installed them: "apt_install: from ~/.cache/chem-game-v2/debs: 10 packages' files,
    no mirror asked".

## 4. Phases

| Phase | What | State |
|---|---|---|
| 415.1 | `infra`, the train's re-run and wait, a test's failure not re-run; the kept packages; the map's fetch | done |
| 415.2 | on the runners: the build keeps the files, the shards install them without the mirror | done: 415's train (run 48967705354) |
| 415.3 | after the land: a runner's failure re-runs a job, and no train is made again for one | after the land |

## 5. What was measured and dropped

The user's twofold target had two further stages proposed beside this one. Both were measured, and the user
dropped them (2026-12-12).

- **The train's build reused after its land.** Since Stage 392 (a train's compiler cache) 15 of the 24 trains since
  12-10 08:00 built in 1 to 3 minutes. The longer builds were stages that recompiled the kernel (386: 18 minutes),
  plus one cold build in the tooling lane (414's: 12 minutes; its branch scope reads no game train's cache). Main's
  rebuild after a land (8 to 13 minutes) is past the stage's landing path.
- **Entries matched to a change by the lines they run, not by file.** The 12-11 cover (impact.yml's `cover-*`: each
  entry's executed lines) was compared against 13 game stages' diffs (362 to 405).
  - Matched by file (today's key), the stages re-ran 23,534 entries.
  - Matched by executed line alone, they would have re-run 12,972: 0.55. That is a ceiling, and unsound: a changed
    declaration, constant or type runs no line, and a sound key re-runs its file's entries (with that fallback,
    23,534 again).
  - Game stages change the shared kernel, which nearly every entry runs: selection cannot halve a train.

