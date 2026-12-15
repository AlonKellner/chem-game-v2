# TDD 501: a run beside a train takes three shards while the runners allow it (Stage 501)

The next dev-cycle bottleneck after Stage 499, looked for at the user's "Approved, land and proceed". T-DEV.
**In short:** no behaviour of the lab changes, and no record does. While a land train's gate ran, nearly every other CI
run was told to run its shards one at a time, though runners stood idle. It now takes three while few jobs run.

## 1. What was found

- **Main red for 10.8 hours** (12-14 20:40 to 12-15 07:26). The fix landed at 01:13, and Stage 393 started its check at
  once; it waited until 05:25 behind one verification of an older commit, 103ed0c73, that took **8 hours**: its ten
  sanitizer shards ran one after the other, some 45 minutes each. The same run takes 53 to 80 minutes with all ten at
  once. Four of the thirteen such runs from 12-12 to 12-15 ran so, 260 to 457 minutes.
- **Branch gates too:** 111 of 171 from 12-12 to 12-15 ran their shards one at a time: 32 minutes in the median
  for the shards alone, against 7 to 10 where three or more ran at once.
- **Runners were idle meanwhile.** GitHub ran 20 of our Linux jobs at once at most (measured: never 21), and all
  20 in 4.2 of the 20 hours from 12-14 12:00. Of 68 runs of one shard at a time in them, 29 had four or
  more runners idle for over half of their time.
- **Why:** Stage 408's share is what the others leave of 20 runners less a train's 14, at least one. The others' jobs
  are those in progress or queued, and a shard its own run's share holds back shows as queued. So a gate running one
  shard of four counts as four, the verification above as ten, and six held leave nothing: each run told one makes the
  next be told one. On 12-15 10:41, eight runs held 10 runners, 15 of their shards held back, 10 runners idle. And a
  run keeps the share of its plan to its end, hours after the trains have gone.

## 2. The design

- **`commit_gate.share_now`**: beside a train, what is left as before, or, where that is less, up to **three shards**
  (`SHARE_BESIDE`) while the others' *running* jobs leave them of 14 (`OTHERS_RUN`): three up to 11 running, two at 12,
  one from 13. At least one, at most the caller's cap (3 for the sanitizers' tree and the remote runs), as before.
- **`held_by_others`** counts the running ones beside those in progress or queued. The plan's log says both.
- Everything else of Stage 408 stays: with no train every shard runs; a train's own runs never yield.

## 3. What was checked

- **The rules simulated** on the day's real jobs (2026-12-14 12:00 to 12-15 08:00: 303 runs, their builds' and shards'
  real minutes, 20 runners, first come first served), and on the same day with branch gates and remote runs
  half as many again, and doubled. The mean minutes of a run (its verdict aside):

  | Load | Rule | Train | Branch gate | Remote run | Main's gate | Main's verification |
  |---|---|---|---|---|---|---|
  | the day | *as it really went* | 27.4 | 47.2 | 51.0 | 95.2 | 185.8 |
  | the day | before (Stage 408) | 24.3 | 46.2 | 49.8 | 76.8 | 166.5 |
  | the day | **this stage** | 24.5 | 36.8 | 32.7 | 73.2 | 109.1 |
  | the day | three always | 24.6 | 32.4 | 28.9 | 58.8 | 134.7 |
  | 1.5 times | before | 27.5 | 60.5 | 73.9 | 92.7 | 266.8 |
  | 1.5 times | **this stage** | 28.6 | 53.2 | 65.9 | 91.4 | 208.3 |
  | 1.5 times | three always | 34.9 | 46.9 | 58.8 | 72.5 | 149.8 |
  | doubled | before | 73.2 | 154.8 | 240.8 | 172.7 | 319.1 |
  | doubled | **this stage** | 77.0 | 147.9 | 233.1 | 167.4 | 321.7 |
  | doubled | three always | 102.5 | 118.7 | 189.4 | 123.7 | 223.7 |

  - The simulated day is near the real one for branch gates and remote runs, some 11 % short for trains and 20 % for
    main's gate (waits it does not model): the rules are compared with each other, not with the clock.
  - **Three always** is a little better on that day and was not taken: it costs the trains 27 to 40 % under a heavier
    one, and Stage 408 is there for the trains.
  - Counting the held-back shards rightly, and nothing else, changed almost nothing (46.2 to 45.5): the least of one
    was the cause that mattered.
- `tools/commit_gate.py`, `tools/ci.py` and `tools/remote.py --self-test`: the share by what runs, not by what waits.
- **Live** (12-15, a train on CI): 23 jobs held by the others, 8 running: three shards; one before.
- The scripts and the day's jobs: `~/Library/Caches/chem-game-v2/wip/stage-501/`.

## Open

- **501.1** After some days: the gates' and verifications' minutes, and the trains' waits for runners, against §3.
- **501.2** A run still keeps its plan's share to its end, and main's verification of an older commit still holds back the
  check of a fix that landed after it.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Found: shards one at a time beside idle runners; the day's jobs measured | done |
| 2 | The rules simulated, under three loads | done |
| 3 | `share_now`, `held_by_others`; self-tests; live | done |
| 4 | Docs | done |
