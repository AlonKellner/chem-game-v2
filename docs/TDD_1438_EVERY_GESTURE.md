# Stage 1438: every gesture listed, and played by hand

The user, 2026-12-25: "Screen should make sure that every single hand gesture feature is tested by a playtester of Playtest
using the hand gesture CLI, they should agree between them in the right way of having the agreed upon features or tests listed
between them which grows as features are added." The form was agreed with Screen; the Inbox gave the building to Playtest.

## The design

- **The list**: `data/gestures.json`, a row a gesture, a line each so that two stages' rows merge. Its fields: `id`, `since`
  (the stage that made or last changed it), `at` (an experiment or a puzzle), `does` (a player's words), `marks`, and `played`,
  the last beginner's play.
- **What says that a gesture is missing.** Tags written into the screen's code were the first design; they are as easily
  forgotten as rows. In their place, what the hand does is seen: `HandPlayer::marks` has each press by its way and by the
  family of what it was on, each key, and each command the lab took (`Ui::take_commands`). The commands are a closed list
  (`command_names`), the families those of every screen the scripts go through, and those in the source of the names (`ui_names.cpp`, `ui_a11y.cpp`), so a
  screen no script opens is held too; each is in a row or excused with a reason.
- **A script** (`data/gestures/<id>.txt`) is lines of the player by hand. A place is written as what stands there and found as
  the line is played: the hand still goes there, presses and lets go, and a layout moved breaks no script.
- **A script shows that it worked**: a command of the lab's among its marks, or words told after it (`says`). A press alone
  does not pass.
- **Owed**: from the day the row, with its `since`, first stood on main, which git says. No one writes the date.

## What is not caught

A new way to give a command that has a row already (a second button for the same thing) leaves marks the list knows, unless its
control is of a new family. The stage's review and its sign-off ask for the row there.

## What has no script yet

`no_script` in the list names each, with its reason, and `make gestures` tells them; a row of the same id takes it out.
The wheel over the compendium's rows (a script meets too few substances to fill the page), and the pipette's tip moved by
the . and , keys (Tab does not reach a vessel with the pipette in hand; Screen's mend first).
Protective equipment and a fume hood are no gestures on main (Mishap, 2026-12-25); their stages bring their rows.

## What writing the scripts found

| Found | Where |
|---|---|
| The thermal camera's palette buttons carried each other's names, since Stage 48 | Stage 1454, Screen |
| By hand, a label, a puzzle's hint and its walk-through were told as the bench's bare square behind them | mended here |
| A spoilt puzzle's card, which takes every press, was told neither by the keyboard's order nor by the players' (since Stage 1209): one who does not see the screen was stopped with no word why | mended here |
| The details read past the end of the screen's things: the last thing pointed at was kept by its place in the list when Supplies' tab changed or another bench opened (std::bad_alloc on Linux, run 51842468092; ASan, run 51845381323: `paint_readout`) | mended here; `CHEM_ASSERT` there |
| `click shift` let go without the shift key, so the thing was picked up | mended here |
| Of several things chosen (a rectangle, a click with shift) one alone is told as chosen, by its readings | for Screen |
| With no reading recorded the notebook's logging buttons are told, nameless, where nothing is drawn; its submit and merge are, always | Stage 1462, Screen |

## Tests

- `test_gestures.cpp`: every row has its script and every script its row; what is unlisted is told, and an excuse no longer
  true; a script that does nothing, another thing, or shows nothing does not pass.
- `test_gestures_1.cpp` to `_4.cpp`: each script played, a share each; what is on their screens is listed.
- `test_puzzles_1209.cpp`: a spoilt bench's card is told, its words and its two buttons, and nothing under it.
  Seen failing with the mend taken out (run 51844254969: one case of two, that check alone).
- `test_hand_player.cpp`: a label pointed at is told, and pressed it opens.
- `test_hand_player.cpp`: Supplies' tab changed under the last thing pointed at. Before the mend the assert fired in two
  scripts (supplies_tab, author_bench), after it in none.
- `gestures_self_test`, `gestures_list` (ctest): what is owed and since when; the file as the tool writes it.
- `errors_self_test`: `gesture_owed` fires past three days (seven for the list's first rows, the Inbox's word on request 1544), with the reason where one is given, and not without.

## Records

None moves: marks are kept by the player by hand alone, and the screen keeps its commands only once asked.

## Main merged after 779 (2026-12-27)

- Main's gear (Stages 1550, 1559, 1570) puts the person's pill first in the Tab order: `focus_back` says "goggles",
  `focus_keys` and `focus_arrows` take their old paths seven stops on.
- `do lift`, `do set_down`: no gesture: the screen tells the lab what is in the hand (Stage 1559, `tell_hand`);
  taking up and putting down are `take_up` and `put_down`.
- `do wear`, `do take_off`, `gear`: not played, while no bench offers gear (each piece "not on this bench"; tested in
  `test_gear_pill.cpp`, `test_gear.cpp`). The inbox's condition (q1748): the excuse ends by itself. `test_gestures.cpp`,
  "wearing gear is excused as not played only while no bench offers gear", fails once any JSON under `data/` (its schemas
  aside) holds a `gear` list that is not empty while the three are excused, naming Playtest to add the rows and scripts
  (Puzzle's 2a, "Carry it safely", the first bench with gloves, after Mishap's 1551). Its self-test: a bench offering
  gloves with the excuses kept is told; none offering, nothing. Planted on fizz (`"gear": ["gloves"]`), it fired on all
  three.
- Records: the times made again on the merged tip moved only main's drift (flames, oxygen_chlorate, specific_heat, as on
  1616's merged tip): `data/times.json` stays main's.
