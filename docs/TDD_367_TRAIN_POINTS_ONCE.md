# TDD 367: a train's points checked once on its tip, not at each stage's merge (Stage 367)

Dev tooling for the land train, from the friction measured on 2026-12-09: a train's making took half an hour.

**In short:** tooling only. Every digest, record and session stays as it was.

## 1. What was found

- **The train is made in a scratch worktree** (`tools/train.py`'s `make_train`, `.claude/worktrees/train`): each queued
  branch merged in turn on main's tip.
- **After each branch's merge**, Stage 310's `land.points_remade` checked the parted experiments' points:
  - which are in doubt (`parts_in_doubt`: no side has both the merged points and the merged lab) is git alone, and
    cheap;
  - once the train carries a change of the lab, nearly every later merge has them in doubt;
  - for each such merge: `make -s core` (waiting for this machine's slots, 0 to 227 s; the build 7 to 171 s), then
    `chem_tool verify ID --check bench/verify --part K` for every part (about 1.5 to 2 minutes).
- **The cost:** the 11-stage train of 2026-12-09 (`623d7599f`, Stages 354 to 361) took 30 minutes to make, 13:33 to
  14:03 (`land/train.log`): 2 to 6 minutes a stage, nearly all of it this. No point failed to hold on any of them.
- **It is paid again:** a train that fails is made again (its culprit left out, or halved), so the same half hour
  comes back each time.
- **Stage 359's `records_remade`** (where the merge driver marked an experiment both sides made records of) did the
  same at a merge: a build and the experiment played. It is rarer.

## 2. The design

- **During the merges** (`merged_train`), no build and no check. Each carried entry keeps:
  - its doubt set (`parts_in_doubt` on its merge, against the train so far and the branch);
  - the experiments its merge marked for records (Stage 359's mark).
- **Why the union is enough:** an id not in any doubt set had, at every merge, a side with both its points and its
  lab: the branch (held by its own gates) or the train so far. Followed back from the tip, that ends at main, at a
  branch, or at an id that was in doubt at an earlier merge.
- **After the last merge** (`points_once`), where the union is not empty:
  - **one** `make -s core` on the train's tip;
  - the marked experiments' records made again once (`records_remade`, the build reused): held to the kept record,
    else to main's tip's or any carried branch's, each distinct record tried once;
  - the rest of the union checked by their parts (`points_checked`, the old check, its parts side by side); one made
    again above needs no check, since its points were made on this build;
  - **one** trailing commit for what was made again: `The train: IDS's points and pace parts made again on the
    merged build (each record within its readings' resolutions)` (with `IDS's records and ...` where records were
    made). Where everything held: no commit.
- **Where it cannot be made right on the tip** (a record beyond its readings' resolution, or the build failed), the
  train is made again the old way (`make_train(..., per_entry=True)`), one line in the log. Only the entries the
  first making carried are merged again. The per-entry check leaves out the branch whose merge moved it, as before.
- **The trailing commit, and what reads the train's history:**
  - Its subject never starts with `Merge Stage`, so `ci.train_stages` (the train's stages on CI),
    `ci.landed_stages`, `ci.lands_since` and `worktrees.py` read only the merges, as before.
  - The versions: the merges' commits give them; the commit changes only `bench/verify`, `data/pace.json` and
    `data/times.json`.
  - `prefixes` (Stage 337's culprit search): the last merge's prefix is the tip when only `The train: ` commits
    follow it. Before, `culprit_of` would have found the tip not a merge and halved the train.
  - `land_train`: main is pushed to the tip with `--atomic` as before. Each branch is moved to its own merge, which
    does not hold the trailing commit; that is main's.
  - A stacked train (Stage 309) is made on the tip, commit and all.
- **One build for the check and the gate:** Stage 307's estimate (`make core`) and the fast tier build the same tip
  in the same scratch and build tree (`native/build-core`), with nothing reset or cleaned between them. So the gate's
  build finds the check's done. `LAB_SPARSE` and `LEVEL` are read when tests run, not when they are built.
- **Unchanged:**
  - Stage 277's sessions re-record (`rerecord`) stays at each merge: it is rare, and a mechanism of its own;
  - a pre-land (`land.py pre`) checks its one merge as before (`points_remade`, now `parts_in_doubt` and then
    `points_checked`).
- **`LAND_POINTS_ONCE=0`:** at each merge, as before Stage 367.
- **Expected saving:** a train of N stages that carries a lab change paid about N builds and N checks (2 to 6
  minutes each). It now pays one of each, about 2 to 8 minutes in all, the wait for slots included. The 30-minute
  train above would have been made in about 5. The saving comes back on each remaking after a failure.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 367.1 | `land.points_checked`, `committed` and `records_run` split out of `points_remade`; `records_remade(build=False)`; a side's record tried once | built |
| 367.2 | `train.make_train` -> `merged_train` (doubt and marks collected) + `points_once` (one build, one commit); the per-entry fallback; `LAND_POINTS_ONCE`; `prefixes` past the trailing commit | built |
| 367.3 | The docs: WORKFLOW's "Landing", ARCHITECTURE, CHANGELOG | built |
| 367.4 | The user's sign-off ("Approved": 365-368 signed off together, 2026-12-09) | done |

## 4. Tests

- ctest `train_self_test` (`train.py --self-test`, `self_test_367`), on a throwaway repository: three branches, each
  merge's points put in doubt by main's lab and theirs, a fake build and fake parts:
  - **(a) all hold:** one build, each id's parts once (`alum`, `ksp`), three doubt lines in the log, the tip the last
    merge (no trailing commit);
  - **(b) alum does not hold, within its resolution:** made again once; one trailing commit `The train: alum's points
    ...` whose parent is `Merge Stage 3`; every entry carried. `ci.train_stages` still reads 1, 2, 3. `prefixes` puts
    the tip as the last merge's prefix and the merges below it as the others';
  - **(c) beyond its resolution where stage-2's merge is in:** one log line, the train made again per entry (four
    builds: the tip's, then one a merge); stage-2 left out as `records` with what moved; stages 1 and 3 carried; no
    trailing commit. With `per_entry=True`: a build at each merge, as before;
  - **(d) no doubt** (the branches and main change docs only): nothing built, nothing checked;
  - **(e) records:** two merges' marked records (and a branch's not carried: left alone) made again once on one
    build, `alum` in doubt checked after them, one commit for both; a build that fails: nothing committed, said as
    the build's.
- ctest `land_refresh` (`land.py self-test`):
  - Stage 310's and 359's cases unchanged (`points_remade` through `points_checked`);
  - a side whose record was tried already is not tried again.
- Both self-tests run without `gh` on the PATH, with `GITHUB_REPOSITORY=o/r`.

## 5. Open

- **A culprit search on a train whose points were made at the tip** bisects merges whose prefixes lack that commit.
  An experiment's part entry could then fail at a prefix for its stale points, and be laid on an earlier branch. It
  takes a train that fails on CI in a part of an experiment an earlier merge put in doubt; not seen. The per-entry
  making (`LAND_POINTS_ONCE=0`) gives every prefix its own points, if it is ever met.
- **The fallback's cost:** a record beyond its resolution on the tip means the train is made twice, the old way the
  second time. That is today's half hour, plus one check. It is what a record that moved needs anyway (the user's
  approval).
- **A pre-land** is one merge and is unchanged; its build and check are its own, before the sign-off.
