# Stage 1965: puzzle 36a, what the bubbles held

**Why.** The user, 2027-01-02, on the content ideas: "create as many as you can and make them into puzzles". This is idea 17, hard water, changed: no soap. The lab has no foam, and its soap (dodecyl
sulfate) is not the kind hard water spoils (the Judge agreed, 2027-01-02).

**The one new thing.** A clear water gives a solid when it is heated, as the gas that kept it dissolved leaves. Puzzle 36 showed a gas leaving by the weight it takes; here it is what it held that is seen.

**What changes.** Data only: the bench `what_bubbles_held`, its catalogue row after "Lighter, with nothing poured away", its design row, its solution, a sentence in its section's summary and one in its
explanation. The screen's numbers after it move up by one.

| what is done with the 100 mL | water in the flask | calcium in it | goal |
|---|---|---|---|
| boiled 4 min, filtered | 88 g | 0.013 mmol | met |
| boiled 3 min, poured off its chalk | 96 | 0.014 | met |
| filtered as it is | 99 | 0.154 | no |
| warmed 1 min, filtered | 99 | 0.084 | no |
| open to the room for a day, filtered | 99 | 0.057 | no |
| boiled 8 min, filtered | 64 | 0.012 | no: too little water |

**What a player may find odd.** The water clouds by itself, slowly: 5 mg of chalk in the first 10 minutes. Real hard water can stay clear for longer, as its crystals are slow to begin; the lab's chalk
forms as soon as there is too much of it. It does not win the puzzle, and it is a hint.

## Tests

`test_what_bubbles_held_1965.cpp`: the rows above. PZ1 plays the solution. Its goal is a row of `native/tests/data/puzzle_goals.txt`.

## Not covered

The table's numbers are of scripted commands. The puzzle was also played once by hand, by the text player (`tools/play.py --hand`), and solved: the burner at half for about 4 min, then the paper, 86 g through.

- Boiling is seen to work before the goal says so: the cup's card shows a layer of chalk from 49 °C on, and the conductivity falls from 656 to 123 µS/cm.
- Poured at 100 °C the cup burns bare hands ("hot: it burns bare hands", and the hands' bar falls). No gloves are on the bench, as on the other puzzles with a burner except `base_leaves`. Waiting avoids it.
- The funnel drips only once it is set on the flask; the bench opens with it above.
