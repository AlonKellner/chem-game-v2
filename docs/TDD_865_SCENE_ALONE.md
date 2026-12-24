# TDD 865: an optics-only scene verified by its id

A fix of Stage 772 (found by Pack, through Flow). No behaviour of the lab and no record moves.

`verify` with ids given has looked, since Stage 772, only at those experiments' entries, so that a result is kept while
another experiment changes. It also looked among them alone for the bench its screen opens on. prism and tubes are scenes
of the optics alone, with no bench: `chem_tool verify prism` said "the catalogue names no bench that can be read", and
`make times-record`, which runs each id by itself, failed on both.

| Phase | What | Test |
|---|---|---|
| 1 | None of the entries given has a bench: the whole catalogue's first is opened. One that has reads its own alone, as before | `lab_tests` `test_verify.cpp` (Stage 865) |
