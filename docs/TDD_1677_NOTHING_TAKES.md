# Stage 1677: puzzle 5 keeps each liquid for its own solid (the user's note 12, 2026-12-27)

**Why:** "Shouldn't 'What takes nothing': the salt does dissolve in the acid, even after dissolving the chalk. It kind of defeats the
purpose of having both water and acid. Come up with a fix for this." The goals judged each solid in a named cup (the salt in the water,
the chalk in the acid), but nothing said the other liquid had to stay clean, so the lesson "each liquid has its solid" was a convention.

**What I chose (Judge: "tell me what you chose"):** the goals keep each liquid for its own solid, with one general kind of term, a species at
most in a vessel: the water cup holds at most 0.0005 mol of calcium ion (none of the chalk's), the acid cup at most 0.0005 mol of sodium
ion (0.029 g of salt: a pinch of 0.02 g tried there passes, a gram does not; the hint names the size). The hints and the explanation say so (the second hint says the salt
dissolves in the acid too). Not chosen: a second portion of each solid (more supply, more benches), a removed acid-salt reaction (false
chemistry: salt does dissolve in dilute acid).

**A floor moved with it:** the salt's sodium at least 0.016 mol (it was 0.0168, 98 % of the gram): the pinch tried in the acid (0.02 g) left 0.01677 and failed the water's goal, found by the first run of the road; 0.016 is 93 %. The chalk's calcium floor moved the same way, 0.0098 to 0.0095 (a 0.02 g pinch tried in the water leaves 0.00979), and the water's goal also asks solid chalk at most 0.025 g, so its name ("no chalk in it") is true of solid chalk too.

**The sand's floor** moved with the pinch too: 0.95 g (it was 0.99), since a 0.02 g pinch tried in each liquid leaves 0.96 g.

**Tests:** `test_puzzle_nothing_takes_1677.cpp`, seven roads and the drawn words: all the salt and chalk into the acid wins neither; a pinch of salt tried in the acid and the rest in the water wins both; the acid poured into the water cup with the chalk (the calcium term on the water, the salt dissolved, only calcium refuses); the salt and the chalk both in plain water (solid chalk on the water goal); a 0.02 g pinch of chalk tried in the water wins both; the sand's pinch tried in each liquid and the rest handed in wins the sand; the walk wins both; and the goals' names say it (Judge). PZ1's solution is unchanged.

**Records:** none.
