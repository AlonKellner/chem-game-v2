# TDD 371: priorities in the land queue (Stage 371)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): its "queue" delay. Tooling alone: every digest,
record and session as it was.

## 1. What was asked, what was found

- **The user (2026-12-09):** "some PRs are more important than other and should go first on the train queue. Your PRs
  for example speed the dev cycle, so they are high priority, I want them to land ASAP"; then "if you want to add
  official priorities as a stage, I approve that as well".
- **The queue had one order, the sign-offs'.** The conductor took every branch queued into one train (Stage 276), and
  on a failure halved it in that order. A stage that makes every other's land faster waited behind stages that had
  nothing to do with it, and failed with them:
  - train 623d7599f (14:04, 11 stages) carried the tooling stages 355, 357, 358, 359 and 361 with ten others;
  - it failed on entries Stage 345 brought, a halving and a culprit search later. The tooling stages it carried
    landed at 15:46 and after, 1.7 hours on.
- **Done by hand for this queue:** with the user's leave, Stages 364 to 368 were put ahead of 350, 362 and 345 in
  `queue.json` (under its lock, written in `queue.log`); the train under way was left as it was.

## 2. The design

- **A priority an entry** (`"priority"` in `queue.json`; 0 where there is none):
  - `make land PRIORITY=n` (`LAND_PRIORITY`, read by `tools/land.py land`) queues the branch at n;
  - queued again without one, a branch keeps its priority (`enqueued`), as it keeps its place;
  - `make land-priority B=stage-N P=n` (`tools/train.py priority`) sets a queued branch's, written in `queue.log`.
- **`lane(items)`:** the entries of the highest priority among them, in the queue's order.
  - **`conduct`** takes `lane` of the queue: where it is less than the whole queue, the highest priority's train is
    made alone, and the log says so;
  - **`newer_entries`** (Stage 309's stacked train, made while one is gated) takes `lane` of what is not under way;
  - so the highest priority queued leaves in the next train, and a lower one's failure cannot halve it.
- **Unchanged:** a train under way; halving and the culprit search within a train; the queue's order within a
  priority.
- **Who sets it:** the user. Stages that make every other's land faster, or bring main back to green, at priority 1
  (the user's word for the dev cycle's); the user decides the rest.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 371.0 | This queue reordered by hand (364 to 368 ahead of 350, 362, 345), the user's leave | done |
| 371.1 | `priority_of`, `lane`, `prioritised`, `enqueue`'s priority, `train.py priority`; `LAND_PRIORITY`, `make land-priority`; `show_queue` says it; self-test | built |
| 371.2 | The user's sign-off ("if you want to add official priorities as a stage, I approve that as well", 2026-12-09) | done |

## 4. Tests

- `tools/train.py --self-test` (ctest `train_self_test`), `self_test_371`:
  - `lane` keeps the highest priority's entries in order; all of one priority: all; an unreadable priority is 0;
  - a branch queued again keeps its priority unless it gives one (0 given: 0);
  - `prioritised` sets a queued branch's and says its place; one not queued: None;
  - `newer_entries` gives the highest priority's among those not under way;
  - `train.py priority B N` sets it; a priority not a number: refused.

## 5. Open

- None.
