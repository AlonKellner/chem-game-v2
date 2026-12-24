# TDD 1160: an experiment with no tutorial has no free play to list

Build files only: no behaviour of the lab, no test and no record moves.

Stage 1066 lists its free plays (`lab_verify_free.ID`) by reading every experiment's tutorial as the build is configured.
Eleven experiments have `"tutorial": null` (`free_lab`, `layers`, `dew` and others). CMake reads a null as an
empty name with no error, so the loop looked for `data/`, found it, and read it as a file. Linux and macOS give an empty
text for a folder; Windows fails, and the configure with it: main's `smoke / windows` on 208c20929, 2026-12-24 09:42 (run
51557970402), the first since 1066 landed at 04:58. No Windows build could be made of main in between.

Now an experiment whose tutorial or bench has an empty name is passed over, as one whose file does not exist.

## Checks

- The same `lab_verify_free` entries are listed before and after, on this Mac.
- `smoke / windows` on this branch (pushed as `smoke/stage-1160`): it configures, builds and plays.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The empty name passed over | done |
| 2 | Windows' smoke | run on GitHub |
