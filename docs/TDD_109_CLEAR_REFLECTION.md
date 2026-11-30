# TDD 109: What a clear surface turns away, traced (Stage 109)

## The request

The user's split at Stage 78 (2026-11-27): traced reflection at clear surfaces is its own stage. Today what glass and
water turn away shows the room's mean (`room_front()`, one radiance), so a glass rim shows no reflected image of the
bench and a beaker of water no window of the room (GAME_SPEC §12.3, "At a clear surface a reflection will be a
branch"; §20's row "What a vessel's clear surfaces reflect shows the room in front"). The order agreed with the user
(2026-11-28, TDD 83; 2026-11-29, TDD 114): Stage 83 (nested rays), Stage 114 (the pass's cost), the adaptive steps
(115–117), then this. Stage 127 (each liquid layer its own index, the tubing session's) lands first; its strata
boundaries are clear interfaces as the liquid's top is.

## The design (GAME_SPEC §12.3, agreed at Stage 78's split)

- **A clear surface's reflection is a branch.** Both shares carry light: R turned back, T through (Fresnel's
  unpolarised reflectance, the surface's own indices, by wavelength).
- **The truth sums every branch**, each by its weight, to eight turnings back or a weight under a thousandth.
- **A correction ray takes one branch**, turned back where a draw from its own seed falls under R (the seed its place
  in the pixel and its wavelength): over frames a pixel's corrections are R's share turned back, as the truth's sum is
  (`O27`: the same branches in both tracers for the same draws, and the shares within four binomial errors).
- **The kept beam keeps no branch** (a beam is a pure function of where it starts, shared and reused: Stage 33) but
  carries a mirrored reading: what its surfaces turn back, read where the mirror direction meets the room (its ruled
  faces, the wall, the room in front), in place of the room's mean.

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
| 109.2 | The truth: `trace::Branching` in the CPU tracers; `exact_through` summing branches, each from where it split | done |
| 109.3 | The pass (after Stage 127): a correction's branch by its seed; `O27` | done |
| 109.4 | The kept beam's mirrored reading | done (the first clear surface's) |
| 109.5 | The optics tests against the truth; `make screenshots` (O4); the cost (`make pass-cost`); the user's eye | |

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

## Open
