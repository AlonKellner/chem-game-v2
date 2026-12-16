# TDD 504: the refractometer reads by its lab's table (Stage 504)

Closes an Open item of `docs/TDD_478_TABLES_IN_PLAY.md`. T-FND-2 (`docs/roadmap/PACKS.md`), R-PACK-2.
**In short:** the refractometer reads a solution's index by the species table of the lab it is in, as everything else
in the lab layer does. On the build's tables it reads what it did.

## 1. What was found

Stages 474 (the refractometer) and 478 (a table's own media) were built side by side. `lab::refraction::index_d` is
given its lab's table, but took each liquid's index and each solute's molar refraction from the build's media, by the
species' place in the table. A species a set adds has nothing at its place there. On a set with glycerol and urea, a
beaker of glycerol read 1.3330 (its index 1.4730: one with no index known falls back on water's), and 0.2 mol of urea
in 100 g of water read 1.3330 too (1.3482 by the set's refraction). Stage 478 let the file through its lint by name
(`PENDING` in `tools/check_game_tables.py`), so that either stage could land first.

## 2. The change

- `native/game/src/refraction.cpp`: the three readings are `table.media()`'s.
- `tools/check_game_tables.py`: `PENDING` is gone. No file of the lab layer but `tables.cpp` names the build's tables
  or its optics by species.

## 3. Tests

`native/tests/game/test_table_set.cpp`, "the refractometer reads a set's own liquid by the set's index and its own
solute by the set's molar refraction": a bench's beaker sampled into the refractometer, on a set read in play. Water
reads 1.3330 to 1.5e-4; the set's glycerol its own index over the air's to 2e-5; the set's urea in water what Lorentz
and Lorenz give of its volume and refraction to 1e-4. The last two failed on the code before. The two species' numbers
are the test's and in no file of `data/`.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 504.1 | The test, failing on main's code | Done |
| 504.2 | The three readings; the lint's exception out | Done |
| 504.3 | The sessions digest for digest here; the commit gate on CI (the machine was held by others) | Done |
| 504.4 | The user's sign-off | Done (2026-12-15) |

## Open

Nothing of its own. TDD 478's other Open items stand.
