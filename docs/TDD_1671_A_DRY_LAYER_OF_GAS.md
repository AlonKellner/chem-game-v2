# TDD 1671: a dry layer that holds only gas closes up with the rest

**What happened.** The measurement of copper_cycle's shares never came to its end: one run of its 57 (`kinetics.transport` and
`activity.electrolyte` off) played for ever. Eight stacks over 4 min of CPU (run 52145139319) were all in one loop, `close_up` in
`native/core/src/strata.cpp`: it went round while a layer without liquid was not empty, and moved everything of it but its gas. A layer that
held gas alone was never empty.

**How gas is there.** The step's first pass sends gas up, but a layer under its boiling point keeps its own vapour, to condense it (Stage
1192). Where the place over it is dry, the layer's liquid then rose into it and the vapour stayed: a dry layer of gas. (By reading; the test below
sets out this one.) In copper_cycle the layer was dry already when the loop met it, 48 quanta of gas in it and liquid over it (run
52146118389): its last liquid had left in the same step; which pass took it was not traced.

**The mend.** The gas goes with its layer, and the round is made again only where a layer was emptied, so it ends whatever is left.

| Phase | Test (`test_column.cpp`) |
|---|---|
| 1, red | 2 mol of water at 20 °C in the first or the second layer with 1, 48 or 1e6 quanta of vapour, nothing over it: the step never ends |
| 2, green | it ends; the water is in the top, every layer is empty, every invariant holds at each of three steps |

**What it can change.** By reading: only a step that never ended before. Any gas in a layer that `close_up` acts on made it go round for ever,
and without gas the same amounts move as before. So no record should move; `make kernel-check` holds it to that.

**Not known.** Whether a player met it. It needs no model switched off: a cool wet layer with a trace of its own vapour and nothing over it is enough.

After the land copper_cycle's shares are measured again (Watch).
