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

- `item_at`, on the bench, leaves out with the thing in hand all that stands on or in it, and what a rack, a black card or a centrifuge holds in
  its places (`held_by`: the lab's `move` carries those with it), at any depth (`carried_by`). Hover, both buttons,
  the chips, the pour, the drop and a pipette's tip all choose their target there.
- The right button where such a thing stood says what it goes with ("cup" goes with "bath": put "bath" down first), and opens nothing. The left button there puts down what is in
  hand, as on any bare place (where the lab refuses the move, it goes back and says why, as before).
- `drawn` never takes the hand's place from a thing that goes with it: a second lock, for a target chosen some other way.

## Tests

`native/tests/game/test_held_target.cpp`: puzzle 22's bath with its cup, each button; its flask with the funnel; a spirit burner and the
beaker over it; a rack and a black card with a tube in them. The pointer goes by frames and rests half a second before the press, then 30 frames are played; each place is pressed: where the thing
stood and where it is drawn in the hand. The sweep plays the same over every bench of `data/benches` and `data/puzzles`, for what is shipped
standing on another thing and for all a command can stand, set over a burner, attach, weigh, load or turn over there, once for each make of the two, with each
of the two in hand. 200 benches, 308 makes of two, in 10 entries; each make must be lifted and pressed, both ways about, or the case fails
(eight makes only with the holder in hand, for a reason the case reads itself: three inside a centrifuge, one clamped by its puzzle, four a beaker
set on another's mouth, where every press takes the lower one). The sweep plays what stands on
a bench as it opens, not what is in its cabinet (so no rack or black card: they have their own case);
the makes are dealt among them, not the benches (dealt by bench, a make common to many was played in each: near an hour in all).

What stays on the bench when its neighbour is lifted is still asked about, as before: a flask lifted from under its funnel, a burner from under
its beaker (neither goes with the hand; the menu opens on main too, and nothing crashed there).

fails on base: held target: puzzle 22's ice bath in the hand with the cup in it, the cup pressed with the right button at a person's pace: the screen goes on, and says why nothing is asked (Stage 1782): the test process ends in SIGSEGV in the first frame after the press, from focus_targets with the panel open, the bath in the hand and the cup its target

fails on base: held target: over every shipped bench, each thing that holds others in the hand and each of them pressed, and the other way about, with either button (Stage 1782): on main its first failed check is that the menu asks about a thing that goes with the hand (run 52973260611, a process of its own)

passes on base: held target: the ice bath in the hand with the cup in it, the cup pressed: nothing is poured into what goes with the hand (Stage 1782): the left press emptied the hand on main too (the bath goes back to its square: a vessel another stands in is not moved); the case holds that the mend leaves it so, and that no pour into the cup begins

passes on base: held target: puzzle 22's flask in the hand, the funnel that stood over it pressed with either button: the screen goes on (Stage 1782): the funnel stays on the bench, so main was right to ask; the case holds that the mend does not take that menu away

passes on base: held target: a spirit burner in the hand, the beaker that was over it pressed with either button: the screen goes on (Stage 1782): the beaker stays on the bench, as the funnel does; the case holds that the mend leaves the pair alone

fails on base: held target: a rack or a black card in the hand with its tubes, a tube pressed with either button at a person's pace: nothing is asked, and the left button sets it down (Stage 1782): the right press asks what the holder does to its tube there (no crash)

## The review (2026-12-31, e8527190f)

It blocked the stage, rightly. The rule left out what a rack holds: `carried_by` followed `holder_of` alone. The sweep threw away every pair that
was loaded, weighed or set over a burner, though this text said it played them, and it counted pairs it had not lifted. All three are mended above.
Also in this stage: THIRD_PARTY.md's Godot row names the rule by which it cuts a polygon, in `native/game/src/drawable.cpp`, which Stage 1778 added.

The second (52a5275b5) passed it. Mended after: the message said a rack's tube was in the hand, and a rack's tubes are drawn on the bench until the
rack is put down (so on main; drawing them with the hand is a stage of its own); the sweep's ceilings hold for each part; the left button's case
reads that the rack moved with its tube, and that the bath, which the lab never moves while a cup stands in it, went back and said so.

## Why no test had done it

No test played the screen at random: the random hands of the tests move syringes and a pour's bars, and every scripted play puts a vessel's
passenger down before it lifts the vessel. The move is a gesture of the list now (`data/gestures.json`, `right_on_its_own`), and the sweep is
this stage's. A random hand on the whole screen is a stage of its own (row screenfuzz, 01-06).
