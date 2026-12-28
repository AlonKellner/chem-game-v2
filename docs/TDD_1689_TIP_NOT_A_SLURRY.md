# Stage 1689: grains in liquid are not tipped (step 1 of the user's note 14)

GAME_SPEC §13.3 "What the pair can do" (the paragraph on a hand tipping pieces), the `tip` row of §13's command table, §18 TS1. The
user's play note 14 of 2026-12-27: "The 'tip in X' option should be dropped. It breaks many experiments, and makes filtering irrelevant."
The Judge's plan is four steps; this is step 1 only. Dry tipping, the command, the chip, the schema, the C API and the spec's other
words stay (steps 2 to 4); so does the liquid that goes with a lump (step 2's).

## The line

The first version of the rule (any liquid standing free over any solid) refused the density jar's lumps, the specific-heat bath and the
metal-unknown cylinder, which are no slurry: nothing there is to filter. The Judge's terms: one rule by what the solid is. Grains in
liquid cannot be tipped apart from it and need a filter; a single piece goes over the lip whole, as at a real bench.

The kernel has the line already: Stage 316's `lump` (`lab_pouring.cpp`, `flocs::SETTLING_GRAINS` = 1000, §11 "A lump"): a solid of fewer
grains (`CellState::particles`) than that lies whole where its density puts it, whatever a suspension does, and is drawn so; a solid of
that many or more is a bed of grains, hung in the liquid and sedimented in it. Found in the kernel, not drawn from a bench or a species.

## The rule

`Lab::Impl::slurry_of(item)`: liquid stands free over the vessel's solids (`free_liquid_m3` over `ItemView::SLURRY_FREE_ML`, 0.1 mL: the
liquid less what the solids' pores keep wet, Stages 773 and 1167, and a filter's paper or frit holds, `holds_ml`; or the heap's own void at its packing, as much liquid as its solids' volume, where the pores' figure is none: a paste is
no standing layer; the shipped test of puzzle 76 leaves 0.177 mL over 0.179 mL of brown precipitate and tips it, as main accepts) and the vessel holds a
solid that is not a lump (a layered vessel's layers together). A lump alone is a piece; a lump among grains is in the slurry (refused).
Shown as `ItemView::slurry` (and `loose_ml`).

- `cmd_tip` (`do: "tip"`) from a slurry is refused: "pour it through a filter" (`refuse("pour_through_filter", ...)`), the lab unchanged.
  A `pour` is not touched.
- `actions.cpp` `vessel_over_vessel` offers no `tip:` chip over a slurry, so no player's route shows one; the pour chips stay.
- The wording follows the target, one rule: where the `tip`'s target is itself a filter (paper or frit) the refusal reads "pour it through a
  filter: pour it into "funnel", not tip it"; otherwise "pour it through a filter".
- Grains dry or only wetted, a damp cake on a paper, a lump in water, a vessel with no liquid: tipped as before.

## What the player sees

With no tip chip offered the player seldom meets the refusal: the pair shows the pour chips and no tip. A typed or scripted `tip` (the
text player, a bench's own script) is refused with the message, which is the lab's usual refusal: the screen paints a refusal's reason
only in the shut Details panel today; the notice line is Screen's later stage.

## Tests (`native/tests/game/test_tip_slurry_1689.cpp`, written first)

1. Refusal with the exact message for a tip of all and of one species, from grains under water and from exactly 1000 grains; nothing
   changes; the pour is not refused.
2. Both sides of the line: a lump under water and 999 grains are tipped; a lump among grains is a slurry whichever is named.
3. Dry grains and grains wetted by 0.05 g of water are tipped.
4. At a person's pace (`reach::locate`, a glide of 30 frames, every frame's tree read): no `panel:tip:*` over the slurry on any frame;
   the chip over dry grains and over a lump in water, which press and tip.
5. Every bench of the experiments' and the puzzles' catalogues opened: the vessels that are slurries are exactly the named set, which is
   empty (no shipped bench opens a slurry).
6. The sweep (`parts 6`): every tutorial that tips followed with its own gestures to its end; one stuck where a tip is not offered fails,
   naming its experiment. Every puzzle solution is played by PZ1 (`test_puzzle_solutions.cpp`), a refused step failing it by name.

Run before the rule existed (commit `7471fc49f`, run `e63849044`, https://github.com/AlonKellner/chem-game-v2/actions/runs/52217470194),
for the first form of the tests: the refusal and chip cases failed on every check; the sweeps pass on main, which is all a sweep can say
before the rule. After the rule they are the proof that nothing the main accepted is refused: the same steps are accepted as on main, and the
slurries the shipped plays meet are none.

## Puzzle 76 (Stage 1321's test) stays as it is

`test_puzzles_1321.cpp` tips the brown precipitate from "water" into the funnel after pouring the water off, leaving 0.177 mL over 0.179 mL of
precipitate. That is a paste (the heap's own void at its packing), not a standing layer: tipped as on main; the test is unchanged and
passes. A pour moves a vessel's liquid and its dissolved, never its grains (the lab's `pour`), so a step that "pours the slurry into the
funnel" would leave the grains behind: this stage did not change the puzzle's road.

## Puzzle 4's two roads (Stage 1667's test)

`test_puzzle_no_room_1667.cpp` held two roads that tipped the chalk out of A under its water (0.5 g, then 0.1 g, carried to B). The chalk
is 1,000,000 grains in water: a slurry; the roads cannot be played any more and are dropped (Puzzle and the Judge agreed); a test of the
refusal in A stands in their place.

## Records

No record or golden moves: the shipped puzzle solutions, tutorials, plays, sessions and benches all keep their steps and results.
