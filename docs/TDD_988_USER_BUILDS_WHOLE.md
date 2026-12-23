# Stage 988: the user's own build keeps its jobs and goes alone; a look starts play-ready

The inbox, urgent, 2026-12-23: at about 16:05 the user ran `make run` in plumes-p5. The branch was not play-ready, so it
built the native lab files, and under Stage 792's SLOTS_FIRST it ran `ninja -j 1` (pid 99658): the machine's load was
28, every slot held, five builds queued behind. About ten minutes. Stage 792 lets the user's run go "over the cap,
holding none" after ten seconds, with whatever slots it found free; here one, and so one job. Stage 778's share cut it
to half the slots besides.

## What

- `tools/slots.py`: `SLOTS_USER=1` (the Makefile sets it for `make run` and `make play-ready`, beside SLOTS_FIRST),
  the user's own run:
  - keeps every job it asked for: never cut to the slots it found free (`with_jobs`), nor to half (Stage 778's
    `shared`);
  - is written as a holder with `"user": true`; while one runs, no other run starts: each waits (`user_running`), its
    wait not counted toward a refusal; runs already going go on (none is killed);
  - the train's recheck scripts keep SLOTS_FIRST alone (Stage 795): first in the queue, not alone on the machine.
- `tools/inbox.py`: `ask` with a LOOK that opens the game (`make run`), in a worktree whose build is stale
  (`tools/play_ready.py check`), starts `make play-ready` there at once in the background (its pid in
  `native/build/play_ready.pid`, its log beside it), unless one is building there already; said in the ask's output.
- Self-tests: `slots.py` `self_test_988` (the user's `-j 2` kept with one slot free; a run asked during it waits
  and says why); `inbox.py` `self_test_988` (stale: started once; ready, or a look not the game: nothing).

No behaviour of the lab and no record moves.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | SLOTS_USER: whole jobs, alone; ask's look starts play-ready | done |
| 2 | Sign-off (the inbox), land PRIORITY=1 | |
