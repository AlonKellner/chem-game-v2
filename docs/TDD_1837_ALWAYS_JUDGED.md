# Stage 1837: three cups in a rectangle are always judged

The user, 2027-01-01T21:13Z, of "A little tells all" (Stage 1825): "I placed 3 in each goal rectangles, but they didn't fail and point me to my
mistakes". No journal was kept, so which way it happened is not known. What was found, each played by a hand at a person's pace:

| A cup that looked put there and was not counted | Mended |
|---|---|
| one not whole inside. A rectangle is 7 squares high and a cup 6, so only two rows of squares counted: put down a square lower, as the eye has it inside, it was not there | a cup stands where its middle is (sorting goals alone; another goal's `on_mark` is as it was) |
| one with under three quarters of its first water: 4 mL of the smallest cup spent on a test | it counts, and is wrong: a cross, "too little left" over it, and the reason says so. The share is a half now |

Looked at and found right: the clock stopped (a cup let go is judged at once, not by the next step); a cup stood over the burner and taken from there; a cup poured
into and out of.

The reason counts three things apart: "1 of these belongs here, 1 does not, 1 has too little left. Start the puzzle again." The cups wrong for what they
hold are saved with the judgement (`"few"`), written only where there is one, so a save of before is as it was. One made by
Stage 1825 with three in a rectangle and nothing judged is judged at the first look after it is loaded, not by the load.

A cup boiled away still does not win. What the share of a half lets through: a test that spends just under half of each cup, where three quarters asked for less.

## Tests

`test_sorted_1837.cpp`: what is judged and said, and a save; where a cup counts, at each edge; and the user's own play by hand. In
`test_sorted_1825.cpp` the case "one with under three quarters of its first water is not counted" holds the new rule.

passes on base: sorting goal: a save of a bench with three in a rectangle and not judged, as Stage 1825 could leave one, is judged at the first look after it is loaded, and said then (Stage 1837): Stage 1825 already judged three that it counts at the first look after a load, and not by the load; the case holds that this stage, which changes which cups count, keeps it (asked by the Judge, question 2262).
