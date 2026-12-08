# TDD 298: CI's land gates, counted right and started from the last land (Stage 298)

The user asked for this on 2026-12-08: "Yes, claim a stage for the pre-land waste and run the prune". It follows the
CI usage re-measure planned in Stage 285, which reported 14.0 of the pre-lands' 26.0 runner-hours as superseded.

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. What was found

Every pre-land run since Stage 285 landed (2026-12-07 16:27 to 2026-12-08 09:45), sorted by why it was counted as
waste:

| what the run was | runs | runner-h | counted as |
|---|---|---|---|
| a land's train (`land/train`), landed | 6 | 8.5 | superseded: **wrong** |
| an open branch's pre-land (264, 288) | 3 | 5.6 | superseded: not yet known |
| a pre-land its land used | 11 | 10.2 | used |
| a failed pre-land | 2 | 3.0 | used |

- **`ci.py usage` counted the train's own gates as waste.** It read a passed pre-land as used only if its branch
  landed afterwards. The train's runs are on `land/train`, which never "lands" by name: its commit becomes main.
- **An open branch's newest pre-land was waste the moment it was counted.** It is the one its land may still take.
- **A land's gate right after another land runs that land's work again.** The 296 train changed tools alone, yet ran
  95 runner-minutes, mostly on Stage 294's code, which 294's pre-land had passed an hour before. Since Stage 285 a
  train's gate starts from its own branches' pre-land states, but not from the last land's. Main's gate-state cache
  is saved only after main's own run, and the next train starts within a minute of a land. Of the six trains, four
  followed another land closely: 79, 123, 110 and 95 runner-minutes.

## 2. The design

- **`ci.py classify`:**
  - a train's run is used when it failed (it said why) or its commit is on main (`on_main_of`), and superseded when it
    passed but did not land (halved away, or main moved past it);
  - an unlanded branch's newest passed pre-land is "open", reported on its own line and not counted as waste; its
    older ones are superseded, as before.
- **Every land's full gate starts from the newest trains too** (`ci.train_states`, `RECENT_TRAINS = 2`). It joins the
  gate states of the two newest passed `land/train` runs to its own, beside its stages' pre-lands. This applies to
  pre-lands as well (`gate.yml`: `land/**`, where it was `land/train` alone). A pass is keyed by what it reached
  (`gate_cache.union`), so a pass from another run is a pass of the same thing: nothing is skipped that has not
  passed. It costs two artifact downloads, a few hundred kilobytes.

## 3. Tests

- **`ci_self_test`:**
  - a train's runs: landed used, passed and not landed superseded, failed used;
  - an open branch's older pre-land superseded and its newest "open";
  - a train's states joined with the newest trains' (stages' first);
  - a pre-land, which has no stages of its own, joins the newest trains alone.

## 4. Measured

- **`ci.py usage --since 2026-12-07T16:27:46Z`, counted again:** 12 lands, 132 runs, 85 runner-hours. Nothing used:
  2.6 runner-hours (3 %, 13 runner-minutes a land), where the old count said 18 %. Open branches' newest pre-lands:
  3.4 runner-hours. Stage 285's baseline of 32 % had the same miscount.
- **The cost per land:** pre-land and train 138 runner-minutes, pushes 83, main's verification 77, remote runs 66,
  main 42.
- **This stage's own pre-land** was the first gate to start from the trains' states (run 48040402537):
  - `ci: train-states: 0 stages, 2 states: a train (run 48032236471), a train (run 48016257569)`;
  - `gate_cache: union of 2 states: 2876 passes added`, then 32 ctest entries to run, 2141 unchanged.
  - It took one shard. The whole gate was 10.3 min of wall time, about 5 of them queued.

## Open

- The train-after-a-land saving is measured on the next trains. Compare their runner-minutes with the 79 to 123
  above, using `ci.py usage` a day after this lands.
