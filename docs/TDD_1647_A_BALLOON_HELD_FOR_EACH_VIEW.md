# TDD 1647: a balloon's shape held for each view alone

Priority 1, a fix forward (found by Watch). Since Stage 1429, with a filled balloon on the bench and a gas burner lit with
its card up, one pointer move cost about 309 ms (the demo: no balloon 0.17 ms, a balloon 2.3 ms, burner card up 309 ms;
`Ui::frame` itself 0.27 ms).

## The mechanism (what is known and what is not)

`Ui::Impl::balloon_shape` (`ui_geometry.cpp`) keeps the shape each balloon is drawn at in `balloon_drawn`, keyed by the
view's id, and returns the held shape while the new one is within a quarter pixel of it (Stage 1429, SM1). Every `rect`
asks it, `item_at` asks `rect`, and the burner card's `covers_any` (Stage 779) asks `item_at` at 170 points for each of up
to 4 places on each pointer move. Old code re-solved the shape and compared two outlines on every one of those asks.

Watch's diagnosis, read in code but not shown by a test here: a Supplies copy of the balloon (a view after `supply_base`;
only a bench item without "at", so in `lab.json` and author mode, not in `demo.json` nor puzzle 35) bears the bench
balloon's id and took turns with it on one entry, so the hold never held. This stage's tests do NOT reach such a bench:
the separate key for a supply is untested here, and the demo's own cost is mended by the memo (the second part below).
A case on a bench with a filled supply balloon is owed. Known limit: a real and an ideal lab side by side share one
`balloon_drawn` (`swap_face` swaps `view`, not it); left for a stage of its own.

## The fix

- One entry for each view: a supply's copy is keyed apart from the bench's (by its place in `view.items`).
- An entry also remembers what it was asked at (gas, mouth, rubber, the quarter pixel) and its answer: asked again at the
  same state, it returns the answer, solving and comparing nothing. The hold's intent is kept: a shape within a quarter
  pixel of the held one is still the held one.
- Test-only: `Ui::balloon_compares()` (balloon_moved_cm's calls), `balloon_asks()`, `item_asks()` and
  `set_balloon_hold_legacy()` (the hold as Stage 1429 made it, to count beside the fix; to go once its count is recorded).

## The test (counts, never milliseconds)

`balloon: a pointer move over a bench with a filled balloon and a burner's card up compares no balloon shape (Stage 1647)`
in `test_balloon.cpp`: the demo's fizzing balloon, the pointer rested on the burner (its card up), then pointer moves that
change no balloon's state: the count of compares does not move. The count is 0 by the test's assertion; the old hold's count is printed to the log, not asserted. Puzzle 35 played action by action (a second test) shows 0 compares before and after: its low frame rate is not the balloon outline.
Stage 1429's tests and the SM1 balloon tests are held as they were.

## Not in this stage

The burner card's about 680 `item_at` questions a move (`covers_any`, `ui_booknotes.cpp`) are worth a look: its places
could be asked of the bench's rectangles once rather than at every point. The question is cheap now; left for its own stage.
