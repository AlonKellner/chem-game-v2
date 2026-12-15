# TDD 499: every way onto a train asks the branch's gate; a failed build ends a train (Stage 499)

Found by following stage-474 through the night of 2026-12-14. The user: "Approved, land and proceed". T-DEV.
**In short:** no behaviour of the lab changes, and no record does. A branch whose own gate is red boarded trains all
night because not every way aboard asked, and a train whose build had failed ran all its shards before saying so.
Five rules close both.

## 1. What was found

Stage-474 did not build in the Godot job (`std::fabs` with no `<cmath>`). Its own gate (run 49381821951) knew it at
**20:19:23**; it left the queue at **00:35:16**, having failed four trains beside others and one alone. Stages 476,
481, 482, 484 and 491 waited behind it. (Times are GMT, the log's and GitHub's alike.)

| When | What happened | Why |
|---|---|---|
| 20:18:14 | taken aboard a **stacked** train (with 465), its gate running | `conduct_once` made a stacked train of whatever was queued: `boarding` was never asked |
| 20:19:23 | its gate's Godot job failed; the gate was said red at 21:13:24 | a gate is red only once its verdict's job ran, its shards ended first: 54 min |
| 20:44 to 20:56 | GitHub answered no question (the hour's limit spent, by a study's bulk reads) | |
| 20:55:05 | aboard train 5123dd02b with five others | `boarding` let a branch aboard where GitHub did not answer |
| 21:24:01 | 5123dd02b's Godot job failed; the train was said failed at 21:57:28 | a train's run ran to its end: 33 min and some 130 of its 136 runner-minutes |
| 21:57:36 on | halved, again and again, 474 aboard each time | a failed train never asked its branches' own gates, red since 21:13 |

- **Seven trains** in the days before failed on the Godot job's build 1 to 7 minutes in, then ran on 33, 14, 14, 3, 31,
  25 and 2 minutes: some two hours of every other branch's wait and 620 runner-minutes. Trains that failed on a shard
  ended 0 to 8 minutes after it: nothing to gain there.

## 2. The design

- **One way aboard** (`train.boarded`): the conductor's round and a stacked train both take what `boarding` boards: the
  red out of the queue, those whose gate runs held, one that rides alone aboard at once (Stage 489).
- **GitHub silent: held** (`OWN_GATE_SILENT`), an hour at most (its limit is by the hour), where the branch would share
  a train. A train made then could not be gated on CI either. Alone, or with `LAND_CI=0`: aboard, as before. An answer
  that the commit is not known (404, 422) is not a silence.
- **A failed train asks first** (`train.red_aboard`): the carried branches whose own gate is red by now are out, and the
  rest are made a train again, before Stage 493's and Stage 337's searches and before halving. One queued past its red
  gate (`LAND_RED=1`) is not looked at; one fixed and queued again at a newer tip stays queued for the next train.
- **A gate whose build or Godot job failed is red at once** (`commit_gate.verdict_url_of`), of the tip's newest run.
  The gate's run itself goes on: its author sees every failure.
- **A train whose build or Godot job failed ends at once** (`train.build_failed`, `train.end_run`, in `ci_gate`): its
  jobs are looked at each minute; its run is cancelled, its end waited for (3 minutes at most: its logs are then read
  whole, for Stage 493) and it is failed. Not for a job that failed making its runner ready (Stage 415: run once
  more), nor for a shard (its failure may be main's known one, and the other shards' results name the culprit).
  `LAND_BUILD_ENDS=0`: off.
- **Fewer questions of GitHub:** a gate that passed is not asked again (`own_gate`); the look at a train's jobs is one
  question a minute.

## 3. What was checked

- `tools/train.py --self-test` (`self_test_499`) and `tools/commit_gate.py --self-test`, each rule on made-up runs.
  Stage 447's test held "GitHub silent: aboard"; it now holds that of a commit GitHub does not know.
- **The night's real runs**, read again by the new rules:
  - stage-474's gate as it stood at 20:18:14: running; at 20:19:30: **failed** (the old rule: 21:13:24);
  - train 5123dd02b's run: ended by `gate (full) / godot`; stage-487's train, which passed: not ended.
- **What it would have done that night** (worked out, not replayed): 474 held at 20:18, out at 20:19 by its own gate.
  Had it boarded all the same, 5123dd02b would have ended some 35 minutes sooner and left 474 out at once, about 21:27
  instead of 00:35.

## Open

- **499.1** After some days of lands: how many trains ended early, and how long branches were held for GitHub's silence.
- **499.2** The self-test fails under `LAND_CI=0` ("CI asked"), as it did before this stage.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Found: the ways aboard that asked nothing; runs that outlived their verdict | done |
| 2 | `boarded`, `red_aboard`, `OWN_GATE_SILENT`, `build_failed`, `end_run`; the gate red at its build | done |
| 3 | Self-tests; the night's real runs | done |
| 4 | Docs | done |
