# TDD 509: Size classes (T-SEP-12)

The user (2026-12-15, asked which stage comes next): "Size classes". What was described: a solid in a vessel holds
several grain sizes at once; coarse grains settle first, a cloud's top is blurred, a reaction sees the real sizes;
three year-2 experiments. It moves instrument readings: each one beyond its instrument's resolution is the user's to
approve.

Builds on Stage 316 (Kynch's zones), 485 (a set sinking or rising), 500 (each deposit its own grains).

## What stands today

- `CellState::particles`: one count a solid a cell. Its size is the mean: the solid's volume shared equally (GAME_SPEC §9).
- What reads it in the kernel (all of it):
  1. `surface_steps`: the diameter a transport coefficient is at;
  2. the rated pass's growth, `n^(1/3)` linear in time for N equal spheres;
  3. nucleation: nuclei added to the count, the solid's whole amount shared among them at once;
  4. the mush rule (Stages 71, 490): what a grain cannot hold is new crystals, the count then the equal spheres' of the
     same area;
  5. `transfer`: a solid's count goes in proportion;
  6. a solid that appears (a precipitate, a solid from a solid): its grains.
- What that gets wrong: a nucleus shrinks every crystal there (a seed of 5 mm with a million nuclei is a million
  crystals of 50 um); fines tipped on coarse grains are all middling; one fall speed for both.

## The design

**1. A solid's sizes are classes of equal spheres, in the cell.** `CellState::grades`, sparse: for a solid of more than
one size, its classes, each (count, quanta), the widest first, at most `GRADES_MOST` (8). Their counts are `particles`,
their quanta (double: shares of a whole number) come to `amount` (a new check, X4). A solid of one size has no entry:
every state, save and digest without one is as it was, and the arithmetic is the one-size path's, to the bit.

**2. How they change.** Each class keeps its own grains (Lagrangian: it moves in size, nothing crosses a fixed grid, so
growth smears nothing).
- *Grown or dissolved by a surface law*: each class by its own diameter's flux, dL/dt = 2 v J(L) by the midpoint's rate (in
  eighths of the step where that is a twentieth off). `SurfaceSteps` gives J at any size from one reading of the cell:
  the surface step, and the transport's still part over d and its stirred part. The extent is the classes' sum, rounded
  once; each class takes its share of what came about.
- *Nuclei and fragments*: a class of their own, next to no mass (`NUCLEUS_QUANTA`), grown from the next step.
- *Changed by anything else*: every grain by the same length (McCabe), a first-order step by its share.
- *Too many classes*: two within a twentieth across are one; past eight, the neighbours whose joining changes the area
  least. Count and quanta are kept.
- *Moved*: whole grains by class.
- *One size kept*: a solid with a `grain_um` (ice, the precipitates: they grow as a mush, Stages 71 and 490); the knob.

**3. Knob K7** `kinetics.sizes`, off: one mean size a solid, as before; in the textbook preset.

## Parts (each lands alone)

| Part | What | State |
|---|---|---|
| 509 | The kernel's classes: state, growth, nuclei, transfer, X4, the save, the report, the knob | Built |
| next (a) | The lab's fronts by class (a sinking set and a rising one by the same code, Stage 485); turbidity, haze and strata by them; `Item::tipped` then a class | Planned |
| next (b) | `sizes` on a jar; `size_by_settling`, `batch_settling`, `spin_law` | Planned |

## What was measured

**Against exact answers** (`native/tests/test_grades.cpp`). Copper sulfate, 1 mmol in 20 grains and 1 mmol in 20,000, in
two litres of water: 1.6929 mmol left after ten seconds, 1.6930 as the two apart, 1.6082 at their mean size.

**Eight classes are enough.** The same experiments with sixty-four: seed, precipitate and copper_cycle within 0.7 of an
instrument's resolution, where the change of model is 13.

**The step.** The error guide read a sized solid's mean flux over its area; every nucleus moved it. It reads the flux at
Sauter's mean size (volume over area). The pace is as it was: the steps stand at their cap.

**Two rates had the mean size in them.** One mean size gives growing crystals more surface than they have (for a count and
a volume, equal spheres have the most area). Two constants were set with it, and are set again to the same targets:

| Rate | Its target | Was | Now | At its target |
|---|---|---|---|---|
| Crystals bred by stirring (`secondary`; the pentahydrate's, and the five salts that take it) | half a solution's 5 % excess out in a quarter of an hour, crystals under 100 um | 2e10 | 1.2e11 | 15.6 min (15.7 before; 24.5 at the old rate), mean 54 um |
| Black copper oxide grown in hot base (`prefactor`) | a class's copper cycle: half black within two minutes, all in five | 9e8 | 9.45e8 | 0.60 at two minutes (0.62 to 0.60 before) |

The nucleation of the pentahydrate (Sheng 2012's induction times) is of the first crystal alone: not touched, its test
passes.

**Slow cooling against fast** (`test_solution.cpp`, 12 hours; a long entry the commit gate does not run, found at the merge).
Slow still gives fewer, larger crystals, by less. A nucleus grows from its own size, so the salt stays in solution longer
and both coolings start more. The test's bounds stood just under the old ratios and are set by these:

| Sizes a solid keeps | Slow | Fast | Fast / slow | The slow's size over the fast's |
|---|---|---|---|---|
| one (before) | 375 | 421 | 1.12 | 1.039 |
| eight | 414 | 452 | 1.09 | 1.030 |
| sixty-four | 422 | 458 | 1.085 | 1.028 |

**What the experiments read** (each against its record on Stage 500's build).

Within resolution or digest for digest: seed (0.62 of a resolution), yield, gravimetric, settle_or_spin, prepare, hydrate,
ksp, separate, qualitative, freezing_point, freezing_ideal, heating_curve, the pressure session; solubility (read before
the two rates were made again). Beyond, approved by the user (2026-12-15) on these numbers; made again on the merge with main, where a reading that moves
past them comes back to the user:

| Where | The most (resolutions) | What moves | Why |
|---|---|---|---|
| demo session | 4.7 | at one moment as the liquor cools past 21 C: 9.15 g of crystals for 9.10; the crop at the end 9.5219 g for 9.5218, in 1,658 crystals of 1.69 mm for 1,367 of 1.80 | the crystals there keep their growth under new ones |
| precipitate | 2.1 | as the acid meets the last oxide: 2.6 mg of it left for 15.4, the pH 1.552 for 1.541 | the oxide's fines go first |
| copper_cycle | 16 | the cooling funnel 34.8 C for 36.4 at one stop: a wait 24 steps longer; the copper's mass as it was | the same, and the wait's end |
| ammine | 9.9 | the suction flask's filtrate: 2,833 uS/cm for 2,700, 0.139 g of the salt in it for 0.172; the ice bath 0.04 g; the salt collected 1.8558 g for 1.8557, the yield 75.42 % for 75.42 | the sizes of what passes and redissolves |
| alum | 167 at one moment; 139 in the ice bath | the crucible as the second wash is poured on it: pH 2.55 for 0.88, the next stop within resolution; the ice bath, 1.4 g more ice of 37 (the wait for the crystals is 55 steps shorter, the bath's melting after it); two crucible warnings 70 s sooner of 16,600; the alum collected 7.0295 g for 7.0274, the yield 79.96 % for 79.94, its waters 11.62 for 11.63 | the moment of the pour; when the crop is out |

**On the merge with Stages 515 and 532** (2026-12-16) main's own records had moved, and two read otherwise than approved;
shown to the user again and approved:

- **copper_cycle** (16.8): the empty funnel as the dish is cool, 36.36 C for main's 34.68 (34.75 when first approved).
  With the guide's limits at 0.3 and 0.1 of theirs this build reads 34.88 and 34.89, as Stage 515 found with and without
  it: no physics moved. The funnel holds 0.03 g of rinse water; in guided steps it dries about when the wait ends, and
  the last steps fall to either side of that. Short steps have it dry before the wait begins. The recovery is 99.82 % in
  every run.
- **alum** (167 at the pour on the crucible, 84 in the bath): the bath's ice 38.2 g at the end for main's 39.0 (38.7 when
  first approved; main has moved, by Stage 515's earlier end of the drying wait). The yield 79.96 % and 11.62 waters, as approved.

**Open**: an empty vessel's last film dries late in guided steps (the funnel above, 1.5 C of its own reading): the guide's
limit on a film about to be gone. Stage 441 takes it from 1.5 C to 0.4, most of that the wait's end
(docs/TDD_441_CONDENSATION.md, "Open").

## Not in it

Breakage, agglomeration of coarse grains, Ostwald ripening by curvature (Gibbs-Thomson: under a micrometre), shapes other
than spheres. A size spread a jar is bought with: part (b).
