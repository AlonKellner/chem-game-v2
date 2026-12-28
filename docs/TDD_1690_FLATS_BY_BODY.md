# Stage 1690: a flat thing is met by depth only against a body the ray met (1616's mend)

Owner: Screen. Inbox q1825 (Watch's 47 rows), q1853 (Judge). GAME_SPEC §13 (the optics), SM1.

## The cause

Stage 1616 put a held body, once it meets a bench body, on the bench's layer at its own depth, and a layer's flat things
(a bench top, a balance pan, a vessel's foot line, marks) were then met by depth against the complex a ray goes through
(`stands_apart`) and by reflected and branched rays (`layer_apart`, `own_flats`). Both asked "is there a body off the
plane in the group (or the layer)". So a tube carried near a beaker at rest put every flat of the beaker's group on the
depth rule at once: its foot line appeared or vanished in one frame (peroxide, standardise, quota), and a printed mark
swelled for 0.08 s (seed).

## The mend

The rule is per body, as the picture is a ray's: `stands_apart(met, root)` counts only the bodies the ray met
(`met_body`, four at most); `stands_off(body)` (a bending body at a depth of its own) replaces `layer_apart`, held in
`m_apart`/`b_apart` where the mirror's and the branch's `m_hi`/`b_hi` are set, and in the reference as
`MirrorStart::apart` and `stands_apart_of(group)`. Nothing else moves: a body on the plane, and a body a ray meets off it,
meet a flat thing as 1616 did.

## The proof

`test_depth_true.cpp`, "a clamp's bar behind a beaker draws alike with a tube let go beside the beaker, in front or on the
plane": on main 45 samples (up to 59 L*) differ over the bar behind the beaker, on this stage 2 (up to 9, the beaker's
left wall: a cause of 1616's other than the switch). It reads the reference; the pass (GLSL) is held by the walk below, as
a scene no pass test reads in pictures was found.

`make smooth-check` on the tip, against main's walk at 79e6ae7ba5, on the benches seed, peroxide, capillary, charles,
hardness, oil_and_water, precipitate, quota, standardise, sulfate, titration_curve: main 63 rows standing, the tip 25;
no row is on the tip alone but precipitate 2 (main's beaker by 32.7, the tip's base by 23.7: the same place, smaller).
Of Watch's 33 rows (inbox/evidence/jumps_q1825/rows.md) 28 are gone. demo: 1 of 11 gone (step 39 suction); the other 10
stand as on main.

## What stands, with what is known (no record made)

- peroxide step 3 s1 (31.8), step 5 s3 (36.6), and its "screen's own" steps 4, 5; bracketed to 1616 or 1626 (Watch).
- charles steps 3 and 6, capillary step 3 water: 1616's for certain (Watch walked its parent and 1616): a second cause
  beside the switch; charles' picture shows a sleeve's edge line by a syringe.
- seed step 6 "stirred" (45.4) is in bench/smooth/seed.json since Stage 588.
- The other rows of Watch's "not narrowed" lists (quota 5, 10, 12 to 16, demo's ten, sulfate 7 beaker...) are as on main.
