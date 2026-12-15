# TDD 506: the conductor hands over where main's tools change under it (Stage 506)

The next dev-cycle bottleneck after Stage 505, at the user's "Approved, land and proceed" (2026-12-15). T-DEV.
**In short:** no behaviour of the lab changes, and no record does. Where a land changed the conductor's own code while
the other lane's train ran, no new train started until that train ended. A new conductor now takes the free lane at once.

## 1. What was found

- One process conducts both lanes (Stage 375). It starts again on main's new `train.py` and `land.py` (Stage 334), which
  it can do only with no train under way, so it started none meanwhile.
- **Ten such waits from 12-10 to 12-15, 410 minutes in all**, the longest 180 (a game train of 12-14 21:35, failed and
  made again) and 80. **Six tooling branches waited in them, 318 branch-minutes**: Stage 492 for 131, Stage 501 for 45,
  Stages 393, 396, 397 and 398 for 36 each. Stage 505 was in an eleventh as this was written (12-15 12:12 on).
- A tooling train takes 3 to 10 minutes on its own; its branch waited for a game train's 20 to 80.
- **It is a small part of the whole**: some 3 branch-hours in 72 hours, of the 104.7 the KPI counted on 12-15 10:30. It
  falls on tooling stages alone, most of all one behind another.

## 2. The design

- **The conductor hands over** (`conduct`): its tools changed and a lane's train under way, it lets `conductor.lock` go,
  starts a new conductor on main's tools, starts no train more, and ends with the train it has (its stacked one and
  what is made again of a failed one too). With no train under way it starts again in its own process, as before.
- **A lane is held by the conductor whose train runs on it** (`lane_taken`, `lane-<lane>.lock`, the train's branches
  written in it): the scratch trees and the refs of a lane are one train's at a time, over conductors too. The new one
  sees the lane held (`lane_elsewhere`), starts nothing there, leaves its branches alone, asks the gates of those
  queued behind it (Stage 489), and takes the lane at its next look (5 s) once it is let go.
- **One push of main at a time, over both** (`PushLock`): the threads' lock and a file's, `push.lock`. A train gated
  while the other lane landed keeps its verdict or is made again as before (Stage 375's `carried_over`).
- A conductor that dies lets its locks go with it: the other takes its lane, and its branches are still in the queue.

**Set aside: a train taken up again by the new process** (its tip, its CI run and its stacked train written down and
read back): every step of a train would need to be one a process can start from, for the same minutes.

## 3. What was checked

- `tools/train.py --self-test`, `self_test_506`: two conductors on one queue, with the locks as they are. The tools
  change while the game's train runs: the tooling branch lands before that train ends; the game branch queued meanwhile
  goes by the new conductor once it has; no lane runs two trains; both end at 0. Two `PushLock`s of one file exclude each
  other, and one is held again by its holder.
- It fails with the lanes not held, and with the threads' lock alone.

## 4. Open

- **506.1** After the next land that changes `train.py` or `land.py` beside a game train: the log says "a new conductor
  starts on them", and a tooling branch queued then boards within a minute. (The land of this stage itself is conducted
  by the code before it, and waits as before.)
- **506.2** The two run different versions of the code for one train: a stage that changes what they share (the queue,
  a branch's state, the kept records, these locks) has to read what the version before writes.
