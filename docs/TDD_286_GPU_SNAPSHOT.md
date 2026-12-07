# TDD 286: a GPU run on a snapshot, the tree free while it waits and plays (Stage 286)

The last of the user's dev-pains stages (2026-12-07; 283 slots up front, 284 clear outcomes, 285 CI once). It was asked
for by the renderer's session (69) and approved as part of the order 283+284, 282, 285, 286.

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. The pain

A GPU run (`make screenshots`, `gpu-parity`, `pass-cost`, `prism-shots`, `pass-times`, `compile-cost`) waits for the
machine's one GPU lock (`tools/slots.py gpu`, Stage 224), then plays for minutes, or some five minutes for each
version's cold compile. It played the tree's own project (`engines/godot`), so for the whole batch the tree was
held:
- **A build broke the run.** A `make native` meanwhile (any make that builds the extension) wrote the extension, the
  data copy and the per-pixel source into the project under the running Godot.
- **The run held the tree's copy.** `pass_times.py` and `compile_cost.py` put each version's source (a base's, a
  stubbed one) into the project's copy of the per-pixel source and put the tree's back afterwards. A build meanwhile
  wrote over the version being timed. The run noticed and said "run again", but the run (some five minutes a
  version) was lost: 69 lost one on 2026-12-07.
- **The session waited.** It could not edit the source and rebuild while its own batch waited for the GPU, which a
  peer's batch might hold for half an hour.

## 2. The design

`tools/gpu_snapshot.py` clones the project as it stands into `~/Library/Caches/chem-game-v2/gpu/<worktree>-<pid>-<ms>`.
- **How:** on macOS, `cp -cR`, an APFS clone that copies no data and takes well under a second for the project's
  2.9 MB of sources plus its built extension and `.godot` imports. Elsewhere it is a plain copy.
- **When:** at the moment the run is asked, before the GPU wait.
- **Cleanup:** the snapshot is removed after the run, whatever happens. A snapshot left by a run killed hard is pruned
  by the next run after a day.
- **Make targets:** they run their commands through `gpu_snapshot.py run --project engines/godot -- sh -c '...'`
  (the Makefile's `SNAP`), the command reading `GPU_PROJECT`. The headless step and the windowed step both play
  from the snapshot. Their outputs (`build/screenshots`, `build/profile`) and the play file are the tree's own
  paths, given absolutely.
- **`pass_times.py` and `compile_cost.py`:** they read every version's source when asked (the tree's, BASE's and the
  stubbed ones), then take the snapshot. Each version's source goes into the snapshot's copy and nothing is put
  back. Every turn of a batch times what was asked, whatever the tree does meanwhile (69's ask). A copy found
  written over is still checked, now as a fault, since nothing else writes into the snapshot.
- **The warm shader cache:** Godot keys its user data, and with it the pipelines' cache, by the project's name, not
  its path. The snapshot keeps the name, so a run on a snapshot finds the cache the tree's runs warmed.
- **A batch is one invocation.** Several `make pass-times` in a row each take their own snapshot when they start. A
  session that queues several and wants them on one version starts them before it edits.

## 3. Tests

- **ctest `gpu_snapshot_self_test`** checks that a snapshot is a copy of its own, so a write into it leaves the
  project alone. It also checks that `run` gives the command `GPU_PROJECT` and the command's status, removes the
  snapshot afterwards (on success and on failure), and prunes a day-old snapshot while keeping a new one.
- **`pass_times_self_test` and `compile_cost_self_test`** read `tools/gpu_snapshot.py` too.

## 4. Measured

`make pass-cost` (2026-12-07, a quiet machine; the play `data/plays/cost.json`):
- **The snapshot:** 0.1 s. Both the headless step and the window played from it, through `play.gd: done, at step
  1285.0`. Afterwards the snapshot's directory was empty.
- **The tree rebuilt mid-run:** the per-pixel source was touched and `make native` run in the tree while the play went
  on. It relinked `chem_tool` and the extension and copied the data and the shader in 4.7 s, and the play went on to
  its end undisturbed. Before this stage, that rebuild would have written the extension and shader under the running
  Godot.
- **The shader cache stayed warm:** the run wrote no new file into the project's user data
  (`app_userdata/Chem Game v2/shader_cache`, found by the project's name and not its path), so the snapshot's shaders
  were found already compiled there. The window's frames were 6.97 ms settled, 19.79 ms pouring and 7.90 ms stirring.

## Open

- A batch across several invocations shares no snapshot (§2). No session has asked for one.
