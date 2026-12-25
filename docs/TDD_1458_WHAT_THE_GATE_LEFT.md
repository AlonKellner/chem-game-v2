# Stage 1458: the gate says what it left out

Tooling; no behaviour, no record, no limit moves. Watch, 2026-12-25: `lab_tests.puzzle_help.6` failed on Stage 779 after two gates had
left it out, and their silence was read as a pass.

## What a branch's gate leaves out

Of the tests a change reaches, by two rules: those over 11 s past a budget of 1,320 s, the cheapest first (Stages 372, 961); and the
`lab_tests` and `chem_tests` whose every line others run (the cover, Stages 123, 889). Each prints a line in the build's log, and the
gate's end said nothing.

## Counted

The 7 days to 2026-12-25 20:00 UTC, release build: tests that failed on a train or on main where no gate on this Mac's record
(`ci_failures/`) of the stages aboard had run them. The parts of one test count once; experiments' records are apart.

- 14 over the limit (20 to 288 s): chemsim_folder, chem_tool_play_puzzle, carry_record, pass_limits, and lab_tests recorder.1, optics.12,
  ghost.1, lay.10, freezing_lab.4, controller.4, next_body.8, drop_plume_bench.1, kept.1, flames.1.
- 3 the cover's by all that was read: label_actions.7, membrane_solutes.6, puzzle_help.6 (two have no recorded cost).
- 6 not placed, all short.

The record then held only the gates somebody had asked about, so some of these may have run in one it lacks; and no failure was traced
to the stage that brought it.

## The change

- **The closing line** (`gate_cache.left_said`): the last line of the gate's merge and of its summary, and of `make gate` where the gate ran on
  GitHub: how many tests the change reaches were not run, by the limit and by the cover, and that left out is not passed.
- **Kept by gate**: the plan holds the names; the first shard's results carry them; `ci.py` keeps them with the run's outcome
  (`ci_failures/RUN.json`, "left"), now for a gate that passed too, where `make gate` waited for it. `python3 -I tools/ci.py left RUN`
  lists them.
- **The species** (`gate_cache.species_must`): where a branch changes `data/species.json` or `data/reactions.json`, no limit leaves out a
  `chemsim_*` test. Two are over it: chemsim_folder (26 s) and chemsim_words (14 s), 40 s a gate. chemsim_folder failed a train of seven that
  Stage 1364 rode (run 51839624717, 41 runner-minutes); 1364's own gate had left it out by the limit, not by the cover.

Not counted: a long test that sets up or needs a fixture. The gate can't tell whether the change reaches it, and leaves it to the full
gates as before.

## Tried and left out: the tests that failed lately go first

In place of the cheapest first within the 1,320 s, those that failed on a train or on main in the 14 days before. On history, each of the
14 judged by earlier failures alone:

- **5** of the 14 would have run. 7 had never failed before; recorder.1 and ghost.1 do not fit.
- **2** of those 5 would have been found: optics.12 and lay.10. The other three already stood failing on main.
- **up to 89** of the 196 failures over 11 s that 265 gates caught in the week would have been pushed out: the tests that failed lately cost
  3,434 s together. An upper bound: it takes every one of them as reached by every gate.

Nor were the tests of the hand made to run on every change to the screen: 202 of them, 370 s or more a gate, for one or two cases a
week. The kept counts are to say whether that changes.

## Test

`test_gate_cache.py`: the species' rule by what changed; the line; the merge's last line, its verdict not moved; the first shard's results
alone carry the names. `remote.py` and `ci.py --self-test`: a gate that passed says it, and is not failed by it. By hand, a dry run on a built
tree: with a changed `species.json` chemsim_folder is chosen, without one it is left.
