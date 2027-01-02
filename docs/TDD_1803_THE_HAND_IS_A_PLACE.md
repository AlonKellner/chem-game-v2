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

- `take_into_hand`: the HEAT of the burner it was over is cut (the flame is left burning; the rig's RECORD stands, see
  below) and its handle forgotten, for the kernel may give that edge to something else; a vessel in a bath leaves it
  (`leave_bath`, main's own) and is held over the bath's square.
- `out_of_hand`: put on another square or in another vessel meanwhile, it stays there. Given no place, it goes back:
  stood again in the vessel it came out of, rigged again over its burner, poured from or not. If the old place is taken
  by then, it is put down beside it and the bench says so.
- What it is GIVEN while it is held (an oven, a burner, a balance) is its new place, and stays at the let-go.
- `off_burner`: the burner whose vessel is really somewhere else lets go of it and stays where it is seen, under where the
  vessel stood. (Left as it was, it went back in one frame to the square it had before it was ever put under anything.)

An earlier form had the screen say `"carried": true` at the let-go. It is gone: since the hand keeps hold while the chips
ask, a thing either has a new place or it has not, and the lab can see which. With it, a cup whose chips were dismissed
was left standing on its bath's own square.

## The four rows, and what each was measured against

1. **heldnested** -- a cup lifted out of the bath and poured into the funnel: 40.0715 mL before, 35.0715 mL after, and
   every species of every vessel unmoved to 1e-12 mol across a lift and a return.
2. **heldoff** -- the one that took three instruments. A bystander cup says the held cup rose 0.544 C in 30 s where the
   bystander rose nothing, which LOOKS like the flame still reaching it. Carrying it away says 0.098 C whether it is
   carried 14 squares or 18, to the digit -- and that is what gave the real cause away: nothing about the distance
   changes it, because the cup carries its own hot wall. The honest control is the SAME cup with the flame snuffed at
   the moment of the lift: 0.5440186967 C burning against 0.5440182003 C snuffed, a difference of 5e-7 C over 30 s.
   The burner gives a held vessel nothing. (The limit, written before that run: equal within 0.02 C.)
3. **heldsaved** -- the HAND survives a save (Stage 1559). The way back is not written, and need not be: the burner's
   record of the vessel crosses the save, and a vessel out of a bath is held over the bath's own square, which no two
   else share. So the loaded lab puts it back as the lab that saved does, to the same digest ten seconds on. The heat's
   cut crosses too: the loaded bench holds the cup over the burning lamp for 30 s and raises it by less than the limit.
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

- carried off by a `move` while held, or let go somewhere else: the burner loses its vessel there, and the screen's own
  fade takes the tripod out over ITS clock (Stage 547), which runs.
- let go where it was lifted from -- a guided pour lifts the beaker clear, pours and puts it down where it stood -- the rig
  is made again by its own law.
- a held vessel is no thing its burner holds down (`fixed_under`, the one place that says so), and a burner whose vessel
  is in the hand is free for another: the held one finds its place taken when the hand lets go.
- on its tripod a vessel is raised over its squares, and the screen took its place from the square under the
  pointer: clicked up and clicked down without moving, a beaker went two squares up and lost its burner (`debug.4`). What
  is raised is on its own place where it is SEEN there again (`own_place`).

## Out of a bath: the rise is fixed once it is clear

`sm1_rows.3` (charles): the syringe lifted out of the cold bath changed at once, 85.07 on the eye over 36 tiles. Two
explanations of mine were tried and were wrong. First, that the bath's record had to stand as the burner's does: `leave_bath`
was cut in two halves for it, and is whole again. Second, that the bath's square copied onto the vessel moved it: with
its own square kept the row failed with the same numbers. Then the two scenes the walk keeps were printed body by body:
at the lift the syringe fell 183 px in one frame, from y 453.3 to 636.5, back into the bath. `lift_need()` says how far a
thing rises to be clear of where it stood: its foot over the mouth while its place is `"in"`, half its width on the bench.
The lab's lift makes the place `"bench"`, and the thing already clear was measured again by the other rule. It is fixed now
at the moment the thing is clear (`rose`), for that hold, and measured anew in the next.

Main had one more of these, found by the same walk: pressed by a hand that is moving already, a thing followed the pointer
until that had gone 4 px and then went to its rise at once (22.6 on the eye in a view seen 2.3 times closer). It rises from
the press itself now (`taken`).

## The chips, asked after a drag

The stills found this and no case had: the pointer's case poured by a lab command, never by the chips. A vessel dragged over
another and let go goes home while the chips ask (main's way: it waits on its own square). Out of a bath, home is the bath,
and "pour" was refused there: `"cup" stands in "bath": take it out first`, the user's own sentence. Such a vessel has no
square of its own to wait on, so it is held over the other while they ask, as one carried by a click is (Stage 647), and
goes home when they are shut (`home_in`, `home_after`). One case presses each answer over the funnel and over its own bath,
every frame walked for SM1.

## The flame between the bench and the hand

Stage 557's rule, the user's, is kept: what is in the hand is before a flame and is no floor for it. But it was a yes or a
no, so the flame under a beaker went free in one frame as the hand took it (13.85 on the eye, 29 tiles) and flattened in
one as it landed (4.63, 31 tiles): the walk of a beaker lifted off a lit Bunsen, carried away, brought back and set down.
The screen has each body's depth between the bench's plane and the hand's already (`Nearness`, Stage 557), so a vessel is a
floor by how near the bench's plane it is, and by how much of the flame it covers (`floor_share`). One reading
(`flame_floor`) where three loops asked the same question.

**A vessel held in the flame is drawn in it and not heated.** That is the user's rule (2026-12-29), and the control
holds it: 30 s in the hand over a burning lamp raises it 0.5440186967 C against 0.5440182003 C with the flame snuffed,
a difference of 5e-7 C. It holds across a save too: the record crosses the save with the hand, the heat's cut path
crosses with it, and the loaded bench raises the held cup by the same nothing over half a minute.

## The rule is one rule

A sweep over every bench and puzzle the game ships lifts each vessel that stands in another straight out, lets it go
where the hand found it, and weighs the lab both times. Only TWO of the two hundred benches ship a nest, so where there
is none the case makes one -- the first pair the bench will take, at most thirty tries. The run: **200 benches and
puzzles opened, 111 vessels standing in another (109 of them stood there by the case), 109 lifted out by the hand, 109
back where they were**, and no species moved by a single unit of 1e-12 mol. The two not lifted stand under bell jars the
air holds down, and the case holds that `place` refuses them in the same words.

## Edges the rule has to answer for

- **What the lab will not let go.** From under a bell jar that is pumped down, and out of a vessel it is joined in, a
  vessel is not lifted: what `place` refuses there, in the same words. The screen asks once in a carry; refused, the vessel
  stays where it stands, and let go of it is back there, the hand empty.
- **A drying oven** is a burner by its kind and stands on its own square whatever was in it: lifted out of it and put
  elsewhere, a vessel leaves it there, and cools as one taken out by the `place` command does. Put in while the hand holds
  it, a dish has not changed its square: the set_down let go of the oven it had just been given, and nine experiments
  (`separate`, `yield`, `copper_cycle`) waited for ever on a dish that never dried. Only the burner a vessel was LIFTED OFF
  lets go of it now (`was_under`).
  Taken OUT in strict mode, the step asked only after the gesture's command and not after the set_down that empties the
  oven, and the clock stood: the screen asks the tutorial again when the hand has told the lab something (`tell_hand`).
- **The burner's place, taken.** Another vessel goes over the lamp while this one is held. Letting go puts it down and
  says the same sentence it says of a bath, so the stage adds one new text and not two.

## Three the lessons found (the runners, 2027-01-01)
- A dish dragged up and let go over the balance it still stands on was refused ("take it off first"): over the body of what
  bears it, it is back on it (`own_place`).
- Not so over its burner: a cup held to a flame is a gesture of its own (a flame test, or "it is not lit", Stage 1374), and the
  first form of the rule above swallowed it (`puzzle_help`).
- A step that waits for a vessel out of its bath (the demo's "The wash water out of its ice", alum's, ammine's) was met at the
  lift, the tutorial went on with the vessel still in the hand, and putting it down was "Not now". A step's `place` and
  `stands_in` read the place a held vessel was lifted out of (`ItemView::lifted_from`) until it is put down, as before this stage.

One number of a record moves: `yield` takes one kernel step more (5210 of 5209; 3038 of 3037 at 100x), its burner's link cut as
the beaker is lifted and made again as it is put down; no reading moves (the inbox, 2286).

## What the Judge sent back (2179), and what each answer cost

1. **The screen never asked.** Still 5 showed no pour, and the reason was the stage's own hole: `ui_controls.cpp` asked
   the lab to lift a thing only where its place was `"bench"`, and a cup in an ice bath stands `"in"`. The pointer
   dragged the picture and the lab knew nothing of it, so every pour from that "hand" was refused with the user's own
   sentence -- `"cup" stands in "bath": take it out first`. The screen now asks for a vessel standing in another too.
   The case drives the pointer as a person does, on puzzle 22's own bench, and pours 5.000375453373046 mL; with the
   screen put back as main has it, the same case fails on that sentence.
2. **A save keeps the hand.** I first wrote the save with the hand emptied, and main said no in a case of its own (Stage
   1559: "a bench saved with a cup in the hand opens again with it in the hand"), so the save is as main writes it. Loaded,
   what the hand holds goes back where it came from, as above. No digest moves.
3. **The thermometer goes with the cup.** Main refused the carry, the pour and the standing, each by the Stage 71 rule
   that anything standing IN a vessel pins it. A vessel IN THE HAND now takes its passengers into a move, is tipped
   with them, and may be stood in a bath with them. Nothing outside the hand changes.
4. **Every rig, measured**: the funnel on the flask goes with it; a clamped vessel is no thing a hand lifts (Stage
   1199); a racked tube keeps place `"bench"` and was liftable before this stage; and a tube laid into the flask's
   mouth keeps its end while the flask is merely held, loses it when the hand carries the flask ten squares away, and
   finds it again when it is carried back -- the geometry doing the cutting and the rejoining without a rule of its own.
5. **The burner's notice**: the same sentence, as the Judge allowed.

## One lift, one set_down

Two faults of this stage's own were a lift told again in the gesture's own frame, and the same lift written twice in the
journal. Both came of the record being cut at the lift; each had a guard in the screen, and with the record kept the guards
were taken out again: the rows pass without them. A case holds the property itself: a whole carry with a pour in it writes
one lift and one set_down.

## Tests

`native/tests/game/test_in_hand.cpp`, the first of them written before the mend and failing on it (`"cup" is not a thing on
the bench a hand lifts`). Six drive the pointer at a person's pace with every frame walked for SM1: off a lit
burner and back; off it and down elsewhere; past a lit burner not its own; out of a bath, let go before it is clear,
lifted out, and lifted again from the bench; and a game opened from a save with the hand full, over a burner and over a bath.

## The stills

`data/plays/in_hand.json` (`LAB_SHOTS=... make pass-cost PLAY=...`), on puzzle 22's own bench: the cup in the ice bath, lifted
out, held over the funnel, 5 mL poured from the hand, and let go over the bath, the chips asking.
`data/plays/in_hand_flame.json`: a beaker over a lit Bunsen, lifted, carried away and set down elsewhere. (Both take the view
whole before anything is in hand: a target past the view presses "whole", and that lets go of what is held.)

## The only new words

`put down beside "<the vessel>", its place is taken` -- an Event notice, said when the hand lets go over nothing and
the place it was lifted from has been filled meanwhile.

## Cases that pass on main, and why they stand (fail-first, 2027-01-02)

passes on base: in hand: a lift and a return move no matter at all, to the integer (Stage 1803): a guard: main's lift moved no matter either, and the new one, which cuts records, must not
passes on base: in hand: lifted off a burner and let go at once, the vessel is back under it and warms again (Stage 1803): a guard: main put it back at once too; the stage cuts the burner at the lift, so the way back is a new one
passes on base: in hand: a vessel pours from the hand exactly as it pours from the bench (Stage 1803): a guard: the same pour on both, to the integer; what is new is where it may start from, held by other cases
passes on base: in hand: every rig a vessel can be in, and what a lift does to it (Stage 1803): a guard of what a lift does not touch: the rigs main already lifted from are lifted from as they were
passes on base: in hand: a beaker carried past a lit Bunsen not its own changes nothing at once (Stage 1803): a guard: a flame that is not the vessel's own never followed it on main, and must not now that the flame follows by distance
passes on base: in hand: a game saved with the beaker in the hand over its lit burner opens with nothing jumping, and the burner has it back (Stage 1803): a guard: main never took it off the burner, so its save had nothing to put back; the stage's has
passes on base: in hand: a whole carry with a pour in it tells the lab one lift and one set_down (Stage 1803): a fault of this stage's own drafts, not of main: the same lift was written twice in the journal
passes on base: in hand: a vessel lifted out of a drying oven and put elsewhere leaves the oven on its own square (Stage 1803): a fault of this stage's own drafts: the oven went with the vessel
passes on base: in hand: a dish taken off a balance and let go over its body, or where it was seen on its pan, is back on it with nothing refused (Stage 1803): a fault of this stage's own drafts: the dish was refused over its own balance
passes on base: in the way: a guided step takes the gesture that clears the lab's own refusal, then goes on; before the refusal, and for anything else, it does not (Stage 689): Stage 689's case, changed only by a row taken out (a tube in a bath, to pour from), so what is left passes as it did
