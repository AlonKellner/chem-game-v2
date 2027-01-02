# Stage 1961: puzzle 48a, one for the dye

**Why.** The user, 2027-01-02, on the content ideas: "create as many as you can and make them into puzzles". This is idea 6, a burette, a dye and an acid of unknown strength.

**The one new thing.** A burette tells how much went in, and that number, found where a dye shows the end, can be used again where there is nothing to see. In 48 ("Green") the cup handed in is dyed and its
colour is the goal; here no dye may be in it. The 25 mL pipette is the means: it takes half of the cup, so the half that stays is its twin.

**The lesson was 49's.** "White salt, with no colour in it" was written to teach the same: count with a dye, repeat without one. It was never built and is on hold, as spare acid boils off. 48a teaches it now, and 49 is
retired or designed again with a different new thing (ruled by Puzzle, who leads the puzzles, 2027-01-02).

**What changes.** Data only: the bench `one_for_the_dye`, its catalogue row after "Green", its design row, its solution, a sentence in its section's summary and one in its explanation. The screen's numbers
after it move up by one.

**The design moved once.** It was two cups of one acid. Each vessel's range is drawn by itself from the bench's seed (`lab/unknowns.hpp`), so two cups would have held two strengths. One cup and a pipette
give two equal halves: 24.96 mL out, 24.85 mL left.

**The strength.** 3 to 6 mmol by the seed. The bench gives no seed, so the game opens it at the same strength each time; another seed gives another. A strength new at every opening would need the engine.

| draw (seed) | soda needed | the first draw's 9.64 mL | its own number |
|---|---|---|---|
| none (as opened) | 9.64 mL | met | met |
| 1 | 12.30 | no | met |
| 2 | 10.71 | no | met |
| 3 | 10.50 | no | met |

Passed between pH 3 and 11: 0.2 mL short and 0.2 mL over are met, 0.3 mL either way is not. The burette's drop is some 0.05 mL. Dye in the cup fails whatever the pH.

**Time is not volume.** The burette runs slower as it empties: 44.1 s for the first half and 49.7 s for the second, at one opening of its tap. A player who counts seconds is short; the explanation says so.

## Tests

`test_one_for_the_dye_1961.cpp`: two draws solved by one way; the first draw's number fails in the second; dye in the cup fails; the cup untouched, and with all the soda, fail; the burette's volume is told, and contents, pH, conductivity, mass and pressure are not. PZ1 plays the solution. Its goal is a row of `native/tests/data/puzzle_goals.txt`.

**Where its things stand.** In a row 22 squares wide, 1.17 times the least (29 before, 1.78 times: over the limit of 1.2). At the whole view one plate is cut, so the puzzle is on the list `crowded` of `test_labelwords_1815.cpp`; at the
opening view none is.

passes on base: puzzle labels: no vessel's plate is cut at the opening view or the whole view (Stage 1815): this stage only adds `one_for_the_dye` to its list `crowded`, and main has no such puzzle to be cut; with the puzzle and without that word the case fails (seen on this branch, 2027-01-02).

## Not covered

The table's numbers are of scripted commands. The puzzle was also played once by hand, by the text player (`tools/play.py --hand`): gestures at places of the screen, and what the screen tells.

- Solved: the burette read 12.350 mL before the dyed half and 22.001 after, so 9.65 mL; the same number into the cup met the goal.
- The bench was secret in full at first, and that hid the burette's volume too. It now hides contents, pH, pressure, conductivity and mass.
- At its smallest used opening (5 %) the tap gives about 0.04 mL a second, and the goal is 0.4 mL wide.
- The player stopped by the burette's number, known from the table, not by the colour. By the kernel the dye goes from no blue to 99.5 % blue within 0.09 mL, so the change is sharp; nobody has yet stopped by eye.
