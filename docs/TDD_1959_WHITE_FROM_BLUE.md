# Stage 1959: puzzle 64a, lighter, and white

**Why.** The user's list of ideas of 2027-01-02, number 16, "Water that was hiding". Its new thing: a dry solid can hold water, always the same share of it. Puzzles 26 and 36
also lose weight, to heat and as a gas; in neither was anything hidden in a dry solid. Blue crystals come before it as a source of copper (63, 64), not as a thing that holds water.

**What changes.** The bench `white_from_blue`, its catalogue row after "Red copper out of blue crystals", its steps and text. The screen's numbers after it move up by one. No line
of the lab changes.

## The bench

A jar of 15 g of blue crystals, an empty porcelain crucible, a burner, a balance. Asked: 3.2 g of the white powder in the crucible, under 0.03 g of each of the salts that still
hold water, and 8.8 g of the crystals still blue in the jar. By the molar masses 3.2 g of white are 5.0 g of blue, so from 5.0 to 6.2 g of blue wins.

| What is heated, at a full flame | White | Blue left | Won |
|---|---|---|---|
| the whole jar | over 9 g | none | no, told as a mistake |
| half the jar, 7.5 g | 4.8 g | 7.5 g | no, told as a mistake |
| as much blue as the white asked, 3.2 g | 2.05 g | 11.8 g | no; more can be added |
| 1 g first, then the rest by its share | 3.35 g | 9.8 g | yes |

With 10 g in the jar, as first drafted, half of it won without any reckoning.

## The water leaves in three steps

5.3 g in the crucible (a trial, run 53303589243), g of each:

| Full flame, after | Crucible | 5 waters | 3 waters | 1 water | none |
|---|---|---|---|---|---|
| 120 s | 103 C | 1.85 | 2.78 | 0.14 | 0 |
| 240 s | 168 C | 0 | 0.04 | 3.73 | 0 |
| 360 s | 540 C | 0 | 0 | 0 | 3.39 |

After 240 s the powder is almost white and not done: the trap, and the second hint names it. At the lowest flame tried (0.15 of the valve) the same lot is done by 480 s.

## Too much fire

The Judge asked that the hints say what it does to the powder. Here it does nothing: the crucible comes to rest at 567 C at a full flame, and the tables have no reaction that
breaks anhydrous copper sulfate down. So no hint speaks of it. The crucible is porcelain, as in puzzle 63; the tests heat it for 40 minutes at a full flame.

The real powder, heated in flowing air at 6 C/min, begins to break down at about 600 C, into the oxysulfate CuO.CuSO4, and that into black copper oxide from about 690 to 700 C
(Shah and Khalafalla 1972, US Bureau of Mines Report of Investigations 7638, pp. 5-7 and its oxysulfate part, read: stacks.cdc.gov/view/cdc/237848). At 560 C their pellets had
lost nothing. Their fitted rate (equation 10), carried down to 567 C, below where they measured, is 0.16 % a minute: 1.6 % in the ten minutes the solution heats, about 6 % in
40 minutes. The lab leaves that out.

## Mistake told

"Too few blue crystals are left": under 8.8 g anywhere, for 5 s. Nothing on the bench turns them blue again.

**Where it stands.** Three squares above the foot of the room: with the whole room in view the jar's and the crucible's labels, each with its goal under it, have no place side by
side there, and "blue crystals" was cut (Stage 1815's rule), at every spacing tried. Two to six squares do.
The balance's foot is level with the jar's, and a square further from it: a row lower and nearer, it stood where the labels go, and both hung at the foot of the screen on long
lines (seen in a still; no test fails on it).

## Tests

`test_white_from_blue_1959.cpp`: the easy ways played and failing; the powder nearly white not accepted, and more fire ending it; a small lot first and the rest by its share
winning at a low flame and a full one, still white after half an hour in the room's air. PZ1 plays the solution.

## Played by hand

Year1, 2027-01-02, `tools/play.py --hand`: 3 g of the crystals into the crucible, onto the balance and back, the burner under it, lit (it opens half way): 1.92 g of white after four minutes. So 3.2 g wants 5.0 g of
the blue: 2.2 g more into the hot crucible. Solved at 6 min 56 s of the lab's clock, all of it at 1x, 3.32 g of white and 9.8 g of blue, the crucible whole and below 530 C three minutes later. Seen: the tip menu's
button says "tip in the copper_sulfate_pentahydrate", the substance's name in the data; so it does for every solid in every puzzle (`ui_controls.cpp`, not this stage's).

Is it done? By eye, no: in stills of 5.3 g at a full flame the powder with one water left is faintly blue (171, 185, 192 on the screen against 201, 197, 195 when done), and at 79 % done it is as white as the finished one
(193, 195, 194). By the balance, yes: that 79 % weighs about 3.45 g and the finished 3.39 g, on a balance that reads to 0.01 g, and the weight goes on falling until it is done, as the second hint says. The name over the
crucible tells it too: "79 % copper(II) sulfate +1", then "100 %".

## Not covered

No one but its maker has played it.
