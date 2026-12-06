# TDD 235: The sanitizers on Linux (Stage 235)

The redesign's T-DEV-15 (`docs/roadmap/REDESIGN.md`). Stage 224 moved the release tree's gates to Linux and left the
sanitizers' tree on macOS (its Open: "Linux has no compiler cache of its own for it"). Main's sanitizer runs (after
every land, `main.yml`'s short tier; the full one, `verify-main.yml`) took the account's five macOS runners for
an hour or more, the same runners a land's Mac share (Stage 224's `macos` job) waits for, and a land waits for that
since Stage 193. The user, 2026-12-06, chose this next.

**No behaviour of the game changes**: the workflows alone.

## The design

- **One gate for both trees** (`.github/workflows/gate.yml`): `build-linux` and `shard-linux` build, plan and run
  either tree (`native/build-core` or `native/build-asan`, through `tools/ci/gate_env.sh`); the old macOS-only
  `build` and `shard` jobs are gone. The `shards` input goes with them: `linux-shards` (8) for every caller
  (`main.yml`'s short tier 4, `verify-main.yml` 10, `dispatch.yml` its input).
- **The Mac share of the sanitizers' tree** (`tools/ci/mac_only.txt`'s entries and the fixtures they set up: their
  records hold the Mac's digests) runs in the one `macos` job **at every level**: the release tree's Mac share only at
  the full level (Stage 224: a push's is the local `make gate`'s), but no local gate runs the sanitizers before a land.
- **ASan's leak check off on Linux** (`ASAN_OPTIONS=detect_leaks=0`): the Mac's sanitizers check no leaks, so the same
  entries mean the same (Stage 210's remote runs did so).
- **A compiler cache of its own**, `ccache-asan-linux-` (saved by main's runs; `setup-linux`'s new `cache` input),
  not a prefix of the release tree's `ccache-linux-` (Stage 224: one key a prefix of another restored the wrong
  cache). `remote.yml` restores it too for a remote sanitizer check (`tools/remote.py plan`'s `tree` output): those
  built from the release tree's cache before.

## Measured

| Run | macOS (before) | Linux (after) |
|---|---|---|
| Main's short sanitizer tier after a land (`main.yml`, from its jobs' start) | 18 to 25 min, 9 macOS jobs | |
| The full sanitizer run (`verify-main.yml`) | 58 to 174 min, 5 shards and a build on macOS | |

## Tests

- The workflow on this branch: a dispatched full gate of the sanitizers' tree (`tools/ci.py dispatch dispatch.yml
  stage-235 level=full tree=asan shards=10`).
- `remote_self_test` as before (`plan`'s outputs).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `gate.yml` for both trees on Linux; the Mac share at every level for the sanitizers'; callers' shards | done |
| 2 | The sanitizers' Linux compiler cache; `remote.yml`'s | done |
| 3 | The full sanitizer gate dispatched on this branch, measured | |
| 4 | Docs | |

## Open
