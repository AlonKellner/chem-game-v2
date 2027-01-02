# Stage 1966: puzzle 45a, pale together

**Why.** The user's list of ideas of 2027-01-02, number 10, "Finish together: two cups of the same reaction, one cold." Its new thing: cold slows a reaction. No puzzle before it
asks about speed by temperature.

**What changes.** The bench `pale_together`, its catalogue row after "One dye, and a little base", its steps and text. The screen's numbers after it move up by one. No line of
the lab changes: the fading is Stage 87's, with its measured rate and its measured dependence on temperature.

## The bench

Four tubes of 12 mL of violet dye at 20 C, two asked and a spare of each, an ice bath, and four lots of 3 mL of caustic soda, which fades the violet. Asked: the one tube with
10 to 30 % of its violet, over 15 C, and the other the same, under 6 C, at one moment.

**The player chills the tube.** As first built the cold tubes stood in the bath from the start. The lab draws no label on a thing that stands in another, so the goal of the cold
tube was nowhere on the bench (`test_goal_labels_seen.cpp`). Now both stand on the bench as it opens, each over its goal.

| After its soda | 30 % left | 10 % left | under 6 C |
|---|---|---|---|
| on the bench | 49 s | 93 s | |
| chilled for 5 minutes first | 162 s | 343 s | 88 s |
| chilled for 10 minutes | 195 s | 404 s | at once |
| chilled for 15 minutes | 211 s | 436 s | at once |

**The span.** After ten minutes of chill the cold one wins when begun from 1.7 to 5.9 minutes before the other; the middle is some 3.8. At the normal clock that is two minutes to
either side, at 60 times two seconds. The moment itself lasts up to 44 s, and a test looks at it every 15 s of the lab's, as a clock of a thousand times does a frame.

## Why pale, and not clear

The idea says "finish". A clear tube stays clear, so two begun together are both clear in the end. A declared mistake, one clear long before the other, would not stop that: after
it the player may go on, and the goals are met. Pale passes, so the goals themselves ask for the one moment.

## The easy ways

| Tried | Won |
|---|---|
| soda into both at once, the one chilled for 3 to 15 minutes before | no |
| soda into both at once, then one into the ice | no: under 6 C comes after 320 s, its last tenth of violet by 141 s at the latest |
| two lots of soda in the cold one, at once with the warm one | no. Begun 16 s or more ahead it can win: a head start all the same |
| three lots | no room in the tube. With 8 mL of dye, as first drafted, three went in, and won |

Less soda in the warm tube slows it too, and with the right small part it could win. That wants the same care with the clock, and is left open.

## Mistake told

"No violet is left": under 17 ug of the violet in all the tubes together, for 5 s: too little for the two goals. Before that a spare tube can still give its violet.

## Tests

`test_pale_together_1966.cpp`: both at once with a chill of 4 and of 10 minutes, one lot and two; the ice after the soda; a head start of 1, 2.3, 3.8, 5.5 and 8 minutes, of
which the middle three win; the moment at a fast clock; the mistake told, and not too soon. PZ1 plays the solution.

**Labels.** With the whole room in view six names in a row were cut (Stage 1815's rule). The bench stands four squares higher, so the names have a second row under them, and the
tubes "to try" are "spare". Three to five squares do.

## Played by hand

Year1, 2027-01-02, `tools/play.py --hand`: a violet tube and a spare stood in the ice, ten minutes there (20 s at 29x), soda into the cold one, 3 min 50 s at 1x until it was pale, soda into the warm one: both pale 48 s
later, solved at 14 min 59 s of the lab's clock, at the first try, without a fault. About five minutes of a player's time with the chill at a fast clock, 15 at 1x. The text player tells no colours: when the cold one was pale was
read from its goal's bar, so the spares were not used for a trial. The warm one stayed pale for about 50 s.

## Not covered

No one but its maker has played it.
