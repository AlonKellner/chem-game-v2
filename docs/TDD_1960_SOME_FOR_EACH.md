# Stage 1960: puzzle 10a, some for each

**Why.** The user, 2027-01-02, on the content ideas: "create as many as you can and make them into puzzles". This is idea 1, iodine out of water with one portion of oil.

**The one new thing.** What is dissolved shares itself between two liquids that do not mix, always in the same proportion, so no one shake takes all of it. Puzzle 10 brought iodine and oil, from a dry
powder: nothing was shared there. Its new tool is the separating funnel, which no puzzle had: its stopper, its tap at the foot, and the line between its layers, at which the tap is shut.

**What it uses again.** Puzzle 9 ("Rinse, and rinse again") teaches that a little many times is better than a lot once. Here that is a means, not the lesson, and neither the hints nor the explanation say
it. What parts the two is the same oil used again: 9 would have it help, and it does nothing, as that oil has its share already (Puzzle's ruling, 2027-01-02).

**What changes.** Data only: the bench `some_for_each`, its catalogue row after "The wrong one kept", its design row, its solution, a sentence in its section's summary and one in its explanation. The
screen's numbers after it move up by one.

| what is done with the 20 mL of oil | iodine left in the water, of 60 µmol | water's goal | oil's goal |
|---|---|---|---|
| two halves | 0.28 µmol | met | met |
| all at once | 2.02 | no | met |
| all of it, and the same again | 2.03 | no | met |
| not used; a day open to the room | 0.20 | met | no: the iodine is in the air |

Passed at 1.0 µmol in 40 mL of water, and 45 µmol of iodine in the oil jar. In trials on a bench a little different (the same amounts) 15 mL and 5 mL left 0.63 µmol and four parts 0.04: any fair
division wins, and teaches the same. How long it is shaken (5, 20 or 60 s) changes nothing.

## Tests

`test_some_for_each_1960.cpp`: the four rows above. PZ1 plays the solution. Its goal is a row of `native/tests/data/puzzle_goals.txt`.

**Three rules of every puzzle, met after the first run by name (2027-01-02).** Its things stood in a row 26 squares wide, 1.9 times the least; now 19, 1.17 times. It asked 42 g of the 44.9 g its solution gives, under 8 % to spare; now 40 g,
which one washing with all of the oil still fails (some 1.7 µmol in 40 g, against 1.0). At the whole view one plate is cut, so the puzzle is on the list `crowded` of `test_labelwords_1815.cpp`; at the opening view none is.

passes on base: puzzle labels: no vessel's plate is cut at the opening view or the whole view (Stage 1815): this stage only adds `some_for_each` to its list `crowded`, and main has no such puzzle to be cut; with the puzzle and without that word the case fails (seen on this branch, 2027-01-02).

**Found by the train (2027-01-02, Watch).** This bench is the first with a separating funnel. The search for "funnel" finds it, rightly, and Stage 1860's test expected filter funnels alone. In `test_puzzle_search_1860.cpp` a funnel is now either
kind, in what must be found and in what may be: it asks more than it did, as a bench with a separating funnel that "funnel" misses now fails. The gate had left that file out; every file that reads the whole catalogue is run by name from here on.

passes on base: puzzle search: a piece of equipment finds every puzzle that has it and no other (Stage 1860): main has no bench with a separating funnel; with this puzzle and the old words it fails (train 6c99fd766, run 53327746524).

passes on base: puzzle search: a substance by its everyday name, its scientific name or its formula finds every puzzle that shows it (Stage 1860): no bench holds both saltpetre and a separating funnel yet; its words follow the first case's.

## Not covered

The table's numbers are of scripted commands. The puzzle was also played by hand, by the text player (`tools/play.py --hand`), and solved on the fourth try: 9.7 mL of oil, stirred 40 s, the water let out at the
tap by what the layers' card says, then the same with the rest; both goals met, 48 mL of water in the jug.

- The three tries before it failed by the player's own slips, and the goal told them apart: 14 mL of the water that never met the second oil left 5.8 µmol, and a second half that was not stirred left 6.1.
- With the details pinned open, the funnel over the oil jar stands under their panel, so a click meant to stir it moves the tap's slider. The panel is closed, or the funnel carried back to the middle, first.
- Whether the colour alone shows a player the difference between two halves and all at once is not seen here: the text player tells no colours. The stills show it.
