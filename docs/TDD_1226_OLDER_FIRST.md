# TDD 1226: of two remade sets, the older goes first

A train made again because main moved leaves a record: no other lane boards over its files (Stage 1122) or lands over them
(Stage 892) until it has landed. Two lanes can each have such a record, and each be over the other. Then neither can go.

On 2026-12-24 692's train passed at 17:10:38. It was held at its land for game-2's set (1199, 1189, 1193), recorded at 16:31:09
when 1163 was taken out of their train. That set had not been boarded since, because it is over 692's. Every game land stood until
Flow took the younger record out by hand at 17:13. Left alone it would have been 18:01, when the record's 90 minutes ran out.

**Now** a record does not hold a train, or a branch, that has an older live record of its own (`older_than`). The older lands and
boards; the younger waits for it, as before. A branch in neither set is held by both, as before. A record that is made again
because its train was voided once more takes a new time, and may so become the younger: either order ends, since the times differ
(the lanes' names part two of the same moment). `LAND_OLDER_FIRST=0`: each holds the other.

Self-test: `self_test_1226`. Stacked on Stage 1221, which changes the same function.
