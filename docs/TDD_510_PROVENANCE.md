# TDD 510: where every value comes from (Stage 510)

T-FND-3 (`docs/roadmap/PACKS.md` §9) and the checked part of T-LIC-1; R-GEN-2, R-LIC-1. GAME_SPEC §4.1 "Where a value
comes from", §13.7.
**In short:** every number in `data/` has one entry that says what kind of claim it is, where it comes from, under what
terms and whose it is; the game can ask for it. No value moves, so no digest and no record does.

## 1. Why

The general laws (T-GEN) will fill what the data leaves open with estimates. A measured value must outrank an estimate,
and a player must be able to tell them apart, so each value's class has to be known to the game and be right. Before,
`data/sources.json` had three classes, was read whole by one page's own code and by the checker's, and neither asked that
a value have one answer.

## 2. What was found

- **Nine values had two entries**, in six pairs; in two of the pairs one entry said measured and the other design.
- **Stale sources.** Stage 427 gave thirteen ions their volumes at infinite dilution from Krumgalz, Pogorelsky and
  Pitzer 1996; their entries still named OBIGT, a split of the old formula units, and Engineering Toolbox's densities.
  Each of the thirteen was checked against the numbers of `docs/DATA_SOURCES.md` and its entry corrected.
- **Estimates under other names.** Twenty-eight entries have no measurement of their own and say so in their text: a Kopp
  sum, a neighbour's value, a scaled spectrum. They were calibrated (12) or design (16).
- **The trust page dropped a shared bench.** Its reader flattened a pattern's `{a,b,c}` into the path, so an entry that
  names many benches matched the first alone.
- **Terms.** Three entries are under restricted terms and twenty-four under terms nobody has read
  (`docs/DATA_SOURCES.md`, "The terms of the sources").

## 3. The design

- **The file keeps its format** (`chem-sources/1`) and its order; the new fields are spliced into each line, so a branch's
  own entries merge by the driver (`tools/merge_tables.py`). New: the class `estimated` with `method` and `error`;
  `licence`, and `kept` for a restricted one; the head's `licences` (each with a status and its terms) and `methods`.
- **One reader in play** (`native/tables`, `chemdata::Sources`), by the checker's rules for a path and a pattern. The two
  are held to the same entry for every value (ctest `data_sources_twin`), so neither can drift.
- **A pack** is given when a file is read (`read_sources(text, pack)`); the game's own is `official`.
- **Not a table's.** A `TableSet` does not carry its provenance: the build embeds none of it and a set opens no slower. Who
  wants it reads the sources beside the set.
- **Shown:** the trust page's table (the terms; an estimate's method and error; of a long entry the experiment's part
  alone); a supply's readout under "what it is"; `chem_tool tables --provenance`.

**Decided here:** a design needs no licence (it is the game's own). An estimate's error may read "not scored" until
T-GEN-1 scores the methods. The order of the chain over several packs is T-PACK-2's and T-PACK-3's; nothing here
resolves a value.

## 4. Tests

| Test | Holds |
|---|---|
| `data_sources` | every value one entry; classes, methods, errors, terms |
| `data_sources_self_test` | fifteen corruptions, six new: two entries, an estimate with no method or no error, no terms, terms not declared, restricted with no reason |
| `data_sources_twin` | the game's reader finds the checker's entry for every value |
| `chem_tool_provenance` | the tool's table, one substance's values, a name of nothing refused |
| `test_provenance.cpp` (4) | the pattern's rules; every value in play; the trust page's estimate, its own bench, restricted terms; a supply's readout, with and without sources |

## 5. Phases

| Phase | What | State |
|---|---|---|
| 510.1 | The overlaps, the stale sources, the class `estimated`, the terms read and recorded | Done |
| 510.2 | The checker | Done |
| 510.3 | The reader in play, the tool, the trust page, the readout | Done |
| 510.4 | The commit gate; the sessions digest for digest | Done |
| 510.5 | The user's sign-off | Done (2026-12-15) |

## Open

- **510.a (done, Stage 520: all three replaced) The three entries under restricted terms are the user's to decide:** the lamps' and the flames' lines (NIST's
  Atomic Spectra Database) and iodine vapour's spectrum (CC BY-NC-SA 2.5). They can be kept as they are, replaced from a
  source with open terms, or moved to an optional download with a model in their place. Nothing was removed.
- **510.b The licences of the code and of the data are not chosen** (T-LIC-1, the user's).
- **510.c Terms not read:** `tools/check_sources.py --terms` lists them. The CIE observer could be taken from CIE's own
  file (CC BY-SA 4.0) in place of cvrl.org's.
- **510.d One entry for all Pitzer pairs.** `solutions.json/pairs` is keyed by `#`, so a pair that borrows another
  salt's values reads as measured; its text says which do. To be told apart the pairs need names.
- **510.e A colour's source** is on the trust page, not in a supply's readout: a medium that names a table has no number
  under its own name.
