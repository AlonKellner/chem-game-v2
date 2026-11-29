# TDD 95: A tube is a vessel (Stage 95)

## The request

The user (2026-11-28): "Tubing should be a vessel, with layers and all the related simulated expectations from any
other vessel." Not vertical; "layers split along its length"; "movement along the tubing is by the pressure
difference at the ends"; all layers move, "the liquid front moves visually"; "The weight of the tube contents and
their orientation should affect the pressure at the ends, so situations like siphoning will work as expected."
Rigid tubing (glass) first. This stage is the core alone: no picture (96), no bench gesture (97).

Worked on branch `stage-95`, started from `stage-94` (awaiting its sign-off), in the worktree directory still
named `.claude/worktrees/stage-89`.

## The design

### A path (`chem/path.hpp`, pure)

Vertices in 3D, metres (z up, over the bench's datum), a fillet's radius at each inner vertex (0: a sharp corner,
taken as a quarter turn of the least radius), one bore and one wall. Straight runs and arcs. Gives: its length;
at an arc length s the point, the tangent and the height z(s); the volume to s (bore area times s); the number of
turns passed between two arc lengths (for a turn's loss). Presets: a straight run, an L, a U, an inverted U (a
siphon). Any polyline with fillets is a path; a helix and a hanging chain are Stage 98's.

### Slugs

- A tube's contents are **slugs**: cells in order along its path from its end a to its end b, each a sealed rigid
  cell (`CellMeta::slug`, its tube and its place kept by the world) whose volume is the span of the bore it fills.
  The slugs fill the tube exactly: the sum of their volumes is the tube's (new check, V4).
- Neighbours are joined by **run edges** (`Edge::run`): no gas path, nothing crosses but work as the interface
  between them moves, heat by conduction and what is dissolved by diffusion (the column's rules, over the bore's
  area and the two half lengths).
- Lagrangian: a slug keeps its matter; where it lies is the volumes before it. So a front moves as the matter does
  and nothing is smeared along the tube by the step.
- From the column (`strata.cpp`), reused: alike neighbours merge (same phase, temperatures and compositions within
  the column's contrast); conduction and Fick's diffusion between neighbours. Not reused: gravity's sorting between
  cells (a slug fills the bore: plug flow).
- **A slug that holds a gas and a liquid** after its fast equilibria (it boiled, or its vapour condensed) is sorted:
  its gas becomes a slug of its own at its higher end (by the path's heights at its two ends), its liquid the
  other. Solids ride in their slug.
- At most 16 slugs a tube: past that the two most alike neighbours merge.

### Each slug has its own pressure

In the closure (`closure.cpp`) every slug is a node: its pressure (at the middle of its span) an unknown, its
residual the room its span gives less the room its contents need there, as any sealed vessel's.

- **An interface** between slugs k and k+1 moves a volume `v` in the step (toward b positive: k grows, k+1
  shrinks), the root of

      P_k - P_k+1 = D_k(v) + D_k+1(v) + rho_k g (z_i - z_k) + rho_k+1 g (z_k+1 - z_i) + give v

  `D`: each slug's friction over its half next to the interface, at its own density and viscosity; `z_i`, `z_k`:
  the heights of the interface and of the slug's middle (the weight of each half over its rise; a gas's weight
  left out, as Stage 94); `give`: what the move itself takes off the drive (the stabilising part of d(weights)/dv
  from the path's slope at the interface and at the two middles), so a U-tube settles without passing level at any
  step's length.
- **A slug's friction is its share of the law Stage 89 gives the whole tube.** With F(s) = 64 x(s) + N12(a(x(s)),
  c + t(s)) the loss in velocity heads from the tube's inlet to a distance s along it (Stage 89's piece, without
  its expansion: x = s / (D Re), a Shah's developing excess, c the contraction at the inlet, t Churchill's friction
  over Poiseuille's), a stretch from s1 to s2 takes F(s2) - F(s1) at its own fluid's Reynolds number; each quarter
  turn in it a loss of its own (a measured coefficient: sourced and gated). The inlet is the end the stretch's own
  flow comes from. A tube holding one fluid end to end is Stage 89's conduit to the bit of its sum; `conduit.hpp`
  gets the stretch's law (`stretch_drive`).
- **At an end** the tube meets a vessel's port (Stage 94: a height, a head) or the room, or is closed. Given the
  pressures:
  - outward (the end slug's pressure and weight over the port's): the end slug's matter crosses to the vessel, by
    its half's friction and the expansion into the vessel; if all of it goes, the rest of the step's flow is the
    next step's (the next slug is then the end slug);
  - inward, what stands at the port alike the end slug: it joins the end slug;
  - inward, unlike (air into water, hot into cold): it begins **a new slug** at the end. Within the step it has no
    length and so no pressure of its own: it stands at the interface's pressure (the end slug's and its half's
    friction and weight), takes the room its contents need there, and the old end slug's span gives that room up.
    It is a cell from the step's end on.
- A slug emptied within a step is removed (its cell retired from the tube, kept for reuse).
- **Where a liquid slug's own weight takes its highest point under the pressure it can stand** (its saturation
  pressure where its liquid has a vapour; nought where it has none), its highest part is split off as a slug of
  its own, whose pressure is then that point's: it boils by its own fast equilibrium, or stands at nought with a
  void (Stage 88's third state). So a column closed at its top stands as high as the room's pressure holds it:
  10.33 m of water less its vapour, 760 mm of mercury (Torricelli's void), with no rule for barometers.
- **Energy.** An interface's move is work between its two slugs along the run edge (`World::work`, W2), each slug
  brought to its end pressure against that pressure as any node; what friction takes stays in the slug it was
  lost in (the heat (P_k - P*_k) v, never negative); what the weight's part takes or gives crosses from gravity's
  reservoir (Stage 94) to that slug: its mass times g times its centre's fall (Z1's row, for a slug).
- **F1 for an interface**: its row in the trace (the two pressures, the two halves' fluids, the heights, the give,
  the volume moved): the move is down its drive and within its law.

### In the step

- Before the closure: nothing. In the closure: the tube's nodes with the vessels' (a tube joins its two vessels'
  groups). After: every slug to its fast equilibria (as any cell), then the tube's own pass (`src/tube.cpp`): sort
  a slug that holds two phases, split where the weight asks, merge alike neighbours, remove the empty.
- With the step's processes: conduction and diffusion along the run edges.
- Walls (rings along the path) and the lab's contacts are Stage 97's; in the core a slug takes heat along whatever
  edges its world gives it.

### Open

- **A droplet riding in a gas is weighed as spread along its slug**: lifted out of the bottom of a U it is charged
  its slug's half's weight for the volume it takes, not its own weight over the rise (the second law holds by
  construction; the potential energy of less than half a bore's length of liquid is what is misreckoned). And it
  stands wherever its slug's weight holds it: the 40 mg that come in at the foot of an empty siphon's shallower
  leg as its air cools stay in that air, 5 and 10 Pa at its two ends (of 390), where in a tube they would lie at
  the foot and run back.
- **A hand held up in the last eighth of a step**: where a group cannot be closed with its plungers' whole moves
  in a span that is not halved again, the share of them that closes is what they move there, and they go on in
  the next. Not met in the last run of the random hands (it was, before a slug's tolerance was its tube's).
- **What is dissolved does not cross an interface** (no diffusion between neighbouring slugs; alike ones merge).
- **A gas into a gas joins it** whatever its composition and temperature: no front between two gases.
- **A tube of more slugs than its row has cells for** (14 of 16) keeps its end cells taken, and what comes in
  unlike joins the end slug; the lab's tubes are not expected to reach it (a count to watch in Stage 97).
- **At rest at a kink** (the air shut in a siphon's arch exactly at the pressure where it would leave) Newton
  leaves the three nodes to the nested solve every step (1 ms): closed, but dearer than it need be.
- **A turn's loss is a coil's** (fully developed), taken for a quarter turn: a factor of 1.5 on a laminar turn.
- **The heavier over the lighter** (an interface whose move lowers the weight it works against) is held by
  friction alone: nothing overturns in a bore (plug flow).
- **Gravity's work on a slug is its halves' heads over the volume moved**: the centre's fall to the step's first
  order.
- The lab's save, load and digest of a tube: Stage 97, where the lab first makes one.

## Stated limits (in the spec, and Open)

No inertia (a U-tube settles without swinging). Plug flow: right for water and air in bores under about 5 mm (a
bubble does not rise past water where the Eötvös number is under 3.37); in a wider bore the lighter passes the
heavier, Stage 98. No dispersion along a slug beyond diffusion. A slug's state at its middle's pressure (a
liquid's volume differs by its compressibility times half its head: 2e-6 a metre of water). One bore a tube.

## Verify (closed forms, core alone; `chem_tool study tubes`)

- One fluid end to end: Stage 89's rate to 1e-9 (the same sum).
- A siphon between two open vessels: its rate the law's for rho g (h1 - h2) with the tube's whole friction; stops
  level; breaks when the giver's surface passes its port (air comes in, the two legs run back); started empty it
  does not run.
- A U-tube of water on a syringe: the levels' difference rho g dh of the syringe's pressure over the room's.
- A column closed at its top over a dish: 10.33 m of water less its vapour's pressure; 760 mm of
  mercury-as-data (a liquid with no vapour: a void).
- A bubble between two slugs, pushed: Boyle.
- A front crosses 30 cm of tube in the time its law gives.
- Every invariant at every step under hands at random with tubes; V4, F1's and Z1's self-tests.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 95.1 | Spec (§6 Tubes, §18), this document | Done |
| 95.2 | `path.hpp` and the core's trig; the stretch's, the interface's and the turn's laws in `conduit.hpp` (one fluid = Stage 89's) | Done |
| 95.3 | Tubes and slugs in the world (`World::add_tube`, `span_tube`, `join_tube`, `resize_slug`; run edges; V4). The lab's save, load and digest of a tube with Stage 97, where the lab first makes one | Done |
| 95.4 | The closure: slug nodes, interfaces, ends (outward, inward alike) | Done |
| 95.5 | New slugs at an end (a ghost node); the tube's pass (`src/tube.cpp`: merge, pack, part, evaporate, the weight's split) | Done |
| 95.6 | Energy: work along runs, friction's heat, gravity's work; F1 and Z1 for an interface (`StepTrace::slid`), with their self-test (nine corruptions) | Done |
| 95.7 | Conduction along a tube, liquid to liquid (`configure_tubes`); diffusion across an interface left out (Open) | Done |
| 95.8 | The study (`chem_tool study tubes`, ctest `chem_tool_study_tubes`); hands at random with tubes (no solve left short); docs; `make gates` passed on 2026-11-29 with main merged in (Stages 92 and 83: 929 s; ASan and UBSan on the short entries; the demo's step 1 412 573 instructions, +0.0 % against main's at 536aa94; no golden record moved); again with Stage 94 merged on main, before the merge (570 s, the step +0.3 % against main); the user's sign-off ("Both seem to work. Approved, merge and proceed", 2026-11-29) | Done; signed off |

## For the sign-off

The stage is the core's alone: nothing on the screen makes a tube before Stage 97 (the bench's tubing, on Stage 96's
bent cylinders), so there is nothing to play yet. What there is to read: `native/build-core/chem_tool study tubes`
(a turn's law against White's table and Keulegan and Beij's measurements, a siphon against its law down to level, a
column of water and one of mercury closed at their tops), and the list below.

## What it gives (`native/tests/test_tube.cpp`, every invariant on every step)

- A slug of water between two of air, one at 2 atm and one at 1, in a level tube in the room's contact: the water
  moves 7.86 cm and the two airs stand at 132 989 Pa, Boyle's `(P1 V1 + P2 V2) / (V1 + V2)` to 2e-4.
- A U of water between a 250 mL flask of air 600 Pa over the room and the room: the surfaces come 4.327 cm apart
  as the flask's air follows the water in (423.08 Pa left over the room's): `rho g dh` to 1.4e-5.
- A level tube full of water between two open cylinders at their feet: the same mass crossing in at one end and
  out at the other as Stage 89's conduit of that bore and length passes, each of the first 200 steps to 1e-6;
  both level at 16.3996 cm, the tube still full.
- A siphon (an arch over 35 cm between cylinders at 22 and 6 cm): its first step at 11.460 g/s, the whole tube's
  law with its two turns for the weight of the 16 cm between the surfaces (to 6e-5); never past level; both at
  14.00 cm; the water at the top of the arch 2.06 kPa under the room's pressure all the while.

- Water let into a level tube of air from a vessel 1 cm over its mouth: a front, its own slug from the first of
  it, 27.05 cm along in 1.517 s; the law alone, integrated at a hundredth of the step, 1.492 s.
- A siphon started empty (an arch of air, both ports under water): the water rises 15.9 cm in the deeper leg
  while the air leaves by the shallower port, until the air shut in stands at that port's pressure (390.9 Pa over
  the room there: the 4 cm of water over it; 381.3 at the air's middle, a drop of 40 mg riding in it); then
  nothing moves. Each leg's balance to 5e-3.
- A siphon breaks: the giver drains to its port at 12.00 cm and no further; air follows the water in; the
  taker's water stands in its own leg at its own level (6.37 cm); all the water accounted for.
- A column of water closed at its top, 11 m, over a dish: it falls to 10.040 m over the dish's surface under its
  own vapour at 3160 Pa (`(P_atm − p) / ρ g` = 10.040; IAPWS's vapour pressure at 25 C is 3170 Pa).
- A tube of mercury, 0.9 m, over a dish of it: 763.44 mm under 115.8 mm of void; `P_atm / ρ g` by the table's
  density (13.534) is 763.43 mm. Torricelli's, by no rule of its own.
- Hands jerked at random (a strong hand: 15 mL in a sixtieth of a second through a tube of 4.8 mL) on two
  syringes joined by a U of tubing and on one drawing from a beaker over an arch, six fillings of water, of air
  and of both, 2400 steps each: every invariant on every step, no solve left short; 16 s in all (67, 7, 290, 52,
  17 and 0 spans taken in halves).

## Found

- **The weight at an end is the slug's, whichever way.** With the giver's density each way, the water in the
  vessel and the water in the slug (a millionth apart in density: 1.2 kPa apart in pressure) were both downhill at
  once over a window of 4e-4 Pa, the crossing leapt from one way to the other with nothing between, and the
  closure missed at every step of a siphon at rest (0.25 s a step in sweeps that could not close).
- **A droplet is not a column.** A vapour slug holding one droplet was weighed, and rubbed, as a metre of liquid
  (any liquid at all made a slug "liquid"): 4.9 kPa of weight that was not there held the water barometer 10 cm
  low. A slug's weight is its liquid's mass over its span.
- **A falling column's friction read as tension.** The pressure at a column's top, reckoned from its middle's by
  its weight, is under the true one by its upper half's friction while it falls: the mercury column was split
  again at every step. Where the top is the slug's end against a gas or a void, the pressure there is that
  neighbour's.
- **A liquid does not evaporate across an interface by itself.** Under 10 Pa of vapour the water's top made a few
  quanta of vapour a step (all its sealed cell had room for) and the barometer would have taken an hour and a half
  to stand. A bore's length of the liquid is put with the gas over it, and the cell's own fast equilibrium does
  the rest in a step.
- **No plug is shorter than half its bore.** Slugs of 1e-17 m^3 (the first of what a port at the surface's own
  level let in) made nodes no solve could close. Less than half a bore's length rides in its neighbour: a droplet
  in a gas, a bubble in a liquid; with a growing bubble a liquid is left alone (merged back, the first vapour of
  a boiling top went round in a cycle of two steps).
- **An interface with nothing on either side** (what comes in next to a void made a ghost beside it): nothing to
  say how fast it moves, a singular solve. What comes in next to a void joins it.
- **A slug that gives all it holds** whatever its pressure has a flat residual, and Newton's slope says nothing:
  each node's own solve in turn, the worst first, then Newton again; and a span that still cannot be closed is
  taken in two halves (a plunger moving in each from where it stands, at that half's own force: priced once).
  In a half, a slug born in the half before is a node (the list of vessels was made before the first).
- **A droplet at a port made a ghost** (a liquid stands first, a milligram of it, at a port of gas): what stands
  first to speak of (half a bore's worth) decides.
- **A droplet lifted for nothing** (the second law, 4e-8 J/K): out of a gas slug at the bottom of a U into a
  syringe 10 cm over it, gravity charged the lift and the drive had not counted the droplet's weight. Counting it
  as liquid made the port's first stand a plug no pressure there could move (and the gas behind it with it); the
  drive's weight and gravity's work are now one reckoning at a tube's end, and a droplet does not stop the gas.
- **A ghost was the stiffest unknown of the solve** (what comes in through a mouth with no length, against an
  interface): six unknowns, Newton's line search unable to lower the worst. Its pressure is the root of its own
  residual given its two neighbours', found locally in every evaluation: two unknowns fewer, the closed-form
  tests as before to the last figure and faster, and the random hands from minutes to seconds.
- **Random hands, from hundreds of solves left short to none** (12, 576, 96, 50, 0, 0 of 2400 steps a filling
  after the ghosts; then, in turn):
  - *Newton's line search asked the largest residual to fall*: a step that lowers every residual but the largest,
    across a kink, was thrown away. It asks the length of them all (the root of their squares).
  - *The plungers' moves taken on by degrees*: a syringe of water with a bubble in it goes to its hand's pressure
    whatever the span, and Newton from the old pressures does not cross what breaks between. With none of the
    move the old pressures all but close it; each stage starts from the one before, the stride doubled where a
    stage closes and halved where it does not (576 to 224 in the full tube).
  - *A slug all but emptied had nothing to be closed to*: its tolerance was a share of what it would hold
    (1e-18 m^3). Every slug is closed to a share of its tube (the full tube: 224 to 0).
  - *A droplet first, by a liquid's slow law, held the gas behind it* for the first half pascal of any push: a
    flat stretch in the slug's residual just where it closes. The gas first instead left the droplet in the tube
    for good (an empty siphon's air stood 10 Pa off). A droplet that rides does not bridge the bore: the gas goes
    beside it, each by its own law over the whole span, and a droplet gone is not a slug emptied.
  - *Begun past where a slug gives all it holds*, Newton has no slope; the sweeps of each node's own solve come
    back under it but close two nodes that lean on each other (a small slug of gas and the syringe drawing it)
    a thousandth a sweep, and gave up. Newton again from where the sweeps leave it (the last 4).
- **A tube could pass no more than it held in a step**: a slug emptied before the step was out left the rest of
  the step's flow for the next, and a hand pushing three tube-fulls a step pressed its syringe to several
  atmospheres. A span in which a slug is emptied is taken in halves.
- **A syringe stood in a beaker of copper sulfate solution** (asked by another session, which found the pull
  drawing nothing on main, Stage 89's open ends): on this branch it draws 54.78 mL at the beaker's own strength
  (2.00041e-4 against 2.00038e-4 mol/g) and gives it back; the test is in (`test_syringe_lab.cpp`).
- **Rounding's quantum in a cell passed through** (T3): every empty cell of a row is swept to its nearest slug.
- **The entropy's sum skipped a cell that had been a void** (a cell with no temperature before the step was left
  out, with what it held after): a void has no entropy, as an empty cell has none.
- **A void has energy.** A sealed cell's energy is `U + P_atm V`: a span with nothing in it holds `P_atm V`, and
  T3 ("an empty cell holds no energy") fired on a void laid between two slugs. T3 now asks of a tube's empty cell
  with a span what the room's pressure gives that span, less what a pressure of its own takes.
- **An emptied slug keeps a quantum or two** of what its moves were rounded by: swept to its neighbour along the
  row as work once it has no span (else T3 again).
- **Half the restoring weight is the end's.** A crossing at a tube's end moves the end slug's middle half as far
  as it moves the slug's far interface; the interface's own give holds only that half, and with the other half
  taken a step late a tube filling from a vessel would hunt about its level. The end's crossing carries it
  (`Link::sag`).
- **Ito's turbulent ratio on Churchill's whole friction read a creeping flow as turbulent** (its ratio is over 1
  from `Re (a/R)^2` = 0.034, whatever the regime): it is taken on the turbulent friction alone.
- A test's own `Tube` (a test tube of ice) met the core's: renamed.

## Implementation notes (decided while drafting, 2026-11-28)

- **The core's own sin, cos, atan, atan2** (`math.hpp`: fdlibm's kernels; within 1 ulp of the library's over
  8 million points and by every multiple of pi/2 to 2000): a path's arcs need them and the core may not call the
  library's. Pinned bit for bit (`test_math.cpp`).
- **`path.hpp`, `path.cpp`**: pieces (runs, arcs, sharp corners), `point`, `tangent`, `height`, `mean_height`,
  `highest`, `lowest`, `turned`; refusals (`test_path.cpp`: an inverted U's length, continuity at every joint, the
  mean height against a walk, an arc's top inside it, out of the plane, a sharp corner).
- **A slug is a sealed rigid cell** (the closure's node as it is: `rigid && sealed && !layer`), its volume its
  span; an interface's move resizes the two (as `move_piston` does one: a Resize entry each).
- **The topology is fixed within a step** (the world's rule): a tube is a row of cells made ahead (16; grown at a
  step's boundary as a column's layers are), joined in order by run edges, its two end edges on its first and last
  cells. Slugs are the cells that hold something, in order; an empty cell has no volume. What crosses at an end
  to or from the nearest slug hops through the empty cells between (as a crossing is lifted up its giver's
  layers). The tube's pass, at the step's boundary: an end cell emptied by moving the row along (so unlike matter
  coming in finds an empty cell: the new slug), alike neighbours merged, a two-phase slug sorted into two cells,
  the weight's split.
- **Run and end edges are no gas path** (`Edge::tube`): a slug is sealed by the world's own rule.
- **The stretch's law**: F(s) = 64 x + N12(a(x), c + t) from the inlet (F at the inlet itself: the contraction c);
  a stretch (s1, s2) takes F(s2) - F(s1), from 0 the whole F(s2); the expansion at the outlet's end link. One
  fluid end to end: Stage 89's sum.
- **A turn** (`docs/DATA_SOURCES.md`, "A turn in a tube"): a curved pipe's friction the most of the straight
  pipe's, the laminar by White's 1929 ratio (the paper read; held to his own table within 4 %) and the turbulent by
  Ito's 1959 ratio (second hand; held to Keulegan and Beij's 1937 measurements within 0.012); a turn adds the
  excess over its arc. A fully developed coil's law taken for a short turn: known to a factor of 1.5 for a laminar
  quarter turn. No sharp corners in a tube (no primary data for a laminar mitre): a tube's turns have a radius.
- **The laws as functions** (`conduit.hpp`): `Stretch` (a bore, from and to along the tube from the inlet, the
  turns in it, whether it ends at the outlet), `stretch_drive`, `stretch_rate`, `stretch_gas_rate`,
  `interface_rate` (one volume rate through two stretches of two fluids), `dean_ratio`, `curved_friction`,
  `turn_heads`, `tube_heads`. `conduit_rate`'s solver shared (`rising_root`).
