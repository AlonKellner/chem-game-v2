# TDD 307: small lands gated on this Mac (Stage 307)

The user asked on 2026-12-08 for a stage's whole path, done to landed, to be faster ("Let's try all of those ideas"),
with a rule for this stage: "the host resources are limited, step 307 should be aware of that, and not reach a
situation where the local queue is longer than the time it would take to run in parallel in the CI". The third of
Stages 305-310: a train whose gate is small runs it here, on a tree already built, not on CI.

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. What was found

- **CI's time on a small change is its build and its queue.** Recent full gates (2026-12-08, `preland.yml`): a
  tools-only change 2.8-3.5 min (build 1.4-2.2 min, one shard under a minute); a change to the game's code 17-49 min,
  its build alone 2-16 min (median some 10), its shards 6-32 min, and minutes between jobs waiting for runners. This
  machine's train tree builds the same change warm in about a minute (55 s, the 7cdfc0302 train), and since Stage 305
  a change runs only what it reaches.
- **The train builds its tree here anyway**, for its local tier (Stage 276).

## 2. The design

- **Built first, then estimated.** The train builds its tree (under the slots), then asks what CI's full gate would
  run on it (`gate_cache.py ctest ... --estimate-out`, nothing run: the entries by reach not yet passed, `main_only`'s
  left as on CI with `GATE_LEAVE`): its makespan here on the slots it would take, and its longest shard as CI's plan
  would cut it.
- **Here only where it ends sooner than CI, and within five minutes.** Its finish here: the slots' wait (from what
  holds them, `slots.py`'s estimate) and its makespan. CI's: the runs queued, its build (some 10 min where the
  game's code changed, 2 min where not), its longest shard at CI's pace (three times this machine's, Stage 299's
  measure), a minute for its jobs' start and verdict. Here, if that is sooner and within `LOCAL_MOST_S`.
- **The decision held while waiting.** The run here takes the slots with its estimate and a bound of CI's finish
  (`slots.py run --estimate --most`): a wait that would pass it is refused at once, one that grows past it is given
  up (exit 75), and the train goes to CI as before. So the local queue is never longer than CI's run.
- **The same gate as CI's.** The commit gate's run with no fast-tier limit and no budget (`GATE_FAST_S=0`,
  `GATE_TEST_BUDGET_S=0`): every entry CI's full gate would run, by reach, `main_only`'s left to main's gate, and
  the Godot suite. A pass lands the train with no CI run; main's full gate (`main.yml`) runs after the land, on
  CI, as the backstop.

## 3. Tests

- `tools/test_gate_cache.py`: the estimate: every entry, the makespan not under the longest group, CI's longest
  shard; nothing to run, nothing to wait for.
- `tools/slots.py --self-test`: every slot held: a run whose known wait passes its bound refused at once; a wait of
  unknown length given up past the bound less the run; free slots, it runs; `wait_now`: none when free, a holder's
  time left when held.
- `tools/train.py --self-test`: gated here, its verdict and CI never asked (passed or failed); CI's finish from its
  parts (a cached build or the game's, the queue); here only within LOCAL_MOST_S and before CI's finish.

## 4. Measured

- An estimate on 306's tree (main before 297, 2,038 entries not yet passed): 8,879 s of work, 919 s here on ten
  cores, CI 8 shards: to CI. The estimate itself 30 s.
- The decision on 307's own tree (main at bea65f85c merged, its build warm): 765 entries not yet passed at the commit
  level, 9,911 s of work (the long tier among them: `verify_keys.*` some 900 s each), here 1,703 s on six cores, CI
  about 1,138 s (its longest shard 319 s at three times this machine's pace, a cached build, a minute's start and
  verdict): "ci", over 300 s here; nothing run here.
- The slots now (17:12): a wait of 30 s for six of ten.

## Open

- **CI's finish is a model**, from 2026-12-08's runs (`LAND_CI_BUILD_S` 120, `LAND_CI_BUILD_NATIVE_S` 540,
  `LAND_CI_SLOWDOWN` 3, `LAND_CI_TAIL_S` 60, `LAND_CI_QUEUE_RUN_S` 60 a run queued): each leans to CI's side being
  shorter, so a doubtful train goes to CI. Measured against the trains' own times once some have run.
- **The first train gated here** shows the gain; `LAND_HERE=0` turns it off.
