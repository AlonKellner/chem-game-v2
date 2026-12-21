# TDD 641: the GPU's queue by expected minutes; a hold past them gives way (Stage 641)

**In short:** the GPU's waiters used to be ranked by a class, short or long (Stage 373). A run was long unless it was a
look (`screenshots`, `gpu-parity`, `prism-shots`) or its past runs' median was under 120 s. So a 3-minute `carry-gpu`
was "long" like a 2-hour study, and waited behind it. Now each run declares its expected minutes, and waiters go
shortest first. A hold that runs past its minutes gives the GPU to whoever waits at its next turn, then takes it back.

No behaviour of the lab changes, and no record does: it is the machine's GPU queue alone (`tools/slots.py`).

The Inbox's ask (question 65, 2026-12-20): "the GPU queue ranks runs by declared length, not class: Artifact's 3-min
carry-gpu was 'long' like a 2 h pass-times and waited behind one; each run declares its expected minutes, and a run
past its declared time yields to a waiting one at its next turn."

## 1. What was measured (the slots history, the last 24 h, 2026-12-20)

| Runs | Class | Minutes (their median) | Waited, in all | Longest wait |
|---|---|---|---|---|
| `pass-times the tree 1` (92) | long | 0.6 | 328 min | 42 min |
| `carry-gpu` (38) | long | 2.2 | 261 min | 50 min |
| `smell-dream` (12) | long | 5.8 | 64 min | 11 min |
| `carry-gpu-record` (4) | long | 2.6 | 41 min | 32 min |
| `smell-learned` (9) | long | 10.2 | 14 min | 4 min |
| `smell-rendered` (2) | long | 14.3 | 3 min | 3 min |

The waits fell on the short runs classed long: the class ranked a 0.6-minute pass and a 14-minute study alike, in the
order they asked.

## 2. What changes (`tools/slots.py gpu`)

- **Its minutes** (`gpu_minutes`): declared by `--minutes M` (`SLOTS_GPU_MINUTES`; `make ... GPU_MINUTES=m`, `make
  gpu-study GPU_MINUTES=m`), else the median of its name's last 20 runs that passed (the worktree in its name aside;
  else those of its first word), else its class's (short 2, long 30). Its ticket and its history line carry them.
- **The order** (`gpu_order`): the shortest first, then by the time they asked. Stage 373's bound is kept: a waiter
  passed over 15 minutes (`SLOTS_GPU_STARVE_S`) or by 3 runs (`SLOTS_GPU_PASS_MOST`) goes first. A short class alone
  no longer ranks first: its minutes do it (a look with no past runs: 2).
- **A hold gives way at its next turn** (`turn`, `held_run`'s `between`): inside a hold every GPU run it makes passes
  straight through (`GPU_HELD`, Stage 448). That pass is its turn. Past its minutes since it last took the GPU, with a
  ticket in the queue, the turn writes `gpu_yield.json` and waits. The holder lets the lock go, asks again (a
  `yielded` ticket, after every waiter that asked before it), and takes the GPU back. It then moves its limit by the
  time without it, counts its minutes again from then, and removes the request; the turn goes on. A turn waits three
  hours at most (`SLOTS_GPU_YIELD_MOST_S`), or until its holder is gone.
- One long run with no turns (a single Godot) cannot give way: its minutes, declared or from its past runs, put it in
  its place in the queue.
- The queue's lines (`slots.py status`) show each waiter's minutes, "ranked first" and "gave way". The history adds
  `minutes`, `gave` (times it gave way) and `gave_s`.

## 3. Verification

| Phase | What | Result |
|---|---|---|
| 1 | `gpu_minutes`: declared, past runs (worktree aside, first word), class | self-test |
| 2 | `gpu_order`: a 3-minute carry before a 2-hour study (both long); one passed over enough first; a yielded hold after those asked before it | self-test |
| 3 | real runs: a hold past its minutes, a waiter: marks H, W, W ends, H's turn, H ends; `gave` 1; no request left | self-test |
| 4 | real runs: within its minutes, its turn goes on at once, W after it; `gave` 0 | self-test |
| 5 | Stage 373's scenarios (a short before a long; the count and time bounds; a dead ticket; a run alone) | self-test, unchanged |
| 6 | `slots.py --self-test` four times in a row | ok |
| 7 | `make gate SKIP_GODOT=1` | ok (149 entries) |
