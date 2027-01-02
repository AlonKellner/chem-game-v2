# Stage 1991: puzzle 54b, the stubborn cup

**Why.** The user, 2027-01-02, on the content ideas: "create as many as you can and make them into puzzles". This is idea 13, a cup that hardly changes its pH whatever is added.

**The one new thing.** A weak acid beside its own salt takes up a strong acid and a strong base alike: a buffer, which no puzzle had. Its means are 48a's ("One for the dye"): a dye in one half finds how much soda spends it, and the clear half is given a
share of that number. There the share was all of it; here it is half, and why half is the puzzle.

**What changes.** Data only: the bench `stubborn_cup`, its catalogue row after "Sharp and deep", its design row, its solution, a sentence in its section's summary. The screen's numbers after it move up by one.

| vinegar in the cup | soda that meets both goals, mL | less | more |
|---|---|---|---|
| 20 mL | 7 to 8 | fails at the acid | fails at the base |
| 25 mL (the pipette's half) | 8 to 11.5 | fails at the acid | fails at the base |
| 30 mL | 9 to 14 | fails at the acid | not tried |
| 34 mL | 9 to 12 | fails at the acid | not tried |
| 38 mL | 10 | fails at the acid | fails at the base |
| 44 mL | none of 8, 10, 12, 14 | | |

**Three holes, closed before it was built.**

- *Two cups, one for each dose* (the first design): plain vinegar stands the base and vinegar with nearly all its soda stands the acid, so nobody needed the half. One cup takes both (Puzzle's shape).
- *No dose at all*: with caustic soda as the strong base, 17 to 19 mL of soda met both goals, as the goal counted sodium. The dose is potassium hydroxide, and the goal counts potassium.
- *The acid judged too late*: a cup that failed at the acid came back into the range once the base was in, and both goals were met at once; so plain vinegar would have won. The first goal now wants no potassium in the cup.

**More vinegar forgives more**, as it should; but the cup is small, and each dose brings 20 g of water, so past some 32 mL it runs over and loses some of the doses.

## Tests

`test_stubborn_cup_1991.cpp`: half the soda meets the first goal after the acid and the second after the base; vinegar alone, and with all its soda, fail; no dose, or the base first, fails; dye in the cup fails; pH and contents are not told. PZ1 plays the solution. Its
goals are a row of `native/tests/data/puzzle_goals.txt`.

## Not covered

- The table's numbers are of scripted commands. PLAYED BY HAND: not yet.
- A hand that guesses the soda between 0 and 20 mL wins about one time in six: 3.5 mL of 20 are right.
