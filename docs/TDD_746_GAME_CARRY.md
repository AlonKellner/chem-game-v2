# TDD 746: a game train's verdict holds over another game land where nothing reaches both (design C, part b)

Tooling only: no behaviour of the lab and no record moves. Flow's design C, part b (question 253, answered yes).

## Why

With two lanes of each kind (Stage 743), two game trains run side by side and the first to pass moves main under the
other. Before, any game file main changed then gated the other again, in full, and so did any file both changed. Every
stage adds lines to the documents (docs/WORKFLOW.md, a roadmap). In the train's log, 27 trains were made again because
main moved, 6 of them for documents both had changed (34 verdicts held). That was with one train of each kind at a time.
Side by side, it is every pair of game trains.

## What

| Phase | What | Test |
|---|---|---|
| 1 | `carried_over`, a game train: a file both changed holds where it is a document (`soft_file`: docs/, README.md, CLAUDE.md) or the same on both sides; `remade_on` merges the train again on the new main, and the result must differ only by main's own change | `self_test_375` |
| 2 | Main moved by game files: `game_reached(own, moved)` finds the entries whose impact-map files (sources, data, test file) hold both changes. None: the verdict holds. Some: gated again. Not known: a header, a CMakeLists.txt, data/, the tables' or datagen's sources, or a train's test file no entry is mapped from. Those reach entries the map does not show, so the train is gated again | `self_test_375`: eight cases |
| 3 | `LAND_GAME_CARRY=0`: as before | the same |

Main's verification (the full gate, after) stays the backstop. A coupling the impact map can't see, such as a constant
read without an executed line in a header, is handled as "not known" whenever a header changed.
