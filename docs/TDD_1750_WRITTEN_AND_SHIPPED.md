# TDD 1750: every written puzzle is shipped as written, or it is said why not

The user, 2026-12-29: "Why were there puzzles which were not implemented or implemented in a wrong way?" Nothing compared what
`docs/roadmap/PUZZLE_WALKTHROUGHS.md` asks for with what `data/puzzles.json` ships: a puzzle left out, or built with other vessels, was
noticed when the user played it. Tooling and one data file; no behaviour of the lab, no record moves.

`docs/roadmap/puzzles_written.json` has a row for each written puzzle, the numbered and the mystery ones:

- **shipped**: a mark of its text (Asked and Bench) and one of its bench (goals, items, tools, limits; not where things stand, nor the note), as they
  were when someone compared the two; and what they found: the same, or what differs, with who allowed it, or who settles it and by when.
- **not built**: why, who owns it, by when.

| Phase | What | Test |
|---|---|---|
| 1 | a puzzle in neither; a text or a bench changed since it was compared; a difference nobody allowed or owns; a row of no puzzle | ctest `written_puzzles`, `written_puzzles_self_test` (each failure made in a small tree, and its mend) |
| 2 | a date that passed is a row of the error ledger, its owner's (`puzzle_late`), from main's own file | ctest of `tools/errors.py`'s self-test |
| 3 | `make ask` says by name each puzzle the branch says differs and main does not, for the user to be told | `written_puzzles_self_test` (`differing`) |

**A passed date does not fail the check.** It would fail for every branch at once, on a day nobody changed anything, and stop every land for one
puzzle's sake. It is said in the check's output and stands red in the ledger.

**What it cannot see.** That a comparison was careful: a mark says someone said "same" of these two texts, no more. What a puzzle does when played: its
solution's test does. What stands where: a bench rearranged asks for no new comparison.

**The first comparison** (2026-12-29, all 70 read by hand, text against bench and goals): 54 the same, 5 differ and are allowed, 11 differ and are open.
28 are written and not built: 17 numbered, 11 mystery. For 27 of them no reason is on record: Year1 is to give one by 2027-01-05.

| Puzzle | Differs | Settled by |
|---|---|---|
| 2 `one_cup_short` | three cups of 100 mL are written; three beakers of 250 mL stand there | Puzzle, 2027-01-05 |
| 7 `cloud` | a flask stands under the funnel, which the text does not name: the filtered water needs one | allowed: the Judge, 2026-12-29, who tells the user |
| 15 `water_three_ways` | two sealed tubes, past 105 °C and below −5 °C, are written; the bench has an open cup to boil dry and one tube to freeze (being built) | Puzzle, 2027-01-05 |
| 37 `acid_or_water` | a pipette stands on the bench, which the Bench text does not name | allowed: the text's own table of the user's round 3, 2026-12-25: "The pipette; the meter allowed" |
| 41 `four_clear_cups` | the names are to be written on second labels; the bench has five jugs with names instead (they stay unless the user says otherwise), six test tubes for ten, and two pans the text does not name | Puzzle, 2027-01-05 |
| 43 `blue_yellow_blue` | blue, then yellow, then blue is written; the one goal is the end alone, blue with acid in it | Puzzle, 2027-01-05 |
| 48 `green` | cups of 100 mL are written; two beakers of 250 mL stand there | Puzzle, 2027-01-05 |
| 52 `sharp_or_deep` | two test tubes stand on the bench, which the text does not name | allowed: the Judge, 2026-12-29, who tells the user |
| 58 `four_salts` | no measuring glasses: the bars show the mL | allowed: the Judge, 2026-12-29, who tells the user |
| 66 `own_helper` | a jug of water and a second funnel stand on the bench, which the text does not name | allowed: the Judge, 2026-12-29, who tells the user |
| 71 `base_leaves` | the hood and the gear are written; the bench has neither: it waits on the fume hood, the gear goes in with Puzzle's others by 2027-01-05 | Judge, 2027-01-02 |
| 72 `ammonia_keeps_copper` | the hood and the gear are written; the bench has neither: it waits on the fume hood, the gear goes in with Puzzle's others by 2027-01-05 | Judge, 2027-01-02 |
| 74 `red_out_of_black` | 1 M acid is written; two acids stand there, sulfuric (0.17 M) and hydrochloric (1.25 M) | Puzzle, 2027-01-05 |
| 75 `not_that_one` | magnesium's label "like iron in acid" is written; the bench has no such label | Puzzle, 2027-01-05 |
| 76 `three_metals` | no burner is written; a burner stands there | Puzzle, 2027-01-05 |
| 77 `copper_round` | five goals, one after the other, are written; the bench has the last one alone (being built) | Puzzle, 2027-01-05 |
