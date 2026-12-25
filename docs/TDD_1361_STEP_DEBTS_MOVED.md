# TDD 1361: specific_heat's step caps moved into what is owed

One row of `data/pace.json`. No behaviour of the lab and no golden record moves. It carries out the inbox's answer to
question 1356, after Stage 1344 made the place for it.

Stage 693 typed its accepted step counts (question 1333) over the caps. They move into the row's `owed`, and the caps from
before Stage 693 (Stage 712's) are back:

| specific_heat | cap, put back | owed, as accepted |
|---|---|---|
| steps in all | 1183 | 1327 |
| at most in a sample | 63 | 104 |
| in all at 100x | 293 | 557 |
| at most at 100x | 22 | 93 |

A count over its cap and within the figure owed passes, said as known; one step more fails. Before, the caps' 10 % margin
stood on top of the figures accepted (612 steps in all at 100x), so the row is held tighter than it was. The words of
`steps_why` go on in the debt's `why`; the debt is Stage 1049's, with the instructions beside it.

Stage 946's figures (questions 1352 and the one of its five more) move the same way once it is on main.
