# TDD 331: the side screens' moving pictures judged (Stage 331)

GAME_SPEC §12.3 ("A view's change resamples the settled pixels"). A follow-up to Stage 330 (`docs/TDD_330_PAN_BLACK.md`).
The user asked for it on 2026-12-08: "fix the side-screen check next".

**Bit:** no lab digest, save, session or golden reading moves. The change is the Godot host's check on a play's
pictures, plus one play.

## Phases

| Phase | What | Status |
|---|---|---|
| 331.1 | The check reads the side screens' moving flag while they are shown | Done |
| 331.2 | `data/plays/shadow_pan.json`; the check put to the test with 330's panel bug put back | Done |
| 331.2b | A moving picture with none at rest before it said (`UNHELD`); the false lead written up (§3) | Done |
| 331.3 | The user's sign-off | Done: signed off by the user 2026-12-08 ("Approved, land it") |

## 1. The gap

Stage 330's check (`ChemLab`, a play's pictures) judges a picture as "moving" by `anchored_`, the lab's own pass's
flag. While the side screens are shown (Stage 255; Stage 301's shadow pair), the lab's pass runs no frame. Each side
screen's pass anchors on its own (`side_anchored_[k]`, `side_optics_frame`). So every picture of the side screens
read "at rest" and was never held to the last picture at rest.

## 2. The change

`moving` is `side_anchored_[0] || side_anchored_[1]` while `side_shown_`, else `anchored_`. A picture taken while the
side screens move is held, as the lab's is, to no more black than the last at rest plus a thousandth of the screen.

`data/plays/shadow_pan.json`: a burner and the acid's bottle; the shadow lab (`no_losses`); "fit"; "both" pressed
(the two screens side by side); settled; panned left, then down, resting; panned back, resting. Each picture at rest is
followed by a still step. Run on the GPU:
`LAB_SHOTS=$PWD/build/screenshots make pass-cost PLAY=data/plays/shadow_pan.json`.

A picture taken while the view moves, with none at rest before it, is now said (`UNHELD`): there is nothing to hold it
to. It is not counted as a failure, since a play's first picture may fall within a "fit" or "whole" press's 120 ms.

## 3. A false lead: a picture is taken in the next step

The play's first version had a pan step straight after each picture at rest. Every picture of the side screens then
read "moving", the rest pictures included, and the screens' `view_moving` was true at each. That looked like side
screens whose view never rests, frozen at their anchor. It was not:

- Natively (`Ui::frame`, each half's `optics()` and `draw()` each frame, as the host does) the view rested a few frames
  after each pan, the halves' too.
- On the GPU the view at each rest picture stood 36 and 48 layout pixels from the scene's view. That is 3 frames of
  the next step's pan (12 and 16 a frame): the host takes a picture three frames after its step ends
  (`shot_wait_ = 3`), within the next step. An input-blocking change made no difference (the same numbers to the
  pixel), and it was taken out again.

A still step after each picture at rest, as `pan.json` has, ends it. Nothing in Stages 301 or 330 was wrong.

## 4. Measured

On the M3 Pro, `make pass-cost PLAY=data/plays/shadow_pan.json`, the side screens at half the pixels each way:

| Picture | Black pixels, the fix | The panels' write put back |
|---|---|---|
| sides-rest (at rest) | 0 | 0 |
| sides-moving-left | 0 | 259,898 (MORE) |
| sides-moving-down | 0 | 259,898 (MORE) |
| sides-rest-after (at rest) | 0 | 0 |
| sides-moving-back | 0 | 259,898 (MORE) |

With 330's panel bug put back (`if (true)` for `if (!still)`), 12.5 % of the screen goes black in each moving picture
of the side screens (their panels, at half the pixels each way), and `play.gd` exits 1. Before this stage the same
pictures were never judged.
