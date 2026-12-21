# TDD 647: into the bath (Stage 647)

**In short:** standing dumas's flask in the water bath (drag it onto the bath, choose "stand" on the panel that asks), the
flask was drawn at a corner of the screen for as long as the panel asked, 450 px from the bath, then followed the
pointer to the panel's button and glided back into the bath from there; the bath's level rose all at once. Now the hand
holds it over the bath while the panel asks, its foot rising over the bath's mouth, and stood in the bath it goes down
into it, the level rising as it goes in.

The inbox's order (request 78, Stage 646's sign-off, 2026-12-20): of 646's Open rows, "step 7, putting the flask into the
bath (yours next)". Built on Stage 646 (its branch: `Landing::out_of`, `risen_out_ml`).

GAME_SPEC §13.3 (the take-up's rule), one paragraph added. No lab behaviour changes, no record of the lab does: only
where the screen draws a vessel held over another while the panel asks, and how it goes in.

## 1. What was seen (step 7 traced frame by frame)

dumas's step 7 plays `drag item:flask to item:bath` (let go with the right button, over a vessel: the panel asks what to
pour or whether to stand it there), then `click panel:stand`. dumas is seen 1.91 times closer.

| Frames | Before | Cause |
|---|---|---|
| to 132 | taken up, carried to the bath, let go over it | as designed |
| 133–244 (the panel asking) | drawn at (2.8, 56.4), 446 px from the bath's middle | the panel takes the pointer: `room_at` is false while it is open, so the pointer is not laid out as the room's (`ui.cpp`) and `px`, `py` are the screen's pixels; what is in hand is drawn at the pointer as if it were in the room's layout (`drawn`), and the hand's layer lays that out again (`ui_readout.cpp`) |
| the click on "stand" | follows the pointer from above the screen to the button | the pupil's pointer comes to the button from 200 px left and 100 above it (`Pupil::person`); a person's would come from the bath |
| then | glides from the button into the bath | its landing, from there |
| the frame it is in | the bath's level up 4.5 cm at once (main); 1.46 cm in a frame on Stage 646's branch | it went in at the depth it was let go at |

## 2. What changes (`native/game/src/ui_impl.hpp`, `ui_press.cpp`, `ui_controls.cpp`, `ui_readout.cpp`, `ui_compose.cpp`, `ui.cpp`)

- **`hand_held`, `held_x`, `held_y`, `held_since`**: set as the panel opens over another vessel with something in hand
  (where it was let go, in the room's layout). `hand_x()`, `hand_y()`: where the hand holds what is in it, the pointer,
  or that point while `hand_held`. `drawn` (what is in hand), the hand's layer (`ui_readout.cpp`) and the hand's
  crossing of the view's edge (`hand_follow`'s `over`) read them, not the pointer.
- **Over the other's mouth**: while `hand_held`, what is in hand rises over `HAND_S` until its foot is 4 px over the
  mouth of the vessel the panel asks about (none, where it is over it already).
- **Into it from there**: `lands()` gives the landing the vessel it was held over (`Landing::out_of`, Stage 646's), so
  stood in that one it is not traced inside it from the first (`let_into`) but goes down into it as anything is set
  down (Stage 557: to above its place, then down); Stage 646's `risen_out_ml` has the liquid rise as it goes in.
- `hand_held` ends when it is put down from the panel (`put_back`, after its landing is taken), or with the panel closed.
- **The hand's point is the room's wherever the view is** (the inbox's condition on the sign-off, request 80: the cause
  was general). `hand_px`, `hand_py`, set at the top of every pointer event: within the view, seen closer, the point the
  view puts there in the room's layout, also where something over the view takes the pointer and `px`, `py` stay the
  screen's (its buttons, a panel, the notebook); elsewhere the pointer as it is. Everything drawn in hand reads it
  (`hand_x`, `hand_y`): a vessel or anything carried (`drawn`), a part from the cabinet at its full size, a selection
  carried, a probe's tip (`probe_point`), a camera's frame (`camera_frame`), a wire, a sensor's lead or a drain's line
  to the pointer and a part being made (`ui_paint.cpp`), the hand's layer (`ui_readout.cpp`) and its crossing of the
  view's edge. Carried over the view's buttons in dumas's view, the flask jumped 690 px in a frame before.

## 3. Verification

- `lab_tests` "smooth: a flask stood in a bath is held over it while the panel asks, and goes down into it (Stage 647)"
  (`test_smooth_screen.cpp`): dumas to step 6, then step 7's two gestures at a person's pace, 30 frames after. A second
  into the panel's asking the flask is over the bath, its foot over the mouth; no frame moves it by a quarter of its
  height; its stopper keeps its place on it to half a pixel; the bath's level rises by over 1 cm, never by a quarter of
  that in one frame, and never falls. On Stage 646's screen code it fails: 446 px from the bath's middle, 535.5 px in a
  frame, 1.46 cm of 4.55 in a frame.
- `lab_tests` "smooth: a flask in hand carried over the view's buttons stays at the pointer (Stage 647)": dumas's view
  (1.91 times closer), the flask taken and carried in 60 steps to the view's "whole" button. No frame moves it by a
  quarter of its height, and over the button it is where the pointer has it. With the panel's fix alone it fails: 690 px
  in a frame, 699 px from the pointer.

| | Before (Stage 646's branch) | After |
|---|---|---|
| Where it is while the panel asks | (2.8, 56.4) | over the bath, its foot 4 px over the mouth |
| Most it moves in a frame | 535.5 px | 28 px (rising over the mouth, and going down: as any glide) |
| Most the level rises in a frame | 1.46 cm | 0.95 cm, of 4.55 |

- The SM1 walk (`chem_tool smooth dumas --json` on GitHub's runners, run 50687353143, 599 s; held to Stage 646's
  record): nothing new, nothing worse; 2 rows gone, 2 stand. `bench/smooth/dumas.json` made again (rows gone only).

| Step | Thing | Stage 646's record (eye, tiles) | Now |
|---|---|---|---|
| 4 A little of the unknown | unknown | 9.4, 11 | gone: its bottle let go over the flask, the panel asking how much to pour (the same panel, held as it asks: not traced further) |
| **7 Stand the flask in the bath** | **flask** | **119.9, 30** | **gone** |
| 12 Out of the bath | the screen's own | 63.2, 3 | stands (the burner's flame put out: T-BURN's, Stage 646's Open) |
| 13 Cooled | the screen's own | 17.2, 341 | stands |

- On Stage 646 merged with main (Stage 633's bath 750 mL; run 50699381517, 439 s): held to this record, 2 rows stand,
  nothing new or worse (from main's 7: 646 takes 3, this stage 2).

## Phases

| Phase | What | State |
|---|---|---|
| 647.1 | Trace step 7: the pointer in the panel's frame laid out as the room's; the level at once | done |
| 647.2 | `hand_held` and the hand's point; over the mouth; into it from there; the test; GAME_SPEC §13.3 | done |
| 647.3 | The SM1 walk on the runners; dumas's record made again (rows gone only) | done |
| 647.4 | Signed off by the inbox, on the user's behalf (2026-12-20; inbox request 80), with a condition: the same path elsewhere, fixed here if a few lines do it | done |
| 647.5 | The hand's point the room's wherever the view is, for everything drawn in hand; the test over the view's buttons | done |

## Open

- The SM1 walk ran before 647.5; 647.5 changes only what is in hand while something over the view takes the pointer,
  which dumas's walk does not do. Main's daily walk holds every experiment to its record.
