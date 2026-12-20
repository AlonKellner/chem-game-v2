# Roadmap

**Stage:** 141 (2026-12-02).

The proposed stages that meet `REQUIREMENTS.md`, grouped into tracks.

- **Each line is a candidate stage.** A stage number is given only when the stage is taken, and confirmed with the
  peer sessions, as the stage workflow says (`CLAUDE.md`).
- **Labels are stable:** T-GPU-2 and so on. A stage that takes one names it, so this file can mark it done.
- **Sizes are rough:**
  - S: a bench or a data stage, days of work;
  - M: one core or screen mechanism;
  - L: a kernel change, or several mechanisms.
- **Nothing here is approved.** The user approves each stage's scope when it is taken.
- **The community pivot (2026-12-06, Stage 231).** The class direction is retired: its built parts were removed in
  Stage 231, its unbuilt tracks dropped (T-TEACH-1, T-TEACH-2, T-EXP-7). Their rows stay, marked, so their labels
  keep meaning what they meant. The community's tracks (T-COM) are below and in `COMMUNITY.md`.

## 1. Milestones

| Milestone | What it means | Tracks it needs |
|---|---|---|
| **M1: the first year complete** | Every canon experiment and the additions the user keeps, played in three modes | T-Y1, Stages 110/139/140 (chem-game-v2-8d), T-ORG-1, T-ORG-4 and T-ORG-5 (for 53) |
| **M2: a community sandbox** (was "ready for a professor", rewritten 2026-12-06) | Levels as challenges, authored and shared as packs; replays loaded, navigated and compared side by side; settings; GPU tiers that reach any machine; the knobs and theory view; the tools | T-COM, T-ED, T-EXP, T-KNOB, T-GPU-1 to T-GPU-3, T-TOOL-1 and T-TOOL-2, T-COM-A11Y and T-COM-DEPLOY |
| **M3: analytical and physical** | The year-2 analytical and year-3 physical courses' common labs | T-AP |
| **M4: organic, biochemistry, polymers** | The year-2 organic and year-3 biochemistry and polymer courses' common labs | T-ORG |

M1 and M2 can run side by side: their tracks barely touch.

**The redesign (Stage 146, `REDESIGN.md`) runs under all four.** A stage that touches the kernel stands on a redesign
stage (the user's rule, 2026-12-02): its Needs column names it. So M1's last experiments (53, 31, osmosis) and M2's
knobs come after T-CORE-6 and T-CORE-8. Every other stage keeps this file's order.

## 2. Tracks

### T-Y1: the first year (`EXPERIMENTS_FIRST_YEAR.md`)

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-Y1-1 | Bench-only, batch A: 1 (density, glassware), 10 (sulfate by BaSO₄), 24 (hydration's heat in `solution_heat`, and Hess by MgO), 32 (boiling-point elevation), 45 (ΔS in `solubility`) | S | — (T-TOOL-1 improves 1) | R-Y1-1, R-Y1-2 |
| T-Y1-2 | Bench-only, batch B: Job's method, a metal unknown, the hand warmer, nucleation and soda, Henry's law against pressure | S | — | R-Y1-2 |
| T-Y1-3 | **The membrane:** osmosis, reverse osmosis, dialysis; sucrose as a neutral solute | M | T-CORE-8 (a kind of link); T-CORE-6 for water's potential | R-Y1-2 |
| T-Y1-4 | Graham's law: HCl gas, diffusion along a tube, a Knudsen conductance | M | T-CORE-8 (a kind of link) | R-Y1-1 (31) |
| T-Y1-5 | Scattering by fine particles: the vanishing cross (41), a cloud by expansion | M (renderer) | the renderer session | R-Y1-1 (41), R-Y1-2 |
| T-Y1-6 | Chemistry data: the groups (Br₂, Cl₂, the alkaline earths), KClO₃ with MnO₂ | S–M | — | R-Y1-2 |
| T-Y1-7 | A Co(III) complex: synthesis, isomers, spectrum, aquation | M | T-ORG-1 (its isomers) | R-Y1-2, R-Y2-INORG |
| T-Y1-8 | Vanadium's oxidation states; ion exchange | M | T-CORE-5 and T-CORE-6 for the resin (a surface's sites as a phase) | R-Y1-2 |
| T-Y1-9 | Alum's and the ammine salt's analyses (51). Stage 138 (`docs/TDD_138_ALUM_AMMINE_ANALYSES.md`) | S | — | R-Y1-1 |
| T-Y1-10 | On Stages 110/139/140: an ISE, a fuel cell, corrosion | M | Stage 110 | R-Y1-2 |

48 landed as Stage 110; 49 is **in progress** as Stage 139, with Stage 140 after it (chem-game-v2-8d). 51's analyses landed as Stage 138. 53 comes with T-ORG-4 and T-ORG-5.

### T-GPU: the quality knob (`GPU_QUALITY.md`)

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-GPU-1 | **OFF:** probes and instruments decoupled from `compose()`; a flat painter over the body list; instrument screens drawn flat; the no-compute paths start at OFF. **Stage 244: done** (`ui_flat.cpp`, `Ui::set_flat`; the host flat while its pass is not ready; the OpenGL fallback) | M | — | R-GPU-2, R-GPU-3, R-TEACH-7 |
| T-GPU-2 | **Tiers at 1080p:** one quality block read by the GPU and the truth; the ray budget as a setter; the LEAN variant; LOW to ULTRA; deferred inner reflections while moving; calibration and a governor; O4 per tier | L | T-GPU-1 (T-REN-1 first, where the renderer's session takes it: the quality block is a part of the scene's description) | R-GPU-1, R-GPU-5, R-GPU-6 |
| T-GPU-3 | Render scale: the 1080p constants re-plumbed through the view transform; a spatial upscaler | M | T-GPU-2 | R-GPU-1, R-GPU-4 |
| T-GPU-4 | The re-key throttle: Le Chatelier's steaming bath below HIGH. **Stage 187: the frame's ray budget held to what a frame costs (`lab::Governor`, O34); the bath settled 13 ms, seen close 181 → 64 ms, a restart 90 → 23 (Stage 171 had taken the re-keying, 34 → 13 ms). Stage 201 (`docs/TDD_201_LEAN_PASS.md`): a render scale studied and not built (41% of the close-up's pixels fillable unseen); the wall kept under a beam (O35) and a lean pass with the full pass packed (O36): settled 11.6 → 7.0, a restart 48 → 30, the close-up at the floor's budget 52 → 13. Stage 216 (`docs/TDD_216_GOVERNOR_WINDOW.md`): the governor counts misses over ten frames, and the close-up's alternating frames are lowered to the floor within 16 frames. Stage 221 (`docs/TDD_221_CLOSE_UP_COST.md`): the close-up's full pass was its slowest pixels' batches run serially on a lane; a kept beam's band parts read apart, a thread a part (O37): settled 57 → 7.4 + 10.9 ms (the frame 69 → 37). Stage 248 (`docs/TDD_248_PARTED_ROWS.md`): a parted beam keeps the rows its rays pass (O12): a re-key traces 8,000 pixels, not 25,600; the re-keyed frames 62.5 → 55.9 ms. Stage 253 (`docs/TDD_253_REKEYED_FRAMES.md`): a re-keyed frame's full pass, 35 ms, is some 6 of tracing and 15 to 30 of the fixed estimate; the step split, an unread skip and rows kept body by body measured and not kept; a cabinet picture no longer re-traces every kept beam. Stage 293 (`docs/TDD_293_GOVERNOR_CPU.md`): where a frame's CPU's part is over the target, the frame is held to that part (the stood tubes seen close, their scene composed in 10 ms, had kept the ceiling at 60 to 100 ms a frame); misses no cut answers try a judged raise. Stage 303 (`docs/TDD_303_GOVERNOR_FALL.md`): a cut whose frames came down to their CPU's part is tried again at once; the room's view at rest back at the ceiling by frame 12, not 30 to 46. Stage 304 (`docs/TDD_304_TUBES_FITTED.md`): the tubes play's close-up, 85 ms since Stage 290, is a closer view (every play opens fitted), not a slower pass: at the views it played before, its frames are as they were. Left: the parts pass, some 11 ms on every frame of the close-up** | M | T-GPU-2 | R-GPU-5 |
| T-GPU-5 | The CPU frame: the 6.9 ms settled floor and the 10 ms pour. **Stage 311 (`docs/TDD_311_CENSUS.md`, `make census`): every experiment played by a person on the GPU, governed: 34 % of 785,302 frames over 8.33 ms, 21 of 74 experiments within 9.17 for 90 % of theirs; the scene composed is 3.1 ms a frame, 4 to 12 in eight experiments where the CPU alone is over; elsewhere the frames over are GPU work the rays' budget does not reach (fizz: the full pass 6.5 ms over 4,161 pixels at a quarter of the rays). Next: Stage 312, the scene composed only where something changed**; **Stage 312 (`docs/TDD_312_COMPOSED_ONCE.md`, `make compose-study`): composing made again what had not changed (a liquid's shape for every vessel every frame, every body's rows hashed, the colour reader's 401 rays a frame): kept and replayed to the bit, the eight CPU-bound experiments' composing 5.1-8.4 ms a frame → 0.85-2.0. Their census on the GPU: frames over 8.33 ms 67 → 46 %, none with the CPU alone over (from 33 %). Next: the GPU's fixed work split by pass (TDD 311 §5 (2))**; **Stage 347 (`docs/TDD_347_GPU_FIXED_WORK.md`, `chem_tool study retrace`): a waiting frame's time is in the parts pass and the full pass; four things traced again that were not the picture's own change (a heap's height undrawn, bodies sharing an id, a clear vessel's reflection taking every row, a plunger's creep): seed's frames over 41 → 16 %, charles' 57 → 52 %. What is left is the picture's own (a level, a sediment moving by its grain) and corrections at a change of colour (thermometer, dumas): a budget of beams traced again a frame proposed, the user's call**; **Stage 377 (`docs/TDD_377_SAME_RAYS_KEPT.md`): thermometer's corrections were histories started again by beams traced again whose rays came out as they were (its column creeping): those keep their histories now (where the estimate and its corrections say so too); thermometer's waiting passes 18.96 → 16.85 ms ungoverned, all in the corrections pass; fizz's acting frames 8.9 → 7.95 ms; a player's other frames held by the governor, not told apart (next: one pixel's corrections spread)**; **Stage 559 (`docs/TDD_559_REFRESHES_MISSED.md`): counted with a 120 Hz display waited for, the 84 experiments play at 119.5 frames a second on the mean, 80 at 118 or more; a scene composed for less. Open: the rays' budget and the level of detail held together.** | M | a profile first (`REDESIGN.md` §4: a view, a draw list and a scene made again only where something changed are the likely remedy) | R-GPU-5 |
| T-GPU-6 | MAX calibrated on a 4090 or 5090-class GPU | S | T-GPU-3; hardware | R-GPU-4 |

### T-REN-LEAN: the optical pass made lean (approved 2026-12-06)

The per-pixel source is 8,001 lines compiled ten times for the GPU; a first compile is minutes and nothing held its
size, its compile or its frame. Measure first, then one change at a time, each saying whether it moves bits and held
to it (`make pass-ab`). Stage 221 found the zoomed bath's 57 ms to be a few pixels' serial correction rays, not the
size of the code, and keeps that fix: what these stages are sure to bring is the compile and the source's size; what
they bring a frame is to be shown by T-REN-LEAN-0.

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-REN-LEAN-0 | The pass measured. **Stage 242 (landed)**: its digest and two commits held to each other, a ratchet on its size and call sites, what the size is made of, a pixel begun as a GPU's invocation begins, the CPU's instructions a mark. **Stage 247**: where the time goes on the CPU by the source's functions (`make pass-cpu-profile`), the fresh globals under their conditions. **Stage 252**: what of the source the study's plays run (`make pass-coverage`), five plays added (95.3 % of the lines the frames reach). **Stage 259**: every pass compiled off the GPU at every gate (ctest `shader_compiles`), each pass's size as its device meets it held (`make shader-profile`), each pass's cold compile on the device (`make compile-cost`: 4 to 5 minutes for the thirteen, two passes 85 % of it, most of that the corrections' tracing the full passes carry for themselves; the modules of T-REN-LEAN-1 bring no compile time). **Stage 272**: each pass's milliseconds on the GPU by a play's mark, a base's or a stubbed source's turn about (`make pass-times`): code no frame reaches costs a frame nothing (the screen's pass at under half its size, the same milliseconds), tracing is 55 to 90 % of a heavy mark's passes, the bench's unwaited frames are the CPU's (pour and rest at 19 ms are the lab's own frame), and the pass binds a player's frame with bodies close together, a scene settling and a restart. Still to do: the work per function counted; O4 with a record | M | Stage 221's diagnostics | R-GPU-5 |
| T-REN-LEAN-1 | The source in modules, each pass compiling what it uses (T-REN-2's "the shader in modules"); the same bits | M | LEAN-0; Stages 221 and 233 landed | R-GPU-5 |
| T-REN-LEAN-2 | One copy of each large body, by the inlined-copies table; each merge timed before it is kept | L | LEAN-1 | R-GPU-5 |
| T-REN-LEAN-3 | A pixel's state made small: the beam, the ray's record, the kept record's copies; the same bits | M | LEAN-1 | R-GPU-5 |
| T-REN-LEAN-4 | Work done once a pixel, not once a wavelength; one "what a body does at a wavelength"; the same picture. **Stage 287** (its first part, the same bits): a layer's place found once for the bands read there (the CPU's work 0.963 of what it was; the room's view's frames 8 to 14 % shorter on the GPU, the heavy marks as they were: a part read apart is one band), and a parts' list given room for what a frame asks (the stood tubes close 126 ms to 73). **Stage 295** (findings only, L4 complete): a pixel's path once a frame would save at most 0.1 ms of the tubes close's 48 (its path found twice per part, measured on the GPU); one formula for a flat pixel's layer and a traced ray's body is the same bits and work but compiles slightly larger; neither built. What is left of a heavy frame is its rays (class C: the user's to open) | L | LEAN-2 | R-GPU-5 |
| T-REN-LEAN-5 | The passes and their builds decided again by what they cost | S | LEAN-2, LEAN-3 | R-GPU-5 |

### T-REN-ZOOM: the pass's cost made independent of how close the view is (approved 2026-12-14)

Zooming into a vessel drops the frame rate (Le Chatelier's tubes at 6x: 60 ms a frame ungoverned against 11.5 at the
fit) and leaves the picture grainy. Stage 465 measured why (`docs/TDD_465_ZOOM_MEASURED.md`): the work follows the
vessels' area on the screen, because every cache is keyed by the screen's pixel, every refracting pixel asks its
corrections whether its rays part or not, and a changing vessel is coloured again whole at every step of the lab;
the rays' budget reaches the corrections alone. The user (2026-12-14): limits on what a ray may do are judged by how
the picture looks on its own, not against the truth; those that gain are shown, and the user chooses the trade.

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-REN-ZOOM-1 | The zoom measured, and what limits on a ray would spare. **Stage 465**: two plays that zoom, the frames a view takes to settle, seven limits on a ray (the one-way pixels' asks among them) as a study's knobs (off unless asked), each timed on the GPU and its pictures set beside today's (`build/limits/index.html`) for the user's choice; a lattice by the rays' geometry studied and found wanting where the frame is worst. The user's choice (2026-12-14): five limits are the GPU's default (no branch inside a vessel, one wavelength, no ray turned back, four meetings, no corrections for one-way pixels), the inner vessels drawn flat refused; `make run FULL=1` the picture with none | M | — | R-GPU-5 |
| T-REN-ZOOM-2 | The limits lifted while the frame holds (the user's ask, 2026-12-14; TDD 465 §11). **Stage 484** (`docs/TDD_484_LIMITS_BY_THE_FRAME.md`): the five limits a frame's values (bits of the passes' parameters), one compiled pass for every level; `lab::Detail` beside the rays' governor lifts them by trial, in the order of what lifting shows for what it costs (the meetings, the branch, the wavelengths, the one-way pixels' corrections), as far as nothing is known against after half a second of kept frames, and brings them back by what missed frames missed by, a failed lift tried ever more rarely under its load (O40); a lift's pixels traced again by a tag in their key, a lowering's kept | L | ZOOM-1 | R-GPU-5, R-GPU-1 |
| T-REN-ZOOM-3 | A frame's work under one budget. **Stage 495** (`docs/TDD_495_WORK_UNDER_ONE_BUDGET.md`): measured pass by pass, a close view's frame is its changing pixels coloured again at each step of the lab and its waiting pixels stepped to no end; an idle step is not taken (the same frames, O41), a changed pixel is coloured on its tile's turn at the stride the rays' budget sets (eight frames at most, O42), and the corrections' budget is less by the colouring's part: the governor's one number reaches all of it. The tubes in their bath held at 6x: 12.3 ms a governed frame from 20.2. (The one-way pixels' asks are Stage 484's last level, none at level 0: no audit by tiles is built.) | L | ZOOM-1 | R-GPU-5 |
| T-REN-ZOOM-4 | Keys that do not follow the zoom. **Stage 496** (`docs/TDD_496_DRAWN_UNTIL_SEEN.md`): what a vessel holds is drawn as it was last drawn until it has moved visibly from that, its colours by a 200th of the light's cube root, its liquid's surface by a 16th of a pixel (O43), the screen's scene alone: the tubes in their bath at 6x colour a sixth of the pixels again. (A grain in the vessel's own units is not built: the limit that matters is the eye's, and held against what is drawn it needs no grid.) | M | ZOOM-1 | R-GPU-5 |
| T-REN-ZOOM-5 | A view come to rest. **Stage 511** (`docs/TDD_511_ARRIVALS_IN_TURNS.md`): an arrival's pixels are traced in turns, a pixel has one kept record by its tile of the screen (O44), and the rays' budget is neither raised by frames that did not ask for it nor judged by a view still arriving: the tubes in their bath arrive at 6x at 9.3 ms a frame from 19.2 and are held there at 8.2 from 10.2. (The store of beams in the vessel's own frame is not built: measured, it would spare one frame of an arrival.) | L | ZOOM-3 | R-GPU-5 |
| T-REN-ZOOM-6 | A one-way beam's colour by a table of its liquid against its chord (since Stage 496 the colouring is a millisecond at every view: only if it grows again) | M | ZOOM-5 | R-GPU-5 |
| T-REN-ZOOM-7 | Render scale with an upscaler (T-GPU-3), only if marks are still over 8.33 ms | M | ZOOM-3 to 6 | R-GPU-1, R-GPU-5 |
| T-REN-ZOOM-8 | The black and coloured pixels of a view seen close. **Stage 517** (`docs/TDD_517_FALSE_LIGHT.md`): not noise but two faults of arithmetic, a strip of the wall far off the screen read as a difference of large numbers, and a kept beam's place in the pool carried as a float; both mended, and no settled pixel shows less than no light (O45), on the GPU too. Two more of the kind: a view at rest was mostly not told of a lift of its rays' limits, and in some runs the infrared view kept the visible's rays. The row's plan, a first correction shown for what it weighs, is not needed: measured, they are nearer the truth than the estimate alone | M | ZOOM-5 | R-GPU-5, R-GPU-1 |
| T-REN-ZOOM-9 | The lone slow frames of a close view. **Stage 534** (`docs/TDD_534_LONE_SLOW_FRAMES.md`): where what a vessel holds is drawn anew after a quiet second, the frame's own changed pixels are counted and those past the budget's room wait (O42): 12 to 14 ms at 6x from 25; and the pool of kept beams, grown by a copy at each closer view, is made whole at once: an arrival's first frame 13 to 15 ms at 6x from 33 to 35, 10 at 3.8x from 25 | M | ZOOM-5 | R-GPU-5 |
| T-REN-ZOOM-10 | A lift of the rays' limits taken up in turns and judged once settled. **Stage 521** (`docs/TDD_521_LIFTS_IN_TURNS.md`): a lift goes tile by tile at a pace its frames bear, its level judged when its corrections are in or where the rays' budget has no answer; a level is kept where the target is kept on the mean, and a closer view starts at level 0. Le Chatelier's tubes stand at level 2 at the fit and 1 to 2 at 1.6x and 2.4x, within the target, from 0 | M | ZOOM-5, ZOOM-8 | R-GPU-5, R-GPU-1 |
| T-REN-ZOOM-11 | Every experiment seen close. **Stage 537** (`docs/TDD_537_SEEN_CLOSE.md`): a census of 80 experiments at 2.4x and 6x (`make census CLOSE=1`), and what the worst shared mended: a column's colour no longer counted in how its rays bend, an even part drawn as one band, an index held until seen, moved pixels traced in turns. Held at 6x the divider 33 ms to 12, the boiling point 22 to 10, the density column 8.5 to 4.5; the hot baths stay at 11 to 15, their worst frames halved | M | ZOOM-5 | R-GPU-5 |
| T-REN-ZOOM-12 | A close view at rest. **Stage 550** (`docs/TDD_550_A_CLOSE_VIEW_AT_REST.md`): each square of the screen says when anything seen there has changed (O46), and the screen's, the corners' and the lean pass leave alone a tile where nothing has; the air's shimmer is drawn only where the wall has an edge to move. A frame takes 0.3 to 0.9 ms less at the fit, 0.5 to 3 less at 6x. What changes at every step (the hot baths, what fizzes or boils) is left: 22 to 27 ms ungoverned, 10 to 12 governed | M | ZOOM-11 | R-GPU-5 |
| T-REN-ZOOM-13 | A close view of what changes at every step. **Stage 553** (`docs/TDD_553_A_LEVEL_THAT_MOVES.md`): a level that moves colours again only the pixels whose rays cross the rows it moved over (O48), and a glow, the steam's end and a column's runs are drawn as they were until they move visibly (O43). Ungoverned at 6x fizz 25 ms to 18, charles 21 to 10, mountain 24 to 19, the divider 25 to 20; at 2.4x fizz 17 to 11, mountain 14 to 7. The mixtures stay at 26 at 6x | M | ZOOM-12 | R-GPU-5 |
| T-REN-ZOOM-14 | The slow single frames of a close view. **Stage 564** (`docs/TDD_564_SLIGHT_MOVES.md`): a liquid's index is held apart from its colour, and a move of it under a pixel is taken up by the screen's tiles in turns (O49). Governed at 6x the divider 12 ms to 7.4, its worst frame 21 to 9; fizz's worst 29 to 16, charles's 17 to 14. Open: freezing_point at 13.9 ms (its ice's shape), the mixtures' worst frames | M | ZOOM-13 | R-GPU-5 |
| T-REN-ZOOM-15 | A close view of what freezes. **Stage 568** (`docs/TDD_568_WHERE_THE_ICE_FORMS.md`): what a liquid holds up by height is drawn on rows that stay, and a pixel is coloured again only where the body it reads was drawn anew; a vortex that creeps has its rays traced by halves of a pixel; a pixel whose rays part goes on as any other. And the coats Stage 441 draws on cold glass: their texture read once a pixel, a frost drawn anew by the light through it. Governed at 6x freezing_point 38 ms to 14.7, the mountain 19.7 to 8.1, boiling_point 17.9 to 8.2, fizz 11.6 to 8.5, charles 11 to 7.4. Open: freezing_point at 14.7, the mixtures at 11.6 | M | ZOOM-14 | R-GPU-5 |
| T-REN-ZOOM-16 | The slow frames left at 6x. **Stage 573** (`docs/TDD_573_SLOW_FRAMES_LEFT.md`), findings: each slow view's cause by pass and by what moves. The freezing mixture's 15 ms is its bath's own work, its vortex and its tubes' ice fronts creeping a pixel every 5 to 7 frames under some 200,000 pixels; longer turns (speckled), a whole-pixel hold (14.6 ms) and a slurry that turns less (16.6 ms) tried and dropped. Open: a record of the bodies a beam met (15 to 25 %), fizz's bubbles in the screen pass, the slurry as physics | M | ZOOM-15 | R-GPU-5 |
| T-REN-ZOOM-17 | Fizz seen close. **Stage 590** (`docs/TDD_590_FIZZ_CLOSE.md`), findings: fizz's slow frames at 6x are its flask coloured again at each step (its blue deepening), not its bubbles (a seventh of a frame). A lattice of ratios (strips coloured from their beams, the pixels between taking their change) halved the step's colouring and held to the beams, but gained a player's frames nothing beyond the spread (held 6x 8.92 ms against 8.75): built and dropped. Open: the lean pass's 7 to 10 ms a governed frame after a step | M | ZOOM-16 | R-GPU-5 |
| T-REN-ZOOM-19 | Fizz's second colour by ratio. **Stage 622** (`docs/TDD_622_SECOND_COLOUR_BY_RATIO.md`): a changed pixel's second colour (its bubbles left out) taken from its first's change where its colour alone changed, read exactly once its changes, counted by how far its colour moved, reach 16 (O51: within 1 on the eye metric). Governed, fizz held at 6x 7.8 ms from 8.9, settling 8.5 from 9.8 | M | ZOOM-18 | R-GPU-5 |

### T-KNOB: feature knobs (`FEATURE_KNOBS.md`)

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-KNOB-1 | Process knobs: `CellMeta::knobs`, the lab's resolver, memos keyed, the K0 invariant, bench keys and the `knob` command, isolation tests, the sampled sweep | L | T-CORE-8 (a mask by process on cells and links, and each process's row for K0) | R-KNOB-1, R-KNOB-2, R-KNOB-3. Part A landed in Stage 269 (`docs/TDD_269_KNOBS.md`): the catalogue, the bench's and an item's keys, the `knob` command, the resolver over Stage 266's masks, H1, H7, M4, M5, W2, W3, the inspector's and the settings' rows. Part B in Stage 270 (`docs/TDD_270_KNOBS_B.md`): the kernel's ideal limits (`CellMeta::ideal`), K2-K5, M1-M3, M7, M8 (folded into `held`), the panels a group at a time. Part C in Stage 271 (`docs/TDD_271_KNOBS_C.md`): H2-H6, H8, H9 (a massless wall as a star's elimination, an isothermal vessel against a bath at the room's temperature, a massless thermometer, a burner's losses into its vessel) and the presets. T-KNOB-1 done |
| T-KNOB-2 | Model knobs: variant tables, refusal rules (open-only, build-only), study aids answering in the lab's model | M | T-KNOB-1, T-LAB-0 | R-KNOB-1, R-KNOB-2. Part 1 (Stage 362, `docs/TDD_362_MODEL_KNOBS.md`): the ideal solution, S1-S3, a variant table switched between steps, the bench's alone, the "ideal solution" preset and the textbook's, a pair's ideal lab on it, the study aids by it. Part 2 (Stage 370, `docs/TDD_370_IDEAL_VOLUMES.md`): the ideal volumes V1 and V3, the preset "ideal volumes" and the textbook's; a switch while a vessel is sealed taken and warned of (the user: warn, never refuse). Part 3 (Stage 386, `docs/TDD_386_INSTANT_REACTIONS.md`): the instant reactions, K1 (one knob, the bench's, and each reaction's law: rated, instant, inert) and K6 (a vessel's), the presets. Part 4 (Stage 402, `docs/TDD_402_PLUNGER_IONS.md`): W1, a frictionless plunger, and S5, conductivity at Kohlrausch's limit, each a vessel's. Part 5 (Stage 405, `docs/TDD_405_READINGS_KNOBS.md`): the readings' own knobs, I1a-f, each an item's, a tab of their own and the preset "perfect instruments". Part 6 (Stage 413, `docs/TDD_413_INCOMPRESSIBLE.md`): V2, incompressible liquids of constant density. T-KNOB-2 done but I1g (repeatability) with T-TOOL-1 |
| T-KNOB-3 | The shadow lab: mirroring, lockstep by the clock, the identity test; attribution of each reason's share | M | T-KNOB-1 (the user, 2026-12-08: before T-KNOB-2) | R-KNOB-5, R-KNOB-6. Part 1 in Stage 300 (`docs/TDD_300_SHADOW_LAB.md`): the pair (the command `shadow`, a bench's `shadow`), one input, one clock (D32), saved and journalled as one, the toggle. Part 2 (Stage 301, `docs/TDD_301_SHADOW_SIDES.md`): side by side, each half a face of one screen, one pointer, where they differ, both curves. Part 3 (Stage 302, `docs/TDD_302_SHADOW_EXPERIMENTS.md`): the exhaust knob H10, a spirit burner's account of its heat, reports reading both labs, the experiments `combustion_ideal`, `freezing_ideal`, `thermometer_ideal` (seeding left: the user's three were combustion, freezing and the thermometer) |
| T-KNOB-4 | The theory panel: presets, the area brush, shadow values in readouts, a second curve in plots | M | T-KNOB-3 | R-KNOB-4, R-KNOB-5. Presets landed with T-KNOB-1 (Stage 271), shadow values beside readings and both curves with T-KNOB-3 (Stage 301). Part 1 (Stage 332, `docs/TDD_332_SHARES.md`): each reason's share, measured ahead by Shapley over the preset's knobs, on the trust page and in the lab report. Part 2 (Stage 344, `docs/TDD_344_WORKED_ANSWERS.md`): worked answers in the quantitative tutorials, their shares recorded. Part 3 (Stage 360, `docs/TDD_360_KNOB_AREAS.md`): the area brush, process knobs over a rectangle of the bench's squares. T-KNOB-4 done (a model knob in an area with T-KNOB-2) |

### T-ED: the editor (`EDITOR.md`)

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-ED-1 | The descriptor tables: strict keys in every loader, `chem_tool schema`, drift ctests. **Format-strictness may refuse files that load today: fix them in the same stage**. Stage 143 (`docs/TDD_143_FORMATS.md`) | M | — | R-ED-4 |
| T-ED-2 | `Lab::bench()` and `chem_tool verify` (the harness moved into `native/game`, the unknowns' sweep, golden records, a C API call). Stage 198 (`docs/TDD_198_BENCH_WRITTEN_BACK.md`): `Lab::bench()`, the bench as opened with the commands taken since in its setup, opening to the same lab (D8). Stage 199 (`docs/TDD_199_VERIFY.md`): `lab/verify.hpp` (the pupil moved into the game), `chem_tool verify` playing each experiment strict, at a person's pace and free, `cg_verify`. Stage 203 (`docs/TDD_203_UNKNOWNS.md`): a report's `answer` from the notebook held to its truth, the lints, the unknowns' sweep (`--unknowns`), answers for the 12 experiments with unknowns that record what they need. Stage 204 (`docs/TDD_204_GOLDEN_RECORD.md`): each experiment's strict run kept as a golden record (a step a line), held to by its readings (ctest `verify_golden.*`, `make verify-check`) | M | T-ED-1 | R-ED-1, R-ED-5 |
| T-ED-3 | File-declared limits (`"limits"`, applied while the file is open), per-student seeds; a teacher mode only if needed. Stage 214 (`docs/TDD_214_FILE_LIMITS.md`): every limit but `knobs` (no knobs yet), the strictest of a bench's, a tutorial's and an entry's, held by the lab; a seed per student asked once in the list, `chem_tool seed`, `verify --student`; no teacher mode needed yet. **Stage 231:** the limits kept as a level's rules (so called on the screen); the seed per student, `chem_tool seed` and `verify --student` retired; no teacher mode (a published level's rules held, a copy edited: T-COM-1) | M | T-ED-1 | R-ED-7, R-ED-8 |
| T-ED-4 | The author mode: palette, inspector, tutorial recorder, panels from the descriptors. Split in four (the user, 2026-12-05). Stage 220 (`docs/TDD_220_AUTHOR_MODE.md`): the author mode entered from the list, the clock held, the file opened again after each gesture (`Lab::bench`'s items form, D14); the palette as the bench's supplies (every kind, every glassware size, a jar of each of 71 species); kept under a name in `user://authored/`, listed under "Yours". Stage 227 (`docs/TDD_227_INSPECTOR.md`): the inspector, its first half: a vessel's label, temperature and contents (typed, nudged, a unit turned, a species added by its search). Stage 230 (`docs/TDD_230_UNKNOWNS.md`): the inspector's unknowns: ranges, `one_of` as tabs, the seed rolled, the bench's own values (seed, readings, limits) with nothing chosen, the file as a student opens it. Stage 234 (`docs/TDD_234_RECORDER.md`): the tutorial recorder: a tutorial authored by playing it, its steps ended, its checks proposed and ticked, its text drafted, played back strictly before it is kept with the bench. Stage 237 (`docs/TDD_237_TEXT_PANELS.md`): the tutorial's texts written in the readout (its title, each step's part, title, text and why, each check's text; steps moved and taken out) and "test" (verify's three modes and the unknowns, on a thread). Stage 240 (`docs/TDD_240_REPORT_GOALS.md`): the report's questions (numbers and choices) and the results' lines in the panel's tabs, their quantities picked in steps from the bench (D21), each truth's value where the last test ended; the bench's goals written by the outbox's editor. T-ED-4 done | L | T-ED-1, T-ED-2 | R-ED-1, R-ED-2, R-ED-3 |
| T-ED-5 | Level packs, simplified (2026-12-06, `COMMUNITY.md` §5): a zip of `experiments.json` with its benches and tutorials, and optionally its replays, read from `user://packs/`, each level with its identity. (Was: `chem-pack/1`, migrations; `EDITOR.md` §2.6 kept as the later direction). **Stage 245** (`docs/TDD_245_PACKS.md`, D24): `lab/pack.hpp` (stored zips only, a compressed one refused saying why); every zip of `user://packs/` read at start, "import a pack" copying a chosen one there; a pack's levels listed after the game's and the player's, named `<pack>/<id>`, each with the identity of its files (a published challenge); "make a pack" from the player's own levels, ticked and named; `chem_tool pack make`/`check` | M | T-ED-2, T-COM-1 | R-ED-6 |
| T-ED-6 | Reaction subsets per bench; then fictional reagents and pack reactions. Since 2026-12-14 a pack's species and reactions are T-FND-2 and T-PACK-2, and a fictional reagent is T-GEN-12's "new substance by formula" (`PACKS.md`, `GENERAL_LAWS.md`) | M | T-ORG-1, T-CORE-4 (components derived in play), T-LAB-1 (saves by id) | R-ED-3 |

### T-EXP: exports and replay (`EXPORTS_AND_REPLAY.md`)

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-EXP-1 | Notebook, report, plot and spectrum exports; the C API's export calls. Stage 145 (`docs/TDD_145_EXPORTS.md`) | S–M | — | R-EXP-1, R-EXP-4 |
| T-EXP-2 | `chem-screen/1`: the screen-only work saved (answers, predictions, plots). Stage 196 (`docs/TDD_196_SCREEN_WORK.md`): `chem-screen/1` and `chem-resume/1`, D7; the game resumes on relaunch; the debug export and the journal's checkpoints carry it | S | — | R-EXP-4 (R-TEACH-2: dropped) |
| T-EXP-3 | The lab journal, `lab::Replay`, the D5 invariant, `chem_tool replay`. Stage 186 (`docs/TDD_186_JOURNAL.md`): the lab layer, recorded by the screen and the Godot host into `user://journals/`, replayed bit for bit (D5); the screen layer is T-EXP-4's | M | — | R-EXP-2 |
| T-EXP-4 | The screen layer and the visual replay with seeking. Stage 200 (`docs/TDD_200_VISUAL_REPLAY.md`): inputs and frames recorded, `lab::ScreenReplay` (D9), seeking by copies, kept with the player's approval, the menu's replays and the bar | M | T-EXP-2, T-EXP-3 | R-EXP-3 |
| T-EXP-5 | The lab-report document and the submission bundle (the offline LMS route). Stage 205 (`docs/TDD_205_LAB_REPORT.md`): HTML, Markdown and LaTeX, the procedure from the journal, the export panel, "submit" and D10; Stage 206 (`docs/TDD_206_WORD.md`) the Word writer, its figures Word's own charts. **Stage 231:** the lab report and every writer kept; the submission bundle, "submit" and D10 retired | M | T-EXP-1, T-EXP-3 | R-EXP-4 (R-EXP-6: dropped) |
| T-EXP-6 | `lab::analytics` and the instructor mode. Stage 211 (`docs/TDD_211_ANALYTICS.md`): `lab::analytics` and `chem_tool class` (the outcome and the timeline, D11); Stage 218 (`docs/TDD_218_INSTRUCTOR.md`): the game's instructor mode, watching from any moment (D13); Stage 222 (`docs/TDD_222_CLASS_MISTAKES.md`): the class's mistakes, the instruments used, a procedure's deviation from a reference (D15). Done. **Retired in Stage 231** (`docs/TDD_231_COMMUNITY_PIVOT.md`): the analytics, `chem_tool class`, the class panel, D11, D13, D15; kept: a procedure's steps and edit distance (`lab/procedure.hpp`) for T-COM-4 and T-COM-5. R-EXP-5 is rewritten as the replay library's (T-COM-3) | M | T-EXP-3 | (R-EXP-5, R-TEACH-3 as they were) |
| ~~T-EXP-7~~ | **Dropped 2026-12-06 (Stage 231, the community pivot).** Was: the LTI 1.3 service: AGS, Deep Linking, verification by replay; optional xAPI | — | — | (R-EXP-6: dropped) |

### T-TOOL: tools without lessons (`TEACHING.md` §2)

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-TOOL-1 | The seed that makes sessions fully deterministic (and an optional fresh seed, recorded); repeatability noise per reading drawn from it (**approved by the user 2026-12-02**; the goldens move, re-recorded with the evidence); statistics in the notebook (mean, SD, CI, Grubbs and Q, t-tests), gated on NIST StRD | M | — | R-SEED-1, R-TOOL-1, R-Y2-AN |
| T-TOOL-2 | Uncertainty propagation in the calculator; fits with errors, weighted fits and error bars; significant figures | M | T-TOOL-1 | R-TOOL-1 |
| T-TOOL-3 | The micro-view lens (§15) | L | — | R-TOOL-2 |
| T-TOOL-4 | Structure tools (models, VSEPR) and identification (§16) | M | T-ORG-1 | R-TOOL-3 |
| — | Lessons on these concepts | — | **deferred by the user** | R-TOOL-4 |

### T-TEACH: teaching (`TEACHING.md`)

Retired as a direction on 2026-12-06 (Stage 231). The trust page and each experiment's time are kept; accessibility,
localisation and deployment moved to the community area under new labels (the old ones aliases); the rest dropped or
retired.

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| ~~T-TEACH-1~~ | **Dropped 2026-12-06 (Stage 231).** Was: two-way grading (consistency and accuracy), the significant-figures check, attempts kept, a post-lab item set. (Significant figures as a tool stay T-TOOL-2's) | — | — | (R-TEACH-2, R-TEACH-11: dropped) |
| ~~T-TEACH-2~~ | **Dropped 2026-12-06 (Stage 231).** Was: the lecture mode. Its "jump to the next event" and a recorded demo moved to the replay library (T-COM-3); its side by side to T-COM-4 and T-KNOB-3 | — | — | (R-TEACH-4) |
| T-TEACH-3 | The generated trust page, with a ctest. Stage 223 (`docs/TDD_223_TRUST_PAGE.md`): GAME_SPEC §20 as data (`data/simplifications.json`), the page per experiment (`chem_tool trust`, the experiments' list), D16. Done | S–M | — (richer after T-KNOB-3) | R-TEACH-8 |
| T-TEACH-4 | **Moved: now T-COM-A11Y** (below) | | | |
| T-TEACH-5 | **Moved: now T-COM-L10N** (below) | | | |
| T-TEACH-6 | **Moved: now T-COM-DEPLOY** (below) | | | |
| T-TEACH-7 | Groups: a shared seed and a shared or merged notebook; each experiment's expected time. Stage 229 (`docs/TDD_229_GROUPS.md`): `seed: per_group`, a member's notebook merged in (journalled), the class by group, D17; each experiment's time at a person's pace (`data/times.json`). Done. **Stage 231:** the groups' part retired (`seed: per_group`, the merge, D17); each experiment's time kept | S–M | T-EXP-1 | R-TEACH-9 (R-TEACH-10: dropped) |

### T-COM: the community (`COMMUNITY.md`; the user, 2026-12-06)

In this order. Each stage takes its number as it starts.

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-COM-0 | **Retire the class layer:** submissions, the analytics and the class panel, seeds per student and per group, merged notebooks, `beer_assignment` and `beer_group`; limits called "rules" on the screen; the roadmap, GAME_SPEC §13.9, §13.10, §18 rewritten. Stage 231 (`docs/TDD_231_COMMUNITY_PIVOT.md`), landing | M | — | (the pivot) |
| T-COM-1 | **The level as a challenge:** its identity (id and SHA-256 over its files as played), the journal's `level: {id, sha256, files}`, rules held with "edit a copy", `from: {id, sha256}` on a copy; a replay of an edited level marked | M | T-COM-0 | R-COM-1, R-ED-7, R-ED-8 |
| T-COM-2 | **Settings:** a panel of the player's preferences (graphics quality, the frame governor, export formats, the clock's thread), kept in the host's settings; the rule switches, locked in a published level | M | T-COM-1 | R-COM-2, R-GPU-1 (its switch) |
| T-COM-3 | **The replay library:** a folder or several journals from any players, listed by player, level (challenge or copy), length, outcome and rules; sort and filter; open at a chapter; "jump to the next event" | M | T-COM-1, T-EXP-4 | R-COM-3, R-EXP-5 |
| T-COM-4 | **Side-by-side replays:** two across the screen, one transport, synced by the clock or by step; each its own optical pass at half the pixels. Stage 250 (`docs/TDD_250_SIDE_BY_SIDE.md`); each screen's own pass Stage 255 (`docs/TDD_255_SIDE_PASSES.md`) | M–L | T-COM-3 | R-COM-4, R-EXP-5 |
| T-COM-5 | **Side-by-side comparisons:** two runs' plots overlaid, readings at one moment, the step where they part. Stage 249 (`docs/TDD_249_COMPARISONS.md`), before T-COM-4 | M | T-COM-3 | R-COM-5, R-EXP-5 |
| — | Then T-ED-4's goals and instructions (the recorder, Stage 234; the text panels; "test") and T-ED-5's level packs | | | R-ED-2, R-ED-3, R-ED-6 |
| T-COM-A11Y | Accessibility (formerly T-TEACH-4): colour readouts, click twins, the semantic tree in the C API, keyboard play, person-paced accessibility tests. Stage 262 (`docs/TDD_262_ACCESSIBILITY.md`): the tree, the keyboard, speech and AccessKit; Stage 273 (`docs/TDD_273_ACCESSIBILITY_COLOUR.md`): colour named as drawn, every slider by the arrows, readings said as they settle; Stage 278 (`docs/TDD_278_ACCESSIBILITY_TWINS.md`): every drag a twin (a handle's line by two clicks, the plunger by the arrows and typed), Tab into a square's controls, targets of 24 px; Stage 288 (`docs/TDD_288_ACCESSIBILITY_SPECTRA.md`): a liquid's absorbance curve and peak in the readout, lightness and absorbance at a wavelength as quantities, every tutorial played to its end by keys (`verify_keys.*`) and what that found fixed on the screen | L | — | R-TEACH-5 |
| T-COM-L10N | Localisation (formerly T-TEACH-5): native string tables, decimal commas, generated names; Spanish | L | — | R-TEACH-6 |
| T-COM-DEPLOY | Deployment (formerly T-TEACH-6): installers and signing; the no-compute paths tested; a web build at OFF. **Stage 239: the desktop packages** (`.dmg`, `.zip` and `.msi`, `.tar.gz`; unsigned, signing ready; artifacts only). **Stage 244: OFF** (T-GPU-1). **Stage 251: the web build at OFF** (the threaded web template, the extension a side module with its own exceptions' runtime; artifacts only) | M | T-GPU-1 | R-TEACH-7 |

### T-DEV, T-CORE, T-LAB, T-REN: the redesign (`REDESIGN.md`)

Approved by the user on 2026-12-03. Each row's scope is in `REDESIGN.md` §4. **Bit:** every digest stays; **Δ:**
measured results move, shown for approval.

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-DEV-1 | Session records in two kinds: results within an instrument's resolution, digests for determinism (Bit). Stage 147 (`docs/TDD_147_RECORDS.md`), landed | M | — | R-DEV-1 |
| T-DEV-2 | Documents of the present, written by each stage that rebuilds a part; one list of every Open | with each stage | — | R-DOC-1 |
| T-DEV-3 | Test ids that do not move; shared helpers; the solver's properties in place of long plays (Bit) | M | T-CORE-5 | R-CORE-1 |
| T-DEV-4 | The pace survey's samples also at the 100x step's cap, their record beside the 10x one (Bit) | S | — | R-CORE-1 |
| T-DEV-5 | The machine for the people on it: long runs in the scheduler's utility class, main's verification once the machine is quiet, its longest sanitizer entries weekly (Bit). Stage 189 (`docs/TDD_189_QUIET_MACHINE.md`) | S | — | — |
| T-DEV-6 | Cheaper rebuilds: the tests' translation units at -O1, single-target builds, the renderer's key out of the screen's shared header (Bit). Stage 190 | S | — | — |
| T-DEV-7 | The gates on GitHub Actions, built: the run list sharded by cost, the machine-bound checks given CI knobs, macOS arm64 runners and a Linux digest probe (Bit). Stage 191 | M | — | R-CORE-3 |
| T-DEV-8 | CI in shadow beside the local gates, every verdict compared (Bit). Stage 192 | S | T-DEV-7 | — |
| T-DEV-9 | The switch: a land waits for CI's full release suite on its merge, main's sanitizers on CI, the local verifier retired (Bit). Stage 193 | M | T-DEV-8 | — |
| T-DEV-10 | The CPU studies on CI: the convergence survey, the truth's pictures, the recolour frames, dispatched and their artifacts kept (Bit). Stage 194 | S | T-DEV-7 | — |
| T-DEV-11 | `make run` opens the game at once: the launch measured, the optical pass's pipelines warmed ahead and built off the main thread (Bit). Stage 197 | M | — | — |
| T-CORE-1 | The corpus of settled cells and a step's cost by process, through `chem_tool pace`; one step body (Bit). Stage 149 (`docs/TDD_149_CORPUS.md`), landed | S | Stage 132 landed | R-CORE-1 |
| T-CORE-4 | Components derived from a reaction set, in play and in datagen; the guide watches components (Δ). Its first part (the routine, the table's fast reactions held to it; Bit) is Stage 150 (`docs/TDD_150_COMPONENTS.md`), landed. The guide's part began in Stage 161 (`docs/TDD_161_READ.md`): the share by what a rate reads, for what a vessel takes from an outlet; hidden heat by a cell's transforms. Stage 166 (`docs/TDD_166_GAS_SHARE.md`): a gas by who reads it (an open vessel's by its fraction, a closed one's by the whole gas). Stage 195 (`docs/TDD_195_GAS_SHARE_BY_READER.md`): a gas 6 % a step, but 2 % under a pump and as a vapour over its liquid | M | T-CORE-1 | R-CORE-1 |
| T-CORE-5 | The equilibrium solver alone: four standings, phases and activity models as data (Bit). Its open cell is Stage 152 (`docs/TDD_152_EQUILIBRIUM.md`), landed; the sealed cell, the pressed layer and the slopes are to come | L | T-CORE-4 | R-CORE-1, R-CORE-3 |
| T-CORE-6 | The solver in the step; the `speciation` view; P1 restated (Δ). Its first part (the solve's answer as a whole state, `World::settle`, the step's switch, off; Bit) is Stage 158 (`docs/TDD_158_SETTLED.md`); the switch on (Δ) is Stage 160 (`docs/TDD_160_SOLVED.md`), P1 kept as it stood with a floor; the `speciation` view is Stage 161 for a vessel's pH and conductivity (`docs/TDD_161_READ.md`; indicators, electrodes and rates still read whole amounts); the settling's retirement is to come | L | T-CORE-5, T-DEV-1 | R-CORE-1 |
| T-CORE-7 | Rates with the equilibria answering inside the step; one interface for a rate law (Δ) | M | T-CORE-6 | R-CORE-1 |
| T-CORE-2 | Cheap checks; each cell's list of its species; a slot of state beside a species (Bit). Its first part is Stage 168 (`docs/TDD_168_STEP_COST.md`): what a cell holds kept by its matter revision and read by the reactions, the settling and the guide; the heat network's sparse elimination; a play's instructions down by a fifth to a third, every digest as it is. Stage 525 (T-FND-5): a cell stores what it holds, and a reaction is asked where it could go. Left: a slot of state beside a species (a polymer's moments) | M | Stage 139's core on main | R-CORE-2 |
| T-CORE-8 | Typed links, cell roles, a list of processes with a mask and a row each (Bit). The user, 2026-12-06: all of it before the knobs. Its first part is Stage 266 (`docs/TDD_266_PARTS_HELD_OFF.md`): the step's parts as a table, the circuit a process of its own, each ledger entry named by its part, a mask by process on cells and edges honoured by every part, K0. Its second part is Stage 267 (`docs/TDD_267_LINKS_BY_KIND.md`): an edge's kinds from its fields, each kind's list and each cell's own edges kept in index order, each process walking its own list, a circuit's elements links of the graph (`joined`); `Edge`'s fields kept (the user's choice). Its last part is Stage 268 (`docs/TDD_268_CELLS_BY_ROLE.md`): a cell's roles from its fields, each role's cells kept in index order, each walk over one role walking its list; `CellMeta`'s fields kept (the user's choice). Complete | L | T-CORE-2; agreed with Stage 140's session | R-CORE-2 |
| T-CORE-3 | Heat sees its sources: a reaction's, a stream's, a circuit's (Δ) | S | T-DEV-1 | R-CORE-1 |
| T-CORE-9 | Heat as enthalpy; one sparse factor for heat and the circuit (Δ) Its first part is Stage 178 (`docs/TDD_178_HEAT_FORETOLD.md`): the share of its heat a cell's fast equilibria hid, foretold from the last step and taken as its capacity by the solve; the rated reactions asked again after the step's heat. A rated phase change's hiding and the bound at the step's end are left. Stage 213 (`docs/TDD_213_WHAT_THE_HIDDEN_HEAT_HELD.md`): what the hidden heat held was two splittings, not the heat solve: a cell's rated reactions now read their rates from the step's start, and a stirrer stirs a step by its mean; a chain of rated reactions (hydrate) wants T-CORE-7's implicit step. | M | T-CORE-6, T-CORE-8 | R-CORE-1, R-CORE-2 |
| T-CORE-11 | Profiles on links, solved over the step: interfaces, runs, ports (Δ) | M | T-CORE-8 | R-CORE-1 |
| T-CORE-12 | Islands with their own guide, asleep at rest; a run records the clock (Δ) | L | T-CORE-8 | R-CORE-1, R-CORE-2 |
| T-CORE-13 | Threads as a choice: beside the lab, then islands (Bit) | M | T-CORE-12 | R-CORE-3 |
| T-CORE-14 | The lab's steps on a thread of their own, the same steps (Bit). Stage 164 (`docs/TDD_164_STEPPER.md`): a frame's steps run beside its painting and are collected by whatever next asks the screen of its lab; three quarters of a frame in place of 3 ms of it (2.1 times at 120 Hz). A whole core (a thread that runs through the frame's boundary, commands queued to it) is to come | M | — | R-CORE-1 |
| T-CORE-15 | A step of higher order with its own error estimate, in place of the guide's calibrated limits (Δ). Its first part is Stage 175 (`docs/TDD_175_RATES_MEASURED.md`): each rated reaction read at both ends of its step, the trapezoid's, and its driver's change in place of the 2 % of every amount about it. Its measure is Stage 173's (`docs/TDD_173_CONVERGED_AT_100X.md`, `tools/converge_survey.py`: every experiment at 100x against short steps, limit by limit), which names what comes before it: an amount's share by what reads it, the hidden heat by what could have conducted, an outlet's flow over a step | L | T-CORE-7 | R-CORE-1 |
| T-CORE-10 | The closure as a complementarity solve, if the measurements after Stage 132 ask for it (Δ) | L | T-CORE-6 | R-CORE-1 |
| T-LAB-0 | The lab holds its species and reaction tables (Bit). Stage 148 (`docs/TDD_148_TABLES.md`), landed | S | — | R-LAB-1 |
| T-LAB-1 | State declared once: save, load and digest made from it; saves by id; migrations (Bit). Stage 177 (`docs/TDD_177_DECLARED_STATE.md`): every field of the lab's state declared once in a record, save and load made from them; `chem-save/2` names its tables by id, checked against its declared format, `/1` migrates; D6 holds the structs' members and the digest's reading to the records (the digest made from them is T-LAB-2's) | L | T-LAB-0 | R-LAB-1 |
| T-LAB-2 | Commands as entries with handlers; refusals by id; a digest by revision (Bit). Stage 180 (`docs/TDD_180_COMMANDS.md`): the commands listed once with their handlers, the chain gone; refusals as reasons (an id, values, English words). Stage 181 (`docs/TDD_181_DIGEST.md`): the digest made from the records, reading all state but where things stand, names, what happened and the save's head; every digest made again once, no reading moved | M | T-LAB-1 | R-LAB-1 |
| T-LAB-5 | Items as components, kind by kind (Bit). Stage 182 (`docs/TDD_182_KINDS.md`): the circuit's five kinds as entries of components on the lab's side (ctest `lab_kinds`); their screen's side is Stage 183 (`docs/TDD_183_SCREEN_KINDS.md`): a circuit kind written in its two entries, its circuit code and its state record. Stage 184 (`docs/TDD_184_INSTRUMENT_KINDS.md`): the instruments on the lab's side; Stage 185 (`docs/TDD_185_INSTRUMENT_SCREEN.md`) on the screen's | L | T-LAB-1, T-LAB-2 | R-LAB-1 |
| T-LAB-4 | A lab copied cheaply; supplies as patterns (Bit). Stage 188 (`docs/TDD_188_COPIES.md`): `Lab::copy()` member by member (the demo's copy 6-12 ms to 0.07 ms), a supply's template built once and shared by the process's labs (the free lab's load 54-97 ms to 0.9 ms) | M | T-LAB-1 | R-CORE-2 |
| T-REN-1 | The scene from one description; only what changed sent; caps as values | L | T-GPU-1 | R-GPU-1 |
| T-REN-2 | Closed-form answers and a tracer's invariants; the shader in modules; keys from revisions | M | T-REN-1 | R-GPU-6 |
| T-REN-3 | Re-colouring from stored geometry: a bending pixel keeps its rays' geometry, not their light, and a change of spectra alone (a reaction, haze, heat, a mirror's colour) traces no ray and restarts no history. Stage 167: Phase 0, the study (`docs/TDD_167_RECOLOUR.md`); Stage 169: Phase 1, a later branch as geometry (`docs/TDD_169_BRANCH_GEOMETRY.md`); Stage 171: Phase 3's first part, a liquid's surface row drawn to a grain, so a slow change of volume no longer starts histories again (`docs/TDD_171_SURFACE_GRAIN.md`); Phase 2 (Stage 170, the corrections as routes) and the rest of Phase 3 after it | L | Phase 0 none; the pass's phases after Stage 165 (T-LIQ-1); T-LIQ-5 after them | R-GPU-5 |
| T-REN-4 | **A moving edge keeps its history** (the user, 2026-12-08, filed by Stage 265: "file B for later"). A body whose shape changes a little at every frame (a bottle turned by a hand as it pours, its stream, a rivulet running down a wall) starts its pixels' histories again at every frame (`step_pixel`: keep reason 1, its shape key), and shows its fixed estimate alone, five rays. Where those rays meet a refracting edge (a stream's side, a surface meeting glass) a change far under a pixel turns them, and the estimate swings by 7 to 40 L* from frame to frame while the truth moves by 1 (Stage 265's probe, `test_over_brim.cpp`, `PROBE_RUN=1`; `docs/TDD_265_PUDDLES.md` "The user's third look"). The pass to keep what it found across a small change of shape, as the drift rule keeps it across a small change of colour, without Stage 77's ghost (a slowly moved shape leaving its old one behind) | L | T-REN-3's Phase 2 to be weighed with it | R-GPU-5 |

### T-LIQ: liquids, bubbles and flames (the user, 2026-12-03)

Approved as a track on 2026-12-03; each stage's scope is still the user's when it is taken. What every stage of it
keeps: an animation is a closed form of simulated time and its parameters and is never state; it is continuous in
every parameter; instruments read the mean scene (R-SEED-1); what takes space goes through the pass.

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-LIQ-1 | **A liquid's surface as a shape** (GAME_SPEC §11's planned item, at rest): the meniscus and a pool, in the picture. Lab and pass. Stage 165 (`docs/TDD_165_SURFACE.md`). The bulge over a brim is T-LIQ-2's and T-LIQ-4's; the tray drawn is T-LIQ-4's | L | — | R-LIQ-1, R-LIQ-8 |
| T-LIQ-2 | **The lip and the stream:** the pour law's hold at the lip; the stream from the lip's outer edge onto the centre of the first surface below; outlets' streams. Lab and screen. Stage 172 (`docs/TDD_172_LIP_STREAM.md`), landed: with a hand's pace, the stream one body with its vessel's liquid, and a pool on any glass | M | T-LIQ-1 | R-LIQ-2, R-LIQ-8 |
| T-LIQ-3 | **Drops:** dripping or a stream by the outlet and the liquid; a drop's volume; a stream's breakup; matter moved drop by drop through the drain a lab already sets. Stage 174 (`docs/TDD_174_DROPS.md`), landed: one model of what leaves a lip or a tip, in the air for its fall; a hand's pour five seconds of the lab's from the press. Layered liquids poured, and a strong pour's GPU cost, are stages after it; the cost Stage 207 (`docs/TDD_207_POUR_SEARCH.md`): a hand's search for its tilt, on the CPU | L | T-LIQ-2 | R-LIQ-3, R-LIQ-8 |
| T-LIQ-4 | **Over the brim and down the wall:** the brim's hold in the kernel's overflow; a cell's own spill destination; the coat's cell, its way down, its drip | L | T-LIQ-3; T-CORE-8 (a cell's role and a kind of link) | R-LIQ-4, R-LIQ-8 |
| T-LIQ-5 | **The pass's animation phase, and bubbles as a texture:** one phase to the pass; animated pixels settle in the mean scene and are shown at the frame's phase from two cached colours (the light affine in the haze); the bubbles' lattice. Stage 233 (`docs/TDD_233_BUBBLE_TEXTURE.md`) | L (renderer) | Stage 164 landed (the host's and the C API's files) | R-LIQ-5, R-LIQ-8 |
| T-LIQ-6 | **A flame's fields:** a buoyant jet solved ahead at build, its cycles aligned along the flow's axis; two channels, each an emission and an absorption row. Stage 313 (`docs/TDD_313_FLAME_FIELDS.md`): at rest, its mean (an inner cone, a mantle, soot by heat, the hot gas) on a ladder per burner; Stage 314 (`docs/TDD_314_FLAME_FLICKER.md`) its flicker: its cycle's harmonics, read at the frame's phase averaged over its span, shown from a pixel's two colours | L (renderer) | T-LIQ-5 | R-LIQ-6, R-LIQ-8 |
| T-LIQ-8 | **Layered liquids poured** (the user, at Stage 174's fourth look, 2026-12-05: "multi layered liquid pouring is not well thought out"): what leaves a lip is the layer at it, what is aloft carries what it is made of (its colour the layer's, not the vessel's whole), and the hand's plan follows the layer that runs, smoothly as the top one runs out. Stage 208 (`docs/TDD_208_LAYERED_POURS.md`) | M | T-LIQ-3 | R-LIQ-9 |
| T-LIQ-9 | **One surface from a pool to a level** (the user, 2026-12-05: "as if the pooling actually reach the vessel edges and just continues as a real liquid would ... I don't really want to switch from one effect to another"): an upright vessel's surface as one axisymmetric shape (Laplace's equation with the liquid's weight, solved out from its middle to where it meets the glass at its angle), its contact line sliding along the glass as its volume grows: a puddle, a pool, a meniscus and a tube's cap the one curve, held at a sharp corner while its angle turns through the corner's; a round-bottomed vessel the test (pooling and a meniscus at once). A tilted vessel from it as today's from the long edge. The pass's surface a revolved profile. Stage 215 (`docs/TDD_215_ONE_SURFACE.md`): upright, the foot's slide with Laplace's edge at each place and the middle held where it would fall (the pass's revolved edge as it was). Stage 226 (`docs/TDD_226_ONE_SHAPE_TURNED.md`): turned vessels, the same slide with two feet from where the glass is lowest; Stage 172's gathered pool removed | L | T-LIQ-1 | R-LIQ-1, R-LIQ-10 |
| T-LIQ-7 | **Steam over a mouth, and a cloud for any vapour, fume or smoke** (the user, 2026-12-09: steam and the cloud general, the rest next): what a mouth sends out from the state, Morton, Taylor and Turner's plume, the fog on its mixing line with the room's air, a field of 16 phases drawn as a haze through the pass. Stage 369 (`docs/TDD_369_STEAM.md`) | M (renderer) | T-LIQ-6 | R-LIQ-7, R-LIQ-8 |
| T-LIQ-12 | **Fumes:** a strong acid's gas (HCl, HNO₃; NH₃) meeting the room's water on T-LIQ-7's mixing line: two vapours condensing together over a solution's vapour pressure, a mist where neither alone saturates | M | T-LIQ-7 | R-LIQ-7, R-LIQ-8 |
| T-LIQ-13 | **Ammonium chloride smoke:** NH₃ and HCl from two mouths meeting in the air and reacting to a solid on the line (`NH₃ + HCl → NH₄Cl(s)` at its equilibrium); a solid aerosol's scattering, its size and index | M | T-LIQ-12 | R-LIQ-7, R-LIQ-8 |
| T-LIQ-14 | **Magnesium oxide smoke:** a burning metal's oxide leaving as particles at the burning's rate (Stage 111's), in a flame's hot plume (the flame's buoyancy the plume's) | M | T-LIQ-7 | R-LIQ-7, R-LIQ-8 |
| T-LIQ-10 | **Heat shimmer over a flame** (the user, 2026-12-08): what is seen through a flame's hot plume bent by its index (Gladstone and Dale's), the bend a closed form of the time and the hot gas's field, never a simulation at run time, so any speed of the clock, either way, shows a frame of its own. Stage 319 (done; with the bench's depth, 750 mm) | M (renderer) | T-LIQ-6 (Stage 314's phase) | R-LIQ-11, R-LIQ-8 |
| T-LIQ-11 | **A flame spreading under a vessel's floor** (the user, 2026-12-08): a flame that meets a floor spreads along it, its fields solved ahead against a wall at a ladder of gaps, read at the gap and the flame's parameter, animated as T-LIQ-6's. Stage 320 (done: a Bunsen's) | M (renderer) | T-LIQ-6 | R-LIQ-12, R-LIQ-8 |
| T-LIQ-15 | **A vapour deposits on a cold wall** (Stage 382's Open; the user, 2026-12-12: any cold wall, iodine first): a ring's face to a gas carries a vapour whose reaction deposits on walls, its coefficient by the heat and mass transfer analogy; the solid the ring's; drawn as crystals grown from nothing; the cold finger. Stage 425 (`docs/TDD_425_COLD_DEPOSITS.md`) | M | Stage 382 | R-LIQ-13 |
| T-LIQ-16 | **A flask resting on a beaker's mouth** (the user, 2026-12-12: "cold finger now, flask next"): a vessel resting on a mouth wider than its floor, the floor's base facing the gas under it, the mouth's exchange through the gap; a round flask of ice water over warm iodine. Stage 437 (`docs/TDD_437_RESTING_FLASK.md`) | M | T-LIQ-15 | R-LIQ-13 |
| T-LIQ-17 | **Every vapour condenses on a cold wall** (the user, 2026-12-12: "generalized condensation should be one of the next stages"): water's dew from the room's 45 % humid air on an ice-cold flask, any vapour as a liquid film or drops on a ring over its triple point, a solid under it; the film's heat and its run down the wall. Stage 441 (`docs/TDD_441_CONDENSATION.md`) | L | T-LIQ-15 | R-LIQ-13 |
| T-LIQ-18 | **A crystal's sheen** (the user, 2026-12-12, at Stage 425's look: the crystals "look almost black"): a deposit's crystals glint, each face a small mirror turned by its needle's hash, the room's and the lamps' light sent to the eye where a face is turned to them (iodine's lustre: its specular reflectance from its complex index, a source's rows); a print's surface diffuse and a mirror, the GPU's and the truth's one source; a glint comes and goes as the light's way turns, never as a pop. **Stage 584** (`docs/TDD_584_SHEEN.md`; the user, 2026-12-19: k by their eye, the room's light as a metal's; sparks wait for T-BURN-12b) | M | T-LIQ-15 | R-LIQ-13 |
| T-LIQ-19 | **Thin hazes as two fluxes, and powders darker under a liquid** (the user, 2026-12-14, at Stage 316's sixth look; Stage 457; narrowed by the user the same day after its phase 0's first finding). The finding: the precipitate's cloud at 20, 55 and 90 s has an optical depth of 260, 120 and 80 across the beaker's middle (its grains 1 µm, g some 0.85-0.9: a transport depth of 12 to 40), so Kubelka and Munk give it its sludge's reflectance to the eye, its light from behind under 1 %, and paler only within a pixel of the walls: a thick cloud the sludge's colour is right. What the two fluxes change is a thin haze (an optical depth of 1 to 5: a few drops of a precipitate, a turbid cuvette, a cloud's last moments): today its light is the room's coloured by the solid's reflectance as a deep powder (R∞), where a thin haze shows its grains' single-scattering albedo, paler, and light scattered many times, brighter. And a powder under a liquid is darker than dry (wet sand; Twomey, Bohren and Mergenthaler 1986; Lekner and Dorf 1988): its grains' index against the liquid's scatters less while they absorb as much, so K/S rises; the solids' rows are dry powders'. So: each solid's refractive index (sourced; design where none is measured), Mie at build time for its grains in air and in water (Q, g), the grains' albedo from the dry row, the wet R∞ from it, and in `shade_layer` a haze's reflection and diffuse transmission over its chord by two fluxes (its deep limit the wet R∞, a heap's colour under liquid the wet R∞). Gate tests at their sources' conditions (Mie against Bohren and Huffman; the wet darkening against a measured dry and wet pair). Every haze and sediment under liquid moves: the records judge it, a reading beyond its resolution the user's; O4 and the shader's compile cost measured | M | Stage 316 landed | — |
| T-LIQ-20 | **A sediment as strata** (the user, 2026-12-14, at Stage 316's sign-off: "What differentiates a cone from a flat solids layer? How can we generalize that concept? It might be a new layer"; a candidate, not taken). What makes a cone or a level is not the solid but two things: where its grains arrived (a point: a spatula's tip, a stream from a lip; or everywhere: rain from a suspension over the whole floor) and the steepest slope its deposit holds (a dry powder's angle of repose, some 30-40°, a few degrees less under liquid; a sludge's its yield stress against its buoyant weight, tan θ ≈ τ_y / (Δρ g h): a fresh floc sludge's near none, so it flows level, a draining cake's growing). Stage 316's `slope` is the second for one deposit. A sediment as a stack of deposits, each its own stratum as a liquid's layers are (Stage 47's bands): its solids (its colour), its packing, its slope's limit, and its shape the arrival's footprint relaxed to that limit (a point a cone, the walls clipping it to today's flat section and pile; rain a level; a stream landing off the axis a cone where it lands; rain over a cone draped and, with no slope, filling around it; a swirl spinning down, Einstein's tea leaves: the floor's boundary layer, slowed by friction, runs inward and sweeps what lies to the middle, a mound there at the powder's repose, a sludge still level; the user, 2026-12-14). Sand under a precipitate's blue sludge; copper oxide over copper hydroxide in the copper cycle, two colours. Lab and picture: a decant takes the top stratum first, the shape block a stratum's level and pile each (the band table's way), the fixed estimate a stratum by height. **Taken**: Stage 473 (shapes: strata kept, a level and one pile, tea leaves), Stage 476 (each stratum its own solids and colour, bands by height; picture only), Stage 482 (a hand's pour from the top stratum down; settling graded by fall), Stage 487 (what is held up its own solids' colour), Stage 500 (each stratum its own packing and grain size, the cloud's law and haze its own grains'). Left: a script's decant taking the top first | L | Stage 316 landed | — |
| T-LIQ-21 | **What freezes solid is a block** (Stage 532's Open; the user, 2026-12-16: a stage of its own). Every solid lies as a heap, half of it gaps, so 10 mL of liquid stands 18 mL tall once it has frozen. What freezes in a bed's pores fills them: the bed's bulk stays and its share rises past a heap's; a block neither pours nor slumps, and melts from its faces. **Built by Stage 554** (`docs/TDD_554_A_BLOCK.md`), but that it melts through its whole, not from its faces in | M | T-GEN-2 | — |

### T-BURN: burners and torches (`BURNERS.md`; the user, 2026-12-08 and 2026-12-14)

Approved as a track on 2026-12-14 (Stage 480, `docs/TDD_480_BURNERS_TRACK.md`): flames that look better, and burners
and torches more realistic and more of them. Each stage's scope is still the user's when it is taken; the order is
theirs (`BURNERS.md` §7: the looks first). What every stage keeps: `BURNERS.md` §8. The ideas' labels of 2026-12-08
are now T-BURN-4 (gas and air apart, with T-BURN-5's limits and T-BURN-7's soot), T-BURN-9 (Meker), T-BURN-8 (the
cartridge), T-BURN-10 (the safety burner) and T-BURN-13 (the torches; the wing-top and glass working to T-GLASS).

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-BURN-0 | **Landed (Stage 481).** **The generator's output cached by its inputs** (its source, its data, the solver), shared by every worktree, solved on the runners where it misses; the build reads it, no flame changes | M (dev) | — | R-DEV-1 |
| T-BURN-1 | **Stage 488.** **Converged flames:** six cells a radius kept (finer grids moved nothing), settled 0.8 s and averaged 1.0 s; the stoichiometric height held to Sunderland et al.'s within 15 %; puffs drawn where they repeat; the spirit burner's tall flame flickers. Picture | M-L (renderer) | T-BURN-0 | R-BURN-1, R-LIQ-6 |
| T-BURN-2 | **Stage 498.** **A flame's light from measured spectra:** CH*, C₂* Swan and CO₂* chemiluminescence, C₂*/CH* by the equivalence ratio; the soot and mantle's hue where they puff unlike; potassium's lilac, copper chloride's blue. Picture | M (renderer) | T-BURN-1 | R-BURN-1 |
| T-BURN-3 | **Stage 514.** **A Bunsen that burns its gas:** methane a species, its burning a reaction; gas from the tap at its rating, primary air, a zone cell (the spirit burner's pattern), carbon dioxide and water into the room, heat by a premixed flame's measured impingement and its radiant fraction; the reservoir a knob's ideal limit. The Bunsen benches' records move (the user's approval) | L (lab) | Peer Stage 479 landed; T-GEN-7 later makes its fuel a role | R-BURN-2 |
| T-BURN-4 | **Stage 523.** **Gas and air apart:** a needle valve and an air collar; heat by both; the fields a grid of gas and air, read bilinearly; two controls on the screen, typed and by arrows; an old journal's one valve the coupled line | L (lab, renderer, screen) | T-BURN-0, T-BURN-3 | R-BURN-3, R-LIQ-8 |
| T-BURN-5 | **Stage 531.** **A flame's limits:** flashback, lift-off, blow-off from the stream's speed against its flame speed; a flame that goes out lets its gas into the room, lit again by a match or a striker | M (lab) | T-BURN-4 | R-BURN-3 |
| T-BURN-6 | **Stage 535.** **Soot modelled:** formation and oxidation at measured rates in the solver, held to NIST's methane flames; a blue base, a luminous tip; soot's glow at its measured temperature. Picture | L (renderer) | T-BURN-1 | R-BURN-1 |
| T-BURN-7 | **Stage 538.** **Soot on what a flame touches:** a yellow flame's soot drawn to the colder glass over it by measured thermophoresis, made of its gas's carbon; a black film, weighed; burned off where the glass is hot enough | M (lab) | T-BURN-6, T-BURN-4 | R-BURN-3 |
| T-BURN-8 | **Fuels and a gas cartridge burner:** propane and butane (flame speed, adiabatic temperature, soot, the smoke point: TDD 535, Open); a cartridge that empties and cools by its vapour pressure. *Done: Stage 565* | M (lab, kit) | T-BURN-4 | R-BURN-4 |
| T-BURN-8b | **The spirit burner's fuels and its wick:** methanol and propan-2-ol in its bottle (their burning and flames), its wick raised or lowered (moved from T-BURN-8, Stage 565); Stage 587 | M (lab, kit) | T-BURN-8 | R-BURN-4 |
| T-BURN-9 | **A Meker burner:** many small inner cones over a grid, short, hot and even; Stage 595 | M (kit) | T-BURN-4 | R-BURN-4 |
| T-BURN-10 | **A safety burner:** a button, a thermocouple's flame-failure cutoff (no pilot apart: its thermocouple in its own flame); Stage 608; from the keyboard and the screen reader, Stage 613 | M (kit) | T-BURN-5 | R-BURN-4 |
| T-BURN-11 | **A flame against what it meets:** a narrow floor (a crucible's: the flame curls up its sides), a warm floor, a gauze as a mesh, the spirit burner's floors; a flame's plume and its vessel's merged. Picture. Stage 616: the spirit burner's floors and the merged plume; 616b the rest (one solver change) | M-L (renderer) | T-BURN-1 | R-BURN-1, R-LIQ-12 |
| T-BURN-12a | **A reflection reaches its own layer:** a reflected ray meets the things beside it, so a flame shows in glass and metal; no reflection after a reflection; a ray only refracted keeps Stage 114's rule. Picture; the GPU's and the compile cost first (the user, 2026-12-15) | M-L (renderer) | T-BURN-2 | R-BURN-1 |
| T-BURN-12b | **Light sources:** the room's ambient light the first of a list, flames the next (lamps and others later); a surface's scattered colour from every light it faces, beside what it passes, reflects and emits; lights too dim or far left out, by the frame's brightness; shadows if the cost allows. Picture (the user, 2026-12-15) | L (renderer) | T-BURN-12a | R-BURN-1 |
| T-BURN-13 | **Torches:** a propane hand torch held and pointed; an oxy-fuel torch, two valves and an oxygen cylinder, carburizing, neutral or oxidizing, its temperature with dissociation | L (lab, renderer, kit) | T-BURN-8 | R-BURN-4 |
| T-GLASS | **Glass working** (a track of its own, not yet written; the user, 2026-12-14): a wing-top, glass softened by its viscosity, tubing bent, sealed and drawn | XL | T-BURN-13; the tubing | — |

### T-SEP: separation in a field (`SEPARATION.md`; the user, 2026-12-12)

Approved as a track on 2026-12-12; each stage's scope is still the user's when it is taken. One law for everything
that moves in a field: drift by buoyant mass, with activity, against diffusion, so a true solution's continuous
gradient, a sol's atmosphere, settling grains and parting drops are its cases. A continuous gradient is a profile
inside a layer, cells where it is strong. Stage 316 lands before T-SEP-3, 411 before T-SEP-1, 413 before T-SEP-6.

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-SEP-0 | **The track:** `SEPARATION.md`, R-SEP-1 to 8, this table. Stage 418 (`docs/TDD_418_SEPARATION_TRACK.md`) | S | — | — |
| T-SEP-1 | **The field as a parameter:** one constant for standard gravity; a column's field (a0, w2) set by the lab each step; per-column laws read it, world-level ones keep the standard. Bit. Stage 420 (`docs/TDD_420_FIELD.md`): the kernel's laws; the lab's readers of a vessel's contents with T-SEP-3 | S | Stage 411 | R-SEP-1 |
| T-SEP-2 | **Holders:** a device holding several vessels (`held_by`, `held_at`; `Place::Held` with the centrifuge, T-SEP-3); a tube rack; centrifuge tubes; `load`, `unload`. Bit. Stage 423 (`docs/TDD_423_HOLDERS.md`) | M | — | R-SEP-4 |
| T-SEP-3 | **The bench centrifuge:** a swing bucket from data; rpm a closed form with its events; the field from the step's mean ω²; settling at any field, stable at any step; lid, imbalance (warns, trips), windage. Stage 468 (`docs/TDD_468_BENCH_CENTRIFUGE.md`): a Hettich ROTOFIX 32 A, Kynch's fronts by depth, CF1, knob W4 | L | Stage 316, T-SEP-1, T-SEP-2 | R-SEP-4 |
| T-SEP-4 | **A column read by height:** samples at a depth, a fractionator, a refractometer, a density meter; `settle_or_spin` (year 1). Stage 474 (`docs/TDD_474_COLUMN_READ_BY_HEIGHT.md`): a pipette drawn at its tip's height by the local profile, an Abbe refractometer and a density meter, a profile that keeps its field, `settle_or_spin`; the fractionator, pycnometer, turbidity and graduations later | M | T-SEP-3 | R-SEP-5, R-SEP-6 |
| T-SEP-5 | **Volumes that mix:** Redlich–Kister excess volumes for liquid pairs, concentration-dependent apparent molar volumes; partial molar volumes from one model; `partial_molar_volume` (year 2/3). Δ beyond resolution. Stage 427 (`docs/TDD_427_VOLUMES_THAT_MIX.md`): Redlich–Kister for ethanol and acetone with water, Pitzer's volume terms of 17 salts, the ions at conventional V°, knob V4 | M | — | R-SEP-2, R-Y3-PHYS (was T-AP-3's excess volume) |
| T-SEP-6 | **The head in layers:** a layer's pressure its head, P2 restated for a column (Stage 428: in its chemistry, P3, knob V5) | M–L | Stage 413 | R-SEP-7 |
| T-SEP-7 | **A column's potential energy in the ledger:** one booking a column a step on gravity's edge; Z1 widened. Stage 426 (`docs/TDD_426_COLUMN_WEIGHT.md`) | M | T-SEP-1 | R-SEP-7 |
| T-SEP-8 | **The solution's gradient:** the drift by total potential with activity (Scharfetter–Gummel); profiles inside layers; the sedimentation potential; a §18 invariant; `spin_a_solution`, `ethanol_rises` (year 2). Stage 444 (`docs/TDD_444_SOLUTION_GRADIENT.md`): the kernel (SD1, SD2, M9); the measured CsCl gate with T-SEP-10 (Stage 508); Stage 558 (`docs/TDD_558_SPUN_SOLUTIONS.md`): the two experiments; `mixing.brownian` for T-SEP-11 | L | T-SEP-5, T-SEP-6, T-SEP-7 | R-SEP-2, R-SEP-6 |
| T-SEP-9 | **The column drawn graded:** bands blended by their profiles; an index gradient bending rays. Stage 455 (`docs/TDD_455_COLUMN_DRAWN_GRADED.md`): the colour (each band a limited profile, a step kept where the column holds one); the rays bent by the index gradient their own stage, the user's choice (2026-12-14). Stage 460 (`docs/TDD_460_GRADED_RAYS.md`): the view's rays bent along the ray equation by an index graded within each band, a solution's index by its ions' measured molar refractions; a laser through a graded column a stage of its own (the user's choice) | M (renderer) | T-SEP-8 | R-SEP-5 |
| T-SEP-10 | **The ultracentrifuge:** its rotor, its scan; caesium and CsCl; a protein; sedimentation velocity and equilibrium, an isopycnic gradient (year 3). Part 1, Stage 508 (`docs/TDD_508_ULTRACENTRIFUGE.md`): the rotor, caesium chloride, `isopycnic`; part 2, Stage 546 (`docs/TDD_546_SCANNED_WHILE_IT_SPINS.md`): an analytical one's absorbance scan, haemoglobin, velocity and equilibrium | L | T-SEP-8, T-SEP-9 | R-SEP-4, R-SEP-5, R-SEP-6, R-Y3-PHYS |
| T-SEP-11 | **Floating and banding:** light grains rising by the law, a bead at its isopycnic height, a sol's atmosphere; `density_column` (year 1), `atmosphere` (year 3). Stage 485 (`docs/TDD_485_FLOATING_AND_BANDING.md`): the rising set, bands, FL1, `density_column`; the atmosphere left | S–M | Stage 316, T-SEP-8 | R-SEP-3, R-SEP-6 |
| T-SEP-12 | **Size classes:** several per solid; `size_by_settling`, `batch_settling`, `spin_law` (year 2). Stage 509 (`docs/TDD_509_SIZE_CLASSES.md`): the kernel's classes; Stage 513 (`docs/TDD_513_SIZES_SETTLE.md`): their settling, what a pour takes; Stage 522 (`docs/TDD_522_MIXED_SIZES.md`): a jar of several sizes, a cloud's top read, the three experiments | M–L | Stage 316 | R-SEP-3, R-SEP-6 |
| T-SEP-13 | **Two liquids part in time:** an emulsion's drops by the Kynch flux; shaking; a separating funnel; `emulsion` (year 1) | L | Stage 316, T-SEP-9; weighed with T-ORG-4 | R-SEP-3, R-SEP-6, T10 |
| T-SEP-14 | **Gas layers** (approved separately): the headspace as stacked gas cells | L–XL | T-SEP-7 | R-SEP-8 |

### T-FND, T-GEN, T-PACK: the general laws and the engine's packs (`GENERAL_LAWS.md`, `PACKS.md`; the user, 2026-12-14)

Approved as tracks on 2026-12-14; each stage's scope is still the user's when it is taken. Each row's scope is in
`PACKS.md` §9 (T-FND, T-PACK) and `GENERAL_LAWS.md` §5 (T-GEN). **Bit:** every digest stays; **Δ:** readings move,
shown for approval. What the sessions at work asked of the order is `PACKS.md` §10.

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-PACK-0 | **The tracks:** `GENERAL_LAWS.md`, `PACKS.md`, R-GEN-1 to 4, R-PACK-1 to 7, this table. Stage 466 (`docs/TDD_466_GENERAL_LAWS_AND_PACKS.md`) | S | — | — |
| T-FND-1 | Species by id (this is T-ORG-1) (Bit). **Stage 470** (`docs/TDD_470_SPECIES_BY_ID.md`): an id names a species everywhere, isomers by a `smiles` or a `form`, isomeric ions; group schemes go with the estimator that reads them (T-GEN-1, T-GEN-2), roles with T-FND-4 | M | — | R-PACK-2 |
| T-FND-2 | Tables loaded in play: datagen's parsing an engine library; ids owned; data keyed by id (Bit). **Stage 478** (`docs/TDD_478_TABLES_IN_PLAY.md`): the reader a library (`native/tables`), a lab opened on a set read in play through the C API; a set holds the build's species first until T-FND-4 | L | T-FND-1 | R-PACK-2 |
| T-FND-3 | Provenance: each value's class, source and pack; `estimated` and `licence` (with T-LIC-1) (Bit). **Stage 510** (`docs/TDD_510_PROVENANCE.md`) | M | T-FND-2 | R-GEN-2, R-LIC-1 |
| T-FND-4 | Roles, not names, in the core (Bit) | M | T-FND-1 | R-PACK-1 |
| T-FND-5 | Cost by what a cell holds, on a table ten times the size (T-CORE-2's rest) (Bit). **Stage 525** (`docs/TDD_525_COST_BY_WHAT_IS_HELD.md`): a step 1.07 to 1.15 times as dear, from 2.8 to 4.2 | M | — | R-GEN-4, R-CORE-2 |
| T-FND-6 | Rate laws and excess-Gibbs models behind interfaces, with their slopes (the interface parts of T-CORE-5 and T-CORE-7) (Bit). Part 1, Stage 552 (`docs/TDD_552_ACTIVITY_MODELS.md`): the activity models; part 2, Stage 574 (`docs/TDD_574_RATE_LAWS.md`): the rate laws; part 3, Stage 575 (`docs/TDD_575_CAPS_IN_PLAY.md`): the caps sized in play | L | Stage 463; before T-SEP-3 | R-PACK-3 |
| T-FND-7 | Processes, kinds of link and invariants as registries; a process declares itself to the guide (Bit) | M | Stage 463 | R-PACK-3 |
| T-GEN-1 | Estimators and their hold-out (Bit). **Stage 519** (`docs/TDD_519_ESTIMATORS.md`): sixteen methods for solids', gases' and dissolved forms' rows; the rest with the stages that read them | M | T-FND-3 | R-GEN-2, R-GEN-3 |
| T-GEN-2 | Phase siblings and molecular thermodynamics (Δ). **Stage 532** (`docs/TDD_532_PHASE_SIBLINGS.md`): every liquid freezes, boils and evaporates, ice gives its vapour to dry air. **Stage 582** (`docs/TDD_582_MOLTEN.md`): molten lead, zinc and aluminium; iodine and magnesium wait (its TDD's Open) | L | T-GEN-1 | R-GEN-1 |
| T-GEN-3 | Ionic solids on demand; anchors (Δ). **Stage 539** (`docs/TDD_539_SALTS_ON_DEMAND.md`): a salt by its measured solubility, its heat, entropy and precipitation made from it; 23 salts | L | T-GEN-1, T-FND-5 | R-GEN-1 |
| T-GEN-4 | Families I, the fast network; candidates screened, with a margin (Δ). **Stage 563** (`docs/TDD_563_FAMILIES.md`) | L | T-GEN-3, T-FND-6; T-LIQ-20 if taken | R-GEN-1 |
| T-GEN-5 | Families II, default kinetics (Δ) | L | T-GEN-4; Stage 463, T-CORE-6's rest, T-CORE-7 | R-GEN-1 |
| T-GEN-6 | Redox generalized: a metal in a solution as a mixed potential (Δ) | L | T-GEN-4 | R-GEN-1 |
| T-GEN-7 | Combustion: a fuel role; fuels as species (with T-BURN: T-BURN-3 lists methane, T-BURN-8 the other fuels) (Δ) | M | T-GEN-2 | R-GEN-1 |
| T-GEN-8 | Solutions without pair data (Δ) | M | T-FND-6, T-GEN-1 | R-GEN-1 |
| T-GEN-9 | Liquids without pair data; the stability test (with T-ORG-4, T-ORG-5) (Δ) | L | T-FND-6, T-GEN-2 | R-GEN-1 |
| T-GEN-10 | Optics defaults (Δ, the picture) | M | T-FND-2; Stages 457, 460 | R-GEN-1 |
| T-GEN-11 | The any-combination gate: the survey, the oracles, the blind survey (Bit) | M | T-GEN-4; T-PACK-7 | R-GEN-3, R-GEN-4 |
| T-GEN-12 | The player's side: names, the "estimated" mark, a level's rule, a new substance by formula (T-ED-6's fictional reagents) | M | T-GEN-4 | R-GEN-2, R-ED-3 |
| T-GEN-13 | Real gases: a cubic equation of state, the critical point, supercritical fluids; with vessels that hold the pressure (Δ) | L | T-FND-6, T-GEN-2 | R-GEN-1 |
| T-PACK-1 | `chem-pack/1`: the manifest, namespaced ids, the pack set as identity (Bit) | M | — | R-PACK-1, R-PACK-4 |
| T-PACK-2 | The bake (Bit) | L | T-FND-2, T-FND-3, T-PACK-1 | R-PACK-1, R-PACK-2 |
| T-PACK-3 | Patches (Bit) | S–M | T-PACK-2 | R-PACK-2 |
| T-PACK-4 | Gates as data (Bit) | M | T-PACK-1 | R-PACK-7, R-ED-5 |
| T-PACK-5 | The lab's registries (T-LAB-5's rest) (Bit) | L | — | R-PACK-2, R-LAB-1 |
| T-PACK-6 | Vessels and instruments as data (Bit) | M–L | T-PACK-5 | R-PACK-2 |
| T-PACK-7 | Knobs by layer (Bit) | L | T-PACK-2, T-FND-6, T-FND-7 | R-PACK-5 |
| T-PACK-8 | The plugin interface, `chem_pack.h` (Bit) | L | T-FND-6, T-FND-7, T-PACK-5 | R-PACK-3 |
| T-PACK-9 | The sandbox; the twin gate (Bit) | L | T-PACK-8 | R-PACK-3 |
| T-PACK-10 | The game cut into official packs; one move of `data/`; `engine_no_base` (Bit) | L | T-PACK-2, T-PACK-6 to 8, T-FND-4 | R-PACK-1 |
| T-PACK-11 | Rendering primitives, on T-REN-1 (Bit) | L | T-FND-2; Stages 441, 457, 460, 465; before T-REN-ZOOM's sixth stage | R-PACK-6 |
| T-PACK-12 | The standard and the pull-request automation | M | T-PACK-4, T-PACK-9, T-PACK-10 | R-PACK-7 |
| T-PACK-13 | The pack manager on the screen | M | T-PACK-2, T-PACK-7 | R-PACK-4, R-PACK-5 |
| T-PACK-14 | The proof (the halogens, T-Y1-6, as a pack; a first pull request); then per-pixel modules and migrations | M each | T-PACK-12 | R-PACK-7 |

### T-SMELL: smell (`SMELL.md`; the user, 2026-12-19)

Approved as a track on 2026-12-19 (Stage 592, `docs/TDD_592_SMELL_TRACK.md`): what the air smells like, shown around
the cursor and over the picture by one core mechanic (the airborne mixture to a point in smell space, to a few
parameters, to an animated look). The research comes first; the game's stages (T-SMELL-5 to 8) follow the user's
verdict under a plan of their own. The user's decisions: `SMELL.md` §9. What every stage keeps: `SMELL.md` §10.

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-SMELL-0 | **Stage 592.** The track written down: the survey (the game, the literature, the models and their data's terms), the plan | S (docs) | — | — |
| T-SMELL-1 | **Stage 593.** **Smell from structure:** `tools/smell/` with an environment of its own; the rows (fragrance sets, NIOSH's descriptions, thresholds) and their terms; a teacher (the best offline model) and a student on what the tables layer can count from a `Molecule`; the mixture's rule; three smell spaces compared; scored on molecules held out, inorganic ones apart, and on a lab panel never trained on | L (tools) | — | R-SMELL-1, R-SMELL-2 |
| T-SMELL-2 | **The looks:** a GLSL contract one function serves both modes by; eight looks (a flat swatch the floor), four pleasantness marks; rendered offline and on a page from one source; each parameter's reach measured; whether a picture's encoder carries any signal (go or no-go). **Stage 598:** a go for colour (AUROC 0.93 on eight published pairs, both encoders), not for round against spiky | L (tools) | — | R-SMELL-3, R-SMELL-4 |
| T-SMELL-3 | **Mappings and ranking:** six mappings (a null, shape alone, the literature, the user's two steps, end to end, both) by every look; cross-validated; a record and a report. **Stage 602:** every null last; the end-to-end mapping best at a smell's words (0.82 of held-out descriptions beaten, 0.64 from the structure), the literature's table best at the published matches; the blob leads the looks. **Stage 607 (`docs/TDD_607_SMELL_STILL_PICTURES.md`):** trained on one still picture against CLIP ViT-H/14 and scored by SigLIP 2, the shape asked alone; the ripples and the motes by the end-to-end mapping lead | L (tools) | T-SMELL-1, T-SMELL-2 | R-SMELL-3 |
| T-SMELL-4 | **The judge and the verdict:** a multimodal language model choosing between two (evaluation only); the blind gallery; the user's ranking; the findings. **Stage 603 (`docs/TDD_603_SMELL_VERDICT.md`):** the gallery (nine finalists on the lab panel, five parts), the verdict's ranking and the judge built and tested; the judge's cost said (5 to 23 dollars) and not sent; the user's verdict and go awaited | M (tools) | T-SMELL-3 | R-SMELL-3, R-SMELL-4 |
| T-SMELL-5 | *(after the verdict)* **The game predicts a smell:** the student an estimator when a table is made, its hold-out a record and a ctest; a `smiles` on every volatile species | M (tables, data) | T-SMELL-4 | R-SMELL-1 |
| T-SMELL-6 | *(after the verdict)* **The smell at a point:** the gases at a bench position and in a disc (the room, each plume), the mixture's smell point, the mapping; invariants | M (lab) | T-SMELL-5 | R-SMELL-2 |
| T-SMELL-7 | *(after the verdict)* **Cursor mode:** the panel with its look, mark and words; a level's limit; the screen reader | M (screen) | T-SMELL-6 | R-SMELL-5 |
| T-SMELL-8 | *(after the verdict)* **Overlay mode:** the look over the picture, a shader of the host's with a flat fallback | M-L (host, screen) | T-SMELL-6 | R-SMELL-6 |

### T-LIC: licence

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-LIC-1 | (Stage 510: the `licence` field, its check and the terms read; Stage 520: the three entries under restricted terms replaced; left: the two licences.) The code's and the data's licences chosen (the user's call); a `licence` field on every `data/sources.json` entry, checked by `data_sources`; each source's terms recorded; restricted datasets only as an optional download the game reads if present | S | — | R-LIC-1 |

### T-AP: analytical, physical, inorganic (`UPPER_YEARS_ANALYTICAL_PHYSICAL.md`)

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| — | Statistics: this is T-TOOL-1 | | | R-Y2-AN |
| T-AP-1 | Instrument-only spectra (approved by the user 2026-12-02): UV mode, high-resolution visible, FTIR (HITRAN); HCl/DCl, I₂, AAS, fluorescence | L | — | R-Y3-PHYS, R-Y3-INSTR |
| T-AP-2 | The plate chain: column and TLC of dyes, then GC, then HPLC | L | T-CORE-6 (a fast solve in each plate), T-CORE-11 (bands as profiles) | R-Y2-AN, R-Y3-INSTR, R-Y1-2 |
| T-AP-3 | Small physical-chemistry terms, each its own stage with a gate: excess volume (now T-SEP-5), viscosity mixing, Butler, Langmuir, measured dye spectra (particle in a box) | S each | — (Langmuir: T-CORE-5 and T-CORE-6, a surface's sites as a phase) | R-Y3-PHYS |
| T-AP-4 | Electroanalysis on Stages 110/139/140: ISE, CV, coulometry, Karl Fischer | M | Stage 110 | R-Y2-AN, R-Y3-INSTR |
| T-AP-5 | The pressure vessel: a gas cylinder, a bomb calorimeter, a Schlenk line | M | — | R-Y3-PHYS, R-Y2-INORG |
| T-AP-6 | Inorganic data: the nickel series and crystal fields, a Gouy balance | M | — | R-Y2-INORG |

### T-ORG: organic, biochemistry, polymers (`UPPER_YEARS_ORGANIC_BIO_POLYMER.md`)

| Label | Scope | Size | Needs | Meets |
|---|---|---|---|---|
| T-ORG-1 | **Species identity:** ids in equations, structure plus phase uniqueness, `smiles` and its parser in datagen. It is T-FND-1 of the packs' foundations (`PACKS.md` §9). **Stage 470** | M | — | unblocks R-Y2-ORG, R-Y3-BIO, R-Y3-POLY, R-ED-3, R-TOOL-3 |
| T-ORG-2 | Aqueous organic kinetics on existing laws: saponification, chromic acid, t-BuCl (Y modifier) | S–M | — (T-ORG-1 for isomers) | R-Y2-ORG |
| T-ORG-3 | Biochemistry I: Michaelis–Menten, Goldberg buffers, alkaline phosphatase, catalase, a polarimeter, sucrose inversion | M | T-ORG-1 | R-Y3-BIO |
| T-ORG-4 | The organic liquid phase: the liquid-mixture law, more liquid slots, UNIFAC, Cp(T); esterification, aspirin; boron | L | T-ORG-1, T-CORE-5 and T-CORE-6 (phases and models as data), T-CORE-7 (the rate laws' interface) | R-Y2-ORG, R-Y1-1 (53) |
| T-ORG-5 | Separation: partition across layers, extraction, recrystallisation, melting-point block, fractional and steam distillation, TLC and column as bands | L | T-ORG-4, T-CORE-6 (several liquids in one solve) | R-Y2-ORG, R-Y1-1 (53) |
| T-ORG-6 | Identification: FTIR, NMR, MS and UV-Vis as instruments | L | T-ORG-1, T-AP-1 | R-Y2-ORG, R-Y3-INSTR |
| T-ORG-7 | Polymers: repeat units and moments, the nylon rope, PS and PMMA, viscometry, slime's chemistry, Tg | L | T-ORG-4, T-CORE-2 (the moments' slot of state) | R-Y3-POLY |
| — | Deferred: nitration, SDS-PAGE, Bradford, amylase, DNA extraction, gel mechanics | | | |

## 3. Dependencies that set the order

- **T-GPU-1 comes early.** It is the only route to machines without compute (the web, Chromebooks, old PCs:
  R-TEACH-7). It also fixes today's blank bench on a machine without Vulkan or D3D12, and lets the probes run
  headless.
- **T-ORG-1 unblocks the most.** Organic, biochemistry, polymers, fictional reagents in packs (T-ED-6) and structure
  tools (T-TOOL-4) all wait on it. It changes no runtime behaviour.
- **T-TOOL-1 moves the goldens.** Repeatability noise is approved in principle (2026-12-02), with the seed that keeps
  sessions deterministic; the re-recorded goldens still come with their evidence. The analytical course rests on it.
- **T-LIC-1 comes before** any dataset with restrictive terms is used (T-ORG-6's spectra, T-ORG-4's thermodynamics).
- **T-ED-1 makes everything after it safer.** Strict loaders catch typos in every later bench, including T-Y1's.
- **Stage 110 (landed) gated** T-Y1-10 and T-AP-4, which are open now.
- **A stage that touches the kernel stands on the redesign** (`REDESIGN.md` §5; the user's rule): the knobs on
  T-CORE-8, the organic liquid phase and chromatography on T-CORE-6, the membrane and Graham's law on T-CORE-8,
  the brim's overflow and its coat (T-LIQ-4) on T-CORE-8. T-LIQ's other stages touch no kernel.
- **T-DEV-1 comes before T-TOOL-1's noise.** Results held within resolution make that re-record, and every Δ stage's,
  a table to read.
- **T-KNOB-3 feeds** a shadow lab's side by side (drawn as T-COM-4 draws two replays), the trust page's measured
  reasons, and the report's attribution.
- **The packs' foundations come under much else** (`PACKS.md` §9): species by id (T-FND-1, which is T-ORG-1), tables
  loaded in play (T-FND-2) and the interfaces (T-FND-6, T-FND-7). After T-PACK-10 a new content stage lands as a pack.
- **T-COM-1 comes first in the community track.** The library, the side by side and packs all read a level's
  identity from the journal.

## 4. A suggested first sequence

1. **Small and independent**, so they can start at once and in parallel:
   - T-Y1-1;
   - T-EXP-1;
   - T-ED-1;
   - T-GPU-1.
2. **Then:**
   - T-TOOL-1, with its golden approval;
   - T-EXP-2 and T-EXP-3;
   - T-ED-2 and T-ED-3;
   - T-GPU-2;
   - T-ORG-1;
   - T-KNOB-1, once T-CORE-8 has landed (`REDESIGN.md` §5).
3. **Then** the rest of M1 and M2, track by track, as sessions are free.

## 5. Sharing the work between sessions

The tracks touch different layers, so they suit separate sessions:

| Layer | Tracks |
|---|---|
| Renderer and host | T-GPU, T-REN, T-Y1-5 |
| Core | T-CORE (two lanes: `REDESIGN.md` §5); then T-KNOB-1 and T-KNOB-2, T-ORG-1 and T-ORG-4, T-Y1-3 and T-Y1-4, T-AP-2 |
| Lab and screen | T-ED, T-EXP, T-COM, T-LAB |
| Data stages | T-Y1-6 to T-Y1-9, T-AP-3, T-AP-6, T-ORG-2 |

Each stage takes its number and confirms it with the peers when it starts. Electrochemistry (139, 140) and
simulation speed (132, closing with its gate entry) are held by other sessions; the redesign's first stages are 146
to 149.
