# TDD 1388: a held train is gated again while it waits

Tooling only: no behaviour of the lab, no test and no limit moves. The inbox's yes: 2026-12-25; its own sign-off is asked, since this
changes how trains land.

## What the log says (2026-12-24 00:00 to 12-25 12:00 UTC)

A train that passed is held while another lane's remade set, whose changes meet its own, is gated (Stage 892). Ten holds:

- Four lasted 4 min or less. Three of those trains landed as they were.
- Six lasted 21 to 49 min (160 min in all). All six were made again afterwards. The set landed in all six.

In four of the six, the tip the set landed as was in the log within 7 min of the hold's start. In the other two (3da9a489f behind 780,
a35678a0e behind 1206's set) the set was gated on one tip and landed as another, main having moved by a tooling land.

## The design

- After 5 min of a hold, the held train's branches are made a train on the set's tip S, and gated there. It uses the lane's other
  scratch and ref, and only where they are free: a held train with one stacked on it is not gated early.
- **The set lands.** The early train's verdict is judged by `carried_over` from S to main as it is, and lands by it, or the train is
  made again as before.
- **The set fails, or leaves the queue.** The early train is dropped without a word in its branches' records; the first pass is
  judged by today's rule, over a main that may have moved meanwhile.
- **The set is made again on another tip.** The early verdict never lands.
- **The early gate fails.** No branch is put out of the queue or marked failed: the failure may be the set's.
- `LAND_HELD_GATED=0` turns it off; `LAND_HELD_GATED_AFTER_S` (300) is how long a hold lasts first. One early train a hold.

In `tools/train.py`: `running_noted` writes what each lane gates to `train.running.json` (a file, since another lane's conductor may be
another process after a handover), `Early` makes and gates the train, `held_settled` chooses between it and the first pass. The early
train is made by `make_train`, not `prepare`: `prepare` puts a branch that conflicts out of the queue.

**A trap.** The early train holds the set's changes too. `remade_on` merges only the held branches again on the new main, and takes no
file S and main differ in for a stray, so a verdict given with the set could be carried onto a main without it. So the early
verdict is asked for only where every branch of the set, at the tip S took, is in main.

## The carry-over rule on the two carried cases

`carried_over` run on the real commits, S to the tip that landed, with the held train's own change as it was at its first pass:

| held train | S, landed as | main moved by | the rule |
|---|---|---|---|
| 692 and 1182 | 3d4bf0cf0, e1aa7a789 | 4 documents of the tooling lane | holds |
| 843 | e58100ac3, 5fe189cf4 | 5 files of the tooling lane | holds |

Nothing in the rule is widened. Not shown by this: `remade_on`'s merges of the early train, which was never made then.

## Tests

`self_test_1388`: the set lands and the early verdict is settled; the set fails; the set is made again on another tip, or lands without
one of its branches; main moves in the hold; the early gate fails, or a branch does not merge on the set; a short hold; another train
in the set's lane; the two carried cases by their files, and a game file moved, refused. Each of six deliberate breaks of the code
(the set's branches not looked for in main, a new tip ignored, a failed early gate accepted, another train taken for the set, a short
hold acted on, `settle` without the early train) fails it. No early train has yet been made on the live queue.

## To be measured a day after its land

The held trains' minutes saved; the runner-minutes of early gates let go; the sets' own shard times against the day before, since
the early gate asks for runners while the set's shards do.
