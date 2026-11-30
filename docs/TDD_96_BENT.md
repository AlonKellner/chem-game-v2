# TDD 96: Bent cylinders (Stage 96)

## The request

The user (2026-11-28), with tubing as a vessel: "Rendering bent cylinders as tubes". Stage 96 of the plan approved
that day (94 heights and heads, 95 a tube is a vessel, 83 a ray's next body, **96 bent cylinders**, 97 tubing on the
bench): the renderer's second step. Stage 95 gave the core a tube (a path, a bore, slugs along it); Stage 83
(chem-game-v2-a7, on main) gave a ray its next body, a body a depth, and groups. This stage makes both tracers draw
a glass tube that follows a path in space and holds slugs along its length. Nothing on the bench makes one before
Stage 97: the stage is the optics alone, shown by scenes of its own.

**Order with Stage 114** (chem-game-v2-a7; the user agreed, by a7's report of 2026-11-29): Stage 83 raised the
pass's cost on benches of many vessels (Le Chatelier's: 28.8 to 52.8 ms a frame), and 114 restructures the pass's
walk (`ray_met`, `trace_body`, `trace_one` / `trace_group`, `BodyMet`) to mend it, with "ten tubes may be thirty
bending bodies" as a design input. So this stage's work on the pass (`optics_pixel.glsl`) waits for 114 on main;
the spec, the truth's tracer, the scene and the truth's pictures go ahead of it.

## How tubing is drawn: the user's rule (2026-11-29), and Stage 114's complexes

Given while Stage 114 was being designed, first through the renderer's session, then directly.

- Directly, to this session: "For tubing as a vessel in a vessel, only the tubing section which is in the vessel is
  part of the complex, the not tubing section is not, and should not be rendered as such. This allows two elements
  connected by tubing to construct a siphon to be representable as two complexes separate, or even three complexes if
  the intermediate tubing is counted as a third separate complex from the others."
- Relayed by the renderer's session as the user's words: "Each tubing should be placed in a new layer in front of the
  placed layer. The first tubing section which connects to a layer is the connection between the two layers, but all
  other tubings must be in the layer allocated to that specific complex. A single tubing complex may not cross itself,
  but multiple tubing complexes may overlap, by each being allocated a dedicated layer." And: "This means that regular
  tubing may pass in front of placed elements, and that's intended."

- Directly, after the tubes' scene on the GPU (its siphon's middle section then leapt from the beaker's layer to its
  own): "if a tubing does not cross any other vessel in the layer and no other tubing, it may reside within the
  default placed layer, as an optimization, like you suggested making tubings which do not intersect to share the
  same layer. Please document this as part of the tubing layers mechanism. Also, should be careful about tubes which
  connect a vessel to a tubing layer, they go across layers and should be handled carefully. They go across in z
  space, and should be considered as elements of both layers. Once the bridging tube reaches the tubing layer - the
  rest of the tubes are just of that layer and may go in front of vessels of the placed layer. So to summarize, there
  are 3 distinct tubes sections when tubing goes between layers: - The vessel connected tube, fully in the same layer
  as the vessel itself - The layer bridge tube, connects the vessel tube to the tubing layer and in some degree lives
  in both layers - The rest of the tubes, which connect to the bridge and live fully in the tubing layer."
- Of how a bridge is of both layers (this session had proposed cutting it at the depth half way between them, each
  half a body of its layer): "I prefer to treat it as in both layers, when a ray checks the front layer it might
  reach that tube, and the same is true for the back layer. The only difference is that if a ray reached it once in
  one layer, it cannot reach it again in another layer, it's the same vessel." And: "In fact the bridge should count
  as a member of all layers it goes through."

**Tubing layers: the mechanism** (GAME_SPEC §12.3, "Tubing layers"; what this stage builds of it and what Stage 97):

- *This stage* (the optics): a body may be of a run of layers, from one to another (`OpticsBody::layer` to a second
  layer). The scene holds it once in each layer of the run (the same shape, place and depth in the room, the same
  identity for a pixel's history), so in each layer it stands among that layer's bodies and joins its complexes as any
  body does (the bridge with the vessel's tube and the vessel in the placed layer, with the rest of the tubing in the
  tubing layer). Both walks (the pass's `ray_met`, the truth's `exact_ray`) keep which such vessels a ray has met; a
  complex is traced without a member the ray has met in another layer, and a body alone that it has met is passed
  by. On the screen it is one body: listed once in the grid's squares and once among the rectangles.
- *Stage 97* (the bench): which tubings need a layer of their own (those that cross another vessel of the placed
  layer or another tubing), which may share one (those that do not lie over each other), and the laying of a bridge
  at each vessel's tube (a stretch of the path toward the eye by the layers' gap).
- The tubes' scene shows the three kinds: the siphon's tube in each beaker, a bridge from each to the tubing layer,
  the rest over the top; and an arch that crosses nothing, in the placed layer.

**Stage 114's complexes** (the renderer's session, 2026-11-29): the bodies of one layer that stand in one another, or
whose screen rectangles overlap, are a complex, traced at once as a group, each seeing the others; four at most. A
ray meets one complex a layer at most, each layer once (heading away, the layers behind; turned toward the eye, those
in front), then the room: nothing reaches a neighbour on its own layer. Leaving a member, the ray is in the
deepest-standing member it is still inside, by the members' own states (no parent): a member's level is in the head
(`lie[39] = 1 + root + 1024 x level` on a member, `-(n + 8 x mirror)` on a complex's first body). One function says
whether two bodies overlap (`overlaps(i, j)`), for this stage to extend.

**What it makes of this stage's design** (this session's reading; the three open points were put to the user):

- A tube is drawn in **sections**, each a body: `trace::tube` takes a stretch of the path (done: a section is cut
  flat across, closed by itself, its pieces at their places along the whole path).
- The section in a vessel is a member of that vessel's complex at level 1 (it stands deeper than the vessel: where
  the ray is in it, it is in it; leaving it, in the vessel's liquid or the air over it, by the vessel's own state).
- The section between vessels is a complex of its own, on its own layer nearer the eye. Its one body's rectangle is
  the box of a bent path, so its overlap with others is asked of its pieces' rectangles (the list this stage gives
  the scene), not of the box.
- No bridges: the plan's deterministic step-aside in depth (Stage 97) is replaced by the layers. A tubing that would
  cross itself is not laid (Stage 97).
- Four bodies a complex: a vessel, what stands in it and a tube's end in it fit; this stage raises it if its
  benches need more (the group tracer's per-member state; a ray still shades four bodies at most, RayMet's slots).
- Asked of the user and approved (after the tubes' scene on the GPU, with the three listed: "Approved, proceed"): a
  section is cut at the vessel's rim; tubings that do not overlap on the screen may share a layer, only those that
  do get one of their own (the renderer has six layers); one tubing complex is one tube from port to port.

## What is there (a survey, 2026-11-29, on main at 536aa94)

Revolution about a body's upright axis is assumed far beyond the meeting of a ray and a patch:

- **A patch** (`trace::Patch`, `optics_trace.hpp`; in the scene's buffer `SHAPE_PATCH` = 6 vec4s): a quadric with
  no cross terms (`a.x x² + a.y y² + a.z z² + l·p + c`), or a ring of a torus about the frame's y
  (`(rho − major)² + (y − cy)² − minor²`), bounded by a box, by `rho` about y, and for a torus by an arc in its
  section. One frame a body: a turn about the eye's axis, a scale, offsets (`Frame`, `frame_place`, `frame_way`;
  the truth's `Frame` and `trace::Member`). No turn in space: a cylinder along x, y or z of the frame can be
  written, one along any other direction cannot; **an arc in the screen's plane (its axis the eye's) cannot be
  drawn at all**.
- **The pass's culls** are about y: a shape's `reach`, a ray's nearest approach to the axis (`rho_least`), a patch's
  heights and `rho` (`hr`), the torus's spans in `rho`. The patch loops stop at 64 without saying so (the truth has
  no limit: a longer shape would fail O9).
- **What lies in a body** (`trace::Inside`; the head's lie[12..27]): one "up" in the frame's x and y, one liquid
  level, one sediment level, a vortex's and a pile's cones about the axis. One index, extinction and absorption a
  body (`SET.x`'s rows); a ray's chord of the core is one number a body, coloured by one row chosen by the screen's
  row where the ray's line crosses the body's plane (`band_rows`, `liquid_at`), its temperature likewise
  (`heat_of`).
- **Finding a body**: its upright rectangle on the screen (`RECT`) gives the grid's squares, the rows other bodies
  share with it (`may_meet`, signatures), the rectangle the tracing passes run over, the start of its trace
  (`trace_body`'s `reach`) and its box's depth (`group_ahead`, `box_meet`: half its larger side).
- **A pixel's history**: the shape tag (lie[28]) hashes the rectangle, the form, the index rows and the vessel; the
  content tag (lie[30]) what lies in it; where content changed, a zone of screen rows (lie[32..33]); a kept beam
  holds the first two bent bodies' pass and chord.
- **The tests' way**: `check_O9` a ray at a time, `check_O15` over a grid that takes the shape as upright and
  skips a shape without ends, `check_O16` settled pixels; scenes by hand in `test_next_body.cpp`.

## The design (GAME_SPEC §12.3, "Bent cylinders")

### Pieces: a patch in a frame of its own

- `trace::Shape` gains `pieces`: each `{ R (a turn in space, three rows), o (its place), first, count (its patches),
  sweep (a torus piece's angle about its own y, from x toward z; 0: none), centre, radius (a ball that holds it, in
  the shape's frame) }`. A patch belongs to one piece or to none (the shape's own frame: every shape there is
  today).
- Meeting a piece: the ray's place and way into its frame once (`p' = R (p − o)`, `u' = R u`), each of its patches
  as now, the sweep asked of a torus's meeting (`atan2(z, x)` in `[0, sweep]`), the normal back by `Rᵀ`. No scale:
  the distance along the ray is the same in every frame.
- The truth loops over every piece. The pass skips a piece whose ball the ray misses, and takes the shape's start
  (`trace_body`'s `back`) from the shape's own ball, not from its rectangle.
- In the buffer (a proposal, fixed when the pass is written): the patches' six vec4s as they are, a piece's index
  in a patch's spare number (`media.w`: 0 none); a path's shape has no outline, and the eight vec4s of its outline's
  bands hold its piece count and where its pieces lie, each four vec4s (R's rows with `o` in their fourth numbers;
  `first, count, sweep, radius`... with the ball's centre). A shape with no pieces is laid out as before, to the
  bit: no vessel's shape tag moves.

### A tube's shape from its path (`trace::tube`, the truth's and the scene's one source)

- Input: a `chem::Path` (metres; x across, y away from the eye, z up), a bore and a wall. The shape's frame is the
  renderer's (cm; x across, y up, z away), its origin under the middle of the path's box on the screen (so
  `frame_of` reads a tube as it reads a vessel: the axis at the rectangle's middle, the foot at its base).
- A run: one piece, y along it from its start; an outer cylinder `x² + z² = r_o²` (`GLASS` within, 0 without), an
  inner `x² + z² = r_i²` (`CORE` within, `GLASS` without), `y` in `[0, length]`.
- An arc: one piece, origin at its centre, y its axis, x toward its start (so the path goes from x toward z); an
  outer and an inner ring (`major` = the fillet's radius, `minor` = `r_o`, `r_i`; the whole section), the sweep the
  arc's angle.
- The two ends: a flat ring of glass (`rho` in `[r_i, r_o]`) and a disc across the bore (the mouth: the core
  within, 0 without), in the end run's frame.
- No surface between two pieces. O31 holds that they close.
- At most 64 pieces (the pass's loop): refused by `trace::tube` with the count, for Stage 97 to lay a longer run as
  two tubes joined.

### What lies in it: slugs

- `trace::Inside` gains `slugs`: each `{ to (cm along the path), liquid, index, absorb, extinction }` at the
  wavelength traced, in order; and the shape's pieces give each piece's start along the path and its length.
- The medium at a place in the core (`medium_at`): the piece the ray is in (the patch it crossed; in the core it
  changes piece only where no surface is, so the place is asked again of the neighbours when the ray's place leaves
  its piece's span) gives the length along the path: in a run `s0 + y`, in an arc `s0 + major × atan2(z, x)`; the
  slug that holds it: `CORE` if a liquid, `CORE_AIR` if not, with that slug's index, absorption and extinction.
- An interface between two slugs is met as a liquid's surface is (`inside_crossings`): in a run the plane
  `y = s − s0` within `rho < r_i`; in an arc the half-plane at the angle `(s − s0) / major`, within the bore's
  circle there. Fresnel and Snell by the two slugs' indices.
- The pass: one chord a tube for a ray, the slug's that holds most of it (the kept beam's record is one chord a
  body); the truth each slug's. Declared in §20 with the stage's pictures.
- Temperature (the long-wave range, the debug infrared view): the slug's, by the place along the path.

### On the screen

- A tube is over a pixel where the pixel is within the outer radius (and a pixel and a half) of a piece's
  centre-line as seen: a run's a segment, an arc's an ellipse's arc (taken as its chain of chords). The scene gives
  each tube body its pieces' footprints; `path_of` asks them where it asks a vessel's outline.
- The rectangles the tracing passes run over: one a piece (its footprint's), not the tube's whole rectangle; the
  grid's squares list a tube where a piece's footprint reaches.
- The box that finds it in space (`group_ahead`, a ray turned back): the path's own, in x, y and z.
- A body's depth (Stage 83) places the path's `y = 0`; each piece's own depth is in its frame.
- (Superseded in part by the user's rule, above: a tube is several bodies, its sections; overlap by pieces'
  rectangles is asked through Stage 114's `overlaps`.)

### A pixel's history

- Shape tag: the path (its vertices and fillets), bore, wall, the glass's index row, the depth. Content tag: the
  interfaces' places and which slugs are liquid; a slug's colour through the colour signature (`IDS.y`), as a
  vessel's.
- Zone: for each interface that moved, the screen rows of the stretch of the path between its old and its new
  place, the outer radius about it; their union. (A front along a level run stands again over the run's own rows:
  its width, a few thousand pixels.)

### Scene

- `OpticsTube { chem::Path path; double bore, wall; std::vector<Slug> slugs; }`, a slug `{ double to; const
  ItemView *holds; }` (what the scene composes a vessel's liquid from: its spectra, index and temperature);
  `OpticsBody::tube` names one; the body's rectangle is the path's box as seen (a helper gives it from where the
  path's origin stands on the screen and the scale).
- `scene_file.hpp` writes and reads it (a scene's size is asserted there).

### The scene's side, in steps (96.3; agreed with the renderer's session, 2026-11-29)

Stage 114 (on `origin/stage-114`, not yet on main) rewrites, in `optics_compose`, the complexes (`bends_in`,
`box_of`, `overlaps`, the union-find, the order), the writing of `WITHIN_LIE` and `DEPTH_LIE`, and in the tags `root`,
`group_rect`, `group_mirror`, `reaches`, `every` and `scene.groups`; in the reference `complex_word`, `in_complex`,
`level_of`, `group_of`, `exact_group` and `exact_ray`; in `trace_group` one block at the loop's head and
`Member::top`. This stage works beside those and touches of them only `overlaps` (a path body asks its
footprints) and `bends_in` (a tube's section is let in), once 114 is on main.

1. **A tube's section is a body.** `OpticsTube { path, bore, wall, slugs }`, a slug `{ to (m along the path), what it
   holds }`; `OpticsBody::tubing` with the stretch it shows (`tubing_from`, `tubing_to`). A branch of its own in
   `optics_compose` (not the vessel's four hundred lines): its rectangle the section's box as seen, its scale the
   room's, its glass's rows (the wall's index and absorption), its layer and depth as given.
2. **Its shape in the shapes' buffer**: the patches as they are, each patch's piece in its spare number, the
   pieces' table after them (`lie[1] = 2`: made from a path); `scene_file` writes and reads a tube.
3. **The reference's `build`**: a member from the section's shape and its slugs at the wavelength; the truth's
   picture of a scene with a tube (`optics_area_truth`), beside `chem_tool study bent`'s.
4. **What lies in it**: each slug a band of the body's set, along the path (`BANDS_ROW`: its set, from and to, cm
   along the path; a gas its set none), each band's rows made as a layer's are (one helper for both).
5. **Tags and zones**: the shape tag from the path's stretch, bore and wall; the content tag from the interfaces;
   the zone the rows of the stretch an interface moved over.
6. **Rectangles and the grid** from `tube_footprints`; the cover test (`tube_over`) where a vessel's outline is asked.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 96.1 | Spec (§12.3 "Bent cylinders", §18 O30 and O31), this TDD; the survey | Done |
| 96.2 | The truth: pieces and a sweep in `trace::trace` and `trace_group`; `trace::tube` from a path; slugs in `Inside` (`medium_at`, `inside_crossings`); O30 and O31 on the truth, each with its corruption | Done |
| 96.3 | The scene, in six steps (above): a section a body of the scene, its shape with its pieces in the shapes' buffer, `scene_file`, the reference's `build` (done: steps 1 to 3); tags and zones (done: step 5); complexes, rectangles and the grid by footprints (done: step 6, on Stage 114); slugs as bands with their own colours (done: step 4) | Done |
| 96.4 | The pass: a body alone made from a path (pieces, the sweep, the balls, slugs' interfaces: done, O9 on four scenes); a section in a complex (`trace_group`: done, O9 on a tube standing in a beaker); the cover test (`beyond_outline` for a path's shape, `tube_beyond`: done, with O16); the build chosen by rectangle (with the GPU, 96.6) | Done but the build's choice |
| 96.5 | O9 and O16 on the pass (done, with 96.4); O15 over a path's shape (done: the rays over its box that meet it; it found the torus's fault in single precision, see Found); a slug's liquid changed under settled pixels (done, with step 4); a front moving (the tags' and zones' case); O30's closed forms on the pass's own tracer | Done but O30 on the pass |
| 96.6 | The GPU: the tubes' scene (an optics-only scene among the experiments, `lab/bent_demo.hpp`; `data/plays/tubing.json`): drawn (2026-11-29); `make screenshots` (O4 on the demo: none visible); the pass's cost: the scene 26 ms a frame while it settles and 51 with every history started again, after the host's passes were put in runs of one pipeline (148 and 209 before: see Found); ten tubes more in the scene (59 more rectangles): 28.5 ms a frame while it settles for 25.7, 54.7 at a restart for 52.1 | Done; `make screenshots`' third and fourth moments wait on Stage 116 (its tool's gesture: Open) |
| 96.7 | §20's row, CHANGELOG, `docs/ARCHITECTURE.md`; `make gates` (2026-11-30: every gate, 951 s; the step's cost −0.0 % against main's); the user's eye and sign-off | Done; signed off by the user (2026-11-30): "Approved, merge and proceed" |

## What it gives so far

- **The truth's tracer draws a tube** (`native/tests/game/test_bent.cpp`): a shape from a path (a quarter turn in
  the screen's plane: five pieces, ten patches, its box on its frame's floor about its middle; every place of the
  centre-line at its own length along it), refused with why for a corner with no fillet, a fillet tighter than the
  glass, more than 64 pieces.
- **O30 on the truth.** A tube along any of forty directions in space, a thousand rays: each the upright tube's
  ray turned (what it passes to 1e-9, its chords to 1e-9 cm, where it leaves to 1e-11 m); read in the shape's own
  frame, nine in ten differ. Seen across at 0, 0.2, 0.5, 0.8 and 0.95 of the bore's radius: Bouguer's chords to
  1e-10 and the angle it is turned through to 1e-9. A quarter turn: a ray from the arc's centre in its plane and
  one along its axis (the eye's) each head on to four surfaces, the closed form to 1e-9; past the sweep nothing;
  with the arc's frame lost, or its sweep, it fires. An interface: head on `1 - ((n - 1)/(n + 1))^2` to 1e-12,
  each slug its own chord; aslant, Snell's angle and the unpolarised Fresnel share to 1e-12; with the slugs'
  indices changed about, or the interface gone, it fires.
- **O31 on ten random paths in space** (three to five runs, fillets of 12 to 24 mm): no surface from the wrong
  side over 6000 rays aimed at each tube, its inside's and its glass's volume within three standard errors of the
  section times the length; it fires on an arc turned a degree, on sweeps a tenth short, on a bore a fifth wider
  than its surfaces.
- Every shape there was is traced as it was: the old loops' arithmetic, in one place now (`patch_hit`, `shape_hit`,
  `patch_normal`), for `trace` and `trace_group` both.
- **A section** (`trace::tube`'s `from` and `to`): a path of three runs and two arcs cut in the middle of a run and
  in the middle of an arc: each of the three sections closed by itself (O31), the lengths adding to the whole's,
  every place of a section's centre-line at its length along the whole path, and 300 rays across the middle section
  what they are across the whole tube (to 1e-9).

- **A tube as seen** (`trace::tube_over`, `tube_footprints`: rays go straight in, so a tube is over a place where
  the place is within its glass's radius of a piece's centre-line as seen): of 20 000 places about an arch of 25 by
  20 cm, 1234 whose ray meets the tube, 1239 it is over, 1449 in one of its 13 rectangles, which come to 47 cm^2 for a
  box of 527 (a tube round the bench does not make its whole box its own: the passes that trace, the grid's squares
  and Stage 114's `overlaps` are to ask these); an S aslant in depth, 23 rectangles, 37 cm^2 of 242.
- **A tube's section in the scene** (`bent scene:` in `test_bent.cpp`): an arch whole and a stretch of it on a layer
  of its own composed as two bodies: each its rectangle its box as seen at the room's scale about where the path's
  origin stands, its glass's thickness and the room's scale in its row, its head marked made from a path with what
  lies in it given, its patches each with its piece and its pieces after them in the shapes' buffer; written to a
  scene file and read back the same. The truth's ray from the eye (`optics_exact_ray`) through an upright tube half
  water, half air, at six places off its axis in each half: where it lands on the wall, what it passes and its path
  in the water are the ray's through the shape (to a millionth: the scene's rectangle and scale are single
  precision), none of its path in the air counted as liquid.
- **A tube's tags** (`bent scene: a tube's tags`): its shape tag takes its path's vertices, its bore, wall and stretch
  (an arch and its mirror have one box and two shape tags) and never its slugs; its content tag its slugs. A front
  moved from 5 to 8 cm up a leg: the shape tag as it was, the rows that stand again those from 8 cm up to 5, the
  glass's radius about them; moved 5 cm along the level run: that run's own rows and no others; a slug more:
  everywhere.
- **A tube goes round a beaker without making it its own** (`bent scene: a tube goes round a beaker`, on Stage 114's
  complexes: a tube's section is let in by `bends_in`, and `overlaps` asks its footprints): a 250 mL beaker under the
  middle of an arch, inside the tube's box: each body alone; at the arch's leg, its glass over the beaker's rectangle:
  one complex. The tracing passes get a rectangle each of the tube's footprints (13, under a fifth of its box), and
  the grid lists the tube only in the squares a footprint reaches (not the one under the middle of the arch).
- **The pass traces a tube** (`native/game/shader/optics_pixel.glsl`: `pieces_meet`, `piece_normal`, `path_along`,
  `tube_medium`, `tube_crossing`, `tube_normal`; hooks in `trace_one`, the `inside_*` three and `patch_within`;
  `trace_body` begins a path's shape from its own box). The shapes' buffer carries, after a path's patches, its
  pieces and its slugs (two interfaces alike in a row are one to a ray: one liquid a section). **O9** (the pass's
  rays the truth's, ray by ray over the tube's rectangle): a straight tube with water under air, a quarter turn in
  the screen's plane, an S in depth, an arch with water, air and a drop: held at the first run; and it fires where
  the pass is given a dry slug for a wet one, or an arc with its sweep lost.
- **A tube's section standing in a beaker of water** (the user's rule: the part of a tube in a vessel is of that
  vessel's complex): the stretch of an upright tube under a 250 mL beaker's rim, `within` it, a level deep, its own
  3 cm of water and air over that. One complex of two; O9 over the beaker's rectangle (the pass's `trace_group`, a
  member's patches by its pieces, against the truth's); a ray through the tube under the beaker's water line is
  bent by both, the beaker met first, the tube's own water its chord; it fires where the pass takes the tube's water
  for air.
- **A tube's pixels, settled** (`bent scene: a tube is over the pixels its glass is over`): the pass's cover test
  (`tube_beyond`: a pixel is the tube's where it is within its glass of a piece's centre-line as seen) against
  `trace::tube_over` over an arch's box: every pixel well within its glass is its, none well beyond it, three
  quarters of its box not it. The pass's frames on the CPU, settled in 153 frames: 1183 pixels of the tube, none
  visibly apart between single and double precision (O16: the worst 4.7, visible from 8); 286 pixels against the
  truth's own 64 rays each: none visibly off, the worst 3.7, the mean 0.54.
- **On the GPU** (2026-11-29, the M3 Pro, Metal). The changed pass compiles and runs: `make screenshots`' first two
  moments of the demo, 21 379 and 36 996 pixels in bodies against the truth, none visibly apart (the largest 8).
  **The tubes' scene** (`BentDemo`, the experiments' "Glass tubing"; no GDScript: a play opens it,
  `LAB_SHOTS=... make pass-cost PLAY=data/plays/tubing.json`): a siphon between two beakers in three sections as the
  user ruled (the part in each beaker a member of that beaker's complex, the part between alone on layer 2), an arch
  with the solution, air and a drop, an S in depth; on the CPU the pass's rays the truth's over each (O9). Looked at
  (`build/screenshots/tubing-1-settled.png`): the tube in each beaker inside it, the solution cyan in the bore and
  the glass clear where it holds air, the drop at the arch's far end, the S.
- **Its cost on the GPU** (2026-11-30; corrected: see Found, "The 6.9 ms was no measurement"): the scene with its
  slanted bridges, 49 rectangles, **25.7 ms a frame while it settles** (240 frames), 9.4 over the next 120, **51
  with every history started again**; the beakers alone 11.9 and 19.5. Before the host's passes were put in runs of
  one pipeline (Found): 148 ms a frame while it settled, 209 at a restart. The bench's cost play on the same build:
  7.1 ms settled, 12.5 with every history started again (as before the change: 7.6 and 13). On the CPU
  (`bent scene: cost`, printed where `LAB_RAY_STATS` is set) a tube's ray costs 1.1 to 2.1 times a beaker's (1.75 to
  3.4 us against 1.6: its patches are tori and swept quadrics), a pixel 26 rays as a beaker's, the pass's frames in
  single precision what they are in double: nothing of the tubes' own is dear.
- **The line across the tube at each beaker's rim is the beaker's lip**, not the cut between two sections: on the
  rows of the cut the pass's settled pixels and the truth's own rays agree (0.42 of the room's white against 0.42,
  where the tube over and under it shows 0.60), with a second band five rows under it: the beaker's rim seen through
  the tube, which the section happens to be cut beside. The sections join with nothing to see.
- **A bridge** (the user's rule; `OpticsBody::layer_to`): `optics_compose` puts a tube's section of a run of layers
  in the scene once in each (the same shape, the same place in the room, the same vessel: its `span`, in its head),
  each copy joining its layer's complexes by the usual rules, the copy nearest the eye the one the grid and the
  rectangles list. Both walks keep the bridges a ray has met: a lone copy already met is passed by, a complex is
  traced without a member already met (`trace_spans` in the pass, one condition in the group tracer's members' loop
  and one in the walk's candidates': no second place a body is traced; `Member::gone` in the truth). The tubes' scene's
  siphon now has the three kinds: each beaker's tube (of its complex), a bridge from each (toward the eye by two
  layers' gap as it goes on up, 6 cm: members of layers 0, 1 and 2), the rest in the tubing layer in front of the
  beakers; its arch, which crosses nothing, in the placed layer. **A bridge is laid aslant** (this session's choice
  for the scene, 2026-11-30, for the user's eye; Stage 97 lays the bench's): one straight toward the eye is seen along
  its bore, 8.5 cm of the solution deep, a dark spot on the tube (so the first picture with bridges showed
  it, 2026-11-29); aslant it is a stretch of tube a little deeper in colour. Where a bridge's turn meets the rest (the tube
  going off in depth) the solution is seen along the turn, a dark mark some pixels wide at each side: the truth's too
  (the pass's settled pixels against 64 of the truth's rays each over both turns, run once: 390 and 428 pixels, none
  and one visibly off, the darkest 0.24 and 0.17 of the room's white against the truth's 0.24 and 0.17, where the
  tube shows 0.6; the gate's case holds a pixel in thirty-six of them, a third of those against 36 rays each: the
  truth's colour of a pixel is a ray for every wavelength of every one of its rays). Thirteen bodies; each bridge one vessel in three layers at one place, with
  its beaker's complex in the placed layer and with the rest in the tubing layer, listed once; a ray straight in at
  a bridge's foot over the rim meets it once, in the tubing layer, in the pass and in the truth (with the rule
  taken away, in every layer); O9 over both beakers, the rest, the arch and the S.
- **Each slug its own liquid's colour** (step 4; `bent scene: each slug of a tube`): a slug holds one of its item's
  layers (`OpticsTube::Slug::layer`) or the item's liquid; compose gives each liquid slug a band of the body, as a
  layered vessel's layer (one builder of a layer's rows for both, `band_set_of`), from where along the path to
  where; the pass reads a place's band by the length along the path the tube is nearest there as seen
  (`tube_along`, in `band_in`: the truth's colour goes through the same). An upright tube of copper sulfate, air,
  chromate and water: each slug's pixels, in the truth and in the pass, at three places across the bore, are those
  of a tube wholly of its liquid (under 1 on the eye's measure, visible from 8), the three liquids apart; with the
  slugs' liquids changed about it fires; a slug's liquid changed under settled pixels, they come to show the new
  one (a band's rows are in the body's signature). The tubes' scene's arch has its drop a chromate solution: yellow
  on the GPU (`build/screenshots/tubing-1-settled.png`), the scene's cost as it was (25.7 ms a frame settling).
  One index for a tube's liquids, the item's liquid's (as a vessel's layers).
- **Pictures by the truth's tracer alone** (`chem_tool study bent`, to `build/screenshots/bent_*.png`: rays straight
  in from the eye onto a ruled wall 4 cm behind, no scene and no pass): a straight tube of a blue solution, a
  quarter turn in the screen's plane, an S in depth, an arch half full (the solution up one leg and round the first
  turn, air beyond, a drop of it at the far end). Looked at (2026-11-29): the wall's bands turned over and drawn in
  where the tube holds the solution (a cylinder lens), all but straight where it holds air, the interfaces across
  the bore where the slugs end, no seam where a run meets an arc. And a tube seen across against Bouguer's law at
  five places off its axis, chord and turning to 1e-9.

## Found

- **A turn lying in the screen's plane lost surfaces in single precision** (O15, once it was laid over a path's shape:
  of the 2262 rays straight in that meet an arch, 193 went another way than in double, all in its two turns; aslant,
  64 and 79 of 2267): a thin white arc along each such turn on the GPU, where rays lost the liquid's chord (the
  truth's picture has none; O16 on the CPU's single precision had not shown it: the worst 4.7, visible from 8). The
  pass's `torus_meet` took the quartic from where the ray is nearest the torus's axis, so that its roots lie near
  the origin; a turn in the screen's plane has the eye's own axis, and a ray along the axis is nearest it nowhere:
  in double the case was caught as exactly along (`a < 1e-18`), in single precision a piece's frame leaves such a
  ray a hundred-millionth across the axis, and "nearest the axis" a hundred million centimetres off. Now a ray that
  goes more along the axis than across it (`a < 0.5`) is taken from where it is level with the tube's circle (its
  stretches within the patch's rings counted from there too): no ray of the arch astray, at any of the three
  headings; the arcs gone from the GPU's picture. A vessel's rays (across its axis) are solved as they were.

- **A barrier or a change of pipeline between two dispatches costs 1.2 ms on the GPU** (M3 Pro, Metal, Godot 4.7),
  whatever the dispatches cover, and the host ran each rectangle's corners and then its pixels, a barrier before each:
  **2.4 ms a rectangle a frame** while anything in it had work. A bench's few vessels hid it; a tube is a rectangle a
  footprint (the arch 11, the S 16). Measured a part of the scene at a time: the beakers alone 16 ms a frame while
  settling, the arch 40.6 as its 11 footprints and 20.1 as one rectangle of its whole box (the same pixels traced),
  the S 57.8 and 21.0; with the barriers taken out and the order kept, the same 82 ms for the two; with every
  rectangle's corners first and then every rectangle's pixels, 15.7; that order with a barrier before each dispatch,
  148 again for the whole scene. **The host's order now** (`OpticsCompute::run`): the screen's pass, every
  rectangle's corners, every rectangle's pixels, the meter, the exposure, a barrier only between kinds. What made
  the old order needed is gone: a corner is traced for what stands at its place (whichever rectangle's pass comes to
  it: `corner_step` asks nothing of the rectangle), and a pixel in two rectangles is stepped by the first that holds
  it, decided by where it is (the rectangles in a buffer of the passes, `rect_buffer`; the beams' pass is told which
  it is over) and no longer by which pass came to it first: no pass reads what another of its kind wrote. The
  settled picture is the old order's, byte for byte. (Past 1024 rectangles: a barrier before each further one, and
  the pixel's stamp, as before.)
- **The 6.9 ms was no measurement** (this document said the tubes' scene ran at the frame's floor, and that the
  118 ms of its first run was the GPU compiling). 6.9 ms is what the play's frames take where no pass runs on the
  GPU (a headless run shows it for every mark); the windowed runs that showed it for the scene's marks, and no more
  for a restart, were not tracing (two of them with `timeout waiting for fence` from the driver, on a machine at a
  load of 33; a window that is not drawn is the likeliest). The 118 ms was the scene's cost. Told from now on by a
  restart's ten frames: a run in which they cost what a settled frame does has measured nothing.
- **The first launch after the pass's source changes compiles the complexes' build for some minutes** (twice a run
  was stopped by its time limit, 100 and 150 s, with nothing printed; the next ran in 13 s): a time-limited run
  that prints nothing after a shader change is run again before it is read.

- **The truth found a tube's complex only through its first body's own rows**: its walk took a body with no
  glassware for an endless cylinder bounded by its rows (a pour's stream), the pass a path-made body for one found by
  its box. With a bridge first in the tubing layer's complex, the truth passed the rest of the tubing by (a ray over
  its top run met nothing; the pass met it). A body made from a path is found by its box in both.
- **A ray's route ends with whether it leaves away from the eye** (a mark for "sideways or back"): the same ray
  through the same tube turned in space has another route. O30's first form compares what the ray does, not its
  route.
- **Rays across a tube's box seldom meet it** (a twentieth of them): what they go through gives its volume to a few
  per cent, enough for a missing piece or a wrong radius and not for a gap a degree wide. The gaps are found by rays
  aimed at the tube itself, a place taken evenly along its centre-line: a surface met from a medium it does not
  bound (`Landing::astray`, new: the tracer had counted only a surface with one medium on both sides).

## Verify

- O30, closed forms: a piece's frame (a tube along any direction is the tube upright, turned); a tube seen across
  (Bouguer's `n r sin i = b` through its four circles; along a diameter the four Fresnel transmittances and the
  bore's absorption); a turn (a ray through an arc's centre in its plane, and one along its axis through the bore's
  middle, each head on to four surfaces; past the sweep, nothing); an interface (along the axis from air into
  water `1 − ((n − 1)/(n + 1))²`; aslant, Snell's angle).
- O31: random paths in space; every ray's media in order; the inside's volume the section times the length.
- O9, O15, O16 on: a straight tube of water; a quarter turn in the screen's plane; an S in depth (toward the eye
  and back: Stage 97's bridge); a tube half full, its front moving a step at a time.
- Every optics test there is, unchanged; no vessel's shape tag moved (a kept beam's key).
- The pass's cost with ten tubes: measured (2026-11-30, a temporary ten small arches in a row in the tubes' scene,
  half full, 59 rectangles more): 28.5 ms a frame while it settles for 25.7 without them, 54.7 at a restart for 52.1.
  A tube costs its pixels now, not its rectangles.

## Open (as the design stands)

- The tubes' scene settles at 26 ms a frame (60 a second is 16.7): of it 12 the two beakers', the rest the
  tubes' pixels and the runs of the four tracing pipelines; settled, it costs nothing. Whether a bench's tubing
  needs better is Stage 97's to measure on a bench.
- `make screenshots` gives up in the demo's third moment ("waiting for the flask to cool"), on main too since
  Stage 115: its tool's drag presses over the flask with no move first, which is the pour by hand, and since 115 a
  hand at work keeps the clock at 1x (found by the clock's session, fixed on its Stage 116). O4 on the GPU holds
  on the demo's first two moments with this stage's pass (21 379 and 36 996 pixels, none visible); the other two
  are to be run when 116 is on main.
- O30's closed forms are held on the truth's tracer, and the pass's rays to the truth's (O9) on tubes straight,
  turned, aslant in depth and with interfaces: the forms are not run on the pass's tracer by themselves.
- The truth builds every body of the scene for each ray (6 ms a ray in the tubes' scene of thirteen): the tests
  that hold settled pixels to it sample one pixel in nine there.
- A bridge's box in depth: a complex is found by its members' rectangles on the screen and a depth of half their
  larger side about their plane, and a bridge reaches two layers' gap toward the eye of its plane. A ray straight in
  finds it; one bent far by what stands in front of it may pass its box by. To give a path-made body its own box in
  depth (from its shape).
- A ray within a bore's length of an interface: one chord, one slug's colour, in the pass.
- A tube's liquids bend light by one index (the item's liquid's): water and mercury in one tube (Stage 102) need
  each slug's own, in the pass and in what the scene gives the truth.
- A slug's colour is read by the place along the path as seen: where a tube lies over itself on the screen (a bridge
  seen end on) the nearer length is taken.
- A droplet riding in a gas and a bubble in a liquid are not drawn.
- An interface is flat and across the bore: no meniscus (Stage 100's capillary gives its pressure, not its shape).
- One bore and one wall a tube; glass only (Stage 98: flexible tubing, a helix).
- A tube's wall has one temperature a slug's span (rings along a path: Stage 97, with the lab's contacts).
- More than 64 pieces: two tubes joined (Stage 97).
