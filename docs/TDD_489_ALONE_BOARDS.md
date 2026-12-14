# TDD 489: a branch that rides alone boards at once (Stage 489)

The user, 2026-12-14: "Look for another dev-cycle bottleneck" (after Stage 486 corrected the KPI).

T-DEV. **In short:** no behaviour of the lab changes, and no record does. A queued branch that would ride a train
alone boards at once, with no commit gate asked or waited for. A branch that would share a train still has its gate
asked and waits for it (Stage 447). While a train runs, the gates of the branches queued behind it are asked.

## 1. What was found

- **Stage 477 added delay to the KPI.** The KPI never counted push gates as waste (stage.yml: 0.6 of 131 runner-hours
  in 72 hours), so 477 saved runner-hours outside the KPI. But a land whose tip no gate judged was held for the gate it
  asked: Stage 477's own land queued for 57 minutes (17:54 to 18:51), of a delay of 72. A commit gate's wall time is
  31 min at the median and 59 at p90.
- **Most trains carry one branch.** On a quiet queue, "priority 1: stage-477 first, a train of their own" and "the
  tooling lane: stage-486" are the common case. Such a train's full gate holds all the commit gate would (every entry
  the change reaches, on the branch merged with main). The commit gate it waited for judged only that branch.
- **A gate judges a branch for the others' sake.** Stage 447 kept a branch whose gate failed off a train because it
  failed trains that carried others (each some 105 runner-minutes, the others halved and run again). A branch alone
  risks no one else.

## 2. The design

- **`train.boarding` (one lane's entries):**
  - a branch whose own gate failed: out, as before (Stage 447);
  - **the only entry left:** boards at once, whatever its gate's state (none, asked, running), said once a tip;
  - **two or more:** as Stage 477 left it. A gate running is waited for (90 minutes at most); a tip no gate judges has
    its gate asked and is held; an asked gate not seen in 300 s, or an ask refused, boards.
  - The boarders keep their queue order.
- **`train.ask_waiting`:** while a lane's train runs, each unjudged entry queued in that lane has its gate asked, once
  a tip. The gate runs beside the train, so at its end the branch has a verdict, or rides alone.
- **`make land`** no longer asks. It says which way the branch will go; the conductor knows who else boards.
- **What it costs:** a lone branch that fails fails its train (some 100 runner-minutes) where its commit gate would have
  failed first (some 41), and no one else waits on it. A lone branch that passes saves its commit gate's 41
  runner-minutes and its 31-minute median hold.

## 3. What was checked

- `tools/train.py --self-test` (`self_test_447`):
  - alone: boards, nothing asked;
  - alone beside a failed one: boards, its gate still running;
  - two unjudged, or unjudged beside a running gate: each asked or held;
  - beside one that boards: the unjudged one is asked and held, the other boards;
  - a train under way: the waiting unjudged entries asked once, a red one not;
  - Stage 447's and 477's cases unchanged.
- `tools/land.py self-test`, `tools/commit_gate.py --self-test`.

## 4. Open

- **489.1 (two days after the land):** the KPI's queue part, and how often a branch rode alone with no gate judging
  it ("rides alone" in the conductor's log) and how many of those trains failed.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Found: 477's hold in the KPI's delay | done |
| 2 | `boarding`: alone boards; `ask_waiting` | done |
| 3 | `make land` leaves the ask to the conductor | done |
| 4 | Docs: WORKFLOW, this TDD, CHANGELOG, ARCHITECTURE | done |
| 5 | After the land: 489.1 | open |
