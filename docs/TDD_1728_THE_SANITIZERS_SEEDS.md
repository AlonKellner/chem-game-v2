# TDD 1728: the sanitizers' shards planned from the runners' own seconds, the longest first

Tooling only: no behaviour of the lab, no record, no limit, no test and no number of shards changes. Asked by the Judge on
2026-12-29, from Watch's ledger (main_red:verify-main).

**What happened.** Two of main's sanitizer runs in a row ended with entries that no one judged, no entry failed:

| Run | Commit | Planned a shard | What was cut at 6300 s, or never started |
|---|---|---|---|
| 52420123036 | a764a3a7f | 290 s, in 10 | shards 0 and 1: puzzle_solutions.1, balloon.8, recorder.1.0, truth3d.6, play_person.1.0 (all five passed in the next run) |
| 52424805454 | 535e7ea86 | 2,287 s, in 24 | shard 11: walls.5, verify_golden.hydrogen_volume, flame.11 (5,175 entries passed) |

**Why.**

1. The first run found no saved state (`gate-state-asan-full-*`) in GitHub's cache, so its plan read `tools/ci/costs_seed.json`:
   this Mac's quiet seconds of 12-12, for 1,627 entries, 29,333 s in all. The runners' own come to 251,867 s for 5,235. Why
   the state was gone is not proved; GitHub drops the caches unused for longest when the repository is over its room.
2. The second run had the state the first left, which holds only the 1,862 entries that one ran.
3. A plan's seconds set the entries' limits and were never given to ctest, which then starts an entry it has not timed late:
   walls.5 began 56 minutes into its shard.

| Phase | What | Test (`tools/test_gate_cache.py`) |
|---|---|---|
| 1 | `tools/ci/seed_costs.py`: the seeds made from runs' results. `from` names the run, the commit and the date. An entry cut has the seconds it had run, listed under `floors`: nobody measured it. One never started has no seed | "seeds: ..." |
| 2 | The plan step says in one line how many entries it plans from seeds, their date and run, and "no saved state" where there is none | "state gone: said ..." |
| 3 | A plan keeps every entry's planned seconds (`order`), and a shard gives them to ctest as each entry's COST: the longest start first. The limits are made from measured seconds alone, as before | "order: ..." by a real ctest |
| 4 | A shard, or an entry alone, planned past the most (6300 s) less a fifth is named in the plan's log | "past the most ..." |

**The margin** is a fifth: no shard planned past 5,040 s. It was named before the seeds were made, when shard 11's own times
were already known.

**This run's own case**, the state gone and the new seeds, in 24 shards of 3 cores: 3,498 s a shard in the self-test, where
each entry holds one core. With the test list of main's release tree and the cores each entry holds: 3,928 s. No entry is
past 5,040 s alone; the longest is 3,559 s (experiments.62).

**What it does not say.**

- The two floors are walls.5 (2,929 s) and verify_golden.hydrogen_volume (1,570 s): each takes longer than that. walls.5
  has been seen to take 50 to 105 minutes, and at the most of these it fits no shard, first or not.
- By shard 11's own times the longest first alone would have ended it at 5,903 s: the plan was the larger fault.
- No run on the runners has been planned from these seeds yet: that needs the state to be lost again.
