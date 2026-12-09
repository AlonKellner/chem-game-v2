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

### The user's first look (2026-12-08)
- "The rivulet still doesn't reach the actual floor, it stops near the bottom of the vessel": a vessel on the bench
  stands at its footprint's row, a square over the plate, and what ran down it went straight into the puddle from its
  foot. Now its foot is held up by as much as its footprint stands over the floor (`coat_end`: the rows under it, a
  square each), as over a burner: what reaches its foot gathers there and falls to the plate as drops or a stream
  (`test_puddles.cpp` 4: a beaker's foot stream drawn 200 frames, at the plate in 88).
- A coat's foot is now timed as a lip is (`Outflow::edge`): its drop leaves `RIM_DROP_S` after it began, whole or
  not, and also when nothing more comes. Before, what was less than a drop hung there for ever. Set down from over
  something, what hung at its foot runs on with the rest. Before, it was reckoned apart and kept off what later came over
  its brim, which hid a trickle: `test_over_brim.cpp`'s trickle now ends it by pouring some off, as a dish warming back to the
  room lets its expansion over still.
- "The puddle looks extremely thin ... it should use the same pooling model of liquid in a vessel": the user chose its
  true size, the pancake's shape only. A puddle is drawn as a flat slab (a stream's shape along the floor, `draws`
  endless, its noses its rim) its pool's thickness all across (water 1.7 mm, a pixel at the normal zoom), no thinner
  than 1.1 px; before, a lens as thick only at its middle.

### The user's second look (2026-12-08): the rivulet and the stream as one
- "My issue is more about the stream and the rivulet - they are not connected and continuous ... they should be
  connected at the local minimum the rivulet found ... Then it should be vertical from there. The seam between the
  rivulet and the stream should be invisible". They were two bodies: the rivulet ended at its foot, offset out from the
  glass by its thickness; the stream began at the glass's foot, a tip's round thread.
- Now, held up, the rivulet's way goes on from its foot (the lowest its outside comes to, `rivulet::down`: a flat
  base's edge, a round bottom's middle) straight down to the floor, one path (`ui_compose.cpp`). On it, one stream's
  law with `leaves` at the foot: to the foot the rivulet's section; past it a falling stream's, its area falling
  as it speeds (`a b = a0 b0 / sqrt(1 + fallen / head)`) and rounding within a couple of its widths. The law is
  continuous at `leaves`, so the seam is no seam.
- While a stream leaves the foot, the rivulet's stretch that reaches the foot is drawn on down as one body, as far
  as its first has fallen. Its speed as it leaves is what passes its section, the rivulet's own (no faster than the
  lab's fall: once the pour has stopped, what still falls keeps a fall's pace). What falls on once the rivulet has
  gone is drawn on the same line by the same law; drops hang from the same point.
- The lab lets go of a length on the wall once it has reached the foot, and with it when the stream began. The screen
  keeps when a rivulet began to run on from its foot (`Ui::Impl::runs_on`, through gaps of up to 0.1 s), so the fall is
  never drawn back up to the foot and down again. Before this, it jumped 25 px back up each time a length ended.
- The turn down at the foot has room for a whole bend: no place of the way within two bends before it. The rivulet's
  places are laid along the whole way's length, as with none left out.
- Tests: `test_puddles.cpp` 4 (one body from the wall to the plate in 180 frames of 197); `test_over_brim.cpp`'s
  hand pour (its front never back up, down to the floor), the burner's (a fall drawn 12 frames: its pour runs over
  within the command), the high-flow probe (no reversal).

### The user's third look (2026-12-08): the floor's line, and a flicker as a bottle is poured by hand
- "The floor level aligns with the bottom of the grid line, but I want it to align with the top of the grid line,
  such that the background is white directly on the floor edge." A grid line is a pixel's strip over its square's
  edge (`ui_paint.cpp` `ruled`); the plate, the bench's zero and every foot stood on the edge, under the line. Now
  each stands a line's width higher (`Ui::Impl::LINE_PX`, `stand_px()`): the plate's top is the line's top, and a
  vessel on a higher row stands on its line's top too. `test_puddles.cpp` 1 holds both to the painted grid.
- "When overflowing a beaker with a bottle the rivulet and stream flicker visually ... I think the issue might depend on
  hand pouring, where the flow changes over time." Found by a probe (`test_over_brim.cpp`, the last case, run by hand:
  `PROBE_RUN=1`, `PROBE_FROM`, `PROBE_N`, `PROBE_Y`, `PROBE_H`, `PROBE_T`, `PROBE_EVEN`, `PROBE_CSV`, `PROBE_STEPS`):
  the dilution bench's bottle poured by hand into its first beaker made 50 mL, at a person's pace, its frames drawn
  by the renderer's own frames on the CPU (`OpticsFrames`) and by the truth.
  - Only pixels at edges flicker: the bottle's stream by its lip and as it falls, the rivulet as it runs. Over 20
    frames of the pour, 93 to-and-fros (over 3 L* each way) in 42 of 4000 pixels; the truth at them moves by 1 L*.
  - **The renderer**: a body whose shape changes at every frame has its pixels' histories started again at every
    frame (`step_pixel`, keep reason 1: its shape key), no points kept; it shows its fixed estimate alone, five rays.
    Where they meet a refracting edge, a change far under a pixel turns them: 79 to 86 L* and back at the lip, 58
    to 87 at the stream's side. At even frames, a lab step each, the stream still flickers (79 in 43 pixels): a smooth
    motion alone is enough. This is filed as T-REN-4 (`docs/roadmap/ROADMAP.md`; the user: "file B for later").
  - **The scene's own wiggle**: the lab takes its steps whole (1/60 s) and the hand turns the bottle at every frame;
    at its step's liquid the bottle's surface went toward its lip between steps and back at each, by up to 0.011 cm
    (a tenth of a pixel), 20 times in 592 frames. Now what lies in each vessel is drawn at the frame's time
    (`Ui::Impl::flowing`, `drawn_item`; GAME_SPEC §12.3): once, at 0.0085 cm. `test_over_brim.cpp` holds it.
  - **The lab's flows are smooth** (measured a step at a time, the user asking whether to damp them): the beaker's
    run over its brim rises 83 to 89 mL/s with no reversal, what stands over its brim drifts 5.889 to 5.864 mL. The
    bottle's own rate zigzags by about 0.5 mL/s (0.5 %), at the beat of its steps and the frames (five steps); its
    hand's catch-up at the frame's liquid did not change it (19 reversals to 29), so it was left as it was. At 0.5 %
    it moves the stream's width by 0.05 px, far under what the renderer turns into a flicker.

### The user's fourth look (2026-12-08): a recording, and one continuous rivulet
- "The flicker is sharp and choppy, as if the stream disappears for a frame or two and reappears", with a screen
  recording of a bottle poured by hand into a small beaker past its brim. Read frame by frame (its frames timed, about
  20 a second): the rivulet and the stream under its foot are gone whole for a frame or two, and back; not an edge's
  grain. In the lab's own account (`test_over_brim.cpp`'s free-lab probe), every body was in the scene and in its
  rectangles (no pixel that bends outside one: `optics_unbeamed`, `optics_reference.cpp`, a candidate invariant). The
  cause was the lab's: what ran down a wall was a list of lengths, a new one each time the brim's rate moved past a
  tenth, each its own body at its own fixed speed, four drawn at most; and near the rate a stream leaves at, the beads'
  way and the rivulet's took turns. A length drawn, then the next in its place, then none, is a blink.
- The user: "one continuous rivulet, and let it be a direct continuation with the stream, they should not be separate
  paths, but segments/sections of the same path for liquid/droplets to reach down." Now:
  - **The way** (`rivulet::Way`, `lab/rivulet.hpp`; saved as the coat's `way`, `front`, `coming`, digested): 32 equal
    lengths, a kinematic wave on them (each passes on what its section carries by the law, `rivulet::flux`, upwind, in
    parts that keep each part's move within a length), its front tracked (it runs into the dry way at its own
    section's speed, its cell's liquid laid over what it wets). Liquid is kept to the last bit (`test_rivulet.cpp` 5),
    a steady rate runs its front at `run_speed` as one length did (44.8 cm/s at 0.5 mL/s, the law's 45.0; 81.6 and
    81.9 at 5 and 50), its section the law's all its way and its end's outflow the rate (6), and a hand's wobbling
    rate leaves it one stretch from its brim, thinning from its brim down once stopped (7).
  - **The brim's hold** (`rivulet::HOLD_S`, 0.05 s, a design number): what came over a step stands over the brim and
    goes on at `1 − e^(−t/HOLD_S)` of it, evenly through a step. Without it, a step that let twice as much over as its
    neighbours (a hand's pour lands so) sent a pulse down the way, and the path laid about the way's mean went out and
    back in two frames (`test_over_brim.cpp`'s 35 to 45 mL/s: 2 to-and-fros; with it, 0).
  - **Drawn** (`ui_compose.cpp`): one path from under the surface, over the brim, down the outside, round the foot and
    straight down; the rivulet `~coat0` the stretch of it its way holds, its 8 profile nodes the way's sections; its
    width the law's for what a length carries (`rivulet::drawn_at`; where it runs no faster than a fall lets it, the
    more section is depth, as Stage 264's at a rate), the front's length no thicker than the one behind it or the
    brim's rate's (a dry way's first step laid what came over on a ten-thousandth of it: a blot 3 cm wide for a
    frame). The path's offset the brim rate's width or the way's mean weighed by section. A raised foot's stream
    runs on down the same path; the rivulet that reaches the foot is one body with it.
  - **What falls from the foot** is placed by the speed that lands it in the lab's own time. The frame is drawn behind
    the lab's step (`ahead` about −0.013 s at 60 frames a second), and the lab lets go of a length once it has landed
    by its own time: the next one's front was drawn at its 3 ms, a jump up the fall. `Air::let_go` (saved, not
    digested: the screen's alone) keeps when the last let go had left; a length that began then goes on a stream whose
    earlier part is still in the air at the frame's time, drawn to the floor (`ItemView::Aloft::follows`).
  - **The frame's time, mended** (found by the wider run, from 265.7's contents at the frame's time): the flows a
    vessel is drawn on with were noted as the screen composed, so the stepping thread's screen, which composes once
    more as its steps begin, drew the acid bottle's evaporation a frame before the plain one did (`threaded.3`). They
    are noted as the shown lab's view is taken (`refresh`). And a flow drawn on at every frame re-keyed its body at
    every frame, a bath's evaporation too: Le Chatelier's tubes were traced again 40 frames of 40 (12 % of the
    pixels read, `rekey.2`'s bound 8 %). A change is drawn on only where it moves the surface a twentieth of a pixel
    in the frame (`Ui::Impl::SEEN_FLOW_PX`, a design number): 19 frames again, 6 %.
  - **The keys' tubing points** (`verify_keys.siphon`, from 265.1's floor): the arrows' fine point moves a quarter of a
    square from a square's middle in the screen's pixels, and the bench's centimetres moved under it (a foot 40 px and
    the line's 1 px up, 34 before), so its points went from 8.17 cm, by chance under the siphon tutorial's 8.2, to
    8.34: the higher beaker stopped at 41.3 mL, its check 40. No quarter lattice reaches near 8.2 (8.5 or 7.65). The
    user's choice of three (finer keys in a vessel; the tutorial's point moved; its check loosened): the fine point
    starts on the bench's own centimetres (`ui_a11y.cpp`, the square's middle less `LINE_PX`) and moves an eighth of a
    square a press in a vessel's hollow, where a click lays its point at the height it is. The siphon by keys lays
    8.09 cm and passes in 23 s; `test_a11y_spectra.cpp` holds the eighth on the bench's centimetres.
  - **The user's fifth look** (two recordings, 2026-12-08: "the rivulet looks perfect now - but the falling stream
    after the rivulet still disappears", the layers bench's green bottle poured into its beaker past the brim): the
    fall under the beaker's foot gone for seconds while the bottle poured on. Not the lab's: every frame it had a
    length leaving the foot. A line a frame of what the screen drew under the foot (a diagnostic run on the user's
    machine, `CHEM_PROBE_FALL`, removed since) showed the frame 0.06 to 0.15 s past the lab's last step (`ahead_s`: the
    lab behind its clock while the beaker ran over, the frames' budget spent) where 265.9 drew the stream leaving the
    foot only while the frame was within 0.05 s of it, and otherwise as a length that had stopped at that step: its last
    bit fallen past the floor in the 0.1 s since, nothing drawn. A length leaving at the lab's last step leaves still at
    the frame's time, however far that is past it, as a hand's stream does (`leaves_still`). Test:
    `test_over_brim.cpp`'s lab behind the screen's clock (frames of 1/12 s with time for one step: the frame 0.083 s
    on), the fall drawn on 208 frames of 208 where a stream leaves the foot; on 265.9's rule, 125.
  - Tests: `test_over_brim.cpp`'s new case, a hand that wobbles as it pours past a 50 mL beaker's brim on uneven
    frames: over 366 frames poured over, the rivulet never gone, never half of itself for a frame, never a second
    body, always from over its brim; the bottle's stream never gone. Changed: the dish's hand pour checks its front
    while it runs down the wall and, once at the floor, that it reaches it (its box's foot is then its widest section's
    about the path's end, which moves as the rivulet's waves arrive, not a front); the slowing-to-drips case runs two
    seconds more and asks 3 frames of its top seen running down (its drips run down the one rivulet, its top at the
    brim while they come; a tail drains in a few frames); the right-edge check leaves out the last of a tail at the foot.

## 2. Sources

- The puddle's thickness and rim: Stage 165's law (`lab/surface.hpp`, `docs/DATA_SOURCES.md`).
- The plate's long-wave emissivity, a painted steel plate's 0.93 (the Fluke 64 Max manual's paint; `docs/DATA_SOURCES.md`,
  gated in `test_measured.cpp`); its grey 0.3 a design number (`data/sources.json`).
- Design numbers in the code: the merge's 0.5 s, 16 puddles a bench, the puddle's 100 W/m²K to the plate; the way's 32
  lengths and the brim's hold, 0.05 s (`rivulet::WAY_CELLS`, `HOLD_S`).

## 3. Records

- **The spill notice** counts what is on the floor, the tray's and every puddle's: "x g spilled onto the floor".
- **pressure** (the session): the bottle's burst lands in a puddle under it, a cell more, and its steps differ after
  (1448 to its last wait's end, 1347 before). Every reading within its instrument's resolution (9 moved, the most by
  0.003 of one: the flask's 86.9729 C to 86.9732 C); re-made (`make sessions`). Every other session as it was.
  After the look's fixes, every session reproduces its record.
- **dumas** (the golden record, `verify_golden.dumas`): its boiling bath lets a drop over its brim about every 2.8 s for
  830 s, each telling two warnings ("bath ran over its brim", then "0.07 g spilled onto the floor" once it has run
  down). The puddle takes them a step apart from the tray, so one spill notice more is told near the 50th
  (682 warnings to 684), and every warning after it is one place on: their times move a drop's period, beyond the
  notice's 1 s. Every measured reading within its resolution: the most the bath's water, 765.488 g to 765.481 g (0.72 of
  0.01 g). A behaviour change by the rule: re-recorded only on the user's approval.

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
- **A boiling-over bath tells two warnings a drop** (Stage 264's notices: a wall dry between drops is a new run over the
  brim, and the floor's 0.01 g more once nothing runs). Dumas's tells 684. One warning for as long as a vessel keeps
  running over, in runs or drops, would be the better rule; the notices' design is the lab's, not this stage's.
- **A moving edge flickers** (the user's third look): the renderer's, T-REN-4. A hand's pour, a running rivulet and
  a falling stream change their shape at every frame, and their edges show five rays' estimate, which swings by up
  to 40 L* where the truth moves by 1.
- **`optics_unbeamed`** (`optics_reference.cpp`): the pixels that bend and stand in no rectangle, which the GPU's pass
  would leave unlit. Never one in the probes; a candidate for the invariants (§18), not made one here.
- **A raised foot's box.** A test reads a body's box, which holds its widest section about its path's end: under a
  raised foot it moves as the rivulet's waves reach its foot. A test of where a body ends along its path would want
  the scene to show its `tubing_to`.
- **A hand's pour zigzags by 0.5 %** at the beat of the lab's steps and the frames (its tilt is the frame's for every
  step the frame runs). Too small to be seen; a tilt for each step's own time would end it.

## What was done

| Phase | Work | State |
|-------|------|-------|
| 265.1 | The floor: `STAND` a square, the plate in the optical pass; tests; pictures | Done (c1809290; `kept.3`, `lean.1` leave the plate out of their re-colouring, `optics.11` counts it) |
| 265.2 | Puddles as cells: made where liquid lands, every route to the floor, merging, heat to the plate (no evaporation: Open); saved, digested; tests | Done: `test_puddles.cpp` 1-2; the spill notice is the floor's |
| 265.3 | Puddles drawn; a merge drawn over 0.5 s; a person-paced test | Done: `test_puddles.cpp` 3 (28 frames going over, none back) |
| 265.4 | The rivulet's flicker at a high flow: found, fixed, tested | Done: the pourer at the frame's time; `test_over_brim.cpp` 12 |
| 265.5 | The user's first look: the rivulet falls from a foot over the floor; a foot's drop timed; the puddle a flat pancake | Done (e11e94a4; `test_puddles.cpp` 4, `test_over_brim.cpp`'s trickle) |
| 265.6 | The user's second look: the rivulet and its fall one body from the foot, straight down, no seam | Done (7050203c) |
| 265.7 | The user's third look: the floor on its line's top; the hand-poured bottle's flicker found (the renderer's, T-REN-4 filed), what lies in a vessel drawn at the frame's time | Done (780d40a2 the floor; `test_puddles.cpp` 1, `test_over_brim.cpp`'s frame's time) |
| 265.8 | Records (dumas's warnings: the user's approval) | Done (5e3963e4) |
| 265.9 | The user's fourth look (the recording): one continuous rivulet, one path with the stream under it; the brim's hold; a foot's fall at the frame's time | Built: `test_rivulet.cpp` 5-7, `test_over_brim.cpp`'s wobbling hand |
| 265.10 | Records after 265.9 (none moved: `verify_golden`, `verify_keys`, the sessions on the runners); the siphon's keys (the user's choice: an eighth in a vessel) | Done (685e452a) |
| 265.11 | The user's fifth look: the fall under the foot gone while the lab ran behind its clock; found by a diagnostic on the user's machine, mended, tested | Done (06be17d1; `test_over_brim.cpp`'s lab behind the screen's clock) |
| 265.12 | The commit gate; play-ready; the user's look; main merged (Stage 321's records taken whole, dumas's made again on the merged build) | Done: signed off by the user, 2026-12-09 |
