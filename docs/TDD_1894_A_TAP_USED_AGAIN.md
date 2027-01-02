# Stage 1894: a tap used again lets out only what it should (a repair)

**What a player could meet.** Fill a cup at a tap. Tip a powder anywhere on the bench, and fill at the tap again with no time between (the clock paused, or two commands in a script). The tap let
out its whole main in one step, 5000 mol, about 90 L, and the lab stopped: "T3: empty cell holds 340 quanta of energy". Found on 2027-01-02 by the tests of Stage 1877, a puzzle with a tap.

**Why.** What leaves a tap goes through a cell of the air, by two drains (`Lab::Impl::aired`). A drain takes no rate once a step has begun (`World::set_drain` refuses, and the refusal was not read), and
a drain with no rate runs "all there is". Stage 1279 therefore waits one step where the air's cell is not yet made. At a second use the cell is there, but its drains were taken away when the
tap last shut, and are joined again: that case did not wait.

**The mend.** `waits` holds wherever a drain is to be joined, not only where the cell is to be made. What would have left in that step is owed and leaves in the next, as in Stage 1279.

| tip, then fill from 20 mL to | before | after |
|---|---|---|
| 25 mL | the main emptied, the lab stopped | the tap gave 24.9 g in all, the cup holds 24.9 g |
| 40 mL | the main emptied, the lab stopped | the tap gave 39.8 g in all, the cup holds 39.8 g |

(Before and after run on the same bench with `chem_tool run`.) The same path serves a pour from a lip, a funnel's stem and a burette, so these are guarded with it.

## Tests

`test_tap_again_1894.cpp`: three volumes, with and without a minute between; the tap gives what the cup gets.

## Not covered

- A drain that is joined already and only changes its rate in a step under way keeps the last step's rate for that step. Nothing is lost by it; it was so before, and is left.
