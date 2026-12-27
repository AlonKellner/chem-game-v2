# TDD 1647: a balloon's shape held for each view alone

Priority 1, a fix forward (found by Watch). Since Stage 1429, with a filled balloon on the bench and a gas burner lit with
its card up, one pointer move cost about 309 ms (the demo: no balloon 0.17 ms, a balloon 2.3 ms, burner card up 309 ms;
`Ui::frame` itself 0.27 ms).

## The mechanism (measured)

`Ui::Impl::balloon_shape` (`ui_geometry.cpp`) keeps the shape each balloon is drawn at in `balloon_drawn`, keyed by the
view's id, and returns the held shape while the new one is within a quarter pixel of it (Stage 1429, SM1). Every `rect`
asks it, `item_at` asks `rect`, and the burner card's `covers_any` (Stage 779) asks `item_at` at 170 points for each of up
to 4 places on each pointer move.

The states log (the test, on the demo lesson played through step 15, every state `balloon_shape` is asked at in ten
pointer moves) answers: TWO states, not one. The cabinet's balloon (place "cabinet", 0.0000 mL) and the one in the outbox
(place "outbox", 792.0505 mL) bear one id, and the two take turns on one entry. Each ask finds the other's shape held, solves
afresh and compares (10.2 cm apart: over the quarter pixel), overwrites the held, and the next ask does the same. As Stage
1429 left it: 10680 compares and 16020 solves anew for ten moves (about 1068 a move), 303 ms a move on a runner (the gate's runner, with Stage 1647's hold: 21 to 33 ms a move, 0 solves anew, 0 compares; the 10680 hit-test sweeps a move that remain are the burner card's `covers_any`, for a stage of its own).
Watch's reading was right. (A run with the entry keyed by id alone and a memo of the last ask failed in the same way: the
memo is lost at each turn.)

## The fix

Each view its own entry (keyed by its id and where it stands), and an entry remembers what it was asked at (gas, mouth,
rubber, the quarter pixel) and its answer: asked again at the same state, it returns the answer, solving and comparing
nothing. The hold's intent is kept: a shape within a quarter pixel of the held one is still the held one. Test-only:
`Ui::balloon_compares()`, `balloon_solves()`, `balloon_asks()`, `item_asks()`, `balloon_states()` with `set_balloon_log()`,
and `set_balloon_hold_legacy()` (the memo off, as Stage 1429 left it, to count beside the fix; to go with the stage that mends `covers_any`, below).

## The tests (counts, never milliseconds)

- `balloon: after step 15 of the demo lesson, ... compares no balloon shape (Stage 1647)`: 0 compares and 0 solves anew with
  the fix, two states asked at (the cabinet's and the outbox's); more than 100 compares required of the old hold (10680
  measured; ms a move printed from a runner: 303 before, the fix's in the gate's log).
- Puzzle 35's own low frame rate (the user's report) is NOT measured here: a play of it was tried and dropped, as it never
  joined or filled the balloon (a drag's right button only opens a menu). Whether its cost is the balloon's outline is open.

## Not in this stage

The burner card's about 680 `item_at` questions a move (`covers_any`, `ui_booknotes.cpp`) are worth a look: its places
could be asked of the bench's rectangles once rather than at every point. Ten pointer moves made 10680 sweeps over the items on the demo lesson (about 1068 a move); left for its own stage.

Known limit: a real and an ideal lab side by side keep one `balloon_drawn` (`swap_face` swaps `view`, not it), so two balloons at one
place and id there still take turns; left for a stage of its own.
