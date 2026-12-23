# TDD 1038: a stage queued with its top boards only beside it

Tooling only: no behaviour of the lab and no record moves.

## Why (Torch and the inbox, 2026-12-23)

Torch's stack is 721, then 753, 770 and 813, with 783 on top. Its four bases are queued past their red gates (LAND_RED=1), on the inbox's condition that they land only together with 783. The conductor could not promise that: a ready base boarded alone, and 783 alone was held while its bases were unqueued (Stage 687).

| Phase | What | Test |
|---|---|---|
| 1 | `make land WITH=stage-M` (LAND_WITH): the queue entry carries "with". train boarded(): such a stage boards a train only where its top boards the same one (Stage 687's by_below then puts the bases first). Otherwise it is held, said once a tip. | train self_test_1038 |
| 2 | train conduct_once: a train made of part of one (halved after a failure, or one branch left out) that would carry such a stage without its top leaves the whole group (the top and every stage queued with it) out of the queue together, its owners told: never a base landed alone. | train self_test_1038 (with_tops) |

To use it, the top is queued plainly (`make land`) and each base with `make land WITH=stage-783` (LAND_RED=1 where the inbox allowed it).
