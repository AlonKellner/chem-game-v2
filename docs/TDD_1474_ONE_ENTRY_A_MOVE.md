# Stage 1474: the approvals, one entry a move

Tooling only (`tools/approvals.py`, `make approvals`): no behaviour, record or limit moves, and nothing is approved by it.
Asked by the Inbox, 2026-12-25; its four rules, and Critic's findings from the same evening.

## 1. What was wrong

461 lists waited for the user on 2026-12-25. A list is written each time a record is made again and its reading moves
beyond its instrument's resolution (Stage 597), and none was ever replaced:

- 367 were of branches not on main; Stage 1042's alone 110, one experiment of it up to 5 times;
- on main, the same move stood several times: from the branch, from each train that carried it, from another branch that
  had merged main;
- some were of builds that never landed (Critic: five, one of them copper_cycle's 44.6 to 54.95 C);
- the stage named was often wrong (Critic: `heating_curve` blamed 648, it was 766; `triiodide` 1192, it was 712). A merge
  may bring an older record back and its train make the newer again; both looked like moves.

## 2. What it does now

The user sees **what main's record moved by**, one entry for each experiment and landing.

- **A move** is a commit of main's first-parent line whose record is beyond a reading's resolution of each of the last eight
  that main had (`movers`). It is compared with the last such, so a record brought back by mistake is neither a move nor
  what the next is compared with. A merge's record that its own train's records commit made good at once never stood.
- **Each list is placed** (`placed`): *shown*, its stage on main and main's record moved with it; *waits*, its stage not
  landed: out of the list and out of the banner, one line says how many wait on which stages (`ALL=1`: each); *superseded*,
  landed, but main's record did not move with it; *withdrawn*, no branch of its stages is left.
- **A branch's list of an experiment replaces its older ones.** Several lists of one move on main are one entry, the landing
  stage's own first. A move taken (`DONE=`) is not asked again by another list of it.
- **A stage landed inside another** counts as landed: main holding its branch's tip is enough (`held_whole`).
- **The mover** is the stage whose merge moved the record. Where a train's records commit did, the one stage among the
  train's that listed this very move, else all of them, as before (`BISECT=` finds it).
- **Nothing is deleted**: `superseded/` and `withdrawn/` hold what is put aside, each with its reason (`aside`).
  `make approvals DROP=N WHY='...'` puts a given-up stage's there.
- **A trial's branch** (no stage's: `try-693-1135`) waits as a stage's does, and is withdrawn once it is gone.
- **In doubt it is shown**: a list no stage of which can be named, or main not readable.
- `DONE=all` takes only what was shown. The sign-off's evidence (`make ask`) and the automatic signing still see a branch's
  own lists: those stay in `pending/`.
- The banner, at every make, works nothing out: it says the number last counted, and one process counts again when main or
  the lists have changed.

## 3. Tests

`approvals.py --self-test` (`self_test_1474`), on a scratch repository, from today's cases: a list made
again; the same move from two branches; a build that never landed; an older record brought back and made good; a list
taken once; a branch given up, one gone, one nobody can name; every file still there at the end; the banner's one count.

On a copy of the real lists (2026-12-25 22:13): 461 become **22 shown** (one of them the trial's, waiting since), 243
waiting, 196 superseded; every file kept. At 22:17 the Inbox, on the user's word, had taken or put aside the 88 of landed
stages by hand; on a copy of that state **none** is shown, 234 wait: what
was taken does not come back, 721's and 753's lists among it (both landed whole inside 1179, no merge of their names). And the other way round: main's records moved beyond their resolution 60 times since 2026-12-19, and each
of the 60 is shown now or was taken before. Critic's four movers come out as Critic found them.

## 4. Left out

- A session's record has no readings of its own here, so its lists are placed by the stage's land alone.
- A list taken before this stage is given its move's key at the first look, from 2026-12-23 on; an older one is not.
- "Taken before", in the check above, is by the experiment and the stage or the time, not by reading each old list.
