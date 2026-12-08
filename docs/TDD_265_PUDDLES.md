# Stage 265: the floor and its puddles (T-LIQ-4, part 2)

GAME_SPEC §11 The floor and its puddles; the roadmap's T-LIQ-4 (R-LIQ-4, R-LIQ-8). Asked for by the user (2026-12-08),
after Stage 264's sign-off ("the rivulet does not fall below the vessel after it reaches the bottom, and liquid is not
visually reaching the tray"; "the rivulet can still flicker, especially when the incoming flow is high"):

- "The puddles should appear at lab 'floor', which should be slightly above the bottom of the screen, let's say one
  grid square above it. Items may not be placed below that point, it's the lowest point of the lab. The floor itself
  should be a solid thing, for example a gray metal plate, or whatever appearance which would be expected from a lab
  bench. It should be distinct from the walls, that's certain."
- The plate's top exactly one square up (the user's choice: every item drawn 3 px higher).
- "Perhaps we should treat puddles as if they are some kind of layers or cells or vessels of their own ... They
  should still merge upon contact and follow the other rules."
- "Merging puddles should animate smoothly ... the puddles should immediately merge as a cell, but the merger should
  animate them from two separate puddle shapes into one puddle shapes, interpolating their colors to reach the
  expected merged color."
- Include the rivulet's flicker at a high flow.

## 1. What changes

### The floor (the screen)
- `STAND` (the room under a footprint's foot, a screen constant) from 34 to 40 layout units: a square at half scale.
  Every item is drawn 3 px higher; no lab digest moves.
- A plate across the bench's bottom row, an opaque body of the optical pass (its own grey, unruled), drawn over the
  wall's grid there.

### Puddles (the lab)
- A puddle: a cell (`floor~N`, `lab_puddles.cpp`), its centre along the bench (cm), made on first use; at most 16
  (`PUDDLES_MOST`: past them, what lands joins the nearest). A free one (emptied, or merged into another) is used again.
- What reaches the floor drains into the puddle whose round holds its place, or one made there:
  - a coat's foot on the bench (`coat_end`: the vessel's centre and its foot's outer radius);
  - liquid in the air whose target is gone (`air_lands`: under the item, or the bench's middle);
  - a burst vessel's contents (`lab_step.cpp`: under it);
  - what reaches the tray by any other route: moved, whole, to a puddle at the bench's middle each step.
- Two whose rounds overlap along the bench (|Δx| ≤ r₁ + r₂) are one at once: all of the less into the more (one
  `transfer`, its energy with it), at the centre their volumes weigh to; again until none touch. A small arrival just
  outside a puddle's round merges at the next step, and the puddle's centre walks toward where it is fed.
- Its shape: `surface::pool` of its liquid at its temperature (water: 1.7 mm thick); a liquid that wets wholly lies
  `PUDDLE_LEAST_CM` (0.1 mm) thick.
- Its heat to the plate under it (the room's): 100 W/m²K over its area (`PUDDLE_W_M2K`, a design number: a still
  liquid's free convection to a metal plate, the order of a few hundred).
- Saved and digested (`puddles`); each merge of the last 0.5 s saved, not digested (`merges`: where each was, what it
  held and what it was made of), for the drawing.

### Puddles (the screen)
- Each puddle a flat body on the plate at its true size (`surface::pool`), its matter's colour; a merge drawn over
  0.5 s of the lab's time.

### The rivulet at a high flow
- Looked for with a 250 mL beaker poured by hand into the 50 mL dish (35 to 45 mL/s), every frame's boxes: the rivulet,
  the hand's stream, the dish, the pourer. At even 60 frames a second nothing went to and fro (the rivulet's way, width
  and top at most 0.34, 0.59 and 0.26 px a frame, one length drawn throughout).
- Found on a fast screen's uneven frames (144 a second, every third 1.75 times the others): the hand's stream and the
  pourer's own place went to and fro by 0.1 to 0.2 px every step. A vessel poured by hand is drawn at the frame's turn
  (the hand's, every frame) against its cell's volume at the lab's last step: its head over the lip rose a frame at a
  time (0.8273, 0.8330, 0.8429 cm) and fell back as the step drained it (0.8372), its rate with it (40.1, 40.7, 41.6,
  41.1 mL/s). The more it pours, the more a step drains, the larger the tooth: "especially when the incoming flow is
  high". At 60 frames a second on the steps, a frame met each step and no tooth showed.
- Fixed: the lab gives a vessel poured by hand its head's and its rate's change a mL poured (`ItemView::head_cm_ml`,
  `pours_ml_s_ml`: `by_hand` a step's run on, `less_ml`); the screen draws its stream and places it at the frame's time,
  less what has run since the step (`Ui::Impl::head_now`, `pours_now`, by `ahead_s`, the frame's lead over the step).
  The same probe: nothing to and fro in 548 frames (before: some thirty).

## 2. Sources

- The puddle's thickness and rim: Stage 165's law (`lab/surface.hpp`, `docs/DATA_SOURCES.md`).
- The plate's long-wave emissivity, a painted steel plate's 0.93 (the Fluke 64 Max manual's paint; `docs/DATA_SOURCES.md`,
  gated in `test_measured.cpp`); its grey 0.3 a design number (`data/sources.json`).
- Design numbers in the code: the merge's 0.5 s, 16 puddles a bench, the puddle's 100 W/m²K to the plate.

## 3. Records

- **The spill notice** counts what is on the floor, the tray's and every puddle's: "x g spilled onto the floor".
- **pressure** (the session): the bottle's burst lands in a puddle under it, a cell more, and its steps differ after
  (1448 to its last wait's end, 1347 before). Every reading within its instrument's resolution (9 moved, the most by
  0.003 of one: the flask's 86.9729 C to 86.9732 C); re-made (`make sessions`). Every other session as it was.

## Open

- **A puddle does not evaporate.** It was meant to meet the room's air as a vessel's mouth does, but a mouth's
  exchange is an edge between two cells of fixed volume. A puddle's cell is elastic (it is as large as what it
  holds), so an exchange edge to the room would draw the room's air into it without bound. A puddle keeps its
  heat's edge to the plate and nothing to the air. Its evaporation wants a rate of its own, a sessile drop's law
  (Hu and Larson 2002: J = πRDΔc(0.27θ² + 1.30)) as a `transfer` from the puddle to the room at that rate, a later stage.
- **The plate wets as dry glass does.** A puddle's contact angle is its liquid's on dry glass (Stage 165's), a design
  choice: a painted steel plate's own angles are not in the data.
- **Merges in a row.** A coat's foot just outside a puddle's round makes a small puddle that merges at the next step,
  until the puddle's centre has walked under the foot; each is a merge drawn (a small blob sliding in). Physical
  enough, but many at a high flow; 265.3 judges how it looks.

## What was done

| Phase | Work | State |
|-------|------|-------|
| 265.1 | The floor: `STAND` a square, the plate in the optical pass; tests; pictures | Done (c1809290; `kept.3`, `lean.1` leave the plate out of their re-colouring, `optics.11` counts it) |
| 265.2 | Puddles as cells: made where liquid lands, every route to the floor, merging, heat to the plate (no evaporation: Open); saved, digested; tests | Done: `test_puddles.cpp` 1-2; the spill notice is the floor's |
| 265.3 | Puddles drawn; a merge drawn over 0.5 s; a person-paced test | Done: `test_puddles.cpp` 3 (28 frames going over, none back) |
| 265.4 | The rivulet's flicker at a high flow: found, fixed, tested | Done: the pourer at the frame's time; `test_over_brim.cpp` 12 |
| 265.5 | Records; docs; the commit gate; play-ready; the pre-land; the user's look | |
