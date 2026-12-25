# TDD 1208: what floats in a bed seen through is seen through under its surface (Stage 1208)

GAME_SPEC §11 (What floats, Stages 485, 645, 650) and §12 (a bed seen through, Stage 490; a thin sediment, Stage 891).
The inbox's question 1135 (B, 2026-12-24, on the user's behalf): Stage 891 landed without its index rule and its drawn
lift; this stage takes both, draws what floats in its bed's own haze, and closes freezing_point 3, freezing_ideal 2 and
freezing_point 11's bath with none recorded. It holds question 419's promise (A, 2026-12-23): Stage 720's own new rows
(fizz 2's flask, freezing_point 3's bath, freezing_ideal 2's bath) are mended, not recorded: fizz 2 by Stage 891, the two
baths here. And request 1219 (the user, 2026-12-24): the lying solve's flat residue under a cone (`sediment_flat_residue`,
on the known-wrong list since Stage 891) is mended here.

## 1. What was wrong

- **A solid of no index known made a seen-through bed opaque at once.** Salt (`sodium_chloride`, no index in
  `data/grains.json`) tipped on a bath of crushed ice made the whole bed an opaque sediment at its first grain
  (freezing_point 3's bath by 5.5, 37 tiles; freezing_ideal 2's, 10 tiles each lab).
- **What floats was drawn opaque white in a bed drawn all but vanishing.** Crushed ice in its melt is a bed seen through
  (Stage 490), but what of it floats was drawn as an opaque slab and cone (Stage 645), under its surface too: each
  picture of ice rising off its floor turned it from seen through to white.
- **What rose off its floor was drawn by the lab's own lift**, a share of it a lab command (many a frame, at fast
  forward), and that lift is the lab's state (the floor's heat reads it, Stage 766): the last of a heap on its floor went
  in one picture.
- **A sediment all in its pile covered a share of its floor** (`sediment_flat_residue`): the lying solve's first flat
  section (a millionth of the inside's height, some 0.1 µm) was taken for a thin sediment's depth.

## 2. The rules

- **A solid of no index known in a seen-through bed** is its own share of opaque grains (`optics_scene.cpp`, the bed's
  Mie sum): each its shadow, turned aside whole (t = 1 in `mie::grain_transport`'s place), not the whole bed opaque. A
  bed of such grains alone is opaque as before.
- **What floats in a bed seen through is seen through under its surface as its bed is.** Each floating slab, and the
  heap's cone over its top slab, is cut the share `open` of the way from its foot up to its liquid's surface as drawn
  (`lie[15]`); `open` is the bed's `heaps()` (1 at a heap's packing, 0 once a block: white as its bed goes white), in
  64ths. The slabs' and the heap's levels are as before (held as before, Stage 553); the cut is made where they are
  drawn, the same in the pass (`optics_pixel.glsl`: `seen_open`, `cut_of`, `slab_seen`) and the CPU truth
  (`optics_reference.cpp`, the slabs and `Inside::raft_from`, `optics_trace.cpp`). The share rides in `RAFT_LIE + 6`'s
  fraction (half of it; its whole the heap's top slab's index, read by `floor` in `stratum_of`); it is in the body's key
  and its change in the box of what moved.
- **The drawn lift** (`Item::shown`, saved as `shown_lift` and `shown_strata`, not digested): the lab's lift (`lift`, its
  state) as it is drawn, a third of its share a picture, its share drawn risen t³ / (t³ + (1 − t)³) of its way
  (`Lift::drawn`), on once a view at a tick of its own (`Lab::Impl::shown_on`); a guided wait's checks take views that move
  nothing (`Lab::glance`).
- **A sediment all in its pile covers no floor**: a thin sediment's depth is counted from the solve's first flat section
  (`contents::FLAT_FIRST`, its height's share, the solve's own `first`), not from the inside's lowest.

## 3. Tests

- `test_thin_sediment.cpp`: salt on a bath of crushed ice leaves its bed seen through.
- `test_float.cpp`: Stage 650's test with its glance check.
- `test_vortex.cpp`: the beaker's floor beside its cone bare again (lie 19 = 1.49, exactly); `sediment_flat_residue`
  off the known-wrong list (`data/simplifications.json`).
- `test_lay.cpp`: Charles's flask, its ice afloat, held as on main (3945 pixels held where main holds 3949).

## 4. The walks

On GitHub's runners, against main's own walk of the same base (`5fe189cf4`):

| experiment | row | main | 1208 |
|---|---|---|---|
| fizz | 2 jar | (recorded) | gone |
| freezing_point | 3 bath | 5.5, 37 tiles | gone |
| freezing_point | 11 bath | none | 8.2, 7 tiles |
| freezing_point | 12 bath | none | 8.2, 5 tiles |
| freezing_ideal | 2 bath (both labs), 9, 10 | (recorded) | gone |
| heating_curve | 4 cup | 23.3, 14 tiles | 22.2, 9 tiles |
| heating_curve | 5 ice, 12 ice | (recorded) | gone |

What each part does, by probes on the runners: without the drawn lift freezing_point 11's bath is 13.4 and freezing_ideal
8's bath 31.1; the drawn lift alone (no index rule, no cut) shows freezing_point 11's bath by 8.8.

### 4.1 Open: what floats touching its floor a moment

freezing_point 11 and 12's bath: the lab grounds its floating heap a moment (its liquid lowers until the heap touches its
floor: `Floored::off_m3` 0, `Item::afloat` made again), so 36 mL drawn afloat falls into the bed in one picture, and
leaving again the drawn lift starts from nothing. Main does the same, unseen (its floating ice and its bed both opaque
white). Asked of the inbox (question 1359).

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1208.1 | the index rule and the drawn lift from Stage 891's branch, without a heap standing on its floor | done |
| 1208.2 | what floats cut at its surface in a bed seen through, where it is drawn (pass and truth) | done |
| 1208.3 | `sediment_flat_residue` mended (`contents::FLAT_FIRST`) | done |
| 1208.4 | freezing_point 11 and 12's bath (§4.1) | open (question 1359) |
| 1208.5 | docs; the walks on the final commit; ask; land | |
