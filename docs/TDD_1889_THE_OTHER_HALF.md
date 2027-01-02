# Stage 1889: puzzle 61a, the other half (a mystery)

**Why.** The user's round 3 asks for puzzles that want open testing. The eleven mysteries are written in `PUZZLE_WALKTHROUGHS.md`; this is "Identify the salt: which two halves?", placed after 61.

**What changes.** Content only: the bench `other_half`, its catalogue row after "The stronger half", design row, steps. The screen's numbers after it move up by one.

Three clear cups of 20.8 g, each a salt in water, three rectangles, each judged once. A guess wins one time in six (the Judge's shape for 14a, request 2300).

| | dye | barium |
|---|---|---|
| washing soda | blue | white |
| sodium sulfate | yellow, a shade greener | white |
| table salt | stays yellow | clear |

Neither test alone names all three. Seen in the real game (2027-01-02, both tests in six tubes): the sulfate's dye is olive beside the salt's gold, as sulfate is a very weak base and turns a
trace of the dye blue. A careful eye may take it for a sign; nothing on the bench says what it means, and barium settles it. All three salts share their base half, sodium, so what is asked is the acid half.

**Not chosen:** sal ammoniac beside table salt, parted by a drop of base. By its pK of 9.25, 2 % of its ammonium spent already passes the dye's blue (pH 7.6), so the two would turn blue together.

**The labels.** Each rectangle's middle is a cup's, or well clear of every cup's, so that every label is whole with the whole bench in view (`test_labelwords_1815.cpp`). The bottle's label is "barium", where the walk-through
has "barium water": that is the name of barium hydroxide's solution, the bottle holds barium chloride, and the longer label was cut.

## Tests

`test_other_half_1889.cpp`: the table above; one of six ways solves it; a cup under half is told and wrong; the three cups say the same when pointed at, whatever they hold. PZ1 plays the
solution. The counts in `test_labelwords_1815.cpp` and `test_goal_labels_seen.cpp` are floors since Stage 1864 (merged here) and stay as they stand there; both files reach this puzzle and its three goals; its name joins the lists of `test_puzzle_labels.cpp`,
`test_puzzle_mysteries.cpp` and `test_secret_walkthroughs.cpp`.

## Not covered

Played by hand once (2027-01-02, `play.py --hand`, by text, by one who knew the answers): samples of 2.7 to 3.8 g into six tubes, then dye and barium, the three cups more than half full after and all three placed. The
pour is coarse: about 2 g is the least a hand gave, of 10 g of dye, and a target set just over the level pours nothing (dye reached one tube of three, barium two of three; the rest would be poured again). Nobody who did not
know the answers has played it.
