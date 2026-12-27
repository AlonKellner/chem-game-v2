# TDD 1647: a balloon's shape held for each view alone

Priority 1, a fix forward (found by Watch). Since Stage 1429, with a filled balloon on the bench and a gas burner lit with
its card up, one pointer move cost about 309 ms (the demo: no balloon 0.17 ms, a balloon 2.3 ms, burner card up 309 ms;
`Ui::frame` itself 0.27 ms).

## The mechanism (measured)

`Ui::Impl::balloon_shape` (`ui_geometry.cpp`) keeps the shape each balloon is drawn at in `balloon_drawn` and returns the
held shape while the new one is within a quarter pixel of it (Stage 1429, SM1). The held shape is a different object from the
one just solved, so every ask re-solved the shape and ran `balloon_moved_cm` in full, even when nothing had changed. Every
`rect` asks it, `item_at` asks `rect`, and the burner card's `covers_any` (Stage 779) asks `item_at` at 170 points for each
of up to 4 places on each pointer move.

Measured by the test below on the demo lesson played through step 15 (Watch's measure: one balloon view, in the outbox,
791.96 mL; no Supplies copy of it): ten pointer moves with the burner's card up made 10680 compares as Stage 1429 left it,
one for each hit-test sweep, and 0 with the fix. Watch's reading, that a Supplies copy sharing the balloon's id took turns on
one entry, is NOT what the measure shows (one balloon view), and no test reaches such a bench: the fix does not key a
supply apart.

## The fix

An entry remembers what it was asked at (gas, mouth, rubber, the quarter pixel) and its answer: asked again at the same
state, it returns the answer, solving and comparing nothing. The hold's intent is kept: a shape within a quarter pixel of the
held one is still the held one. Test-only: `Ui::balloon_compares()` (balloon_moved_cm's calls), `balloon_asks()`,
`item_asks()` and `set_balloon_hold_legacy()` (the memo off, as Stage 1429 left it, to count beside the fix; to go once
the count is recorded).

## The tests (counts, never milliseconds)

- `balloon: after step 15 of the demo lesson, ... compares no balloon shape (Stage 1647)`: 0 compares with the fix, more
  than 100 required of the old hold (10680 measured).
- `balloon: puzzle 35 played action by action ...`: its gestures must land; 0 compares before and after (that puzzle's bench
  has the balloon filled by the fizz and no outbox copy): its low frame rate is not the balloon's outline.

## Not in this stage

The burner card's about 680 `item_at` questions a move (`covers_any`, `ui_booknotes.cpp`) are worth a look: its places
could be asked of the bench's rectangles once rather than at every point. Each pointer move sweeps about 1068 items on the demo lesson; left for its own stage.
