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
| 133.1 | Spec; this document; the scenes that show it (an empty flask before the ruled faces, a beaker's rim with a part held in front) | done |
| 133.2 | The truth: each clear surface's branch recorded (`trace_group`'s forks), traced out from its state, walked; summed | done |
| 133.3 | The pass: the strongest later branch recorded, `trace_body` from a start, `ray_met`'s leg 2; the kept beam's record | done |
| 133.4 | The corrections' draw; `O27` | done |
| 133.5 | The optics tests against the truth; `make screenshots` (O4); `make pass-cost`; the user's eye | done (signed off 2026-12-02) |

## Found so far

- **The user's two further rules** (2026-12-01): a reflected ray's accounting starts afresh (no bridge met: a layer it
  passed, the same body too, may be met again); a ray splits at every clear surface its own path crosses, the
  refracted part on through every body, each split once. A later complex's first clear surface is a branch as any
  (Stage 109 showed it the room's mean). Seen through what is in hand, a reflection is too: the panels stay out of its
  way (Stage 61), as for the ray.
- **The draw, made exact where it can be**: drawn in proportion to a branch's share alone, a later body's branch is
  credited what the bodies met before passed (`a`) as if they passed all: in a room of one radiance two draws read
  0.508 and 0.831 (`O7` fired). Each candidate is now weighed by its share times what the bodies before passed (`a_hat`,
  their surfaces' passes), and what it stands for is the weighed total over its own weight: every draw 0.6 there, and
  unbiased everywhere. The draw is one number per ray, stretched back over 0 to 1 at each choice (rays whose numbers lie
  evenly draw their branches evenly; 16 hashed draws had missed two branches of 3 % each at a jar's rim).
- **The beam's band reading**: with a later branch, the strongest surface can change between the beam's nodes, and the
  cubic through them overshoots; the share was cut back to what the surfaces turned away and its light was not (`O7`
  0.589 over one band): the light is kept in proportion.
- **Pass and truth on one walk**: `O27` (new): over 4,000 draws at seven places across a beaker of water and one of
  mercury, the mean within 1.5 of the draws' own spread of the truth's every branch. `viewer.1`: the pass's beam's ray
  against the truth taking the same branches (`optics_point_truth_beam`): 0 of 3,975 apart. `layers.5` (a liquid's
  chord between layers) as the screen comes to it (`optics_through_corrected`: the beam and the mean of its
  corrections); `O8`'s lines against the truth taking the beam's branches (a line seen through the rest is a far
  thinner image, which the corrections find over many frames); `O18` the beam's own rays at both views (a probe's
  sample draws from its place on the screen).
- **The probe's sample** (`point_light`) draws its branch from its place and wavelength: a spectrometer's mean over its
  samples is the truth's.
- **A pixel's kept beams**: the rows a reflection crosses in bodies something lies in are the ray's own (`O12`: a pour's
  rising level on rows only the branch crossed).
- **On the GPU** (after main's Stage 135): O4 (`make screenshots`) 1_set_up 0 visible, 2_decomposing 0, 3_pour_panel 3
  (the worst 13), 6_monitor_editor 2 (13), as Stage 109's. The pass's cost (`make pass-cost`, windowed, one run, against
  Stage 109's): settled 7.40 ms (7.09), carried 12.79 (8.32), poured 13.72 (10.65), at rest 13.17 (10.21), stirred
  22.63 (16.33), fast 11.48 (14.59), infrared 9.00 (9.38): 3 to 6 ms more while things move (the third leg, a clear
  vessel's colour in its shape). The shader's first compile on Metal: about three minutes (the whole first run 257 s;
  `make pass-cost`'s 150 s and `make screenshots`' 240 s windowed limits passed only with it cached: both 600 s now).
- **Main's verification after Stage 109** (Stage 135, landed 5213c9581): a viewer's probe in a panel the panels' own;
  the carry's limit and the kept beams' saving raised (the user's choice).

## Open

- **A mercury rim pixel settles visibly off** (`reflection.5`, x 315: 8.6 on the eye metric, 4.5 at Stage 109; the
  limit 8): every point of it is the truth's (to 1e-9), and a reading of it over many bands with their corrections is
  0.65 from the truth, but its frames' history settles by frame 100 on a value 8.6 from it, with draws or without,
  kept or not, with an unlimited budget. The branch's light varies a hundredfold across the pixel and the history
  judges its batches settled. Not traced further (the user's rule for deep renderer problems). At the sign-off (2026-12-02,
  "Approved, land and proceed") `reflection.5` holds O4's form: one pixel visibly off at most, none past 12.
- **A colour that changes alone** (a reaction's) does not trace a pixel's kept beams again (Stage 33): the reflections'
  light kept with them is that of the colours when last traced, until something moves or what lies there changes.
- **The truth's beam rule** (`optics_point_truth_beam`) takes the pass's first four slots' rule loosely: a ray that
  meets more than four bodies may choose another branch than the pass.
