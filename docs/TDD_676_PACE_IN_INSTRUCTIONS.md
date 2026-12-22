# TDD 676: what an experiment costs, held in instructions (Stage 676)

**In short:** Stage 591 (the wall profiles) made 31 of the 72 experiments over a quarter dearer, some near three times,
and landed with no gate saying so. The floor that should have said it was the CPU's: half the record's speed, because a
loaded machine halves it, and the commit gate's budget had left the dearest experiments out. Now an experiment's cost is
the instructions it takes, the same within 0.3 % under any load, held to a quarter over its record, on this Mac, before
`make land` queues a branch that changed the game.

No behaviour of the lab changes, and no record of the lab's.

The inbox (2026-12-21): "the floor in instructions instead of CPU time, so that a gate, and the train too if the runners
can count them, catches a slowdown like 591's at its own land." And: "set each experiment's instruction floor from before
591 (its merge's first parent), or from now where now is cheaper, never from the slowed main ... A miss that gets worse than
its listed ratio still fails. Any left after Wall's fix go to the user, who alone accepts a slower pace."

## 1. What is counted

`chem_tool pace ID` plays an experiment and samples ten lab seconds at 10x's cap and at 100x's. Each sample's
instructions are now counted (`lab/work.hpp`, macOS `proc_pid_rusage`): `work_all`, every sample's; `work_most`, the
dearest one's; `work_at`, its step.

| What | Apart |
|---|---|
| the same build run again, six runs at once | 0.3 % at most (0.6 % once, vapour's dearest sample) |
| the CPU's seconds, the same runs | up to a half |

**GitHub's runners count none.** Probed on 2026-12-21 (run/stage-676/a2909ab76): an AMD EPYC virtual machine,
`perf_event_open` of instructions refused as a user (paranoid 4) and "No such file or directory" as root: the machine
shows no counter. So the floor is this Mac's alone, and the train cannot hold it.

## 2. What is held

- **`data/pace.json`**: each experiment's `work_all` and `work_most` at both caps, and `rules.work_over` 0.25. Where both a
  run and its record have them, they are held in place of the CPU's share of a half (`tools/check_pace.py`, `held`). The
  steps are held as before, and a machine that counts none holds the CPU's share as before.
- **A ceiling only falls.** A record made again keeps the lesser of the old and the new. One over a quarter dearer is
  refused, by `make pace-work` and by the re-records of a land alike, until it is cheaper or the user accepts it
  (`WHY='Stage N: ... (the user, DATE)'`, kept beside the ceiling).
- **A slowdown known** is a second ceiling beside the first (`owed`: who made it, who owes the fix, what it costs now). It
  is said in one line at the gate's end and held within a twentieth of what is listed (`rules.owed_over`). When the
  experiment is back within a quarter, `make pace-work ONLY=...` takes it out. This replaces Stage 668's `CPU_KNOWN`.

## 3. Where

- **At the commit gate**, by each golden record's entry that runs here (it plays its experiment once for both).
- **At `make land`** (`tools/land.py`, `pace_held`): where the branch changed the kernel, the lab, `chem_tool` or the
  data, the 59 experiments of under 30 s each are played side by side (`make pace-hold`: 349 s of CPU, about a minute on
  six free cores; 3 min 18 s on this Mac at its load that evening). A miss queues nothing. A build that held is not held again.
- **Left out:** the eleven of over 30 s (`WORK_LONG`) and the two in parts (alum, solubility). Their own entries hold them where they run on this Mac;
  `make pace-hold ONLY=...` holds one by name.

## 4. The ceilings, and the 31 owed

Every ceiling comes from the build before Stage 591 (a8288399e, the first parent of its merge 7775a8244), or from main's
(a5f4f24c2) where that is the cheaper. **The parts** of alum and solubility come from main's build: their points are main's
state. Whole, main's alum costs 0.93 of what it did and solubility 1.19.

Main's cost over the ceiling, where it is over a quarter. Each was played on Stage 591's own merge too, and the
lands since change none by more than 2 %: they are all Stage 591's. Wall owes the fix.

| Experiment | 10x: all samples | 10x: the dearest | 100x: all samples | 100x: the dearest |
|---|---|---|---|---|
| carbonate | 1.87 | 2.95 | 2.59 | 3.07 |
| hydrate | 1.67 | 2.70 | 2.14 | 2.89 |
| boyle | 1.63 | 2.80 | 1.53 | 2.75 |
| charles | 1.83 | 2.69 | 1.84 | 2.80 |
| mountain | 1.62 | 2.63 | 1.42 | 1.63 |
| specific_heat | 1.46 | 2.16 | 2.34 | 2.63 |
| crystal_violet | 1.24 | 2.27 | 1.41 | 2.54 |
| magnesium_oxide | 1.54 | 2.23 | 1.68 | 2.32 |
| mixtures | 1.36 | 2.06 | 1.25 | 1.22 |
| demo | 1.17 | 1.73 | 1.55 | 2.01 |
| standard | 1.55 | 1.68 | 1.91 | 1.98 |
| manometer | 1.97 | 1.86 | 1.90 | 1.81 |
| boiling | 1.66 | 1.96 | 1.45 | 1.62 |
| solution_heat | 1.63 | 1.77 | 1.79 | 1.90 |
| neutralisation | 1.29 | 1.45 | 1.46 | 1.73 |
| vapour | 1.00 | 1.63 | 1.04 | 1.39 |
| freezing_point | 1.40 | 1.08 | 1.58 | 1.12 |
| iodine_clock | 1.15 | 1.44 | 1.29 | 1.58 |
| activity_series | 1.27 | 1.20 | 1.41 | 1.56 |
| buffer | 1.18 | 1.35 | 1.46 | 1.55 |
| lechatelier | 1.13 | 1.30 | 1.32 | 1.50 |
| rates | 1.40 | 1.47 | 1.49 | 1.34 |
| combustion | 1.11 | 1.42 | 1.14 | 1.45 |
| rate | within | within | 1.16 | 1.37 |
| qualitative | 1.26 | 1.35 | 1.22 | 1.27 |
| fizz | 1.26 | 1.35 | 1.29 | 1.30 |
| seed | 1.13 | 1.34 | within | within |
| standardise | 1.01 | 1.32 | 1.07 | 1.29 |
| ammine | 1.15 | 1.27 | 1.31 | 1.31 |
| separate | within | within | 1.31 | 1.31 |
| quota | within | within | 1.22 | 1.28 |

`yield` (1.25) and `hydrogen_volume` (1.24) are just within. Stage 591 made `calorimeter` cheaper (0.56 to 0.81).

## 5. Beside it: an old answer from the GitHub reader

`make remote-check` and `make land`'s gate were refused for branches pushed minutes before ("origin/stage-665 is at
3cdfd4fa0, not 6cbc0089b: push it, then ask"; Wall's and Artifact's reports). The cause: over 30 questions a minute from this machine,
the shared reader (Stage 626) answered any caller but the conductor from its cache, up to two hours old, a `fresh` read included.

- **A branch's head is asked of git** (`ls-remote`), not of the API. An old head that matched would have started a gate on a
  commit that origin had gone past; it is refused now.
- **A `fresh` read is never answered from the cache**, in a backoff neither. Any other gets an answer ten minutes old at most
  near the limit, and of any age in a backoff.
- **60 questions a minute, not 30.** Of the hour's 5,000, 131 were used when 30 was the limit met.
- **`remote.py wait` asks less often of an older run** (a tenth of its age, one to three minutes): fifteen waits asked
  thirty questions a minute between them.
- **The other places that decide by a commit** were read: the conductor (always asked first: no old answer in the hour's
  log), `land.py` (none), the train's tips (`ls-remote` since Stage 355). `remote.py`, `verify_main.py` and
  `ci.py` had old answers for a run's state: a wait longer, no wrong decision.

**And a gate's pass** is kept for the tree it ran (`gates.sh`): it was written on whatever commit was HEAD when it ended, and
this stage's own commit, made while its gate ran, was called gated without a run.

## 6. Tests

**Stage 591's own merge** (7775a8244), held to these ceilings with no `owed`: 26 of the 59 fail, in 55 s. It would have
been stopped at its own `make land`.


`check_pace.py --self-test` (each rule of §2, with a run that breaks it), `land.py self-test` (held where the branch can
move it, once a build, a miss queues nothing), `commit_gate.py`, `ci.py` and `remote.py --self-test` (§5). The whole of
`make pace-hold` on this branch's build: 59 of 59 held, the owed ones said.

## Phases

| Phase | Status |
|---|---|
| The counter in `chem_tool pace` | done |
| The ceilings, `owed`, `make pace-hold`, `make pace-work` | done |
| Held at `make land` | done |
| Every experiment attributed to its land | done |
| The reader's old answers | done |
