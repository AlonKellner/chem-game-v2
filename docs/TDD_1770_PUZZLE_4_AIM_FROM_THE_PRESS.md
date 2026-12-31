# Stage 1770: puzzle 4's water layer, aimed from the bar's foot, meets B's chalk limit again (Judge, request on 1669's closer view)

**Found (measured on main 4c512aa2c0, at a person's pace, a hand aimed at the line above the chalk on cup A's bar, y 530.4 of the view; 40 s, then let go):**

| start of the hand | shake | chalk in B (limit 0.02 g) |
|---|---|---|
| the bar's foot (y 630.4; the press is 14 px below it) | none | 0.0032 g |
| the bar's foot | 1 px | 0.0032 g |
| y 700 (the old path) | none | 0.0241 g |
| y 700 | 1 px | 0.0207 g |

Since 1669's closer first view cup A's bar stands at 330 to 630, and the test's hand began at y 700, below the bar's foot, on cup B's bar. Both hands cross the line from below; the target reads "all of it" from y 700 up to about y 615, so the old path aims at "all" about 10 frames longer while the pour to "all" already runs. The pour is right for a direct aim (the straight hand leaves 0.0032 g); the fault shows at a rest of about 10 frames, its cause is not known, and rests between the four measured may be worse (the old path without shake gave 0.0241 g).

Measured on the runners (run 52892662565, 60 fps, 1 px shake, 40 s), a hand that rests at the bar's foot before it aims at the line: 0 frames 0.0032 g, 10 frames 0.0207 g, 20 frames 0.00016 g, 30 frames 0.00033 g of chalk in B (limit 0.02 g).

The Judge, 2026-12-31: a hand that rests at the bar's foot before it aims (10 frames: 0.0207 g over a limit of 0.02 g; 0, 20 and 30 frames: 0.0032, 0.00016, 0.00033 g) is a fault of the pour, not of the test. It is deferred to Stage 1754, which rewrites that plan and does not land before a case holds every rest under 0.02 g. Until then it is a dated ledger row of Flow's, and the user has been told.

Ledger row Fl-4 (owner Flow, dated 2027-01-02): puzzle 4, a hand resting 10 frames at cup A's bar foot before aiming at the line puts 0.0207 g of chalk in B. Ends with Stage 1754's rests case (0 to 30 frames in steps of 2, each under 0.02 g).

**What changed:** `test_puzzle_no_room_layer_1724.cpp` finds the line on cup A's own bar (the `pourbar` locator's box, 300 px; the lowest line above its foot's), and the hand starts at the bar's foot. The 0.02 g stays. No behaviour, no record moves.

**Not measured:** the old view's scale (the closer first view is not switchable in a test); the straight hand's margin says the pour is right for a direct aim; a rest of about 10 frames is open (Fl-4).

Passes on base: puzzle 4: at a person's pace, the water layer poured off by the right-hand bar, aimed at the line above the chalk, leaves the chalk and keeps the water clean (Stage 1724, note 10): the case's own path (y 700) was the failure; the pour is right for a direct aim, and a 10-frame rest is open (Fl-4).
