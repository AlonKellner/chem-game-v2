# Stage 1937: a stage that adds a puzzle edits no line another one edits

Year1, 2027-01-02. This is **audit 2027-01-02, decision 2** (the Judge's). On that morning about 8 of the 24 stages queued were held by
four files that every puzzle stage edits. Each such hold costs a train, a merge by hand and an ask with its rulings again.

Measured over 17 branches of that day and main, 132 pairs that had both moved on. How many pairs git's own line merge stops at, by file:

| File | Pairs stopped, before | After |
|---|---|---|
| `test_puzzle_labels.cpp` (a list of benches) | 20 | none: Stage 1921 reads the catalogue |
| `docs/roadmap/PUZZLE_WALKTHROUGHS.md` | 16 | 0 |
| `docs/roadmap/puzzles_written.json` | 11 | 0 |
| `test_goal_labels_seen.cpp`, `test_labelwords_1815.cpp` (two counts) | 10 each | no count is written there |
| `test_puzzle_fit_1725.cpp` (the floors) | 9 | the floors are a file, a row each |
| `test_puzzle_mysteries.cpp` (not in the audit's list) | 4 | the same |

## A move was lost without a word

Merging 1854 into 1914 put "Not that one" back behind the gases. I first told the Judge that git had done it. It was our own driver,
`tools/merge_tables.py`: it kept main's order and put in only what the branch had *added*, so an entry a branch *moved* went back to
main's place. On that merge (`b3e0ce3e75` with `stage-1854`) the old driver puts the puzzle at index 83, this one at 79, where the branch had it.

Now, for every table of `data/`:

- an entry one side moved is put after what precedes it on that side, as an added one is, whichever side is main;
- moved by both sides to two places: a conflict. Git's line merge can write the entry twice there, so the driver stops in any case;
- a list's section (`data/puzzles.json`'s) that would stand in two places, and did in neither side: a conflict;
- where two neighbours changed places, the one that moved is the one that also changed (its section, say), not its neighbour.

## The walk-throughs, and the tests' lists

`tools/merge_sections.py` (the driver `sections`) merges a document by its headings, by the same rules; a numbered puzzle is known by its
number, so a heading may be reworded. One puzzle changed by both sides is merged by its paragraphs, a table by its rows. A paragraph both
changed always stops, and a puzzle's Asked, First, Then and Solved are one paragraph: a puzzle is never mixed from two stages (request 2473).

The same driver merges a list a row at a time, by the row's first word, and leaves it sorted:

- `native/tests/data/puzzle_floors.txt`: the least zoom a puzzle opens at, 53 of them, each as main has it (three merged since: `salt_from_beach`, and the new floors of `nothing_takes` and `too_much_salt`);
- `native/tests/data/puzzle_mysteries.txt`: the 17 which-is-which puzzles, their vessels and answer words, each as it was;
- `native/tests/data/puzzle_goals.txt`: every puzzle and its goals by name, written by `tools/puzzle_goals.py --write`.

A row twice or out of its place fails (`puzzle_lists.hpp`), and so does a floor of a puzzle that is not there.

## The counts are exact

They were floors: 143 goals or more, 82 puzzles or more. Three goals could go and the test still passed. Now both tests hold the sums of `puzzle_goals.txt`, and ctest
`puzzle_goals` holds each of its rows to its bench. Since a tool writes the list, the list alone could not say that a goal went. So
`puzzle_goals.py gone` compares the branch with main as it was before the stage (their merge base), by name: each goal that went must be
named in the stage's own document as `puzzle.goal`, each puzzle as `puzzle`. `make ask` refuses until it is. A runner's checkout has no
history, so the comparison is made on the Mac alone, by the ask and by ctest in a worktree.

No part of it is written again by the train: a row changes only with its own puzzle, so the merged list is what the merged data makes.

## Tests

- `tools/test_merge_drivers.sh` (ctest `merge_drivers`): the moves, in both directions; an entry moved to two places, by git itself; a section parted; puzzle 11 as 1851
  and 1854 met in it; one puzzle's answer changed by both, which stops; a floor added by each side.
- `merge_sections_self_test`, `puzzle_goals_self_test` (one goal taken out of one puzzle; the same with another put in elsewhere, so that the sum is right).
- `test_goal_labels_seen.cpp`, "the tests' lists of the puzzles: a puzzle twice, or out of its place, is a fault".

passes on base: the tests' lists of the puzzles: a puzzle twice, or out of its place, is a fault (Stage 1937 self-test): it is the new list reader's own self-test, on rows written in it; main has no such lists

## What is left

A branch that added a row to a C++ list before this stage meets it once: its row goes into the file by hand. Tooling and tests only: nothing of the game and no record moves.

A goal that main itself renamed while this stage waited: `too_much_salt.all_salt` is `too_much_salt.salt_away` by Stage 1854, not by this one.
