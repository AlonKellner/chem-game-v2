# Stage 1398: a vessel held under the tap (tap track T4)

The user (2026-12-24, the tap track): a vessel filled from the tap to a height chosen on its bar. The inbox (q1372,
2026-12-25): "T4 held (follow the pour bar's gesture exactly: vessel stays in hand while it fills, let go early stops the
tap; name the reading built in T4's ask)". Session Screen (2026-12-25) reviewed the design: Stage 647's hold
(`hand_held`, `held_x`, `held_y`, `held_since`) places the vessel, the bar on the side away from the pillar, a state of
its own beside the pour's hand (a fill has no tilt), the bar's second the pour's own counter.

## What changes

- **The lab** (`kinds.cpp`): `fill {tap, item, to_ml, rate}`: `item` is an open vessel on the bench held under the
  spout; refused if it is stoppered, burst, in something, or over its brim (as Stage 1378's). `Item::held_under` (saved
  since 1398) names it; `under_tap` gives it first, so the tap's water lands in it (`aired`) and `step_fill` measures it,
  wherever its squares are. It is let go as the fill ends (reached, or what was under it gone) or as the handle is
  turned (`cap`, a hand shutting it).
- **The screen** (`ui_tap.cpp`): with a vessel in hand (one on the bench, not a group), a press over the tap (what
  hangs) begins it: the vessel goes from where it was drawn to under the nozzle over `HAND_S` and is held there
  (`hand_held`, kept while `tap_fill` is set). The bar (`tap_bar`) is the vessel's own pour bar: its foot at the
  vessel's foot, beside it on the side away from the pillar; its line starts at what it holds and moves with the
  pointer's height from the press (`tap_bar_target`), locking onto its marks within `SNAP_PX`; the arrows step it a
  mark (its stops: what it holds, its marks over that, its brim). Held still `STILL_S` (the pour's counter,
  `bar_still_s`), with the line over what it holds: `fill {tap, item, to_ml}` (the line less its bed). Moved while it
  fills: `cap 0` until still again. Reached (the tap seen open, then shut): said once, "Filled from the tap to N mL:
  <vessel>". Let go: `cap 0` if it was filling, the bar gone, and the vessel back to the hand over `HAND_S`.
- `pour_bar`, `bar_target`, `bar_stops`, `bar_step`, `bar_target_y`, `paint_pour_bar` and `bar_capture` take the tap's
  bar while `tap_fill` is set; the pointer's move and the arrows reach it as they reach a pour's. `bars_told` and
  `locate` name it `bar:tap` ("fill bar, <vessel>"). `locate("held:<id>")`: the item in hand where it is drawn now (its
  way to the nozzle and back is measured by it).

## The reading built (the inbox's q1372)

Its bar reads **what the vessel will hold after**, in its own printed mL (its marks), from what it holds now up to its
brim: the line is the volume asked of the tap. The pour bar reads what is to be left; this bar reads what is to be
held, as the target bar of a pour (Stage 381) does.

## Tests

- `test_tap_held.cpp` (lab, 3): a beaker held under the spout, its square elsewhere, fills to 150 mL within 0.6 mL and
  the tap shuts and lets it go, none missing it; shut by hand at 0.8 s it stops short and nothing more runs in; a
  stoppered vessel, or past its brim, is refused; saved mid-fill, loaded, it fills on to the same digest.
- `test_ui_tap_held.cpp` (person-paced, 4): carried to the tap and pressed, the beaker goes under the nozzle (its middle
  within 4 px of the tap's), no frame moving it more than 60 px (the way is some 400); `bar:tap` beside it, away from
  the pillar; held still at the press, nothing runs; raised 90 px and held, nothing within its second, then it fills
  to 40–120 mL and the tap shuts, said once; held on, nothing more; the up arrow a mark more and it fills on; let go,
  nothing under the tap. Raised 200 px and filling, moved: shut within 3 frames; still again: filling on; let go early:
  shut within 3 frames, short of the line, nothing more runs, back in the hand with no frame's jump over 60 px.
- (Session Screen's review: every way out ends it, or the vessel would stay held at the nozzle) `end_tap_fill` runs in
  `stop_pouring`, so every way a hand's pour ends ends a tap's fill: Esc, Backspace (to the trash), put back, another
  lab (reset, load, a puzzle's or tutorial's restart: `begin`); `tap_fill_frame` ends it when the hand is empty or the
  tap or the vessel is gone from the bench (a command, an undo). Tested: Esc mid-fill shuts the tap and puts the beaker
  back, and taken up again it is at the hand, not the nozzle; Backspace mid-fill, the button held, the beaker in the
  trash and the tap shut; a reset after it, nothing held.
- Run alongside: `test_ui_tap_front.cpp` (5), `test_tap_fill.cpp` (4), `ui: *pour*` (33), `ui: *bar*` (21).

## INCOMPLETE: by the keys

A key press is a press and a release at once (`KeyMenu`, Enter): the hold this gesture needs is not there by the keys. The
arrows step the bar's line once it is held by the pointer; a fill from the tap by the keys alone is the track's T5
(hands-free: a rest opens the bar, a press fills; the arrows and Enter), which follows this stage.

## Records

None moves: no bench, experiment or play holds a tap with a vessel in hand, and `held_under` is written only while one is.
