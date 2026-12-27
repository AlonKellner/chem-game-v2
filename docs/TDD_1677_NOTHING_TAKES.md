# Stage 1677: puzzle 5 keeps each liquid for its own solid (the user's note 12, 2026-12-27)

**Why:** "Shouldn't 'What takes nothing': the salt does dissolve in the acid, even after dissolving the chalk. It kind of defeats the
purpose of having both water and acid. Come up with a fix for this." The goals judged each solid in a named cup (the salt in the water,
the chalk in the acid), but nothing said the other liquid had to stay clean, so the lesson "each liquid has its solid" was a convention.

**What I chose (Judge: "tell me what you chose"):** the goals keep each liquid for its own solid, with one general kind of term, a species at
most in a vessel: the water cup holds at most 0.0005 mol of calcium ion (none of the chalk's), the acid cup at most 0.0005 mol of sodium
ion (0.03 g of salt: a pinch tried there passes, a gram does not). The hints and the explanation say so (the second hint says the salt
dissolves in the acid too). Not chosen: a second portion of each solid (more supply, more benches), a removed acid-salt reaction (false
chemistry: salt does dissolve in dilute acid).

**A floor moved with it:** the salt's sodium at least 0.016 mol (it was 0.0168, 98 % of the gram): the pinch tried in the acid (0.02 g) left 0.01677 and failed the water's goal, found by the first run of the road; 0.016 is 93 %.

**Tests:** `test_puzzle_nothing_takes_1677.cpp`: all the salt and chalk into the acid wins neither; a pinch of salt tried in the acid and
the rest in the water wins both; the walk wins both. PZ1's solution is unchanged.

**Records:** none.
