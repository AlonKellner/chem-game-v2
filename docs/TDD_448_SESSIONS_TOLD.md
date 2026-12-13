# TDD 448: what sessions tell each other without a message (Stage 448)

The user, 2026-12-13, on the dev cycle's pains ("Go ahead with 1, 3 and 4"). Item 3 is a GPU hold for a study of many
runs. Item 4 is stage numbers from one registry, with each land's notice in a feed that every make reads.

T-DEV. **In short:** no behaviour of the lab changes.
- A study of many GPU runs holds the GPU once. It has a hard limit, renewable, and an optional quiet start.
- One line says who holds the GPU.
- A stage number is claimed from one file that every worktree shares.
- Each land is written down by the train, and each worktree's next make prints it once.

## 1. What was found

- **Stage numbers by message.** Sessions claimed their numbers by messaging each other, and on 2026-12-13 one claimed
  445 although a peer's worktree already held a `stage-445` branch. Its branch, worktree and TDD were made again as
  446, and every peer had to be told of the correction.
- **Lands by message.** Each land was told to every peer by a message of its own: five to ten messages a stage, each
  read in another session's context. The useful part of each was short: what landed, and what a branch must do after
  merging main (`make budgets` after a shader change; take main's record files whole where they conflict).
- **Studies of many GPU runs** (a census, an A/B turn about, `pass-times` with `TURNS=`) take the GPU's lock once a
  run. Between two runs another session's run can take the GPU, and the study's turns then read different machines.
  The session that ran the census (FPS) asked for five things:
  1. a hold that ends when its holder dies;
  2. a hard limit (two hours) that the holder can renew;
  3. one line saying who holds the GPU;
  4. `make run` is never blocked, but the holder can ask whether a foreign Godot is running;
  5. a quiet start of some 90 s, headless Godots counted (a train's Godot suite is in no queue).
- **Past GPU runs** (`slots` history, 1,107 runs): the longest took 95 minutes (an xctrace), the next ones 15. A
  two-hour default limit ends none of them.

## 2. The design

### The GPU hold (`tools/slots.py`)

- **`slots.py gpu --most S`**: the run's hard limit. The default is `SLOTS_GPU_MOST_S`, two hours. The holder file
  (`gpu.json`) says `until`. Past it the run is ended (SIGTERM, then SIGKILL 30 s later), and its exit is 128 plus the
  signal.
- **Inside a hold**, `GPU_HELD=1` and `GPU_HOLDER` (the holder file) are set. Every `slots.py gpu` inside it (the
  Makefile's GPU targets) runs at once without the lock, so a script of many runs holds the GPU once for them all.
- **`slots.py renew [--for S]`**, run from inside a hold, sets its limit S seconds from now (its `--most` again).
- **`--quiet S`**: once it holds the GPU, the run waits until no Godot outside it (headless ones too) has run for S
  seconds, ten minutes at most (`SLOTS_GPU_QUIET_MOST_S`). Past that it starts all the same and says which were
  running.
- **`slots.py holder [--json]`**: one line, either "free" or the holder's name, worktree, pid, since and until. A
  holder whose pid is gone reads as free.
- **`slots.py foreign [--windows]`**: exit 0, with their lines, where a Godot outside the holder runs; exit 1 where
  none does. `make run` never waits for the GPU. A study asks this and decides for itself.
- **`make gpu-study RUN='...' NAME= MOST=7200 QUIET=90`**: `slots.py gpu --class long` around a shell command.
- **A hold still ends when its holder dies:** the lock is a flock, and a holder file whose pid is gone is not a holder.

### Claims and news (`tools/peers.py`)

Its files are shared by every worktree, under one lock, in `~/Library/Caches/chem-game-v2/peers/`.
- **`make claim TOPIC='...'`** (or `N=` for a number asked): the next free number, written to `claims.json`. A number is
  taken by any of these:
  - a claim;
  - a branch `stage-N`, local or origin's;
  - a worktree `stage-N`;
  - "Stage N" in main's history;
  - a `docs/TDD_N_*.md` on main.
  The next free number is one past the most taken. `make claims` lists the last 14 days' claims, each landed or open,
  and the next free number.
- **The news.** At a land, the train (`settle`, on main) writes one line to `news.jsonl`:
  - the stages;
  - main's commit;
  - each stage's merge subject;
  - what a branch must do after merging main, read from the files the land changed:
    - the shader's source: `make budgets`;
    - `bench/`, `data/times.json` or `data/shares.json`: take main's record files whole;
    - `tools/`, the Makefile, `gates.sh` or `.github/`: merge main soon.
- **The banner.** Every make in a worktree (`train.py banner`, with no branch given) prints the lands since that
  worktree's last make, once each, at most five (the rest: `make news`). A worktree's first make only marks the time.
  `make news HOURS=` lists them.

### What it replaces

- A peer is still messaged when a stage asks it something. Neither a number claimed nor a land needs a message.

## 3. What was measured

- **The hold, end to end:**
  - a `slots.py gpu --most 4` around a script that calls `slots.py gpu` again;
  - the inner call ran at once, inside the hold;
  - the run ended at its four-second limit, with exit 143.
- **`peers.py claims` on the repository now:** the next free number is 449. 447 and 448 are held by their branches,
  and an asked 447 is refused, naming `branch stage-447`.

## 4. Tests

- **`slots_self_test`'s `hold_self_test`:**
  - `held_run` ends a run past its limit (terminated at its `until`), and leaves one that ends within it;
  - `renew` from inside a hold moves the holder's `until`;
  - `quiet_start` waits for a quiet stretch, and gives up at its most with what was last seen;
  - `holder_line` gives "free" for no holder or a dead pid;
  - `is_godot` counts headless only when asked.
- **`peers_self_test`** (a new ctest entry; `PEERS_DIR` a scratch directory):
  - `next_free`, an asked number taken or free;
  - `claim` under the lock, twice in a row giving two numbers;
  - the hints from changed files;
  - `told`, and `news_of` reading it;
  - the banner silent at a worktree's first make, then each land said once, at most five;
  - on a checkout with main (not on CI's shards), `taken_in_repo` holds a landed stage.
- **`train_self_test`:** as before. The hooks call `peers` only on main, and a failure there never fails a land.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 448.1 | The GPU hold: `--most`, `renew`, `--quiet`, `holder`, `foreign`, `GPU_HELD`; `make gpu-study` | built |
| 448.2 | `tools/peers.py`: claims, news, the banner; the train's hooks; `make claim`, `claims`, `news` | built |
| 448.3 | The user's look | signed off (2026-12-13) |

## 6. Open

- **Claims made before this stage** are not in the file. Until those stages land, a number held only by a message
  shows nowhere. Their branches count once they exist.
- **The news begins at this stage's land.** The lands before it are only in `make land-status` and git's history.
- **The quiet start counts Godot processes, not the GPU's load.** A GPU used by another program (a browser's video)
  is not seen.
