# TDD 1879: a player by text is told what the picture shows, and the gestures played by 2027-01-02

Playtest's stage. Two parts: the words of the players by text and by hand (`lab/text_player.hpp`, `lab/hand_player.hpp`;
no screen, no kernel, no record), and the marks of the gestures played (`data/gestures.json`).

## The words

On 2027-01-02 beginners played all 80 puzzles by text. What stopped several of them was not the puzzle but what the text
left out and the picture shows.

- **The colour.** "colour: reading" stood for ever: a colour is read from rays that go through the scene a host composes
  for its picture, and a play with no picture composed none. `read_colour` composes it before the screen is told, at most
  40 times, until the colour is settled. Every earlier text play of a puzzle whose clue is a colour is no verdict on it.
- **Empty.** A vessel on the bench with nothing in it is called "empty". Three players carried a goal's empty jug, labelled
  "acid", to their test tubes. A vessel whose contents are hidden is never called so.
- **On the mouth of.** A funnel set on its flask was told by a new square only, and two players thought it had missed.
- **The mouse's card** says which button does which: "left button: take; right button: stir; settings". Three pressed the
  word "stir" or "flame on".

Tests: `test_text_player.cpp`, the two cases of Stage 1879.

## The gestures

A gesture counts as played where a player made it by hand, the recording holds its marks (`gestread.py`) and the
player's own words do not say that it failed. On main e0fb405a13: 41 at the first try, told what but not how; 35 more
told how. The planner's script now asks for a shown plan, since its first pass had been taken without one.

## From the first puzzle to the last

`test_playthrough_1879.cpp` opens every puzzle in order on one screen, each by the next puzzle's button pressed by a
gliding hand, with the progress carried. In the gate every puzzle is given as solved. With `LAB_PLAYTHROUGH=1` each is
locked until its written solution (PZ1's) has solved it on that same screen: Playtest's weekly run, on GitHub's runners.

## What the players said

`docs/roadmap/PLAYTEST_FEEDBACK.md`: a row a puzzle, from every play's answers. (Not `PUZZLE_FEEDBACK.md`: on a Mac that is
the same file as the user's own `Puzzle_Feedback.md`.)

## Gestures that passed only when told how (2027-01-02)

pour_menu_amount, pour_menu_slider, pour_gently, pour_menu_cancel, invert, stopper_in, escape_menu, weigh, weigh_off, balance_away, drag_onto_balance, burette_tap, planner, camera_controls, volumetric_mark, storage_scroll, spectro_put_in, spectro_take_out, spectro_away, ideal_beside, take_a_copy, calculator, spoilt_again, viewer_probe, viewer_probe_home, flame_test, stand_in, lay_tubing, divider, supply_amps, lead_off, burette_over, lead, mouse_outline, centrifuge_scan.

Not yet played (32): beam_wavelength, burner_air_knob, burner_gas_knob, camera_frame, condenser_outlet, condenser_outlet_off, drag_onto,
goal_chip, label_ring, parts_card, plunger_hold_at, pour_bar_key, pour_by_hand, pour_next_cup, pour_stop, pour_to_a_line,
reaction_law, record, right_on_its_own, salt_bridge, sample_drops, shake_by_hand, shake_key, slot_card, sorted_again,
spirit_under_menu, stopper_out, syringe_tube, tap_held, tare, tubing_off, wipe. Fourteen of these were met by the recording while the
player's words said no or were unclear; they are not counted.
