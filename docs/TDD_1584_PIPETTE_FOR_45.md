# Stage 1584: puzzle 45's dropper is a pipette

**Why:** Stage 1561's least pour (a request under one drop pours one drop) left 45's "dropper", a 50 mL beaker, giving a lip drop of 0.078 mL where the bench note names 0.05 mL (5 umol). The Inbox listed it as a row of 1561's TDD: "a real pipette item, not a beaker".

**Change (data, `data/puzzles/one_dye_a_little_base.json`):** `dropper` and a new `dropper_2` are `pipette` glassware of 0.2 mL (the only table row under 5 mL; ISO 7550), each holding 0.2 g of water with 20 umol of caustic soda (0.1 M), standing at columns 50 and 53, row 20 (a pipette is a tall item; its row is its top). The note says "two micropipettes". PZ1 (`puzzle_solutions.json`): the first three drops from `dropper`, the fourth from `dropper_2`; the first pipette's film keeps the fourth drop back.

**Tried and not kept:** a 1 mL pipette (not in the standard's table: the bench refuses it); one micropipette (four drops owed exactly, the film refuses the fourth).

**Checks:** `test_puzzle_solutions` (PZ1 plays 45 to solved), `test_puzzle_tools`, `test_puzzle_labels`: 9/9 on the runner. No tutorial, session or digest uses 45's bench; no record moves.

**Left:** a player may need more than eight drops while exploring; two micropipettes hold about six. If a play shows a person out of base, a third pipette is one more item (data).
