# Stage 1933: a boiling's bubbles, and a tubing laid by hand, drawn smoothly

The rows `vacuum` step 4 and `nernst` steps 7 and 11 of main's SM1 walks (GAME_SPEC §12.8: nothing on the bench changes at once), in every walk since
2026-12-27. On Stage 1906, whose way of following the lab's steps it uses.

## What was found

| Row | Before | Cause |
|---|---|---|
| `vacuum` 4, boiling at 60 times the clock | 12.9 over 12 tiles | the bubbles are reckoned anew at each step of the lab, half a second of its time: in one the bubbles that ended below the surface reached it, and the upper water turned white in a frame |
| `nernst` 11, a salt bridge laid | 24.2 over 20 tiles | a tubing laid was there whole in one frame, before the blue of the 0.1 mol/kg copper and its rod |
| `nernst` 11, the same moment, seen once that was mended | 31.1 over 9 tiles | the first bridge, which the second is laid across, goes to a tubing layer (GAME_SPEC §12.3), nearer the eye than the hand's: it stood in front of the beaker on its way down from the hand at once |
| `nernst` 7 | none any more | on Stage 1906 its whole step walks clean |

## What is done

- **Bubbles** (`ui_impl.hpp` `Flowing::Bubbling`; `ui_compose.cpp` `bubbling_now`): how thick they are, where they end and how they thin out on the way up follow
  the lab's by the screen's clock: what is left of the way goes by the same share in each moment, to an e^-6 in 0.3 s. Bubbles that begin come where the lab
  has them; those that end thin out where they were. A reaction's gas bubbles the same.
- **Tubing** (`Flowing::Laid`; `note_tubings`, `tubing_out`): laid by hand it runs out from its first end to its second in 0.3 s; taken off, it goes back. What a lab
  opened, loaded or rolled back has laid is there as it is. A thermometer's stem goes with its bulb, as before.
- **Its layer** (`tubing_layer`, `tubing_depth`): which layer each tubing has is as it was. One that another is laid across waits in the layer it has while a hand carries a thing or one is on its way down; then it
  comes the depth between, toward the eye, in 0.3 s, and goes back the same way.

- **The walk itself** (`Ui::hand_busy`): it begins again from places where no hand is at work, and took one where the chips between two vessels stood open. No
  resume point holds them, so the press on "bridge" met nothing in the screen played again, and the lab's clock, which stands till a guided step has its
  gesture, was a frame behind ("the screen stood at another time"). Open chips are a hand at work now, and so are a tubing half laid and a chosen one's "take off", which the same case met as the bridge came off. It finds no less: such a place is only not begun from.

Nothing of the lab's state, its readings or its records changes; what is drawn alone.

## Tests

- `test_sm1_rows.cpp`: vacuum's boiling at 60 times the clock, and a bridge laid on nernst's bench as its step 11 does: before a blue beaker with its rod, across
  another bridge that stands.

- `test_in_hand.cpp` (main's sanitizers, run 53283561989: `lab_tests.in_hand.11` and `.21`, a read after free): its `thing` gave a pointer into a view that had gone.
  It gives a copy now. No check is changed, and the game has no part in it.

passes on base: tubing ui: a laid tubing is in the scene in its sections: in the placed layer, each vessel's tube of that vessel's complex and the stretch between by itself; crossed by another, a bridge from each rim through every layer to its own, the rest there; what lies in it drawn; the pass's rays the truth's (O9) (Stage 97): it is the older test, which lets 0.4 s more pass before it looks, as the tubing now runs out in 0.3 s; nothing that it checks is changed.

## Left out

- `nernst` step 11, 7.3 s into its play: a meter's lead taken off its jack is gone in one frame (131.6 over 15 tiles). Leads are Artifact's row in the error
  ledger (reported:1798472319), by 2027-01-12.
