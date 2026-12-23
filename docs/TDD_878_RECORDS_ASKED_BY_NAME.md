# TDD 878: records asked of a name the catalogue does not have

Tooling only: no behaviour of the lab and no record moves.

`records_fan.py record --ids NAME` (the Mac's `make verify-record ID=NAME`) kept the names the catalogue has and passed over
the rest: a mistyped name alone ran nothing and exited 0, as if its record were made. Read on the way to another fault: on
2026-12-23 Sep's `make records` failed on prism and tubes, scenes of optics alone. That one is `chem_tool verify`'s, and
Stage 865 fixes it; both scenes stay among the records' experiments (they have times of their own).

| Phase | What | Test |
|---|---|---|
| 1 | `ids_asked`: a name not in the catalogue is refused by name, alone or beside good ones, for `record`, `times` and `remote` | records_fan's self-test |
