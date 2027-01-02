# Stage 1955: a colour's telling tested under two held clocks

`lab_tests.a11y_colour.7` (Stage 922) went by chance: on three trains in December it failed and then passed, and on 2027-01-02 it
failed the train of Stage 1875 twice. One built program passed it twice and failed it twice.

The colour reader traces rays each frame until 1 ms of the machine's clock is spent (`COLOUR_BUDGET_MS`), at least 64 and at most
4,096. So the frame at which a colour settles goes by how busy the machine is. Measured on main 80309bafe, three plays each:

| The clock | Colours told of the flask after the move to it | The test |
|---|---|---|
| stands still: all a frame may read | 1: lightness 59 at frame 2406 | failed 3 of 3 |
| a second on at each look: a frame's least | 2: lightness 60 at frame 2385, 59 at 2543 | passed 3 of 3 |
| the machine's | 1 or 2 | either |

On GitHub's runner the old test, played on Stage 1953's branch, failed 1 of 16: the one play that told a single colour.

A player who listens hears the same last colour both ways, and sooner on the faster machine; only the step between is not told.

The case is now played under both held clocks. With the slow one it asks what it asked, two tellings included. With the one that
stands still it asks for one telling. Under both it also asks that the last colour told is the one the reader has at the end. No
game code changes.

Played ten times under each on main 0cbf7d791 (run 53299417314): all twenty pass, one telling each time with the clock that stands
still, two each time with the slow one.
