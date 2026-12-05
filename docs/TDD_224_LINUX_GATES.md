# TDD 224: The CI gates on Linux, a smoke for macOS, the GPU alone (Stage 224)

The redesign's T-DEV-14 (`docs/roadmap/REDESIGN.md`). Stage 193 (a land waits for CI's pre-land) was next; its
condition, a CI pre-land under 45 minutes at the 90th percentile, did not hold: over the 20 pre-lands since Stage
192, a median of 77 minutes and a 90th percentile of 121, almost all of it waiting for one of the account's five macOS
runners. Stage 210 had shown every release entry passing split between Linux and macOS (Open there: "macOS's runners
are the bottleneck").

The user, 2026-12-05: "Linux gates first" (asked), then: "I prefer that the majority of CI tests will have the same
OS, but I [am] indifferent between macOS and Linux, so if Linux is more abundant and will run faster - let's use it,
but keep a smoke test for macOS."

**No behaviour of the game changes**: the workflows and the tools alone.

## The design

- **The gate (`gate.yml`) on Linux.** The release tree is built once on Linux x64, from main's Linux compiler cache.
  Its share of the entries is every entry but the Mac's (`tools/remote.py share linux`: the closure of
  `tools/ci/mac_only.txt`'s entries and of the fixtures they set up, as Stage 210's remote runs split a check). It is
  planned in `linux-shards` shards (8) and run on kits of the build.
- **The Mac's share in one macOS job, at the full level** (a land's pre-land and main's run; a push's commit gate is
  Linux's alone: its Mac entries are the local `make gate`'s, and the measured commit gate's macOS job waited 30
  minutes for a runner while one macOS job ran in the whole account: the `macos-26` image's capacity, not the
  account's five). The entries whose records hold the Mac's digests (sessions, the demo's
  record, the state's pinned digests, Stage 204's golden records: 109 of 1,897) are built and run where they were recorded, in
  one job (no kit, no second wait for a runner).
- **The Godot suite on Linux** (the extension on libstdc++, Stage 212's).
- **The verdict** merges both OSes' results (`merge-state --plan` each: an entry of either plan that never ran
  fails). The check names are unchanged, so `tools/land.py`, `tools/ci.py` and the branch protections read them as before.
- **The sanitizers' tree** (main's after a land, and `verify-main.yml`) stays on macOS: Linux has no compiler cache
  for it yet (Stage 210's Open).
- **The macOS smoke** (`smoke.yml`, after every land): the release tree, `tools/ci/smoke.txt`'s entries, the demo
  against its record digest for digest, the Godot extension and its suite.
- **The GPU alone** (a peer's ask, 2026-12-05: one session's `pass-cost` timings overlapped another's screenshots,
  unnoticed, and every frame read long): `tools/slots.py gpu -- COMMAND`, one lock for this machine's GPU across every
  worktree, around the windowed Godot of `pass-cost`, `screenshots`/`gpu-parity` and `prism-shots`. A run waits for it
  (the GPU is the five-minute rule's exception), says who holds it, and says when a Godot outside the lock (`make run`)
  shares the GPU; `tools/slots.py status` names the holder; each run is logged (`kind: gpu`).
- The extension's compiler caches are `ccache-ext-<os>-` (they were `ccache-<os>-ext-`, which the release tree's
  `ccache-<os>-` prefix would have restored).

## Measured

| Run | Before (macOS) | After |
|---|---|---|
| The full gate (a pre-land's), from the push | median 77 min, p90 121 (20 pre-lands) | 28.3 min (`dispatch.yml` on this branch, 2026-12-05: the Linux build 14 min, 8 shards of 4 to 7 min; the Mac's share 16 min queued for a runner, then 12 min built and run; the Godot suite 11 min beside them) |
| The commit gate (a push), from the push | about 20 min (Stage 192's shadow runs) | 20 min (run 47574863606: the debounce 3 min, the Linux build 10 min, 2 shards of 4 to 6 min, the Godot suite 4 min beside them; no macOS job) |

The full gate's entries: 1,897, every one ran, none failed; 1,788 on Linux, 109 on macOS; 8,357 s summed.

The commit gate's first run on Linux found main red: `lab_tests.author.7` (Stage 220's palette offers every
glassware size) failed on main since Stage 215's round-bottomed flask landed beside it; the palette's round flask
(250 mL, its wall the round flask bench's 60 g) is carried here (and on Stage 227/228's branches, the same line).

The macOS runner's queue is still most of what is left: while the other branches run main's `gate.yml` (six macOS
jobs a gate), one macOS job waits behind them; once they merge this, a gate asks for one.

## Tests

- `gate_cache_merge` (`tools/test_gate_cache.py`): a plan an OS's share, an entry of either that never ran fails.
- `remote_self_test`: the split the gate takes (`share_of`) as before.
- `slots_self_test`: two runs never hold the GPU at once; a run's own Godot is not another's.
- The workflow itself, on this branch: the commit gate (a push), the full gate (`dispatch.yml`).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `gate.yml`: the Linux build, plan and shards; the Mac's share in one job; the Godot suite on Linux; the verdict over both | done: the full gate passes |
| 2 | `smoke.yml`'s macOS job | done: runs after the land |
| 3 | The GPU lock | done |
| 4 | Measured on this branch; docs | done |
| 5 | Stage 193 (a land waits for CI), once the full gate is under 45 minutes at the 90th percentile | after the land |

## Open

- **The Mac's share waits for a macOS runner** (16 minutes on the measured run, behind the other branches' gates).
  Its 109 entries are the records' digests (`mac_only.txt`); records made on Linux would let them go too, but the
  records are made where the sessions are played (this machine) — a decision for later.
- **The sanitizers' tree on Linux** (Stage 210's Open): main's ASan runs stay on macOS until a Linux compiler cache
  for that tree exists.
- **The costs are both OSes' in one table** (`costs/`): a Linux shard's plan reads a Mac-measured cost where Linux has
  measured none yet; the plans balance themselves as the Linux runs record theirs.
