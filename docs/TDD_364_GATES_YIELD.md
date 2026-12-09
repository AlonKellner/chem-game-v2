# TDD 364: a branch's commit gate yields to the trains (Stage 364)

The user, 2026-12-09: "What would be the best things to do right now to significantly improve the dev cycle
efficiency?", then "Approved, proceed, go with your recommendations and use your judgement for decisions". This is the
recommendation's second item, measured by Stage 361's KPI (`make kpi`).

**In short:** tooling only. Every digest, record and session stays as it was.

## 1. What was found

- **The trains wait for runners.** Today's trains took 34 to 62 minutes on CI. Of that, 10 to 26 minutes was waiting
  for runners, 15 to 28 minutes building, and about 9 minutes testing (`tools/ci.py`'s `run_cost`, the last twelve
  trains).
  - This is the KPI's "train: CI beyond the floor" (0.32 h a landed stage) and, through the trains' length, most of its
    "queue" (0.55 h).
- **Who held the runners** while the trains' jobs waited (every job since 07:30 UTC on 2026-12-09, 108 runs; each
  other Linux job's overlap with a train job's wait):

  | Workflow | Share of the busy runners |
  |---|---|
  | `stage` (branches' commit gates) | 46 % |
  | `preland` (other trains) | 21 % |
  | `remote` | 19 % |
  | `main` | 11 % |
  | `verify-main` | 3 % |

  - At most 22 Linux jobs ran at once: GitHub's free runners' bound.
  - One commit gate takes up to 12 shards, a build and the Godot job. GitHub has no priority between workflows.
- **Commit gates on a tree already gated** (the commit gates since 12-07 16:27, by their commit, 124 runner-hours):
  - code or data: 62.4 h;
  - main merged into a branch: 27.0 h;
  - documents alone: 14.2 h;
  - tooling and documents: 12.3 h;
  - no change at all (a sign-off): 6.1 h.
  - Stage 275's rule skipped documents alone only over a commit whose gate had *passed* (it fired in 9 of the last 150
    runs). While that gate was still running, or had been cancelled by a newer push, it ran a whole gate. An empty
    commit (no files) ran one always.
- **A train failed on a runner's image.** Train 25616a572's build ran on runner image `ubuntu26-20261129.15.1`, one of
  its shards on `ubuntu26-20261207.23.1` (GitHub rolls a new image out over days). The shard's kit check
  (`CHEM_CI_IMAGE` is in every result's key, Stage 191) refused the build's plan, and the train's gate failed with no
  test failed. The conductor ran the failed jobs again: one more build's wait.

## 2. The design

- **`tools/commit_gate.py`**, run by `stage.yml`'s `decide` job (a sparse checkout of that one file):
  - **main holds the commit already:** no gate, as before;
  - **a tree already gated:** walking back from the push's `before` (a new branch: the commit's parent), up to 8
    commits:
    - if every commit since changed documents alone (or nothing), and that commit's gate passed or still runs, no
      gate;
    - a gate cancelled, or none (a push skipped here), judged nothing, so the one before it is looked at;
    - a gate that failed gates this push;
  - **a train first:** while a train's gate (`preland.yml` on `land/train*`) runs or waits, the gate runs on 4 shards
    at most (`linux-shards`). It does the same work, slower; nobody waits on a branch's commit gate since the train
    is the land's gate (Stage 306);
  - GitHub's API down: gated, as before.
- **Kept, by judgement:** commit gates on every push. Their passed entries are kept in the gate's state, and the
  train's gate starts from them (`GATE_ANY_LEVEL`, Stage 308: "a stage's pushes' commit gates pay its land's gate
  ahead"). Running them only on request might make the trains slower, the opposite of the aim. What they cost the
  trains is cut here instead, and measured.
- **The build's own cache hits:** `gate.yml` zeroes ccache's statistics before the build and prints them after, so
  each run says what its build missed. Main's cache is saved once in four hours (Stage 308), and every gate starts
  from it. Whether the trains' 15 to 28 minute builds are misses since that save is what the next step measures.

- **A shard on another runner image runs as the build's** (`tools/gate_cache.py`'s `run_plan`): where the image is
  the only difference from the plan's kit, it says so and runs, its results keyed by the build's image. The shard
  runs the build's own binaries, so the build's image is what made them; any other difference is refused, as before.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 364.1 | `tools/commit_gate.py`, `stage.yml`'s `decide`; ctest `commit_gate_self_test` | built |
| 364.2 | `gate.yml`: the build's own cache hits | built |
| 364.2b | `gate_cache.py`: a shard on another runner image runs as the build's | built |
| 364.3 | Live: a code push gated (`code or data changed since 7a837ee94`), a sign-off over it skipped | see §4 |
| 364.4 | The user's sign-off ("Approved, proceed, go with your recommendations", 2026-12-09) | done |

## 4. Tests

- ctest `commit_gate_self_test`:
  - a sign-off over a passed gate: none;
  - documents over a running gate: none;
  - documents over a cancelled gate, a passed one before it: none;
  - documents over a failed gate: gated;
  - code: gated;
  - documents, then code before them: gated;
  - code while a train waits: 4 shards;
  - code while a branch's own pre-land runs (no train): 12;
  - a new branch's sign-off: its parent looked at;
  - a commit main holds: none;
  - the API down: gated, 12.
- `tools/test_gate_cache.py`: a shard on another runner image alone runs as the build's; another image and another
  variable: refused.
- Live on this branch (run 48315840165): its first push, code, gated.

- Live (run 48316827343, bf51b78f): the build's own cache: **413 of 413 compiles hit**, none missed. A CI build's
  minutes are not compiler-cache misses: they are the flame fields' solve (447 s of this branch's 7.8-minute build;
  522 s of train 25616a572's 16.4-minute build, 601 s of its Godot job), Stage 354's cache reaching CI only through
  main's compiler cache, saved once in four hours. Stage 365 keeps it on CI by a cache of its own.

## 5. Open

- The KPI before and after, once the trains have run with it.
