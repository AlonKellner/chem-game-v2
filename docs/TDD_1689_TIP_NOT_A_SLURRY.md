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
liquid less what the solids' pores keep wet, Stages 773 and 1167, and a filter's paper or frit holds, `holds_ml`; or, if more, the
heap's own void at the kernel's packing) and the vessel holds a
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
5. Every bench of the experiments' and the puzzles' catalogues opened (more than 100, counted): the vessels that are slurries are exactly
   the named set of 41 (e.g. `puzzles/no_room.json:cup_a`, `puzzles/swap.json:chalk_in_water`, `puzzles/count_the_acid.json:big`,
   `benches/ksp.json:lime`). The first form of this test said the set was empty and passed: its `for` ranged over a temporary
   (`parse(...).at("experiments")`), which dangled and opened no bench, so it checked nothing; it is kept in a variable now and the count
   of benches is required, so a sweep that sweeps nothing fails.
6. The sweep (`parts 6`): every tutorial whose scripted steps tip (counted over the whole catalogue: at least 30 required, today 33, and each part
   required to follow exactly the share it owns) followed with its own gestures to the step of its last tip; one stuck where a tip is not offered fails,
   naming its experiment. Every puzzle solution is played by PZ1 (`test_puzzle_solutions.cpp`), a refused step failing it by name.

Run before the rule existed (commit `7471fc49f`, run `e63849044`, https://github.com/AlonKellner/chem-game-v2/actions/runs/52217470194),
for the first form of the tests: the refusal and chip cases failed on every check. The sweeps cannot fail before the rule.

## On the base (main's code, before the rule)

- passes on base: tip slurry: grains dry, and grains only wetted, are tipped as before (Stage 1689): that is what it says: the rule changes neither, it guards them from the rule.
- passes on base: tip slurry: every shipped tutorial that tips is followed to its last tip with no tip refused: the same steps accepted as on main (Stage 1689): nothing is refused on the base, so it can only fail where the rule exists, and then it names the tutorial.
- passes on base: filter cake: half a wet bed tipped out takes half what its view tells its pores keep, its salt in the liquid's proportion (Stage 773): the case now pours the free water off first, which main accepts as well; it guards the tip's accounting of pores and salt (Stage 773), not the rule, and it was changed only to take the road the rule leaves.
- does not compile on the base (it reads `ItemView::slurry`, new with the rule): tip slurry: at a person's pace the pair offers no tip chip
  over a slurry, ... (Stage 1689); and: tip slurry: every shipped bench is told: the vessels that are slurries are exactly those named here
  (Stage 1689).
- fail on the base: the refusal case, the lump and line case, the filter-target wording case.

The tutorial sweep follows only the tutorials whose scripted steps tip, and only to the step of the last tip (`Pupil::last_step`, Stage 299:
what comes after is scripted and cannot meet a tip); its first form followed every such tutorial to its end and took 64 s to 181 s a part (six
parts) in the first gate and gave no answer in ten minutes on the base. Its time on the final tip is in the stage's ask.

## The steps main accepted that the rule refuses, each named (the Judge's term 3)

- Puzzle 4 (`no_room`): a tip of chalk out of cup A under its 70 g of water (0.5 g, or 0.1 g, carried to B). The roads stay in
  `test_puzzle_no_room_1667.cpp` with the pour first (A's water into B, the chalk then only damp, tipped into B, then the acid), their
  `chalk_gone` and `water_kept` checks as they were; a check of the refusal stands beside them.
- `test_filter_cake.cpp` "half a wet bed tipped out": tipped half the chalk out of 40 mL of water over 1 g of 50,000 grains with nothing
  poured off. Now the free water is poured off first (as the pore test beside it does) and the checks are of what the tip itself brings,
  measured from what the bed keeps.
- No shipped puzzle solution (PZ1) and no tutorial changes its steps; the gate on `725a5b134` held them.
- The 41 vessels the benches open as slurries are named in the sweep; a play that tips from one without pouring first is refused.

## The paste, and where its figure comes from

The pores' figure (`solids_keep_m3`) is none for a solid grown in the liquid (`bed_keeps_m3`: a block's are what grew in it), as an ice bath's ice and a precipitate are: so that a vessel of ice in a bath, or a precipitate with a little water over it, was not
read as grains in a standing layer, the heap's own void is the floor of what it keeps: its solids' volume times (1 - packing) / packing, with
the kernel's own `flocs::constants().packing` (0.5; `data/flocs.json` network/packing, `lab/contents.hpp` PACKING).
The value 0.5 in `data/flocs.json` is a design choice recorded in `data/sources.json` as a design entry (the most a sludge of flocs packs
to), not a measured figure; the floor is derived from it, it is not a measurement. Puzzle 76's test leaves 0.177 mL over 0.179 mL of
precipitate and tips it as on main: 0.177 mL is about 1 % under the void (0.179 mL) and well under the line (the void plus 0.1 mL, 0.279 mL):
that case is why the floor was looked for, not what sets its value. Without the floor, fifteen more vessels (ice baths and a bowl of ice) open as
slurries (the first run of the sweep without it listed them); with it they do not.

## Puzzle 4's two roads (Stage 1667's test)

Kept, with the pour first, as above. (An earlier version of this stage dropped them, saying they could not be played: untrue, they can.)

## Records

No record or golden moves: the shipped puzzle solutions, tutorials, plays, sessions and benches keep their steps and results (gate on
`725a5b134`; the final gate is named in the stage's ask).
