# TDD 172: A lip holds, and a stream as drawn (Stage 172)

## The request

The user, 2026-12-03 (`docs/roadmap/ROADMAP.md`, T-LIQ-2; R-LIQ-2 and its part of R-LIQ-8):

> Better pouring liquid animation: Currently it's visually pleasing on its own, but it's not aligned with the lip
> of the pouring liquid, it looks like it's pouring toward us, but the vessel itself is tilting sideways. I want
> ... a new and improved one, which will appear to start at the actual edge, connect smoothly to the liquid surface
> and connect downwards. The pour path should end at the liquid/solid surface below.

and, asked whether a pour may miss: "The liquid should always meet the first target vessel surface exactly on the
center. If needed, the pouring vessel will move to make sure that happens. I am fine with simplifying and assuming
vertical pouring with no arcs, but it should connect smoothly to the pouring vessel surface, exactly the same manner
and mechanism as the overflow surface tension. Surface tension should hold a liquid in the pouring vessel if needed."

## Phases

| Phase | Work | State |
|-------|------|-------|
| 172.1 | The lab: a dry lip holds a puddle's thickness (`lip_hold_cm`, `Item::runs`, saved); its test | done |
| 172.2 | The stream: its shoulder a path's body with no glass; its column onto the middle of the first surface under it (`lands_at`); the pouring vessel stands so (`stream_reach`, `drawn`), held by a hand or by a command | done |
| 172.3 | In the pouring vessel the liquid's edge at the lip goes down to the lip (`contents::lying`) | done |
| 172.4 | An outlet's stream (`ItemView::drains_ml_s`) | done |
| 172.5 | Tests: the hold; a stream on the middle and down to the surface; into an empty vessel; a burette's | done |
| 172.6 | The GPU: O4 and the pour's cost | done |
| 172.7 | Docs; the commit gate and the pre-land; the user's first look: **failed** (2026-12-04, below) | done |
| 172.8 | A hand's pace (`tilt_pace`): the tilt fast, then slow at the lip, then holding a hand's rate | done |
| 172.9 | The stream one body with its vessel's liquid: a swept section, thin and as deep as the wet lip where it leaves, drawn into a thread as it falls; a member of the pouring vessel's complex, begun under its surface | done |
| 172.10 | A small amount in a turned vessel gathers where the glass is lowest (a pool on any glass), and is seen to the last of it | done |
| 172.11 | The GPU: O4 and the pour's cost again | open |
| 172.12 | Docs; the commit gate and the pre-land; the user's second look: **passed** (2026-12-04: "It looks much better! Approved, land and proceed.") | done |

## The user's first look (2026-12-04): failed

In their words, the major issues:

> The poured shape doesn't look like it's connected with the liquid in the vessel. Ideally, I'd want both to be a
> single contiguous volume of liquid. When the vessel tilts, the shape boundary with the lip of the vessel doesn't
> change, it remains vertical, and so the boundary/interface between the vessel seems jarring and disconnected.

> When I pour from a vessel, I can't seem to see it transition to individual drops at any point, even at the literal
> last poured drops

the smaller ones: "I expect it to have more z depth, not circular symmetry, I expect it to match the direction of the
lip along the z axis"; "It's also very thick in the y axis near the lip, to the point where it looks impossible
physically"; "Pouring is currently tuned to have a constant angular speed, but maybe it should try to aim for a flow
step curve, going really fast before reaching the liquid, then slow down as the surface arrives, then starts slow as
the flow actually begins, accelerates, and then decelerates back at the last couple of drops"; and, of Stage 165:
"The pooling feature is nice, but the liquid disappears while pouring, why? The liquid must appear to animate smoothly
at all points in time".

What was found behind them (a hand's pour of the demo's bottle traced frame by frame, `lab_tests`, before any change):

- **The thickness.** A held pour turned at one speed to the full tilt in 2.5 s: the bottle's stream peaked at
  300 mL/s under 3.3 cm of head, the bottle empty in a second and a half. No hand pours so; the stream's width was
  that flow's. (172.8: at a hand's pace the bottle runs at 30 mL/s under 9 mm.)
- **The join.** The shoulder was a round tube begun at the lip with a flat end, upright whatever the vessel's turn,
  and the vessel's own surface came down to the lip beside it: two bodies, an end between them. And round: as
  thick in the picture as it was deep, where what leaves a mouth is as deep as the mouth is wet and thin. (172.9.)
- **The pool that goes.** A pool is drawn only in an upright vessel on a level floor. Turned, the same liquid lies
  level in the glass's corner and then along its wall, a sliver thinner than a pixel; and at the full tilt the
  lip's hold keeps the last of it there (0.2 mL of the beaker's stood 1.1 mm over a lip that holds 1.7): gone from
  the picture, and never poured. (172.10.)
- **Drops** are the next stage's (T-LIQ-3, Stage 174): this one has none.

## The rework (172.8 to 172.12)

- **A hand's pace** (172.8; GAME_SPEC §13, A hand's pace; `Ui::Impl::tilt_pace`). The hand turns the vessel by what it
  sees: a full tilt a second while the liquid is more than 2 cm under the lip, slowing as it arrives to 0.06 of that,
  and, running, on by what the stream is short of a hand's rate (the vessel's nominal volume in 8 s, 2 to 40 mL/s)
  and back by what it is over. The demo's bottle: liquid at the lip a second after the press, the stream from
  nothing to 24 mL/s in the next second, 30 mL/s held for six seconds as the bottle empties, the last of it at the
  full tilt. The cost play's pour mark (seven seconds held) now pours 145 mL of the 241, where it emptied the bottle.
- **The stream one body with its vessel's liquid** (172.9; GAME_SPEC §12.3, A stream). A new kind of surface in both
  tracers, a path's shape whose section is an ellipse that changes along it (`trace::stream`, `Patch::stream`; the
  pass's `stream_meet`): as deep as the mouth is wet and as thick as the liquid stands over the lip where it leaves,
  thinning as it speeds up and drawn in to a round thread over about its own depth of fall. It begins under the
  vessel's surface and is of the vessel's complex (Stage 114's rule: a ray in an inner member is in the one liquid
  on both sides of where they join), so there is no surface between them and none upright at the lip; the vessel's
  liquid stands level to a lip a stream runs over. It replaces the shoulder's round tube and the column's eight
  lengths (a powder's stream and an upside-down vessel's are columns still).
- Why a shape of its own: a section whose depth and thickness change by different laws is no quadric, and a tube's
  pieces are quadrics and tori. It is met by stepping (as the truth meets a torus), each step bounded by how near the
  surface can be; the pass pays for it only over the stream's own pixels.
- **A pool on any glass** (172.10; GAME_SPEC §11). `contents::lying`, where the glass is no level floor and the
  liquid lying level would be thinner than a puddle: a pool as thick as a puddle over where the glass is lowest, its
  footprint found by what it holds (the liquid between the glass and its cap, summed numerically:
  `gathered_holds`, 6 rings by 16 spokes), going over to the level surface by a smooth share. In a 250 mL beaker
  (`surface: a little water in a turned beaker ...`, `surface: H3, a little water's pool ...`): a twentieth of a
  millilitre at the full tilt lay 0.7 mm deep along 2.4 cm of the wall and is now a puddle 1.7 mm thick and 1.6 cm
  long; as the beaker turns by a ninth of a degree the pool's depth moves by 0.07 mm at the most, its footprint's
  half width by 0.9 mm and its middle by 1.7 mm (as it slides off a floor just turned); growing by a hundredth at a
  time on its side, its level by 0.04 mm. The tracers needed nothing: a pool was already a cap over a footprint,
  whatever glass is under it.

### What was measured (the rework)

- **The truth and the pass, ray by ray** (O9, `stream: a vessel held by a command ...`): over the stream's box and
  the bottle's mouth, 12 rays in 18,540 go another way (rays a rim throws about), none is elsewhere.
- **The shape** (`stream shape: ...`): a straight ray's chord through it is its section's at every length along it
  (to two parts in a thousand, 300 places); of 4,000 rays through it from every side, bent as water bends them,
  fewer than one in five hundred slips through a sliver.
- **O4 on the GPU** (`make screenshots`): every picture's visible pixels as before the rework (3_pour_panel 8,
  6_monitor_editor 3, 4_boiling 4, 4_infrared 1, 5_crystals, 10_notices and 13_debug 3, 14_held 5, 7_chosen 1, the
  rest 0; the worst 14).
- **The GPU's cost, the code's own** (Apple M3 Pro, ms a frame; main at 0.176.1 and this stage turn about, twice;
  this stage with its hand's tilt as main's, by a switch not kept, so that both play the same scene): carried 5.51
  and 5.65 against main's 5.50 and 5.53; poured 7.55 and 7.63 against 7.27 and 7.44; stirred 24.91 and 25.09
  against 24.68 and 25.10. Nothing but the pour's own two tenths.
- **The cost play as it now plays** (a hand's pace: the bottle pours through all of its seven seconds, where it was
  empty after two and a half and stood still, and leaves 145 mL to stir where it left 241): settled 5.2, carried
  5.9, poured 12.0 (its worst frame 15.2, main's 21.3), at rest 7.2, stirred 29.7, fast 14.5, a restart 13.1. The
  poured and stirred marks are another scene's than main's: held against main, they are the line above.
- A hand's pour of the small beaker on the GPU, looked at beside the truth's picture: the stream from the lip to
  the pool it lands in, whole, at 9.8 ms a frame.

### What was found on the way (the rework)

- **Code a frame never comes to still cost it.** With the stream's surface read at eight places in the pass (the
  stepping's three, the normal's five), a stirred vessel's frame, with no stream anywhere, was 3.0 ms longer on the
  GPU (27.9 against 24.9), a carried one 0.4: taken out of the pass, they were main's again; behind a plain branch
  instead of a choice of two values, no better. Read at one place in one loop (the stepping and the halving a
  state each turn; the normal's three readings a loop), it costs nothing that shows. Stage 165 met the same
  (its edge's search), and paid 3.4 ms on the same mark.
- **The truth built its own shape.** The reference makes a path body's shape in a place of its own
  (`optics_reference.cpp`), which still made a tube: with no wall it made none, and the truth's rays met a plain
  cylinder where the stream was. Nothing held the pass to the truth over a stream until O9 was asked there: half
  the rays differed. (The pictures called the truth's are the per-pixel source's in double precision, which was
  right all along.)

- **The stepping's least step.** A step bounded only by how near the surface can be crawls along a ray that runs
  through the stream's depth beside its edge (the bound is by the section's lesser radius, and the ray goes the long
  way): 96 steps did not reach the far side, and the ray stayed in. Within the stream a step is a quarter of the
  lesser radius at the least; outside it, a twentieth. A grazing ray through a sliver thinner than that is not met
  (fewer than one in five hundred of rays aimed at it from every side, `stream shape: it is closed`).
- **A stream thinner than a pixel was not seen while it ran.** The small beaker's stream at a hand's 3 mL/s is, a
  centimetre under its lip, a ribbon 0.8 mm thick and a centimetre deep: half a pixel wide at the screen's own
  scale. The pass reads a pixel whose scene has just changed by rays at its corners, and a pour changes its scene at
  every frame: its corners missed the ribbon, and on the GPU the stream's first centimetre and a half was not there
  (found on the GPU, reproduced on the CPU by the pass's own frames with the lab stepped between them, single
  precision and double alike; a still scene settles and shows it). The column's lengths were never drawn narrower
  than a pixel; the stream's half-thickness is now no less than 0.55 of one (`trace::Stream::least`).
- **Its footprint as seen.** A path's shape gives one radius for its box, its footprints and what the pass takes for
  its pixels: the stream's was its depth's half, up to a centimetre and a half, so a band of pixels 18 wide followed
  a thread of three. As seen it reaches its thickness's half (`Shape::outer`); its depth bounds its pieces only.
- **Two guesses that were not it**, kept because they are right anyway: a ray all but along a bend's axis (every ray
  from the eye, for a bend in the screen's plane) is held by the bend's box and not by its ring's quadratic, which is
  all rounding there in single precision (as the torus's own is); and the bend's box is whole, where a side left
  open is 1e30 in the pass.
- **A command's vessel on the hand's layer.** A vessel a command holds over another stood on the bench's layer, in
  one complex with what it poured into wherever their boxes overlapped. It is now a layer nearer the eye, as a
  hand's is, its stream with it.

## What it does (as first built: the lip's hold and where the stream lands stand; its shape is the rework's)

- **A lip holds.** The same law as a pool's (Stage 165): liquid goes over dry glass only as thick as a puddle of
  it. A tilted vessel's liquid stands over its lip, a low bulge, until it is that thick there (the demo's acid:
  1.64 mm); then it lets go and runs under all its head, on down to the lip. Ethanol, which wets dry glass, is
  not held.
- **The stream** leaves along the lip with its foot on it, turns straight down on a shoulder (an arc of twice its
  head over the lip: the radius of a thrown stream's path where it starts, `v² / g`), and falls as the column it
  was, thinning. The shoulder is one body: a bent column, the shape a tube's path makes, its wall a hundredth of a
  millimetre of nothing (its item has no wall, so its wall's index is air's).
- **On the middle.** The column's axis is the middle of the vessel poured into, and it ends on the first surface
  there: the liquid's (with Stage 165's shape: a vortex's foot, a pool's top), a pile's top, or the floor. The
  pouring vessel is placed so, as its head and its turn change; a vessel held by a command (a play, a script's
  `hold`) stands where a hand would hold it.
- **Outlets.** An open burette, a pipette, a funnel and a filter crucible show what runs from their tips.
- **No record moves:** the sessions pour by script, which is not held.

## What was measured

- The demo's acid's lip holds 1.64 mm of it (`pour: a dry lip holds ...`).
- A hand's pour at a person's pace (`ui: a person pours by hand ...`): the stream's column within half a pixel of the
  flask's middle, where it was within 8 px; its shoulder there.
- 497 entries of the screen's, the experiments' and the pass's tests, all passing; no record moved.
- **O4 on the GPU** (`make screenshots`): each picture's visible pixels as Stage 165 left them (3_pour_panel 8,
  6_monitor_editor 3, 4_boiling 4, 4_infrared 1, 5_crystals, 10_notices and 13_debug 3, 14_held 5, 7_chosen 1, the
  rest 0; the worst 14).
- **O15** on the cost play's pouring frame: the shoulder's body 2 rays of 14,209 another way in single precision; the
  turned bottle 1.5 % of its rays with its lip's edge (0.7 % before it), the frame's all 0.3 % against O15's 0.5 %.
- **The GPU's cost** (`data/plays/cost.json` on an Apple M3 Pro, main and this stage turn about, twice; ms a frame):
  poured 10.69 and 10.68 on main, 10.73 and 10.48 here; stirred 24.7 and 25.1, 24.1 and 24.4; the fast mark 12.4
  and 12.5, 12.3 and 12.3; a restart 11.7 and 11.3, 11.4 and 11.2. Nothing it costs shows.
- The GPU's picture of a hand's pour while it runs, on main and here, was looked at side by side: the column under
  the lip's corner on main; here the stream from the lower lip round its shoulder onto the flask's middle.

## What was found on the way

- **A lip's edge as deep as the head** was wrong and frail: at full tilt the liquid stands centimetres over the
  lip, and an edge that deep, shared round the surface between its two ends, dipped the whole surface along the
  walls (and sent one ray in twelve of the turned bottle another way in single precision, O15). The edge at the lip
  is a puddle's thickness or a capillary length deep at most.
- **A shoulder in a complex** with the vessel it leaves (a path's body that overlaps glassware joins its complex,
  Stage 96) made the pouring frame a scene of groups, walked the nested way (`walks`, Stage 114, holds the cost
  play to none). A stream's shoulder is of no complex (`OpticsBody::apart`).
- **A vessel turned past level**: its mouth leans out over its lip, and a shoulder begun at the lip began inside
  it. Its path begins past the lip by what clears the mouth's plane.
- **The stream's reach** is measured from the lip as it is turned, not from the tip the vessel turns about: at
  95 degrees the two differ by the rim's thickness, and a shoulder with 2 % to spare did not fit its path.

## Why the stream's middle is straight

The user allowed it ("I am fine with ... vertical pouring with no arcs"). The arc matters only in a fast pour (from
a head of 5 mm a stream is 4 cm out after falling 10 cm) and its cost is a pour that misses a narrow mouth; the
shoulder's reach grows with the head, which gives the look near the lip.

## Open

- **Drops.** A pour's last runs on as a thread, thinner and thinner, for seconds (the law's tail), and never breaks:
  T-LIQ-3's (Stage 174), with the pendant drop at a lip and an outlet's dripping.
- **What a lip keeps.** At the full tilt the lip's hold keeps the last of a liquid in its vessel for good (a
  twentieth to a fifth of a millilitre: a real beaker keeps its drops too). It is seen now, a puddle; it does not
  drip out.
- **No thinner than a pixel**, at the screen's own scale: looked at closer, a stream that is truly thinner (a small
  beaker's ribbon a centimetre under its lip, 0.8 mm) is still drawn a pixel of the unzoomed screen thick, 1.9 mm.
  The pass's way with a thing thinner than a pixel that moves is the renderer's.
- **As the lip lets go** the held bulge's edge (down to the lip) is at once a level surface with a stream as thick
  as the hold over the lip, 1.6 mm: a step of a pixel at the screen's scale. The plan's rule (what is drawn after an
  event is a closed form of the time since) wants the time of the letting go, which the lab does not give.
- **Its section** where it leaves is an ellipse for what is a segment of the mouth's circle, and its drawing in to
  a thread over 1.2 of its depth is a choice by eye, not a measurement (a stream from a wide lip draws in under its
  surface's tension and the way its sides leave; no source was read for it).
- **Grazing rays** through a sliver of the stream thinner than a step's least (a twentieth of its lesser radius)
  are not met: fewer than one in five hundred of rays aimed at it.
- **A lip's hold is a puddle's**, whatever the lip's shape and turn: a sharp rim pins more, and a wet lip none at
  all.
- **Over a thick rim** (the bottle's bead) the stream lies through the bead's glass, not round it: in the vessel's
  complex the stream's liquid stands where they overlap.
- **Sediment alone** (a dry powder's pour) and an upside-down vessel's stream are columns from where they leave.
- **The lip's hold is not in a script's pour** (its rate is the vessel's calibrated one), nor in the kernel's
  overflow at a brim (T-LIQ-4's).
- **A gathered pool** is the picture's: the simulation's liquid lies level (its head over the lip, the glass it
  wets, the surface that evaporates), as Stage 165's pool. Its footprint is the level's cut drawn in, an ellipse:
  on a wall lying level it is short along the wall and narrow across it alike, where a real puddle would keep
  the wall's width.
