# TDD 642: main's sanitizers finish at least every four hours (Stage 642)

**In short:** main's sanitizer run (verify-main's `asan (full)`, ten shards) ran three shards at a time while a
train's gate ran (Stage 391's yield, Stage 524's three). Trains now run nearly always, and a shard runs about an hour
under the sanitizers. So a run took 4.5 hours, and the run waiting behind it (`cancel-in-progress: false`) started
only then. Now a run on main takes as many shards at once as end it within four hours of the last run that finished,
three at least, and every one where it is late already.

No behaviour of the lab changes, and no record does: it is CI's share alone (`tools/ci.py`).

The Inbox's ask (question 65, 2026-12-20): "Main's sanitizer verification went 5 h with no run finishing (queued,
replaced, cancelled), so make sure one sanitizer run of main completes at least every few hours."

## 1. What was measured (GitHub's runs, 2026-12-20)

- **Run 50633698908** (c52d4bfb0, with Stage 606) was created at 13:51 and waited for the run before it (50620826805,
  done at 14:45). It started at 14:49 and was told three shards at once (`ci: a train's gate runs or waits`). Its build
  took 21 minutes. Its shards started at 15:12 (0, 1, 2), then 15:27, 16:20, 16:34, 17:11, 17:29, 17:56 and 18:11, and
  ran 13 to 98 minutes each (a mean of 60). Its verdict came at 19:14: 4 h 25 min after it started.
- **Between 14:45 and 19:14 no sanitizer run finished.** Seven runs were asked meanwhile (a land's dispatch, the
  six-hourly schedule). Each waited behind it and was replaced by the next one asked.
- **The runners were not what held it.** Linux jobs at once, every 15 minutes: 20 to 46. In those 4.5 hours `remote`
  took 3,566 runner-minutes, `preland` (the trains) 2,158, `stage` 996, `verify-main` 639 and `main` 462.
  `verify-main` held two or three the whole time. Its matrix's `max-parallel` was the bound, chosen once at its plan.

## 2. What changes (`tools/ci.py`)

- **`sanitizer_due(api)`** finds verify-main's newest completed runs whose `asan (full) / verdict` passed or failed.
  A run that skipped the sanitizers (its `decide` said main was verified already) or was cancelled is passed over. It
  returns the seconds since that verdict and that run's shards' mean length.
- **`sanitizer_share(n, least, since, shard)`** picks the fewest shards at once, `least` (three) at least, that end the
  run within `SANITIZER_EVERY_S` (`CI_SANITIZER_EVERY_S`, four hours) of the last that finished: `since + ceil(n / k)
  * shard`. Where none does, it takes every one. With no shard measured, a shard counts an hour.
- **`parallel_of`**: on `refs/heads/main`, the sanitizers' tree takes the larger of the train's yield and this share.
  If GitHub cannot be asked, the yield stands as before. A train's (`land/*`) and a branch's gates are as before.
- On 2026-12-20's numbers, a run starting 0.35 h after the last that finished takes four shards (it ends 3.35 h after
  it, against 4.35 h at three). A run starting five hours late takes all ten (about two hours, its longest shard and
  its build). The live check at 19:30 (0.3 h since, shards 60 min) chose four.

## 3. Verification

| Phase | What | Result |
|---|---|---|
| 1 | `sanitizer_share`: 0.35 h since, 1 h shards: 4 (4 h), 5 (3 h); late: all; short shards: 3; none measured: 1 h | self-test |
| 2 | `parallel_of` with `due`: on main 4 or all; none seen, or GitHub refusing: the yield; a branch: the yield | self-test |
| 3 | `sanitizer_due`: a cancelled run and one without the verdict passed over; the shards' mean (a cancelled shard not counted); none: None | self-test |
| 4 | live, read-only, through the shared reader: (0.3 h, 60 min) gives 4 of 10 | ok |
| 5 | `make gate SKIP_GODOT=1` | ok (1,404 entries) |
