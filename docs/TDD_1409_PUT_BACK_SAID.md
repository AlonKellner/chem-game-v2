# Stage 1409: a refused put-down says where the thing went back

Playtest on a01ebe8a8 (round 3): a cuvette taken out of the spectrophotometer and let go on m1's square said only
`"m1" stands there`, and went back into the well unsaid. It happened three times in one play, and the cabinet did the same
in the 09:53 report. GAME_SPEC §13.1: a gesture the lab refuses leaves the bench as it was, and the screen says why.

## What changed

- `Ui::Impl::drop` is now a wrapper around the drop itself (`drop_to`, unchanged). It keeps the thing as it was
  (`put_down`) until the lab answers, which may be after the drop has returned (a move on the bench waits for what runs
  beside the frame). Within the drop, an answer the lab takes is a step of it (taken off what it stood on) and keeps it;
  the next press forgets it.
  When `acted` takes a refusal that left the thing where it was (its place, squares, holder, the vessel it stands in),
  the refusal gains a sentence (`said_back`): `"m2" is back where it was, at "spec"`. An answer the lab took forgets it.
- The place is said from the view's relations, one rule for every kind (`back_where`):
  - at the instrument it stands on (a balance's pan, a spectrophotometer's well);
  - in its holder (a rack);
  - on the vessel it is on;
  - in the vessel it stands in;
  - on its square (the bench);
  - in Supplies.
- A supply's copy, rolled back, is not told: nothing was taken. A drop the lab took elsewhere keeps its own words. The
  screen's message stays a refusal's (verify fails a play on any other).

## Tests

- `test_ui_put_back.cpp`, at a person's pace (a `HandPlayer` presses, moves for 0.8 s and lets go):
  - the cuvette let go on m1's square says the refusal and `"m2" is back where it was, at "spec"`;
  - c0 let go on m1's square says `"m1" stands there` and `"c0" is back where it was, on its square`. (m1's middle is
    drawn under the spectrophotometer's case, so a press there takes the instrument: c0 stands away from it. The
    instrument pressed and refused there goes to the bench, elsewhere than it was, and only the refusal is said.)
- Fail first: the probe on the branch's base, before the change, read `"m1" stands there` and nothing more, for each of
  six squares around the spectrophotometer.

## Records

None move: no tutorial or session refuses a put-down, and the message is not in a digest.
