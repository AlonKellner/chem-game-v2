# TDD 743: a second lane of each kind (parallel one-branch trains, part a)

Tooling only: no behaviour of the lab and no record moves. Flow's design C, the user's yes in principle (2026-12-22: "C
sounds tempting, if the design looks promising - I approve"), the Inbox's answer to question 253: build (a) then (b).

## Why

Sign-off to merge took 144 minutes at the median, 477 at p90. 91 of the last 120 trains rode alone, so most of that wait
was one branch's train waiting for the one before it in its lane. Trains stacked on a running train (Stage 309) helped
only branches queued while it ran, and a stacked train fell with the train below it.

## What

| Phase | What | Test |
|---|---|---|
| 1 | `LANES`: game, tools, game-2, tools-2 (`LAND_LANES`, 2). A lane's kind (`kind_of`) picks its entries (`in_lane`) and its carry-over rules (`carried_over`). Its refs and scratch trees are its own: `land/train-2` and `land/train-tools-2`, `.claude/worktrees/train-2` (`lane_suffix`, `lane_of_ref`, `tooling_scratch`) | `self_test_743` |
| 2 | The conductor: a second lane runs only beside its first lane's train. It takes the oldest boarding branch alone and stacks no train on it. A free first lane still takes all. A branch belongs to one lane at a time (`claim`, `CLAIMED`): the first lane's stacked train takes none a second lane carries, and the reverse holds too | `self_test_743`: three branches ride the first train; one queued meanwhile rides game-2 alone; `self_test_506` updated |
| 3 | Main moved under a train by the other lane's land: as between the game and tooling lanes already (`carried_over`). A tooling train's verdict holds where its reach and main's change are apart; else it is made again on the new main and gated again. (b) will narrow that to the entries both reach | the carry-over's tests |
| 4 | CI: `preland.yml` gives a second lane's train the 12-shard gate (`endsWith(ref, '-2')`), the first lane's 24 at 40 runners; `ci.py` `TRAIN_REFS` and `worktrees.py` know the new refs and trees | `ci.py`/`worktrees.py --self-test` |

## Main green

A second lane's train is the branch merged on main's tip, gated in full (12 shards). If main moved before it lands, it
lands only where its verdict carries over. Otherwise it is made again on the new main and gated again. The two lanes
never push main at once (`PUSH_LOCK`). Main's full verification stays the backstop.
