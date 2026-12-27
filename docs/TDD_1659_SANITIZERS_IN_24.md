# TDD 1659: main's sanitizers in 24 parts, and a run that did not end says so

Tooling only: no behaviour of the lab, no limit and no record moves; every entry is still planned.

**What happened.** Main's sanitizers at 504227025 (verify-main 52086438507, 2026-12-27) were dealt to 16 shards. Four of them (5, 7, 10,
11) reached the time a shard ends itself at (105 min, TDD 958), and 1,058 of 4,750 entries never started. 62 h of tests had run, against
36 h in the run before. The ledger's row said only that the run had failed; it was read as its one known failure, "nothing to mend".

**Why nobody was told.** A shard that ends itself leaves what it did not end out of its results, and its results did not say so. Read
back (`ci.py run_failures`), such a run failed "on entries alone". Where those entries were main's known failures, the ledger called it
"main's known failures alone", and a train of the same kind was forgiven (`train.py forgiven`) with entries nobody had run.

| Phase | What | Test |
|---|---|---|
| 1 | `verify-main.yml`: the sanitizers in 24 parts. `tools/ci.py` `SANITIZER_MOST`: 16 at once at most, so they hold no more runners than before; a longer run overall is accepted (the inbox, 2026-12-27) | `ci.py --self-test` |
| 2 | `gate_cache.py`: a shard's results name what it did not end (`unended`) | `test_gate_cache.py`, by a real ctest |
| 3 | `ci.py run_failures`: `unended` counted, and a reason of its own in `why`: such a run did not fail on entries alone, so no train is forgiven by it | `ci.py --self-test` |
| 4 | `errors.py`: the `main_red` row says `INCOMPLETE: N entries never ended`, or how many shards left no results, whatever else failed | `errors.py --self-test` |

**What it does not do.** It has not been seen on the runners: the first run of 24 parts is the one after its land. Whether all parts fit
their time is read there. A run already made keeps no `unended`: its row says nothing new.
