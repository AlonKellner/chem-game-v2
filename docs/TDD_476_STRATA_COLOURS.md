# TDD 476: each stratum its own solids and colour

T-LIQ-20, part 2 (GAME_SPEC §11 A sediment as strata). Stage 473 kept what lies as strata (each its volume, where it
arrived, its slope) and drew them as a level and one pile, the whole sediment one colour: the user's choice at 473's
scope ("shapes first"), colours by stratum and each stratum's own solids a later stage. This is that stage: sand
under a precipitate's blue sludge, copper oxide over copper hydroxide (the copper cycle), each its own colour.

## Phases

| Phase | What | State |
|---|---|---|
| 0 | What a sediment's colour is today; what a stratum's own solids need; the scope (the user's: picture only, bands by height) | done |
| 1 | The lab: each stratum its solids (per species), arrivals by what newly lies, losses from the strata holding them, a change in place where nothing is held up | done |
| 2 | The picture: the level's strata as bands by height (each its rows), the pile its own; the per-pixel source and the truth | done |
| 3 | Records (none move: the commit gate's sessions and goldens as they were), the look | done: signed off by the user, 2026-12-14 |

## Phase 0: what a sediment's colour is today

- **One row a vessel.** Its solids' reflectance (`SOLID_ROW`) is mixed by mass from every solid its cell holds
  (`optics_scene.cpp`, Stage 457: each solid's share remixed under its liquid), and read for the heap (`shade_layer`'s
  `row_at(start + ROW)`) and the haze alike. A heap of sand with a blue sludge on it is one greenish colour.
- **What is held up is one share of all its solids** (Stage 316's `suspended`), not a share each: so what newly lies in
  a step is a share of each solid's amount, and what lies of a species is its amount times one less that share.
- **A pour takes solids only from the cloud** (`carried`: the slice of its cloud a pour reaches), as a share of the mix;
  a heap over the lip pours as the mix too. Nothing takes the top of a sediment first.

## What a stratum's own solids need

- **Its solids** (each species' volume in it). What newly lies of each species (its lying amount less what the strata
  already hold of it) is the arrival's composition; a species that lies less leaves the strata holding it, from the
  top. Where nothing is held up and one solid turns into another (copper hydroxide to copper oxide, heated), what one
  stratum lost of one is given back to it of the other: the change in place, a black layer where the blue one was.
- **Its colour** is its solids' row, mixed as a vessel's is today. The picture draws the level's strata as bands by
  height (each stratum's bulk over the floor's area, the liquid's layers' way: Stage 47's band table, its rows a set
  each), and the pile in its own points' colour.
- **In the lab** (a choice): a decant or a heap over the lip taking the top stratum first is a behaviour change (its
  solids are not the mix): records move where a sediment pours.

## The user's choices (2026-12-14)

1. **Picture only**: each stratum's solids saved, not digested, as 473's strata; the lab's pour as it is (the mix). A
   decant taking the top first is a later stage.
2. **Bands by height**: the level's strata each a band of its own colour by height, as a liquid's layers are drawn;
   the pile its points' colour.

## As built (phase 1)

`Item::Stratum::solids` (each species' m³; saved in the stratum's record, not digested; a stratum saved without them
takes its share of the solids at the next step). `follow_strata`:

1. A solid of which the strata hold more than the cell has (dissolved, reacted) leaves the strata holding it, from the
   top down.
2. Then what lies, as a whole (Stage 316's lying volume), against what the strata hold: more is an arrival made of what
   is held up (the cell's solids less the strata's), less is lifted from the top down (each stratum's solids alike).
3. Where nothing is held up, an arrival goes first to the strata that lost a solid this step, as much as each lost (a
   change in place); then a point, rain or growth on the top as at Stage 473.
4. Like neighbours merge only with the same solids (a precipitate's rain over a sand's is two strata).

A first try took what lies of each solid as its amount times one less the held-up share: that share is one for all
the solids (Stage 316), so a heap of copper oxide under a fresh cloud of copper hydroxide read as partly held up and
rained back mixed with it. By the strata's own record it stays whole (0.158 cm³ of 0.158), the precipitate's rain over
it copper hydroxide and the oxide its hydroxide turned to in the cloud (some 10 %).

## As built (phase 2)

- **What each part is made of** (`sediment_lie(..., bands)`, `optics_scene.cpp`): the strata walked as
  `contents::stack_of` stacks them (its `covered`: what each burying rain covered of the pile). A rain is a band of the
  level, and a rain that buried the pile holds what it buried of it, by the pile's mix. A point is the pile's. All level
  (a sludge, or nothing over the level) makes every stratum a band in the order it arrived. Each band's top is its
  share of the level's bulk (to a 1024th).
- **Its sets.** Each band, and the pile, is coloured by its solids' rows (visible and long-wave), mixed from its own
  solids as the vessel's are (`add_powder`, `wet_powders`: the vessel's mixing
  factored out, by mass with each solid's density and grains as the cell holds it, wet under its liquid). Each solid's
  share is kept to a 1024th. A pile that is none (all of it under the level's top) takes its top band's colour. A part
  whose rows are the vessel's own (to a millionth) is coloured by the vessel's own set (its key 0), and parts of one
  colour share one set (a copy of the vessel's set, its solids' rows theirs): a sediment of one solid writes no table
  and is traced as it was. The strata's table sits in the vessel's own `TEMPS_ROW` from `SEDIMENT_AT` (160, after the
  contents' temperatures): how many parts, the first of its sets, each band's top in the lie's frame (`contents::level_of` at the vessel's turn, drawn to
  the vessel's grain; the top band's top is the sediment's level), and each part's key (`SEDIMENT_KEYS`). The table
  and its sets are in the body's signature.
- **The per-pixel source.** Where a ray ends in a sediment (`trace_body`), `stratum_of` reads its level along the lie's
  up from where it ended and picks the band under whose top it lies, else the pile, and its key. The ray's slot keeps it as its
  "how" (3 + the key; 3 alone its own colour, as before), and so do its route (a beam's rays ending in
  two strata are two routes) and a beam's branch. `slot_does` and `beam_layer` colour by `sediment_set`. No layer
  field is added, and a vessel without strata reads its own set, as before.
- **Measured against Stage 473** (`make pass-ab BASE=9a49a929 WHOLE=1`): with a set for every part, the bench's play
  moved in single precision from its infrared mark on (81 of 32,400 pixels, 10 over 1 on the eye metric, the worst
  1.7, none visible; rays 599,793 to 603,234): its sediment is one solid, its parts' rows the vessel's but for the
  last bits, and a ray's route counting its part split its beams. Hence the keys: a part of the vessel's own colour
  is its key 0. With them, 12 of the 13 plays and every mark of the bench's in double precision are the same bits;
  the bench's last mark (infrared, at 600 times) in single precision is not (91 pixels, 11 over 1, the worst 1.7, none
  visible). That mark is not reproducible from run to run of one source: this stage's tip gave digest 910a… in one
  run and 6f3b… in the next (the commits apart by docs alone), while one run's two builds of it agree (`make pass-ab
  BASE=92805846 WHOLE=1 ONLY=bench`: same bits). Its difference from 473 is not this stage's to tell (Open).
- **The truth** finds the same stratum from where its exact ray ended (`exact_group`), and colours by it.
- **Tipped**, the bands are levels in the room (the lie's frame), as the sediment's level is.
- **Copper oxide under copper hydroxide** (`test_strata_lab.cpp`): the hydroxide's sludge buries the oxide's heap
  (Stage 473: the sediment then all level), so it lies as two bands, the oxide's black one under the hydroxide's blue one
  (0.58 cm and 0.94 cm over the foot, 450 nm over 650 nm 3.72 in the hydroxide's band, against 3.21 for all of it mixed).

## Open

- Each stratum its own grain size and packing (T-SEP-12's size classes) is not this stage's.
- The study's bench play, its infrared mark in single precision: its digest moves between runs of one source (above);
  why (a thread's order, a cache the runs share) is not found.
- The flat tier (`ui_flat.cpp`) draws the sediment in the vessel's one colour.
- What is held up (the haze, the flocs) is the vessel's mix, as before; a cloud's own solids (what is held up less what
  lies) would colour it alone.
