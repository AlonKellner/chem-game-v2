# TDD 1347: stages ride behind a set remade in the second lane

Tooling only: no behaviour of the lab, no limit and no record moves. The inbox's alarm of 2026-12-25 08:29: no game stage
landed in an hour, with 22 queued.

A set of branches made again after main moved past it is gated before others may land over it, and no other lane boards a
branch over its change (Stage 1122). When the set is in the game lane, those branches ride behind it on a stacked train.
The game-2 lane stacked no train, a rule from when it carried one branch (Stage 743). So behind a set in game-2 nothing
moved, and the game lane stood idle: on 12-25 from 07:51, 40 min when measured at 08:31. Of 12 waiting stages, 11 changed a
file the set changes, so a narrower Stage 1122 would have freed one.

| What | Where | Test |
|---|---|---|
| The second lane stacks a train on its own remade set while the first lane of its kind has no train. It takes only the branches the first lane is refused for a remade set | `train.py`: `second_stacks`, `conduct_once` | `self_test_1347` |
| The set fails: its stacked train is thrown away, the branches queued again as they were | `conduct_once`, as for the first lane | `self_test_1347` |
| The stacked train's refs (`land/train-22`, `land/train-moved-22`) are read as trains' | `ci.py`: `TRAIN_REFS`, `GAME_REFS`, `MOVED_REFS`; `train.py`: `lane_of_ref` | `self_test_743` |
| A branch's gate whose ask was refused ("push it, then ask") is asked again after a minute, a new tip at once. The train log held 1,489 such lines, up to one each 8 s for one branch, each a question to GitHub | `train.py`: `ask_gate` | `self_test_1347` |

Stage 1122's rule is unchanged, and so is what any train must pass to land.

Limits:

- A conductor that has handed over to one on newer tools makes no new train (Stage 821), so none is stacked in the second
  lane either: after a land that changes the train's tools, a set still gated by the old conductor holds the others as before.
- While the game lane has a train of its own, the second lane stacks nothing.

`LAND_SECOND_STACKS=0`: the second lane stacks no train, as before.

To be reported to the inbox after a day: the minutes the game lane stands idle behind game-2's sets, against 40 on 12-25
(to 08:31) and about 45 on 12-24 (07:24 to 08:09, by the log's refusals alone).
