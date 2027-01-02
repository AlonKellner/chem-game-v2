# Stage 1972: a little too much acid is said too

**Why.** The review after landing of Stage 1848 (finding F90): puzzles 67, "The white that vanishes", and 68, "Past the white", tell a player that too much acid has taken the
white. Their limits stood far past the place where the goal is lost. Between the two a player had lost and heard nothing.

**Played** (all of the soda in, stirred, then the acid, ten minutes; 68 with its iron gone to the first paper):

| | the white asked | lost from | the card came at | and comes now at |
|---|---|---|---|---|
| 67 | 0.38 g of 0.50 | 49 mL of acid (0.37 g) | 54 mL (0.20 g) | 49.5 mL |
| 68 | 0.31 g of 0.40 | 29 to 29.5 mL (0.28 g) | 31 to 31.5 mL (0.18 g) | 30 mL |

**What changes**, data only: a second limit in each puzzle, `white_thinned`, with the words of the first. Two limits with one hint bring one card (Stage 1848).

| | zinc dissolved in one vessel | the sodium beside it | the soda's jug | so because |
|---|---|---|---|---|
| 67 | over 1.45 of 5 mmol | over 39.5 of 40 mmol | empty (0.2 mmol) | 1.18 mmol is what the goal can spare; half a mmol of soda still to come would bring back 0.25 |
| 68 | over 1.35 of 4 mmol | over 48.7 of 50 mmol | empty | 0.88 mmol, and at most 0.45 from what stayed on the way |

After the first paper 49.0 to 49.5 mmol of the sodium of 68 is in the flask (the shipped solution, read there), so a play with one filtration is inside the limit.

**The first limits stay.** A player who lost some of the liquid on the way, and has less than that sodium in the cup, hears as before: far past it, and late.

**No false card.** 67 with 40, 44 and 47 mL and 68 with 20, 27 and 28.5 mL, stirred or not: the dissolved zinc never passed the limit in half an hour. A limit holds for ten
seconds before it is told.

## Tests

`test_little_too_much_1972.cpp`: a small overshoot in each (50 and 30.5 mL) is told, and the white is under what is asked; 47 and 28.5 mL are not told at any time, stirred or not; with
3 mL of soda kept back the card waits, and that soda brings the white back. `test_mistakehints_1848.cpp`: its two plays with all of the acid meet both limits. The shipped
solutions bring no card (`test_mistakehints_1840.cpp`).

passes on base: a little too much acid: while enough white is there the card says nothing, stirred or not, as the acid goes in or after (Stage 1972): a guard that the closer limits are not too close; main's stand further off
passes on base: a little too much acid: with soda kept in its jug the white can come back, so the card waits (Stage 1972): a guard of the same kind
