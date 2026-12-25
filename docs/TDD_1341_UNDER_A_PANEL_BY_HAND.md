# TDD: Stage 1341, the hand player is told what a panel hides

A beginner playing `job` by hand (2026-12-25) had pressed the "supplies" tab in step 1, which pins its panel open. Step 5
asks for the beaker, which stands behind that panel. `screen` listed the beaker at 340,938 as if nothing lay over it;
each press there met the panel, and the play ended at step 5 of 20.

- `HandPlayer::screen` says after such a thing's place what lies over it: "under the open supplies panel". It asks
  `Ui::covered`, as the named player's refusals do (Stages 1151, 1230). What is in the hand is left out.
- Test: `job`'s beaker, free; under the pinned panel; free again once the panel is let go. `test_hand_player.cpp`.
- The same day a beginner playing `standard_addition` by hand left the notebook open at step 17 of 19 and could not put a
  cuvette down: four presses met the notebook, and the pointer was told to be "over the bench's square 32,17".
  `HandPlayer::here` says "over the open notebook, where it has nothing to press". Tested with that experiment's bench.
- Not changed: a pinned panel and one only pointed at are told alike ("selected"), and pressing the tab says nothing
  (the element tree's, for Screen).
