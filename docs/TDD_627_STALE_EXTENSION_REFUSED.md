# TDD 627: a GPU run refuses an extension older than its tree (Stage 627)

**In short:** a GPU run on a tree's own Godot project now checks the extension first. If any file the extension is
built from is newer than it (`native/core`, `game`, `capi`, `hosts/godot`, `tables`, `datagen`, `cmake`,
`CMakeLists.txt`, `data/`), the run is refused and says to run `make native`. This covers `tools/pass_times.py`,
`tools/census.py` (through pass_times), `tools/compile_cost.py` and every `gpu_snapshot.py run`. `GPU_STALE_OK=1`
plays it anyway. No behaviour of the lab changes, and no record does.

Asked by the Inbox on the user's behalf (2026-12-20), from FPS's Stage 625.

## 1. What was found

`make land` fast-forwards a branch to the train's merge, and the Godot extension is not rebuilt. A GPU measure run
after that (census, pass_times) then played today's tools and shaders on yesterday's extension. For FPS (stage-242)
it hung the GPU: "timeout waiting for fence" every frame, until a `make native`.

- **pass_times:** it already refused another tree's project (Stage 553), but not its own tree's project with an
  extension older than the tree's sources.
- **The make targets:** `make census`, `make pass-times` and the other GPU targets depend on `native`, which builds
  first. The gap is a tool run directly (`python3 -I tools/census.py`, `tools/pass_times.py`).
- **`make run` / `make play-ready` do not share the gap:** `tools/play_ready.py check` fingerprints every input's
  content (`native/*`, `data`, `engines/godot`, the Makefile), and a fast-forward changes it, so `make run` builds
  first.
- **A ninja dry run cannot tell:** in every extension tree here `ninja -n` reports "Re-running CMake..." (the globs'
  CONFIGURE_DEPENDS check), built or not. The check compares file times instead, as ninja itself does: a fast-forward
  or a checkout dates what it writes to now.

## 2. The fix

`tools/gpu_snapshot.py`:
- **`newest_input`**: the newest file under `EXT_INPUTS`, with build trees and dot folders skipped.
- **`extension_stale`**: for the tree's own `engines/godot` only, says why when that file is newer than the newest
  extension in `bin/`. It does not judge another project (a snapshot, a test's) or a project with no extension built.
- **`snapshot`**, which every GPU run on the project goes through, refuses with that reason and the command (`make
  native`), unless `GPU_STALE_OK=1`.

On FPS's worktree at 15:10 (a source being edited, not yet built) it read: "the extension (12-20 14:10) is older
than native/game/src/coat.cpp (12-20 15:10)". The walk takes a few hundredths of a second.

## 3. What was checked

- `gpu_snapshot.py --self-test`, with `self_test_627`:
  - nothing built: not judged;
  - built after its sources: played;
  - a build tree's output newer: still played;
  - `data/` newer: refused;
  - a source newer: refused, the file named;
  - another project: not judged;
  - `snapshot` refuses, saying `make native`;
  - `GPU_STALE_OK=1` plays it anyway.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 627.1 | `gpu_snapshot.snapshot` refuses the tree's own project when its extension is older than its sources | done |
