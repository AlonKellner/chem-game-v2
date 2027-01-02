# TDD 1971: the readings of a vessel pointed at are whole, and stand clear (GAME_SPEC §13.1, §13.24; repair of the review of Stage 1838: F97 F98 F99 F100 F101)

**Seen (the review, 2027-01-02).** Stage 1838 made the bench wear a vessel's title alone at rest, its readings opening on the pointer.
Its review found: F97 (blocker) pointing at a vessel could hide its readings: `under_bar` counted the pointed-at vessel's own hover bar, which
starts 62 px past its edge, against a zone half the title's width from its middle; a 50 mL beaker or a test tube with a long title then lost
its tags and title as the bar came. F98 the open row no longer gave way, and `placed` also holds the drawn labels, so a label was painted
under the open row of the vessel below it and two open rows lay over each other. F99 the row was cut to the vessel's own width, so a narrow
vessel told only mL. F100 the reaction badges' hiding and the pour's two rows had no test. F101 the spec still told the old rule.

**Now.**
- A vessel's own hover bar never counts in `under_bar` (`bk == i` is skipped): its title and readings open with it.
- The row is no longer cut to the vessel's width: every tag the vessel has, mL, g, °C, pH, and the tree's words tell the same.
- The open row steps up, eased (`One::row_lift`, as a title's lift), off a label or another open row, as a title steps; it covers only titles.
- GAME_SPEC §13.1 ("A vessel at rest wears its title alone") and §13.24 say the rule.

**What a player meets.** Pointing at a test tube or a beaker with a long title: its readings (mL, °C, pH where it has one) open whole, and stay
while the pointer is on them; before, they could go out as the bar came. A label under a vessel above is no longer painted under an open row.

**Tests** (`test_readings_1971.cpp`): a narrow tube with a long title opens mL and °C, and they close with the pointer away; a running
reaction's sign is 0 at rest, 1 on the vessel and 0 again away; in a pour both vessels open their readings with the pointer away and close
when it is done.

**Fail-first.** `make fail-first` on main at 82a43dbdc (run/stage-1971-fail-first/43d163a30, https://github.com/AlonKellner/chem-game-v2/actions/runs/53316986052): the narrow-tube case fails there (F97, F99: the tube's own hover bar put its readings out, and the open row was cut short); the other two cases (the reaction sign's share, a pour's two rows) pass on main and stay as guards of F100.

**Stills.** True-size, from the built game (`data/plays/readings_beaker.json`, `readings_tube.json`; `inbox/evidence/stage1971/`): the 50 mL beaker of puzzle 60 and the test tube of puzzle 22, each at rest (title alone) and pointed at (the four readings open above the title). No puzzle has a narrow vessel standing below a labelled one, so F98's still is not made; its rule is the test's.

passes on base: readings: a reaction's sign is hidden at rest, open on the vessel pointed at, and closed again when the pointer goes (Stage 1971, F100): a guard, not a finder: Stage 1838's sign share already behaves so on main; F100 was a review finding that its test was missing, and this is that test.

passes on base: readings: held over another, both vessels wear their readings with the pointer away, and none after (Stage 1971, F100): a guard, not a finder: the pour's two rows were already shown on main; F100 named the missing test.
