# Stage 1557: main's carry hold is not played beside a person's game

Tooling; no behaviour, no record, no limit moves. Found by Watch on 2026-12-26.

## What happened

After Stage 779's land `tools/main_holds.py` played the GPU carry record (`make carry-gpu`) while the user had the game open (`make run`, since
10:20 UTC). The two shared the GPU: a frame took 69 to 319 ms in the mean of each part, and "carry across" read 10 holes against 6 on record
and a jump share of 3.68 against 2.96. That told nothing of the stage, it was reported as "a tool's error" (the line `tools/slots.py` prints
where the GPU is shared was read as a refusal), and it may have slowed the user's game.

## The change

- **Put off**: while a person plays, the carry is not started. A person's game is a Godot with a window and no script (`-s`): every tool of
  ours gives it one. The pace hold, which counts instructions, runs as before.
- **Not judged**: a carry that failed beside any Godot outside its lock is put off too. One that holds beside one is a pass, as before.
- **Then**: the same process looks once a minute, six hours at most, and runs the tip again once nobody plays, or the newer tip where one landed; a tip is
  run four times at most. Until a run is judged the tip does not count as held, so the next land's hold covers it.
- A put-off hold is no failure: the Inbox is not asked, the error ledger has no row; `main_holds.py status` says it.
- A real refusal (`gpu_snapshot: refused`, the slots' own) is still told as a tool's error.

What can be missed: with the game open for more than six hours and no land after it, a carry stays unjudged until the next land.

## Tests

`main_holds.py --self-test`: a game open at first, then closed (one run, held, nobody told); a game opened while it ran (not judged, the wait
bounded); a tool's Godot beside every try (four tries); the same failure with nobody beside it (told). With either rule taken out it fails.
