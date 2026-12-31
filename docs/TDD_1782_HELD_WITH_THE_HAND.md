# Stage 1782: what goes with the hand is never its target

The user's play, 2026-12-31 (user_words.md 13:03:40Z, 13:06:53Z): the game stopped with a segmentation fault in "Cooling for a change"
(`data/puzzles/cold_back.json`). The system's report: "Thread stack size exceeded due to excessive recursion", 19,378 calls of
`Ui::Impl::drawn` -> `seen` -> `drawn`, entered from `focus_follow` in `Ui::frame`.

## Cause

A thing that stands in another is drawn where that one is (`drawn(on)`, Stage 557). The thing in hand, held while a panel asks what it
does to another, is drawn over that other's mouth (`seen(to)`, Stage 647). A press with the hand full left out only the thing in hand itself
as its target (`item_at`), not what stands in it. So: the ice bath picked up with the cup in it, the place the cup stood pressed with the
right button. The bath was then drawn from the cup, the cup from the bath, for ever.

## Behaviour

- `item_at`, on the bench, leaves out with the thing in hand all that stands on or in it, at any depth (`carried_by`). Hover, both buttons,
  the chips, the pour, the drop and a pipette's tip all choose their target there.
- The right button where such a thing stood says that it is in the hand too, and opens nothing. The left button there puts down what is in
  hand, as on any bare place.
- `drawn` never takes the hand's place from a thing that goes with it: a second lock, for a target chosen some other way.

## Tests

`native/tests/game/test_held_target.cpp`: puzzle 22's bath with its cup, each button; its flask with the funnel; a spirit burner and the
beaker over it. The pointer goes by frames and rests half a second before the press, then 30 frames are played; each place is pressed: where the thing
stood and where it is drawn in the hand. The sweep plays the same over every bench of `data/benches` and `data/puzzles`, for what is shipped
standing on another thing and for all a command can stand, set, attach, weigh, load or turn over there, once for each make of the two, with each
of the two in hand. 200 benches, 267 makes of two: 9.3 minutes of one core, 24 entries.

What stays on the bench when its neighbour is lifted is still asked about, as before: a flask lifted from under its funnel, a burner from under
its beaker (neither goes with the hand; the menu opens on main too, and nothing crashed there).

fails on base: held target: puzzle 22's ice bath in the hand with the cup in it, the cup pressed with the right button at a person's pace: the screen goes on, and says why nothing is asked (Stage 1782): the test process ends in SIGSEGV in the first frame after the press, from focus_targets with the panel open, the bath in the hand and the cup its target

The left press, the sweep and the others on main: `make fail-first`, below.

## Why no test had done it

No test played the screen at random: the random hands of the tests move syringes and a pour's bars, and every scripted play puts a vessel's
passenger down before it lifts the vessel. The move is a gesture of the list now (`data/gestures.json`, `right_on_its_own`), and the sweep is
this stage's. A random hand on the whole screen is a stage of its own (row screenfuzz, 01-06).
