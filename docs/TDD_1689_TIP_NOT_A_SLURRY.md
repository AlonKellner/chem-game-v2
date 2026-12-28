# Stage 1689: a tip is not made over a slurry (step 1 of the user's note 14)

GAME_SPEC §13.3 "What the pair can do", the `tip` row of §13's command table, §18 TS1. The user's play note 14 of 2026-12-27:
"The 'tip in X' option should be dropped. It breaks many experiments, and makes filtering irrelevant." The Judge's plan is four
steps; this is step 1 only. Dry tipping, the command, the chip, the schema, the C API and the spec's other words stay (steps 2 to 4).

## The rule

One rule, by the kernel's own facts. A vessel's liquid stands free when it exceeds what its solids' pores keep wet
(`solids_keep_m3`, Stages 773 and 1167: a filter's cake by its drain, any other bed by its grains) and what a filter's paper or
frit holds of its own (`holds_ml`, as `Glassware::drained_ml` adds it): `Lab::Impl::free_liquid_m3`, shown to the screen as
`ItemView::free_ml`. Over `ItemView::SLURRY_FREE_ML` (0.1 mL: a drop or two, as `residue_only`'s, Stage 773) with solids in the vessel
it is a slurry.

- `cmd_tip` (`do: "tip"`) from a slurry is refused: "pour it through a filter" (`refuse("pour_through_filter", ...)`, the lab's usual
  refusal), the lab unchanged. A `pour` is not touched.
- `actions.cpp` `vessel_over_vessel` offers no `tip:` chip over a slurry, so no player's route (the pour panel, the keys, the element
  tree, the text player) shows one; the pour chips stay.
- Solids wetted by a drop or two, a damp cake on a paper, and any vessel with no liquid are tipped as before.

## Tests (`native/tests/game/test_tip_slurry_1689.cpp`, written first)

1. The refusal, with its exact message, for a tip of all and of one species from quartz under 20 g of water; nothing changes; the
   pour is not refused.
2. Dry quartz, and quartz wetted with 0.05 g of water, tip as before.
3. At a person's pace (`reach::locate`, a glide of 30 frames, every frame's tree read): no `panel:tip:*` over the slurry, on any
   frame; one over the dry solids, which presses and tips.
4. The sweep (`parts 6`): every shipped tutorial that tips is followed with its own gestures to its end; one stuck where a tip chip is
   not offered fails, naming its experiment. Every puzzle solution is played by PZ1 (`test_puzzle_solutions.cpp`), a refused step
   failing it by its command and message.

Run before the check existed (the branch's commit `7471fc49f`, run `e63849044`, https://github.com/AlonKellner/chem-game-v2/actions/runs/52217470194):
tests 1 and 3 fail on every check (the tip goes through; the chip is offered); 2 passes; 4 passes (nothing is refused on main), which is
all the sweep can say before the rule: it proves itself on the commit with the rule, where it names what stands.

## What the rule found (the survey)

On the first commit with the rule (`6f2a3fb96`): PZ1 (all 70 solutions), the gate's 4 shards, the pace gate.

- Puzzle solutions: 3 of the 39 that contain `tip` tip from a vessel with free liquid: `same_room` (17a), `same_weight` (17b),
  `heavier_for_size` (18): every one a lump dropped into the density jar's water and tipped out of the jar to a tray. The other 36 tip dry
  solids, or solids on a paper (the first run, before the paper's own water was left out of the free liquid, also caught
  `swap`, `no_helper_on_shelf`, `three_and_nothing_lost` and `copper_there_and_back`: a funnel's cake: it is not a slurry).
- Tutorials: 2 of the 43 that contain `tip`: `metal_unknown` (step 9, "B into the acid": the cylinder holding metal in water) and
  `specific_heat` (step 15, "The lump into the cup": the bath's lump). (And so the pace gate, `verify_golden`, `verify_keys`.)
- Lab test files: `puzzles_1321`, `puzzles_1324`, `puzzles_1540`, `secret_walkthroughs` (their own tip helpers),
  `first_year_metal_unknown`, `specific_heat_lab`; `puzzle_no_room_1667` (below).
- Plays, sessions, gestures, converge records: none reached (the gate's shards pass them).

## Puzzle 4's two roads (Stage 1667's test)

`test_puzzle_no_room_1667.cpp` held two roads that tipped the chalk out of A under its water (0.5 g, then 0.1 g, carried to B). The
chalk lies under water in A: the rule refuses it, as the user's note asks. The two roads cannot be played any more and are dropped (Puzzle
agreed); a test of the refusal in A stands in their place.

## Open at this commit

The lumps under water (the density jar, the bath, the cylinder) are no slurry to pour through a paper: nothing is to be filtered. Their way
out needs a design (the water poured off and back, a spare beaker on the bench, or a hand that lifts a lump: steps 2 to 4). Not done here.
