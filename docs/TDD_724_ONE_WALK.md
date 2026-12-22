# Stage 724: one full smooth walk a stage, held

Tooling only: no behaviour of the lab and no record moves.

## Why

The user's rule (Stage 678, 2026-12-21): one full SM1 walk a stage, on its final commit; after a narrow fix, walk only
what it reaches. Stage 678 warned of a second full walk and refused nothing. Measured for the inbox (2026-12-22, the
walk-reuse question): 88 walk runs in 34 hours, 132 runner-hours; 18 full walks (about 4.5 runner-hours each) for 41
stages, of which five stages walked fully again (652 three times, 666 and 665 twice), about 23 runner-hours. Reusing a
walk's result by its inputs would have saved 8 % (most stages change code every walk reads); holding the rule saves
about 16 runner-hours a day. The inbox agreed (2026-12-22): drop the reuse, build the guard.

## What

- `smooth_record.full_walk_guard(branch, sha, now, again)`: a stage's first full walk goes and is noted
  (`~/Library/Caches/chem-game-v2/remote/full_walks.json`, as Stage 678's); a second is refused (exit 2) unless
  `--again WHY`, which is noted with it and said. Main's, and any branch not a stage's, go unnoted.
- The refusal names what the stage changed since its last walk that a walk runs (`walk_reach`): the experiments its
  changed files name (`bench/smooth/beer.json`, `data/ksp_...`: walk those, `make smooth-check ID=...`), the code and
  data that name none and may reach any, or that nothing a walk runs changed. Left out as run by no walk: documents,
  tests, tools, `.github/`, Godot's project, the hosts but chem_tool's (`native/hosts/headless/`), and a file as main
  has it (a merge of main's, not the stage's).
- `tools/remote.py cmd` holds a whole walk asked by hand (`smooth {item}` over every experiment smooth_record walks)
  to the same guard (`full_walk_of`, `--again`); a walk smooth_record started itself is not asked twice
  (`SMOOTH_GUARDED`).
- The Makefile: `make smooth-check`, `smooth-record` and `remote` take `AGAIN='why'`.
- With Stage 696's stale-records guard (`make land` refuses records walked before the branch last merged main): its
  advice names the stale experiments alone (a narrow walk, which this guard never holds), and where every experiment
  is stale it gives the whole walk's reason itself (`AGAIN='records walked before main merged (Stage 696)'`), so the two
  never point a session at each other (the inbox's note with request 228).

## Checks

- `smooth_record.py --self-test`: the first walk goes, the second is refused naming the experiment and the code, with
  "no walk is needed" where nothing ran changed; with its reason it goes and the reason is kept; main's goes; old
  walks are dropped after 30 days. `walk_reach` on a made-up diff: files naming experiments, code naming none,
  documents, tests, tools, other hosts, Godot and main's files left out. `walk_args` takes `--again WHY`, refuses it
  empty.
- `remote.py --self-test`: a whole walk asked by hand goes through the guard (with its reason); some experiments,
  another command, or a walk smooth_record guarded already do not.
- By hand: `walk_reach` from main at Stage 709 to stage-718 (chemsim's shell) names `native/CMakeLists.txt` alone.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The guard and `walk_reach`, their self-test | done |
| 2 | `remote.py cmd`'s hold, `--again`, the Makefile; docs | done |
| 3 | Sign-off (the inbox) and land | |
