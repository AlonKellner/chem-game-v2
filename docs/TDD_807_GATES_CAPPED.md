# TDD 807: the conductor asks at most 6 branch gates at once

Tooling only: no behaviour of the lab and no record moves.

## Why (Gate, 2026-12-22 20:46)

Gate counted GitHub's jobs at 20:46. Running: branch gates 22 (over 18 runs), trains 12, remote runs 6, main 3. Waiting:
trains 12, gates 9.

`ask_waiting` asked a gate for every queued entry behind a running train (28 queued; a train takes 6). Each gate takes
a build, a Godot job and at least one shard. So the gates held more runners than the trains, and a train queued up to
50 minutes for runners.

| Phase | What | Test |
|---|---|---|
| 1 | `capped_ask`: no new branch gate while `LAND_GATES_MOST` (6) this conductor asked are unjudged. The entry it was for is held (not boarded gateless). `ask_waiting` asks only the first `LAND_GATES_AHEAD` (12) by priority. | `self_test_807`: two asked, the third capped and held; with the cap lifted, the higher priority asked first and only GATES_AHEAD |

The 6 and the 12 are guesses, not measured. The runner counts after the land are the measure.
