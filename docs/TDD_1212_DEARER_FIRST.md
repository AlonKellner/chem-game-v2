# TDD 1212: a passed train is not held for one whose land voids it

A train that has passed CI is held before its land while another lane's set, made again before, still gates and changes the same
files (Stage 892, 1122): else a set could be made again without end. Where both change the same records, the hold cannot help the
held train: the other set's land voids it all the same, and it is made again whole.

On 2026-12-24 the train 3da9a489f (692 with 675, 1182) passed at 14:53. It was held 1261 s for 780's set and voided by it at
15:14: some 100 records (1956 s the last time) and a gate again, about an hour, with 693, 701, 703 and 712 waiting behind it.
780's set had 8 records (350 s).

**Now** a passed train is not held for a set where both change a record and the passed train has more of them to make again: it
lands, and the set of fewer is made again. Records are counted as experiments of `bench/verify` and sessions of `bench/sessions`,
from each side's changed files. At that hour's own commits: 103 against 8.

Held as before: as many records or fewer, no record of both, a set whose files cannot be read, `LAND_DEARER_FIRST=0`. Its cost:
a set made again once may be made again once more, always by a train that had more to lose.

Self-test: `self_test_1212`.
