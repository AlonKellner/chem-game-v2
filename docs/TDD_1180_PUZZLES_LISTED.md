# TDD 1180: the puzzles' own list on the screen (puzzle system 1)

The inbox's answer to q1084, on the user's behalf: the puzzles get their own list, all of them open with the next marked, and solved is a quiet mark. Stage 1174 gave the catalogue; this stage gives the screen's list, and it is the mark session Puzzle's latch follows.

| Phase | What | Test |
|---|---|---|
| 1 | The puzzles join the screen's catalogue marked as puzzles (`Experiment::puzzle`), after the experiments. The list shows one kind or the other (`menu_puzzles`). Its title becomes a button (`menu:puzzles`) when there are puzzles. It opens on the puzzles' while a puzzle is shown. | lab_tests `puzzles: their own list on the screen ...` |
| 2 | A puzzle's row gives its kind and its section's title; the next (the first not solved) is outlined; one solved says "solved", in the quiet colour. A puzzle is solved when every goal of its bench is met at once (`follow`), and that is kept in chem-progress/1. | the same |
| 3 | `cg_ui_puzzles`; the Godot host reads `puzzles.json` beside the experiments' catalogue. | the C API's build; the host's |

No record moves: the experiments' list is the same without puzzles, and its title is unchanged where none are given.
