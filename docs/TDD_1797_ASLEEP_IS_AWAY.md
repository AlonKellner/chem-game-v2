# Stage 1797: a game asleep is nobody playing

## What was wrong

The user, 2026-12-31: "When I have a game open does it block screenshots and the like? Even when in sleep mode? We created sleep
mode just for those situations where I am AFK, so that testing and screenshots can proceed without me first closing the window."
It did block them: `tools/playing.py` (Stage 1586) saw a window of ours open and did not know it slept (Stage 1079).

## What holds now

- The host says so. As `ChemLab::rest` turns, a file named by the game's pid is written or removed in the folder `LAB_ASLEEP_DIR`
  names; leaving the tree removes it. `make run` names `~/Library/Caches/chem-game-v2/asleep`. Without the name (a shipped game, a
  tool's run) nothing is written.
- `playing.py` leaves out a Godot of ours whose file is there. The file counts only if it is no older than the process of that
  pid (`memory_cap.started`): one left by a crash says nothing of a later game with its pid. Steam's games, other listed games and the
  flag file count as before. Two windows, one awake: a person plays.
- Whoever asks `playing.people` follows: the slots, the GPU's lock, the play hold (let go within its loop), main's holds, the
  daily pace. The two counts of any Godot beside a run (`slots.other_godots`, `census.windows`) leave a sleeping one out too.
- Woken while a run of ours goes on (`playing.Woken`): no new run starts. A picture's run ends by itself. A run that times
  (`slots.times`: pass-times, pass-cost, compile-cost, any other long GPU run but the smells', pace-*, times-record) is ended
  at the next look, 5 s at most on the GPU and the memory cap's 2 s on the slots, and gives 75: its timings are not recorded.
  `pass_times.py` keeps no log of it, and main's holds put it off and run it again, as one a person's play held back.

## What it leaves

- A screenshot run begun beside a sleeping game may go on beside the woken player to its own limit: 10 minutes at most
  (`alarm 600`).
- The file's own time is what tells a nap between two looks: a game that woke and slept again wrote it anew.
- An older worktree's `slots.py` has the rule of its own day, and waits as before until it merges main. A game already open
  when this lands says nothing: from the next `make run`.
- The memory of a sleeping game is still held, and `memory_cap.py` still counts it.

## Tests

- `playing.py --self-test` (`playing_self_test`): asleep, awake, a file older than its process, two windows, Steam and the flag;
  `Woken` over a process of its own: woke, woke and slept again, closed asleep.
- `slots.py --self-test` (`slots_self_test`), `self_test_1797`: a process standing in for the game (`PLAYING=game:PID`, a test's). Asleep
  a GPU run starts; awake it waits and the hold has its six slots; asleep again both let go; woken, a timing run is ended on the
  GPU and on the slots, a picture's is not.
- `main_holds.py --self-test`: a hold ended so is put off, not judged.
- The host's own file is seen only by a real run: `tools/sleep_cost.py` with `LAB_ASLEEP_DIR` set, when nobody plays.

No record and no limit moves.

## The one real try

`tools/sleep_cost.py` with the folder named, 2026-12-31, nobody playing, its window never shown: awake 15 s, no file; asleep 20 s, the
file there and `playing.asleep` true throughout; woken, the file gone; nothing left behind as it closed.
