# TDD 522: Jars of mixed sizes, and three experiments (T-SEP-12, part 3)

The user (2026-12-15): "All approved, proceed with the mixed-size jars too."

Builds on Stage 509 (a solid's size classes) and 513 (each size settles at its own speed).

## What it adds

- **A jar set out in several sizes.** A bench's solid takes `"sizes": [{"um": 90, "share": 0.5}, ...]`, shares by
  weight, up to eight, in place of `particles`. Only for a solid. Off by knob K7: one size of as many grains.
- **Beads that stay apart.** Grains finer than some 20 um clump into flocs (Stage 316). Plastic beads sold as size
  standards do not: they are made and kept as a stable suspension. `data/flocs.json`'s `cohesive_um_of` says so a solid
  (a design: `docs/DATA_SOURCES.md`, "Beads that stay apart").
- **`cloud_ml`: where a settling cloud's top stands**, read on its vessel's scale or marks, to their resolution. A
  blurred top is read where the cloud is half as thick as at its foot. When all has settled it is the sediment's level.
  On screen an open vessel with a settling cloud has the button "+ cloud".
- **`turning`**, a tutorial's condition: a vessel's liquid turns (stirred, or not yet at rest since). A cloud begins to
  fall when it has come to rest, some 20 s after its stirrer stops: that is the moment to time from.
- **The centrifuge's timer** stops at 3, 4 and 8 minutes too.

## Two faults of the settling law, found by the spin

The top of a cloud of one size came down a 15 mL centrifuge tube to half its height, and 98 % of its beads still counted
as held up.

1. **A wall that narrows takes what falls on it.** Since Stage 485 the bed took only what fell on its own section. A
   conical tube's tip is 0.7 mm² against its body's 167: nearly nothing landed, and the cloud thickened instead. Grains
   that meet a steep wall slide down it to the bed. Now the cloud clears over the widest section it fills, which is
   Ponder, Nakamura and Kuroda's law for settling between inclined walls, and it keeps its share. In a cylinder nothing
   changes; a beaker's rounded foot, half its body's section, held its bed back too: the precipitate bench's cloud over
   10 mL of base clears in 75 s, where it took some 95.
2. **A spun cloud thins as it falls.** What stands further out falls faster, so grains part as they go. Stage 316's one
   front had it; Stage 513's several sizes did not. Now what is held is thinner by 1 + g d, d how far it has fallen and
   g how much the field grows a unit of depth.

Both against the geometry: a tube of 5 um beads, 8 minutes at 1000 rpm, holds 0.470 of them where its top's mark and its
radii (5.84 cm, then 8.34) say 0.476.

## The experiments

| | What is done | What comes out | Set out as |
|---|---|---|---|
| `size_by_settling` | beads of three sizes stirred up in a cuvette, the absorbance at 600 nm logged as they fall past the beam | 86.5, 39.5 and 17.9 um by Stokes' law from the times; the largest 0.496 of the weight from the steps' heights | 90, 40 and 18 um; 0.50 |
| `batch_settling` | the same beads at 2, 10 and 20 % by volume in three cylinders, each cloud's top logged | 0.156, 0.105 and 0.062 mL/s; Richardson and Zaki's exponent 4.57; the beads 0.49 of their sediment | 4.65; 0.50 |
| `spin_law` | three alike tubes at 1000 rpm for 8 min, 2000 for 2, 1000 for 4 | the first two to the same mark, 7 mL; the third 0.43 as far; the beads' diameter 5.98 um | 6 um |

- Sizes within twice of each other are one spread (Stage 513), whose top is a ramp; the cuvette's stand further apart,
  so each leaves the beam in a step of its own.
- The largest beads read 4 % small: they are in the beam for 109 s, read every 5 s, and are slowed 2 % by the rest.
- The law's 4.65 comes back a little low because the tops are read to half a millilitre.
- Each begins with a guess, which the report asks for again.

## Tests

- `test_size_lessons.cpp`: each experiment followed with its own gestures (strict, free), every worked answer within its
  tolerance; and at a person's pace.
- `test_sizes_settle_lab.cpp`: the jar; the cloud's top, its speed at 1 and 12 %; the conical tube, standing and spun, of
  one size and of two.
- `test_fronts.cpp`: the spun cloud's thinning, in one step and in a thousand. `test_flocs.cpp`: beads stay apart.

## Records

Against Stage 513's build, with the two faults mended: sixteen of the seventeen experiments Stage 513 was held to the same
digest for digest or within a hundredth of a resolution (alum, ammine, separate and settle_or_spin among them). One beyond,
approved by the user (2026-12-16); made again on the merge with main, where a reading that moves past it comes back to the
user:

| Where | The most (resolutions) | What moves |
|---|---|---|
| precipitate | 1.08 | the beaker's water 70.726 g for 70.737; its hydroxide 0.1149 g for 0.1154 |

## Open

- Fronts of several sizes are read over the vessel's mean section: in the last of a conical tube's tip their tops stand a
  little low.
- Boycott's own effect, a tilted tube clearing faster, is not modelled: a tube settles upright.
- Grains sliding down a wall take no time on the way.
- `cloud_ml` is one mark for the whole cloud. Where the sizes stand far apart (the cuvette's three) it is the mark of
  whichever is half the thickness at the foot, and steps up as a coarser size lands.
