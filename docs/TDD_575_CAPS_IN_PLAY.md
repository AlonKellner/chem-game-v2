# TDD 575: the caps sized in play (Stage 575)

T-FND-6 (`docs/roadmap/PACKS.md` §9), part 3 of 3 (part 1: Stage 552, the activity models; part 2: Stage 574, the rate
laws); R-PACK-3. GAME_SPEC §4.6, §10. **Nothing in the game changes:** every digest, session, record and picture stays as
it is.

**In short:** a table may hold at most 128 dissolved particles and 8 liquids (water's among them); a larger one is
refused as it is made. The arrays the core keeps of a cell's mixtures are compiled at those sizes. The built-in table uses
98 and 6; the general laws (T-GEN) and packs will pass them. Here each array of what a table counts holds as many as the
table has: today's sizes in place, so today's table does exactly what it did, and more where a table has more.

## 1. Scope

**In:**

1. `chem/sized.hpp`: `Sized<T, N>`, N held in place and as many as asked beyond, zeroed unless made `unset` (the arrays
   Stage 64 leaves unset for their cost stay so). `PerParticle<T>` (128 in place) and `PerLiquid<T>` (8 in place).
2. Every array indexed by a table's particle or a table's liquid group: `CellMixtures`, `AffinityProbe`, `excess::Mix`,
   `MixingVolume`, `Expanding`, `ion_terms`, Pitzer's, Born's and the volumes' own, `circuit.cpp`'s, `invariants.cpp`'s,
   the lab's `conditions.cpp`. A particle's index is 16 bits where it was 8 (`present`, `Subset::ions`).
3. `SpeciesTable::make` refuses neither: the two caps' checks go.
4. `chemdata::padded`'s copies may have their own particles and liquids (`own`), to test by.

**Out:**

| What | Why |
|---|---|
| A cell's liquid kinds: NRTL's matrices, the flash, the strata (`Liquids`, `Mix::liquid_*`, the solver's sums) | Indexed by the slots one cell's liquids take, not by the table: a ninth liquid in one cell mixes ideally with the rest, as it did. Open |
| What the table's size costs where a cell holds little of it | Stage 525's (`table_cost`) |

## 2. Tests

- A table four times the size whose copies have their own particles (some 390) and liquids (some 24): a world holding
  the first copy's species goes as on the table, to the bit.
- A copy's salt (its own particles past 128) dissolved in a copy's liquid (past 8): every invariant held, finite.
- `Sized`: in place and beyond, copied and moved, zeroed and unset.

## 3. How "nothing changes" is shown

| Check | Passes when | Found |
|---|---|---|
| `make sessions-check` | every digest the same | |
| Every experiment's strict run on the runners | every digest the same | |
| `chem_tests` under the sanitizers | pass | |
| The instructions a play retires, against main's | within 1 % | |

## 4. Found

## Open

## 5. Phases

| Phase | What | State |
|---|---|---|
| A | Scope | done |
| B | `Sized`; the particles' arrays | |
| C | The liquids' arrays; the refusals gone | |
| D | The padded table's own particles and liquids; the tests | |
| E | §3's checks, documents | |
| F | The user's look | |
