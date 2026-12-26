# TDD 1586: while a person plays, and a cap on memory (tooling; no game file, no limit of a check)

The user, 2026-12-26 (through the inbox): this Mac's crashes usually come while they play, and is a memory leak behind them?

## What macOS's reports show

- 2026-12-23, 06:17 to 13:19 UTC: one process, pid 37898, of 250, 312, then 363 GB, nearly all of it compressed. Its
  binary is `/opt/conda/bin/python3.13`, which every tool of ours runs on; it was started under VS Code by 18:20:44 UTC the day
  before at the latest, and was busy 86 % of the time: a loop that never ended and kept what it read. Which script it was
  is not known: no job's log recorded its memory, and nothing looked.
- 2026-12-26, 12:38: the largest process, 1.4 GB, was our own game (Godot.app, opened by `make run`), no runaway beside it.
- A Steam game was not seen at all: `slots.py`'s `is_godot` knows a program named Godot, so `main_holds.py`'s `played` said
  nobody played, and a GPU run could start in the middle of a game of Slay the Spire 2.
- With that game open, each process of ours got about a fifth of a core (15:47, load 23): local runs take four to five times
  as long, and a full set of them only competes with itself.

## What changes

1. `tools/playing.py`: a person plays when a program under `steamapps/common` runs (by the program's own path: a search by the
   command line finds the search itself), when our game or the editor has its window open (as Stage 1557), or when the flag
   file is there: `touch ~/Library/Caches/chem-game-v2/playing` (it counts for 12 h after its last touch).
2. While one does: no GPU run starts (`slots.py gpu` waits, and says why); one that runs is let finish. The slots drop from 10
   to 4 in all (`SLOTS_PLAYING`). A run that can be cut starts on what is left; one that cannot, and needs more than four,
   starts only alone: refused altogether it would never start, and the lands with it. The user's own `make run` is not held.
3. `tools/main_holds.py` asks the same question; a carry that failed as a game opened beside it is not judged.
4. `tools/memory_cap.py`: every job under the slots is watched (every 2 s, 0.04 s a look), its largest process and its whole
   written in `slots/history.jsonl` (`peak_gb`, `peak_all_gb`, `peak_of`; `slots.py report` names the largest three). Past 6 GB
   in one process (a GPU job, whose data on the GPU counts too: 12) the job, our own child, is ended with "memory cap", its
   return code 137, and the error ledger told. The measure is macOS's footprint, which counts compressed pages; the resident
   size would have missed most of 12-23's.
5. The conductor, the keeper of held runs, main's holds, `make ask-wait` and `errors.py wait` look at themselves every 30 s from
   a thread, so a loop that never comes back to its own round is seen: past 2 GB each says so in the ledger and ends; the
   conductor and the keeper start again. (In use the conductor takes 0.1 GB.)
6. `make errors` has a row, `memory_high`, for any process of our programs over 8 GB, under the slots or not: 12-23's may well
   have been a session's own script, which no slot saw.

## Tests

`playing.py`, `memory_cap.py`, `slots.py`, `main_holds.py`, `errors.py`: their self-tests. Slay the Spire 2's own path is seen, and a
`pgrep` for it is not; on main `is_godot` says no to its command line. A real GPU run waits beside the flag and starts once it
is gone; a job that grows is ended with the child that grew.

Two older tests of `slots.py` (856, 988) went by fixed times, and at a load of 25 main's own failed four times in five. They now
wait for what they are about to look at; what they check is as before.

## Left out

Jobs not under the slots are only reported, never ended. A tool started before this stage lands keeps the old rules.
