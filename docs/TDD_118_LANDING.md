# TDD 118: Landing a stage in minutes (Stage 118)

## The request

The user (2026-11-29): merging branches into main takes long, with many clashes, and the gates and the merge grow
longer and more involved with every feature; the machine is sometimes more and sometimes less loaded, and the
process should know it and use the machine well. `make run` takes a while and keeps the user waiting when an agent
asks for an interactive test. Then the goal: **landing a feature once it is ready takes under 5 minutes on the
happy path; 5 minutes is the bound for daily work, and less is always better.**

The user's choices:

- goldens: the digest by the species a cell holds (re-recorded once, with approval); after a merge of main,
  re-recorded on their own where every measured result is one side's, else asked;
- test selection by what each entry reaches (a coverage map), trusted by `make gate` and `make gates`; `gates-full`
  and main's verification run everything;
- long tests: shortened where possible, split, tiered, by their real compute (another session makes the lab's
  simulated time cheap, Stages 115 to 117);
- CLAUDE.md a short map, each stage's details in `docs/ARCHITECTURE.md`;
- a land passes the fast tier; the rest is verified on main after, and a failure is **made plain, not reverted**:
  an agent picks it up, fixes it and lands the fix;
- main's verification **ten minutes after the last merge**; a merge while it runs neither stops nor restarts it;
  when it ends, it starts again at once if main has been quiet ten minutes and moved, else ten minutes after the
  last merge; like a nightly, it catches what is subtle at some point, not at once.

## What it was (measured 2026-11-29)

- 45 merges of main into a stage branch in the last 30 stages, 30 to 90 minutes each, two to four a stage. Real
  conflicts in 45: CHANGELOG.md 30, GAME_SPEC.md 21 (its Version line), CLAUDE.md 15 (one line of 16 KB a layer),
  the goldens 16 (every digest moves when a species is added), the data's JSON about 12. The C++ almost never.
- The final `Merge Stage N` never conflicted: main had not moved since the branch merged it.
- A gate's wall time is its longest entry's (`chem_tests.sides.3`: 766 s on a quiet machine, 2,590 s at a load of
  20); the top 50 entries are 60 to 80 % of the 11,000 to 18,000 summed seconds. The result cache is by binary: a game
  change reran about 740 entries, a data edit all 1,173. `make quick` and `make gate` never shared a pass (LAB_SPARSE).
- The queue one at a time: a short run waited out a merge gate (10 to 40 minutes). Load 20 to 29 on 12 cores.
- 48 of 53 worktrees merged already, 89 GB.
- The history's baseline (`tools/gate_report.py backfill`, 487 runs since Nov 19): median wall 145 s at the commit
  level, 569 s at the merge level, up to 2,594 s.

## The design

See `docs/WORKFLOW.md`, "One gate at a time", "Merging main" and "Landing".

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | The gates' history (`tools/gate_report.py`, backfilled), `make quick` at the gate's sampling | done |
| 2 | Merge drivers: CHANGELOG union, the data's JSON by value, goldens marked; `setup_git.sh`; ctest `merge_drivers`, `changelog_form` | done |
| 3 | CLAUDE.md a map, `docs/ARCHITECTURE.md` (the moved text held equal, joined) | done |
| 4 | Counts of tables out of tests (`test_sources.cpp`, `test_lab.cpp`) | done |
| 5 | `make land-check`, `pre-land`, `land` (`tools/land.py`); the fast tier (`GATE_FAST_S`) | done, to be measured on a real land |
| 6 | Main's verification (`tools/verify_main.py`, its rule self-tested, ctest `verify_main_rule`) | done |
| 7 | The queue: only the full gates queue (the commit gate, `quick`, `check` at once, niced; a tail admission was tried first and dropped: it needed every branch to report its progress, and a commit gate still waited 594 s behind a `make quick`); each case's quietest recent run, by its file and title | done |
| 8 | The digest by held species (re-recorded once, the user's approval: every step and every measured result as before, the digests alone moved), results beside each record, the automatic re-record after a merge | done |
| 9 | The impact-keyed cache: the coverage tree, each entry's reached sources and read files, keys by them; ctest `impact_keys` | done; the first map 21 min for 1,154 entries |
| 10 | The long poles shortened and split; the commit tier's budget | to do |
| 11 | `make play-ready`'s stamp (`make run` at once while it holds); `tools/worktrees.py` (47 merged worktrees pruned with the user's yes, 79 GB) | done; one release tree to measure |

## Measured

- The drivers on the last 30 stages' merges (every merge of main into a branch that changed a data table on both
  sides, replayed by `git merge-file` and by the driver): 51 merges, the driver's content the hand resolution's in
  all 51; git's line merge left markers in 16 of them, which the driver merged; where git's merged cleanly (35), the
  driver's text was git's own byte for byte.
- The first merge of main on this stage's branch (Stage 115): CHANGELOG.md by the union, no hand work.
- The impact map (2026-11-29, 1,154 entries mapped): the entries that reach `ui.cpp` 284, `lab.cpp` 448,
  `optics_scene.cpp` 187, `notebook.cpp` 134, `calculator.cpp` 16; the core's sources 560 to 710; the embedded
  tables 862 (every entry's key holds the generated sources, so a table's change reruns all). A median entry
  reaches 17 sources; 356 entries read a bench or a tutorial (`data/benches/lab.json` 97).
- The digest by held species: demo and pressure on the merged code, every command's step and every measured result
  identical (38 and 17 lines), checked before and unchecked after (D1); the digests alone moved (26, 18).
- A commit gate that reran every lab entry (the test files changed): 809 s wall, of which `chem_tests.sides.3`
  alone 802 s: the long pole (phase 10).

## Open

- The impact map cannot narrow a merge where both sides changed the species tables: `builtin_tables.cpp` is reached
  by nearly every simulation entry. The fast tier's cut (10 s) bounds such a land instead.
- The quiet costs were first kept by entry name, seeded from every recent worktree's: an entry's name is its case's
  place in its file, and `chem_tests.sides.3` was a 7 s case in older trees, so the 572 s one ran in the fast tier.
  Kept by case (its file and title, a ctest label) since.
- Editing a shell script while it runs breaks the run (bash reads as it goes): gate2 of this stage failed so.
