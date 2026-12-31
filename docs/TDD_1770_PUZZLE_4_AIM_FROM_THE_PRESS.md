# Stage 1770: puzzle 4's water layer, aimed from the press, meets B's chalk limit again (Judge, request on 1669's closer view)

**Found (measured on main 4c512aa2c0, at a person's pace, a hand aimed at the line above the chalk on cup A's bar, y 530.4 of the view; 40 s, then let go):**

| start of the hand | shake | chalk in B (limit 0.02 g) |
|---|---|---|
| the bar's foot (y 630.4; the press is 14 px below it) | none | 0.0032 g |
| the bar's foot | 1 px | 0.0032 g |
| y 700 (the old path) | none | 0.0241 g |
| y 700 | 1 px | 0.0207 g |

Since 1669's closer first view cup A's bar stands at 330 to 630, and the test's hand began at y 700, below the bar's foot, on cup B's bar. Both hands cross the line from below; the review (5066b2653) found that the target reads "all of it" from y 700 up to about y 615, so the old path aims at "all" for about 10 frames longer while the pour to "all" already runs. That is not a path no person's hand takes: **a player who rests at the foot about a sixth of a second before aiming at the line may get the same 0.021 to 0.024 g and miss B's 0.02 g goal. This is open until Stage 1754** (its half second of waiting before the liquid runs should remove it; 1754 holds it with a case of a hand that stays 10, 20 and 30 frames at the foot and then aims at the line, chalk in B under 0.02 g each time; if it does not hold, the three figures go to the Judge). The straight hand's 0.0032 g shows the pour itself is right for a direct aim.

**What changed:** `test_puzzle_no_room_layer_1724.cpp` finds the line on cup A's own bar (the `pourbar` locator's box, 300 px; the lowest line above its foot's), and the hand starts at the bar's foot. The 0.02 g stays. No behaviour, no record moves.

**Not measured:** the old view's scale (the closer first view is not switchable in a test); the straight hand's margin says the pour is not the cause.

Passes on base: puzzle 4: at a person's pace, the water layer poured off by the right-hand bar, aimed at the line above the chalk, leaves the chalk and keeps the water clean (Stage 1724, note 10): the case's own path (y 700) was the failure; the pour is unchanged.
