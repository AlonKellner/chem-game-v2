# TDD 555: a drying film's solves, once

GAME_SPEC §7 (A crystal whose ion is taken as it comes), §8 (A solution dried out). Alum is the slowest experiment of all. No
behaviour changes: every digest is as it was.

## 1. Where alum's time goes

- Its slowest ten seconds are the second wash, 431 steps: 1.9 g of alum come out in the flask within 30 s of the lab. A burst,
  and no step of it wasted; left alone.
- Its longest wait is the drying, 12,900 s, whose steps are already as long as the speed allows at 100x. So what counts is what
  a step costs. Sampled there, 56 % of it was the solver of the fast equilibria.

Two askings, counted over the 90,538 steps to the drying's end:

1. **How far a crystal dissolves (`settled_reach`).** The alum's film has its aluminium ion at nought by its rounding, so its
   affinity is boundless and its step is judged on the settled cell. The rate asked for all of the crystal, then an eighth of
   it, and so on, eight tries. All 21,348 askings were answered with nothing, after 69,858 solves. All of the crystal
   dissolved stands at 240 K, or 2,700: 9,816 solves took their 256 rounds to give up.
2. **A film at the activity model's edge.** 9 µg of water left in a vessel: the solve splits a hydrogen sulfate ion, the dry
   solve joins it again, eight times a step. 1.6 million solves, 15.8 of the 19 million rounds of every cell's settling.

## 2. The changes

1. The least of the tries is asked first. The settled cell's entropy at its energy, S(ξ), is concave in the extent ξ, and S(0)
   is no less than the cell's as it stands. If S(ξ₁) is no more than that, or falls at ξ₁, then every ξ > ξ₁ has no more
   entropy and a falling one: none holds. Where the least does hold, the tries go as before, from the most.
2. A pass that leaves the cell as it met it, every amount, grain and the energy, will be repeated by each pass left; the last
   ends with the solve's change, which is taken at once.

## 3. What it gives

| To the end of alum's drying | Before | After |
|---|---|---|
| instructions, 1e9 | 2,536 | 1,395 |
| the state's digest | f6f2ca92fdda4d3c | f6f2ca92fdda4d3c |

What is left is spread: the activity model is a fifth of it, the screen's reading of the bench another fifth.

## 4. Tests

`test_alum.cpp`, both on cells of the play, each failing without its change:

- "a film that goes round": 1 solve a step (8 without).
- "a crystal in its drying film asks how far it dissolves by a little of it first": 6.4 rounds a step (108), the same 531,799
  quanta of alum dissolved.

## 5. Open

- The least itself unsolved (the cell at no rest that near): the tries go as before, from the most.

## Phases

| Phase | What | State |
|---|---|---|
| P1 | Where the time goes | done |
| P2 | The two changes, alum digest for digest | done |
| P3 | Tests | done |
| P4 | Every experiment against its record (84 with one, digest for digest, on Linux); the gate on main at Stage 548; ASan | the gate passed; ASan running |
| P5 | The user's sign-off | signed off 2026-12-17, to land once ASan passes |
