# TDD 1681: A part read apart reads its pixel's bubbles where its step did (Stage 1681)

GAME_SPEC §12.3 (a kept beam's parts read apart), §12.2 (bubbles as a texture), §18 O37. Judge, priority 1: Stage 1673's
quicker pour was held by O37 (`apart.1`) at pixel (900, 980), frames 552 to 628 of the cost play.

## The fault

A pixel's step begins with `bubbles_for(q)` (Stage 233): the bubbles of the vessel the pixel looks into are read at the pixel
itself, whatever ray asks. A part put apart is read later, as an invocation of its own (the GPU's parts pass; on the CPU
`parts_finished`, each part beginning with its globals as declared): `bubble_pixel` was back at "none", so its light and its
correction's ray read that vessel's bubbles where the ray met them, not at the pixel. Read in place the same part kept what
its step had set. A few parts of a pixel with many corrections (63) differ at a pixel where a vessel's bubbles or flocs vary
over the ray's way (a stream's foot over the bench's lower edge): 5e-5 to 8e-4 of a colour, over O37's limit, on the GPU's
pictures too (the parts pass was the one that was wrong).

Found by bisection on the runners (a throwaway build in which the parts' begin kept chosen globals, four ways a round): the
set of globals whose reset made the parts part from the whole's narrowed to one, `bubble_pixel`. Not found: the edge skip, the
bubbles' cache key (both tried and ruled out by the same pixel's same numbers).

## The mend

Each part calls `bubbles_for(q)` of its own pixel's path first: `parts_finished` (`optics_pixel_host.inc`) and the parts pass's
`main` (`hosts/godot/optics_compute.cpp`). No tolerance, sampling or coverage of O37 moves.

## The test

`test_apart.cpp`: "the cost play's every frame, and at twice the step" reads O37 at every frame, and at 2/120 s a frame, of
the cost play to its rest mark. Before the mend it fails on main at step 2/120, frame 536, pixel (900, 980) (the scene
Stage 1673's pace reaches). The old test's sampling is as it was.
