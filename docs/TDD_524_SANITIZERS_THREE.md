# TDD 524: main's sanitizers never one shard at a time (Stage 524)

Looked for at the user's "Look for another dev-cycle bottleneck". T-DEV; Stage 501's Open 501.2, its first half.
**In short:** no behaviour of the lab changes, and no record does. Main's sanitizers run three shards at a time beside
a land train, where they could be told one and kept it for hours.

## 1. What was found

- **Main's sanitizers of 12-15 12:37 took nine hours** (run 49541709899, on 83396eca6): an hour and a half to build,
  then ten shards of 23 to 72 minutes one after the other, 14:11 to 21:35. All ten at once take 50 to 80 minutes. Its
  failure was told at 21:36, and the next check, asked at 18:34, waited for it until then.
- **Why:** a run's share of the runners (`commit_gate.share_now`) is told once, at its plan, and GitHub holds the run's
  matrix to it to the end. At 14:10:48 a train ran and 13 other jobs: "1 of 10 shards at once". Stage 501's three
  hold only up to 11 running; the land queue was empty from 17:45 on but for two trains, and the run stayed at one.
- **Branch gates and remote runs no longer have this.** Since Stage 501 landed (12-15 11:48), 21 of 40 branch gates
  ran three at once and one ran one; were the share asked again as runners came free, they would save about a minute
  each. Two waves of shards, the share asked again between them, were simulated and not built.
- **The land queue neither.** Since Stages 505 and 506 (12-15 13:31, 14:11) the wait to land fell from about an
  hour (53 to 87 minutes) to half of it: the four stages queued from 16:00 to 18:00 landed 16 to 33 minutes after.

## 2. The design

- `commit_gate.share_now(least=1)`: the least a run is told beside a train. `tools/ci.py parallel_of` asks three for
  the sanitizers' tree (`SANITIZER_YIELD`, until now only their most): three beside a train, every shard without one.
- The runner-minutes are the same: the same shards, in a third of the time. Every other run's share is as it was.

## 3. What was checked

- **Simulated** with Stage 501's simulator on the jobs of 2026-12-13 to 12-15 (407 runs, 3,623 jobs, 20 runners), and
  with the runs off `land/*` half as many again, and doubled. Mean minutes of a run (the longest):

  | Load | Sanitizers at least | Train | Branch gate | Remote run | Main's verification |
  |---|---|---|---|---|---|
  | as it was | one | 25.2 | 33.2 | 35.1 | 177 (548) |
  | as it was | **three** | 25.3 | 33.3 | 34.7 | 130 (262) |
  | as it was | five | 25.3 | 33.9 | 36.3 | 106 (189) |
  | 1.5 times | one | 33.5 | 58.3 | 71.2 | 185 (623) |
  | 1.5 times | **three** | 36.2 | 62.1 | 79.9 | 147 (301) |
  | 1.5 times | five | 38.6 | 65.5 | 86.6 | 116 (207) |
  | doubled | one | 101 | 179 | 301 | 452 (916) |
  | doubled | **three** | 111 | 202 | 335 | 317 (605) |

  Three costs the others nothing at today's load, and the trains 8 to 9 % where the load grows; five costs them more.
- `tools/ci.py`, `tools/commit_gate.py`, `tools/remote.py --self-test`: with the runners full, the sanitizers three, a
  release tree one.
- The scripts and the jobs: `~/Library/Caches/chem-game-v2/wip/stage-524/`.

## Open

- **524.1** After the next sanitizer runs beside a train: their plan's log says 3 of 10, and the run ends within some
  three hours of its build.
- **524.2** Main's verification of an older commit still holds back the check of a fix that landed after it (501.2's
  second half): some three hours at most now, where it was seven and more.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Found: what still holds a run to one shard since Stage 501 | done |
| 2 | The floor simulated, under three loads | done |
| 3 | `share_now`'s `least`, `parallel_of`; self-tests | done |
| 4 | Docs | done |
