# TDD 131: Main's verification says its verdict before it maps (Stage 131)

## The request

The user, 2026-12-01, after Stage 129: "Shorten the verification" (the last had taken 52 minutes, then 60 at
f044acf: the sanitizers, the release half beside them, and the map of what each entry reaches made again after).

## What was measured

- **The verification is bound by the machine's work, not by one entry.** The last eight full runs (gate history):
  nearly every land reruns nearly every entry (12-01 10:00: 1,334 run, none cached), since a land touches what all
  reach (the tables, doctest, a shared test header); the sanitizers' entries summed 16,000 to 28,000 s, the release
  half's 13,000 to 20,000, on 12 cores under the other sessions' load of 9 to 45. No single entry bounds the wall.
- **The map came before the verdict**: `status.json` was written after `make impact-map`, 923 s of a6a1663's 3,148:
  a failure was said a quarter of an hour late, though the map is only the next verification's.
- **Mapping at every third sample** (`LAB_SPARSE=3`, the commit gate's) **was measured and not adopted.** The 66 entries
  that sample sparsely (kept, truth3d, next_body, layers, optics), mapped both ways in a coverage tree of their own:
  591 s against 221 s; the files and data each reaches the same for all 66, but the lines and branches the same for
  40 only (up to 241 of 15,752 items fewer: next_body, optics, truth3d). The sanitizers' cover is chosen from those
  items, so it would have weakened; the costliest mapped entries (the long plays: experiments, column, ghost, bent,
  controller) do not sample at all. (A few items appeared only in the sparse run: the lines a test reaches are not
  quite the same from run to run.)
- **The release half in the coverage tree** (TDD 123's idea) is not taken: the coverage tree ran its costliest entries
  at 2.3 to 17 times the release tree's median (column.2 985 s against 371, ghost.1 611 against 264, experiments.21
  391 against 23; each under the load it ran at), so it would lengthen the release half by more than the map it
  saves, and the long tier would no longer run in the build that ships.

## The design

`verify()` (`tools/verify_main.py`) writes the verdict (`status.json`, the notification on a failure) as soon as the
gates end, then maps; the map's seconds are added to the status after (`map_s`), and `running.json` names the phase
(`verify_main.py status`: `mapping what each entry reaches at ...`). The daemon still waits for the map before the
next verification (the next one's keys are read from it).

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | the verification's work, from the gate history | done |
| 2 | the verdict before the map | done |
| 3 | mapping at every third sample measured: not adopted | done |
| 4 | signed off by the user, 2026-12-01: "Approved, land and proceeed" | done |
