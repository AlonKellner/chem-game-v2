# Stage 1339: a guide that holds to its puzzle's goals

GAME_SPEC §13.2 (the tutorial's checks), §13.7 (Puzzles). Playtest's faults in puzzle 1 on main bff954172, sent by the inbox
(2026-12-25): (2) the guide said "Tutorial complete" on a puzzle that was not solved; (3) step 1's words led to nothing; (6) "A: the
acid" was read as contents.

## What was wrong

- **(2)** A step passes the moment its checks hold, and is never looked at again. Puzzle 1's oil step checked "at least 20 g of oil in
  C" and "the water kept back", while the puzzle's own goal also asks for at most 0.5 g of water in C. A held pour that ran on after
  the hand let go (33 mL) spoilt the goal after the step had passed; the next step passed, and the guide ended.
- **(3)** "hold it over cup A and press and hold there": a drag that ends over A and then a held press pours nothing.
- **(6)** cured by Stage 1247's labels (cup A wears the marker "A"; the goal is its own goal label), not here.

## What changes

- A check may say `"kept": true` (`chem-tutorial/1`, its schema table and file): it must hold to the end. If, after its step has
  passed, it no longer holds, the guide goes back to that step, its text led by "No longer so: <the check>.", and follows on as before.
  Not saved: a resumed tutorial finds the lost check again at its first look. A step's other checks may come and go.
- Puzzle 1's guide (`data/tutorials/pour_apart.json`): each step's check is its puzzle goal (`{"goal": id}`), kept; the oil step keeps
  "the water kept back" as a passing check only. Every step's words: "Click the cup ... to pick it up, carry it over cup X, then press
  and hold".
- No other tutorial says `kept`: nothing else behaves differently, and no record moves.

## Tests

`native/tests/game/test_puzzle_guide.cpp` (written failing first): the playtest's road as commands (acid to A; 28 mL to C, the step
passes; 5 mL more, the goal lost: the guide is back at the oil step and says "No longer so: the oil in cup C"; the rest to B: still
running, not solved); step 1's words; a `kept` that is not true or false is refused.
