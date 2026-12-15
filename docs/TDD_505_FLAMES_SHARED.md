# TDD 505: the flame fields are solved once, for GitHub's builds too (Stage 505)

The next dev-cycle bottleneck after Stage 503, at the user's "Approved, land 503 when it passes and proceed to the
flame fields bottleneck" (2026-12-15). T-DEV.
**In short:** no behaviour of the lab changes, no record and no flame does. A change to the flame solver was solved
again by every build on GitHub that met it, some 40 minutes each. Its rungs are now put in a store in the repository
before a runner is asked to build them, and every build takes them from it in two seconds.

## 1. What was found

- **The last train took 76 minutes; the median is 23.** Its build job ran 63 minutes and its Godot job 50, of which
  43 and 41 went on solving the flame fields Stage 488 made finer (46 rungs).
- **From 12-14 18:30 to 12-15 12:00, 25 builds on GitHub solved them**, 521 minutes of 3,854 that build jobs took in
  all (14 %); four more, 73 minutes, were cancelled on their way.

  | The fields | Builds that solved them | Minutes of solving |
  |---|---|---|
  | Stage 481's (44 rungs) | 16: 6 of the trains', 4 branch gates', 2 of main's, 4 others | 210 |
  | Stage 488's (46 finer ones) | 9: 4 branch gates', 3 of the trains', 2 of main's | 311 |

- **They were solved already.** Both stages' rungs were in this Mac's cache, some from the runners, before their gates
  ran. Nothing sent them to GitHub.
- **Why each build solved its own:** GitHub's caches are a branch's own and main's. A branch's gate, then its train
  (another branch), then main each start without them, each in two or three trees (core, the extension, the
  sanitizers'), and every other run that merges main before main's builds end lacks them too.
- More are coming: the burners' track (T-BURN) changes the solver or its data in most of its stages, and any edit of
  the core's `math.cpp` solves every rung again too.

## 2. The design

- **A store in the repository**: `refs/store/flame-rungs`, one commit with no parent, a file a rung (90 kB, some 4 MB a
  version of the solver), 300 at most: the longest since shared goes first. It is no branch: no
  workflow runs on it and no clone fetches it. A push replaces it whole and is refused where another came first (it is
  then read again), so two sessions sharing at once both stay.
- **Shared before a runner builds** (`tools/flame_fields.py`, `share_here`): `make remote-check` (the branch's gate),
  `make remote` and `make land` share this tree's rungs first. Where the solver's sources, its generator and
  `data/flame.json` are as they were at the last share, nothing is built or asked: a hash of seven files.
- **What nobody has solved**: `make remote-check` solves it on the runners first, once (`make flame-fields`, a column a
  shard), then asks the gate; `make remote` and `make land` say so and go on.
- **Taken by every build** (`setup-linux`, `setup-mac`: wherever the compiler cache is restored): the store's rungs the
  restored caches lack, into the generator's directory. It never fails a build: what it cannot read, the build solves.
- **A wrong rung cannot pass for another's**: its name is the hash of what it is made of (Stage 481), and the weekly
  uncached run solves every rung and stops where a kept one differs.
- `chem_flamegen --held`: the files its cache holds of this source's and data's rungs.

**Set aside:**
- **The rungs in the repository's tree**: 4 MB more in its history at each change, for ever.
- **A run on main that saves GitHub's cache for all**: a restore by prefix takes a branch's own older entry first.
- **The runners writing to the store**: every gate's token would need to write to the repository.

## 3. What was checked

- **The real rungs**: shared from here (44, then Stage 488's 46), taken into an empty directory in 1.4 and 2.4 s; the
  generator then solved none (0.1 and 0.3 s) and wrote the bytes this Mac's builds hold (`0861f61c...`, `ce57f4f8...`).
- ctest `flame_fields_self_test`, on a repository of its own: no store yet; shared, taken, the bytes the same; held
  already, nothing pushed; the longest since shared dropped, a tree's own never; another's push in between, both kept;
  no history; a store not there: the build goes on; nothing done where shared; a failure said, its caller not stopped.
- ctest `flamegen_self_test`: the rungs held, none of a cold cache's, a column's two.
- The self-tests of `commit_gate.py`, `remote.py` and `land.py`.
- **The first gate failed in its first job**: `stage.yml`'s `decide` checks `commit_gate.py` out alone, and it imported
  the store's tool at its top; landed, every branch's gate would have failed so. It is imported where it is used, and
  `commit_gate.py --self-test` now runs a copy of the file alone.
- **On the runners** (the branch's gate on c95b6f906, run 49537771132): the Godot job, its directory still empty, took
  all 90 of the store's rungs in 0.8 s; the build job, whose restored cache held them, took none in 0.5 s. Both solved
  0. The Godot job ran 5.6 minutes and the build job 2.7, where those that solved Stage 488's fields had run 30 to 63.

## 4. Open

- **505.1** After the next change of the solver lands: its builds' logs say 0 rungs solved
  (`~/Library/Caches/chem-game-v2/wip/stage-505/survey.py SINCE` counts them).
- **505.2** Two branches that both changed the solver or its data meet in a train as rungs nobody has solved: that
  train's builds solve them, as before. The conductor could solve them first.
- **505.3** The Windows smoke (`smoke.yml`) does not read the store: it solves after each change.
