# TDD 788: a failure on main is told to the lands that reach the entry

Tooling only: no behaviour of the lab and no record moves.

## Why (2026-12-22)

Stage 787 leaves the long entries to main's gate, and one run of it covers several lands. A failure there was told to "one of N
stages landed between" (Stage 628), each of which would look. The impact map (Stage 118) knows what the entry reaches.

| Phase | What | Test |
|---|---|---|
| 1 | `alarms.reached_by`: of the stages landed between, those that changed a source, a file or the test file the entry reaches, or what may reach it unnamed (a header, the build, the data made into tables: `MAY_REACH`), or whose files are not known | `alarms.py --self-test` |
| 2 | The alarm's owners are those alone; the others are named after them | `alarms.py --self-test` |

An entry the map lacks, or one no stage is found to reach, is told to every stage, as before.
