# TDD 359: an experiment both sides made records of is made again, not conflicted (Stage 359)

The user, 2026-12-09: "There seem to be a lot of dev friction in general, try to analyze it and think of ways to
improve the dev cycle", then "Go with your recommendation". This stage is item 1 of the friction analysis: records by
experiment, made again only where both sides made them.

**In short:** tooling only. Every digest, record and session stays as it was.

## 1. What was found

- **An experiment's records:**
  - its golden record, readings and points (`bench/verify/ID*.jsonl`);
  - its pace floor (`data/pace.json`);
  - its time (`data/times.json`);
  - its shares (`data/shares.json`).
- **How they merged before:**
  - The three data files merged by value (`tools/merge_tables.py`, member by key). Two stages that each changed a
    *different* experiment already merged cleanly, so the analysis's first idea (a file per experiment) would add
    nothing. The cause it named, git interleaving the lines, was the jsonl records' before Stage 204's `keep`.
  - What failed is **the same experiment** made on both sides:
    - In the data files, merge_tables left git's markers. On 2026-12-09 at 10:56 Stage 340 was left out of a train
      for `data/pace.json`: 340 and main (Stage 344) had each made calorimeter's pace floor again.
    - In `bench/verify`, `keep` took ours silently. CI's `verify_golden` then held the merged build to the kept
      record by its readings. Where a reading moved past its resolution, that was found a train later. Where it did
      not, the digests stayed the other side's.
- **How often** (every merge on every branch, 12-06 to 12-09: 338 merges, two sides each):
  - 6 merges had an experiment both sides had made;
  - pace floors twice (340 with main on calorimeter; 342 with 340 on alum);
  - golden records in all 6, 1 to 22 experiments each (344's merge of main: 17);
  - a session made them again by hand afterwards: for instance 344's 17 (`d50cad00`) and 264's five (`0b4c3f05`:
    three within resolution, two beyond, approved).
- **Shares:**
  - A train failed once on ctest `shares_drift` (`b16e8a355`, 2026-12-09 00:54): 332's shares against 321's
    records.
  - A share is measured on the runners, some hours of CPU for all experiments, so no merge can measure it again.

## 2. The design

- **The `records` driver** (`tools/merge_records.py`, `.gitattributes`):
  - **`data/pace.json`, `data/times.json`, `data/shares.json`:** merged by value as before. Where both sides changed
    one experiment's entry, and not alike, one side's entry is taken whole and the experiment is marked: main's,
    since `merge_tables` puts main first. The trick: the base is given the other side's entry, so the merge takes
    main's. A mixture of two runs' figures would be neither's.
  - **`bench/verify/ID.jsonl`, `.readings.jsonl`, `.points.jsonl`:** ours kept, as `keep` did, and the experiment
    marked.
  - **The mark:** the git directory's `records_remake`, a line a file and experiment (`CHEM_RECORDS_MARK`: a probe's
    own file; Stage 357's `queue_conflicts` sets it).
- **Making them again** (`tools/land.py`'s `records_remade`, on the merged build):
  - The marked experiments that are still in the catalogue: `chem_tool verify IDS --record bench/verify --times
    data/times.json`, one run giving the golden record and the person run's time.
  - `--record` keeps a record only where every reading is within its resolution of the kept one. Where it is not,
    each experiment is tried alone against the kept record, then against each side's in turn, as a session is held to
    one side's (Stage 277). Past both sides' it fails, and the branch is left out as "records", for the user, as
    before: never approved here.
  - Then the pace floor: `tools/pace_survey.py` on those experiments alone, then `check_pace.py --update` (new:
    `--record` for those experiments, the others kept), then a parted experiment's parts (`--make-parts`).
  - Committed as the branch's: "Stage N: IDS's records made again on the merged build ...".
- **Where it runs:**
  - **The train** (`make_train`): after a branch's merge marked experiments, before Stage 310's points check.
  - **`make pre-land`:** the same.
  - **A worktree:** `make remake` (`tools/land.py remake`) makes them and empties the mark, for a commit. The gate
    (`gates.sh`'s `goldens_unchanged`) fails while the mark stands and says so.
- **Shares are not measured again.** A share both sides changed is main's, and `shares_drift` holds it to the merged
  record on CI, as before.
- **Merges read main's attributes** (`land.attrs`; the train's tip in the train): whatever the branch's own
  `.gitattributes` says. Main's rules are the newest, and main's drivers are the ones registered. A branch from before
  this stage (or before 358's drivers) merges by them on the train without merging main first. Before, only a branch
  with no `.gitattributes` at all read main's.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 359.1 | `merge_records.py`; `.gitattributes`, `setup_git.sh`; `check_pace.py --update` | built |
| 359.2 | `land.records_remade`, `remake`; the train's and pre-land's step; the probe's mark; `make remake`; the gate's line; main's attributes | built |
| 359.3 | Replayed on 340's merge of main (2026-12-09) | see §4 |
| 359.4 | The user's sign-off | |

## 4. Tests and evidence

- ctest `merge_records_self_test`:
  - each side's own experiment kept;
  - one both changed taken whole from main's side;
  - alike on both sides, merged once and unmarked;
  - a removal kept;
  - a golden record's readings: ours;
  - marked once.
- ctest `merge_drivers` (`tools/test_merge_drivers.sh`, a real merge in a scratch repository):
  - pace floors both sides made for calorimeter, and each side's own for alum and ksp: no conflict, calorimeter
    main's;
  - a golden record both changed: ours;
  - exactly the two marked.
- ctest `land_refresh` (`land.py self-test`):
  - `records_remade`'s runs in order: the build, one verify of the catalogue's marked experiments, the pace survey of
    those in `pace.json`, `--update`, a parted one's parts;
  - committed;
  - a move beyond the resolution: nothing committed;
  - a record beyond the kept one's resolution and within main's: made against main's;
  - an experiment not in the catalogue: nothing run.
- **The replay:** 340's tip before its merge (`fcbfc6a1`) merged with main of that time (`c1125df1`), by this
  stage's attributes:
  - the merge is clean (it conflicted on `data/pace.json` in the train);
  - marked: calorimeter (pace floor and golden record) and copper_cycle (golden record);
  - re-made on the merged build (4 min on a loaded Mac, the build included):
    - **copper_cycle:** beyond its resolution of the kept record (340's: its report's answers 0), and within main's
      (344's worked answers, 0.4991 and 99.82). So the first version, held to the kept record alone, would have left
      340 out wrongly. Each side's record in turn was added for this.
    - **calorimeter:** beyond both sides' (against 340's: 5 commands recorded, 7 run; against main's: 171 readings,
      up to 150 resolutions). It is the two behaviour changes together, 340's hand and 344's answers, which Chem took
      to the user by hand (`a32a919e`). The train would leave 340 out for it, naming the readings, at once instead of
      as a conflict.

## 5. Open

- **Cost on the train:** a marked experiment is played about three times on the Mac, on the train's path: its strict
  run, its person run and its pace survey. That is a minute or two for most experiments, and longer for alum's
  parts. It happened on 6 of 338 merges in three days, and before, each case cost a session a round trip by hand.
- **Shares** are still found stale by CI's `shares_drift`, and measured again on the runners by hand (`make
  shares-record ID=...`).
- **A merge by hand** in a worktree reads the branch's own attributes, so a branch from before this stage merges main
  the old way that once. The train and `make land`'s probe read main's.
