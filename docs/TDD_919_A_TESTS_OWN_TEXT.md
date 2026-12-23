# TDD 919: a test keeps its map while its own text is unchanged

Tooling only: no behaviour of the lab, no limit and no record moves.

A gate skips a test that passed at the same key: what the map says it reaches (its sources, headers, data). The map of an
entry stood only while its whole test file was as it was when mapped. One case added to `test_experiments.cpp` keyed its
62 others by the whole binary, so every change to the game ran them again until the next map.

Main's gates of 2026-12-23 04:27 and 05:16 each ran again 164 and 176 of the tests the one before had run (8,363 and 8,666 s
of CPU); 81 to 83 % of that was entries keyed by the binary.

| Phase | What | Test |
|---|---|---|
| 1 | `cases_of`: a test file as its cases and the rest (headers, helpers); None where it is not of the shape 346 of our 349 have | `test_impact.py` |
| 2 | `case_key_of`: an entry's key by its case's text, the rest of its file, its part, and what the map says that case reaches, found by its text, not its name | `test_impact.py` |
| 3 | Beside the key by reach and the binary's, in the gate's plan and for long entries: a pass at any is a pass | `test_gate_cache.py` |
| 4 | The map holds each entry's `case`; `join` tells it for entries mapped before, where the file is as it was | `test_impact.py` |
| 5 | `test_file_of` by the entry's binary: six files are in both (`test_flames.cpp`, ...), and the lab's entries were filed under the core's, so a change to the lab's file left their map standing | `test_impact.py` |

Why a pass stands: a case whose text, file's headers and helpers are the same runs the same test code; what that code
reaches in the game is in the key by content, as before. Any doubt (a directive in a case, another shape, a helper or a
header line changed) gives no such key.

## What it keeps, measured

75 lands of 2026-12-20 to 23 changed test files. Of the cases in those files 39 % keep their map; without Stage 679, which
added a header to 65 files at once, 736 of 1,182 (62 %). None did before.

Main's gate of 05:16, replayed with the night's whole map: 89 entries (4,252 s) had no key by their file, and 10 of them
(290 s) would have kept one: 679's land was in between. The gain is on the days without such a land.

## Seen

This stage's own gate (run 51265547738, on the map of 02:25, which has no `case` yet): passed; every key as before. The keys
by a case's text begin with the first map joined after the land.
