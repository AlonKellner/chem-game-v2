# TDD 995: the sampled tests at every sample, once a day on main

Tooling only: no behaviour of the lab, no limit and no record moves.

Twenty-two of the lab's test files hold the picture's rays or pixels to the truth's, and sample them (`sparse()`,
`native/tests/support/sparse.hpp`): every gate takes each third, main's own too. What goes wrong only between those samples
no gate saw. `lab_tests.next_body.8` was found so by hand on 2026-12-23.

| Phase | What | Test |
|---|---|---|
| 1 | `gate.yml` level `every`: `LAB_SPARSE=1`, each entry's hang limit 5,400 s, none run twice; a level of its own, so its passes and times are never another level's (the result cache's key holds `LAB_SPARSE` too) | the trial below |
| 2 | `remote.py share ... --only sampled`: the entries of the files that call `sparse()`, read from the sources, so a file that begins to sample is among them | `remote.py --self-test` |
| 3 | `samples.yml`: daily at 05:52 UTC, three shards, on main's newest commit; a commit judged keeps its verdict | |
| 4 | `verify_main.py` reads its verdict with main's others | `verify_main.py --self-test` |

**What all of them cost**, from Watch's run 51382524103 (main of 16:16): 249 entries, 246 passed, 100 runner-minutes, of
which `next_body.8`'s three parts took 3,020, 3,687 and 3,747 s side by side; the rest some 40 minutes. The result cache
leaves what no land reached since the last pass.

**Tried** (run 51399788747, scratch, 2026-12-23): 101 minutes and 211 runner-minutes, twice what it should. Every failure of a check was
`next_body.8`'s known one. But the limits were ten times each entry's cost at each third sample: `cold_deposits_lab.6` (568 s in
Watch's run) was cut at 300 s, `next_body.8.0` at 2,674; and each failed entry ran a second time, 45 minutes for `next_body.8`'s. Both
are mended (phase 1); the run with them mended is the first daily one, some 100 runner-minutes and an hour expected.

**Known red as it begins**: `lab_tests.next_body.8.0` to `.2` (O9, the freezing point's ice bath), since Stage 679 (its
parent 2db758b72 passes, its merge fc16fbfbd fails: Watch). Owner: Screen. Of 25,662 rays, 287 go another way than the
truth's, 268 of them within 0.001 px of it, and 130 are not where the truth's are. They are not left out: this run is red
until they are mended, and any other failure in it is new.
