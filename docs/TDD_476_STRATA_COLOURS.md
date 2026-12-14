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
| 2 | The picture: the level's strata as bands by height (each its rows), the pile its own; the per-pixel source and the truth | |
| 3 | Records, the look | |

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

## Open

- Each stratum its own grain size and packing (T-SEP-12's size classes) is not this stage's.
