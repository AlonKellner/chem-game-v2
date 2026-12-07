# TDD 285: CI spent once on what lands (Stage 285)

The user's dev-pains stages (2026-12-07): 283 (slots up front) and 284 (clear outcomes) landed, then 282. Stage 285
was approved as "the long tier on every push, measured, rolled back if spend rises". It was measured before it was
built, and the measurements argued against it. The user then chose "Cut the waste": CI spent once on what lands.

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. What was measured (2026-12-07)

**The long tier on push, as approved:**
- **Its cost:** a full gate's shards take about 65 runner-minutes on a change that reaches widely, against about 11
  for the commit gate, so the long tier is about 50 runner-minutes. About 7 pushes an hour are gated. If half reach
  widely, CI's spend rises by roughly half.
- **Its gain:** of 12 failed pre-lands over 2.5 days (200 runs), failures were found in 9 (the other 3 failed
  outside ctest). 3 failed in the long tier alone: `lab_tests.recorder.1.*` (25 to 84 s each) and
  `lab_tests.experiments_e.1` (32 s), twice. 2 failed in both tiers. The rest failed in fast entries on the merge
  with main, or in records.
- **Its reuse:** the pre-land could not take the push runs' results. A GitHub cache is readable only by its own
  branch and the default branch, and `land/<branch>` is neither.

**The waste instead** (`tools/ci.py usage --since 2026-12-07T11:00:00Z`, after the train landed):

| workflow | runs | runner-h | superseded-h |
|---|---|---|---|
| preland | 17 | 13.1 | 9.0 |
| verify-main | 2 | 7.0 | 0 |
| stage | 36 | 5.0 | 0 |
| main | 6 | 3.2 | 0 |
| all | 62 | 28 | 9.0 (32 %) |

The superseded hours were pre-lands whose merge never landed. They came from:
1. **A pre-land run again because main moved while it ran** (Stage 119's rounds). 289's ran twice, 46 then 67
   runner-minutes. Under the train this buys nothing: the train gates the land on the main it lands on.
2. **The train's full gate after a session's pre-land**, starting over because it could not read the pre-land's
   gate state. 282's pre-land took 72 runner-minutes, then its train 74. 283 and 284's pre-lands came before their
   train too.
3. **Refreshes** were not among them. Since Stage 276, a refresh under the train pushes nothing to CI.

**The sweep in parts**, from the measured costs under the sanitizers:
- No `chem_tests` sweep entry is long. The longest `chem_tests` entry is `column.2` at 20 minutes, one sequential
  simulation of an hour with no loop to share among parts.
- The longest entries overall are `lab_tests.controller.4` (21 minutes), `lab_tests.demo_record.1` (32 minutes, a
  fixture's setup) and `column.2`.
- Nothing was parted.

## 2. Design

- **A pre-land under the train runs once** (`tools/land.py` `pre`: one round when `LAND_TRAIN=1`):
  - after its verdict, if main moved meanwhile, `moved_on` checks whether the branch still merges with the new main
    (`merge_conflicts`: `git merge-tree --write-tree`, no worktree);
  - it prints "still merges cleanly", or the files in conflict;
  - CI is not asked again.
- **A train's gate starts from its branches' pre-lands** (gate.yml, its plan and verdict jobs, on `land/train*` at
  the full level). `tools/ci.py train-states SHA TREE DIR`:
  1. reads the train's stages from its commits since main (`train_stages`: `Merge Stage N:`);
  2. takes each one's last passed pre-land run on `land/stage-N` (workflow `preland.yml`);
  3. downloads its gate state, the artifact `gate-state-<tree>-full` (Stage 192 uploads it for main's gate);
  4. joins it to the run's own (`tools/gate_cache.py union`).

  The union adds an entry's passing keys, the newest first, at most 16, and takes none away. A key is a hash of what
  the entry reaches, so a pass under it stands on any tree where that is the same. The train then runs what its
  pre-lands did not pass on what it reaches: chiefly what main changed since. The verdict joins them too, so the
  train's own state artifact, which main's gate starts from after the land, keeps them. The step ends `|| true`: an
  outage of the API leaves the train's gate as it was, never failing it.
- **The queue's every change is noted** (`tools/train.py` `note_write`, from `Queue.__exit__`) in `land/queue.log`:
  - its time, pid, command and working directory;
  - the branches before, and after with their tips;
  - a week kept.

  Stage 278 once left the queue while on its way, and nothing said who took it out.
- **A pre-land keeps the train's outcome**: `pre_once` keeps every `train*` key of the branch's state, as it keeps
  `ci_sha` and `ci_shas`. Before, it reset them, so `make land-status` and the banner forgot a branch's last train.

## 3. Tests

- `land_self_test`: `merge_conflicts` on a repository of its own, clean and in conflict.
- `train_self_test`: the queue's notes, two changes noted and a write that changes nothing not noted.
- `ci_self_test`: `train_stages` from a train's messages, and `train_states` with its lookups given: a stage with a
  passed pre-land joined, one without skipped.
- `gate_cache_self_test` (`tools/test_gate_cache.py`): `union` adds theirs before ours, takes a new entry, keeps ours,
  and adds nothing a second time.
- **On CI**: a probe, main merged with this branch under "Merge Stage 289: probe" pushed to `land/train-probe-285`
  (run 47863774483, passed in 3 minutes on one shard). Its plan job joined Stage 289's pre-land state (run 47854046879): 2,660 passes added, 31 entries
  to run, 2,085 unchanged since they passed.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | Measured: the long tier on push, CI's waste, the sweep | done |
| 2 | A pre-land under the train runs once; a merge check where main moved | done |
| 3 | A train's gate from its pre-lands' states (train-states, union, gate.yml) | done |
| 4 | The queue's notes; a pre-land keeps the train's outcome | done |
| 5 | Measured again a day after the land: `tools/ci.py usage` (superseded share, the trains' runner-minutes) | after the land |

## 5. Open

- **What the train still runs:** entries that main's changes since the pre-land reach. Where a stage lands right
  after another that changed a hub header, that is most of them.
- **The pre-land's own CI run** remains the verdict before the user's test. A pre-land could instead stand on a
  branch's last per-push gate plus a merge check. That trades a verdict on the merge for less CI. Left to the
  user.
