# TDD 301: the shadow lab, part 2: side by side (T-KNOB-3)

GAME_SPEC §13.20 (Side by side), §18 D32 as it was. The second of three stages of the theory-against-reality view (the
roadmap's T-KNOB-3, R-KNOB-5, R-KNOB-6; `docs/TDD_300_SHADOW_LAB.md` part 1, Stage 302 the experiments).

The user's words (2026-12-08): "Side by side, where the two views are in perfect sync, if an action is applied at one
side it should be applied in the other side as well. The cursor position in one side becomes the cursor position in
the other side." The plan, approved as proposed: two half screens with their own passes (Stage 250/255's side
screens); the pointer mirrored, with a ghost; the readings beside each other; the notebook's two curves.

**Nothing of the lab changes.** Side by side is the screen's alone: every command, run, save, digest, session and golden
record is the same as before it, digest for digest. A screen that is no pair draws as before.

## 1. What was there

- **The pair** (Stage 300): the ideal lab inside the real lab (`Lab::ideal`), every command given to both, one clock
  (D32); the toggle drawing one of them (`Impl::seen`, `ideal_shown`), each lab's refusal said on its own screen.
- **Side screens** (Stages 250, 255): two replays' screens across the window at half their size, each its own `Ui`
  with its own optical pass at half the pixels (`OpticsCompute::open_beside`), the screen's own draw the frame around
  them; the host shows them while `cg_ui_side_screen` gives a screen.

## 2. What this stage adds

| Piece | Where |
|---|---|
| A face: what the screen draws of one lab (its views, scene, draw list, instruments' displays and probes, the wall it was made against, its pours' streams, its message); the other lab's face kept in step by `refresh`; the toggle a swap | `Impl::Face`, `other_face`, `faced`, `swap_face`, `refresh_face`, `same_items` (`src/ui_shadow.cpp`, `src/ui_notebook.cpp`) |
| "both": side by side, each half a `Ui` whose `draw`, `optics`, `view`, `scene_view`, `pass_scale` are its screen's with its face swapped in | `pair_sides`, `show_sides`, `face_screen`, `face_parent`/`face_k`, `draw_face`, `optics_face`; `Impl::draw_lab` (`Ui::draw` split); `Ui::side_screen` a pair's halves |
| The pointer, the wheel and a pan from the window into the half under them; a drag keeping its half; over the frame, nothing; the half pointed at the face shown; the keys' presses the screen's own points | `window_to_half`, `half_to_window`, `pointer_half`, `MOD_SCREEN` (`Ui::pointer`, `zoom`, `pan`) |
| The ghost: the pointer drawn in the half it is not over | `paint_ghost` |
| The frame: each half named, the half pointed at outlined, where the two labs differ | `paint_sides`, `sides_list`, `readings_apart` (`converge_readings` of each face's view) |
| Both labs' points in the notebook's plot while a pair stands | `src/ui_aids.cpp` |
| Names, the tree and the work: `shadow:both`; `locate` a half's point on the window (`locate_screen` the screen's); the element tree the half pointed at, on the window (`drawn_now`); `sides_shown` in the screen's work (resume, reset) | `src/ui.cpp`, `src/ui_a11y.cpp`, `src/ui_resume.cpp`, `src/ui_press.cpp`; `data/schema/chem-screen-1.json` |
| A play of it for the GPU | `data/plays/shadow_sides.json` |

The Godot host and the C API are unchanged: they show any screen's side screens with their passes (Stage 255).

## 3. Decisions

- **One screen with two faces, not two screens.** Two `Ui`s each given the input would each make the gesture's
  command, and drift apart wherever their labs differ (a bottle burst in one). One `Ui` makes each gesture once, in the
  half it is made in (Stage 300 gives its command to both labs), and keeps one selection, hand, view and set of panels:
  "an action applied at one side is applied in the other". What differs between the halves is only what is drawn of
  each lab: a face. The toggle (Stage 300) is the same swap: `message_hidden` is the other face's message.
- **A face is swapped in, not copied.** The screen's own members hold the face shown; drawing the other half swaps the
  other face's members in (each a move of a few pointers: vectors and maps swap their storage) and back. A scene's
  pointers into its face's view (a vessel's body points at its `ItemView`) stay valid, since the storage moves with
  the face. A test holds each half to the one screen showing that lab at the same pass's scale (scene and text),
  the halves drawn in either order: a member missing from the face would leave one lab's picture in the other's.
- **The half pointed at is the face shown.** What a gesture takes is read in that half's lab (the toggle's rule), so a
  press in the ideal half on a bottle that burst in the real lab takes the ideal one. The half changes only while no
  button is held: a drag keeps the half it began in, to its end, whatever half it crosses.
- **Index for index.** The screen's selection and hand are indices into a lab's items. Both labs are given every
  command, so their items are the same; where a command one lab refused made or took an item, the other half is drawn
  with nothing chosen or in hand, never with an index past its items.
- **The keys act on the half last pointed at**, or the one the toggle's "real" or "ideal" chooses (in a half's corner,
  as on one screen). A keyboard's press is the press of the pointer at the focus, as since Stage 262: its point is the
  screen's own, so it is not mapped from the window, and it is recorded so (`MOD_SCREEN` with the recorded buttons), a
  screen replay giving it back the same way. Every other pointer is recorded as the window gave it, mapped again on
  replay.
- **Where they differ is the record's readings** (`converge_readings`: what §13's record holds, with each reading's
  resolution): the farthest apart in their resolutions first, nine at most, each with both values. A withheld quantity
  is not shown; neither are the masses of what vessels hold where the level reads by instruments alone.
- **Both curves wherever the pair stands**, one screen or two: every command is given to both labs, so both keep the
  same notebook's columns, each with its own values.
- **No new invariant id.** D32 holds the pair to one clock and one input; side by side adds no state to the lab.
- **The governor as Stage 255 left it**: each half's rays the lab's governor's by its share of the pixels (a quarter
  each); the lab's own pass waits. Measured below.

## 4. Invariants

D32 holds as it was (the pair's clock after every gesture made in either half: `lab_tests.shadow` checks it after the
frames side by side). D9: a journal recorded side by side, with gestures in each half and the keys' presses, replays
to its records (`lab_tests.shadow`, the keys' case). O18 at a scale below 1 holds for each half's pass, as for a side
screen's (Stage 255).

## 5. Measured

The frame's own milliseconds on this machine's GPU, the governor on (`make pass-times PLAY=data/plays/shadow_sides.json
GOVERNED=1`: the acid and a lit burner on the free lab's bench, the pair under `no_losses`):

| Mark | Frames | Frame (ms) | Mean | Worst |
|---|---|---|---|---|
| one screen | 130 | 7.73 | 7.71 | 43.70 |
| side by side | 130 | 11.85 | 11.98 | 84.86 (the halves' passes opened) |
| side by side, the pointer over the acid | 90 | 12.11 | 12.41 | 33.37 |
| one screen again | 60 | 8.54 | 7.97 | 30.36 |

Side by side holds 60 frames a second: two half passes and two faces composed cost about 4 ms more than one screen.
The pictures (`LAB_SHOTS=... make pass-cost PLAY=data/plays/shadow_sides.json`): both halves at the view's 2x, the
real half outlined while pointed at, the ghost in the ideal half.

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | GAME_SPEC §13.20 Side by side | done |
| 2 | Faces: the toggle a swap; each face kept in step | done |
| 3 | The halves: draw, optics, the pointer from the window, the ghost, the frame and where they differ | done |
| 4 | Both curves; names, the tree, the screen's work | done |
| 5 | Tests: `lab_tests.shadow` (5 cases: "both" and back, resume and reset; each half as its one screen, either order; one pointer, a ghost, a drag keeping its half, the frame taking nothing; both curves; the keys, the tree, a journal's replay) | done |
| 6 | The GPU: `data/plays/shadow_sides.json`'s frames and pictures | done |
| 7 | The user plays it | signed off 2026-12-08 ("Sign off and land 301") |

## Open

- Each half is the whole screen at half its size: its text is half as large (as Stage 250's replays'). The frame's
  "where they differ" says the readings that matter at full size.
- A screen reader's tree is the half pointed at; the frame's own text (where they differ) is not in it.
