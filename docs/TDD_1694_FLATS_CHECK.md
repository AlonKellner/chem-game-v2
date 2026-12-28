# Stage 1694: the reference's rule of Stage 1690 is held by a picture check

Owner: Screen. Judge's order after 1690 (the review's one major left). GAME_SPEC §12.3, invariant O16/O9 family.

## What is added (tests only; no behaviour moves, no record)

`test_depth_true.cpp`, "the pass's picture of a clamp's bar behind a beaker is the truth's, with a tube let go beside it on
the plane or in front": 1690's scene (bar, beaker, tube over the beaker's edge) with the tube on the plane and at -gap; the
pass's settled picture over the bar behind the beaker against the truth's own rays (`optics_area_truth`, as O16's case in
test_next_body.cpp), at most one pixel in fifty visibly off.

Self-test (mutation, made once and undone): `stands_apart_of` returning true always puts 58 and 53 of 746 pixels visibly
off; the rule as it is, 5 and 1.

The pixels off with the rule as it is (5 on the plane, 1 at -gap) are at the beaker's right wall (x 902 to 998 on the bar's
rows: its rim's grazing rays and, on the plane, the tube's glass crossing the wall); the limits are set from that: at most 6
pixels, the worst under 22 (the plane's 20.3). Forced wrong, one at a time, the pass as it is: `stands_apart_of` true 58 and 53
pixels (worst 32); the mirror's and branch's `apart` true 14 and 8 (worst 42); `apart` false 5 and 2 (worst 25.8).

## What is not reached, said

- `check_O9` does not see the rule: it compares rays (bodies met, passing, chords), and a flat thing bends none. A case
  with it on this scene stayed clean under the mutation, so none is added.
- A crystal's face on a lowered vessel (the reference's `MirrorStart::apart` from `abs(depth_of(k)) > 1e-3`): a copy of
  Stage 584's case on a beaker at -gap, with and without a bar behind it and a face turned to 1.3 rad, stays clean under the
  face's flag forced false. The reflected ray reaches no flat thing there; no case is added that does not fire. Left for a
  scene where a face's reflection runs on to a flat thing (open).
- 1616's second cause (the five rows) is the next stage; Judge's two moments (the first frame of a lift, HAND_S after
  let-go, `behind_hand`) and the landing test over every frame (`test_emptied_tube.cpp`, `landing_ends`) come with it.

## Where the units mend stands (WIP, 2026-12-28)

`optics_scene.cpp` complexes block keeps an item's bodies together (never cut inside an item; chunks of four closed before a unit
that passes four). Remote smooth-check capillary (run 52278664377): step 2 row gone; step 3 "the screen's own" gone; step 3
water still 121.5 (record 94.5, 3 tiles against 14). Owed: failing test first, optics_truth/depth/next_body on the tip, the
picture check, the `landing_ends` fix in test_emptied_tube.cpp, gate, review, ask. Goes on after 1683.
