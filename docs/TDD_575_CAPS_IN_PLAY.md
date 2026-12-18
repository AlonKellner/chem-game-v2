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

- A table four times the size whose copies have their own particles (392) and liquid groups (21): a world holding
  the first copy's species goes as on the table, to the bit.
- A copy's salt (its own particles past 128) dissolved in a copy's liquid (past 8): every invariant held, finite.
- `Sized`: in place and beyond, copied and moved, zeroed and unset.

## 3. How "nothing changes" is shown

| Check | Passes when | Found |
|---|---|---|
| `make sessions-check` | every digest the same | the same, digest for digest (ec90856cc) |
| Every experiment's strict run on the runners | every digest the same | the same, digest for digest, all 90 with a tutorial; the 12 without open (df7ff6f10, before main's merge; runs 50367246259, 50378081331) |
| `chem_tests` under the sanitizers | pass | 761 entries pass on Linux (ebd813e6f, run 50372622777; `Sized`'s bounds checked there). Its first run found the asserts' build compares a cell's kept particles with `==`: `Sized` compares as a `std::array` did |
| CI's commit gate, on the merge with main | pass | passed (ebd813e6f, run 50372668653) |
| The instructions a play retires, against main's (`chem_tool pace ID --no-samples`, main's build at 466ede7da) | within 1 % | ten of twelve; the iodine clock +1.15 %, the emulsion +1.89 % (§4); every play's state, steps and ticks the same |

## 4. Found

**What a sized array costs.** The first build cost 1.1 to 1.7 % more instructions on every play measured. Bisected, by
`standard` and `yield` against main's build (each figure ±0.1 % run to run):

| Variant | `standard` | `yield` |
|---|---|---|
| `Sized` as first written | +1.3 to 1.7 % | +1.6 to 1.7 % |
| a plain `std::array` behind the same names (no heap; the other edits alone) | +0.23 % | +0.34 % |
| the array with `Sized`'s heap holder (its construction, copy, destruction and size), no pointer, a fixed length | +0.19 % | +0.23 % |
| the array reached through a pointer, a fixed length | +0.56 % | +0.52 % |
| `excess::Mix` alone a plain array | +1.14 % | +1.41 % |
| and the liquids' arrays too | +0.60 % | +0.96 % |
| `[[gnu::const]]` on `chem::exp`, `log`, `pow` (the pointer read again after a call) | no change | no change |
| Pitzer's pass on the stack where the particles fit | +1.9 % (worse) | |
| the heap's paths out of line, cold; loops over liquid groups of a fixed length where in place (`each`) | +1.3 to 1.5 % | +1.6 % |
| **and `noexcept` on `Sized` (no paths to unwind in its callers), `Mix`'s constructors inline again** | **+0.48 %** | **+0.64 %** |
| each access choosing in place or heap, no pointer kept | +8.2 % (worse) | +8.6 % |

Most of the cost was the unwinding paths: a constructor that builds four arrays able to allocate must destroy those built
when a later one throws, and `Mix`'s constructors grew too large to inline. A heap that cannot hold a table's particles
ends the program anyway, so `Sized` is `noexcept` throughout. What is left is the pointer (some 0.3 %) and the other
edits (0.2 to 0.3 %).

By play (`chem_tool pace`, main's build at 466ede7da; every state, step and tick the same):

| Play | Instructions |
|---|---|
| demo | +0.48 % |
| standard | +0.54 % |
| rate | +0.32 % |
| iodine_clock | +1.15 % |
| crystal_violet | +0.77 % |
| combustion | +0.93 % |
| yield | +0.71 % |
| ammine | +0.87 % |
| heating_curve | +0.59 % |
| precipitate | +0.50 % |
| emulsion | +1.89 % |
| oil_and_water | +0.32 % |

The emulsion's is the liquids' arrays: with them a plain array it is main's (−0.04 %). The iodine clock's is the particles'.
The pace gate holds a play's CPU to half its record's, so neither moves a gate.

**A larger table.** `padded(table, reactions, 4, why, Copies::Own)`: 392 particles and 21 liquid groups. The first copy's
species do what they do on the table, to the bit; the last copy's copper sulfate dissolves in its own water and ethanol
(its copper ion's particle past the 128th, its ethanol past the eighth liquid group), every invariant held each of 100
steps (`native/tests/game/test_padded.cpp`).

## Open

- **The emulsion's 1.9 % and the iodine clock's 1.15 %.** A cell's liquid groups are read through a pointer where they were
  at a place in the frame. A representation by the table (one type for tables that fit, another past) would take it back;
  measured, not built.
- **A cell's ninth kind of liquid** mixes ideally with the eight in its excess (NRTL) and strata, as before: those arrays
  are by the kinds one cell holds, not by the table.

## 5. Phases

| Phase | What | State |
|---|---|---|
| A | Scope | done |
| B | `Sized`; the particles' arrays | done |
| C | The liquids' arrays; the refusals gone | done |
| D | The padded table's own particles and liquids; the tests | done |
| E | §3's checks, the cost (§4), documents | done |
| F | The user's look | signed off 2026-12-18, the iodine clock's and the emulsion's cost accepted |
