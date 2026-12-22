# Stage 760: a hang names itself

The Inbox, 2026-12-22 (after Year1's triage of main's verification): yes to dumping a cut entry's stacks, a small
tooling stage. Tooling only: no behaviour of the lab and no record moves.

## Why

`lab_tests.smooth_screen.18` ("a flame's shimmer comes and goes with its light", Stage 664) passes in 3.2 s under the
sanitizers on a runner (run 50890888919). On 2026-12-22 it was cut at its limit, 300 s (the floor: ten times its cost),
in main's verification (run 50996479659, shard 8): a hundred times its time, a hang, not a budget. ctest killed it and
nothing said where it stood. Raising the limit would not help; a hang that names itself would.

## What

- `tools/gate_cache.py`: where entries run under time limits (`GATE_LIMITS=1`, CI's gates) on Linux, `run_ctest`
  starts ctest and a `StackWatch` beside it. Every 2 s it reads `/proc` for ctest's children, knows each entry by its
  command (`ctest --show-only=json-v1`, `commands_of`), and when one has run to `stacks_at(limit)` (30 s before its
  limit, a tenth of it where that is less) it takes the stacks of that process and every process under it, once
  (`stack_command`: `gdb -batch -p PID -ex 'thread apply all bt'`, else `eu-stack -p`; `sudo -n` where Yama lets only
  a process's ancestors trace, as on GitHub's runners: gdb is ctest's child's sibling). Printed in the job's log under
  `!! gate_cache: ENTRY still running at S s of its L s limit: its threads' stacks` (600 lines a process at most) and
  kept whole in the tree's `Testing/hangs/ENTRY.txt`. ctest's own limit then kills it as before.
- `.github/actions/setup-linux`: `gdb` among the packages (kept in the debs cache like the rest: the key moves once).
- Knobs: `GATE_STACKS=0` off; `GATE_STACKS_LEAD_S` (30).

## Not done

- An entry with a TIMEOUT of its own (verify_keys) is not watched: its limit is not gate_cache's.
- macOS (no `/proc`): the Mac's local gates run without limits.
- The hang itself: found when it next happens, from its stacks.

## Checks

`tools/test_gate_cache.py` (ctest `gate_cache_fingerprint`): `stacks_at`; `commands_of`; `due` (only past its time,
only a known entry); `tree_of`; `procs` reads this process where `/proc` is; a `StackWatch` over a fake process table
takes the stacks of the entry's process and its child, not another's, once, keeps and says them; with no debugger it
says so and fails nothing.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `StackWatch`, gdb on the runners | done |
| 2 | Tests, docs | done |
| 3 | Sign-off (the inbox) and land (PRIORITY=1) | |
