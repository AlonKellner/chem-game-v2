# TDD 1174: the puzzles' catalogue: sections, each puzzle's kind, section, hints and walk-through (puzzle system 1)

The user (2026-12-24, through the Inbox): build the puzzle systems now, while the walkthroughs are reviewed, with puzzle content in data so that the user's notes move data, not code. The design is the inbox's answer to q1084: the puzzles get their own list, all of them open with the next marked, and solved is a quiet mark. Agreed with session Puzzle: "hints" and "explain" are reserved for its help layer (1171), and the sections' titles and summaries are the walkthrough's headings and "Section summary:" lines.

| Phase | What | Test |
|---|---|---|
| 1 | chem-experiments/1 gains `"sections"` [{id, title, summary, explain}] and, per entry, `"kind"` (I, R, T, S), `"section"`, `"hints"` and `"explain"`. `Ui::puzzles` reads a catalogue of puzzles, opens each, and refuses it whole where an entry lacks a kind or names a section it does not have. `Ui::sections` and `Ui::puzzle_list` give them, solved where chem-progress/1 has the id. | lab_tests `puzzles: the game's catalogue opens ...` |
| 2 | `data/puzzles.json` and `data/puzzles/`: puzzle 1 (`pour_apart`) and 2 (`one_cup_short`), their goals on bench vessels (Stage 1169), each solved by its walkthrough's steps; 2's tempting wrong idea (the acid onto the water) never meets its goal. | lab_tests `puzzles: 1, ...`, `puzzles: 2, ...` |

The screen's list of puzzles, with the host, comes in the next stage. No record moves: the experiments' catalogue and its benches are unchanged.
