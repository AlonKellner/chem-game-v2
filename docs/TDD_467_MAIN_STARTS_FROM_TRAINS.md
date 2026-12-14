# TDD 467: main's full gate after a carried train starts from the trains' states (Stage 467)

The user, 2026-12-14: "Approved, land and proceed", after Stage 462. This is item D of the dev-cycle list: main's full
gate after each land, with the user's standing priority on CI waste ("prioritize reducing CI resource usage waste and
not just merge speed, both are important").

T-DEV. **In short:** no behaviour of the lab changes, and no record does. A land whose train verdict was carried over
a tooling land (Stage 375) made main's full gate run every entry its merges reached, as if nothing had gated them. It
now starts from the newest passed trains' gate states, as a land's own gate does since Stage 298.

## 1. What was found

- **What main's gate does after a land** (`main.yml`, `full`):
  - It starts from the gate state of the run that passed on what landed (`tools/ci.py landed`: a commit whose tree
    differs from main's only by the version).
  - It then runs only what the version reached, plus `tools/ci/main_only.txt`'s long entries (`ghost.1`,
    `column.2`, `alum_lab.4/5`, ...).
  - For 8bc46a931 and ca7de8f1f that was 51 entries, 3 shards, about 33 runner-minutes.
- **A carried verdict leaves it with nothing.** Since Stage 375, a train gated on a tip T while main moved by the
  tooling lane's files alone lands as a new tip T' merged on the new main, its verdict kept (`carried_over`,
  `remade_on`). No run passed on T' or on any commit that differs from it by the version alone. `landed` printed
  `run=`, and main's gate started from main's own older state.
- **The runs on main, the 48 hours to 2026-12-14 12:00** (`gh run list --workflow main.yml`, `landed` from each run's
  log): of about 30 lands, three were carried:

  | main | `landed` | `main (full)` | Entries run |
  |---|---|---|---|
  | f1aecd4e4 (Stage 455) | none | 12 shards, 140 runner-minutes | 1,996 (610 kept of 2,606) |
  | 032a5785e (Stage 452) | none | 12 shards, 133 runner-minutes | |
  | aff07161b (Stage 438) | none | 4 shards, 41 runner-minutes | |
  | 8bc46a931, ca7de8f1f (for comparison) | found | 3 shards, 33 runner-minutes | 51 |

  That is some 215 runner-minutes more in two days. The concurrency group made it worse: the next land's main run
  queued behind the 455 run for two hours, and the train after waited for runners (`1 of 12 shards at once (16 Linux
  jobs held by the others)`).
- **What already existed:** `tools/ci.py train-states` adds the newest passed trains' states (`RECENT_TRAINS`, 2) to
  a land's gate (Stage 298). The step ran only on `refs/heads/land/*`.

## 2. The design

- **`gate.yml`:** the step "the train's pre-lands' states" also runs on main's full gate where `state-run` is empty.
  This is in the build job and in the verdict job, which joins the same states. The carried train's run is among the
  newest trains. Its state passed each entry keyed by what the entry reaches (`gate_cache`), so only what the tooling
  land and the versions reached runs again, as for any land.
- **`tools/ci.py recent_trains`:** main takes the newest six trains (`RECENT_MAIN`), a land two. Main's gate waits
  in its queue behind the main run before it (two hours on 2026-12-14) while other trains run.
- **The fetch was checked by hand:** a train's gated commit is fetched by its SHA from a shallow clone after its ref
  moved on (6c08ed28a). Here only the run's artifact is read, so nothing needs the commit.
- **`tools/ci.py --self-test`:** main's full gate with nothing gated on what landed takes the newest six trains'
  states; a land's takes two.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 1 | Main's runs read: which lands had no gated run, their runner-minutes | done |
| 2 | `gate.yml` (both steps), `recent_trains`, its self-test | done |
| 3 | After the land: the next carried land's main run reads `ci: train-states: ... a train (run N)` and runs about 51 entries | open (after the land) |

## 4. Open

- 3 needs a carried land, which comes when a game train is gated while a tooling train lands.
