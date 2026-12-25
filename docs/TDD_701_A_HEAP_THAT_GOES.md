# TDD 701: a heap that goes, a pixel a picture (Stage 701)

GAME_SPEC §11 (Stages 650, 693), §18 SM1. The user, 2026-12-22 (inbox request 164, "all as recommended"): Stages 675
and 693 land with heating_curve's step-12 row, and "the last of a solid drawn going a pixel a picture, with its vortex
following" is the next stage, with dew's frosted heap (Stage 695, request 175: its peak drops at once, twice). Built
on Stage 693's branch (`heap_passes`, the bound of a heap by its free cone).

## 1. The rows

- heating_curve step 12 (The first plateau), the stirred beaker of ice: 21.0 on 3 tiles (Stages 675, 693; main 6.4 on
  1). By its scene, the last ice on its floor melts in one picture: its pile (0.21 cm, some 2.5 px) goes, and the
  vortex, whose depth `contents::swirl` takes from what lies on the floor, deepens 3.59 to 3.89 cm (some 3.5 px).
- dew step 1, the frosted beaker (ice 110 g, salt 40 g, water 15 g): its heap's peak drops at once at the lab's 0.02 s
  and 239 s (17.2 and 6.5; Stage 695's walk of the experiments left to themselves).

## 2. The rule

A heap's height is its free cone's, h = (3 s² V / π)^(1/3) (Stage 693). Between two pictures (a stamp: a run, a command)
the heap on a floor, as drawn, falls by no more than SM1's reach at the bench's fit: `contents::heap_least(bulk, s, cm)`
gives the least bulk the next picture may draw. Where the real heap is less, the rest is drawn going:

- `Item::Going` (a cache, neither saved nor digested: `state_tables.cpp` derived) keeps the heap as the picture before
  drew it, its solids and strata as last drawn with any of it real.
- `Lab::Impl::going_into`, at the end of `item_view` (shaped vessels): `ItemView::going_ml` (cm³ of its own) and
  `going` (its solids scaled to it, for their colour), and its strata where none is left. Nothing else of the view
  holds it: `contents`, `solid_ml`, `strata` with any real, `off_ml` are as they were, so no condition, reading,
  notebook or record sees it (conditions read `contents`, `solid_ml`, `rests_ml`).
- The scene (`optics_scene.cpp`) adds `going_ml` to the floor's sediment, the bed's rest and its bulk, and `going`'s
  solids to the solid's colour.
- The vortex: `Lab::Impl::vortex(x, extra_cm3)` (the swirl with that much more on its floor and as much less liquid
  over it, not cached) where something is drawn going.
- Only what left its solids is drawn going (its solids' volume fell), never more than the picture before drew going and
  what went since: a heap stirred up into its liquid is drawn as it is held up. What goes is drawn as what went of each
  solid (a mixed heap's dissolving part, not the one that stays).
- Not drawn going: a heap whose mass left the vessel with it (poured or tipped: the vessel's condensed mass fell by half
  what its solids lost, or more; its gases aside), which is gone at once where it lands; a level sludge (looser than a
  heap), drawn as it is. A heap that grows is drawn as it is. With something afloat (its sediment then its strata's)
  no strata are added for what goes.
- The vortex over what goes: `vortex(x)` scaled by the swirl's share with that much more on its floor over its share as
  it is, so the two are alike as what goes comes to nought.
- As Stage 693's lift: a picture is a view's stamp, and SM1's reach is taken at the bench's fit (a view zoomed in sees
  up to its zoom in pixels).
- Reviewed (a subagent, on the diff): it found the strata added with something afloat counted twice, a stirred heap
  drawn going, stale strata, gases counted as poured, the vortex's step at the end, a mixed heap's colour; all mended
  as above.

## 3. Tests

- float.12 (`test_float.cpp`): `heap_least` against the free cone; 20 g of salt dissolving in 300 g of water at 60 C,
  a picture a second: 88 pictures, the heap 2.05 cm high at first, falling by 0.0851 cm (a pixel) a picture at most;
  drawn going past its last solid, and gone at the end; its contents never hold what is drawn going.
- The related lab tests (`state*, schema*, save*, smooth*, view*, strata*, contents*, stir*, vortex*, ice*, freezing*,
  heat*`): 115 cases, 185,097 assertions, passed.

## 4. Walked

On this machine (`chem_tool smooth heating_curve`): step 12's row gone (main 6.4 on 1 tile; 693 21.0). Step 10's rows
are main's (20.9 at 41.7 s among them, as on main).

## 5. Phases

| Phase | What | State |
|---|---|---|
| 701.1 | The rule, the view, the scene, the vortex; float.12 | Done |
| 701.2 | heating_curve walked here | Done |
| 701.3 | dew walked (Stage 695's walk, on the runners, 701 at 561eaf864): its two finds as on main, frosted 17.2 at 0.02 s (its first picture: no heap going, outside this stage) and 6.5 at 239 s; the record's row stands: nothing new or worse | Done |
| 701.4 | The full walk on the runners, on the final commit; the gate | |
| 701.5 | The sign-off: the inbox, on the user's behalf (request 236); dew's walk and the full walk still to run, a new or worse row to the inbox | Done |
