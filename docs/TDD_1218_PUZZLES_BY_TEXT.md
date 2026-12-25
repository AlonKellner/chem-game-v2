# TDD 1218: a puzzle played by text is a puzzle (Stage 1218)

The first two puzzles (Stages 1174, 1180) are to be played by text, by name and by hand (the inbox, 2026-12-24). `chem_tool play`
knew only the experiments' catalogue. Given `--catalogue data/puzzles.json` it opened a puzzle as an experiment: no puzzles' list, no kind
or section, and never solved, whatever was done.

| | Before | Now |
|---|---|---|
| `chem_tool play pour_apart` | "no experiment pour_apart" | opens it from `puzzles.json` beside the catalogue, with both lists, as the Godot host does |
| the play's report | nothing of it | `"solved"`: whether the game has it solved; `play.py close` says it |
| `chem_tool replay JOURNAL --screen --catalogue ...` | the experiments alone | the puzzles too, so what was pressed in their list replays |

Test: ctest `chem_tool_play_puzzle`: puzzle 1 solved by text, its report and the list saying so, its journal replayed; the first pour alone
leaves it not solved. `play.py --self-test`: the report's first line.
