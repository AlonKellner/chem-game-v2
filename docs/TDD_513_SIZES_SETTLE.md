# TDD 513: Sizes settling (T-SEP-12, part 2)

The user (2026-12-15): "Both approved, proceed", on Stage 509's records and the next part: how mixed grain sizes settle
and look. Coarse grains settle first; the top of a cloud of mixed sizes is blurred; what a person pours off a settled
bed is the fines.

Builds on Stage 316 (Kynch's zones), 468 (a field), 485 (a set sinking or rising), 500 (each deposit its own grains) and
509 (the kernel's size classes).

## What stood before

A vessel's suspension was one cloud with one top, its solids falling at one speed: the mean of its coarse grains' and
its flocs', by volume. Two solids, or two sizes of one, came down together; the deposits were then sorted by a rule of
their own (Stage 482: by flux). A pour of cloudy liquid took every size of grain in proportion, lying or not.

## The law (`lab/fronts.hpp`, pure)

A cloud mixed through and let go has a top for each size, standing as far under where the cloud began as that size has
fallen. Under its own top a size stands as thick as it began; over it there is none of it. So where every size stands
follows from **one number, the clock**: seconds of free fall, the time slowed by how crowded the cloud is.

- **A size out of a spread** is every speed between its edges, evenly; an edge is the geometric mean of two neighbours'
  speeds (neighbours: within twice across). Its top is a ramp, so eight sizes make one smooth cloud.
- **Hindrance**: every grain falls at (1 − φ)^4.65 of its own speed, φ all the solids of the cloud (Richardson and
  Zaki's law at the total share; Lockett and Al-Habbooby 1973 for mixed sizes).
  **φ is the share where the grains are** (`fronts::crowding`: the share squared over the height, over what is held): the
  clear liquid they have left is no room of theirs, so a cloud of one size falls at one speed all the way down, and a size
  the rest have left behind is slowed by itself alone. (First built as what is held over all the liquid above the bed: a
  cloud of 12 % by volume fell at 0.80 of a thin one's speed, not 0.58. Found by Stage 522's settling curve.)
- **The bed** rises to meet them by what it took, packed: for one size it is Kynch's shock, exactly.
- **In a field** that grows with depth a grain's fall is dr/dt = v (1 + g r), integrated.
- **Flocs are one of the sizes.** Grains that stick, whatever their size, are in the vessel's one floc size and fall at
  its speed. A grain sticks or falls alone by `flocs::sticks` (half and half at 20 um); a share under a thousandth goes
  with the rest.

Kept a vessel (`Item::falling`, and its rising set's; saved): where the cloud began, its clock, how far its flocs have
come, and what it holds up of each size. No front is kept a size: each follows from the clock.

- **What of each solid is held up** is what its strata do not hold (Stage 500). Among its sizes it is what was kept, at
  the class nearest it now (sizes grow and dissolve by hairs): fewer than were kept (dissolved, poured off), each its
  share; more (born, stirred up), the slowest first, as many as there are, and the clock is that much younger.
  (First built without keeping them, shared by the clock alone: while its liquid turned, the shares were dealt out again
  each step, and more fine grains landed than there were.)
- **Cut from the top** (poured, drawn, dried): each size stands as it stood, under the surface that is now; the clock and
  where the cloud began stay as they were, over that surface. (First built as a cloud let go again from its new surface:
  the coarse grains jumped back up to it and left with the pour, 16 % of them in the test's.)
- **Mixed** (a stirrer, its swirl dying, a stream landing): its clock at nought; each size leaves the mixed cloud at its
  own speed, down to what the turning still holds up of it (the slowest first).

A cloud of one size, and one all of flocs, is Stage 316's, to the bit.

## What reads it

| Reader | Now |
|---|---|
| The strata | what lands is each size's own, so a bed is graded by its sizes |
| A turning liquid | holds up the slowest first, each at its own weight and speed; a bed it lifts from is winnowed: the slowest leave first |
| A pour by hand, a pipette's draw | takes the solids and the sizes that stand in its slice (`Edge::carried_sizes`, `World::transfer`'s `sizes`: whole grains, by the nearest class) |
| Turbidity, absorbance | each size's grains at the beam's height |
| The picture | the haze of each size's own grains, by height as their cross-section stands |

## Tests

`native/tests/game/test_fronts.cpp`, against exact answers: two sizes at their own speeds in one step or a thousand;
Kynch's bed for one crowded size; eight sizes of a log-normal powder against Oden's integral over the whole spread (off
by 1.4 % of it at most); what is held of each size as there come to be fewer or more; the field's integral; a cut cloud's sizes.

`native/tests/game/test_sizes_settle_lab.cpp`, in a vessel: 1 g of malachite at 120 um and 1 g at 30 um stirred up in a
beaker: 99 % of the coarse down 17 s after the stirrer stops, the fine at 66 s, the bed graded from 122 um, no deposit
of more grains than there are or of a width outside its sizes, a lab saved halfway the same;
acrylic beads of 60 um at 12 % by volume in a cylinder fall at 0.596 of their speed at 1 %, Richardson and Zaki's 0.578;
in a cylinder the top of the cloud is the fines'; poured off by hand, 5.5 million fine grains go and no coarse one;
the cylinder's top third poured off while the coarse still falls leaves as much coarse held as one let be; a
solid of one size keeps no clock.

## What it costs

The demo session's step, in instructions: 0.07 % more than Stage 509's; the pressure session's the same.

## What the experiments read

Each against Stage 509's build. The same, or every reading within a fifth of its instrument's resolution: both sessions,
settle_or_spin, precipitate, copper_cycle, gravimetric, yield, activity_series, seed, qualitative, prepare, hydrate, ksp,
solubility, freezing_point, heating_curve. Beyond it, approved by the user
(2026-12-15); made again on the merge with main, where a reading that moves past these comes back to the user:

| Where | The most (resolutions) | What moves | Why |
|---|---|---|---|
| separate | 9.7 | the flask 40.660 g for 40.563 at the moment the funnel reads under 0.05 g; a tenth of a second on, 40.670 for 40.672 | one drop, 0.1 g, was in the air at that moment |
| alum | 39 | the ice bath 0.4 g more water of 388 (its ice melts 20 s longer, of 18,500); two crucible warnings 20 s later of 16,500. The alum collected 7.0293 g for 7.0295, the yield 79.96 % for 79.96, its waters 11.62 for 11.62 | the waits to filter (14 steps) and to dry (123) end later; likely the order its sizes reach the funnel's paper in (not traced) |
| ammine | 1.1 | the ice bath 0.011 g of 138. The salt collected 1.8558 g for 1.8558, the yield 75.42 % for 75.42 | the same, 10 steps |

**On the merge with Stages 515 and 532** (2026-12-16) separate moves as above and ammine within resolution; alum moves 55
resolutions on Stage 509's record of it, shown to the user again and approved: the bath 422.49 g of water for 421.94, its
ice 37.6 g for 38.2 (the drying wait ends 173 steps later of 90,146; likely what Stage 540 traced: the crucible's last
draining step takes up to a whole step's flow out of the cake, so the wait jumps by up to 90 s with any small shift before it). The alum collected
7.0293 g for 7.0295, the yield 79.96 % and 11.62 waters, as approved.

**On the merge with Stage 508** (2026-12-16, the records that land) separate moves as above (9.71), alum 1.15 resolutions (its bath
11 mg; the drying wait's end falls where 509's does) and ammine 1.22, approved by the user: 339.140 g of ice for 339.128 as the
salt dries. The salt collected 1.8558 g and the yield 75.42 %, as they were.

## Open

- **One section.** Fronts are read over the vessel's mean section; a conical tube's narrowing tip thickens what settles
  in it, which is not modelled. Stage 316's one front still reads each height's own section.
- **A bed's deposit has one grain size** a solid (its mean by count): a thin band of 60 and 30 um together reads 40.
- **A sediment poured by itself** gives every size of a solid alike.
- **The law for mixed sizes runs fast.** Correcting each size by the total share overestimates its speed in a crowded
  mixture (a review of 2000 says so of Lockett and Al-Habbooby's model); a lab's suspensions fill under a hundredth of
  their liquid, where the correction itself is under a twentieth.
- The floc size is still one a vessel; large flocs sweeping small ones up is not modelled (Stage 316).

## Next (part b)

`sizes` on a jar; the experiments `size_by_settling`, `batch_settling`, `spin_law`.
