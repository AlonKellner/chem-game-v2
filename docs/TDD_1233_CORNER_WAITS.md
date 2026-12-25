# Stage 1233: a corner waiting for a slight move is not kept by its rows (ledger kept.1)

## What failed

After Stage 1213 (a corner spared a row and a quarter of its ray's spread from a change of content), `kept.1` still
failed on Stage 946's branch: 324 samples apart between shared corners and each pixel's own (`block_differing`), and on
main 266 (370 before 1213). Mishap's probe (`probe-kept-946`) with 1213 picked onto it showed every difference at frame
1908, the frame dew changed rows on the flask while Stage 564's slight move of the liquid's index was still waiting in
some tiles: 834 of 4,941 lattice corners kept differed from the corners traced afresh, and 119 pixels' estimates
differed between shared corners and their own. At frames 1902, 1914 and 1932, none.

## The cause

While a tile waits (`bent_waits`), a corner's key is the shape tag as it was before the move (`BENT_BASE`), so it
matches the key the corner was traced for, and the corner goes on to the content rule. There, the rows its ray passes
being clear of the change, it was kept: its rays traced through the index before the move. A pixel it serves whose own
rows were touched is traced again, and reads the corner's old rays; traced with its own corners, it traces them through
the index of now. The content rule is exact only where the bodies are where they were, and under a held key they are
not.

## What changes

- `optics_pixel.glsl` `corner_step`: the content rule's keep (a change of content clear of the rows the ray passes)
  needs `!bent_waits(corner)`. A corner whose content did not change at all is still kept (no pixel it serves is traced
  again for it), and a corner whose key moved is traced again as before.
- `tools/shader_budget.json` written again (`python3 -I tools/check_shader_budget.py --write`).

## Tests

- `kept.1` (the Stage 33 test, `test_kept.cpp`): on main with 1213 and 1233, run on the runners (see the ask).
- The probe on 946 with 1213 and 1233: shared vs own 0 at every frame, lattice corners kept vs fresh 0.

## What is left on 946's branch

`kept.1`'s other check, the worst kept pixel against its fresh one (`worst < EYE_VISIBLE`), is 8.85 against 8 on 946's
branch (main: 2.19). Pixel 916,1012 (infrared): its history restarted at frame 1914 (its rays moved with the index) and
its young mean, 20 to 64 samples, stays redder than the fresh run's (0.41 against 0.24 red) for some 90 frames. It is
not the corners (shared and own agree there) but a pixel's young history in a scene 946 brings: a follow-on, told to
Watch and Mishap.

## Records

None: kept beams only.
