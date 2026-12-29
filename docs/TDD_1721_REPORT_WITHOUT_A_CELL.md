# Stage 1721: a thing with no cell is reported by its id, kind and place (Judge, 2026-12-29, on Stage 1713)

**Why:** `Lab::report` read `snapshot_cell(-1)` for a mark (`Kind::Mark`, `.cell = false`), crashing the developer tools' end-of-play report
(`play.gd`, `screenshot.gd`) on puzzle 2a. Main's own, found by Stage 1713's picture play.

**What changed**
- `lab_report.cpp`: any kind whose `KindDef::cell` is false reports its id, kind, place (and `at` on the bench) and nothing of a cell: general, not for marks alone.
- 1713's review minor: the coat put on alone meets `coat_on` and not `gear_on`, and all three goals of the person are drawn.

**Tests** (`test_puzzle_2a.cpp`): `report()` on `carry_safely` returns, and names `spot_a` as a mark with no contents or temperature; the coat alone.

**Records:** none moved; no behaviour of the bench changes.

passes on base: puzzle 2a: the coat put on alone meets coat_on and not gear_on, and all three goals of the person are drawn (Stage 1721): it closes a test gap in 1713's already-landed code (the review minor), so it holds on main and guards it against a later change.
