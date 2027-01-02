# Stage 1872: four repairs from the review after landing (F21 to F24)

Found by the review after landing, sent by Watch on 2027-01-02. All four are Year1's own, of Stages 1785 and 1797.

| Finding | What was wrong | Now |
|---|---|---|
| F22 | "Two ways back" told the player about 7 g of salt | about 5 g: 4.98 g had come out of the water when its solution was played again (before its last tip onto the paper), and Stage 1785's table has 5.05 g |
| F21 | the source entries of `pink_saved` and `wrong_kept` had the amounts from before Stage 1785 | 6.5 g in 5720 grains, and 3.2 g in 1066667. `pink_washed` keeps its 6 g in 5280, so the shared entry says both |
| F23 | puzzle 28's second way stood under "Cold from salt"; 55 had less chalk in its cup than on its paper | moved above its section's summary; 1.02 g in the cup, as played again. Also 28's 6.9 g of salt (about 5) and 14's 5.6 of 6 g (6.1 of 6.5) |
| F24 | `pace_daily.py` took a run that ended with code 75, a sleeping game having woken, for dearer, and looked for a stage to blame | not judged, tried again, as `main_holds.py` does |

Words and a tool only: no digest moves, no test of main changes.

**Test.** `pace_daily.py`'s self-test: an output with all held, and one with a row dearer, each ended by a waking game: no verdict. Without the mend it fails on the first.
