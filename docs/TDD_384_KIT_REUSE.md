# TDD 384: a gate whose build CI made already takes its kit (Stage 384)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): a landed stage's delay, and CI's runner-hours.
This stage changes only the tools. Every digest, record and session is as it was.

## 1. What was found

- **The first train of the tooling lane** (Stage 375) was 2f4431219, carrying Stages 379 and 378. Its CI took 18
  minutes from start to verdict:
  | Part | Minutes |
  |---|---|
  | the build | 13 (15 runner-minutes) |
  | the Godot job | 4 |
  | one shard's tests | 0.5 |
  - The compiler cache had 156 hits of 423 (37 %). Main's cache is saved once every four hours, so the game stages
    landed since then (347, 376, 319) missed it.
  - Yet the tree it built was main's own, 877fe8aea's, exactly. The tooling lane holds only changes the build does not
    read. The train that landed 877fe8aea had already built that tree, and its kit (`kit-core-full`, 191 MB) was among
    that run's artifacts for three days.
- **A tooling branch's commit gate does the same.** Since Stage 372 it gates the branch merged with main, so its tree
  is main's too.
- **The Godot job's key read every workflow** (`HEAD:.github`), so a change to `remote.yml` (Stage 378) ran the suite
  again.

## 2. The design

- **A kit's key** (`tools/ci.py kit-key TREE`) is one hash over:
  - the tree's name;
  - the runner's image (`CHEM_CI_IMAGE`; a new image's compiler builds afresh);
  - git's object of every path the build reads, which is every top-level path but `KIT_FREE_TOP` (tools/, docs/,
    .github/, the prose files, `gates.sh`, `run_tests_parallel.sh`). A new top-level path counts as read.
  - Of `.github`, the build's own: `setup-linux` (the compiler), `gen-cache` (the flame fields) and `gate.yml` (cmake's
    flags).
  - The Makefile counts as read (`core-config`'s flags), and so do `bench/` and `data/` (CMake reads `parts.json`,
    `pace.json` and the embedded tables).
- **gate.yml's build job:**
  - **the kit's key**, from the tree checked out, a merge with main included;
  - **a kit of that key** (`kit-reuse`): the artifact `kit-key-TREE-KEY` names the runs that built it. The newest such
    run's kit (`kit-TREE-<level>`, the build's tree whatever the level) is downloaded and its `native/build-TREE`
    unpacked;
  - **with a kit:** no compiler cache restored, no flame fields, no build. The plan, the kit and the shards are as
    before, on the kit's binaries, the very bytes the earlier run tested;
  - **every run marks its kit** with its key (retention 3 days, as the kit's).
  - **Not reused:** where main's compiler cache is saved (`save-ccache`, which must hold main's objects), and in the
    weekly run without the result cache (`cache: false`).
- **The Godot job's key** reads `.github/actions` and `gate.yml`, the parts of `.github` its job runs.
- **The kit holds what the keys by reach read** (found live, 384.2): ninja's dependency log, `build.ninja`,
  `CMakeFiles/rules.ninja` and `compile_commands.json`, about 1 MB, appended after the kit's exclusions.
  - The first reuse (run 48439890577) took a kit without them. `impact.Deps` found no object's headers, so every key by
    reach moved: 1,505 entries ran where the run that built the kit ran 40 (2,181 unchanged against 791).
  - `ninja -t deps` from those five files alone gives each object's headers as the whole tree does. Only ninja's
    VALID/STALE marks differ, since the objects are not there, and `Deps` does not read them.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 384.1 | `kit_key`, `kit_reuse`, the self-test; gate.yml's steps; the Godot key | built |
| 384.2 | Live: the stage's own commit gate marks its kit (run 48435728832: built, 13 min); a tools-only push takes it (run 48439890577: the build job 1.2 min against 13.7, the Godot job skipped), but ran 1,505 entries: the kit without ninja's deps | done |
| 384.2b | The kit with ninja's deps (run 48441697944 marked it); a tools-only push takes it (run 48442162937: the build job 1.3 min, its plan the builder's, 38 entries to run and 2,183 unchanged on both) | done |
| 384.3 | The user's sign-off ("Approved, land and proceed", 2026-12-10) | done |

## 4. Tests

- `tools/ci.py --self-test` (ctest `ci_self_test`), `self_test_384`:
  - the key moves with `native`, `data`, the Makefile, `gate.yml`, `setup-linux`, the image and the tree, and not with
    `tools` or `docs`;
  - the newest marked run with a kit is taken; its own run, an expired marker and a run without a kit are passed over;
    no marker, none.
- On this repository: 877fe8aea and 2f4431219 (the tooling train: tools, docs, `remote.yml`, the version) have the same
  key. 151b60439 does not, because Stage 375 changed the Makefile.

## 5. Open

- **Main's gate after a land builds the train's tree again** to save the compiler cache. It could take the train's
  kit and build only for the cache. That waits on whether the cache could be filled another way.
- **`remote.yml`'s build** could take a kit the same way, for a worktree whose tree has been built.
