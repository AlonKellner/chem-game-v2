# Stage 1975: puzzle 30a, what the ice can tell

**Why.** The user's list of ideas of 2027-01-02, number 18, "Stronger than it looks". Its new thing: how cold a liquid gets with ice left in it tells what is dissolved, by how many bits
of it there are and not by their weight.

**What changes.** The bench `ice_can_tell`, its catalogue row after "Cold from what dissolves", its steps and text. The screen's numbers after it move up by one. No line of the lab
changes.

## The bench

Four cups of 30 g of clear liquid, two of sugar water (20 %) and two of salt water (11.46 %), 100 g of ice, and two rectangles, each for two cups, judged once.

**Nothing is hidden to make it work.** Weight and volume are shown, so the cups are made alike in both: 29.9997 g and 27.755 mL each in the lab. What a secret bench hides anyway
(what is in a cup, its pH, how well it conducts) stays hidden.

| Ice in a cup, stirred two minutes | salt water | sugar water | ice left |
|---|---|---|---|
| 4 g | 9.2 °C | 8.5 °C | no |
| 8 g | 0.7 °C | -0.2 °C | no |
| 15 g | -5.2 °C | -1.0 °C | yes |
| 20 g | -5.2 °C | -1.0 °C | yes |
| 15 g, not stirred | -1.1 °C | 1.7 °C | yes |

The Judge asked for some 1 °C between the two at one density; there are 4.

**Too little ice tells the wrong way.** With all of it melted the sugar water is the colder by less than 1 °C, for it takes less heat to cool. Who puts "the colder is salt" on that is
wrong. The first hint says to read how cold it gets, the second to leave ice in it.

## The easy ways

| Tried | Won |
|---|---|
| weigh them, or read their marks | tells nothing: a test holds the four alike |
| put them by guess | one in six, and a rectangle judges a cup once |
| a little ice | the wrong way round |

## Tests

`test_ice_can_tell_1975.cpp`: the four alike; the two liquids by 15 g and 20 g of ice, unstirred, and by 4 g; each pair in its rectangle with its ice in it, one cup of a pair, a mixed
pair. PZ1 plays the solution.

Lines of main's tests changed, in `test_secret_log.cpp` (Stage 1514) alone: every secret puzzle is to log the seeded row and no other, with puzzle 41's ice bath and 23a's cloudy water
named as the two that log more. This jug of ice is a third: its steam condenses and freezes on the ice from the first moment. Its rows are counted only in this puzzle, only in that jug
and only if they are of water alone, and are held as secret as the chalk's.

passes on base: secret log: at a person's pace: on each puzzle that hides anything, the reactions tab names nothing of a reaction run there until the puzzle is done, then names it whole (Stage 1514): main has no such bench, so the lines added for it hold nothing there

The four cups have their row in `puzzle_mysteries.txt` (sodium, chloride, nacl, sucrose, sugar, salt): chosen as the bench opens, neither their details nor their actions name what they hold. The same is held in the puzzle's own
file with 15 g of ice in each cup, by the mouse, on every frame: the details and the pour menu, where the ice is offered as "the solid".

## Played by hand

Year1, 2027-01-02, `tools/play.py --hand`: 15 g of ice tipped into each cup, two minutes' wait, the cups read: -5.2, -1.0, -5.2 and -1.0 C. The two at -1 carried to the sugar's rectangle, the two at -5 to the salt's:
solved without a fault, in under 3 minutes of the lab's clock, all at 1x. Nothing on the screen told what a cup holds: its card says "hidden", and every cup weighs 30.0 g.

## Not covered

No one but its maker has played it. Ice all in one cup, or spilled, can leave too little for the others (60 g of the 100 are needed, 45 if the fourth cup is told from the other three); nothing
says so but the jug.
