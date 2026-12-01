# TDD 109: What a clear surface turns away, traced (Stage 109)

## The request

The user's split at Stage 78 (2026-11-27): traced reflection at clear surfaces is its own stage. Today what glass and
water turn away shows the room's mean (`room_front()`, one radiance), so a glass rim shows no reflected image of the
bench and a beaker of water no window of the room (GAME_SPEC §12.3, "At a clear surface a reflection will be a
branch"; §20's row "What a vessel's clear surfaces reflect shows the room in front"). The order agreed with the user
(2026-11-28, TDD 83; 2026-11-29, TDD 114): Stage 83 (nested rays), Stage 114 (the pass's cost), the adaptive steps
(115–117), then this. Stage 127 (each liquid layer its own index, the tubing session's) lands first; its strata
boundaries are clear interfaces as the liquid's top is.

## The design (GAME_SPEC §12.3; the user's choice, 2026-12-01: the front reflection now)

- **A clear surface's first reflection is a ray of its own** (the user, 2026-12-01: "the reflection portion to
  proceed similar to how the mercury mirror effect did, hopefully with shared code"). Of what a body's clear surfaces
  turn away (Fresnel's unpolarised reflectance, its own indices, by wavelength), the first clear surface the ray meets
  (the face toward the eye, which carries the reflection one sees) sends its share along its mirror direction, walked
  by the same code a ray mercury turns back is: `ray_met` runs its walk twice (the second leg from that surface: the
  layers in front of its body's when it heads toward the eye or sideways, else the layers behind; then the room), one
  `trace_body` call site still; the truth's `exact_ray` starts again from a `MirrorStart`. What the second leg brings
  (`ray_shade`'s a times the wall where it lands, plus b) is the mirror's light. The ray's own walk is as it was.
  What the later surfaces turn away shows the room's mean, as before.
- **A clear vessel's history follows the other layers** (`optics_scene.cpp`, the bodies' signatures): its pixels are
  read again when anything of another layer moves or changes, as a mercury mirror's are when anything does (its
  reflection may meet them, in front or behind).
- **The pass and the truth alike.** Both tracers keep the first clear surface's share, place and way (the pass's
  `Traced.m_*`, the truth's `GroupLanding.m_*`); the pass's beam keeps the mirror's share and its light at its nodes
  (`KEPT_VECS` 30), so a kept beam shows it from the first frame; `body_does` shows the mirror's light for that share.
- **Not yet** (Open): the reflections behind the first (light turned back inside the glass and the liquid, a rim's
  own glints off its back wall) and what a reflection shows of other things in the room. The work on them is kept on
  branch `reflection-branches-2`: the truth summing every branch from where it split (forks in `trace_group` and
  `exact_ray`, near the truth's cost before), a correction's branch drawn from its seed, `O27`.

## What the first attempt found (branch `reflection-branches-wip`, Stage 78, 386 commits behind)

- Its tracers and `O27` worked; about twenty optics tests broke: the kept beam showed the room's mean where the truth
  summed traced branches (the beam's mirrored reading had not been built); the truth's sum was too slow for the tests
  that hold many pixels to it; a long-wave sensor (`O25`) read 0.36 where 1.01.
- The pass has since been reworked (Stages 83, 114: a ray's next body in three dimensions, complexes, one trace site
  in `ray_met`), so it is redone on the present pass, its ideas kept.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 109.1 | Spec; the scenes that show it (a rim against the bench, a beaker of water before the room's faces) | |
| 109.2 | The truth's branches summed from where they split; a correction's branch by its seed; `O27` | built, withdrawn to branch `reflection-branches-2` (the user's choice) |
| 109.3 | The first clear surface's mirror in both tracers and the kept beam; walked as a mercury mirror's ray (the user, 2026-12-01) | done |
| 109.4 | The optics tests against the truth; `make screenshots` (O4); the cost (`make pass-cost`); the user's eye | measured; the user's eye to come |

## Found so far

- **The tracers' branch** (`trace::Branching`, one helper at the four clear-surface sites of `trace` and
  `trace_group`): with none given every optics test is as it was (46 of 46).
- **The truth summing branches** (each traced again from the eye, the searches for where a group is met unbranched):
  against the pass that still shows the room's mean, 25 of 92 optics tests fail, and the truth's cost is the problem
  the first attempt met: a ray traced once per branch, each clear surface a branch at a weight over a thousandth,
  so a pixel through a vessel of glass and liquid costs ten to thirty rays (`layers.4` over 30 minutes, from 75 s).

- **Branches from where they split** (the user's choice, 2026-11-30, of three: from the surface, the first reflection
  alone, or two truths): `trace_group` keeps each clear surface's turned-back branch as a fork (where it is, which way,
  each member's medium and shares so far, its weight) and follows it once the branch before it ends; `exact_ray`
  keeps the walk as it stood at the layer where a group split, and goes on from there with each branch. A pixel's
  truth is the sum of every ray so traced. `optics.11.8`: 82 s (65–80 s before Stage 109; 207 s retraced from the eye).

- **The beam's mirror, its record** (the pass, both tracers): a ray keeps a fixed, small state, so of what its clear
  surfaces turn away the first one's (the face toward the eye, which carries the reflection one sees) is kept: its
  share, where it was turned back and which way (`Traced.m_*`); `trace_body` puts it on the screen and reads the room
  along it (`mirror_room`: the wall, a ruled face, far off, as a landing is put, read at a point). What the later
  surfaces turn away stays the room's mean; the corrections' branches bring the rest over the frames.

- **The beam's mirror, kept**: each ray's bodies carry their mirror's share and its light times its share (`RayMet`,
  `met_mirror`); the beam keeps them at its four nodes beside its passes (`KEPT_VECS` 26 to 30), and `body_does` shows
  the room read along the mirror for that share and the room's mean for the rest of what the surfaces turned away.
- **A correction's branch** (`ray_seed`, `ray_events`, `branch_draw`: a hash of the seed and the count of clear
  surfaces met): at each clear surface a correction's ray is turned back where its draw falls under R, all its light
  followed either way; its seed its place in the pixel and its wavelength. The search for where a group is met (one
  call site, Stage 83) starts each candidate from the count before it and goes on with the met one's, as the truth
  traces that one alone. `O27` holds on a beaker of water (every seeded ray the truth's, the draws fair) and fires on a
  draw against 1 - R; at a rim 36 of 64 seeded rays go another way than the beam's.

- **The tests settled by what they claim**: `O8`'s lines seen only in rims to 5 % (from 3: the rim's mirror shows the
  line too, read by the beam between its nodes, 4.1 %); the demo's flask against the empty one by 15 L* (from 20: the
  empty flask's face shows the room along its mirror, L* 79.5); refraction's chord from a black liquid's light (what
  the surfaces turn away, measured, not assumed the room's mean); `O18` leaves out a point whose mirror reads the wall
  past the view's screen, as it does a ray landing there (`mirror_span`).
- **`make screenshots` waited on a budget** (also met on main by the tubing session): the tool's waits ran the frame's
  3 ms step budget, which a checked first step spends alone, so its 2,000 frames held the clock to about a step a
  frame (the malachite gone at frame 1,800 on a quiet machine, past 2,000 under load). A wait takes no picture: the
  host's `set_step_budget` (0 while it waits, 3 ms again after).

- **O4 on the GPU** (`make screenshots`, the Metal pass against the truth, the settled picture): 1_set_up 0 visible of
  21,379 pixels in bodies, 2_decomposing 0 of 38,453, 3_pour_panel 3 of 30,842 (the worst 14 on the eye metric),
  6_monitor_editor 4 of 43,050 (11): within O4's open range (none to twelve a picture). The play stops before
  4_boiling: its condenser and beaker are in Supplies, which the play's later gestures predate (told to the tubing
  session, who know the bench's gestures since Stage 97); `screenshot.gd`'s drags hover at their end only for an
  item now (Stage 116's hover let any other drag go: their finding).
- **What glass showed was the room only** (the user, 2026-12-01: held things showed in mercury, not in glass or other
  liquids): the first reflection read the room along its mirror (`mirror_room`), skipping the walk mercury's ray takes.
  Now walked: `reflection.<n>` "a thing beside a beaker of water and one in hand are seen in its glass's first
  reflection": 21 of 84 pixels across the beaker change (up to 2.2 on the eye metric), the pass settled to the truth's
  rays within 1.93.
- **Pass and truth on one walk** (found on the way): the truth kept every body's mirror share and gave only the first
  its light (a later surface's reflection black where the pass shows the room's mean: `layers.5` 5 % apart); and it
  took the mirror only among its first four met, where its list also holds flat things whose planes the ray crosses
  outside them (the demo's flask, the fifth: no mirror at all). Now a point's light is the pass's to 1e-9. The mirror's
  route is not mixed into the ray's: mixed in, a pixel whose mirrors part read its main footprint as parting
  (a mercury rim 16 on the eye metric, against 3.6 kept apart); the beam reads the mirror at its middle ray and the
  corrections bring the rest, as a thin line across its footprint.
- **The optics tests** (302 entries: optics, layers, refraction, reflection, bent, next_body and the rest): all pass;
  the new `reflection` case (a water beaker with a part beside it and one held) 21 of 84 pixels changed, up to 2.2,
  the pass settled within 1.93 of the truth.
- **O4 on the GPU with the mirror walked** (`make screenshots`, after main's Stage 129): 1_set_up 0 visible, 2_decomposing
  0, 3_pour_panel 3 (the worst 13), 6_monitor_editor 2 (10); 31 s for the windowed run (the first run after the build
  passed its 240 s limit, the new shader's first compile among it).
- **The cost with the mirror walked** (`make pass-cost`, one run, windowed): settled 7.09 ms, carried 8.32, poured
  10.65, at rest 10.21, stirred 16.33, fast 14.59, infrared 9.38 (each within about a millisecond of the run below; a
  carry pays for every clear vessel's pixels read again while a held thing moves).
- **The cost on the GPU** (`make pass-cost`, one run, before the mirror was walked, against Stage 127's back-to-back measure of main's): settled
  7.07 ms a frame, carried 7.37, poured 10.10 (9.94 to 10.02), at rest 10.32 (10.17 to 10.23), stirred 15.65 (14.84
  to 15.27), fast 14.35 (14.17 to 14.21), infrared 9.04 (9.01 to 9.16): the mirror's reading costs a few tenths of a
  millisecond at most.

## Open

- **The reflections behind the first** (light turned back inside the glass and the liquid, a rim's own glints off its
  back wall): the room's mean still. The work is kept on branch `reflection-branches-2`: the truth summing every
  branch from where it split (forks in `trace_group` and `exact_ray`), a correction's branch drawn from its seed,
  `O27`; its cost on the truth's tests (`layers.4`, `optics.11.8`) is what stopped it.
- **A first reflection shows no further reflection of its own**: the mirror's ray meets bodies with no mirror of their
  own (one leg; GLSL has no recursion).
