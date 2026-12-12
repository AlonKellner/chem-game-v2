# TDD 372: a branch's commit gate on its merge with main, with the long entries it reaches (Stage 372)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): its "failed trains" part of the delay, and
the runner-hours a failed train spends. Tooling alone: every digest, record and session as it was.

## 1. What was found

- **A failed train costs everyone in it.** On 2026-12-09 the KPI's last 48 hours held 15.5 hours of delay to failed
  trains, beside 9.3 to conflicts. Each failure means a culprit search, a halving and one more full gate on CI, and
  every stage in the train waits for all of it.
- **Train 623d7599f** (14:59) failed on six entries that were new to main: `a11y_colour.6`, `alum_lab.3`, `kept.3`,
  `play_person.1.0`, `play_person.1.1` and `ui.39`. Stage 345 brought four of them.
  - Its own commit gates had passed. Three of the four are entries over the commit level's 10-second limit
    (`--limit`). The branch's gates never ran them; only a train's full gate did.
  - The branch was gated on its own tip, not on what the train merges. A test that fails only beside the stages
    landed since the branch last merged main is first met in the train.
- **What the commit gate already knows.** The impact map (Stage 337) keys each entry by what it reaches (`reach:`).
  The result cache knows whether the entry passed at that key. So a long entry the change cannot reach is safely
  skipped, and one it reaches can be named.

## 2. The design

- **Gate the merge** (`.github/actions/merge-main`, in each of `gate.yml`'s five jobs, input `merge-main`):
  - `stage.yml`'s decide reads main's tip (`gh api .../commits/main`) and passes it to the gate.
  - Each job fetches it (blobless, full history: `fetch-depth: 0`, `filter: blob:none` only when merging).
  - Each job merges it as the train will:
    - main's `tools/setup_git.sh` comes from a sparse worktree of main's `tools/`, so the drivers are main's even
      when the branch's are older;
    - `git --attr-source=<main>` gives main's attributes.
  - Where main is already in the branch, nothing is done.
  - Where the merge conflicts, or a driver marks a record to make again (golden, budget, records), the merge is
    undone. The job gates the branch alone, and a `::warning::` says why: those cases are the land's to settle, on
    the Mac.
  - Every job merges the same commit with the same drivers, so the build's kit and the shards agree.
- **The long entries the change reaches** (`tools/gate_cache.py`):
  - `reached_key`: an entry over the limit is a candidate only where:
    - it is no fixture setup and requires none;
    - its binary is in the tree;
    - the impact map gives it a reach key;
    - it has not passed at that key.
  - `reached_chosen`: the candidates are taken cheapest first, by their measured cost, while they fit
    `GATE_REACHED_MOST_S` seconds. What is left over is named in the plan's line.
  - `tools/ci/gate_env.sh` sets the budget at 1200 s at the commit level; the full level runs everything anyway. On
    four shards that is some five minutes of wall time at most, and only where the change reaches long entries.
- **Unchanged:** the train, its merge and its full gate; the commit gate's `decide` (Stage 364); `make gate` on the
  Mac (`GATE_REACHED_MOST_S` unset: 0).

## 3. Phases

| Phase | What | State |
|---|---|---|
| 372.1 | `gate_cache.py`'s reached entries; `test_gate_cache.py`'s four checks | built |
| 372.2 | `.github/actions/merge-main`; `gate.yml`'s input and five jobs; `stage.yml`'s decide gives main | built |
| 372.2b | The merge with main's drivers and attributes (a newer `setup_git.sh` on an older branch named a driver its attributes did not have) | built |
| 372.3 | Live: a push's gate merges main and its plan names the reached entries (run 48350659531; Stage 375 wrote it here) | done |
| 372.4 | The user's sign-off ("Approved, land and proceed", 2026-12-09) | done |

## 4. Tests

- `tools/test_gate_cache.py`, "reached:":
  - an entry over the limit with a reach key not passed runs;
  - one already passed at its key does not;
  - the cheapest go first within the budget, and the rest are named;
  - a budget of 0 runs none, as before.
- The merge, on a scratch clone: stage-364's tip merged cleanly on main 10dc2f195 with main's drivers ("gated on the
  branch merged with main's 10dc2f195").
- Live (372.3), run 48350659531 on the stage's own push:
  - every job's merge step said "main's 10dc2f195 is in the branch already: gated as it is" (main had not moved);
  - the plan said "76 of the 145 entries over the limit the change reaches run all the same (1196 s of their
    measured cost, at most 1200 s)".
  - The run failed on `changelog_form` alone. The branch's CHANGELOG held Stage 354's entry twice, from Stage 365, cut
    from Stage 354's branch: as released (main's) and as Unreleased. The trains settled it (d6af9e268 holds it once),
    and the stage landed in train d6af9e268 at 18:38.

## 5. Open

- A conflicting branch is gated alone. Its conflict is the land's to settle, and `make land-check` names it.
