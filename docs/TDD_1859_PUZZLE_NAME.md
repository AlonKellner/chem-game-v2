# TDD 1859: the open puzzle's name under the pointer

The user, 2026-12-31: "maybe when the player hovers over the puzzle name, the puzzle index and name title grows larger, and the section
name appears above, smaller". The name over the checklist is Stage 1790's; this is the rest of it.

| | at rest | pointed at |
|---|---|---|
| number and name | 17 px | 25 px |
| the section's title over it | none | 15 px, blue |
| behind them | the room | a white card, look B's corner |

The change is eased over 0.2 s both ways. The foot of the name's line stays and the name grows upward, so the checklist never moves. Once the
card stands the pointer may be anywhere on it. Nothing grows while a hand carries a vessel or pours past it. Where a lab stands beside
its ideal one, the name and its card are clear of "real", "ideal" and "both" (the name lay on them).

It is `puzzle:name` in the tree: a reader hears the name and its section without a pointer.

Test: `test_puzzle_name_1859.cpp`, a hand that glides there in half a second, rests, trembles and leaves.
