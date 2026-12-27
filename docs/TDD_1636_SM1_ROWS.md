# Stage 1636: SM1 rows of main's walk, the barium past the probe's cable

GAME_SPEC §12.3 "A layer is only a depth", §18 SM1. Watch's batch of 2026-12-27 (seven rows of main's walk
52045730524, searched in run 52084934314), and q1746's flames rows (copper 24/25, barium 21/22).

## What the walk said, on 1616's tip with main merged

Walked on the runners (carbonate_curve, hardness, separating_funnel, flames; `wip/remote/run_stage-1616_c78c7beb0`):

| row | now |
|---|---|
| carbonate_curve step 4, phenolphthalein (17.1) | gone |
| carbonate_curve step 4, acid (13.4, 21 tiles) | gone |
| hardness step 6, edta | gone |
| hardness step 5, buffer | gone |
| carbonate_curve step 10, carbonate | gone |
| flames step 24/25, copper by the probe's cable | gone |
| flames step 21, barium: body 52, the probe's cable (110.9, 2 tiles, 12 frames) | **this stage** |
| hardness step 9, flask (42.9, 3 tiles) | stands: the next stage |
| separating_funnel step 9, funnel (7.6, 2 tiles, 13 frames) | stands: the next stage |

## The barium

Walked at a person's pace from step 21 (`test_sm1_rows.cpp`; the walk's helper, Stage 1623's, now `sm1_walk.hpp`):
at the frame it was lifted, the barium went from the bench's layer (let down there by 1616's rule, as it met its
neighbours) to the hand's at the same depth (z ≈ −40 px). The probe's cable lies behind it, seen through its glass:
traced within the bench's layer it read 12, from the hand's layer on through to the bench's it read 35 to 43. Same
room, two pictures: a layer is only a depth, so the layer must change no pixel.

The rule: what stood on the bench's layer in the scene before (found by its tag in the scene before) stays there
while its picture is over a bar of the bench's (a rod, a clamp, a probe's cable; by their boxes). It goes up to the
hand's layer only where none is under it, so the change shows nowhere. Down, it is still 1616's rule (it meets one of
the bench's).

First built over glassware too; the branch's gate (run 52099754963) failed Stage 114's walks.1.1: on the cost play's
bench a bottle held over the beaker it pours into stayed on the bench's layer and joined the beaker's complex
(`scene.groups`), so the bench's complexes became the hand's. Over glassware the two traces agree (1616's tests), so
the rule keeps to bars, where they do not.

Fail first: on main, the barium's walk found body 52 (the cable, `optics_part(scene, "viewer/probe cable 2")`) by
110.9 over 2 tiles; with the rule, none. One row stays in that window: body 4, the burner's flame, at step 22's
notebook (27.9 over 11 tiles): the flame's own, Torch's 1575.

`chem_tool smooth` names a probe's ring, handle and cable (`role_of` by `lab::optics_part`): the walk said "body 52".

## Checks

Local: test_depth_true, test_rays, test_emptied_tube, test_tear, test_kept, test_smooth_screen, test_lwir, test_view,
test_viewer_ui, test_sm1_rows, test_sm1_fizz, test_stream pass; test_flocs_lab on the runners (run 52098658555) passes.

Frame time governed on the carry play (`make pass-times PLAY=data/plays/carried.json GOVERNED=1`), frame ms against
1616's baseline: across 3.88 (4.69), before another 3.63 (4.26), set down 3.57 (4.36), close 4.26 (4.80), to pour
3.57 (4.10), pour 4.45 (5.42), upright 4.24 (4.95): every mark under it.

The 443 optics entries the gate's cover leaves out (the files that read optics_truth, exact_ray or check_O*), run on
the runners on the first build (b9834f479, the rule over glassware too; run 52099899298): all passed but next_body.1
(Stage 83: a tube given in a beaker, then given apart, kept on the bench's layer by the beaker under it), which passes
on the rule kept to bars.
