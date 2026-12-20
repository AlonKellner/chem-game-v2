# TDD 630: a train's records no longer hold the train (Stage 630)

**In short:** two changes keep records made again on a train's tip off the critical path.

- **(A) The early run is kept.** A train whose tip moved only by its own records (`bench/verify/`, `bench/sessions/`,
  `data/times.json`, `data/pace.json`, `data/shares.json`) keeps its early CI run to its end; it is no longer
  cancelled. CI's gate on the new tip then starts from that run's passes and runs again only what reads the records:
  whatever the result cache's keys say moved. Any other move cancels the early run as before.
- **(B) The stacked train is made beside the lane.** A train stacked on another is made on a thread of its own, so the
  train below lands when its gates end, not when the stacked train's records are made.

No behaviour of the lab changes, and no record does. Main's full verification after a land stays as it is: it is the
backstop.

This is item 4's second half from the dev-cycle backlog the user approved through the Inbox (2026-12-20). The Inbox
had it measured first; it answered question 43: "Build 4b now, A+B, before item 1".

## 1. What was measured (train.log, 2026-12-19 12:00 to 12-20 15:40)

- **Lane time:** 25 record re-makes on trains' tips took 6.6 h of the game lane.
- **Wasted early runs:** in 11 of them the re-made records moved the tip. The early CI run (about 130 runner-minutes,
  about 24 min) was cancelled by the push of the new tip, and a second full gate ran after the re-make. A records train
  landed at the re-make **plus** a whole CI, not at the longer of the two.
- **Second gates ran almost everything:** 605's second gate (run 50639700510) ran 3,239 entries and kept 25. Its early
  run (50635662351) had been cancelled at 14:49, its shards 3 to 10 minutes in, with no state saved ("no shard
  finished"). 589's (run 50618959700) ran 788 and kept 2,446, but only from the tooling lane's trains: its own early run
  was not among the two newest trains' states that a gate starts from.
- **The lane blocked:** the re-make blocked the lane's conductor. 586's train passed CI at about 10:08 and landed at
  11:25, behind 589's 1.7 h re-make on the train stacked on it.

## 2. What changes

`tools/train.py`:
- **`records_only(files)`**: whether what moved a train's tip after its early push is only records the train makes
  (`RECORD_FILES`).
- **`prepare`**: where the tip moved by records alone (`git diff --name-only` of the early tip and the new one), the
  early run is kept to its end (`early_kept`: polled once a minute, 45 minutes at most, `LAND_EARLY_KEEP_MOST_S`) before
  the new tip is pushed. Its gate state is then saved, passes and failures alike (gate.yml's verdict job saves it on a
  failure too). `LAND_EARLY_KEEP=0` cancels it as before. Any other move goes as before: the new push cancels it.
- **`Making` and `conduct_once`**: the stacked train's `prepare` (its merges, its points and records made again) runs on
  a thread. The lane's loop keeps watching the train below:
  - **The train below's gates end first:** it settles (lands or fails) at once. Then the loop waits for the making.
    Where the train below landed, the stacked train is gated once made, and settles after its gates end. Where it did
    not land, the made train is never gated (`unmade`): its branches are queued again and its early run cancelled.
  - **The making ends first:** it is gated at once, as before.
  - **Order:** one train settles at a time, the stacked one only after the train below. None settles before its
    records are made, since a train is gated only once made and settles only once gated.

`tools/ci.py`:
- **`train_states`** (gate.yml on `land/train*`) also takes the run before this one on its own ref, whatever its
  verdict. That is the kept early run: its passes stand for every entry whose inputs the records did not move.

What a second gate runs is the result cache's own keying (`tools/gate_cache.py`), which the Inbox asked for: "derive
which entries read the re-made files from the tests' declared data dependencies":
- **A mapped entry** (the impact map's traced reads) runs again where a file it read moved.
- **A script entry** runs again where a `reads:` label it carries moved.
- **An entry of unknown reads** (no map, or its test file changed since it was mapped) is keyed by its binary and all of
  `data/` and `bench/`, so it runs again.

Measured on the entries and the map on 2026-12-20 (`build-core`'s measured costs), with one experiment's records,
`times.json` and `pace.json` moved, the entries to run again:

| Kind | Entries | Minutes |
|---|---|---|
| labelled readers (`reads:bench/verify`, `reads:data`) | 203 | 63 |
| mapped readers | 104 | 18 |
| test file changed since mapped | 416 | 39 |
| no map, no labels | 143 | 1 |

That is 36% of the gate's 339 minutes, against 100% now. A re-make that moves most experiments' records still runs most
`verify_golden` entries, as it must.

## 3. What was checked

- `train.py --self-test`, with `self_test_630`:
  - `records_only`: records alone yes; a source among them, nothing, or `data/experiments.json` no.
  - `early_kept`: polls to the run's end, and waits `MOST_S` at most.
  - `prepare`: keeps the early run for a records-only move, and not for a move with a source in it.
  - **The cache's keying, in a scratch repository with the real `gate_cache.fingerprint`:** a record made again moves
    an entry of unknown reads (all of `DATA`) and a reader of `bench/verify`, and not an entry that reads
    `data/experiments.json`. Every `RECORD_FILES` path lies under `gate_cache.DATA`.
  - **`conduct_once` with the stacked train still being made when the train below's gates end:** the train below
    settles first. The stacked train is gated only once made and settles after it, and two settles never overlap
    (asserted by a non-blocking lock). Where the train below fails, the made train is never gated, its branch is
    queued again, and its early run is cancelled.
  - Stage 309's stacked-train cases pass unchanged.
- `ci.py --self-test`: `train_states` takes its own ref's run before (a failed one too), not this run itself, and not on
  a ref other than a train's.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 630.1 | (A) a tip moved by its records alone keeps its early run; the gate on the new tip starts from it | done |
| 630.2 | (B) a stacked train made beside the lane; the train below settles at once | done |
| later | The KPI after a day of it: "queue" and CI's runner-hours against TDD 628's baseline | open |
