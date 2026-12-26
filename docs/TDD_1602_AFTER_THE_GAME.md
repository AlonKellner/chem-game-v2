# Stage 1602: the Mac used in full once a game ends

## What was wrong

- On 2026-12-26 the game train's build began at 18:42 on one slot, as a person played (Stage 1586). They stopped at about 18:41;
  25 minutes later it still compiled one file at a time, on a machine with slots free.
- The same day a session's job waited for the process of `slots.py play-hold` to end. That process lives on after a game,
  holding nothing: the job would have waited for hours on a free machine.

## What holds now

- A build cut because a person plays is looked at every 2 s. Once nobody plays, and the free slots at least double its own, `ninja`
  is asked to stop (SIGINT, to `ninja` alone: it takes away what it had half made) and the same build is started on them. What was
  built stays built. Once a build, and never past a run that asked for its slots before it did.
- Only a build (`--build`, under `ninja`) is started again: a test or a record would lose its work.
- `python3 -I tools/slots.py free` prints "yes" (exit 0) or "no: why" (exit 1); `--wait` comes back once it is yes. It answers
  whether the Mac's slots are kept back, for a person's play or for memory; our own runs are waited for in the queue as ever.

## Tests

`slots.py --self-test` (ctest `slots_self_test`): a real `ninja` build of 12 parts begun on one slot goes on with five, each part made
once but at most the one it was stopped at; with a run that asked before it, it stays as it was; `free` says no while a flag says a
person plays, its `--wait` comes back when the flag goes, and it says yes while the hold's process still lives.

No record and no limit moves.
