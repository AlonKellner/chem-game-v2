# TDD 123: The sanitizers run the cheapest entries that run every line (Stage 123)

## The request

The user, 2026-11-30, of main's verification: "Why does it take so long? Can we somehow make it faster without losing
the coverage?" The first cached verification (c5a8b0d, Stage 122) ran the release half's 1,225 entries in 29 min (all
of them: the lab's and the screen's splits and the invariants' change since the last full pass reached every one) and
the sanitizers' 554 in 82 min, beside a branch's `make gates` and another project's work (a load of 35 on 12 cores:
each of its processes had 45 % of a core).

## What the time was

- The sanitizers' half is three to five times the release half (62,000 s of quiet cost against 19,000; `column.2`
  2,854 s against 695 under the day's load). 168 entries over 100 s hold 71 % of it; the 1,709 of 20 s or less, 5 %.
- The cache does not shrink it after an ordinary stage: replayed on the last thirteen stages' changes (by file, as the
  keys are), each reached 450 to 1,100 of the 1,154 mapped entries. A stage touches a file most entries run.
- The longest entries are sequential plays (the demo's session, the tutorial, the screen's demo, an hour of a
  column): their steps follow each other, so `parts` cannot split them.

## The design

- **The cover** (`tools/impact.py`, "the cover"): a sanitizer finds a bad access where the code that makes it runs, and
  a long play runs the same step ten thousand times. So under the sanitizers, main's verification runs, of the entries
  to run, the cheapest (by their measured cost under the sanitizers) that between them run every line and every branch
  taken of the game's code (`native/core`, `game`, `capi`, `datagen`, `hosts/headless`; not the tests' own) that all of
  them run and that no entry passed at its current inputs already ran. Greedy by lines gained a second (lazily: a gain
  only falls), then each chosen dropped, the dearest first, whose every line another chosen runs.
- **The map**: `make impact-map` (the coverage tree) also keeps each entry's lines and branches (llvm-cov's lcov), in
  `cover.json` beside the impact map. A line is known by its text, its neighbours' and which of the same it is in its
  file, not by its number, so a map made at an earlier commit names the same lines after code above them moved.
  An entry the cover map does not hold, or whose test file changed since it was mapped, runs.
- **Where**: `gate_cache.py ctest --cover` (`GATE_ASAN_COVER=1`, the asan gate), set by main's verification; the week's
  uncached run runs every entry under the sanitizers. Those left are not recorded as passed. The release half runs
  every entry as before: its claims are each test's own.
- **The queue**: main's verification takes a ticket in the gates' queue (beside another full gate, each took twice as
  long).
- **Short tests for what only the long plays ran**: a tutorial's wire check and its results (grams, purity, a gas's
  share, crystals: `test_tutorial.cpp`); a hot solid's glow and a balloon's condensed pool (`test_optics.cpp`).
- `GATE_DRY_RUN=1`: gate_cache's ctest prints what it would run and runs nothing.

## Measured

From the coverage tree's per-entry profiles at 827ab3d (1,154 entries; 70,230 lines and branches of the game's code):

| | entries | cost under the sanitizers |
|---|---|---|
| every entry | 1,154 | 42,819 s |
| the cover | 415 | 15,320 s (36 %) |
| the cover, after each of the last 13 stages' changes | 218–415 | 36–38 % of what each reached |
| without entries over 900 s | | 13,410 s, one branch fewer |
| without entries over 600 s | | 11,267 s, 24 lines and 25 branches fewer (controller re-tuning, a syringe's notebook reading, the storage bar) |

A dry run on main's sanitizer tree with a cover map seeded from 827ab3d's profiles: 412 of 1,063 entries, 7,771 s of
their 17,526 s of quiet cost; the longest chosen `ui.9`.

## Open

- The longest chosen still bound the run (`demo_record.1`, `ui.9`, `tutorial.1`, `controller.4`, `ghost.1`,
  `sides.3`: each the only one to run a few dozen lines or branches). Short tests for those, read from the first cover
  map made at a current commit (the seeded one names 827ab3d's lines, before the splits), take them out of it.
- The coverage tree's run of every entry that ran (25 min at c5a8b0d) is a third run of the release half; the release
  half run in the coverage tree instead would give both, if its results match the release build's.

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | main's verification in the gates' queue | done |
| 2 | the cover: each entry's lines in the map, the selection, `--cover` in the verification | done |
| 3 | short tests for what only the long plays ran (two areas) | done |
| 4 | the first verification with the cover, timed (7449df1: 1,486 s; TDD 126); no entry bounds the run after Stage 117, so no more short tests | done (Stage 126) |

## Sign-off

Signed off by the user, 2026-11-30: "Approved, land and proceed".
