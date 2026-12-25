# TDD 1247: the puzzles' benches wear typed labels

Data only, on Stage 1245's label types (stacked on 1246 and 1245). The user's answer to q1181 (2026-12-24) and the playtest of
puzzles 1 and 2 (four beginners, none solved; "A: the acid" on an empty cup was read as proof the acid was in it, and "wants
the acid" was not read as the goal).

| Bench | Vessel | Labels | Its readout name |
|---|---|---|---|
| pour_apart (1) | the acid | given "hydrochloric acid" | hydrochloric acid |
| | the layers | given "oil on water" | oil on water |
| | cups A, B, C | marker "A", "B", "C" (empty: no given label) | cup A, B, C |
| one_cup_short (2) | cups A, B, C | marker, and given "water", "oil", "hydrochloric acid" | cup A, B, C |
| two_in_one (3), nothing_takes (5), one_burner (22) | every vessel | given, its old label's words | unchanged |

- What is wanted is never a declared label: it is each goal's own label (a bench goal with `"item"`, Flow's Stage 1169), in the
  goal's words ("the acid in cup A"), with its tick box.
- The ids stay (cup_a, cup_b, cup_c): goals and Flow's spoils (Stage 1209) name them.
- Flow's later benches (4, 6 to 15, 21, 29, 30) are relabelled as they land.

Test: `test_puzzle_labels.cpp`. No record moves.
