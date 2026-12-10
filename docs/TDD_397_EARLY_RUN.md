# TDD 397: a train's CI run starts while its points are checked (Stage 397)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): a stage's delay from its sign-off to main. This
stage changes only the tools. Every digest, record and session is as it was.

## 1. What was found

A game train checked its parted experiments' points on its merged tip (Stage 367's `points_once`) before its CI run
was pushed. That check is a build, then alum's parts side by side.

- **The cost:** in the conductor's log (`land/train.log`) from 12-09 22:42 on, nine trains ran it. They took 146, 425,
  110, 406, 326, 339, 382, 117 and 561 s, a mean of 312 s.
- **Every one of the nine held:** nothing was made again, and no train was made again at each merge.
- **The estimate after it:** Stage 307's `gate_here` then estimated the gate on this Mac (about 60 s more: 09:13:30
  to 09:14:31 on 12-10) and chose CI every time ("over 300 s here").

So a game train's run started six minutes after its merges, on average, for a check that changed nothing.

## 2. The design

- **The push moves forward.** `prepare(..., ref=)` gives `make_train` an `early` hook, called with the merged tip
  before `points_once`. `push_early` pushes that tip to the train's branch (`land/train`, or `land/train2` for a
  stacked train, and the tooling lane's), so CI's full gate starts beside the check.
- **No early push where CI will not run on it:** `LAND_CI=0`, no remote, `LAND_EARLY=0`, or a passed run on the same
  tree (`passed_before`), which `ci_gate` will take.
- **The tip held** (the usual case): `ci_gate` finds it in `EARLY` and waits on that run without pushing again.
- **The tip moved:**
  - **Points or records made again:** the new tip is pushed as before. preland.yml's `cancel-in-progress` per ref
    cancels the early run.
  - **A branch left out by the per-merge check:** the same; the new tip is pushed.
  - **No branch left:** `cancel_early` cancels the run once GitHub shows it.
- **Gated on this Mac** (`gate_here` chose here): the early run is cancelled.
- **Untouched:** `remade_on` (a verdict that holds on a main that moved) prepares without a ref, so it pushes nothing.
- **The cost of being wrong:** a run cancelled within the check's minutes (its build, at most about 12 runner-minutes)
  where the tip moves, which none of the nine did.

## 3. Tests (`tools/train.py --self-test`, ctest `train_self_test`)

- **`self_test_367`:**
  - (a) `early` is given the merged tip before the build and the points, and that tip is the train's;
  - (b) the points made again: `early` had the merges' tip, the train's tip one commit after it;
  - (per entry) no early push.
- **`self_test_397`:**
  - `push_early`: pushed and noted; not where a passed run will be taken, CI is off, `LAND_EARLY=0`, or the push fails;
  - `cancel_early`: cancels once the run is shown; leaves a finished run alone; returns None where none is shown;
  - `prepare`: a tip that held keeps its early run; a moved tip forgets it, and the next push supersedes it; no
    branch left cancels it;
  - `ci_gate`: an early tip is not pushed again, while another is.
- **The stacking test:** each train is prepared with its own branch.
- **The train's shape:** the self-test passes in a shallow clone on `land/train` with no `main`, under
  `GATE_PLAN_COST=median` (Stage 396's shape).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 397.1 | `push_early`, `cancel_early`, `EARLY`; `make_train`'s `early`, `prepare`'s `ref`; `ci_gate`, `gates` | done |
| 397.2 | after the land: a game train's push at its merges' time, its CI run beside the check | after the land |
