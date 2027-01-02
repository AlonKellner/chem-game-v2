# Stage 1974: puzzle 47a, not yet, not yet, now

**Why.** The user's list of ideas of 2027-01-02, number 11, "The clock that turns blue". Its new thing: a reaction can go on with nothing to see while something eats what it
makes, and how much of the eater there is sets the wait.

**What changes.** The bench `not_yet_now`, its catalogue row after "Ten thousand times thinner", its steps and text. The screen's numbers after it move up by one. It does not stand
beside "Pale together" (Stage 1966), the other puzzle of time: the Judge asked for a puzzle of another kind between them. No line of the lab changes.

## The bench

Three cups of 15 mL with iodide and starch ("first"), three of 15 mL with persulfate ("second"), 24 mL of thiosulfate ("keeps it clear"), and a measuring glass of 10 mL. Persulfate
makes iodine of iodide, slowly; thiosulfate takes the iodine at once; when it is used up the starch turns blue.

| The third liquid in the cup | blue after |
|---|---|
| none | 1 s |
| 1 mL | 88 s |
| 2 mL | 174 s |
| 4 mL | 369 s |
| 5 mL | 494 s |
| 6 mL | 663 s |
| 7 mL | 946 s |
| 7.5 mL | 1228 s |
| 8 mL | 2850 s |
| 8.25 mL and more | never: the persulfate is used up first |

**Asked:** one pair in the first cup with no blue for 600 s (a kept goal), and after that the same cup blue. So 5.7 to 8.1 mL win. Who tries 1 mL and multiplies comes to 6.8 mL,
which is blue after 870 s: the reaction slows as it goes, and the slip is to the safe side.

**A fast clock.** The design had a window of 60 to 90 s, to be watched. Now no goal asks for a moment: the ten minutes are kept once they are met, and the blue stays. Nothing can be
stepped over.

## The easy ways

| Tried | Won |
|---|---|
| all of the third, or 9 mL | no: never blue |
| too much of it, ten minutes, and then more of the second liquid | no: the potassium says that more than one pair is in the cup |
| the same, and then a blue cup poured in | no, for the same reason |
| the second liquid in two halves | no: the ten minutes begin when the whole pair is in |
| a spare pair done right | not counted: the goals are the first cup's |

With only just too much of the third (up to some 0.3 mL), a little of a blue cup could still tip it inside the potassium's limits. That is as hard to hit as the answer.

## Labels

Row 16: with the whole room in view "keeps it clear" is cut from row 18 down (Stage 1815's rule), and is whole in rows 16 and 17.

## Tests

`test_not_yet_now_1974.cpp`: too little and too much; 6, 6.8 and 7.5 mL, looked at every 20 s and every minute; the pushes; the spare pair. PZ1 plays the solution, with the
measuring glass.

## Played by hand

Year1, 2027-01-02, `tools/play.py --hand`: a spare pair alone (blue at once), 1 mL by the measuring glass in the other (clear for about 88 s), 10 min / 88 s reckoned, 7 mL in the asked pair: solved, without a
fault. The amount is typed at the pour menu, so 7.0 mL is had exactly, and the glass pours out whole (0.0 mL left). It was clear for about 16 minutes. On the player's clock: some 4 minutes for both trials and the
pours, then 16 of waiting, 20 in all at 1x; at 29x the wait is 34 s, under 5 minutes in all. Seen: the pour menu of the asked cup, which stands at the left, has its "pour gently" partly under the storage tab.

## Not covered

No one but its maker has played it.
