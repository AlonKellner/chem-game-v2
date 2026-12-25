// A slot of state beside a species (Stage 1498, docs/TDD_1498_A_SLOT_BESIDE_A_SPECIES.md; GAME_SPEC §4.2, §4.3, §18
// SL1 to SL4; T-CORE-2's rest, for T-ORG-7's moments): a species may declare up to SLOT_MOST numbers that ride with its
// amount, each extensive (a sum over what the amount is made of: a polymer's chains, its chains' squared lengths). The
// three primitives keep them: transfer carries the giver's share with the amount (amount-weighted), transform carries
// them by the amount it makes or takes unless the call gives their change, conduct leaves them untouched. A table with
// no slotted species holds none anywhere, and nothing of a step reads or writes one.
//
// Written before the stage's API (the design stage, 2026-12-25). The guard below keeps the file out of the build until
// Stage 1498 makes the API it names: the build removes the `#if`, its `#endif` and the SLOT_CASE alias (each case's
// SLOT_CASE( becomes TEST_CASE( at the start of its line, so CMake's chem_add_cases makes each its ctest entry).
// Until then the file has no case and its count entry finds the nought it expects.
#if defined(CHEM_STAGE_1498)
#define SLOT_CASE TEST_CASE

#include "chem/invariants.hpp"
#include "chem/species.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

using namespace chem;

namespace {

using Values = std::array<int64_t, SLOT_MOST>;

// element X; m (a monomer: no slot), p (a polymer's repeat units: its chains, order 0, and the sum of its chains'
// squared lengths, order 2; the amount itself the first moment), x2 (a gas: no slot), q_minus (a charged one with a
// slot, dissolved: a polyelectrolyte's), y_plus (its counter-ion)
SpeciesTable make_table() {
	SpeciesDef chain{ "p", "X", Phase::Liquid, 0, Atoms{ { 1 } } };
	chain.slot[0] = SlotDef{ "chains", 0, 1.0, 0.0, 1.0 };
	chain.slot[1] = SlotDef{ "squares", 2, 1.0, 1.0, 1e12 };
	chain.slots = 2;
	SpeciesDef charged{ "q_minus", "X", Phase::Aqueous, -1, Atoms{ { 1 } } };
	charged.slot[0] = SlotDef{ "chains", 0, 1.0, 0.0, 1.0 };
	charged.slots = 1;
	auto made = SpeciesTable::make({ { "X", 1000000 } },
			{
					{ "m", "X", Phase::Liquid, 0, Atoms{ { 1 } } },
					chain,
					{ "x2", "X2", Phase::Gas, 0, Atoms{ { 2 } } },
					charged,
					{ "y_plus", "X", Phase::Aqueous, 1, Atoms{ { 1 } } },
			});
	REQUIRE(made.has_value());
	return *made;
}
const SpeciesTable &table() {
	static const SpeciesTable t = make_table();
	return t;
}
// the same species with no slot declared: what every table is today
const SpeciesTable &plain_table() {
	static const SpeciesTable t = [] {
		auto made = SpeciesTable::make({ { "X", 1000000 } },
				{
						{ "m", "X", Phase::Liquid, 0, Atoms{ { 1 } } },
						{ "p", "X", Phase::Liquid, 0, Atoms{ { 1 } } },
						{ "x2", "X2", Phase::Gas, 0, Atoms{ { 2 } } },
				});
		REQUIRE(made.has_value());
		return *made;
	}();
	return t;
}
constexpr SpeciesId M{ 0 }, P{ 1 }, X2{ 2 }, Q_MINUS{ 3 }, Y_PLUS{ 4 };
constexpr CellId A{ 0 }, B{ 1 };

// a slot's share as transfer and the carried rule take it (the particles' rounding: toward nought, in float64 without
// a fused multiply-add)
int64_t share(int64_t value, int64_t part, int64_t whole) {
	return part == whole ? value : static_cast<int64_t>(static_cast<double>(value) * (static_cast<double>(part) / static_cast<double>(whole)));
}

bool holds_slot(const CellState &cell, SpeciesId species) { return slot_of(cell, species) != nullptr; }

// two cells joined by an edge: A holds 1000 units of p in 10 chains of 100 (squares 10 * 100^2) and 500 of m; B 500 of
// p in 20 chains of 25 (squares 20 * 25^2)
World two_cells(EdgeId *edge = nullptr) {
	World::Builder b(table());
	const CellId a = b.add_cell("a");
	const CellId c = b.add_cell("b");
	const EdgeId e = b.add_edge(a, c, PHASES_ALL);
	b.set_amount(a, P, Amount{ 1000 }).set_amount(a, M, Amount{ 500 }).set_amount(c, P, Amount{ 500 });
	b.set_slot(a, P, Values{ 10, 100000 }).set_slot(c, P, Values{ 20, 12500 });
	auto world = b.build();
	REQUIRE(world.has_value());
	if (edge != nullptr) {
		*edge = e;
	}
	return std::move(*world);
}

Reaction grow() { // m -> p: a unit joins the polymer
	const Term terms[] = { { M, -1 }, { P, 1 } };
	const auto reaction = Reaction::make(table(), "grow", terms);
	REQUIRE(reaction.has_value());
	return *reaction;
}

// One honest step: 400 of p from A to B, then 200 of grow in A by the carried rule
StepTrace honest() {
	EdgeId edge;
	World world = two_cells(&edge);
	const SpeciesAmount some[] = { { P, Amount{ 400 } } };
	REQUIRE(world.transfer(edge, A, some, Energy{}) == Refusal::None);
	REQUIRE(world.transform(A, grow(), 200) == Refusal::None);
	return world.close_step();
}

bool has(const Violations &v, const char *id) {
	const std::string prefix = std::string(id) + ":";
	return std::any_of(v.begin(), v.end(), [&](const std::string &m) { return m.rfind(prefix, 0) == 0; });
}
Violations slot_checks(const StepTrace &t) {
	Violations all;
	for (const Violations &v : { check_SL1(table(), t), check_SL2(table(), t), check_SL3(table(), t), check_SL4(table(), t) }) {
		all.insert(all.end(), v.begin(), v.end());
	}
	return all;
}

} // namespace

// ---------------------------------------------------------------- the declaration

SLOT_CASE("slot: a species declares at most SLOT_MOST numbers beside its amount; a table with none is unslotted (Stage 1498)") {
	CHECK(table().slotted());
	CHECK(table().species(P).slots == 2);
	CHECK(table().species(M).slots == 0);
	CHECK(table().species(Q_MINUS).slots == 1);
	CHECK_FALSE(plain_table().slotted());
	// refused: bounds the wrong way round, what appears outside them, an entry with no name, two of one order
	for (const SlotDef bad : { SlotDef{ "chains", 0, 0.5, 1.0, 0.0 }, SlotDef{ "chains", 0, 2.0, 0.0, 1.0 }, SlotDef{ "", 0, 1.0, 0.0, 1.0 } }) {
		SpeciesDef def{ "p", "X", Phase::Liquid, 0, Atoms{ { 1 } } };
		def.slot[0] = bad;
		def.slots = 1;
		std::string why;
		CHECK_FALSE(SpeciesTable::make({ { "X", 1000000 } }, { def }, &why).has_value());
		CHECK_FALSE(why.empty());
	}
	SpeciesDef twice{ "p", "X", Phase::Liquid, 0, Atoms{ { 1 } } };
	twice.slot[0] = SlotDef{ "chains", 0, 1.0, 0.0, 1.0 };
	twice.slot[1] = SlotDef{ "more_chains", 0, 1.0, 0.0, 1.0 };
	twice.slots = 2;
	CHECK_FALSE(SpeciesTable::make({ { "X", 1000000 } }, { twice }).has_value());
	SpeciesDef wall{ "glass", "X", Phase::Solid, 0, Atoms{ { 1 } } }; // a vessel's own material never reacts nor moves
	wall.wall = true;
	wall.slot[0] = SlotDef{ "chains", 0, 1.0, 0.0, 1.0 };
	wall.slots = 1;
	CHECK_FALSE(SpeciesTable::make({ { "X", 1000000 } }, { wall }).has_value());
}

SLOT_CASE("slot: a world is built with a species' slot; one past its bounds, of a species absent or with none, is refused (Stage 1498)") {
	const World world = two_cells();
	CHECK(world.slot(A, P) == Values{ 10, 100000 });
	CHECK(world.slot(B, P) == Values{ 20, 12500 });
	CHECK(world.slot(A, M) == Values{}); // no slot: nought
	{ // a slotted species built with no slot set: what appears with no rule, its born values (each a chain of one)
		World::Builder b(table());
		const CellId a = b.add_cell("a");
		b.set_amount(a, P, Amount{ 1000 });
		const auto built = b.build();
		REQUIRE(built.has_value());
		CHECK(built->slot(a, P) == Values{ 1000, 1000 });
	}
	const auto refused = [](auto set) {
		World::Builder b(table());
		const CellId a = b.add_cell("a");
		b.set_amount(a, P, Amount{ 1000 });
		set(b, a);
		std::string why;
		CHECK_FALSE(b.build(&why).has_value());
		CHECK_FALSE(why.empty());
	};
	refused([](World::Builder &b, CellId a) { b.set_slot(a, P, Values{ 1001, 2000 }); }); // more chains than units
	refused([](World::Builder &b, CellId a) { b.set_slot(a, P, Values{ 10, 500 }); }); // squares under the units
	refused([](World::Builder &b, CellId a) { b.set_slot(a, P, Values{ 10, 2000 }); }); // moments no distribution has: 10 * 2000 < 1000^2
	refused([](World::Builder &b, CellId a) { b.set_slot(a, M, Values{ 1, 1 }); }); // a species with no slot
	refused([](World::Builder &b, CellId a) { b.set_slot(a, X2, Values{ 1, 1 }); }); // ... and one not there
}

// ---------------------------------------------------------------- the primitives

SLOT_CASE("slot: transfer carries the giver's share with the amount, amount-weighted, and keeps each sum exactly (Stage 1498)") {
	EdgeId edge;
	World world = two_cells(&edge);
	const SpeciesAmount some[] = { { P, Amount{ 400 } } };
	REQUIRE(world.transfer(edge, A, some, Energy{}) == Refusal::None);
	const Values go{ share(10, 400, 1000), share(100000, 400, 1000) };
	CHECK(go == Values{ 4, 40000 });
	CHECK(world.slot(A, P) == Values{ 10 - go[0], 100000 - go[1] });
	CHECK(world.slot(B, P) == Values{ 20 + go[0], 12500 + go[1] });
	// each sum over the world as it was: what one cell lost the other gained
	CHECK(world.slot(A, P)[0] + world.slot(B, P)[0] == 30);
	CHECK(world.slot(A, P)[1] + world.slot(B, P)[1] == 112500);
	// the ledger names what the slot carried along the edge
	const StepTrace t = world.close_step();
	REQUIRE(t.ledger.size() == 1);
	REQUIRE(t.ledger[0].slot.size() == 1);
	CHECK(t.ledger[0].slot[0].species == P);
	CHECK(t.ledger[0].slot[0].value == go);
	// all of it moved: its slot goes whole, and the giver keeps no row
	World again = two_cells(&edge);
	const SpeciesAmount all[] = { { P, Amount{ 1000 } } };
	REQUIRE(again.transfer(edge, A, all, Energy{}) == Refusal::None);
	CHECK_FALSE(holds_slot(again.snapshot_cell(A), P));
	CHECK(again.slot(B, P) == Values{ 30, 112500 });
}

SLOT_CASE("slot: transform carries the slot by what it makes or takes, or applies the change it is given (Stage 1498)") {
	{ // the carried rule: what is made is as what is there (each per-amount value kept, to the rounding)
		World world = two_cells();
		REQUIRE(world.transform(A, grow(), 200) == Refusal::None);
		CHECK(world.slot(A, P) == Values{ 10 + share(10, 200, 1000), 100000 + share(100000, 200, 1000) });
		REQUIRE(world.transform(A, grow(), -300) == Refusal::None); // backwards: taken alike
		const Values was{ 12, 120000 };
		CHECK(world.slot(A, P) == Values{ was[0] + share(was[0], -300, 1200), was[1] + share(was[1], -300, 1200) });
		REQUIRE(world.transform(A, grow(), -900) == Refusal::None); // to nought: no row
		CHECK_FALSE(holds_slot(world.snapshot_cell(A), P));
	}
	{ // made where there was none: its born values
		World::Builder b(table());
		const CellId a = b.add_cell("a");
		b.set_amount(a, M, Amount{ 100 });
		auto world = b.build();
		REQUIRE(world.has_value());
		REQUIRE(world->transform(a, grow(), 50) == Refusal::None);
		CHECK(world->slot(a, P) == Values{ 50, 50 });
	}
	{ // the change given: each unit a new chain of one
		World world = two_cells();
		const SlotAmount change[] = { { P, Values{ 50, 50 } } };
		REQUIRE(world.transform(A, grow(), 50, change) == Refusal::None);
		CHECK(world.slot(A, P) == Values{ 60, 100050 });
		const StepTrace t = world.close_step();
		REQUIRE(t.ledger.size() == 1);
		REQUIRE(t.ledger[0].slot.size() == 1);
		CHECK(t.ledger[0].slot[0].value == Values{ 50, 50 });
	}
}

SLOT_CASE("slot: a transform's change is refused for a species it does not name or that has no slot, past its bounds, or overflowing; the state as it was (Stage 1498)") {
	World world = two_cells();
	const Snapshot before = world.snapshot();
	const auto refused = [&](SlotAmount change, Refusal why) {
		const SlotAmount changes[] = { change };
		CHECK(world.transform(A, grow(), 50, changes) == why);
		CHECK(world.snapshot() == before); // L0
		CHECK_FALSE(world.mid_step());
	};
	refused(SlotAmount{ M, Values{ 1, 1 } }, Refusal::BadValue); // m has no slot
	refused(SlotAmount{ X2, Values{ 1, 1 } }, Refusal::BadValue); // x2 is not the reaction's
	refused(SlotAmount{ P, Values{ 2000, 0 } }, Refusal::BadValue); // more chains than units
	refused(SlotAmount{ P, Values{ -12, 0 } }, Refusal::BadValue); // fewer than none, past the rounding's quantum
	refused(SlotAmount{ P, Values{ 0, std::numeric_limits<int64_t>::max() } }, Refusal::Overflow);
	// and a change to nought with the amount gone is the only change of a species taken to nought
	World::Builder b(table());
	const CellId a = b.add_cell("a");
	b.set_amount(a, P, Amount{ 100 });
	auto gone = b.build();
	REQUIRE(gone.has_value());
	const SlotAmount leaves[] = { { P, Values{ -50, -50 } } }; // leaves 50 of each with no amount
	CHECK(gone->transform(a, grow(), -100, leaves) == Refusal::BadValue);
}

SLOT_CASE("slot: settle carries a slot as transform does (Stage 1498)") {
	World world = two_cells();
	const SpeciesAmount delta[] = { { M, Amount{ -200 } }, { P, Amount{ 200 } } };
	REQUIRE(world.settle(A, delta) == Refusal::None);
	CHECK(world.slot(A, P) == Values{ 10 + share(10, 200, 1000), 100000 + share(100000, 200, 1000) });
	World given = two_cells();
	const SlotAmount change[] = { { P, Values{ 200, 200 } } };
	REQUIRE(given.settle(A, delta, change) == Refusal::None);
	CHECK(given.slot(A, P) == Values{ 210, 100200 });
}

SLOT_CASE("slot: conduct leaves every slot untouched; a leg that would move a slotted species is refused (Stage 1498)") {
	World::Builder b(table());
	const CellId a = b.add_cell("a");
	const CellId c = b.add_cell("b");
	const EdgeId edge = b.add_edge(a, c, PHASES_ALL);
	b.set_amount(a, Q_MINUS, Amount{ 100 }).set_amount(a, Y_PLUS, Amount{ 100 }).set_amount(c, Y_PLUS, Amount{ 10 });
	b.set_amount(c, Q_MINUS, Amount{ 10 }).set_slot(a, Q_MINUS, Values{ 5 }).set_slot(c, Q_MINUS, Values{ 1 }).set_energy(a, Energy{ 1000 });
	auto world = b.build();
	REQUIRE(world.has_value());
	const Snapshot before = world->snapshot();
	{ // the polyelectrolyte's migration, neutral with its counter-ion: refused, the slot's check first
		Leg leg;
		leg.kind = Leg::Kind::Migration;
		leg.edge = edge;
		leg.a = a;
		leg.b = c;
		leg.liquid = { { Q_MINUS, Amount{ 1 } }, { Y_PLUS, Amount{ 1 } } };
		const Leg legs[] = { leg };
		CHECK(world->conduct(legs) == Refusal::BadValue);
		CHECK(world->snapshot() == before);
	}
	{ // energy alone: the slots as they were, and the entry carries none
		Leg leg;
		leg.kind = Leg::Kind::Energy;
		leg.edge = edge;
		leg.a = a;
		leg.b = c;
		leg.energy = Energy{ 100 };
		const Leg legs[] = { leg };
		REQUIRE(world->conduct(legs) == Refusal::None);
		CHECK(world->snapshot_cell(a).slots == before.cells[0].slots);
		CHECK(world->snapshot_cell(c).slots == before.cells[1].slots);
		const StepTrace t = world->close_step();
		REQUIRE(t.ledger.size() == 1);
		CHECK(t.ledger[0].slot.empty());
	}
}

SLOT_CASE("slot: supply takes a cell's slots whole and refuses one past its bounds; retire gives them back (Stage 1498)") {
	World world = two_cells();
	CellState state;
	state.amount = SparseCounts(static_cast<size_t>(table().species_count()));
	state.amount[static_cast<size_t>(P.index)] = 300;
	state.slots = { Slot{ P.index, Values{ 3, 30000 } } };
	const CellId fresh = world.add_cell("fresh", CellMeta{});
	REQUIRE(fresh.index >= 0);
	REQUIRE(world.supply(fresh, state) == Refusal::None);
	CHECK(world.slot(fresh, P) == Values{ 3, 30000 });
	CellState left;
	REQUIRE(world.retire(fresh, &left) == Refusal::None);
	CHECK(left.slots == state.slots);
	CHECK(world.snapshot_cell(fresh).slots.empty());
	CellState past = state;
	past.slots[0].value[0] = 301; // more chains than units
	const CellId other = world.add_cell("other", CellMeta{});
	CHECK(world.supply(other, past) == Refusal::BadValue);
	CellState stray = state;
	stray.slots.push_back(Slot{ M.index, Values{ 1, 1 } }); // a row for a species with no slot
	CHECK(world.supply(other, stray) == Refusal::BadValue);
}

// ---------------------------------------------------------------- determinism and cost

SLOT_CASE("slot: a world rebuilt from its state holds the same slots, and steps on bit for bit as the first (Stage 1498)") {
	EdgeId edge;
	World first = two_cells(&edge);
	const SpeciesAmount some[] = { { P, Amount{ 333 } } };
	REQUIRE(first.transfer(edge, A, some, Energy{}) == Refusal::None);
	first.close_step();
	// rebuilt as a save is loaded (lab_save.cpp: set_amount, set_particles, then set_slot by species)
	World::Builder b(table());
	const CellId a = b.add_cell("a");
	const CellId c = b.add_cell("b");
	b.add_edge(a, c, PHASES_ALL); // the first's edge, by its index
	for (const CellId cell : { a, c }) {
		const CellState &s = first.snapshot_cell(cell);
		s.amount.each([&](size_t k, int64_t n) { b.set_amount(cell, SpeciesId{ static_cast<int32_t>(k) }, Amount{ n }); });
		for (const Slot &row : s.slots) {
			b.set_slot(cell, SpeciesId{ row.species }, row.value);
		}
	}
	auto second = b.build();
	REQUIRE(second.has_value());
	CHECK(second->snapshot() == first.snapshot());
	for (World *w : { &first, &*second }) {
		const SpeciesAmount more[] = { { P, Amount{ 77 } } };
		REQUIRE(w->transfer(edge, B, more, Energy{}) == Refusal::None);
		REQUIRE(w->transform(A, grow(), 123) == Refusal::None);
		w->close_step();
	}
	CHECK(second->snapshot() == first.snapshot());
}

SLOT_CASE("slot: where no species has one, no state and no ledger entry holds a slot, and no check finds one (Stage 1498)") {
	World::Builder b(plain_table());
	const CellId a = b.add_cell("a");
	const CellId c = b.add_cell("b");
	const EdgeId edge = b.add_edge(a, c, PHASES_ALL);
	b.set_amount(a, P, Amount{ 1000 }).set_amount(a, M, Amount{ 500 });
	auto world = b.build();
	REQUIRE(world.has_value());
	const SpeciesAmount some[] = { { P, Amount{ 400 } } };
	REQUIRE(world->transfer(edge, a, some, Energy{}) == Refusal::None);
	const Term terms[] = { { M, -1 }, { P, 1 } };
	const auto reaction = Reaction::make(plain_table(), "grow", terms);
	REQUIRE(reaction.has_value());
	REQUIRE(world->transform(a, *reaction, 100) == Refusal::None);
	const StepTrace t = world->close_step();
	for (const Snapshot *s : { &t.before, &t.after }) {
		for (const CellState &cell : s->cells) {
			CHECK(cell.slots.empty());
		}
	}
	for (const LedgerEntry &entry : t.ledger) {
		CHECK(entry.slot.empty());
	}
	for (const Violations &v : { check_SL1(plain_table(), t), check_SL2(plain_table(), t), check_SL3(plain_table(), t), check_SL4(plain_table(), t) }) {
		CHECK(v.empty());
	}
	// a slot given to a transform on such a table is a slot of a species with none
	const SlotAmount change[] = { { P, Values{ 1, 1 } } };
	CHECK(world->transform(a, *reaction, 1, change) == Refusal::BadValue);
}

// ---------------------------------------------------------------- the invariants (GAME_SPEC §18), each fired

SLOT_CASE("invariants: an honest step's slots pass SL1 to SL4, and check_all runs them (Stage 1498)") {
	const StepTrace t = honest();
	CHECK(slot_checks(t).empty());
	CHECK_FALSE(has(check_all(table(), t), "SL1"));
	StepTrace bad = t;
	bad.after.cells[0].slots.clear(); // SL1's, through check_all
	CHECK(has(check_all(table(), bad), "SL1"));
}

SLOT_CASE("invariants: a slot where its species is not, of a species with none, or a species held without one, is detected: SL1 (Stage 1498)") {
	const StepTrace honest_step = honest();
	{
		StepTrace t = honest_step; // a species held without its slot
		t.after.cells[1].slots.clear();
		CHECK(has(check_SL1(table(), t), "SL1"));
	}
	{
		StepTrace t = honest_step; // a row of a species with no slot
		t.after.cells[0].slots.push_back(Slot{ M.index, Values{ 1, 1 } });
		CHECK(has(check_SL1(table(), t), "SL1"));
	}
	{
		StepTrace t = honest_step; // a row where the species is not
		t.after.cells[0].amount[static_cast<size_t>(P.index)] = 0;
		CHECK(has(check_SL1(table(), t), "SL1"));
	}
	{
		StepTrace t = honest_step; // two rows of one species, or rows out of the species' order
		t.after.cells[1].slots.push_back(t.after.cells[1].slots.front());
		CHECK(has(check_SL1(table(), t), "SL1"));
	}
}

SLOT_CASE("invariants: a slot changed outside the ledger is detected: SL2 (Stage 1498)") {
	const StepTrace honest_step = honest();
	{
		StepTrace t = honest_step; // a chain made from nothing
		t.after.cells[1].slots[0].value[0] += 1;
		CHECK(has(check_SL2(table(), t), "SL2"));
		CHECK_FALSE(has(check_SL3(table(), t), "SL3"));
	}
	{
		StepTrace t = honest_step; // a transfer's slot left out of the ledger
		for (LedgerEntry &entry : t.ledger) {
			if (entry.kind == LedgerEntry::Kind::Transfer) {
				entry.slot.clear();
			}
		}
		CHECK(has(check_SL2(table(), t), "SL2"));
	}
	{
		StepTrace t = honest_step; // a conduct entry that carries a slot
		LedgerEntry conducted;
		conducted.kind = LedgerEntry::Kind::Conduct;
		conducted.slot = { SlotAmount{ P, Values{ 0, 0 } } };
		t.ledger.push_back(conducted);
		CHECK(has(check_SL2(table(), t), "SL2"));
	}
}

SLOT_CASE("invariants: a transfer that does not carry the giver's share of a slot is detected: SL3 (Stage 1498)") {
	const StepTrace honest_step = honest();
	LedgerEntry *moved = nullptr;
	StepTrace t = honest_step; // the amount moved and the chains stayed: the ledger and the states agree (SL2 holds)
	for (LedgerEntry &entry : t.ledger) {
		if (entry.kind == LedgerEntry::Kind::Transfer) {
			moved = &entry;
		}
	}
	REQUIRE(moved != nullptr);
	REQUIRE(moved->slot.size() == 1);
	const int64_t chains = moved->slot[0].value[0];
	moved->slot[0].value[0] = 0;
	t.after.cells[0].slots[0].value[0] += chains;
	t.after.cells[1].slots[0].value[0] -= chains;
	CHECK_FALSE(has(check_SL2(table(), t), "SL2"));
	CHECK(has(check_SL3(table(), t), "SL3"));
	// the rounding's quantum is no violation
	StepTrace near = honest_step;
	for (LedgerEntry &entry : near.ledger) {
		if (entry.kind == LedgerEntry::Kind::Transfer) {
			entry.slot[0].value[1] += 1;
		}
	}
	near.after.cells[0].slots[0].value[1] -= 1;
	near.after.cells[1].slots[0].value[1] += 1;
	CHECK_FALSE(has(check_SL3(table(), near), "SL3"));
}

SLOT_CASE("invariants: a slot past its bounds, or moments no distribution has, is detected: SL4 (Stage 1498)") {
	const StepTrace honest_step = honest();
	{
		StepTrace t = honest_step; // more chains than units (most 1 a unit)
		t.after.cells[0].slots[0].value[0] = t.after.cells[0].amount[static_cast<size_t>(P.index)] + 2;
		CHECK(has(check_SL4(table(), t), "SL4"));
	}
	{
		StepTrace t = honest_step; // within each bound, but mu0 mu2 < mu1^2: a weight average under the number average
		const int64_t units = t.after.cells[1].amount[static_cast<size_t>(P.index)];
		t.after.cells[1].slots[0].value[1] = units; // squares at their least: one a unit
		REQUIRE(t.after.cells[1].slots[0].value[0] * units < units * units);
		CHECK(has(check_SL4(table(), t), "SL4"));
	}
	{
		StepTrace t = honest_step; // a quantum past a bound is the rounding's
		t.after.cells[0].slots[0].value[0] = t.after.cells[0].amount[static_cast<size_t>(P.index)] + 1;
		t.after.cells[0].slots[0].value[1] = t.after.cells[0].amount[static_cast<size_t>(P.index)] * 2;
		CHECK_FALSE(has(check_SL4(table(), t), "SL4"));
	}
}

#endif // CHEM_STAGE_1498
