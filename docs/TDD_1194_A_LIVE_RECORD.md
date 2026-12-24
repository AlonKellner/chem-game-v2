# TDD 1194: a remade set guards only while it lives

A train made again because main moved leaves a record (Stage 892, `train.protected.json`): until it lands, no other lane lands
(892) or boards (1122) a branch over it. The record was read as live whenever every branch it names was in the queue, for 90
minutes. It did not go when its train failed.

**What happened.** 2026-12-24: 1151's set was recorded at 12:02. Its train failed at 12:19 and 1151 left the queue. At 12:48 it was
mended and queued again, at a new tip, and the old record came alive with it. From 12:53 the game lane boarded neither 1169 nor
1152 "while the game-2 lane's set, made again, gates", and nothing was gating. Left alone it would have stood until 13:32, or
until 1151's own gate ended; the record was taken out by hand at 13:01 and 1169 boarded at 13:01:17.

**The mend** (`tools/train.py`)

- `dead_dropped`, each round of the conductor: a record goes, for good, once a branch of its set is not in the queue, or is
  there with another content than the set was made of. The record now holds its branches' tips; two tips with the same tree are
  one (a sign-off's empty commit). A tip that cannot be read keeps the record.
- `record_moves`: a lane that boards the whole of a recorded set takes the record to its own name. Before, a set that changed
  lanes was not guarded against the lane it had left (11:17 the same day, Flow). A lane is still never held by its own record:
  held by it, a lane with another train on could wait for a set that waits for the lane.
- `LAND_PROTECT_LIVE=0`: as before.

**Also** (`tools/land.py`): `timed_fanned` read the times of runs that a stop had kept from beginning, whose files do not exist
(FileNotFoundError, 2026-12-24 11:33). They are left out.

**Not done:** a tooling branch that is over a remade set still waits for it (1176 did, 100 min). Letting it by would void the
set, which costs its remaking: a choice of its own.

Self-tests: `self_test_1194` (its train failed; queued again; queued anew; an empty commit; a lane move; off), `self_test_1082`
(stopped before one began). No behaviour of the lab, no record of an experiment moves.
