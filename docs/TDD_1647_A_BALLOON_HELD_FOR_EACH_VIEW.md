# TDD 1647: a balloon's shape held for each view alone

Priority 1, a fix forward (found by Watch). Since Stage 1429, with a filled balloon on the bench and a gas burner lit with
its card up, one pointer move cost about 309 ms (the demo: no balloon 0.17 ms, a balloon 2.3 ms, burner card up 309 ms;
`Ui::frame` itself 0.27 ms).

## The mechanism

`Ui::Impl::balloon_shape` (`ui_geometry.cpp`) keeps the shape each balloon is drawn at in `balloon_drawn`, keyed by the
view's id, and returns the held shape while the new one is within a quarter pixel of it (Stage 1429, SM1). The Supplies'
copy of the balloon (a view after `supply_base`) bears the bench balloon's id, so the two views took turns on one entry:
`held` was nearly always the other's, `balloon_moved_cm` ran in full on every call, found a distance far over a quarter
pixel, and overwrote `held`. The hold never held. Every `rect` asks it, `item_at` asks `rect`, and the burner card's
`covers_any` (Stage 779) asks `item_at` at 170 points for each of up to 4 places on each pointer move.

## The fix

- One entry for each view: a supply's copy is keyed apart from the bench's (by its place in `view.items`).
- An entry also remembers what it was asked at (gas, mouth, rubber, the quarter pixel) and its answer: asked again at the
  same state, it returns the answer, solving and comparing nothing. The hold's intent is kept: a shape within a quarter
  pixel of the held one is still the held one.
- A plain counter, `Ui::balloon_compares()` (balloon_moved_cm's calls), for the test.

## The test (counts, never milliseconds)

`balloon: a pointer move over a bench with a filled balloon and a burner's card up compares no balloon shape (Stage 1647)`
in `test_balloon.cpp`: the demo's fizzing balloon, the pointer rested on the burner (its card up), then pointer moves that
change no balloon's state: the count of compares does not move. On main the two views' turns made it grow by hundreds.
Stage 1429's tests and the SM1 balloon tests are held as they were.

## Not in this stage

The burner card's about 680 `item_at` questions a move (`covers_any`, `ui_booknotes.cpp`) are worth a look: its places
could be asked of the bench's rectangles once rather than at every point. The question is cheap now; left for its own stage.
