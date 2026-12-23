# Stage 856: a slots ticket is written whole, and no reader takes a live one

Watch, 2026-12-23 00:10: a `slots.py run` (`make verify-record LOCAL=only`, stage-759, pid 94715) waited 8 h 39 min.
It was alive, held no slot, and had no ticket in `slots/queue`, while runs asked much later got their slots. Also,
`slots/holders` held three empty files (35805.json from 21:54, 78178.json and 79604.json from 22:36). Tooling only:
no behaviour of the lab and no record moves.

## The cause

- **The ticket.** A waiter wrote its ticket with `open(path, "w")` then `json.dump`. Every other waiter's
  `Slots.queue()` reads the queue every poll and unlinked any ticket it could not read as live. A ticket read between
  its open and its dump is empty, so it was taken away. Its waiter then was not in the queue: never at its head,
  never backfilled. A run that can be refused gives up at its longest wait; `LOCAL=only` is never refused (exempt),
  so it waited for ever.
- **The empty holders.** A holder's file was written the same way. A run that died between the open and the dump left
  an empty file, which `holders()` kept for ever (unreadable files were skipped, not removed). The two of 22:36 match
  Stage 834's division by zero inside that write, at 22:36.

## What

`tools/slots.py`:

- Tickets and holders are written whole (`write_holder`: a temporary file, then a rename; again if a tool from before
  856 took the temporary file).
- `queue()` and `holders()` pass by `.tmp` files. They take an unreadable file only where the process its name ends
  with (`pid_of`) is gone.
- A waiter whose ticket is gone (taken by a tool from before 856) puts it back under its own name, in its place.

## Checks

`slots.py --self-test` (ctest `slots_self_test`), `self_test_856`:

- `pid_of` on tickets ("<time>-<pid>", Stage 792's "0-" first) and holders;
- an empty ticket and holder of a live process are kept, and a dead process's are taken;
- a `LOCAL=only` waiter whose ticket is deleted from under it puts it back and runs. Before the fix, it waits until
  the test's 40 s timeout.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Written whole; readers spare live writers; a waiter re-queues | done |
| 2 | Self-test, docs | done |
| 3 | Sign-off (the inbox), land PRIORITY=1 | |
