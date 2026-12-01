# TDD 133: What the later clear surfaces turn away, walked (Stage 133)

## The request

Stage 109's Open (2026-12-01): of what a body's clear surfaces turn away, only the first clear surface's share is a
ray of its own (walked as a mercury mirror's ray is, `ray_met`'s second leg); what the later surfaces turn away (the
back wall's inner faces, a liquid's surface from below, a rim's glass) shows the room's mean. So an empty flask shows
no second image of the room through itself, and a rim no glints of what is in front.

## The user's rules (2026-12-01)

- **"Second walked, rest drawn"**: the pass walks the strongest later reflection as a third leg of `ray_met`, exact
  from the first frame; the other surfaces' reflections come by the correction rays, which draw among them.
- **"Reflected rays may not be further reflected"**: a ray splits only at the clear surfaces its own transmitted path
  meets. A reflected ray refracts on through what it meets; what those surfaces would turn away shows the room's mean
  (as Stage 109's mirror ray already does).

## The design (GAME_SPEC §12.3)

- **A surface's branch.** At each clear surface the ray's own path crosses, its share turned away (what passed to it
  times Fresnel's unpolarised reflectance, by wavelength) starts a branch: where the surface is, the mirror direction,
  and the media each member of the complex holds the ray in there (the side it came from). The first clear surface's
  branch starts outside every body (Stage 109's mirror). A later one starts inside the glass or the liquid.
- **A branch leaves its body by the tracer's own walk.** The tracer (`trace_group`, `trace_one`: the pass's and the
  truth's) already transmits only: every surface's reflected share goes to `turned`, never followed. So a branch is
  that tracer started from its surface in the media it records, and it leaves on a fixed path. What it passes, its
  glass's absorption, its chord in each liquid and what its surfaces turn away are a met body's, as any ray's: shaded
  by `body_does` (`ray_shade`) as everything is.
- **Then the walk.** From where it leaves, a branch is walked by `ray_met`'s walk (Stage 109's MirrorStart): toward
  the eye or sideways, the layers in front of its body's; heading away, those behind; then the room. Its light (a ray's:
  what it met times the wall where it lands, plus what they put in) is that surface's light.
- **The pass's three legs** (one `trace_body` call site still): leg 0 the ray; leg 1 the first clear surface's branch
  (109); leg 2 one later branch. A beam's ray takes the strongest later branch (the largest share turned away); its
  share is the branch's, and the other later branches' shares the room's mean, as before. A correction's ray draws one
  later branch by its seed, with chance in proportion to its share, and takes for it the whole of the later branches'
  shares: an estimate whose mean over the draws is their sum (each branch's light times its share), so the corrections
  bring the rest, unbiased. Leg 2 begins by tracing its body from the branch's state (`trace_body` given a start).
- **The truth** (`exact_ray`): every clear surface's branch of the ray's own path, each traced out of its body from its
  state and walked: the ray's light plus each branch's share times its light. Linear in the surfaces met (the user's
  rule), not a tree.

## Invariants (GAME_SPEC §18)

- **O27 (the branches' draw is fair)**: over a pixel's correction rays, each later branch is drawn in proportion to
  its share; the draws' mean of share times light is the truth's sum of the later branches. Fires on a draw against
  1 minus the share.
- **O9, O4** hold with the branches: a ray's walk and each pixel's settled colour against the truth's.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 133.1 | Spec; this document; the scenes that show it (an empty flask before the ruled faces, a beaker's rim with a part held in front) | |
| 133.2 | The truth: each clear surface's branch recorded (`trace_group`'s forks), traced out from its state, walked; summed | |
| 133.3 | The pass: the strongest later branch recorded, `trace_body` from a start, `ray_met`'s leg 2; the kept beam's record | |
| 133.4 | The corrections' draw; `O27` | |
| 133.5 | The optics tests against the truth; `make screenshots` (O4); `make pass-cost`; the user's eye | |

## Found so far

## Open
