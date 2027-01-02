# Stage 1966: puzzle 45a, pale together

**Why.** The user's list of ideas of 2027-01-02, number 10, "Finish together: two cups of the same reaction, one cold." Its new thing: cold slows a reaction. No puzzle before it
asks about speed by temperature.

**What changes.** The bench `pale_together`, its catalogue row after "One dye, and a little base", its steps and text. The screen's numbers after it move up by one. No line of
the lab changes: the fading is Stage 87's, with its measured rate and its measured dependence on temperature.

## The bench

Two tubes of 12 mL of violet dye on the bench, at 20 C, and two in an ice bath; of each pair one is asked and one is to try. Four lots of 3 mL of caustic soda, which fades the
violet. Asked: the one tube with 10 to 30 % of its violet, over 15 C, and the other the same, under 6 C, at one moment.

| After its soda | 30 % left | 10 % left |
|---|---|---|
| on the bench | 49 s | 93 s |
| in the ice | 214 s | 436 s |

**The span.** The cold one wins when begun from 2 to 6.5 minutes before the other; the middle is 4 minutes and a quarter. At the normal clock that is some two minutes to either
side, at 60 times two seconds. The moment itself lasts up to 44 s, and a test looks at it every 15 s of the lab's, as a clock of a thousand times does a frame.

## Why pale, and not clear

The idea says "finish". A clear tube stays clear, so two begun together are both clear in the end. A declared mistake, one clear long before the other, would not stop that: after
it the player may go on, and the goals are met. Pale passes, so the goals themselves ask for the one moment.

## The easy ways

| Tried | Won |
|---|---|
| soda into both at once | no: the warm one is past it two minutes before the other comes to it |
| two lots of soda in the cold one, at once | no |
| three lots | no room in the tube. With 8 mL of dye, as first drafted, three went in, and won |
| the cold one out on the bench to fade | no: after 60 s it is still under 6 C, and fades hardly faster |
| the warm one chilled to wait for the other | no: out of the ice it takes some 24 minutes to pass 15 C |

Less soda in the warm tube slows it too, and with the right small part it could win. That wants the same care with the clock, and is left open.

## Mistake told

"No violet is left": under 17 ug of the violet in all the tubes together, for 5 s: too little for the two goals. Before that a tube to try can still give its violet.

## Tests

`test_pale_together_1966.cpp`: the rows above; a head start of 1, 2.3, 4.2, 6.2 and 8 minutes, of which the middle three win; the moment at a fast clock; the mistake told, and not
too soon. PZ1 plays the solution.

## Not covered

No person has played it yet.
