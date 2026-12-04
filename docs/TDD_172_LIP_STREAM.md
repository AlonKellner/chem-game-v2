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
| 172.9 | The stream one body with its vessel's liquid: a swept section, thin and as deep as the wet lip where it leaves, drawn into a thread as it falls; a member of the pouring vessel's complex, begun under its surface | open |
| 172.10 | A small amount in a turned vessel gathers where the glass is lowest (a pool on any glass), and is seen to the last of it | open |
| 172.11 | The GPU: O4 and the pour's cost again | open |
| 172.12 | Docs; the commit gate and the pre-land; the user's second look | open |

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

## What it does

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

- **One thickness all round the shoulder**, and a round stream from the lip on: a real one is a sheet as wide as
  the wet lip that draws into a thread. Where the shoulder ends its column begins a little thinner (a step under a
  pixel at 1x).
- **A lip's hold is a puddle's**, whatever the lip's shape and turn: a sharp rim pins more (an edge holds the
  contact line until the liquid's angle is met on its far face), and a wet lip none at all. The lip is dry the
  moment nothing stands over it: no drop hangs (T-LIQ-3's).
- **The shoulder's start** is inside the mouth, at the lip as it is turned; with a thick rim (the bottle's bead)
  the stream is drawn through the bead's glass, not round it.
- **A pour that begins** jumps the vessel by its shoulder's reach as the lip lets go (twice the hold: 3 mm).
- **Sediment alone** (a dry powder's pour) and an upside-down vessel's stream have no shoulder: a column from
  where they leave.
- **The lip's hold is not in a script's pour** (its rate is the vessel's calibrated one), nor in the kernel's
  overflow at a brim (T-LIQ-4's).
