# TDD 996: a build takes the objects of the builds nearest to it, not the newest

Tooling only: no behaviour of the lab, no record and no limit moves. Watch's finding, 2026-12-23.

## Why

A gate's build starts with the compiled objects of the two newest train or main builds (Stage 543), over a cache of the day. An object is used
only where all it was compiled of is the same, so what those two were built from decides how much is compiled again.

| Build, 2026-12-23 | Took, files of native/ and data/ apart | Compiled again | Build step | On hand |
|---|---|---|---|---|
| land/train cae981ebb (16:21) | two tooling trains, 78 and 78 | 468 of 657 | 25 min | its earlier forming, 8f417e00a, 2 apart |
| land/train-tools2 a7c4dac0d (16:13) | another train and that failed one, 13 and 78 | 191 of 656 | 10 min | 912204501, none apart |
| land/train-2 b9899f4dc (16:36) | two, 4 and 4 | 0 of 656 | 32 s | - |

Trains of tools and of the game form side by side, so the newest is often the other kind's.

## What

| Phase | What | Test |
|---|---|---|
| 1 | `ci.trees_of`: the file lists (names and blobs, no contents) of the 30 newest builds' commits, fetched by git into a repository thrown away; no question to GitHub's API | `self_test_996` (a repository made for it, a commit gone among them) |
| 2 | `ci.nearest_builds`: the build most like what is checked out, then the one with most of what the first has not; a header and the species' lists weigh as twenty sources; the newer of two alike | `self_test_996` |
| 3 | `objects_take` chooses so wherever there are more builds than it takes, a branch's own too; the newest as before where the lists cannot be read | `self_test_543`, `self_test_996` |

What is taken cannot make a build wrong, only slower: the compiler cache checks each object against all it was compiled of.

## Measured

Replayed over 190 train and main builds of 2026-12-22 and 23: the nearest of the 30 before it was nearer than both of the two newest for 69, and
the same in native/ and data/ for 81 (54 by the two newest). 30 lists took some 0.6 s to fetch, on the Mac. For the two slow trains above it
picks the builds 2 and 0 files apart. The minutes saved are not measured: the trains after the land show them.

Asked again on a third slow train of 2026-12-23, against the list as it stood then: Stage 1010's tooling train (0ad302758, 18:11, 205
of 658 compiled again, 11 minutes) had taken two tooling trains built before the game train landed. The nearest is that game
train's own build (run 51397540559), what main then was.
