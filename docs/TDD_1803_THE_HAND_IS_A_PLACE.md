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

- `take_into_hand`: the HEAT of the burner it was over is cut first (the flame is left burning, with nothing over it;
  the rig's RECORD stands -- see "The rig's record is the picture's" below), then
  `leave_bath_exchange` takes away what the bath GIVES it -- the mouths disconnected, the faces it touched, the walls
  forgotten -- while where it stands is kept until it is really elsewhere, and the square it stood on is copied onto it
  so the hand starts where the thing was.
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
3. **heldsaved** -- the HAND survives a save (Stage 1559, main's own case), the WAY BACK does not. None of `was_in`,
   `was_under` or the remembered square is written, so a held vessel loaded from a save lets go where it stands -- the
   same answer the rule gives when the old place is taken. The heat's cut crosses the save with the hand: the loaded
   bench holds the cup over the burning lamp for 30 s and raises it by less than the limit, as the live one does.
4. **heldrigged** -- a cup lifted out of the bath is stood into the flask with no set-down in between.

## The rig's record is the picture's, and it is not cut at the lift

A burner keeps a record of the vessel over it (`under`). The heat runs along an edge of its own; the RECORD is what the
picture is drawn from -- the tripod under the vessel, its gauze, the burner's own place on the screen. I cut both at
the lift, and that was wrong in a way no case of mine caught and `sm1_rows.5` did.

**The measurement.** Quota's eleventh step pours the beaker into the funnel, and the beaker stands over a lit burner.
The lab's clock STANDS STILL while a hand is at work, so everything a gesture says falls on one tick. A probe on every
command the lab was told at the failing tick, 1332.263209 s -- the row's own time to six decimals -- printed:

    {"do":"lift","item":"beaker"}
    {"about":true,"do":"pour","from":"beaker","ml":100.0,"to":"funnel"}
    {"carried":true,"do":"set_down","item":"beaker"}

and a count of the cuts over that one walk: **340**. Switched runs, one knob at a time: with the cut left out the row
PASSES; with the soot left out it still fails. So it is the record the eye sees, not the soot -- 6 tiles, 78.06 on the
eye metric, in a frame of 0.031 ns, with no cause the game knew.

**The rule now.** The lift cuts the heat. The record goes when the vessel is really somewhere else:

- carried off by a `move` while held, or let go on a different square: the burner loses its vessel there, where the
  vessel is already elsewhere, and the screen's own fade takes the tripod out over ITS clock (Stage 547), which runs.
- let go on the very square it was lifted from -- a guided pour lifts the beaker clear, pours and puts it down where it
  stood -- that is the way back, not a new place: the rig is never cut at all. Cutting it here only moved the flash one
  tick later, which is the first thing the row said when the lift stopped cutting.
- a held vessel is no thing its burner holds down (it may be carried), and a burner whose vessel is in the hand is free
  for another vessel to be set over it -- the held one's way back is left pointing at it, to be found taken when the
  hand lets go ("put down beside ..., its place is taken").

**The same law for the bath.** A bath is a holder like a burner, so it answers the same way. `leave_bath` is in two
halves now: `leave_bath_exchange` -- the mouths, the faces it touches, the walls it shared -- which the hand takes away
at the lift, and `leave_bath_place` -- `stands_in` and the bath's own shape -- which is given up when the vessel is
really somewhere else. The bath's shape holds the room the vessel takes up in it, and Stage 646's `risen_out_ml` glides
that out as the vessel rises, counting what STILL STANDS IN; given up at the lift, the level fell in a frame of no lab
time, 102 tiles of it (charles, `sm1_rows.3`; with the take-out left out, that row passes). Letting go where it stood
makes the rig and the bath again by their own laws, from a clean record.

**A vessel held in the flame is drawn in it and not heated.** That is the user's rule (2026-12-29), and the control
holds it: 30 s in the hand over a burning lamp raises it 0.5440186967 C against 0.5440182003 C with the flame snuffed,
a difference of 5e-7 C. It holds across a save too: the record crosses the save with the hand, the heat's cut path
crosses with it, and the loaded bench raises the held cup by the same nothing over half a minute.

## The rule is one rule

A sweep over every bench and puzzle the game ships lifts each vessel that stands in another straight out, lets it go
where the hand found it, and weighs the lab both times. Only TWO of the two hundred benches ship a nest, so where there
is none the case makes one -- the first pair the bench will take, at most thirty tries. The run: **200 benches and
puzzles opened, 113 vessels standing in another (111 of them stood there by the case), 113 lifted out by the hand, 113
back where they were**, and no species moved by a single unit of 1e-12 mol.

## Two edges the rule has to answer for

- **A cup pinned by its thermometer.** Main refuses to stand such a cup in a bath ("cannot be moved as it is: it is
  joined to something") and refuses to carry it, alone or with the thermometer named in the same move. The hand may
  still lift it, as it could before this stage, and can then only let it go where it was -- which the rule does, since
  the hand never moved. Written down as it is; whether the lift should be refused instead is asked of the Judge (2179).
- **The burner's place, taken.** Another vessel goes over the lamp while this one is held. Letting go puts it down and
  says the same sentence it says of a bath, so the stage adds one new text and not two.

## What the Judge sent back (2179), and what each answer cost

1. **The screen never asked.** Still 5 showed no pour, and the reason was the stage's own hole: `ui_controls.cpp` asked
   the lab to lift a thing only where its place was `"bench"`, and a cup in an ice bath stands `"in"`. The pointer
   dragged the picture and the lab knew nothing of it, so every pour from that "hand" was refused with the user's own
   sentence -- `"cup" stands in "bath": take it out first`. The screen now asks for a vessel standing in another too.
   The case drives the pointer as a person does, on puzzle 22's own bench, and pours 5.000375453373046 mL; with the
   screen put back as main has it, the same case fails on that sentence.
2. **A save keeps the hand; the way back it does not keep.** I built this the other way first -- the save written from
   a copy with the hand emptied, the cup put back in its bath -- and main said no in a case of its own: Stage 1559's
   "a bench saved with a cup in the hand opens again with it in the hand" (`test_marks`). Main wins, and `lab_save.cpp`
   is main's line again. What does NOT outlive a save is the way back: `was_in`, `was_under`, `was_col`, `was_row` are
   derived, never written, so a cup opened in the hand is held by a hand that does not remember the bath and letting go
   of it over nothing leaves it where the hand is. The lab that wrote the save still has its way back. The two cases
   walk both halves. No digest moves: places are not digested.
3. **The thermometer goes with the cup.** Main refused the carry, the pour and the standing, each by the Stage 71 rule
   that anything standing IN a vessel pins it. A vessel IN THE HAND now takes its passengers into a move, is tipped
   with them, and may be stood in a bath with them. Nothing outside the hand changes.
4. **Every rig, measured**: the funnel on the flask goes with it; a clamped vessel is no thing a hand lifts (Stage
   1199); a racked tube keeps place `"bench"` and was liftable before this stage; and a tube laid into the flask's
   mouth keeps its end while the flask is merely held, loses it when the hand carries the flask ten squares away, and
   finds it again when it is carried back -- the geometry doing the cutting and the rejoining without a rule of its own.
5. **The burner's notice**: the same sentence, as the Judge allowed.

## Tests

`native/tests/game/test_in_hand.cpp`: 14 cases, 1117 assertions. Written before the mend, and failing on it
(`"cup" is not a thing on the bench a hand lifts`).

## The stills

`data/plays/in_hand.json` (LAB_SHOTS -> build/inhand): the bench, the 50 mL jar stood in the 250 mL beaker, the jar
lifted out and held, carried over the conical flask, 5 mL poured from the hand, and let go on bare bench. NOT puzzle
24's own bench: a play cannot open a puzzle today -- "menu:puzzles" pressed through the harness opens the supplies
panel, and "experiment:cold_back" finds no row, the puzzle list not being the experiments list. The puzzle's own cup
out of its own bath is tested natively, on `data/puzzles/cold_back.json` itself.

## The only new words

`put down beside "<the vessel>", its place is taken` -- an Event notice, said when the hand lets go over nothing and
the place it was lifted from has been filled meanwhile.
