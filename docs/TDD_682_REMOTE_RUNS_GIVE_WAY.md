# TDD 682: remote runs give way to the trains (Stage 682)

**In short:** GitHub gives this repository twenty Linux runners and knows no priority. On 2026-12-21 they were full all
afternoon, sessions' remote runs took the most of them, and four trains stood behind those runs for over an hour. A remote run of
more than one job is now held on this Mac, in turn, while a train is at the runners and remote runs have six jobs
already.

No behaviour of the lab changes, and no record does.

The inbox (2026-12-21): "remote.py holds a run on this Mac while a train waits and remote runs already have 6 runners; a fix
of main's red and one-job checks go past; a newer run of the same branch and command cancels the older; unknown flags
refused, --help answered, the runner-minutes printed before a full walk." And: a held run "says so, with what it waits
for and how many are ahead, and it can't be held forever ...; the session is told when it starts; and the hold survives a session
that ends or a Mac that sleeps, or says plainly that it was lost."

## 1. Before (2026-12-21, 09:00 to 18:00 UTC; `tools/ci.py waits`)

| Whose jobs | Jobs | Wait for a runner: median | 9 of 10 within | The longest | Runner-minutes |
|---|---|---|---|---|---|
| remote runs | 438 | 6.1 min | 83 min | 162 min | 4,334 |
| the trains | 271 | 8.6 min | 46 min | 75 min | 2,420 |
| main's verification | 28 | 5.8 min | 140 min | 199 min | 1,086 |
| branch gates | 206 | 6.0 min | 32 min | 62 min | 886 |

Of 10,800 runner-minutes in those nine hours, some 10,200 were used. From 13:30 to 17:20 they were full (4,593 of 4,608),
and a train's job then waited 17 min at the median. At 17:50 twenty jobs ran, seven of them the four trains', with 23 of the
trains' waiting.

**GitHub cannot order them:** it has no priority, a job starts about when it was asked, and the page calls a run "queued" while
any of its jobs waits. A remote run beside a train already ran three shards at a time (Stage 378), but only where the
train was there when the run was planned, and ten runs of three ask for thirty.

## 2. The hold (`tools/remote_hold.py`)

- **Which:** a remote run of more than one job. One job goes at once (a filter's check, one item, an entry or two).
  `REMOTE_PRIORITY=1` goes past, for a fix of main's red alone.
- **When:** while a train's gate runs or waits (`preland.yml` on `land/train*`) and the jobs of remote runs, running or
  waiting, would pass `REMOTE_MOST` with it: 6, the twenty runners less a train's fourteen. With no train, every
  held run goes. A run larger than six goes where no other remote run is.
- **In turn**, the first asked first, and after three hours (`REMOTE_HOLD_S`) whatever runs. Remote jobs already waited up to 2.7
  hours at the runners, so three is no longer than the worst of before.
- **Where:** a held run is a file (`~/Library/Caches/chem-game-v2/remote/held/`) and its commit a ref of this repository
  (`refs/held/SHA`). One process on the Mac, the keeper, pushes them. It needs neither the session nor the worktree that asked, and any
  `make` starts it again where it is gone (a restart of the Mac).
- **What it says:** `remote.py wait` (and so every tool that waits for its run) says what it waits for, how many are ahead and
  the latest it goes; then that it started. The worktree's next `make` says once that it started, or that it was lost: a
  push that keeps failing for six hours is given up and said. `tools/remote_hold.py list`: all of them.
- **GitHub not answering:** held, and asked again; three hours at most, as any.

## 3. Beside it

- **A newer run of the same command on the same branch** drops the older one where it is held, cancels it where it is on the
  runners, and says so (`replace_older`; the command, its items and its options, not its number of shards). `REMOTE_KEEP=1` keeps
  both: one command on two trees, to compare them.
- **What a run costs, before it starts:** by the last run of its command (its runner-minutes kept when it is waited for).
  `smooth_record.py walk` says its own from the record: every experiment, about 464 runner-minutes, 23 minutes of all
  twenty runners.
- **An argument a tool does not know is refused** and `--help` answered, with nothing run: `smooth_record.py walk` (its
  `walk --help` walked every experiment on 2026-12-21), `shares.py` (`record --help` would have measured every one),
  `flame_study.py run`, `remote.py`. The others that start remote runs refuse already (`converge_survey.py`,
  `flame_fields.py`) or run only what is named (`approvals.py bisect`).
- **A land's hold of the instructions waits for this Mac's slots** (`tools/land.py` `pace_held`). This stage's own land was
  refused as "an experiment costs over a quarter more than its record" on 2026-12-21: the Mac was busy, `slots.py` refused a
  wait of 12 min, and Stage 676's hold read any failure as a slowdown. It now waits (`LOCAL=only`: a land is in the
  background as it is), and its message says that the hold did not pass and points to its lines.
- **`ci.py waits SINCE [UNTIL]`**: §1's table for any hours.

## 4. Tried

On the real queue (four trains, 26 jobs of remote runs): a run of two jobs was held with its reason; the same command again
dropped it and took its place; the keeper killed, the worktree's next `make` started another.

## 5. After

To be measured a day after the land, on a working day's same hours, and brought to the inbox with the cap if six looks
wrong: a session's branch holds its runs only once it has merged main.

**The costs have a file of their own** (`remote/costs.jsonl`; Smooth's report, 2026-12-21). A finished run's cost was first
written among the runs (`remote/runs.jsonl`), as a line without a `ref`. That log is every worktree's, and main's copy of
`remote.py` takes each line for a run: one such line, and `remote.py wait REF` failed with `KeyError: 'ref'` for any older run.
The line was blanked in its place.

## Phases

| Phase | Status |
|---|---|
| The hold, the keeper, what they say | done |
| The older run replaced, costs said, unknown flags refused | done |
| The day before measured | done |
| The day after measured, the cap judged | after the land |
