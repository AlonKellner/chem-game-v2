# TDD 662: a time limit from what was measured, not from the seed (Stage 662)

**In short:** main's two known failures under the sanitizers, `lab_tests.footprint.6` and `lab_tests.next_body.7.0`,
were cut by time limits that were too short, not by a slowdown in the optics. Their limits were ten times the seed's
costs, this Mac's quiet costs from 12-12, and that was the first time main's verification ran them on a runner. Cut
there, they already have the floors that pass them next time (Stage 385). Now a seed's cost no longer sets any limit:
an entry no run has measured is given the tree's most, until a run measures it.

No behaviour of the lab changes, and no record does.

The inbox (2026-12-21): "an owner is needed for main's two known failures, lab_tests.footprint.6 and
lab_tests.next_body.7.0 ... they pass on Linux runners (run 50761408346) and fail on main only by the sanitizers'
time limits (450 s and 300 s; verify run 50706966471) ... split them, raise their sanitizer limit with the measurement
behind it, or move them as 660 did for solubility ... If it's a real slowdown in the optics rather than a limit, tell
me and I'll route it."

## 1. The measurement

| Entry | Its limit at main's verification (run 50706966471) | The seed's cost (`tools/ci/costs_seed.json`, build-asan) | Alone on a runner under the sanitizers, main (run 50795570808) | This Mac's release history, oldest to newest (LAB_SPARSE=3) | Release on a runner, every sample (LAB_SPARSE=1, run 50761408346) |
|---|---|---|---|---|---|
| `lab_tests.footprint.6` | 450 s, cut | 45.0 s | 384 s | 16.4, 17.1, 17.2, 16.1 s | 143 s |
| `lab_tests.next_body.7.0` | 300 s, cut | 12.4 s | 568 s | 18.2, 32.0, 36.1, 5.0, 5.3 s | 2,185 s |

- The sanitizers' runs sample every third pixel (`ASAN_SPARSE=3`, as the gates do). The release run the inbox read
  was `make remote-check`'s, which samples every pixel (`LAB_SPARSE=1`). That is why it was slower.
- Neither entry had ever passed under the sanitizers on a runner: CI's state (`build-asan.history.json`, the
  gate state of run 50745047588) has no time for either. Their limits came from the seed alone:
  `limit_of(seed) = 10 × seed`, at least 300 s.
- Main's verification after (run 50745047588, at 869e73f64) ran by reach and cover and did not pick them. The cuts'
  floors are in its state (`build-asan.timeouts.json`: 450.1 and 300.2 s), so the next run that picks them gives them
  4,500 and 3,000 s.
- No slowdown: this Mac's release history of both holds (footprint.6) or falls (next_body.7.0, to 5 s in its
  newest two runs). A comparison under the sanitizers at 12-18's 8b0517353 (run 50795571180) was
  cut at its build's 90 minutes, building cold, and was not tried again: the history answers it.
- Other footprint cases take as long there (CI's own costs: `footprint.5` 191 s, `.7` 353 s, `.8` 517 s), so neither
  entry is out of line for its file under the sanitizers.

## 2. What changes

- **`tools/gate_cache.py`**:
  - `plan_costs(known_only=True)` (what CI's time limits are made from, and the plan's `cost`) leaves the seed out:
    `costs_for(kind, seeded=False)`, and the seed's branch is skipped.
  - The seed still plans the shards (`plan_costs` without `known_only`).
  - An entry no run has measured, and no cut has floored, gets `LIMIT_MAX_S`: 900 s in release, the sanitizers' two
    hours. Its first run measures it, and its limit is made from that.
- **Not done**: the two entries are not split, moved or given limits of their own. Their measured times are inside
  what their file's other cases take, and the floors already give them room.

## 3. Verification

| Phase | What | Result |
|---|---|---|
| 1 | both entries alone on a runner under the sanitizers, at main | pass: 384 s and 568 s (run 50795570808) |
| 2 | the same at 12-18 (8b0517353) | its cold build cut at 90 minutes (run 50795571180); the Mac's release history in its place (§1) |
| 3 | `tools/test_gate_cache.py`: a seeded entry is planned at its seed, and its limit's cost leaves the seed out | pass |
| 4 | `make gate SKIP_GODOT=1` | ok (409 entries, 146 s) |
