# TDD 672: the roadmap held to what has landed (Stage 672)

The user approved it through the inbox on 2026-12-21: every row of `docs/roadmap/ROADMAP.md` §2 and of the track files
marked by the stages that landed, with whose each open one is, before the first year's session (Year1) plans its work.
Documents only: no code, no data, no record.

## What was done

- **Every row says one of:** **Done** (with its stages), **Partly** (with what is left), **Open**, or why it is neither
  (moved, retired, dropped). A row was judged by the stage's TDD and by what is in the tree, not by its title.
- **ROADMAP.md §5** says which session holds which track, and lists every open track no session holds, with what is left
  of each and what it waits on.
- **REQUIREMENTS.md:** the statuses the audit found stale (R-GPU-1, R-GPU-5, R-ED-5, R-ED-8, R-EXP-5, R-TEACH-3, R-SEP-4,
  R-GEN-1, R-BURN-1, R-LIC-1).
- **README.md:** its status table made again from REQUIREMENTS.md; on 2026-12-02's it still said that no knob and no
  part of the community existed.
- **Two things the user decided on 2026-12-21:** radioactivity in general, at a later stage (track T-RAD, requirement
  R-RAD-1: no owner, its scope to be written), and the licences (T-LIC-1, Pack's).

## The count

| File | Rows | Done | Partly | Open | Other |
|---|---|---|---|---|---|
| `ROADMAP.md` §2 | 235 | 113 | 44 | 71 | 7 moved, retired or dropped |
| `EXPERIMENTS_FIRST_YEAR.md` | 74 | 47 | 4 | 22 | 1 out of scope |
| `UPPER_YEARS_ANALYTICAL_PHYSICAL.md` | 29 | 2 | 3 | 24 | — |
| `UPPER_YEARS_ORGANIC_BIO_POLYMER.md` | 19 | 2 | 8 | 8 | 1 deferred |
| `TEACHING.md` §2 | 18 | 2 | 1 | 14 | 1 deferred |

The other track files (`REDESIGN.md`, `GENERAL_LAWS.md`, `PACKS.md`, `BURNERS.md`, `SEPARATION.md`, `SMELL.md`,
`EDITOR.md`, `EXPORTS_AND_REPLAY.md`, `COMMUNITY.md`, `FEATURE_KNOBS.md`, `GPU_QUALITY.md`) repeat §2's rows in their
own detail and were marked the same way.

## Checks

- Every stage number the audit added is in `CHANGELOG.md` or a merge on main, and has its TDD.
- Every table row has its header's number of cells; `git diff --check` is clean.
- Year1 read `EXPERIMENTS_FIRST_YEAR.md`'s rows. Its correction: Hess's law by MgO needs a reaction of MgO with an acid,
  which `data/reactions.json` does not have; the row had said "a bench". README's questions 21, 22, 23 and 28, that
  file's section 5 and its radioactive decay row are left as they are: Year1's Stage 673 marks the answers.

- **Not re-read:** the rows were marked by five audit agents, and not every one was read again. Whoever claims a row
  checks it first (the inbox, request 121).

## Found, not fixed here

- `FEATURE_KNOBS.md`'s codes K7 and H10 each name two things, and `data/knobs.json` has knobs with no row there (V5,
  H10 to H13, M9 to M11, W4, K7).
- `docs/CURRICULUM.md`'s status still says 8 elements (R-DOC-1).

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | The rows of §2 and of the track files held to what landed | done |
| 2 | §5, the requirements, README's table, T-RAD, the licences | done |
| 3 | Year1's reading of the first year's rows (nothing wrong); `make gate SKIP_GODOT=1` ok (202 entries, 122 s) | done |
