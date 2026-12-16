# TDD 500: each deposit its own packing and grains

T-LIQ-20, part 4 (GAME_SPEC §11 Each deposit its own packing; the user, 2026-12-15: "go ahead with packing and grain
size per layer"). Until now a vessel's sediment had one packing (`Item::bed_share`) and one grain (the kernel keeps a
solid's amount and its count in a cell, so one mean size): under a fresh sludge of copper hydroxide a heap of copper
oxide swelled to the sludge's share, and the cloud over it clumped, fell and shaded by the mean of the cloud's grains
and the heap's.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The lab: each stratum its share and its grains; the cloud's law by what is held up; a tip's own grains | done |
| 2 | The picture: each stratum at its own bulk; haze and colours by each part's own grains | done |
| 3 | Tests (the new ones under ASan too), the records | done |
| 4 | The look (rehearsed first: two faults of the first build found and fixed) | done: signed off by the user, 2026-12-15 |

## What is kept, and from what

- **`Item::Stratum::share`** (saved, not digested). A deposit arrives at its own gel point: of a volume of solids, `f`
  of it flocs at `gel = (d/d₀)^(D−3)` (half a heap's packing at most, Stage 316's), the rest whole grains among them:
  `1 / ((1 − f) + f / gel)`, a heap's 0.5 at most. Where the cloud filled its flocs' network and lay whole, it lies at
  the share it had. Deposits laid as one add their bulks.
- **It packs** (`pack_strata`) by Stage 316's drained network (`flocs::packed_share`), each deposit by its own grains'
  mesh. **Deposits of sludge on one another are one sludge**: what the lower gives up leaves through the upper, so each
  drains over the height of them all, and a uniform sludge kept as two deposits packs as it would as one. Each
  draining over its own height alone (the first build's) packed a thin deposit between two thick ones to a heap's
  packing over a loose one: found at the look's rehearsal.
- **A load**: the liquid's way out of a network is driven by the weight on it. Stage 316's law has the network's own;
  under what lies packed on it, it is steeper by (the load and the sludge's weight) over the network's own weight, all
  in the liquid, and its time runs that much faster. It is the same Darcy law, so no number is added. A sludge is no
  load while it is loose (its liquid holds it). A heap's packing is the most, and what has reached it stays there.
- **The bed's share is its deposits'**, by their bulk (`bed_share`, digested as before).
- **`Stratum::Solid::grains`**: how many grains of each solid the deposit holds, so its own size. What dissolves
  shrinks grains and keeps their number; a deposit that loses solids loses their grains; what newly lies brings what
  the cell counts and no deposit does. All of it lying, the finest deposit takes what is left to count (nuclei).
- **`Item::tipped`**: a tip's own grains until it lands. The kernel's mean takes a tipped spoon of coarse oxide into
  the sub-micron oxide its cloud is making: without it, 0.85 mm grains came out at 0.34 µm. What lands in the same
  step beside it is judged by itself: the cloud's sludge rains, level (the first build laid it as a point's, with the
  tip's mix).
- **The cloud's own law** (`solids_are`, `coarse_at`, `falls_of`, `gel_share`): its clumping, its fall and the share it
  gels at are those of what is held up (`held_of`: the cell's amount and grains less the deposits'). What a stirrer
  must lift is still all of it.
- **Its haze** and a turbidity sensor's reading: by the cloud's own grains.

**One kind of grain is as it was**: `several` (more than one solid that sinks, or one whose deposits or tip are over
twice (`GRAINS_APART`) another's width) is asked first; where it is no, every deposit's share is the bed's and every
law is Stage 316's, to the bit.

## The picture

Each deposit is drawn at its own bulk. A loose sludge (`ItemView::Stratum::level`) makes the level; a heap of grains
stays a heap while the sludge rises about it. What the sludge buries of the heap is hidden: the sludge stands between
it and the glass, its band as high as both. Stage 476 stirred it into the sludge's band; this stage's first build drew it
as a band on the floor, and the rehearsal's malachite heap turned to a green strip from wall to wall. Only a heap as
wide as its vessel lies against the glass, a band under the sludge's as high as it stands at the wall. Each part's colour under its liquid is by its own grains' size, where that is over twice
from the solid's mean. The per-pixel source is unchanged: no pass compiles anew.

## Measured

| What | Read |
|---|---|
| 1 g of copper oxide set out, copper hydroxide made over it: the heap's share, its grains | 0.5 throughout; 75.6 µm throughout |
| the sludge on it | lies at 0.0065, 0.11 after 55 min |
| its cloud, against the same with no heap: grains, flocs, fall | 1.0967 and 1.0969 µm; 995 µm both; 0.0392 and 0.0390 mm/s |
| its cloud's haze against the same | within 15 % to 40 s, then up to 18 % more |
| a sludge 6 min old, loaded with a tip of copper oxide, and bare | 0.048 and 0.021; the tip lies at 0.5, its grains 846 µm |
| the sludge rising about the heap, its top by half seconds | 0.0155 cm at most a step |

## Records

The sessions are as they were, digest for digest. Thirteen experiments' digests moved (a bed's share is digested, and a
cloud over another solid falls by its own grains), every reading within its instrument's resolution, so their records
were made again without asking (docs/WORKFLOW.md):

| Experiment | Readings moved | The most, in resolutions |
|---|---|---|
| alum | 1184 | 0.105 (its ice bath's water, 388.678 to 388.679 g) |
| ammine | 3532 | 0.0029 |
| freezing_ideal | 57 | 0.00055 |
| freezing_point | 124 | 0.00055 |
| settle_or_spin | 62 | 0.00063 |
| activity_series, copper_cycle, magnesium_oxide, precipitate, prepare, separate, standard, yield | 0 | 0 |

The step's cost: the copper cycle, the most solids of any, 100.2 to 100.8 thousand million instructions (0.6 % more).
No record moved past its shares.

**On the merge with main (Stages 490 and 497 among others, 2026-12-15).** Eight of the thirteen records were the merged
build's as they were, four were made again within their resolution, and alum's moved beyond it, approved by the user: its
wait to dry on the suction ends 84 s sooner (of 16,516 s), so its bath keeps 1.36 g of ice for 0.24 (112 resolutions); its
suction flask's ethanol 12.67 g for 12.65 (1.9). Its yield is 79.942 % for 79.940. Which of the merged changes moves the wait
was not traced: that wait moves with the last digits of what comes before it (Stage 419).

## Found

- **A low heap under water is hidden from the side.** The 1 g heap (0.53 cm high) is in the scene and no ray of the
  truth ends in it: the beaker's rounded foot, full of water, bends every low line of sight up, and all of them pass
  the axis at some 0.9 cm or higher. The same heap dry is seen whole; of 4 g only the tip shows, and 12 g shows from
  its tip down. It is Snell's, the tracer is main's, and the picture test now holds 12 g.
- **More oxide, less hydroxide**: over 12 g of copper oxide the rain is 0.108 cm³ of oxide and 0.036 of hydroxide
  after 40 min, against 0.022 and 0.206 over 1 g. The kernel's rates are untouched by this stage.

## Open

- The kernel keeps one mean grain a solid in a cell: a reaction on a solid sees the mean of the heap's and the cloud's,
  as before (size classes: T-SEP-12).
- A bed's heat (its wall's way through it) and the lab's pour read solids, not each deposit's bulk.
- Grains of no known index count twice their cross-section however fine they are (Stage 316's): the very fine copper
  oxide a cloud makes over a heap is why its haze is up to 18 % over the plain one's.
- A script's `pour` decants liquid alone (Stage 482's).
