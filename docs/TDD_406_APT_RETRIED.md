# TDD 406: a Linux runner's packages installed again where its mirror's index is empty (Stage 406)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): CI's minutes beyond the floor. This stage
changes only how CI's Linux jobs install their packages. Every digest, record and session is as it was.

## 1. What was found

Three Linux jobs failed on 2026-12-10 before running anything. Each time, `apt-get update` exited 0, but the index it
left was empty: every package asked for was "Unable to locate", even `ninja-build`, and the install exited 100.

- **Main's sanitizer shard at 010cd2115:** "Unable to locate package ninja-build". Its jobs were re-run.
- **Stage 399's remote check** (run 48584388023, shard 0): "Unable to locate package libc++abi-21-dev". The failed
  job was re-run and passed.
- **Main's verification at 0ca706773** (run 48590824494, shard 3): every one of the six packages.
  `make` printed `!! main's verification failed` on every session's next run until the re-run.

Each one cost:
- a runner's setup;
- a re-run of the failed jobs, which waits for a person to read the log and re-run it;
- on main, a red banner for every session in the meantime.

## 2. The design

- **`tools/ci/apt_install.sh [--no-update] PACKAGE...`** makes up to three tries (`APT_TRIES`), 15 s apart
  (`APT_WAIT_S`). Each try runs `apt-get update` (apt's own fetch retries on, `Acquire::Retries=3`), then
  `apt-get install`. After a failed try it clears the index's lists, so the next try reads them afresh. The last
  failure's exit is kept.
- **`--no-update`:** for a job whose index setup-linux has read already (impact.yml's llvm). The first try installs
  from it; a further try reads it again.
- **The three installs go through it:**
  - `actions/setup-linux` (every Linux build and shard);
  - `determinism.yml`;
  - `impact.yml`'s llvm.
- **Untouched:** the macOS jobs (brew), and the runners' images.
- **Note:** setup-linux is in the kit's key (Stage 384), so the first build after the land builds its kit again.

## 3. Tests

- **ctest `apt_install_self_test`** plays a fake apt-get whose `update` leaves an empty index a given number of
  times:
  - a sound mirror reads the index once;
  - an empty index once, or twice, installs on the second or third try;
  - an empty index on every try fails with apt's exit (100);
  - `--no-update` with the job's index already read installs without an update, and without one it reads the index
    on its second try;
  - no package named exits 2.

  With `APT_TRIES=1` the self-test fails: it holds the retries.
- **The workflows parse** (YAML), and the branch's own CI runs install through the script on a runner.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 406.1 | `tools/ci/apt_install.sh`, its self-test, the three installs through it | done |
| 406.2 | after the land: a runner's log with "installed on try 2" where a mirror failed | after the land |
