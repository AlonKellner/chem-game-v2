# TDD 477: a branch's gate when asked, not on every push (Stage 477)

The user, 2026-12-14: "Cut the push gates".

T-DEV. **In short:** no behaviour of the lab changes, and no record does. CI's commit gate on a stage branch
(`stage.yml`) runs when asked (by a land, the conductor, `make play-ready`, `make remote-check`), never on a push. A
push is a backup and costs nothing.

## 1. What was found

From `stage.yml`'s runs, 2026-12-12 16:00 to 2026-12-14 17:46 UTC, with each job's own minutes:

| | Count | Runner-minutes |
|---|---|---|
| Runs (one per push) | 270 | 6,208 (103 h) |
| Gates (a build and shards) | 151 | 6,118 |
| `decide` alone (nothing to gate) | 119 | 90 |
| Cancelled | 29 | |
| Failed | 45 | |

- **57 branches** were gated, 1 to 11 times each (the median 2). The mean gate is 41 runner-minutes; its wall time is
  31 min at the median, 59 at p90 and 86 at the longest.
- **What would be kept by a quiet spell** (a push gated only where no newer push on its branch followed within Q):

  | Q | Runner-minutes kept | Failures still seen |
  |---|---|---|
  | 10 min | 84 % | 38 of 45 |
  | 20 min | 74 % | 34 of 45 |
  | 30 min | 63 % | 28 of 45 |
  | 60 min | 36 % | 16 of 45 |

  Pushes come in bursts of tens of minutes, so a quiet spell saves too little; and GitHub has no wait that does not hold
  a runner (Stage 275 removed a 180-s one for that).
- **Each branch's newest gate alone** was 2,017 runner-minutes, **32 %**. That is the gate that judges what a train
  carries (Stage 447). The rest judged commits that were pushed over.

## 2. The design

- **`stage.yml`** runs on `workflow_dispatch` alone, never on a push. Its `decide` is unchanged (`before` empty: the
  commit's parent is looked at, as for a new branch).
- **`tools/commit_gate.py ask`:**
  - a tip that a gate judges already (its own, or one below it through documents alone: `judged`, Stage 447) asks
    nothing;
  - otherwise the gate is dispatched on the branch (whose pushed head must be the tip) and, when waited for, waited
    on until its run is seen on the tip (180 s at most);
  - `commit_gate.py ask [--no-wait]` asks for this worktree's branch at HEAD.
- **Who asks:**
  - **`make land`:** where no gate judges the queued tip, it asks and says so. The conductor holds the branch while the
    gate runs, as any branch whose gate is under way (Stage 447).
  - **The conductor (`tools/train.py boarding`):** an entry that no gate judges has its gate asked, once a tip, and is
    held for it; an asked gate not seen on its tip in 300 s (`OWN_GATE_ASKED_S`), or an ask refused, boards as before.
  - **`make play-ready`** asks at its end (not waited for): the gate runs beside the user's look, so the land after a
    sign-off finds it passed.
  - **`make remote-check`** (no filter) waits for the gate that judges HEAD, and asks HEAD's where none does (code
    since the newest gated commit included).
- **`LAND_OWN_GATE_WAIT_S`** goes from 45 to 90 minutes: a gate asked at the land runs whole while the branch waits
  (p90 59 min, the longest 86).
- **What the user takes on:** a failing commit is found at the look or the land, not minutes after its push. A land
  whose look ran no `make play-ready` waits for its gate, some 31 minutes at the median; before, it often found the gate
  of an earlier push passed.

## 3. What was checked

- `tools/commit_gate.py --self-test`: a tip judged already asks nothing; a tip not pushed asks nothing; an ask is
  dispatched once and seen running, or said as asked when not seen.
- `tools/train.py --self-test` (`self_test_447`): an entry no gate judges is asked once and held; an ask refused, or
  one not seen in `OWN_GATE_ASKED_S`, boards.
- `tools/remote.py --self-test`: no gate in reach, or code since the newest gated commit: HEAD's gate is asked, then
  waited for; an ask refused says so.
- `tools/land.py self-test`.

## 4. Open

- **477.1 (after the land):** `stage.yml` takes a dispatch only from main's copy of the workflow. Before the land, an
  ask is refused (this stage's own land boards with no gate asked, as when GitHub does not answer). A branch that has
  not merged main since keeps its own copy and runs its gate on every push, as before.
- **477.2 (two days after):** `tools/ci.py usage`: `stage.yml`'s runner-minutes against the 103 h above; how long
  lands were held for an asked gate (the conductor's log, "held for it").

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Measured: pushes, gates, quiet spells | done |
| 2 | `stage.yml` on dispatch; `commit_gate.py ask` | done |
| 3 | The land, the conductor, play-ready and remote-check ask | done |
| 4 | Docs: WORKFLOW, this TDD, CHANGELOG, ARCHITECTURE | done |
| 5 | After the land: 477.1, 477.2 | open |
