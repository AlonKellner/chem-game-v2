# Stage 1543: a train plays every lesson its change reaches

Tooling; no behaviour, no record, no limit moves. From Gate's handover (`docs/HANDOVER_GATE.md`, which lands with this stage).

## The hole

From 2026-12-26 00:01 the ammine lesson could not be played on main: `verify_golden.ammine.person` failed at its 12th gesture. The
trains that reached the entry left it out. It costs 94 s, a gate at the commit tier runs an entry over 11 s only within 1,320 s of
cost, the cheapest first (Stage 372), and one of those trains ran 89 of the 375 it reached.

Of the 2,001 runs whose failures the Mac keeps, the release tree's `.person` entries failed in 9: ammine 6 (this one fault),
magnesium oxide 2, the demo 1. So the hole is narrow, and what closes it need not be a new kind of test.

## The change

- **`lessons_must`** (`tools/gate_cache.py`): in a train, `verify_golden.*.person` is left out by no limit. A train is a gate that is
  given its last merge's message (`GATE_MESSAGE`, `preland.yml` alone). A lesson that has passed at the same key is still a hit; a train
  that changes nothing of the game (`GAME`) asks for none.
- **Not in a branch's gate**: there they stay within the 1,320 s, so a branch pays nothing more. A lesson a branch breaks is
  met by its train, not by its own gate.
- **Alum's** (198 s) stays with main's long run: `tools/ci/main_only.txt` (Stage 308) takes it out of a land's gate before this rule.
- **Long script tests** (`reads_key`): `slots_self_test` (52 s), `gate_queue` (24 s) and `asan_frames` (22 s) run no built program, so
  over the limit they had no key, and no branch gate ran them or named them among those left out. They are now keyed by what they read, as
  they are where no limit holds them, and share the 1,320 s: where the change reaches them they run, the cheapest first as every entry there. The first two had no `reads:` label and have one now.

## What it costs

The 16 entries of their own cost 987 s on the runners (their medians), 789 s without alum's: at most 13 minutes of one
entry's time in a train that reaches them all, about 4 runner-minutes where a runner runs three at once. The longest, solubility's 255 s, is
under the slowest shard of the last game train (4.8 min). A train that took 66 runner-minutes would take about 70. Not yet measured on a train.

## Not covered

- `slots_self_test` in a wide change: in this stage's first gate (run 51929894232) `asan_frames` and `gate_queue` ran, and it, 52 s, was left
  out behind 49 cheaper entries of the 265 reached. Where only the tools change, the entries that read none of the change are set aside first
  (Stage 899), so a change to `slots.py` alone runs it.
- The other lessons' person runs are inside `verify_golden.ID` with the golden record, and stay within the 1,320 s.
- The runs by keys alone (`verify_keys.*`): 102 entries, 1,814 s. ammine's failed with the same fault.

## Tests

`tools/test_gate_cache.py`: the rule on a train of the game, of the tools, of an unknown change, and on a branch's gate; then a whole selection
from a small repository with a 60 s budget: the 94 s lesson runs in the train alone (it fails with the rule taken out), and a 52 s script test
is a hit until a module it imports changes. It brings a reach map of its own: the first gate failed on this test, since a runner's shard has none.
