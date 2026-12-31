# Stage 1770: puzzle 4's water layer, aimed from the press, meets B's chalk limit again (Judge, request on 1669's closer view)

**Found (measured on main 4c512aa2c0, at a person's pace, a hand aimed at the line above the chalk on cup A's bar, y 530.4 of the view; 40 s, then let go):**

| start of the hand | shake | chalk in B (limit 0.02 g) |
|---|---|---|
| the press, the bar's foot (y 630.4) | none | 0.0032 g |
| the press | 1 px | 0.0032 g |
| y 700 (the old path) | none | 0.0241 g |
| y 700 | 1 px | 0.0207 g |

Since 1669's closer first view cup A's bar stands at 330 to 630, and the test's hand began at y 700, which is on cup B's bar: a hand dragged from
beyond the bar's foot crosses the bed's line from a side no person's does. The pour is right (the straight hand leaves 0.0032 g, a sixth of the limit); the test was not.

**What changed:** `test_puzzle_no_room_layer_1724.cpp` finds the line on cup A's own bar (the `pourbar` locator's box, 300 px; the lowest line above its foot's), and the hand starts at the press, the bar's foot. The 0.02 g stays. No behaviour, no record moves.

**Not measured:** the old view's scale (the closer first view is not switchable in a test); the straight hand's margin says the pour is not the cause.

Passes on base: puzzle 4: at a person's pace, the water layer poured off by the right-hand bar, aimed at the line above the chalk, leaves the chalk and keeps the water clean (Stage 1724, note 10): the case's own path (y 700) was the failure; the pour is unchanged.
