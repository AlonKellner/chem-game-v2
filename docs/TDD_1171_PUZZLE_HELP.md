# TDD 1171: the puzzles' help: hints, walk-through, section summaries, puzzle 1's guided steps

The design was approved by the inbox (q1088). The content is session Puzzle's, in `data/puzzles.json`.

| Phase | What | Test (`test_puzzle_help.cpp`) |
|---|---|---|
| 1 | While a puzzle is shown, a card at the top of the room: "hint" reveals the next hint, one at a time, gone after the last; none without hints. | hints revealed one at a time |
| 2 | "walk-through" asks first; "show" reveals the explanation, "not now" hides it. | the walk-through asks first |
| 3 | A section's last puzzle solved: its summary's card, "more" its explanation, "close"; the puzzles' list offers it again by "summary". | a section's summary |
| 4 | `data/tutorials/pour_apart.json`, puzzle 1's guided steps. | puzzle 1's guided steps |
| 5 | The controls at a person's pace. | at a person's pace |

- A puzzle's steps are free, with no strict switch: strict refuses a held pour ("a tutorial pours by the menu"), which is
  puzzle 1's lesson. The steps' `play` goes by the pour's menu, so that they can be played through.
- Solved stays the goals' alone: steps that complete do not mark a puzzle, and puzzles are not counted among the lessons.
- What was revealed stays for the session, per puzzle; it is not kept in chem-progress/1.
- The card is left out while the list, the notebook, the pour's menu or an editor is over the lab. What lies under it is
  not on the screen, as under a panel.

No record moves.
