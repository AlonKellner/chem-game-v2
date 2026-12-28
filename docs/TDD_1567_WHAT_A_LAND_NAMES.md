# Stage 1567: what a land names reaches the entry its sign-off made

Tooling; no behaviour of the game, no record, no limit moves. Found by Watch on 2026-12-26.

## What happened

A sign-off queues its branch by itself (Stage 1018). A land of that branch then finds the entry, waits for it and queues nothing
(Stage 1059), and whatever it named went unread: `CARRIES=`, `WITH=`, `LANE=`, `PRIORITY=`. Stage 1345, signed at 11:53 UTC, is made on Stage
773 and carries it; its land named `CARRIES=stage-773` at 11:54 and only waited, while the conductor held 1345 "made on Stage 773, Stage 773 not
queued". Nothing would have ended that. `CARRIES=773`, without `stage-`, was read as nothing, unsaid.

## The change

- `land_names` (tools/land.py) reads what a land names, in one place for both ways into the queue. `CARRIES=` takes `773` as `stage-773`.
- `take_names` (tools/train.py) gives them to the entry the sign-off made: its place, its tip and what it had stay. The land says what the entry took.
- A land that names nothing changes nothing there, as before. A land that makes its own entry is as before (Stage 1239: `WITH=` and
  `CARRIES=` left out untie it).

## Tests

`land.py self-test` (what is read, given and not) and `train.py --self-test` (an entry made by a sign-off takes a carry and a priority;
another tip or branch does not).
