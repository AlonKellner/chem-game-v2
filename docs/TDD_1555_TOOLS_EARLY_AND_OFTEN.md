# Stage 1555: the puzzle benches give their reference tables

**Why:** the user's round 3 asked for reference tools "early and often". Stage 1433 made the tables and the bench's `"tools"` field; Stage 1486 draws them as pages; but no built puzzle bench named one, so a puzzle gave none (a Sonnet read of the data, 2026-12-26; the Inbox asked for this stage).

**Change (data, 23 benches, a `"tools"` line each):**

| table | puzzles |
|---|---|
| `reference:densities` | 18, 19, 19a |
| `reference:solubility` | 11, 12, 21, 22, 23, 24, 25, 26, 28 |
| `reference:dyes` | 43, 44, 45, 48, 61 |
| `reference:metals` | 64, 69, 72, 75, 76, 77 |

Each is the whole table (a string, every row): RT1 holds that no row's key or name is a vessel's on the bench, so a secret bench's table never says its answer. No calculator: the first given calculator is 53's. The puzzles not yet built (16, 17, 17a, 17b, 20, 42, 46, 47, 49, 50, 53, 59, 62a, 62b, 63, 63a, 65a, 70) take theirs when built; 17a and 17b (Stage 1540) take the densities table when it lands.

**Test** (`test_puzzle_tools.cpp`): each of the 23 gives its table whole, and only it, and no calculator; every other puzzle gives none (the second case fails the day a bench names one without the list).
**Not here:** the table's page, Stage 1486's; which rows a puzzle should name only (a later look at each); the calculators (53, Year1's).
**Records:** none move; the benches' tools are read by the screen only.
