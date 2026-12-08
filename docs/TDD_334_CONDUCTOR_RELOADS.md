# TDD 334: the conductor reloads (Stage 334)

A follow-up to the land-speed track (Stages 305-310), found once they had landed on 2026-12-08; the user's rule:
"resolve issues as new stages with fixes".

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. What was found

- **The conductor is one long process.** `make land` starts it (`train.start_conductor`, from the main checkout's
  tools) where none runs; it then makes and lands trains until the queue is empty. Python loads `train.py` and
  `land.py` once, at its start.
- **A busy queue kept old tools all evening.** The conductor started at 17:12 (pid 3129, for Stage 330's land) still
  ran at 19:45. Meanwhile Stages 307 (gated here where sooner), 308, 309 (stacked trains) and 310 (points on the
  train) landed on main; no train after them ran their changes to the conductor: the train log has no estimate or
  "here" line after 307 landed, and 309 and 310 would have waited for the queue to empty.

## 2. The design

- `tools_print`: the conductor's own modules (`OWN_TOOLS`: `train.py`, `land.py`) by their content in its checkout
  (the main checkout, which each land moves). The rest (`gate_cache.py`, `slots.py`, `ci.py`, `gates.sh`, the
  Makefile) it starts afresh each time already.
- After each train (landed, failed or halved), `conduct` compares them with those it started on (`tools_moved`);
  where one changed, it says so in `train.log`, lets its lock go and starts again (`again`: `os.execv` of the same
  command, so its log, its session and its pid stay).
- A conductor already running before this stage lands keeps its old tools until the queue empties (it has not this
  code): the next one started has it.

## 3. Tests

- `tools/train.py --self-test`: a module's change by content, a module gone; `again`'s command; a conductor whose
  tools changed after a train starts again (once, said) and its lock is free for the new one.

## Open

- A train under way keeps the tools it was made with: a change lands for the train after it.
