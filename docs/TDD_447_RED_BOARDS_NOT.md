# TDD 447: a branch whose own gate failed boards no train (Stage 447)

The user, 2026-12-13, on the dev cycle's waste ("Go ahead with 1, 3 and 4"): item 1, why trains fail and why branches
are out of the queue.

T-DEV. **In short:** no behaviour of the lab changes. A train no longer carries a branch whose own CI gate has failed:
`make land` refuses it, and the conductor holds a branch while its gate runs. The KPI says why a branch was out of the
queue.

## 1. What was found

**The KPI over the 72 hours to 2026-12-12 13:00** (`tools/dev_kpi.py`) was 3.1 h wasted per landed stage. Of the delay:

| Part | Hours |
|---|---|
| Left out: by hand | 42.9 |
| Queue | 42.1 |
| Failed trains | 38.2 |
| Train: CI beyond the floor | 17.2 |

In the 72 hours to 2026-12-13 20:40 it was 1.66 h a stage (40 landed). Delay was 62.1 h, 40.8 h of it "left out: by
hand".

- **"By hand" was mostly not by hand.** Stage 404 alone was 35.7 of the 40.8 h. The conductor took it out of the queue
  ("its merge brings the failures: out of the queue", 2026-12-10 23:05), and its session queued it again, fixed, a day
  and a half later. The KPI's parser knew the reasons conflict, records, build and version alone, so a branch the
  conductor took out for a failure ("failed alone", "its merge brings the failures") counted as taken out by hand.
- **Every train that failed carried a branch whose own gate had failed.** The trains that failed on 2026-12-12 and the
  CI full gate's failures (`gh run view --log-failed`):

| Train failed | Stage | Its failures | Its own gate (stage.yml) on the tip it was queued at |
|---|---|---|---|
| 12:48 | 411 | `lab_tests.syringe_lab.12` | failed (46c82e5b6) |
| 13:42 | 382 | `lab_tests.rekey.2` | failed (935e262ce) |
| 17:02 | 426 | `chem_tests.column.19` | cancelled (b71234e33); the one below it failed (8f137383d) |
| 23:06 | 427 | `lab_tests.over_brim.11`, `data_sources_self_test` | failed (53d509ab8) |

  The branch's own gate is the same gate on the branch merged with main, with the long entries its change reaches
  (Stage 372). It had already said what the train found, and each session queued its branch anyway: `make land` never
  asked. Each failure cost:
  - its train (some 105 runner-minutes, 15 to 30 minutes);
  - the train stacked on it, made again;
  - the branch out of the queue.

  Since 2026-12-09, 7 branches went out "failed alone" and 4 by "its merge brings the failures".

## 2. The design

- **The verdict that judges a tip** (`commit_gate.judged`) is the commit gate's verdict on the tip, or else on the
  nearest commit below it whose gate judged something (passed, running or failed). Every commit since that one must be
  documents alone (a sign-off: none at all), as stage.yml's own rule decides what to gate (Stage 364). A cancelled
  gate judged nothing and is looked past. Code since a commit no gate judged gives nothing.
- **A gate under way** (`verdict_url_of`). The verdict's job is made only once the shards end, so a gate under way has
  no verdict yet. Any of its jobs (`gate (commit) / ...`, stage.yml's `decide`) not ended reads as running. Stage 364's
  "documents over a gate that runs" now sees that gate as running from its first job, not from its verdict.
- **`train.own_gate(tip)`** asks once a minute a tip. A failure every entry of which is main's known one (Stage 337) is
  `main`, not the branch's. GitHub not answering gives nothing, and the branch boards as before.
- **`make land`:**
  - Failed: it prints the failures and the run, and queues nothing. Fix, push, and make land again once the gate
    passes; the sign-off stands. `LAND_RED=1` queues it all the same, and the entry's `red` boards it past its gate.
  - Running: it says so and queues it.
- **The conductor** (`boarding`), each round, before a lane's train is made:
  - A branch whose gate failed is out of the queue (logged "its own gate failed on ...: out of the queue", its wait
    ended with the hint).
  - One whose gate runs is held, said once a tip, at most `LAND_OWN_GATE_WAIT_S` (45 minutes) from its queuing at that
    tip (`tip_at`); past that it boards.
  - With nothing to start, it waits its poll, not a busy loop.
- **The KPI** reads "failed alone" and "its merge brings the failures" as "left out: failed", and the new line as
  "left out: its own gate".
- **`LAND_OWN_GATE=0`:** never asked.

## 3. What was measured

- **The four tips** queued before the four trains that failed (`queue.log`), read now by `judged`: all four "failed",
  so `make land` would have refused each.
- **What it costs a stage:** a branch queued while its gate runs waits for it, at most the gate's own length (a commit
  gate: some 10 to 20 minutes). A session that pushes and lands at once now waits that long, where before a train
  would have gated it anyway: the train's own gate is longer, so the wait is a part of it, not on top.

## 4. Tests

- **`commit_gate_self_test`:** `judged` through a sign-off, documents, a cancelled gate and code. Also a gate under
  way before its verdict's job (shards running, stage.yml deciding), and "nothing to gate" over a passed one.
- **`train_self_test`'s `self_test_447`:**
  - `boarding`: failed out, running held, held past its most boards, `red` boards, GitHub not answering boards,
    `main` boards.
  - `own_gate`: a failure on main's known failures alone is `main`; one with an entry of its own is `failed`, its
    entries said; GitHub down gives nothing.
- **`dev_kpi_self_test`'s `self_test_447`:** the three reasons out of the queue.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 447.1 | The study: the KPI's parts, the failed trains, their branches' own gates | built |
| 447.2 | `judged`, `own_gate`, `boarding`, `make land`'s refusal, the conductor's hold; the KPI's reasons | built |
| 447.3 | The user's look | signed off (2026-12-13) |

## 6. Open

- **The hold's minutes** are in the KPI's "queue". A part of their own would show what the hold costs.
- **A gate under way at `make land`** whose verdict GitHub has not made yet (its run not yet started, a few seconds
  after the push) reads as nothing, and the branch boards. The conductor asks again each minute, and only a train
  made in that minute misses it.
