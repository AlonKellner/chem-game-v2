# Stage 1739: the let-go's way back is one ease upright (the user, 2026-12-29: "A, then C"; q1954: "1.1 s")

Stage 1673 (the pour twice as quick) let the bottle stop at once at a let-go (the user's A); this stage is the C that was
put after it: the bottle comes upright in one ease, at a held acceleration, instead of stopping and then turning back.

## The law (one law, one number)
- `LETGO_TURN_ACCEL` 2.95 (the tilt, 1 = about 119 deg, a lab second squared; about 350 deg/s^2): from rest, or from a speed
  already toward upright (a tipping speed is not carried), the turn speeds up at that acceleration to the midway, slows at the
  same one to rest at the target (v^2 / 2x once the slowing begins, at most 1.3 times the acceleration), in 32 substeps a frame.
  T, the way from the pouring tilt to upright, is 1.09 s (the user's "1.1 s", Judge's instruction: no T of our own).
  The first version had 2.83 (T 1.09 at the 100-degree way); 2.95 lands the pace test's count within its limits, 68 and 51 frames.
- Upright, the way to the hand is `RETURN_SECONDS` 1.3 (was 0.5), by the quintic share `10u^3 - 15u^4 + 6u^5` (its slowing 0 at
  the end: the I_u(3,2) share of Stage 174 ended on a slowing the screen read as 40 to 98 a frame). Only the let-go's own way
  (`slow_return`): every other Return keeps 0.5 s (test 615 failed when it was all of them).
- A press inside the ease (`begin_move(Approach, rate, soft)`): the turn slows, stops and goes forward again at the same
  acceleration (no jump: Stage 1673's first try, `evidence/designs/1673_choice_c.patch`, jumped).
- What runs weakens with the tilt by the pour law; the stream only weakens (checked each frame).

## User-visible changes (told to Judge in the ask)
- The acceleration 2.83 -> 2.95; the way back to the hand 0.5 s -> 1.3 s. The pace test's limit BACK60 / BACK45 moves from 47 / 35
  to 66 / 49 frames (+2 slack: limit 68 / 51); WAIT and every smoothness limit stay.

## Readers of `Hand::Return` / `Hand::Back`, and what each does in the ease
- `ui_controls.cpp` `begin_move` (:1516 `by_lab`): the move takes its start speed from the lab's tilt speed when the hand was Pours or Back; the ease's `soft` keeps that speed as `move_v`.
- `say_poured` (:1847): the let-go's ease is `Hand::Return` from its first frame, so "stopped" is true only once what runs is at most `STILL_ML_S` (not at the first frame: the poured-amount sentence would be said while it still pours).
- the press branch (:1912-1929): a press in the ease (eased >= 1, tilt past the lip tilt) begins an Approach with `soft`: the same acceleration.
- the Back update (:2014): unchanged for a let-go with nothing running; the let-go with liquid running no longer enters Back (it begins the ease).
- `ui.cpp` (:1394) and `ui_impl.hpp` (:2459, the veil): Pours only: the ease shows neither.
- `ui_paint.cpp` (:648): `held_back = hand != Pours`: the ease is drawn as a hand-held vessel, as the Back was.

## The press 12 frames after the let-go
The flow never comes back to half in that window: the plan is near its end, or weakened for good. A press there takes up the
turn as above and its pour begins from the weakened flow, never above it.

## Tests
- `ui: after a let-go the bottle comes upright in one ease: every frame judged from the let-go to its rest ...`: every frame
  from the let-go to rest, angle 0 and the arrival included: the turning speed changes by under 10 a frame at 60 and 45 (the
  middle's at 60), the stop in the let-go's own frame (LET_GO_SLACK), what leaves the bottle at most 1.17 / 10.4 / 20.6 mL (the
  limits of 1673, never widened), the stream only weakens.
- Records: none moved by the digests.
