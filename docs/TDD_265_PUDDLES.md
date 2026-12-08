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
- A puddle: a cell (`floor~N`), its centre along the bench (cm), made on first use; at most 16.
- What reaches the floor drains into the puddle under its place, or one made there; puddles that touch merge.
- Its surface to the room's air, as a vessel's mouth; its heat to the floor.
- Saved and digested; recent merges kept for the drawing.

### Puddles (the screen)
- Each puddle a flat body on the plate at its true size (`surface::pool`), its matter's colour; a merge drawn over
  0.5 s of the lab's time.

### The rivulet at a high flow
- Found by a test at flows well over a bottle's 30 mL/s; fixed.

## 2. Sources

- The puddle's thickness and rim: Stage 165's law (`lab/surface.hpp`, `docs/DATA_SOURCES.md`).
- Design numbers (`data/sources.json`): the plate's grey, the merge's 0.5 s, 16 puddles a bench.

## Open

## What was done

| Phase | Work | State |
|-------|------|-------|
| 265.1 | The floor: `STAND` a square, the plate in the optical pass; tests; pictures | |
| 265.2 | Puddles as cells: made where liquid lands, every route to the floor, merging, the room's air and heat; saved, digested; tests | |
| 265.3 | Puddles drawn; a merge drawn over 0.5 s; a person-paced test | |
| 265.4 | The rivulet's flicker at a high flow: found, fixed, tested | |
| 265.5 | Records; docs; the commit gate; play-ready; the pre-land; the user's look | |
