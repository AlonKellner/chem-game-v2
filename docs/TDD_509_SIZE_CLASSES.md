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
one size, its classes, each (count, quanta), the widest first, at most `GRADES_MOST` (8). Their counts sum to
`particles`, their quanta to `amount`, exactly (a new check, X3). A solid of one size has no entry: every state, save and
digest without one is as it was, and the arithmetic is today's to the bit.

**2. How they change.** Each class keeps its own grains (Lagrangian: it moves in size, nothing crosses a fixed grid, so
growth smears nothing).
- *Grown or dissolved* (2 above): each class by its own diameter's flux, `n^(1/3)` linear, exact over the step. The
  step's whole extent is their sum, rounded once; each class's quanta are its share by largest remainder, so they sum.
  A class that runs out is gone with its count (fines go first).
- *Nuclei* (3): a class of their own, of size nought, that grows by the surface law from the step they are born in. They
  join the smallest class while that is itself no wider than `GRADE_JOIN` times what a nucleus would have grown to in a
  step; else a new class.
- *Too many classes*: the two nearest in the logarithm of their size, weighted by the lesser's volume, made one. Count and
  quanta are kept (so the volume and the number; their area a little less: measured by a test, under 1 %).
- *Moved* (5): each class in proportion, as the whole does today; classes of the two sides that are alike
  (`GRADE_JOIN`) one.
- *Appears* (6): one class, as today.

**3. What settles.** A set (sinking or rising, the same code: Dense's request) has fronts, one a class of its solids:
- cohesive grains clump into the set's one floc, as today: one class, one front, hindered as it is;
- coarse classes each fall at their own speed at the share of all that is around them (Richardson and Zaki at the local
  total: Lockett and Al-Habbooby 1973), their own top front; between two fronts, the cloud holds the classes that have
  not fallen that far, so it thins upward by steps;
- each class's grains are spread about its size (its neighbours' mid-points), so its front is a ramp between its ends'
  speeds, not a step: eight classes draw a smooth top;
- the bed takes each class by its own flux. Stage 482's graded rain and Stage 500's grains a stratum read the classes
  in place of a mean, and `tipped` goes: what is tipped in is a class of its own.

**4. What reads them.** Turbidity and the picture's haze: a sum over classes by height. The report: a size's mean as
today, with its 10th, 50th and 90th percentiles by volume where it has classes.

**5. Where a spread comes from.** A jar's `sizes`: a log-normal's geometric standard deviation about its mean (Hatch and
Choate 1929), cut in classes of equal volume. None given: one size, as today. Which jars have one is data with a source
(a milled powder's is about 2): the experiments' own jars first, the others left as they are in this stage.

**6. Knob.** `mixing.sizes`, off: one mean size a solid, as today.

## Parts (each lands alone)

| Part | What | Behaviour |
|---|---|---|
| 509 | The kernel's classes: state, growth, nuclei, transfer, X3, the save, the report, the knob | Every crystallisation: the crop's sizes, its rates |
| next (a) | The lab's fronts by class; turbidity, haze and strata by them | Coarse mixed solids |
| next (b) | `sizes` on a jar; `size_by_settling`, `batch_settling`, `spin_law` | New experiments |

## To be measured first

- What each nucleating experiment's readings move by (alum, ammine, copper cycle, freezing point, solubility): the
  kernel behind its knob, each record read both ways, before anything is kept.
- The step's cost: a solid with classes asks `surface_steps` once a class; its part that does not read the size is asked
  once.
- The error guide (Stages 175, 479) reads a driver at the mean size: whether a fine class running out cuts the step.

## Not in it

Breakage, agglomeration of coarse grains, Ostwald ripening by curvature (Gibbs-Thomson: under a micrometre), shapes other
than spheres.
