# Stage 1616: a carried body's stale pixels re-traced in one frame (draft, findings so far)

Status: investigation; nothing mended yet. Owner: Screen. Joined with Stage 1578 (across O50), likely one cause.

## The rows (Watch's walk of 779's merge; main's walk on a340e1cc1)

| experiment, step | size | what the pictures show | when |
|---|---|---|---|
| crystal_violet 6, t2 | 29.1, 1 tile | the tube's foot and walls crisp, then faint | the frame the tube lands, ~0.33 s after its pour from the hand (it glides x 1344 to 1536) |
| seed 3 seed1, seed 4 seed2 | 19.1, 2 tiles | a beaker lifted in hand: its glass crisp (a bright rim at its foot), then faint | lab clock at 0 |
| peroxide 3, 4, 5 (bodies 43, 46, 49) | 73.5 to 75, 1 tile | the background drawn over a clamp bar's end next to its syringe, then the bar to the syringe | ~0.4 s after something carried passed the tiles beside it (peroxide at screen 32.50, tile (896, 576)) |

Not yet looked at: siphon 4, solution_heat 7, redox_titration 14.

## What was ruled out

- The lab: t2 holds 0 mL from the pour's step on, no coat, no drop, nothing changes while the clock stands (traced by
  frame). A tube emptied at once standing on the bench draws no change at once (`test_emptied_tube.cpp`, passes).
- The screen's ease of what went at once (ui_compose.cpp, take_liquid over ARRIVE_S): continuous; a tube's lay goes to
  nothing as its volume does (contents::lying probed from 1 mL to 1e-8 mL).
- The clamp's unfolding (Support::share, UNFOLD_S 0.25 s, smoothstep) and the focus outline's ring (painted, not in
  the optics picture): crossfading the ring as a chosen complex changes moved nothing in the peroxide trace.

## Where it points

Stage 578's carry (optics_scene.cpp, "What moves is shown where it is"; optics_frames.hpp `carry`, `left`,
`urgent_interleaved`, `urgent_fill`, `rest`): a moved body's pixels are shifted with it, and the pixels it leaves or
covers keep a picture that is not this scene's until their turn to be traced. The rows fit that picture being
replaced in one frame some 0.3 to 0.4 s later. Next: find what holds those pixels that long (rest, a tile's turn, the
carry's revision) and why their re-trace lands whole in one frame; mend so they never show a stale picture, or come
to the traced one over frames.

## Reproduction

`native/tests/game/test_emptied_tube.cpp`, its second case: crystal_violet played as a person (`lab::play_as_person`,
`Pupil::on_frame`), each frame's `SmoothPicture` of `Ui::optics()` compared with the last (`lab::smooth_move`). It
finds the t2 rows (the tiles the tube glides through count too: the walk's truth leaves a moving body's own; this
measure does not yet).
