# TDD 1498: a slot of state beside a species (Stage 1498)

T-CORE-2's open rest (`docs/roadmap/REDESIGN.md` §4 lane B, T-CORE-2; `docs/roadmap/ROADMAP.md` T-CORE-2, T-ORG-7,
T-FND-5). GAME_SPEC §4.2, §4.3, §18. A design stage, written 2026-12-25 for building next: this document and the failing
tests in `native/tests/test_species_slot.cpp` (15 cases, guarded off until the API exists, §6). No code changes yet.

## 1. What is still open in T-CORE-2

T-CORE-2's row (REDESIGN §4): "Running sums for conservation; a trace of the cells a step touched; each cell's list of
the species it has and its sums by phase, kept by all three primitives; the species' hot columns apart; **a slot of state
beside each species, as `particles` is (a polymer's moments later)**; J3's and J4's replays ...". It records "Partly:
Stage 168, Stage 525; left: the checks' running sums, a slot of state beside a species". ROADMAP's row 237 says the same.

- **Stage 168** (`docs/TDD_168_STEP_COST.md` §3) keeps what a cell holds by its matter revision (`Simulation::present`),
  walks the guide over what is held, and makes the heat network's elimination sparse.
- **Stage 525** (`docs/TDD_525_COST_BY_WHAT_IS_HELD.md` §3, T-FND-5) stores what a cell holds (`SparseCounts`), looks up
  reactions by species and keeps a step's extents by what ran.

Two things are left:
1. **A slot of state beside a species.** This stage builds it. T-ORG-7 waits on it (ROADMAP row 502: "T-CORE-2 (the
   moments' slot of state)"), and so does ROADMAP row 640.
2. **The checks' running sums** (C1 to C4 kept as sums the primitives update, so a checked step stops re-summing every
   cell). This stage does not build them. They stay T-CORE-2's last open part, and the row should be left saying so.

The precedent is `CellState::particles` (`native/core/include/chem/world.hpp:96`): one whole number per species, beside
its amount. Transfer moves it in proportion (`native/core/src/world.cpp:1789-1798`), it follows the amount at nought
(`tend_particles`, `world.cpp:1524`), and it is saved and digested (`native/game/src/state_tables.cpp:980`). Particles do
not fit this job, for two reasons. There is exactly one of them, and they change outside the primitives (`set_particles`,
`world.cpp:742`; nucleation in `sim.cpp:1221`). A slot is general: up to three numbers per species, declared by the
species, and changed only through the primitives.

## 2. The design

### 2.1 What a slot is

A species may declare up to `SLOT_MOST` (3) **extensive** numbers that ride with its amount. Extensive means a sum over
whatever the amount is made of. For T-ORG-7's polymer, the species' amount is its repeat units (μ1), so its atoms are one
unit's and C1, C2 and C4 read it unchanged. Its slot is μ0 (its chains) and μ2 (the sum of its chains' squared lengths).
Because the numbers are extensive:
- **mixing is addition**: two portions mixed hold the sum of their slots;
- **a share of a portion holds the same share of its slot**: what transfer moves is amount-weighted, so the per-amount
  value (μ0/μ1, μ2/μ1) of what moved is the giver's.

So a slot needs no mixing rule of its own. Nothing in it names a species or a polymer. A crystal size distribution's
moments, an isotope's label fraction, or a colloid's mean size could each use it in the same way.

The user's rule, cells with few-parameter profiles (REDESIGN §3 "Cells and profiles: one model, everywhere"):
- **profile family**: a species' distribution inside a cell, given by its first moments;
- **parameters**: at most 3 per species, and none on a species that declares no slot;
- **split and merge tests**: none of its own, because a slot never splits a cell. It is carried by the cell's existing
  splits and merges, which go through transfer.

### 2.2 Data layout

`native/core/include/chem/species.hpp`:
```cpp
inline constexpr size_t SLOT_MOST = 3;
// (Stage 1498, GAME_SPEC §4.1) one number a species carries beside its amount: extensive, a sum over what its amount is
// made of; its bounds and what appears with no rule each per quantum of the amount
struct SlotDef {
	std::string_view id;  // "chains"
	int8_t order = -1;    // the moment of the species' distribution it is (the amount the first); -1: none
	double born = 0.0;    // per quantum of amount: what an amount made where there was none carries
	double least = 0.0, most = 1e300; // per quantum of amount
};
// SpeciesDef, at its end (so every positional initialiser stands):
std::array<SlotDef, SLOT_MOST> slot{};
uint8_t slots = 0;
// SpeciesTable: whether any species has a slot (kept by make)
bool slotted() const;
```
`SpeciesTable::make` refuses each of these: a slot on a wall species; more than `SLOT_MOST` entries; an entry with no id;
`least > most`; `born` outside `[least, most]`; two entries of one order; an order of 1 (that order is the amount itself).

`native/core/include/chem/world.hpp`:
```cpp
struct Slot { int32_t species = -1; std::array<int64_t, SLOT_MOST> value{}; bool operator==(const Slot &) const = default; };
// CellState, after grades: by species ascending, one row exactly where a slotted species is held (SL1)
std::vector<Slot> slots = {};
struct SlotAmount { SpeciesId species; std::array<int64_t, SLOT_MOST> value{}; bool operator==(const SlotAmount &) const = default; };
// LedgerEntry: Transfer, what the slot carried from -> to; Transform, its change; Conduct, Resize: none
std::vector<SlotAmount> slot = {};
const Slot *slot_of(const CellState &cell, SpeciesId species); // nullptr: none
// World
std::array<int64_t, SLOT_MOST> slot(CellId cell, SpeciesId species) const; // nought where none
Builder &set_slot(CellId cell, SpeciesId species, std::array<int64_t, SLOT_MOST> value);
Refusal transform(CellId cell, const Reaction &reaction, int64_t extent, std::span<const SlotAmount> slot = {});
Refusal settle(CellId cell, std::span<const SpeciesAmount> delta, std::span<const SlotAmount> slot = {});
```
Each slot value is a whole number (int64) in the amount's quantum times the entry's own unit: μ0 in 1e-12 mol of chains,
μ2 in 1e-12 mol·unit². The stored values follow the code style for conserved quantities, because transfer conserves them
exactly and every machine makes the same bits. They are not conserved by reactions, which is why they are a slot and not
an amount.

A sorted vector, not a `SparseCounts`. A cell holds few slotted species, so the vector is empty everywhere else. This is
the form `grades` already takes (`world.hpp:99`). An empty vector is copied and compared at the cost `grades` already
pays.

### 2.3 The primitives

Rounding is the particles' rounding (`world.cpp:1792`), toward nought in float64, with no fused multiply-add
(`native/cmake/fp.cmake`):

    share(v, m, A) = m == A ? v : int64(double(v) * (double(m) / double(A)))

- **transfer** (`world.cpp:1698`). It runs after `neutral_part` has fixed what moves. For each moved species with a
  slotted row in the giver:
  - `go_k = share(v_k, m, A_giver)`;
  - the giver loses `go`, the receiver gains it (a new row if it had none), and the giver's row goes when its amount
    reaches nought;
  - the ledger entry's `slot` gets `{species, go}`.
  Validated before anything changes: the receiver's sums must not overflow (`Refusal::Overflow`). A row for an
  unslotted species is never made. Energy alone moves no slot.
- **transform** (`world.cpp:1811`) and **settle** (`world.cpp:1853`). Each slotted species whose amount changes by `d`
  from `A` gets one of two rules:
  - **the change given**: if the call names the species in `slot`, its values are added;
  - **the carried rule** otherwise:
    - `A + d == 0`: the row goes;
    - `A == 0`: the row is `int64(born_k * d)`;
    - otherwise `v_k += share(v_k, d, A)` (with `d` signed). What a reaction makes or takes is like what is there.
  Refused with the state untouched (L0) in four cases:
  - a change named for a species the reaction does not name (settle: one not in `delta`), or one with no slot
    (`Refusal::BadValue`);
  - a result outside `[least·A' − 1, most·A' + 1]` quanta (`BadValue`);
  - a non-zero result where `A' == 0` (`BadValue`);
  - an overflow (`Overflow`).
  The ledger entry's `slot` holds the change applied, whichever rule made it.
  A **reaction's own slot law** decides what the polymer laws give: step growth, where joining two chains makes μ0 fall
  by one per bond and μ2 rise by 2(μ1/μ0)²; scission; initiation. Each law is computed by the process that applies the
  reaction and passed in as the change given. Those laws are T-ORG-7's. They sit beside `rates::law_of`, keyed by the
  reaction's data, and need nothing more from the kernel.
- **conduct** (`world.cpp:1910`). It changes no slot. A leg that would move or make a slotted species is refused
  (`BadValue`), in the leg's validation before the existing checks (`world.cpp:2008`, `Migration`; the electrode legs'
  `metal` and `liquid` too). An Energy leg is untouched. Its ledger entry carries no slot. A polyelectrolyte's migration
  is not asked for yet (§8, Q3).
- **outside a step**:
  - `Builder::set_slot` sets a saved world's rows. A slotted species built with none is given its `born` values (the
    builder's "one lump" for particles). `build()` refuses a row past its bounds, a row for an absent species, and one
    for a species with no slot.
  - `supply` (`world.cpp:2456`) takes the rows whole and refuses the same cases.
  - `retire` (`world.cpp:2500`) gives them back in `left`.
  - `World::set_species` (`world.hpp:1077`, `world.cpp:3673`) refuses a table whose slot declarations differ: a model knob's variant
    keeps the same slots.
  - There is no `set_slot` on a built world. Unlike particles, a slot changes only through the primitives.

### 2.4 Save, load, digest, determinism

- **State declarations** (`native/game/src/state_tables.cpp:984`, beside `grades`): a custom field `"slots"` added with
  `.since(1498)` and written only when the vector is not empty. Each row is `[species, v0, v1, v2]`, the species by its
  place. A save of cells with no slot is therefore byte-identical, and so is its digest.
- **Load** (`native/game/src/lab_save.cpp:382-392`): `set_slot` called for each row after `set_particles`. The species
  remap of an older table (`lab_save.cpp:537-549`) maps each row's species as `grades` does, drops rows of species that
  are no longer known, and sorts them again.
- **Schema**: `data/schema/chem-save-2.json:301`, an optional `"slots": {"type": "array"}` beside `"grades"`. The test
  "the checked-in JSON Schemas are the formats' own" (`native/tests/game/test_schema.cpp:179`) requires it.
- **Determinism**: integers moved by a rule whose float64 step is the particles' own. The slot rows' order is the
  species' order, so `==` and the digest see one order. D1 and D2 hold unchanged. The core's test rebuilds a world from
  its state and steps both bit for bit.

### 2.5 Cost

Nothing where no species has a slot:
- `SpeciesTable::slotted()` is false for every table today (no `data/` species declares a slot in this stage);
- each primitive's slot block is one `if (table_->slotted())` around it, and inside it one `def.slots == 0` per moved
  species;
- `CellState::slots` and `LedgerEntry::slot` stay empty vectors, so a copy costs a null check and `==` compares two
  empty vectors;
- no new pass and no new scan.

`make records` should then show no pace row moved. A slotted table's cost is linear in what is slotted, and the first
cells to pay it will be T-ORG-7's.

## 3. The invariants (GAME_SPEC §18 rows, `chem/invariants.hpp`, run by `check_all`)

| ID | Statement | Tolerance | Stage |
|---|---|---|---|
| SL1 | A slot is where its species is (Stage 1498; `chem/invariants.hpp`). After a step, each cell's rows are in the species' order, at most one per species, each of a species that declares a slot, and a slotted species has a row exactly when its amount is above nought. It fires on a row left after its amount, a slotted species held with no row, a row of a species with none, and a row twice | exact | 1498 |
| SL2 | A slot changes only by its ledger (Stage 1498). Each cell's change of each slot value over the step is the sum of the ledger's slot entries for it: a transfer's `slot` taken from its giver and given to its receiver, a transform's added. A conduct or resize entry carries none. With SL1 this makes each world total change by transforms alone: transfer conserves a slot exactly. It fires on a value made from nothing, a transfer's slot dropped from the ledger, and a conduct entry with a slot | exact | 1498 |
| SL3 | A slot goes with its amount (Stage 1498). Replaying the ledger from the step's start (as T1 does), each transfer's slot is the giver's share of its own as the transfer found it: all of it where all the amount went, else `share(v, m, A)` to a quantum. Mixing is therefore amount-weighted: what arrives carries the giver's value per amount. It fires on the amount moved and the slot kept back (the states and ledger agreeing, so SL2 holds), and not on a quantum's rounding | 1 quantum | 1498 |
| SL4 | A slot is within its bounds and realisable (Stage 1498). Each value is within `[least·A − 1, most·A + 1]` quanta of its amount A. Where a species declares entries of orders 0 and 2, they and the amount (order 1) are moments a distribution can have: `v0·v2 ≥ A²(1 − 1e-9)` (Cauchy–Schwarz, a polydispersity of at least one). Addition and shares keep it, since realisable moments form a convex cone. It fires on more chains than units, and on moments within each bound whose product is short of A² | 1 quantum; 1e-9 relative | 1498 |

Each is self-tested on a corrupted copy of one honest step: 400 of p moved, then 200 of `m → p` by the carried rule
(`test_species_slot.cpp`, "invariants: ... SL1" to "SL4"). L0 ("a refused call leaves the state bit-identical") is held for
each of the slot's refusals. D2 is extended by the lab's test in §4.

## 4. Test plan

`native/tests/test_species_slot.cpp` (`chem_tests`, 15 cases, each ending "(Stage 1498)"), against a table built by hand:
`m`, a polymer `p` (chains: order 0, least 0, most 1, born 1; squares: order 2, least 1, most 1e12, born 1), `x2`, and a
charged slotted `q_minus` with `y_plus`:

| Case | Holds |
|---|---|
| declaration | `slotted()`, `slots`; `make` refuses bounds reversed, born outside, no id, two of one order, a wall's slot |
| build | rows as set; born values where none is set; refused: past either bound, unrealisable moments, an unslotted or absent species |
| transfer | the share moved, exact sums, the ledger's `slot`; all moved: the giver's row goes |
| transform | the carried rule forward, backward, to nought (no row), from nought (born); the change given, in the ledger |
| transform refusals | an unslotted species, one not the reaction's, past bounds, below nought, overflow, a value left with no amount; each L0 |
| settle | carried, and given, as transform |
| conduct | a slotted migration refused (`BadValue`) with the state unchanged; an energy leg leaves rows and ledger slot-free |
| supply, retire | rows taken whole and given back; past bounds and a stray row refused |
| rebuilt | a world rebuilt from its state by `set_slot` is `==`, and steps on bit for bit |
| no slot anywhere | an unslotted table: every row and ledger slot empty, SL1 to SL4 silent; a change given is `BadValue` |
| SL1 to SL4 | each fired on its corruption, `check_all` running them, the quantum's rounding passed |

And beside them, in the build stage:
- `native/tests/game/test_save.cpp` (or wherever the format's round trip lives). A lab whose vessel holds a slotted
  species, built on a test table, is saved, loaded and stepped, and keeps its digest (D2). A lab with none writes no
  `"slots"` key.
- `native/tests/game/test_schema.cpp:179`, held by the regenerated `data/schema/chem-save-2.json`.
- `native/tests/test_invariants.cpp`: every existing self-test unchanged (`check_all` gains four checks that are silent
  on unslotted traces).
- The whole suite and every session, digest for digest (`make quick`, `make sessions-check`), and `make records` with no
  pace row moved.

## 5. Files to change

| File | Lines (main at 5e6c022252) | Change |
|---|---|---|
| `native/core/include/chem/species.hpp` | 309 (`SpeciesDef`), 605 (`make`), 609 | `SLOT_MOST`, `SlotDef`, `SpeciesDef::slot`/`slots` at its end; `SpeciesTable::slotted()` |
| `native/core/src/species.cpp` | `SpeciesTable::make` | the declaration's refusals; `slotted_` kept |
| `native/core/include/chem/world.hpp` | 88-102 (`CellState`), 570 (`SpeciesAmount`), 634-664 (`LedgerEntry`), 1019-1023 (`Builder`), 1080-1082, 1157-1169 (`transform`, `settle`) | `Slot`, `CellState::slots`, `SlotAmount`, `LedgerEntry::slot`, `slot_of`, `World::slot`, `Builder::set_slot`, the span parameters |
| `native/core/src/world.cpp` | 462 (`Builder::set_particles`: `set_slot` beside it), 564-600 (build: born rows, refusals), 735 (`slot`), 1698-1808 (transfer), 1811-1851 (transform), 1853-1907 (settle), 1910/2008 (conduct's legs), 2456-2497 (supply), 2500-2522 (retire's `none`), 3673 (`set_species`) | §2.3's rules; one helper `carry_slots(state, species, d, A, given)` shared by transform and settle |
| `native/core/include/chem/invariants.hpp` | after 118 (X4) | `check_SL1` to `check_SL4` |
| `native/core/src/invariants.cpp` | after 1193 (`check_X4`), 3480 (`check_all`) | the four checks; added to `check_all` |
| `native/game/src/state_tables.cpp` | 984-1005 | the `"slots"` field, `.since(1498)`, written when not empty |
| `native/game/src/lab_save.cpp` | 382-392, 537-549 | `set_slot` on load; the species remap |
| `data/schema/chem-save-2.json` | 301 | `"slots"` beside `"grades"` |
| `GAME_SPEC.md` | 383 (§4.2), 416 (§4.3), 11219 (§18 after X4) | a cell stores its slots; each primitive's rule; SL1 to SL4 |
| `docs/ARCHITECTURE.md` | core lines (14, then a Stage 1498 line after 83's run) | `species.hpp`'s `SlotDef`; `world.hpp`'s `Slot`, `slot_of`, `set_slot`; `invariants.hpp`'s SL1 to SL4 |
| `docs/roadmap/ROADMAP.md` | 237 (T-CORE-2), 502 (T-ORG-7) | "Partly: Stages 168, 525, 1498; left: the checks' running sums"; T-ORG-7's dependency met |
| `native/tests/test_species_slot.cpp` | the guard | drop `#if defined(CHEM_STAGE_1498)`, its `#endif` and the alias; `SLOT_CASE(` to `TEST_CASE(` |

Not changed: `native/core/src/sim.cpp`. Its calls `world_.transform` (751, 5388) and `world_.settle` (4022) take the
default, so the carried rule applies. No process gives a change until T-ORG-7. Also not changed:
`chem/equilibrium.hpp`, `src/excess.hpp`, any `Phase`, and `docs/roadmap/REDESIGN.md` (§7).

## 6. How the tests are kept off until the build

Every `tests/*.cpp` is globbed into `chem_tests`, and `chem_add_cases` (`native/CMakeLists.txt:659-731`) makes one ctest
entry for each line that begins `TEST_CASE(`. It fails any entry that runs no case (`test cases: +0 |`), and holds each
file's `--count` to its number of such lines. A file under `#if 0`, or cases marked `doctest::skip()`, would therefore
fail the gate: both run no case where ctest expects one. The repository has no `skip` convention (no test uses either).
So the file is guarded by `#if defined(CHEM_STAGE_1498)`, and its cases are written `SLOT_CASE(`, an alias of
`TEST_CASE`. CMake finds no case in it, and its count entry expects the nought it gets. Checked 2026-12-25:
- the file compiles empty as it stands;
- with `-DCHEM_STAGE_1498` it passes `-fsyntax-only -Wall -Wextra -Wpedantic -Werror -Wshadow` against a scratch copy of
  the headers carrying §2.2's declarations.
The build stage removes the guard, as §5's last row says.

## 7. Risks

- **Chem's T-CORE-5 headers.** This design changes neither `chem/equilibrium.hpp` nor `src/excess.hpp`, nor any phase's
  kind, and it does not touch REDESIGN.md. `World::settle` gains a defaulted parameter. The equilibrium solve's call
  (`sim.cpp:4022`) compiles unchanged. If Chem's `solve()` calls `settle` with a new signature of its own, the two
  merge at that line only.
- **Overflow of μ2.** At 1e-12 mol quanta, 10 mol of units in chains of 1e5 make μ2 = 1e18 quanta, near int64's
  9.2e18. Every add is checked (`Overflow`, refused whole). T-ORG-7 may want a coarser unit for an order-2 entry, which
  means a declared quantum per entry (one more field). Left out until a measured case asks for it (§8, Q1).
- **The carried rule's rounding** drifts a per-amount value by at most a quantum per call. Over 1e6 steps of 1e12-quanta
  amounts that is nothing. For a tiny amount (tens of quanta) the ratio is coarse. SL3 and SL4 allow the quantum. The
  values are integers, so the drift is deterministic.
- **Two rows' walk in `transfer`** is a search in a short sorted vector per moved slotted species. It is only in slotted
  tables, but a pour of a polymer solution moves it in every layer every step. If T-ORG-7's profile shows it, a
  `SparseCounts` per slot index is the fallback, with the same semantics.
- **The guide** (`guide_after`) does not limit a step by a slot's change. A rated polymerisation that changes μ2 fast and
  the amount slowly could take long steps. That is T-ORG-7's to measure (T-CORE-15's form).
- **Model knobs.** `set_species` refuses a variant table with other slots. A variant made by `SpeciesTable::idealised`
  copies the defs and so keeps them.
- **The schema is a held record.** Adding the optional key changes `data/schema/chem-save-2.json`, which is reviewed as a
  golden. It is a key added, not a format's change: saves before Stage 1498 load as they did, and no migration is needed.

## 8. What moves

- **No digest moves where no species has a slot**, and none does in any table today. The `"slots"` key is written only
  when a cell holds a row. Every session, every golden record and every pace row stays as it is. The test "where no
  species has one ..." holds the kernel's side of this, and the sessions' check holds the rest.
- `data/schema/chem-save-2.json` gains one optional property (§7).
- GAME_SPEC's version goes up by a minor step (new invariants, a new state field). No behaviour changes.

## Open (questions for the user)

- **Q1. Units of a slot value.** One quantum for every entry (this design), or a declared quantum per entry so an
  order-2 moment cannot overflow? Proposed: one quantum now, a field added when T-ORG-7 measures a case that needs it.
- **Q2. The reaction's slot laws.** This stage provides the change given and the carried rule. Should it also ship one
  law (step growth, "two chains join") through a registry, to prove the form before T-ORG-7? Proposed: no, the laws are
  T-ORG-7's, and the explicit change is the whole kernel interface they need.
- **Q3. conduct.** A slotted species' migration (a polyelectrolyte in an electrophoresis or a cell) is refused. Should
  it instead be carried as transfer carries it? That would change "conduct leaves it untouched" into "conduct carries it
  with its amount". Proposed: refuse until a curriculum experiment asks.
- **Q4. The checks' running sums**, T-CORE-2's other open part: a stage of their own after this one, or folded in here?
  Proposed: their own, since they touch every checked step and this stage touches none.
