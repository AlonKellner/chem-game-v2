# TDD 631: the approvals say who moved each record, and what moved first (Stage 631)

**In short:** `make approvals` names, for each list, the stage that moved its record, and ranks what moved.

- **The mover.** A list used to name only who made the record again. After a merge with main or on a train's tip,
  that was rarely the stage whose change moved the readings. Each list is now attributed from git:
  - **Landed:** the commit on main's first-parent line that changed the record; that commit's stage.
  - **Not landed:** the branch's own build, the record held to the merge base with main. A record made in the
    branch's worktree and not yet committed is read from that worktree.
  - **Several candidates:** when a train's records commit made the record again after several merges,
    `make approvals BISECT=n` finds the merge that moved it on GitHub's runners. It runs a binary search: one run per
    step, each step building the merge with the record from before it.
- **The rank.** Each list compares its two records as `chem_tool` does (record.cpp's `record_compare`). A reading's
  moves across the steps collapse to one line (its worst, and the steps it moved at). Readings are ranked in this
  order, and the lists are ordered the same way:
  1. the experiment's own measured quantity: its report's answers and its results' quantities (`*` beyond its
     resolution, `=` within it, shown either way);
  2. a warning or danger newly fired (`!`);
  3. a move past ten of its resolutions (`#`, `APPROVALS_BIG`);
  4. readings beyond resolution but within ten of it (`-`, the first few); the rest only counted.
- **The inbox's sign-off evidence** carries each list's ranked lines and mover instead of the first 20 lines of
  `chem_tool`'s table.

No behaviour of the lab changes, and no record does.

This is item 1 of the dev-cycle backlog the user approved through the Inbox (2026-12-20). The Inbox asked for it to
be shown to the user rather than signed on their behalf.

## 1. What was there (2026-12-20 15:50)

- **The lists:** 36 waited, 765 lines.
  - 32 were made by stage-589's merged build ("made again on the merged build"); their merge brought in Stages 607,
    616, 583, 613, 608, 595, 618 and 606. Each list named stage-589 alone, and whether 589 or a stage merged into it
    had moved the readings was not said.
  - Each list showed `chem_tool`'s table: the 20 worst readings, each once per step. alum's 20 lines were seven
    readings repeated over its steps; dumas's were mostly the times of a warning that fires 699 times.
- **Nothing ranked the lists.** freezing_point's water, whose freezing it measures, came 4.2 °C lower: 41.6 of its
  resolution. That list stood seventh, behind alum's bath ice, which is no answer of alum's.

## 2. What changes

- `tools/approvals.py`:
  - `attributed(entry)`: landed (the first commit on main's first-parent line after the list's head that changed the
    record; a merge's own stage, or a train's records commit's merges since the record last changed), branch, or
    unknown.
  - `ranked(old, new, measured)`: `moves` mirrors `record_compare`, including `resolutions_between` for a relative
    reading; `notices` counts each level's notices by each command; `measured_of(tutorial)`.
  - `judged`: the attribution is kept in the list's file once landed (a bisect's result too); the ranking is kept
    beside the hashes of the two records it was made from.
  - `show` puts the lists in rank order; `--full` (`make approvals FULL=1`) shows every big move.
  - `brief` gives the inbox's evidence.
  - `bisect(which, run)`: a binary search over the merges, all lists that share a step's commit in one run.
    `on_runners(commit, ids, old)` makes a detached worktree of the commit, checks out the records from before as
    edits, runs that commit's own `tools/remote.py cmd --build chem_tool` (`chem_tool verify` for each item, no record
    written), and reads each item's verdict.
  - `listed(..., id=)`: the experiment is kept with the list (`tools/land.py`'s `later`, `tools/records_fan.py`).
- The Makefile's `approvals`: `FULL=1`, `BISECT=n|all`.
- `tools/inbox.py`: a sign-off's approvals evidence holds each list's mover and ranked lines.

## 3. What was checked

- `approvals.py --self-test`, both parts. The new part covers:
  - a pair of records ranked: an answer, a result's quantity collapsed over two steps, a warning newly fired, a big
    move, one beyond resolution within ten, and the shifted notices;
  - a scratch repository with a land alone (Stage 1), a train's records after two merges (Stages 2 and 3), a branch
    not landed, and an unknown head;
  - the bisect with a stand-in runner: one step at Stage 2's merge; Stage 3 named and kept; not run again;
  - `verdict` on `chem_tool verify`'s outputs.
- `inbox.py --self-test`.
- The real lists (2026-12-20 15:52): the 32 stage-589 lists are attributed to Stage 589's land (26a3d5df7). The record
  was changed on main's line by that merge alone; main's golden records before it are checked on main's build. The three
  lists of stage-615 and stage-620 are attributed to their own builds; 620's uncommitted record is read from its
  worktree. The first pass took 32 s; once landed lists are cached, a pass takes 1.5 s. The order begins:

  | Rank | Experiment | Why |
  |---|---|---|
  | 1 | freezing_point | `*` water celsius −0.148 → −4.31 °C (41.6×) |
  | 2 | heating_curve | `*` ice celsius 4.54 → 4.20 (3.35×) |
  | 3 | titration | `*` flask pH 7.123 → 7.090 (3.28×) |
  | 4 | rate | `*` hot celsius 60.49 → 60.32 (1.69×) |
  | 5 | magnesium_oxide | `#` crucible celsius 2808 → 1214 °C (15,900×) |

- One live step on the runners: `on_runners` at Stage 585's merge (79e540fa4), torricelli against the record before
  the train's records commit 53c0cadc3 (see §5).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 631.1 | Lists ranked: the answer, a notice newly fired, past ten of its resolution; the lists in that order | done |
| 631.2 | Lists attributed from main's first-parent line, a branch's own build, or unknown | done |
| 631.3 | A train's lists bisected on the runners (`BISECT=`) | done |
| 631.4 | The inbox's sign-off evidence holds the ranked lines | done |

## 5. The live step

`on_runners("79e540fa4", ["torricelli"], "53c0cadc3^1")`: one step of a real bisect. Stage 585's merge is the last
before the train's records commit 53c0cadc3, which made torricelli's record again. The step ran on the runners
(run 50652290393: the build and verify took 31 min, most of it waiting for a runner).

- **The verdict:** beyond, as it should be. The step reads `chem_tool`'s report from the run's files:

  ```
  MOVED      torricelli: A READING MOVED BEYOND ITS RESOLUTION (29 readings moved, the most by 26.8 of its resolution)
    1    step 2: Take dish mercury l g                               634.655276       634.387469        26.78
    1    step 2: Take jar celsius                                    2.38428673       2.25296305        1.313
  ```

- **Two first tries gave no verdict.** The command built `core` (the Mac's make target, not the runners': now
  `chem_tool`). Then it verified without `--check bench/verify`, which holds a run to no record. A step with no
  verdict now says why: its run's last lines, and that `tools/remote.py wait RUN` fetches it later (the third
  try's wait met GitHub's secondary rate limit, and its files were fetched afterwards).
- **The search's length:** torricelli's record on main went unchanged through 25 lands (Stages 569 to 585) before
  that train made it again. A full search would be five such steps, about five builds on the runners.
