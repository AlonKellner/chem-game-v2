# TDD 373: short GPU runs before long measurements (Stage 373)

The ask, 2026-12-09: the user's short waits (pictures before a playtest, a look at the screen) sat behind batches of
GPU measurements other sessions ran. Order the GPU's waiters so short runs go first, with no long run starved.

**In short:** tooling only. Every digest, record and session stays as it was. No GPU command, Godot script or anything
the GPU runs changes; only the order in which waiters take the GPU, and the slots `make pictures` asks for.

## 1. What was found

Measured from `~/Library/Caches/chem-game-v2/slots/history.jsonl`, the 48 hours to 2026-12-09 16:30.

**The GPU's lock** (`tools/slots.py gpu`, Stage 224) was one exclusive `flock` on `gpu.lock`. Its waiters blocked in
`flock`, so they were let in in whatever order the OS woke them, not even first come. 417 runs waited 8.7 h for 22.1 h
of running:

| Name (its first word) | Called by | Runs | Waited h | Ran h | Median run s |
|---|---|---|---|---|---|
| `pass-times` | `tools/pass_times.py` (`make pass-times`, `tools/census.py` through it) | 344 | 4.0 | 17.5 | 131 |
| `pass-cost` | Makefile `$(GPU)` | 51 | 3.2 | 2.9 | 255 |
| `compile-cost` | `tools/compile_cost.py` | 12 | 1.2 | 1.0 | 258 |
| `screenshots` | Makefile `$(GPU)` (`gpu-parity` the same target) | 10 | 0.3 | 0.8 | 292 |
| `prism-shots` | Makefile `$(GPU)` | 0 | | | |

86 runs waited over a minute each (`pass-times` 49, `pass-cost` 27, `screenshots` 6, `compile-cost` 4), and every
run that held the GPU was a measurement or `screenshots`.

**`pictures` was not a GPU run.** `make pictures` (in `make native` and `play-ready`) takes six of the CPU's slots
(`slots.py run --kind pictures --slots $(JOBS)`, `LOCAL=gpu`: never refused, so its wait is unbounded). 218 runs waited
2.9 h for 0.6 h of running; **169 of them ran under 2 s** (every picture already in the shared store) **and those
waited 2.2 h** for six slots they barely used. Before it, the `native` build waited 1.1 h (219 runs) and `chem_tool`'s
0.5 h (218). `make run` and `play-ready`'s Godot hold no lock at all (the GPU's lock notes them as "shared").

## 2. Design

### 2.1 The GPU's queue (`tools/slots.py`: `GpuQueue`, `gpu_order`, `gpu_class`)

- A waiter writes a ticket (pid, name, class, asked at, passed over, worktree) to `gpu_queue/` in the slots directory,
  every change under `gpu_queue.lock` (held milliseconds at a time).
- Each poll (`SLOTS_GPU_POLL_S`, 0.5 s), under that lock: the live tickets are put in order (short rank first, then
  the order they asked); the ticket at the head tries `gpu.lock` without waiting. Taken: its ticket goes, and each
  waiter that asked before it is counted as passed over once.
- **The hold is unchanged**: the same exclusive `flock` on `gpu.lock`, held for the whole run and freed by the kernel if
  the run dies. Nothing ever runs beside a measurement, and a running holder is never interrupted.
- A ticket whose pid is dead is dropped by the next one to read the queue.
- One run alone: its ticket is the head, the lock is free, it runs at once (no new wait; no "waiting" line).
- The GPU stays the five-minute rule's exception (it waits as long as it must). The "waiting for the GPU" line keeps
  the holder and its time left by its past runs, and adds the waiter's class and how many are ahead of it.

### 2.2 Classes

In order: `--class short|long` or `SLOTS_GPU_CLASS`; else the name's first word (the Makefile's target, or the tool's
own name): `screenshots`, `gpu-parity`, `prism-shots` are **short** (one look, waited for), `pass-times`, `pass-cost`,
`compile-cost` are **long** (measurements, run in batches); else short when the name's last 20 passed runs' median is
under 120 s (`GPU_SHORT_S`); else long.

By the history rule alone no name now on the GPU would be short (`screenshots`' median is 292 s): the call sites
decide, the history rule only classes a name neither list holds.

### 2.3 Two bounds on how long a long run is passed over

- **By time:** a long ticket that has waited over **900 s (15 min)** (`SLOTS_GPU_STARVE_S`) ranks as short, by the
  time it asked, so no short run that asked after it goes first.
- **By count:** once **3 runs** (`SLOTS_GPU_PASS_MOST`) that asked after it have taken the GPU first, it ranks as short
  the same way: it goes next.

So a long run's extra wait from the priority is at most three short runs, or the one in progress when its 15 minutes
end: three `screenshots` (some 15 min) and 15 minutes are about the same bound. Both bounds, and the exclusive hold kept,
are the requirement of the session that runs most `pass-times` and census batches (FPS), 2026-12-09.

### 2.4 What shows it

- `slots.py status`: the GPU's holder with its class, then its queue in the order it is taken (class, "ranked short"
  when passed over enough, wait, times passed over).
- `slots.py report [HOURS]`: the GPU's rows by class (`gpu short (gpu)`, `gpu long (gpu)`), its hours waited for hours
  run by class ("unclassed": a record from before this stage), and its queue now.
- The log's record is as it was, with `class` and `passed` added.

### 2.5 Pictures from the store on two slots (Makefile `pictures`, `tools/pictures.py --stored`)

`make pictures` asks first on two slots, `--kind pictures --name pictures-stored`: `pictures.py --stored` reads every
bench's keys and, when the store has every picture, assembles the file as before (exit 0); when one is missing it
writes nothing and exits 3. Then, and on any other failure, the whole run follows as before on `$(JOBS)` slots. Two
slots are had at once nearly always (a gate holds six of ten; a one-second run backfills, Stage 283).

## 3. Phases

| Phase | What | State |
|---|---|---|
| 1 | The GPU's queue: tickets, short before long, a dead ticket dropped, the two bounds; class in the log, status, report | done |
| 2 | `make pictures`: the store read on two slots first | done |
| 3 | Docs: this, CHANGELOG, ARCHITECTURE, WORKFLOW | done |
| 4 | The user's sign-off ("Approved, land and proceed", 2026-12-09) | done |

## 4. Tests

`python3 -I tools/slots.py --self-test` (ctest `slots_self_test`), its `gpu_self_test`, about 5 s; real
`slots.py gpu` processes in a temporary slots directory, each asking once the one before is in the queue, the first
holding the GPU until all have asked (no timing race on a loaded runner); every scenario asserts that no two runs'
spans cross:

- (a, b) a long holder; then a long waiter, two short ones: the order holder, short 1, short 2, long; the long one's
  record says `passed: 2`.
- the count bound (`SLOTS_GPU_PASS_MOST=2`): holder, long, three short: holder, short 1, short 2, long, short 3.
- (d) the time bound (`SLOTS_GPU_STARVE_S=0.3`, held 0.4 s past the last asking): holder, long, short; and the pure
  ranks: a long ticket past 900 s or passed over 3 times ranks short.
- (c, e) a dead pid's short ticket asked a minute before: a run alone takes the GPU at once (no "waiting", wait under
  0.5 s) and the ticket is gone.
- the class: given, by the names' table, by the history; `SLOTS_GPU_CLASS`; an unknown class refused (exit 2); the
  report's rows by class; the queue's line for a long ticket ranked short.

Each fails as it should on a mutation: the order first come alone; no count of passes; a dead ticket kept.

`tools/test_pictures.py` (ctest `pictures_store`): `--stored` with every picture stored gives the same file, none
captured; with one missing it exits 3 and writes nothing. Run here against a peer worktree's `chem_tool`.

## 5. Open

- **Mixed versions while branches catch up:** a worktree not yet merged with main runs its own `slots.py`, whose waiter
  blocks in `flock` outside the queue; it is woken the moment the lock is freed, before the queue's head polls, so it
  can go first. Exclusion still holds. `tools/train.py` tells a session to merge main an hour after `tools/slots.py`
  changes there (`SHARED_TOOLS`), so it fades.
- **A stopped head stalls the queue:** a waiter suspended (Ctrl-Z) at the head keeps its live pid and its place;
  before, a suspended `flock` waiter stopped no one. Killing it frees the queue at once.
- **The classes by name** need a line in `GPU_SHORT`/`GPU_LONG` for a new GPU target; one without falls to the history
  rule, then to long.
- **Godot outside the lock** (`make run`, `play-ready`'s game) is still only noted, as before.
- **The measure after:** `slots.py report 48` and `make kpi` a day after the land: the GPU's waits by class, and
  `pictures` and `pictures-stored` waits against the 2.9 h above.
