# TDD 1494: wires: routed round what stands, coloured by meaning, a sensor's probe on its wall

**Track:** Wires (agreed with the user 2026-12-21; `~/Library/Caches/chem-game-v2/inbox/user-tracks-2026-12-21.md`, line 10:
"wires ... simplified 2D visualizations"). GAME_SPEC §13 (Leads, Signals), §12.3 (a wire's body), §12.8 and §18 SM1, a new
§18 WR1. Prepared 2026-12-25 (design, this document, failing tests); built from 2026-12-26.

## The request

Wires of plastic, coloured by what they mean. A sensor's wire ends in a probe on the vessel's wall, tilted to the wall's
slope. Paths found by themselves, in 45-degree directions, round what stands on the bench with margins; where two cross
they bump apart in depth; the player can adjust a path. A simplified 2D picture, not a realistic 3D cable.

Project rules it keeps: everything physical is drawn through the optics (an insulation's colour is its dye's spectral
reflectance, each number in `data/sources.json`, fetched data in `docs/DATA_SOURCES.md` with a gate test); one general
mechanism (every kind of wire routed by one router); the lab never calls libm (`chem::portable`, integer costs); SM1
(nothing on the bench changes at once); frame cost measured (`shader_budget`, `shader_compiles`); the screen tested at a
person's pace; the user judges the look first, from a mock-up, before any drawing code.

## Today's wires (main at 5e6c022252)

Five things on the bench are wires, each drawn its own way, none routed:

| What | Drawn | Where |
|---|---|---|
| A lead (Stage 110: electrode, multimeter, supply, LED, resistor) | 6 bars along a parabola sagging between its ends (sag 6 px + 6 % of the span), 3 px wide; `lead_red` where a red jack is an end, else `lead_black` | `native/game/src/ui_compose.cpp:2950-2986` (`lead_end` 2952, the loop 2974) |
| A part's signal wire (§13.3) | one straight bar, 2 px, surface `wire` | `ui_compose.cpp:4395-4404`; its ends `out_point`/`in_point` (`ui_paint.cpp:102`) |
| A rig (a part onto a control) | one straight bar and a knob, surface `rig` | `ui_compose.cpp:4405-4412`; `rig_ends` (`ui_paint.cpp:134`) |
| A monitor's sensing line | one dashed bar (`SENSE_DASH`, `ui_impl.hpp:184`), surface `sense` | `ui_compose.cpp:4414-4421`; `sensing_ends` (`ui_paint.cpp:119`) |
| A spectral viewer's cable | 6 bars sagging from the probe's handle to the viewer's port, surface `probe_cable` | `ui_compose.cpp:2913-2941` |

Flat over the pass (the screen's, not the lab's): a lit or a carried-signal wire's highlight and the circuit panel's wires
(`ui_paint.cpp:159-183`), a wire or a sensing line in hand (`ui_paint.cpp:184-190`). A lead begun by a click:
`ui_leads.cpp` (`press_lead`, line 9).

The lab's side: `lead`, `unlead` (`lab_commands.cpp:89-92`, `Lab::Impl::cmd_lead` at 2572); `Lab::Impl::Lead {a, b}`
(`lab_impl.hpp:2662`); `LabView::leads` (`lab.hpp:896`), `LabView::wires` (902), `rigs` (903); saved as `[a, b]` pairs
(`state_tables.cpp:2064-2084`, since 110). `Wire {from, to}` (`signals.hpp:104`). A lead is a metre of 0.5 mm² copper
(`data/instruments.json:16`; GAME_SPEC §13 "Leads", line ~7184): its resistance does not depend on how it is drawn, and
will not.

The surfaces: `data/optics/media.json` `wire` (475, flat 0.08), `sense` (478, a 530 nm band), `rig` (488, 460 nm),
`probe_cable` (600), `lead_red`, `lead_black` (608-609); their long-wave emissivities 0.95 (749-757, Fluke's plastic;
`test_measured.cpp:402`). `lead_red`/`lead_black` are "calibrated ... as drawn" (`data/sources.json:409`): no measured dye.

The shader draws a bar as every place within half its width of a segment, its ends round (a capsule:
`native/game/shader/optics_pixel.glsl:460-476`), opaque, lit by the room's light (1606-1612). Runs that meet at a corner
therefore join with no seam: an octilinear route is a chain of bars with nothing new in the shader.

What does not exist: any routing, any notion of an obstacle for a wire, a wire's depth order, a wire's adjustment, a
probe on a wall (a monitor senses with a dashed line to the vessel's middle).

### Battery step 5's SM1 row

`bench/smooth/battery.json`: step 5 ("Through a resistor"), "the screen's own", 2 frames, eye 131.6, 7 tiles. In step 5
the player takes the LED's two leads off and puts three on (resistor to copper2, resistor to the meter's mA, com to
zinc1). Each `unlead` takes `view.leads`' pair away and the next compose has no bars for it: six bars gone in one
frame. Each `lead` adds six bars whole. A lead's bars are made with `who = a + ":" + b`, which is no item: SM1 attributes
the tiles to "the screen's own". The design below draws a lead made as grown from its first end, a lead taken off as
drawn back into it, and a route changed (the resistor's landing re-routes what passes by it) as blended, all over
`shown_s` of the screen's clock: no frame changes a wire at once, so the row goes (the stage's own `smooth-check
ID=battery` and its record without the row). Step 7's row (131.6, 5 tiles, the screen's own) is likely the lead on
zinc1 as the rod is lifted out (its end jumps with the rod); the stage's walk tells, and if it is, it goes too.

## The design

### One router (`lab/wires.hpp`, pure geometry, as `lab/tubing.hpp`)

- **The plane:** the bench's, cm (x from its left edge, z up from its lowest row's foot), as `tubing::Point`. What
  stands is a list of `Box`es (each item's outline as drawn, divided by the bench's px per cm: a vessel's, an
  instrument's, a part's face, an electrode's rod). The bench's floor is z = 0: no route goes under it.
- **The graph:** an octilinear grid at `pitch_cm` (proposed a quarter of a square, 0.85 cm: 224 by 120 nodes on a
  56 by 30 bench). A node is free when it is at least `margin_cm` from every box (proposed 1.0 cm). A state is (node,
  heading came in by), 8 headings; moves to the 8 neighbours, turns of 0, 45 and 90 degrees only (no hairpins).
- **Costs, integers:** a straight pitch `straight` (70), a diagonal `diagonal` (99; 99/70 = 1.4143), each 45 degrees
  turned `turn` (20): a route is short and has few bends, the same on every platform, no `sqrt`. An edge already used by
  a wire laid before costs `straight` more, so wires lie side by side a pitch apart rather than on top of each other.
- **Search:** A* with the octile distance (integer) as its heuristic (admissible, consistent); ties broken by f, then g
  greater, then the node's row, column and heading's number: deterministic. Routes are found in the order the wires were
  laid (the save's order), each seeing the ones before.
- **Ends:** an `End` is a terminal and the way a wire leaves it (`Heading`: a rod's clip up, a meter's jack down out of
  its face, a part's port to its right, a sensor's probe out from the wall). The first `stub_cm` (proposed 1.0 cm) go that
  way whatever stands there (a terminal is on its own body); from the stub's end the nearest free node whose join is
  clear. A place off the grid (a stub's end, a via) is joined to a node by at most two runs, one diagonal and one
  straight (any two places can be joined so), so every run of a route, the stubs too (each along its heading), is at a
  multiple of 45 degrees. The stubs are the only runs WR1's margin does not hold.
- **Vias:** the player's places, in order; the route is A* from end to via to via to end, through each exactly (joined to
  the grid as an end is). A via within a margin is
  taken at the nearest free node (ties by the order above): warned in its tip, never refused (the user's rule: warn,
  don't refuse).
- **Simplified:** consecutive runs of one heading merged; the route is its corners.
- **None found** (an end shut in): `found` false, drawn straight from stub to stub, and WR1 names it (a red check in a
  test, the error ledger in a walk).
- **Cost:** routes are made again only when their key moved (the ends, the boxes, the vias, the order: a hash), not
  every frame. What is carried is no box, and a wire with a carried end is drawn straight from its fixed end's stub to the
  carried end while it is carried (cheap, and the hand's picture moves anyway); on landing the route is found and blended
  in. A* on this grid with an open bench visits a few hundred states; a crowded bench some tens of thousands (to be
  measured: the stage's `times` row for compose on battery, galvanic_cell and nernst).

### Crossings and depth

`crossings(routes)`: each pair of runs (not stubs) that cross, once, the later laid `over`. `layers(routes)`: as
`tubing::layers` (`tubing.hpp:71`): 0, the bench's plane, for a wire that crosses none; else the lowest of FIRST_LAYER
to LAST_LAYER not held by one laid before that it crosses. A wire's bars are at its layer (the pass's `OpticsBody::layer`:
nearer the eye, drawn over what is behind, its shadow and its parallax the pass's own). Open question 3 asks whether the
user wants a visible hop at each crossing as well (a local bump: the over wire's run split there, the middle a bridge
nearer the eye, as a tubing's bridge, `OpticsBody::layer_to`).

### The player adjusts a path

- **Gesture** (`ui_leads.cpp`, beside `press_lead`): press on a wire's run (a bar's hit: within its width plus 4 px) and
  drag; the run follows the hand as a via at the hand's place (snapped to the grid), the route found again each frame
  the via moves a node (a single A* with one via: the drag is the only change). Let go: the via is inserted among the
  wire's vias by where along the route it was taken. A double-click on a wire takes its vias away (routed by itself
  again). Keyboard (a11y): a wire is a stop; arrows move its last via a pitch; Delete clears its vias.
- **The lab:** a command `route {a, b, via: [[x, z], ...]}` (cm, as tubing's points) sets a lead's vias; `via: []`
  clears them; refused for no such lead (the lab cannot know the screen's boxes, so a via in a margin is the router's to
  move, not the lab's to refuse). `unlead` takes its vias with it. Sub-stage C does the same for a signal wire and a rig
  (`wire`/`rig`'s `via`).
- **Saved:** a lead with vias saves as `[a, b, [[x, z], ...]]` (`state_tables.cpp:2064`, `since(1494)`); with none, as
  before (`[a, b]`): no save of today changes, no digest of today moves. The journal holds the `route` commands as every
  command: a replay draws the same routes (deterministic router, same boxes).

### SM1: a wire changes over frames

Each wire on the screen keeps what it was drawn as (`Ui::Impl::WireShown`, by its `who`): its polyline drawn, its target,
and the screen's clock when the target changed (as `Support`, `ui_impl.hpp:1745-1758`, `UNFOLD_S`):

- **Made:** `grown(route, share)`: the first share of its length from the end named first (the end the player clicked
  first): the lead runs out of the jack along its route.
- **Taken off:** `grown(was, 1 - share)`: drawn back into its first end, then gone.
- **Re-routed** (something landed, a via moved, an end's thing stood elsewhere): `blend(was, now, share, samples)`:
  both taken at `samples` places equally spaced along their lengths, each place moved from the one to the other.
  In between, a run need not be at 45 degrees: WR1 holds of routes, not of frames in motion.
- `share = shown_share(seconds)`: 0 to 1 over `shown_s` (proposed 0.25 s, `UNFOLD_S`'s), smoothstep (3t² − 2t³), so at
  60 Hz no frame moves it by more than a tenth: SM1's ramp, never a step.
- The frame's bars: the shown polyline's runs, each a bar (so a blended wire has up to `samples` − 1 bars: `samples` is
  16, and a settled route has its corners' count, typically 3 to 6, which is the 6 a lead has today).

### A sensor's probe on its vessel's wall

A sensor's wire (a monitor's sensing line; sub-stage B) ends in a probe: a small slab (1.2 by 0.4 cm, `probe_head`'s
surface), touching the vessel's outside at the height it senses (the liquid's middle where there is one, else 0.4 of the
vessel's height: open question 4), on the side nearer the part's port, its long axis along the wall: tilted from upright
by `atan(dr/dy)` of the outside's radius there (`glass::Vessel::radius_outside`, `glassware.hpp:70`; `chem::portable::atan`),
`OpticsBody::angle` about its contact point. `wires::on_wall(vessel, height)`. The wire leaves the probe outward
(its End's heading the wall's normal, snapped to the nearest of the 8). A conical flask's probe leans in; a beaker's
stands nearly upright. The viewer's probe (Stage 42) stays a ring on the vessel's face (it reads a disc of the picture);
its cable is routed as a sensor's wire.

### Colours by meaning (materials)

Every wire is PVC-insulated copper, drawn as its insulation: an opaque bar, its dye's spectral reflectance, long-wave
emissivity 0.95 (Fluke's plastic, as every plastic of the lab).

| Meaning | Which wires | Colour | Surface |
|---|---|---|---|
| Positive | a lead with a red jack at an end (a meter's v or mA, a supply's pos, an LED's anode) | red | `lead_red` (Stage 110's, kept) |
| Negative | a lead with a black jack (com, neg, an LED's cathode); and, until the user says (question 1), a lead rod to rod | black | `lead_black` (kept) |
| Ground | none on the bench yet (no terminal is earth): reserved for a supply's earth if one comes | green and yellow | `wire_ground` (new) |
| Signal | a part's wire and a rig (§13.3) | proposed yellow | `wire_signal` (replaces `wire`, `rig`) |
| Sensor | a monitor's sensing wire, a viewer's cable | proposed grey | `wire_sensor` (replaces `sense`, `probe_cable`) |

`lead_meaning(a, b)` from the jacks' names (`jack_at`'s red flag, `ui_kinds.cpp:45-113, 177`): one table of which
jack is red, shared by the screen and the router, no special case per kind. Its dyes: a measured diffuse reflectance of
coloured PVC (or of its pigment, iron oxide red, carbon black, a yellow and a green) to be found and fetched (candidates
to check: the USGS spectral library's man-made materials, the ECOSTRESS library's; the stage reports what they hold),
documented in `docs/DATA_SOURCES.md`, with a gate test at the source's own conditions; where none is found, a calibrated
row declared as Stage 110's are, its colour named by `colour_named` as the user judged it (the question goes with the
mock-up). The dashed sensing line ends: a sensor's wire is a wire.

### Drawn as bars, not as path vessels

A tubing is a path vessel (`tubing.hpp`, `OpticsTube`): traced glass holding slugs, a tube tracer per pixel, a body set of
its own. A wire is opaque and holds nothing: GAME_SPEC §12.3 already names its body a bar. So a wire is a chain of bars:
no new shape, no shader change in sub-stages A and B, so `shader_compiles` and `shader_budget` do not move. What it shares
with tubing is the layers' rule (`tubing::layers`) and the plane's coordinates. Sub-stage C may give the bar a round
look (across it, the room's light by the cosine of a cylinder's normal: a shader change, measured then, and the user's
call: question 5).

### Frame cost

- Bodies: a settled route is a bar a run (3 to 6 on the benches with leads: the six a lead draws today), so the count
  against `MAX_BODIES` (256) and the 31 a 40 px square lists stays as today; while a wire blends, up to 15. The side-by-side
  cost keeps wires from piling into one square.
- CPU: routing on change only (the key); measured as compose's time on battery, galvanic_cell, nernst, electroplating
  (`make records`' times rows: a moved reading within its resolution remade, beyond it listed for approval).
- GPU: no shader change (A, B): `shader_budget`, `shader_compiles` unchanged, checked by their gates.

## Invariant: WR1 (GAME_SPEC §18)

| WR1 | Every wire on the bench is routed clear (Stage 1494; `lab::wires::check_WR1`, `lab/wires.hpp`): each route found has every run past its stubs at a multiple of 45 degrees (to 1e-9 cm across its length) and keeps `margin_cm` from every standing box; a route not found is named. Held of settled routes (not of frames in motion, SM1's); checked in compose's debug builds and by the walks. **Self-test:** fires on a corner moved into a body's margin, on a run at no multiple of 45 degrees, and on a route not found; holds of routes the router found | margin_cm, 1e-9 cm | 1494 |

Its self-test is `wires: WR1: ...` below (the corrupted route is the router's own with one corner moved).

## Sub-stages

Too much for one stage; three, each landing alone:

| Sub-stage | What | Moves |
|---|---|---|
| **1494 (first)** | `wires.hpp`'s router, WR1, crossings and layers, SM1's grown/blend; leads routed and drawn by it (`ui_compose.cpp:2950-2986`), their changes over frames; `route {a, b, via}`, saved; the drag gesture on a lead; `data/instruments.json`'s `wire` knobs | the pictures of benches with leads; battery's SM1 row gone |
| 1495 | signal wires, rigs, sensing lines and viewer cables routed by the same router; the sensor's probe on the wall (`on_wall`); the meanings' new dyes (Signal, Sensor, Ground) and their data rows | the pictures with parts, monitors, viewers |
| 1496 | vias on signal wires and rigs; a local hop at crossings and a round look, if the user wants them (questions 3, 5) | by the user's answers |

The failing tests are written for all three (geometry is one header); the first sub-stage makes those of the router, WR1,
crossings, SM1, the knobs, the lead meanings (Positive, Negative) and the lab's `route` pass. A stage lands with all its
tests green (the regression policy), so the probe's test and the meanings' surfaces' half (the new dyes) move to the
second sub-stage's branch, renamed `(Stage 1495)` with its claimed number (`make claim`), before the first is asked; they
are written here so the whole design is read in one place.

## Tests (all `native/tests/game/test_wires.cpp`, lab_tests)

| Test | Why it fails today |
|---|---|
| `wires: a routed wire's runs are each at a multiple of 45 degrees and keep the margin from every standing body: from a jack on the bench's left to a rod's clip on its right, round the beaker between (Stage 1494)` | `route` is a stub: no route, `found` false |
| `wires: a route is the same asked twice and with its boxes in another order; with nothing between two level ends facing each other it is one straight run (Stage 1494)` | as above |
| `wires: through a player's via in order; a via within a box's margin is taken at the nearest place clear of it, not refused (Stage 1494)` | as above |
| `wires: WR1: holds of routes found clear; fires on a corner moved into a body's margin, on a run off the 45 degrees, and on a route not found (Stage 1494)` | no route to hold it of; `check_WR1` never fires |
| `wires: crossings: two routes that cross as an X cross once, the later laid over; their layers are the lowest free, in the order laid, and one that crosses nothing is in the bench's plane (Stage 1494)` | `crossings` finds none; `layers` gives -1 |
| `wires: SM1: a change of route is drawn over frames: grown from its first end by its share of length, blended from what was drawn, its share smooth over its time and never more than a tenth in a frame at 60 Hz (Stage 1494)` | `grown` and `blend` give the route whole at once; `shown_share` is 1 at once (today's step) |
| `wires: the router's knobs are the data's: a positive pitch, margin and stub, a diagonal's cost within 1 % of a straight's times the root of two, a change drawn over a positive time (Stage 1494)` | `data/instruments.json` has no `wire`; `knobs()` is all nought |
| `wires: a lead's colour by its meaning: a red jack's end positive, a black jack's negative; each meaning its own insulation, each a plastic of the long-wave table (Stage 1494)` | every lead Negative; one surface, `wire`, for every meaning; `wire_ground`, `wire_signal`, `wire_sensor` are not in `media.json` (1495) |
| `wires: a sensor's probe on a vessel's wall: on its outside at the height asked, tilted to the wall's slope there; a conical flask's leans in, a beaker's stands upright (Stage 1494)` | `on_wall` gives r 0 and no tilt (1495) |
| `wires lab: a lead's route set by the player (route, its vias in cm) is saved with it and loaded the same; set to none it is routed by itself again and saves as before; a lead off takes its vias with it (Stage 1494)` | no `route` command: refused |

Added while building (not written tonight: they need the compose's bodies, which no test reads yet; the build adds an
accessor, `Ui::wire_bodies()`, or reads `body_who`):

- `wires screen: at a person's pace, battery's step 5: no lead appears or vanishes at once: each frame's leads' drawn length changes by at most a tenth of a lead (Stage 1494)` (the user-found SM1 row, frame by frame).
- `wires screen: at a person's pace, a lead's run dragged up three squares is routed through where it was let go, and the save holds its via (Stage 1494)`.
- `wires screen: on every bench with leads, every lead's settled route holds WR1 against the items as drawn (Stage 1494)`.
- `smooth: battery is walked with no row in step 5` (the stage's `smooth-check ID=battery`; the record remade without it).

The stub (`native/game/src/wires.cpp`) answers nothing so that lab_tests links and these fail; it is the only code the
preparation adds. Syntax-checked tonight; lab_tests not built (the five-minute rule).

## Records it moves

- **Verify digests:** none (a lead without vias saves as before; routing is the screen's).
- **Pictures** (O4 screenshots, pass digests, carry studies) of every bench that shows a lead: battery, galvanic_cell,
  nernst, electroplating, iodide_electrolysis (and any puzzle or play that leads: `grep -l '"lead"' data/plays data/puzzles`
  at build: `battery`, `galvanic`, `iodide` plays). The look is the user's (the mock-up first, then the stage's LOOK).
- **SM1:** `bench/smooth/battery.json` loses step 5's row (and step 7's if it was the lead); every walked experiment with
  leads walked once on the final commit.
- **Times:** compose's rows on those benches (routing); pace none expected (the lab's steps do not change).
- 1495 moves the pictures with signal parts, monitors and viewers (the demo bench, `lab.json`), and `test_measured.cpp:404`'s
  list of plastics gains the new surfaces.

## Mock-up plan (before any drawing code)

1. Build only the router (`wires.cpp`, its geometry tests green, no screen change).
2. `chem_tool bench battery` at step 5's end (after its play to step 5, `data/plays/battery.json`) gives the items'
   rectangles; a script (`tools/wires_mockup.py`, kept out of the game) draws the bench's outline boxes and the routed
   leads (the router's own output via a small `chem_tool wires` dump) as an SVG, in three margins (0.5, 1.0, 1.5 cm) and
   the proposed colours, beside today's screenshot of the same moment.
3. `make ask KIND=question` with the SVGs and today's picture: LOOK, the questions below, what is left out (no shading,
   no hops). Wait for the answer; then the drawing.

## Open questions for the user

1. A lead that joins two rods (a series link, copper1 to zinc2): which colour? (Proposed black: a test lead's other
   colour; or a third, neutral.)
2. Signal yellow and sensor grey: right, or other colours? Should ground (green and yellow) be kept for later, or dropped
   until a terminal is earth?
3. At a crossing: is the over wire drawn in front enough, or do you want a visible hop (a small bump or a gap in the
   under wire, as on a circuit diagram)?
4. A sensor's probe: at the liquid's middle, or at a fixed height on the wall (and on the side nearer its part)?
5. Wires flat (one colour across) as today's leads, or shaded round (a lighter line along the middle)?
6. Margins: is 1 cm round what stands right (the mock-up shows 0.5, 1 and 1.5)? Should wires also keep apart from each
   other by more than a pitch?
7. Adjusting: drag a run to add a via, double-click to reset: enough, or do you want to move a via once placed, and to
   remove one by one?

## Where it goes (files and functions)

| Piece | File, place |
|---|---|
| The router, WR1, crossings, layers, grown, blend, shown_share, meanings, on_wall | `native/game/include/lab/wires.hpp` (new, declared), `native/game/src/wires.cpp` (stub now) |
| The router's knobs | `data/instruments.json` (a `wire` entry beside `lead`, line 16), its row in `data/sources.json` (design numbers declared, `docs/DATA_SOURCES.md`); read by `wires::knobs()` as `instruments.cpp` reads `lead` |
| Leads drawn by routes | `native/game/src/ui_compose.cpp:2950-2986`: `lead_end` gives each end and its heading; the boxes from `drawn(i)` of what stands (not carried, not in panels), over the bench's px per cm (`ui_impl.hpp`'s `glass_px_per_cm`); the loop draws the shown polyline's runs as bars at the wire's layer |
| What each wire was drawn as | `native/game/src/ui_impl.hpp`, beside `Support` (1745-1760): `struct WireShown { std::vector<wires::Point> was, now; double since; bool going; }`, `std::map<std::string, WireShown> wires_shown`; routes cached by key |
| Signal wires, rigs, sensing lines, viewer cables (1495) | `ui_compose.cpp:4395-4421`, `2913-2941`; the flat highlights over them in `ui_paint.cpp:159-190` follow the same polyline |
| The sensor's probe (1495) | `ui_compose.cpp:4414-4421` (`sensing_ends` `ui_paint.cpp:119` gives the vessel and its height); a `thing(..., OpticsBody::Slab, ...)` with `angle`, `pivot_x/y` (`optics_scene.hpp:524`) |
| `route {a, b, via}` | `native/game/src/lab_commands.cpp:89-92` (a row `{ "route", &Lab::Impl::cmd_lead, 0 }`), `Lab::Impl::cmd_lead` (2572); `Lab::Impl::Lead` gains `std::vector<std::array<double, 2>> via` (`lab_impl.hpp:2662`); `LabView::lead_vias` (`lab.hpp:896`) |
| Saved | `native/game/src/state_tables.cpp:2064-2084`: a third element when vias exist, `since(1494)`; the schema's own (`data/schema`) |
| The gesture | `native/game/src/ui_leads.cpp` (`press_lead`, line 9: a press on a wire's run begins a drag; let go, `route`); a11y stops in `ui_a11y.cpp:615` |
| Meanings' surfaces | `data/optics/media.json` (475-609; emissivities 749-757), `data/sources.json:409` and new rows; `native/tests/test_measured.cpp:404` |
| WR1 | `GAME_SPEC.md` §18 (a row after SM1, line 11314); GAME_SPEC §13 "Leads" (~7184) a paragraph on routing and vias; §12.3's table (5418) "a wire: a chain of bars along its route" |
| Records | `bench/smooth/battery.json`; the pictures' records listed above |

## Docs at the land

This TDD's results (what was measured: route times, bodies a frame), a CHANGELOG entry, `docs/ARCHITECTURE.md`'s lines
(the map names `wires.hpp` already), GAME_SPEC §13 and §18 WR1, `docs/DATA_SOURCES.md` for the knobs and the dyes.
