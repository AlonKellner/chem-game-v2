# TDD 841: a train's failures run again on the next train carrying its branches

Tooling only: no behaviour of the lab and no record moves.

## Why (Gate, 2026-12-22 23:30)

3e6eaa502 failed on 16 entries new to main. f76fcb28d carried the same stages, and the commit tier left out 15 of those 16. Each was over 10 s, so it was "left to main", and the gate does not know they had just failed. Only meniscus_stripe ran and failed. Without it, the train could have landed a known break.

| Phase | What | Test |
|---|---|---|
| 1 | A failed train's entries new to main (culprit_search's) are kept with every branch it carried (owed_entries.json in the land cache) | self_test_841 |
| 2 | A commit-tier train carrying such a branch names each owed entry in its Gate-Must line as a part of its own (^name$, its dots escaped). One not in Gate's characters puts the train in full. | self_test_841 |
| 3 | A train carrying the branch that passes clears them | self_test_841 |
