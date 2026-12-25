# TDD 1299: a long test whose reach nobody can tell

Tooling only: no behaviour of the lab, no limit of a test and no record moves.

On 2026-12-25 `chem_tool_play_puzzle` turned main red (run 51700853492). It failed on its own train's tree too, and no shard of the
train (51698530358) ran it. Two things together:

- its cost was taken as 19.96 s, over the train's limit of 11 s: the only time known of it, from one slow runner (main's measured 6.3 s);
- a long entry runs in a train where the change reaches it (Stage 372), and this one is a script with no `reads:` label, so nothing
  told what it reaches. It was left to main inside a count: "258 left to the full gates".

| Phase | What | Test |
|---|---|---|
| 1 | `reached_key` tells apart a long entry that runs a binary of the tree and whose reach nothing tells (a script with no `reads:` label, or no row in the impact map) from one that passed already | `gate_cache_self_test` |
| 2 | `untold_chosen`: where the game changed, the cheapest of them run within `GATE_UNTOLD_MOST_S` (300) seconds; the rest are left to main as before, but by name in the plan's log | the same |

In a listing of 2026-12-25 with the impact map of 12-23, 34 entries are such: this one (20 s), 20 cases of our test binaries (1,351 s) and 13
golden records played at a person's pace (1,243 s). To run them all would cost a train 45 runner-minutes. A map made since has a row for more of them.

What is left open: an entry over the budget still reaches main unseen by its train, as do those long entries the change reaches that
do not fit in Stage 372's own budget.

**On GitHub** (this stage's own gate, 51707060208): 24 such entries told by name, `chem_tool_play_puzzle` among them; none ran, as this
stage changes no file of the game. That a game stage's train runs the cheapest of them is shown by the self-test alone so far.
