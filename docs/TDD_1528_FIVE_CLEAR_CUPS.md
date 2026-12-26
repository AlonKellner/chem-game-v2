# Stage 1528: puzzle 41's fifth cup, saltpetre water, told by the cold (GAME_SPEC §13.7 Puzzles)

**Asked by:** Puzzle (the lead), from the walk-through's round 3 on 41, approved by the user in q1481 ("a fifth cup,
because it brings a new step and not only a fifth answer").

## Behaviour
Puzzle 41 gains a fifth clear cup, 40 g of water holding 40 mmol of saltpetre (1.0 mol/kg), its jug, two more test tubes
(ten) and puzzle 24's ice bath. Boiled dry, salt water and saltpetre water both leave a crust, so the dish cannot part them.
Neither is full even at 0 C (saltpetre 1.30 mol/kg, salt about 6.1), so the cold alone brings nothing back. Boiled down to a
third and stood in the ice, the saltpetre water stands past full and gives crystals; the salt water stays clear. So the test
uses chalk, the acid just found, the dish and the cold, in an order the player thinks out.

## Why these numbers
A 5 mL sample: saltpetre 0.49 g in 4.8 g of water crystallises at 0 C below 3.7 g of water and well past full at 1.5 g;
salt water 0.146 g in 4.9 g crusts only below 0.41 g. The window, 0.5 to 1.5 g of water left, is "to a third, not dry".
The jugs' limits fall to what the road leaves (acid 8 g, salt water 10 g and 4 mmol of chloride, saltpetre water 15 g and
10 mmol of nitrate, water 5 g); the water's jug now refuses nitrate and potassium (saltpetre water has no chloride or sodium,
the old terms let it in).

## Tests
`test_puzzles_1528.cpp`: the guess by height fails; the road (chalk, acid and chalk, the dish, boiled down and cold) meets all
five; the dish crusts from both salts, the cold alone gives nothing from either, and saltpetre water in the water's jug
fails. Stage 1335's 41 case removed (the bench it played changed); test_puzzle_mysteries' row gains cup_e and saltpetre's
words. Numbers from the run: (fill in: the crystals at 5, 10 and 20 minutes; the boiled tube's water).

## Records
No record moves (a puzzle bench only).
