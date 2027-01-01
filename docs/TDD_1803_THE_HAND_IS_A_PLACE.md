# Stage 1803: the hand is a place of its own

GAME_SPEC §13.24 (the bench's hand). The user, 2026-12-31T19:22:24Z:

> when holding a vessel inside another one and lifting it, it should be possible to do everything that is possible
> when holding a vessel that is not inside another one. So pouring should be possible, as well as rigging it into
> something else before placing it on the grid first.

and, 2026-12-29T18:42:50Z, on what being held means:

> while something is in the hand it is cut off from the burner and from all it was rigged to, until it is put back.

## What was wrong

A vessel standing in another (a cup in an ice bath, a tube in a rack) could not be lifted at all: `cmd_hand` asked for
`place == Place::Bench`, and a vessel in a bath has `place == Place::In`. The player's only way out of a bath was to
stand it somewhere else first, so puzzle 22's cup could not be carried to the funnel and poured the way the bench's own
words describe it.

## The rule

**The hand is a place of its own.** A vessel in it is out of the bath, off the burner, out of the clamp, and nothing it
was rigged to reaches it. Where it came from is remembered only as the WAY BACK, not as a second home:

- `take_into_hand`: the burner it was over is cut off first (the flame is left burning, with nothing over it), then
  `leave_bath` takes it properly out of what it stood in -- the mouths disconnected, the bath reshaped, the walls
  forgotten, the rods split -- and the square it stood on is copied onto it so the hand starts where the thing was.
- `out_of_hand`: if the hand carried it anywhere at all, it is put down there, as any lifted vessel is. If the hand
  never moved -- let go over nothing valid -- it goes back: stood again in the vessel it came out of, and rigged again
  to the burner it came off. If the old place is taken by then, it is put down beside it and the bench says so.

## The four rows, and what each was measured against

1. **heldnested** -- a cup lifted out of the bath and poured into the funnel: 40.0715 mL before, 35.0715 mL after, and
   every species of every vessel unmoved to 1e-12 mol across a lift and a return.
2. **heldoff** -- the one that took three instruments. A bystander cup says the held cup rose 0.544 C in 30 s where the
   bystander rose nothing, which LOOKS like the flame still reaching it. Carrying it away says 0.098 C whether it is
   carried 14 squares or 18, to the digit -- and that is what gave the real cause away: nothing about the distance
   changes it, because the cup carries its own hot wall. The honest control is the SAME cup with the flame snuffed at
   the moment of the lift: 0.5440186967 C burning against 0.5440182003 C snuffed, a difference of 5e-7 C over 30 s.
   The burner gives a held vessel nothing. (The limit, written before that run: equal within 0.02 C.)
3. **heldsaved** -- the way back belongs to the hand, and a hand does not survive a save. None of `was_in`, `was_under`
   or the remembered square is written, so an older game reads these saves unchanged, and a held vessel loaded from a
   save lets go where it stands -- the same answer the rule gives when the old place is taken.
4. **heldrigged** -- a cup lifted out of the bath is stood into the flask with no set-down in between.

## Tests

`native/tests/game/test_in_hand.cpp`: 7 cases, 74 assertions. Written before the mend, and failing on it
(`"cup" is not a thing on the bench a hand lifts`).

## The only new words

`put down beside "<the vessel>", its place is taken` -- an Event notice, said when the hand lets go over nothing and
the place it was lifted from has been filled meanwhile.
