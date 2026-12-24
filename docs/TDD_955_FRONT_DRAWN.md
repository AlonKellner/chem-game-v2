# Stage 955: a front between two layers drawn as its profile

GAME_SPEC §6, §12.1 ("A front drawn"). Stacked on Stage 909, which holds a front between two layers of a column as the
two layers, with the closed form of two media meeting on their link (`Edge::age`, `front_path`, `SETTLED`). Before 909
the many thin layers drew the front as a stair of bands, graded by Stage 455's linear runs; after it, two layers meet at
a sharp step on the screen. This is 909.6's drawing part (TDD_909 "What reads by height": `LayerView::front_mm`).

## The design

- **The lab.** `LayerView::front_mm` (`lab.hpp`, beside the split's `across_mm`): the front under a layer, its
  half-width √(D t) in mm. `lab_views.cpp`'s `mark` fills it where two layers mix: t the age of the column's link
  between the layer's cell and the next one down that holds liquid, D what is dissolved in the two by its moles at the
  vessel's temperature (Stage 112's own D for `across_mm`). 0 where they do not mix (`apart`), where there is no link,
  where the link is `SETTLED` or of age 0, and under the lowest layer. A front kept inside a layer (Stage 546's slabs)
  keeps it on its lowest slab alone.
- **The scene.** `bands_of` (`optics_scene.cpp`) keeps each band's front, and after Stage 455's runs writes it into the
  colour's α on both sides of the boundary as −l, l = 2 √(D t) in cm (the erfc's unit, as Stage 112's profile scale),
  drawn to 2 % in its logarithm (Stage 112's: a slowly spreading front keeps its pixels' histories). It replaces the
  linear run on that side. The half-width is capped at **an eighth** of the thinner band's thickness, not the half
  first proposed: each band reads one neighbour (the nearer boundary's), so where its two sides' runs meet at its middle
  the share jumps from one neighbour's to the other's. At an eighth that jump is 0.5 erfc(2) = 0.23 % of the difference,
  unseen; at a half it would be 24 %.
- **The source.** `band_in` (`optics_pixel.glsl`): an α below 0 runs on into the neighbour by 0.5 erfc(|z − b| / l), b
  the band's bottom or top, with Stage 112's `erfc_of` (Abramowitz and Stegun 7.1.26). The reference renderer and the
  single-precision CPU pass compile the same source, so the truth draws it too.
- **The rest that reads the table.** O1 (`optics_reference.cpp`) holds a front's −l the same on both sides of its
  boundary and finite; `bands_alike` (Stage 553) takes a front's change of scale as moving a share by at most a quarter
  of its relative change (the steepest of 0.5 erfc(x / l) in ln l is 0.242), a front come or gone as unlike; the flat
  view (`ui_flat.cpp`) draws it in its slices, by an `erfc_of` of its own over `chem::portable::exp`.
- **Left as it was.** A boundary of liquids that do not mix, a settled link and a tube's slugs stay steps. The index's
  runs (Stage 537) are not changed: across a front the index still steps, so a level ray is bent at the boundary as
  before (O39; the test reads the colour with straight rays, as Stage 455's does).

## Phases

| Phase | What | State |
|---|---|---|
| 955.1 | `LayerView::front_mm` from the column link's age and D | done |
| 955.2 | The band table's −l, the cap; `band_in`'s erfc; O1, `bands_alike`, the flat view | done |
| 955.3 | `test_front_drawn.cpp`: the half-width as √t; the colour down the column; immiscible a step | done |
| 955.4 | The shader's budgets re-recorded; GAME_SPEC §12.1 "A front drawn"; docs | done |

## Tests (`native/tests/game/test_front_drawn.cpp`)

On a bench of its own at twice the default scale (Stage 134's grid): the layers bench's beaker, green nickel sulfate
set out over blue copper sulfate.

- **(a)** Set out, the front is none. At 10 min its half-width is 0.687 mm, at 40 min 1.373 mm: 1.998 times, against √4
  = 2 within 3 % (the limit set first: D drifts as the two exchange).
- **(b)** Two hours on, half-width 2.38 mm, drawn at l = 4.77 mm (22 px). Down the column from 3 l under the boundary to
  3 l over it, no row's colour steps by more than **a quarter** of the two layers' ΔE (the share set before any number
  was seen): the steepest is 9.8 of 97.1 (10 %). The same scene with the front taken out steps by 64.0 (66 %, the check
  firing on a step: ≥ 60 %). Each layer's middle is its own colour (within 2 % of the ΔE), and the pass's reading is
  the truth's at the boundary's rows (O2).
- **(c)** Dodecane set out over the blue, ten minutes on: `apart`, `front_mm` 0, and no α below 0 in its table.

## What moved

- **Pictures**: every column of two or more layers that mix, once its link has aged (a fresh pour, a set-out bench, a
  split side's own layers): the boundary blurs over some millimetres in an hour.
- **Digests**: none. The lab's digests do not read the view; no golden was re-recorded.
- **Budgets**: `tools/shader_budget.json` written out +24 (`corner_step`), +40 (`relay_step`), +284 (`step_pixel`);
  `tools/pass_budget.json` +32 SPIR-V instructions in each of 10 passes, written out +0.06 % to +0.15 %.
- **§20**: 909's row `bands_sharp` (the bands drawn sharp) narrowed to `front_index_stepped`: the colour blends, but the index still steps, and the blend is capped at an eighth of the thinner layer.

## A look

`cd .claude/worktrees/stage-955 && make run`, the layers bench (`data/benches/layers.json`: green over blue, set out),
and an hour of lab time (the clock at 60x, or `{"do": "wait", "seconds": 3600}`): the boundary between the green and
the blue is a band of blended colour some 3 mm wide, where it was a sharp line. The same with a gentle pour of the
bottle's green onto the beaker of blue beside it (a fresh front: sharp at first, widening as √t).

## The frame on the GPU (the inbox's condition, request 669)

`make pass-times PLAY=layers BASE=origin/main TURNS=3 LOCAL=gpu`, run 2026-12-23 with no game window open. The passes of the layers play, summed per frame (median of its mark, 3 turns each, taken turn about):

| Version | Sum (ms) | Its turns |
|---|---|---|
| main | 7.04 | 7.02..7.15 |
| 955 | 7.43 | 5.51..7.60 |

The difference is +0.39 ms (+6 %), almost all in the screen pass (5.55 → 5.94). The two ranges overlap, so the difference is within the turns' spread, not beyond it. The whole frame was 12.68 ms on main and 12.22 ms on 955.
