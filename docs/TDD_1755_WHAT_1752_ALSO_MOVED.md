# TDD 1755: What Stage 1752 also moved (Stage 1755)

A fix forward of Stage 1752 (a vessel held in its bath, GAME_SPEC §6). Main's run after its land (52665267485, on 941b02a2b) failed four tests that
1752's gate had left to main and its request had not named. No code of the game changes here.

## 1. `demo` and `dumas`: two records 1752 did not make again

Both stand a vessel in a bath, so 1752 moved them as it moved its other five: a vessel held off the floor touches less of the bath. Made again on the
runners, listed for the user (`make approvals`).

| Experiment | Its last step ends at the lab's step | Beyond their resolution | Its answer |
|---|---|---|---|
| `demo` | 17365, now 17508 | 99 readings, the bath's ice and water (at most 0.73 g) the furthest | copper sulfate handed in 9.3873, now 9.3856 g |
| `dumas` | 89999, now 89493 | 6 readings, the bath's water (at most 0.15 g) | the molar mass 45.49866 g/mol before and now (truth 58.08, within the report's 25 % as before) |

## 2. `secret_log`: puzzle 41's bath melts, where it froze

The test holds that puzzle 41's log tells what went on without giving a name away. Its bath had 600 g of ice in 200 g of water at 0 °C, and its log
said water froze in it: one row, `H2O(l) -> H2O(s)`. Since 1752 it holds 500 g of ice in 500 g of water at 0.01 °C (the inbox, q1988) and melts from the first
moment: one row, `H2O(s) -> H2O(l)`. The test asks for exactly that row, on puzzle 41 alone, and for no freezing on any bench. The rest stands: the
chalk's one row, no row from elsewhere, no bath's row on the other benches, no name given away.

## 3. `rekey`: not mended here

At a change of what lies in a tube of Le Chatelier's bath seen close, 9.1 % of the pixels read are traced again, over the 8 % allowed. A kept pixel
remembers the rows its light passes, not the columns (Stage 1350's debt B): one tube's change alone cost 9.3 to 12.2 % before 1752, hidden by an average
with cheaper changes, and costs 11.8 to 15.8 % with it. Stage 1756 keeps the columns. Until it lands the test fails on main, named, its limit untouched.

## Tests

| # | Test | Without the change |
|---|---|---|
| 1 | `verify_golden.demo`, `verify_golden.dumas` | fail on main at 941b02a2b |
| 2 | secret log's case over the benches (`test_secret_log.cpp`) | fails on main at 941b02a2b (freezing 0, 1 asked) |
