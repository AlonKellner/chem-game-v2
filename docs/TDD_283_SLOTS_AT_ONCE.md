# TDD 283: slots told at once (the parallel sessions' dev pains, part 1)

The user (2026-12-07, after the merge train): "please investigate if there are any other dev pains left you could
solve to make the work of parallel agent sessions more efficient and smooth"; approved: this stage and Stage 284 first,
then Stage 282, then 285 and 286.

## 1. What the sessions reported, and the machine's record

Every session that answered (fe, 55, 0a twice, 69, cd) put the same thing first: **a run waits the whole five
minutes for slots, then is refused** (exit 75), and starts again or goes remote.

- fe: `make check TC="roles*,links*"` waited 300 s behind a land (6 slots) and two gates and a train (6 each),
  refused: about 5 min.
- 55: `make check AREA=core` and `make gate`, each 300 s then refused: about 15 min with the remote runs after.
- 0a [8acfa2]: two gates in a row, 300 s each, refused (about 11 min on one commit); the second commit went ungated.
- 0a [67f886]: `make pass-ab` and a gate of documents alone, each 300 s then refused (about 10 min each).
- 69: 10-12 min behind another session's GPU batch with no idea how long it had left.

`tools/slots.py report 24` (2026-12-07 11:15): 28 runs refused, **18 of them after waiting, 90 minutes waited for
nothing**; waits by kind (wait h / run h): build 8.8 / 2.4, gate 4.7 / 6.2, test 1.2 / 7.6.

Why: a run was refused up front only when its own length was known and it was not a build; the wait was estimated
from holders with no estimate of their own as ending in a second (`wait_estimate` took 0 for them), and queued runs
ahead as 60 s. So most runs started waiting on a short estimate and met the rule only at its end.

## 2. The change (`tools/slots.py`, the Makefile, `tools/docs_only.py`)

- **Every run has an estimate** (`with_estimates`): its own (a build's dry run, a test's past runs), else its name's
  past runs, else its kind's usual (`typical`: the median of its kind's last 50); holders and queued runs carry theirs.
- **Told at once**: a run whose wait (and length, but a build's) passes `LOCAL_MOST_S` is refused before it waits,
  naming the holders and their time left (`held_text`: `land 6 (about 40 s left), gate 6 (over its 90 s)`). A wait
  no holder accounts for (inf) is not refused up front.
- **A wait past the rule is kept** while the slots are within `GRACE_S` (60 s), for at most two more minutes: a
  run's five minutes are not thrown away a moment before its turn.
- **A build takes no more slots than it has objects to compile** (one for nothing to compile).
- **Backfill** (`backfills`): a run not at the queue's head takes free slots if its estimate ends before any run
  ahead of it could start (each one's wait for its own slots): it delays none of them.
- **The GPU's lock** says the holder's time left by its past runs; `slots.py status` each holder's.
- **`make gate` with documents alone** since the gate last passed (`docs/`, `CHANGELOG.md`, committed or not;
  `tools/docs_only.py`, ctest `docs_only_self_test`): nothing to gate, no slots. A gate refused for slots says to
  commit and push: CI's commit gate (`stage.yml`) gates the commit.
- `make local-waits` counts refusals at once and after waiting, and the minutes waited for nothing; each run's
  history line keeps its wait's estimate (`wait_est`), to hold the estimates to what came.

## 3. Verification

- `tools/slots.py --self-test` (ctest `slots_self_test`): `typical`, `with_estimates`, `backfills`, `held_text`.
- Backfill with real runs on 4 slots: A holds 2 for 3 s; B needs 4 (waits for A); C needs 2 and takes 1 s by its past
  runs. C started at 1.1 s (at once), B at 3.1 s (when A ended): B not delayed.
- After the land: `make local-waits` a day on, against §1's 18 refusals after waiting (90 min).

## What was done

| phase | what | state |
|---|---|---|
| 1 | estimates for every holder and queued run; refusal at once naming holders; grace | done |
| 2 | a build's slots by its objects; backfill; GPU and status time left | done |
| 3 | `make gate` with documents alone; a refused gate's hint | done |
| 4 | the report's refusals at once and after waiting; docs | done |
