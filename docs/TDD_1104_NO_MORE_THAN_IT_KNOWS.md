# TDD 1104: the text players say no more than they know (Stage 1104)

From the first round of plays by hand (2026-12-24; Stage 1039's `--hand`), two sentences of the players' own that misled:

- **"Nothing on the screen changed."** In `galvanic_cell`, a click on the meter's black jack and one on the zinc rod's top
  clip a lead on. The lead is drawn and in no element of the tree, so both clicks were answered so; the player by hand took
  the jacks for dead and gave up, and the player by name reported it. Now: "Nothing that can be told changed (what is only
  drawn is not told).". "It still says: X" stays as it was: X may be an old refusal or the same one again, and the
  player cannot tell which. The gap itself, the leads in no element, is the
  screen's, told to the inbox (question 991).
- **"at 804,32, 200 by 36"** was read as the left edge by one player, who found a button "over" the slider beside it. Now:
  "middle at 804,32, size 200 by 36".

Tests: `test_text_player.cpp` (a first lead clipped on is not answered as nothing changed), `test_hand_player.cpp` (its
player reads the places by the new words, and plays `fizz` to its end). No behaviour of the lab and no record moves.
