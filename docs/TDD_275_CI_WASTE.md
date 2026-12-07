# TDD 275: CI's waste cut (the merge train, part A)

The user (2026-12-07): "I want better automations, locking, syncing and ordered control to make sure that no time is
wasted and all features from all parallel sessions land as quickly as possible", and, approving the plan: "prioritize
reducing CI resource usage waste and not just merge speed, both are important". The plan: this stage cuts what is
spent on nothing without changing how a stage lands; Stage 276 the land queue and its train (one full gate on a
train's tip, halved on a failure); Stage 277 re-records on the train and notices.

## 1. What CI spent (`tools/ci.py usage`, 2026-12-05 to 07)

934 runs for 74 lands: **440 runner-hours (157 on macOS, before Stage 263), 182 of them (41 %) on runs nothing
used**, 148 runner-minutes a land.

| workflow | runs | runner-h | a land | cancelled-h | superseded-h |
|---|---|---|---|---|---|
| preland | 197 | 193.4 | 157 m | 24.3 | 102.0 |
| stage | 420 | 93.4 | 76 m | 51.7 | |
| remote | 75 | 40.7 | 33 m | 2.4 | |
| main | 63 | 36.3 | 29 m | | |
| verify-main | 21 | 29.1 | 24 m | | |
| smoke | 62 | 21.7 | 18 m | 1.5 | |
| determinism | 73 | 6.7 | 5 m | 0.3 | |

A run's use (`classify`): **cancelled**; **superseded**, a pre-land that passed on a merge that never landed (a
newer pre-land on its branch before the land, a refresh after it, or a branch never landed); else used. A run's
runner-minutes are its jobs' own (started to completed), read once a run is done and kept
(`~/Library/Caches/chem-game-v2/ci_usage/`).

- **The pre-lands superseded** (102 h): every land made the other ready branches' pre-lands again (`tools/land.py`
  refresh). Stage 276's train is their cut: one full gate on a train's tip.
- **The commit gate** (`stage.yml`, 93 h, 52 cancelled): each push held a runner asleep 180 s (`debounce`: 16 h in
  all) and a newer push cancelled the run before it, part way (the Godot suite 15 h, builds 14 h, shards 12 h).
- **The smoke** after every land (22 h): Windows and Linux built and the Godot suite run once a land, minutes apart.
- **main.yml** (36 h, 29 m a land; 11 of it the macOS jobs Stage 263 removed): its full gate starts from the land's
  pre-land state (Stage 192) and runs what the version changed, a few minutes; the rest is the sanitizers' short
  tier. Skipping its full gate where main's tree is the pre-land's would save a few minutes a land: left as it is.

## 2. The change

- **`tools/ci.py usage [--since DATE] [--json FILE]`**: the table above; `ci.py --self-test` (ctest `ci_self_test`)
  holds `classify`.
- **The commit gate queued** (`stage.yml`): `cancel-in-progress: false` (a newer push replaces a run still waiting,
  never one running) and no sleep: a burst of pushes runs its first and its last, and the first's passes are in the
  gate state the last starts from. **None for documents alone** (`docs/`, `CHANGELOG.md`) over a commit whose gate
  passed (its pre-land checks the documents' entries); a gate cancelled, failed or never run below it gates the push.
- **The smoke and the determinism probe once main is quiet**: `verify-main.yml` calls them (`smoke`, `determinism`)
  beside its sanitizers' run and the macOS smoke; `smoke.yml` runs on a push to `smoke/**` alone, `determinism.yml`
  by hand or from there. A failing Windows or Linux smoke now reads as main's verification failed (the banner).
- **The merge driver `added`** (`tools/merge_added.py`, `.gitattributes`, `tools/setup_git.sh`): for
  `docs/ARCHITECTURE.md` and `docs/roadmap/REQUIREMENTS.md`, git's own three-way merge, and where both sides added
  lines at one place, both kept (ours first, a line both added once); where both changed a line the base had,
  git's markers. ctest `merge_added_self_test`.

## 3. What was measured

| Check | Result |
|---|---|
| Stage 253's eight merges of main (2026-12-06/07), its `ARCHITECTURE.md` by the driver | the hand resolution in all eight; the one git left with three conflicts made with two stages' lines in another order |
| `merge_added.py --self-test` | both added at one place kept; the same line once; an edit by both a conflict, marked; git's own merge elsewhere |
| `ci.py --self-test` | `classify`: the last passing pre-land before a land used, the earlier and a later one superseded |
| After the land | (`tools/ci.py usage` over the days after, against the table above) |

## What was done

| Phase | Work | State |
|-------|------|-------|
| 275.1 | `ci.py usage` and the measure; the commit gate queued and none for documents; the smoke and the probe once quiet; the driver | done |
| 275.2 | The commit gate; the pre-land; the land; the usage after | done: signed off by the user, 2026-12-07 |
