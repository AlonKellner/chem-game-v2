# TDD 416: shares measured again after the land (Stage 416)

The roadmap's T-DEV track. The user approved the design on 2026-12-12 ("Approved, land 417 and proceed with 416"). This
stage changes when an experiment's shares (Stage 332, GAME_SPEC §13.7 Each reason's share) are measured again after
its golden record moved: on main after the land, not on the branch before it. What is measured, and how, is as it was.
Every digest, record and session is as it was.

## 1. What was found

`ctest shares_drift` holds `data/shares.json` to each experiment's golden record. An experiment's measured values
must lie within a tenth of the gap of its record's report line. So a stage whose change moves a golden record (within
its readings' resolution, or beyond it with the user's approval) has to measure that experiment's shares again before
it can land. That takes some hours of CPU, so it runs on the runners (`make shares-record`).

From 12-08 to 12-12 the branches ran it 26 times on the runners (remote.yml, a `shares` command):

- **Length.** Each run took 10 to 130 minutes of wall time, typically 40.
- **Repeats.** Eight stages ran it twice or more: 316 three times; 332, 340, 341, 342, 362, 370, 404 and 405 twice.
  A merge with main moved the records again, or the first run failed.
- **Where it sits.** Each run lies on the stage's land path, after its sign-off and before `make land`. The sessions
  said so (12-12): Knob queues 413 "once the shares and ASan finish"; Flame merges main "after gravimetric's
  shares-record comes back"; Chem's 404 took 2.5 hours after its sign-off, through a train that failed on
  `shares_drift` and a measurement made again.
- **In the train.** The train makes again the golden records both sides of a merge made (Stage 359), but not their
  shares, which are "hours on the runners". So a train whose records moved could fail on `shares_drift` (404's).

The records come in a fixed order that each session found through a separate failure: the golden records, then pace's
parts (from the records' points), then the times, then the shares.

## 2. Design

1. **A pending list.** `bench/verify/shares_pending.txt` names an experiment a line (its first word; `#` begins a
   note: the branch that moved it). It is merged as a union (`.gitattributes`).
2. **The drift holds the list's experiments to D34 alone.** `chem_tool shares --drift FILE --pending LIST`: an
   experiment the list names is said `pending` and is not compared with its golden record; its shares must still be
   whole (D34). `lab::shares::pending_ids` reads the list. `ctest shares_drift` passes the list.
3. **A branch names what it moved.** `tools/shares.py pending` (`make shares-pending`) runs the drift without the list
   and adds each experiment whose golden record moved. One failing for another reason (D34, no golden record) fails
   it. The drift's message names `make shares-pending`.
4. **The train names what it made again.** `land.records_remade` (the train's records, `make remake`) runs the same on
   the merged build after making the records again, and the list goes into the same commit. A train no longer fails
   on `shares_drift` for a record it made itself.
5. **The follow-up measures them on main.** After a land, where main's list names any experiment and no follow-up is
   under way, the conductor starts `tools/shares.py follow` in the background:
   - it measures the pending experiments on the runners, from a worktree of its own at main's tip
     (`.claude/worktrees/shares-follow`), with the tip's own `tools/shares.py record`;
   - it keeps each experiment's entry with its golden record's hash at that tip in the land's cache
     (`shares_follow.json`);
   - it measures each record at most twice (a run that fails is tried once more on the next land), and its log is
     `shares_follow.log` in the land's cache.
6. **The next train writes them in.** After its merges, the train applies each kept entry whose experiment the tip's
   list still names and whose golden record the tip still has (the same hash). It writes them into
   `data/shares.json`, takes them out of the list, and makes one commit ("The train: X's shares, measured on main after
   their land"). An entry whose record moved again since is left; the list keeps the experiment, and the next follow-up
   measures it again.
7. **A smoke on the branch.** `make shares-smoke` measures the pending experiments once over on the runners, with one
   player and a minute's budget (`chem_tool shares --players 1 --budget 60`), and keeps nothing. A crash in the
   measure on the branch's code (Knob's 405 found one) shows on the branch, not on main.
8. **One chain.** `make records [APPROVED=1] [SMOKE=0]` runs `verify-record`, `pace-parts`, `times-record` (each
   `LOCAL=only REASON='records'`: the Mac's records), then `shares-pending` and `shares-smoke`.

Approval is unchanged: a reading beyond its instrument's resolution needs the user's approval before it is
re-recorded, as before.

**What it costs.** Main's shares lag its golden records by one follow-up and a train: an hour or two. Meanwhile
`shares_drift` holds the pending experiments to D34 alone, and the trust pages and reports show the shares last
measured. A measure that only crashes on main's code shows in the follow-up's log, not in a gate; the branch's
`make records` runs the smoke for that.

**Not done (YAGNI).** No train is made for the follow-up alone: its entries wait for the next train, and a list that
waits keeps main green. `make shares-record` stays, for a stage that wants its shares measured before it lands; it
takes what it measured out of the list.

## 3. Verification

- `lab_tests` "shares: the pending list names an experiment a line ... (Stage 416)": `pending_ids` takes each line's
  first word, with notes, blank lines, tabs and CRs.
- ctest `shares_drift_pending`: an experiment with no golden record passes when the list names it (said `pending`),
  fails without the list, and a list that cannot be read is refused.
- `tools/shares.py --self-test` (`self_test_416`):
  - the list read, added to (no duplicates) and taken from;
  - the drift's lines read;
  - the follow-up's bookkeeping (kept where the record is main's still, measured where not, twice at most for one
    record, none started beside one under way);
  - `apply` on a scratch repository (an entry whose record moved since left pending).
- `tools/train.py --self-test` (`self_test_416`): the train's tip with a ready entry gets one commit, and is unchanged
  where none is ready or the apply fails; the follow-up starts only where main names a pending experiment and none is
  under way.
- By hand, on a copy of the tree with beer's report answer moved: the drift said `MOVED beer: ... its golden record
  moved; mark it pending (make shares-pending)`; `tools/shares.py pending --root` named it; the drift with the list
  said `pending beer` and passed.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 416.1 | `--pending` and `--players`; `pending_ids`; the list; ctests | done |
| 416.2 | `tools/shares.py` pending, follow, apply, smoke; the train's hooks; `make records` | done |
| 416.3 | the first follow-up after a land, read from `shares_follow.log` and the train's commit | after the land |

## 5. Open

- **416.3.** The first live follow-up has not run yet: `tools/remote.py cmd` from the follow-up's own worktree, the
  entries fetched, and the next train's commit. It is read from the land's logs after the first land whose list names
  an experiment.
