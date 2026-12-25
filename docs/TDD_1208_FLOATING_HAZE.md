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

### 4.1 freezing_point 11 and 12's bath: no grounding (question 1359)

Asked whether the bath's heap touches its floor (question 1359: the picture follows the simulation; name which it was).
It does not. Traced tick by tick on the runners (an env-guarded probe in `floored_of`, not landed): the bath is aground
(the liquid its heap's pores need, `needs`, past what there is down to its floor, `deep`) until the salt's brine bears it,
`needs` 6.004e-5 m³ under `deep` 6.023e-5 m³ at lab 47.9 s, and afloat after, never aground again: one lift of 78 mL,
real and gradual. The "off 0, sediment 83 mL" pictures of the first probe were the walk's bisection replaying times
before the lift.

What does go at once:

- **Step 11 (lab 67 s and 76 s), while the drawn lift rises.** It moves a third of SM1's reach a picture, but it goes
  on by views, not by the lab's time: a walk's frame halved to 0.5 ns still moves it a share, by 8.2 over 7 tiles. What
  it leaves on its floor (a bed seen through, its haze) thins all over at once a picture, which no reach bounds.
- **Step 12 (lab 163 s), after it has risen.** The floating heap's flat top drops 0.67 cm in one picture (5.651 to
  4.977 cm, 1.6 s of lab a frame) while its surface rises 0.21 cm and what floats is all but the same (6.534e-5 to
  6.520e-5 m³): its heap's foot dips under its surface, and cut there (§2), vanishes rather than moves.

Next: what floats under its surface drawn in its bed's own haze, as asked (question 1135: "in its bed's own see-through
haze"), not vanishing: its slabs' and its cone's parts under its surface a chord of the bed's wet scattering in
`bed_depth` (shared by the pass and the truth), the bed's code written while all of it floats too.

### 4.2 Main merged over Stages 693 and 701 (2026-12-25)

Main brought Stage 693's bound of the lab's lift (`Item::Lift::allow`: a picture's share no more than moves either heap's
free cone by SM1's reach, `contents::heap_passes`) and Stage 701's `Item::Going` (a heap dissolving away drawn going). 693
does not do what the drawn lift is for: it bounds the lab's own lift, its state (the floor's heat reads it), a share a lab
stamp (a run, a command: many a frame at fast forward), where the drawn lift goes on by views, a third of its share a
picture, along `Lift::drawn`. Both are kept: the lab's lift rises by 693's `allow`, and the drawn lift is made from it
(`allow` set first, then `shown` copied, its share a third of SM1's reach over the depth); every picture (`slabs_of`, the
strata in `item_view`, `yet_to_rise(.., true)`) reads `shown`, as before. 1208's `rise_of` (one lift's step, left from
the second drawn lift taken out) went for main's `rises`. `Going` reads the view's sediment, so it follows the drawn
lift; a lift moves no solids, so nothing lifted is drawn going. Owed to the gate: `float.11` reads its heaps from the
view, which now follows the drawn lift, not the allowed one (if it fails, the drawn lift's share is bounded by
`heap_passes` too); `float.10` and `float.12`; the walks of §4 were made without 693, so the bath rows may read
otherwise. By reading, uncapped it was a coin's toss: float.10 (Stage 693's case, the 10th in the file) asks each heap's free
cone to move no more than 1.05 px a picture, and the drawn share's cube-root curve moves it up to 1.97 times its height
(4.8 cm, 56 px) a third of 650's share (some 1/106) a picture: 1.03 to 1.07 px. So the drawn share is bounded by
`heap_passes` too, from where it was drawn (`Lab::Impl::shown_on`, its `t` from the curve's inverse); `lifted_heap` is the
heap both bounds read.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1208.1 | the index rule and the drawn lift from Stage 891's branch, without a heap standing on its floor | done |
| 1208.2 | what floats cut at its surface in a bed seen through, where it is drawn (pass and truth) | done |
| 1208.3 | `sediment_flat_residue` mended (`contents::FLAT_FIRST`) | done |
| 1208.4 | freezing_point 11 and 12's bath (§4.1): no grounding, traced | done |
| 1208.5 | what floats under its surface in its bed's haze (§4.1 Next) | open |
| 1208.6 | docs; the walks on the final commit; ask; land | |
