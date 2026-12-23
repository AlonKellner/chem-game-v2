# TDD 720: a tip falls over time (Stage 720)

GAME_SPEC §12.3 (the screen's flows, Stages 265 and 666) and §18 SM1. The inbox's question 213 (B, 2026-12-22, on the
user's behalf): the screen alone; the heap shrinks and grows over some 0.4 s, and a short stream of grains in the heap's
colour falls between; a tip at a rate (C) is never built here (Screen's, q210).

## 1. The rows

`tip` (Stage 50) moves a solid from one vessel to another in one lab step: the heap left its vessel and was in the other
in one frame, with nothing in the air between. Stage 666 eased what a vessel gains or loses at once of its liquids only
(it skips phase `s`). The SM1 rows this stage mends, each a heap in or out in one frame on main (walked on this stage's
final commit, against main's records):

| Experiment | Step | What | Main's |
|---|---|---|---|
| quota | 4 (About 1.90 g of malachite) | beaker | by 31.2, 1 tile |
| quota | 16 (Hand them in) | dish | by 63.2, 3 tiles |
| yield | 5 (What the balance says) | beaker | by 62.9, 1 tile |
| alum | 19 (Dry on the suction) | bath | by 7.9, 6 tiles |
| freezing_ideal | 2 (Stir it) | salt, the ideal lab and the real lab | by 15.1, 11 tiles each |
| heating_curve | 4 (Stir the cup) | cup | by 16, 12 tiles |
| quota | 13 (The crystals onto the paper), 14 (Drained) | funnel | by 51.5, 3 tiles; by 48.8, 2 tiles |
| quota | 6 (Until the green is gone) | beaker | by 53.5, 2 tiles (worse than its record on main) |
| alum | 14 (Until it has run through) | crucible | by 19, 3 tiles |
| yield | 12 (Until it has drained) | funnel | by 27, 4 tiles |

(quota, alum, freezing_point, freezing_ideal and yield walked on GitHub's runners on the merge with main and on main
itself, 2026-12-23: freezing_point 12, 13 and 14, freezing_ideal 8, 9 and 10, yield 6, quota 13's beaker, alum 4, 5, 16
and 18 stand on main's walk alike, main's own.)

## 2. The law

`note_flows` keeps each vessel's solids (phase `s`, not its wall) as its steps change them (`Flowing::solid`,
`Flowing::solids`). What its solids' volume changed by, as far as all it holds changed with them (so not what
dissolved, settled out, froze or melted where it was), and seen (a level change of `SEEN_FLOW_PX` at the screen's scale),
is a heap that came or went at once: `Flowing::Heaped`, the screen's clock it came at and each species' change (a species
gone whole, the negative of what it had). `drawn_item` draws each species less what it has yet to bring (more, what it
has yet to lose) over `TIP_S` = 0.4 s of the screen's clock, a smoothstep; its grains as many fewer (their size kept),
what it holds up (`held_sizes`), its strata, its slabs and what floats as much less. A heap from or to nothing stands as
high as its volume's cube root: its volume eased by the cube, so its height falls or rises as the ease does and its last
grains do not go in a frame.

**The grains between.** While a vessel loses a heap, and another gains one at the same moment, the giver as drawn is
given a solid `Aloft` (Stage 475's powder stream): what it lost, at `TIP_TURN` over its lip with `TIP_HEAD_CM`, falling
over the gaining vessel's mouth for the time a fall from the one to the other takes (`sqrt(2h/g)`), all of it left by the
time the last can land. Its colour is its own solids'. The lab has nothing aloft: only the drawing has.

## 3. Tests

- `smooth: a heap tipped out whole leaves its jar and lands in the flask over the 0.4 s of a tip, not in a frame, its
  grains seen falling (Stage 720)` (`test_smooth_screen.cpp`): fizz's 2 g of malachite tipped from its jar into the acid.
  The jar's pile (lie 23) falls to nothing, the flask's rises, neither by more than a fifth of its change in a frame, each
  moving over at least 12 frames; the grains' stream (`jar~stream`) seen in at least 10 frames and in none past the tip.
  On main's drawing it fails: the jar's whole pile (0.79 cm) goes in one frame.

- `smooth: a tray of wet ice tipped out goes as the wet bed it lay as, seen through, not white at once (Stage 720)`:
  heating_curve's ice tipped from its tray into the cup; for the tip's first 12 frames the tray's ice stays a bed seen
  through (lie 19 none) with its wet surface (lie 14), its level going by a little a frame.

## 4. The walk

The tip family (heating_curve, fizz, quota, freezing_point, freezing_ideal, alum, yield, copper_cycle, molar_volume,
hydrogen_volume), on the stage's commits; then those it reaches on the merge with main. The rows above are gone.

**Rows the walk found new, and what came of them.**

- heating_curve 4, cubes (by 12.2, 11 tiles): the tray emptied by the tip was drawn with what goes as a dry, grainless
  heap. A species gone whole was noted with its volume negated but its grains' count not (`put(w, -share)`), so the
  drawn copy restored none: no grain, no bed seen through (Stage 490), opaque at once (lie 19 0 to 1 in the tip's first
  frame); and its strata, its liquid in its pores (4e-8 mL: what made it wet, lie 14 and 48) and its wetting were the
  emptied view's. Now the heap's entry keeps them as they were (`Heaped`'s `strata`, `bed_share`, `wet_ml`, wetting),
  its grains scale with it (one at least while any is left). Gone; its lies now change at the tip's end only, where
  nothing is left to see.
- **fizz 2 (flask, by 25.1, 9 tiles), freezing_point 3 (bath, by 5.4, 18 tiles), freezing_ideal 2 (bath, by 5.3, 8
  tiles, each lab): not the blend's.** Traced frame by frame, the heap arriving grows smoothly from nothing; but an opaque
  sediment (one whose bed is not seen through: lie 19) covers the floor at any thickness, so the frame its first grains
  arrive every ray that reached the floor stops on it (fizz's floor band 2.4 % darker at once; the bath's sediment
  bounds, lies 32-33, set at once). On main the whole tip came in one frame (the salt's own rows, by 15.1, are gone
  here). The inbox (question 419, A, on the user's behalf): left as main's rows, not recorded; their fix is a renderer
  stage of its own, next (below).
- Main's own, standing on main's walk too: heating_curve 10 (ice), quota 6 (beaker, worse than its record on main),
  alum 4 and 5 (bath), alum 18 (crucible, worse on main).

## Phases

| Phase | What | State |
|---|---|---|
| 720.1 | the heap eased (`Flowing::Heaped`, `drawn_item`), its test | done |
| 720.2 | a pile from or to nothing by its height; grains, held up and strata scaled | done |
| 720.3 | the grains falling (`tipped_out`) | done |
| 720.4 | the tip family walked, the rows it mends; a heap a tip's only where another vessel has it too (pairing) | done |
| 720.5 | a reaction's gas as its heap arrives; an emptied vessel's going heap as it lay (heating_curve 4) | done |
| 720.6 | the floor rows traced to the opaque sediment (q419 A: a renderer stage next) | done |
| 720.7 | merged with main; the five walked on the runners against main | done |
| 720.8 | sign-off | signed (inbox request 533) |
| 720.9 | its own gate on the merge with Stage 758: test_threaded .2 and .6 and density_column .3 (see below) | done |

## Open

- **A thin opaque sediment covers the floor at any thickness** (fizz 2, freezing_point 3, freezing_ideal 2; every
  precipitate's and every pour's first grains): the next stage (q419), in both tracers (the pass and the truth) — such a
  layer covers a share of the floor by its depth over its grains' size.
- Stage 764 (Screen's, after it lands): what a heap covers is not eased again by its `Flowing::Change` entries.


## 720.9: its own gate after the land was refused

Stage 720's land (after Stage 758's, merged) failed its own gate on `lab_tests.threaded.2`, `threaded.6` and
`density_column.3`. Three causes, all of the screen's time:

- **The ease timed by the screen's clock.** A frame made on the thread under its painting (Stage 502), of the view its
  steps began from, and one made after its steps saw a different share of TIP_S. Now `Flowing::Eased`, as Stage 764's:
  the lab's steps the view shows since the tip was seen, at the clock's speed then, and the screen's time spent paused
  (`eased_s`, `eased_now`, `paused_s`).
- **A tip made during a command's long wait** (density_column: the beads tipped, then 65 s waited by command with no
  frame) was eased from the frame that first saw it, long after: a tip the lab made a TIP_S or more before its frame is
  drawn where it is.
- **The grains drawn on by what the frame owes the lab** (`ahead`, Stage 264's, for a lab's own falling bits): a tip's
  grains are timed by the view already, so `ahead` drew them on twice, more under the painting than after the steps;
  the stream's first frame had no length on one screen and was a body on the other. A tip's stream takes none
  (`its_ahead`), and none is drawn before a grain has left (nothing aloft yet).

`test_threaded.cpp`'s second test composes each screen's first scene of the view it starts from first, as Stage 764's
does (a scene is made against the last; the threaded screen's first is made, under its painting, of a view the plain
screen never composes).
