# TDD 337: a stage's failure stays its own (Stage 337)

The user, 2026-12-08: "there are many cases where the bugs introduced by one stage make the landing process inefficient
for everyone, blocking everyone else ... To keep things moving instead of grinding to a halt once something is wrong?"
Of the mechanisms proposed (A: gate on what is new to main, B: find a failed train's culprit instead of halving, C:
retry once to tell a flake, D: trains before main's runs on the runners, E: the sanitizers on a train), the user
chose A and B as one stage.

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. What was found (2026-12-08)

- **A train failed whole for one branch.** 308's test leaked CI's environment; 302's reset switched side-by-side off
  (`shadow.12`). Each time the train was halved: another full CI round of 25-30 minutes, two where the culprit was in
  the second half, for every branch in it.
- **Main red stays red for every train.** Stage 313's overflow (`lab_tests.refraction.8`, its O2 check reading a bar's
  `MORE.y` as a flame's) has failed main's sanitizers since 1efd910b1 (17:48), and verify-main's
  `lab_tests.optics.11.0` since then too. Any train whose gate runs such an entry fails on it, and is halved for it,
  blaming branches that had nothing to do with it. (Main's release gate on 7b91b015c failed on a shard that could not
  unpack its kit, a runner's failure, not on 313's entry: `ci.py failures` tells them apart.)
- **A busy machine was told as moved readings.** At 22:17 and 22:22 the train left Stages 321 and 333 out as
  "records" ("its sessions' readings ... moved beyond their instruments' resolution ... make pre-land APPROVED=1"):
  the records' merged build had waited 300 s for the slots and was refused (`make core`, Error 75). Nothing was
  compared. Chem's and Pan's sessions found it; folded in here.

## 2. The design

### A. Main's known failures (the train gates on what is new to main)

- `ci.py known [SHA]` (`known_failures`): for each of main's verifications (`main.yml`: its gate after a land and its
  sanitizers' short tier; `verify-main.yml`: the sanitizers' full run), the newest finished run on main up to SHA. If
  it failed, each entry it failed on is main's known failure, traced back through main's earlier runs (15 at most) to
  the first in a row that failed it and the last that passed it (in any tree: a run that did not run it, its pass
  cached, is read past). Each comes with the stages landed between: among them, the one that broke it.
  - 687c5f7d1: `refraction.8` since 1efd910b1, last passed at 5d3e8b265, Stages 305, 306, 313, 301, 304, 330 between;
    `optics.11.0` the same.
- `ci.py failures RUN` (`run_failures`): what a gate's run failed on: each tree's failed entries from its shards'
  results artifacts (`results-<tree>-<level>-linux-<i>`: what ran, what passed; one never reached is failed), and
  whether that is all: every failed job a shard whose only failed step is `run` (ctest) or the verdict (`merge`,
  `verdict`), and every shard that ran left its results. A build, the Godot suite, goldens changed, a shard that could
  not start: not entries alone. A finished run's read is kept (`~/Library/Caches/chem-game-v2/ci_failures/`).
- `train.forgiven`: a gate's failures are let past when they are entries alone and every one is main's known failure.
  Main's first failing it over `LAND_KNOWN_MOST_H` (24) hours ago, it counts again: the fix is owed, and a train on it
  fails as before. `LAND_KNOWN=0`: none let past.
  - CI's full gate (`ci_gate` -> `ci_forgiven`): a failed run let past is "ok" to the train.
  - The local gates, the fast tier and the full gate here (Stage 307): `gates.sh` writes ctest's results where
    `GATE_RESULTS_OUT` says (`gate_cache.py --results-out`, as a CI shard's); `local_failures` reads them and the
    log's table (ctest the only gate that failed).
  - A train landed past them says so in the log and its branches' outcomes (`train_known`). `make land-status` lists
    main's known failures, each with its stages.
- Matched by the entry's name, not by its failure's message: a memory error's message differs between the release
  tree and the sanitizers', and between runs. The risk, a second regression in an entry main already fails, is held
  to the day an entry is known.

### B. A failed train's culprit, found here

- Where a train of two or more fails on entries alone (`train_failures`: its local gate's results, or CI's run), the
  entries new to main are run here (`probe`: built on the train's scratch tree, where only what differs builds again;
  `LAB_SPARSE=1` as CI's full gate; the slots waited for, `LOCAL=only`: the train is every waiting stage's) first on the
  train's tip, then bisected over its merges (`prefixes`: the first-parent `Merge Stage N` commits). The first merge
  they fail on is that branch's: it leaves the queue ("failed", with the entries, CI's log and the probe's), and the
  rest are made a train again at once (`conduct_once`: on CI, the entries they passed are cached; one round, not a
  round a halving).
- Halved as before where the entries pass here (Linux's alone, or a flake: C's), a probe cannot run (the build fails,
  an entry is not found here), the tip's run takes so long that the bisection would pass `LAND_CULPRIT_MOST_S` (900 s),
  the search passes twice that, or more than entries failed. `LAND_CULPRIT=0`: halved always.
- Two culprits in a train: the first is found and left out, the second fails the next train and is found there.

### The records' build

- `land.records_env`: the build the sessions and points are re-made on runs under `LOCAL=only` (records are this
  Mac's): it waits for the slots, never refused for a busy machine.
- A failure of that build (`land.build_failed`) is its own: the train leaves the branch out as "failed" with a build
  hint ("failed", not a new outcome: a waiter on an older branch's tools knows no other name, and would wait on), the
  pre-land says "build". Never the approval's hint.

## 3. Tests

- `tools/ci.py --self-test`: a job's own name; shards' results as failed and ran entries; a run's failures, entries
  alone or not (a goldens step, the Godot suite, a shard with no results); main's known failure traced back across a
  cancelled run and a run that did not run it, to the run that passed it, with the stages between.
- `tools/train.py --self-test`: `forgiven` (more than entries, one new, one past its hours, none); `main_known`'s
  expiry; `local_failures` and `local_forgiven`; `ci_forgiven`; `culprit_of` (the culprit last, first, alone; none
  where the tip passes here; halved where too long or a probe cannot run); `culprit_search` looks for what is new to
  main alone, and halves where more than entries failed; `settle` leaves the culprit out with its entries and makes
  the rest a train at once, and halves where none is found.
- On GitHub's real runs: `ci.py known 687c5f7d1` gives `refraction.8` and `optics.11.0` (above);
  `ci.py failures 48145338821` (main on 7b91b015c) is not entries alone (a shard's kit not unpacked); main's sanitizers
  on 687c5f7d1 (48156841347), `refraction.8` alone, is let past.
- `probe` run for real on a tree of this branch: a pass, and an entry not found here ("error").

## Open

- C (a failed entry run once more before it counts) would let a flake pass without a halving; a flake now halves, as
  before.
- A failure of the Godot suite or of a build is not looked into: the train is halved.
