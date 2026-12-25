# TDD 1340: a test that walks data/ reads the file added there

Tooling only: no behaviour of the lab, no test limit and no record moves. More runs, nothing less.

Stage 1207 added `data/models/dev/model.json`, whose numbers have their sources beside it. `lab_tests.provenance.2`
(Stage 510) walks every file of `data/` and holds each number to `data/sources.json`: it had to fail. 1207's own gate
(run 51736862105) and 1225's on top of it (51736895986) said nothing of it, and it failed first on their train, on
2026-12-25 at 07:45, which held seven other stages up (run 51747405240).

Two ways a branch's gate could leave it out:

| The hole | The mend |
|---|---|
| An entry's key holds the files the impact map saw it read. A file added since is in no row, so the key is the old one, and its pass stands | `impact.py`, `walked_unmapped`: where the test's source names a `directory_iterator`, its keys (by reach, and by case) hold every file of `data/` its row does not, name and content |
| A branch's gate runs the cover: the cheapest entries that run every line the others run (Stage 870). A test of the data judges what the data says, not lines; and the rule for it (Stage 678, `own_first`) was asked by a land's budget alone, not by the cover | `gate_cache.py`, `select`: the entries that read a file of `data/` the branch changed run beside the cover, and with them those whose test walks a directory; 300 s of them at most over the shards (`GATE_COVER_OWN_S`; 0: as before), and how many are past it is said |

11 test files walk a directory, 97 entries. A file of `data/` that over 150 entries read (`OWN_MOST`) is still no
entry's own. The sanitizers' gates keep their cover: they look for faults of the lines run. A train's and main's gates
have no cover; the first mend holds there too, as a pass carried from a branch would have been taken for theirs.

Tests: `tools/test_impact.py`, `tools/test_gate_cache.py` ("Stage 1340"): each fails without its mend.

What stays open: a test that walks a directory through the game's own code, not in its own source, is not known by this.
