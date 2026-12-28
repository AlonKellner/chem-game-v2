// The invariant kernel witnesses what the primitives guarantee (GAME_SPEC §18).
// Each check is shown to fire on a trace corrupted in the way it exists to catch,
// and to stay silent on the corruptions that are another check's.
#include "chem/builtin_ids.hpp"
#include "tables.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <limits>

using namespace chem;

namespace {

// elements X; x(s), x2(g), x+(aq)
const SpeciesTable &table() {
	static const SpeciesTable t = [] {
		auto made = SpeciesTable::make({ { "X", 1000000 } },
				{
						{ "x", "X", Phase::Solid, 0, Atoms{ { 1 } } },
						{ "x2", "X2", Phase::Gas, 0, Atoms{ { 2 } } },
						{ "x_plus", "X", Phase::Aqueous, 1, Atoms{ { 1 } } },
						{ "x_minus", "X", Phase::Aqueous, -1, Atoms{ { 1 } } },
						{ "x_two", "X", Phase::Aqueous, 2, Atoms{ { 1 } } },
				});
		REQUIRE(made.has_value());
		return *made;
	}();
	return t;
}
constexpr SpeciesId X{ 0 }, X2{ 1 }, X_PLUS{ 2 }, X_MINUS{ 3 }, X_TWO{ 4 };
constexpr CellId A{ 0 }, B{ 1 };

// One honest step: 5 x and 7 quanta of energy from A to B, then 2 (2 x -> x2) in B.
StepTrace clean() {
	World::Builder b(table());
	const CellId a = b.add_cell("a");
	const CellId c = b.add_cell("b");
	const EdgeId edge = b.add_edge(a, c, PHASES_ALL);
	b.set_amount(a, X, Amount{ 100 }).set_amount(c, X2, Amount{ 3 }).set_energy(a, Energy{ 50 });
	auto world = b.build();
	REQUIRE(world.has_value());
	const Term dimerise[] = { { X, -2 }, { X2, 1 } };
	const auto reaction = Reaction::make(table(), "dimerise", dimerise);
	REQUIRE(reaction.has_value());
	const SpeciesAmount five[] = { { X, Amount{ 5 } } };
	REQUIRE(world->transfer(edge, a, five, Energy{ 7 }) == Refusal::None);
	REQUIRE(world->transform(c, *reaction, 2) == Refusal::None);
	return world->close_step();
}

bool has(const Violations &v, const char *id) {
	const std::string prefix = std::string(id) + ":";
	for (const std::string &m : v) {
		if (m.rfind(prefix, 0) == 0) {
			return true;
		}
	}
	return false;
}

SparseCounts::Ref amount(Snapshot &s, CellId c, SpeciesId sp) {
	return s.cells[static_cast<size_t>(c.index)].amount[static_cast<size_t>(sp.index)];
}

} // namespace

TEST_CASE("invariants: an honest step violates nothing (Stage 1)") {
	const StepTrace t = clean();
	REQUIRE(t.ledger.size() == 2);
	const Violations v = check_all(table(), t);
	CHECK_MESSAGE(v.empty(), (v.empty() ? "" : v[0]));
	CHECK(totals(table(), t.before) == totals(table(), t.after));
}

TEST_CASE("invariants: a created atom is detected: C1, C2, C5 (Stage 1)") {
	StepTrace t = clean();
	amount(t.after, A, X) += 1;
	const Violations v = check_all(table(), t);
	CHECK(has(v, "C1"));
	CHECK(has(v, "C2"));
	CHECK(has(v, "C5"));
	CHECK_FALSE(has(v, "C3"));
	CHECK_FALSE(has(v, "C4"));
}

TEST_CASE("invariants: created energy is detected: C3, C5 (Stage 1)") {
	StepTrace t = clean();
	t.after.cells[1].energy += 1;
	const Violations v = check_all(table(), t);
	CHECK(has(v, "C3"));
	CHECK(has(v, "C5"));
	CHECK_FALSE(has(v, "C1"));
	CHECK_FALSE(has(v, "C2"));
}

TEST_CASE("invariants: matter moved outside the primitives is detected by the ledger alone: C5 (Stage 1)") {
	StepTrace t = clean();
	amount(t.after, A, X) -= 1; // the totals still agree
	amount(t.after, B, X) += 1;
	const Violations v = check_all(table(), t);
	CHECK(has(v, "C5"));
	CHECK_FALSE(has(v, "C1"));
	CHECK_FALSE(has(v, "C2"));
	CHECK_FALSE(has(v, "C3"));
}

TEST_CASE("invariants: a created charge is detected though every atom balances: C4, C8 (Stage 1)") {
	StepTrace t = clean();
	// x -> x+ in A, recorded in the ledger and in the state: no atom is created
	t.ledger.push_back(LedgerEntry{ LedgerEntry::Kind::Transform, EdgeId{}, A, CellId{}, { { X, Amount{ -1 } }, { X_PLUS, Amount{ 1 } } }, Energy{}, 1 });
	amount(t.after, A, X) -= 1;
	amount(t.after, A, X_PLUS) += 1;
	const Violations v = check_all(table(), t);
	CHECK(has(v, "C4"));
	CHECK(has(v, "C8"));
	CHECK_FALSE(has(v, "C1"));
	CHECK_FALSE(has(v, "C5"));
}

TEST_CASE("invariants: a charge carried from one cell to another is detected though the world's is constant: N1 (Stage 63)") {
	StepTrace t = clean();
	CHECK_FALSE(has(check_all(table(), t), "N1"));
	// a lone x+ from A to B, recorded in the ledger and in the state: A held it from the start
	t.before.cells[0].amount[static_cast<size_t>(X_PLUS.index)] = 1;
	t.ledger.push_back(LedgerEntry{ LedgerEntry::Kind::Transfer, EdgeId{ 0 }, A, B, { { X_PLUS, Amount{ 1 } } }, Energy{}, 1 });
	amount(t.after, B, X_PLUS) += 1;
	const Violations v = check_all(table(), t);
	CHECK(has(v, "N1"));
	CHECK_FALSE(has(v, "C4"));
}

TEST_CASE("invariants: a transfer moves ions only as neutral matter, the fewest quanta left behind (Stage 63)") {
	World::Builder b(table());
	const CellId a = b.add_cell("a");
	const CellId c = b.add_cell("b");
	const EdgeId edge = b.add_edge(a, c, PHASES_ALL);
	b.set_amount(a, X_TWO, Amount{ 50 }).set_amount(a, X_MINUS, Amount{ 100 });
	auto world = b.build();
	REQUIRE(world.has_value());
	// asked: 7 of the doubly charged and 13 of the singly, +1 in excess. No cation's charge fits +1, so one x2+ is
	// kept back (-1 now), then one x-: 6 and 12, three quanta fewer, the least that closes
	const SpeciesAmount ask[] = { { X_TWO, Amount{ 7 } }, { X_MINUS, Amount{ 13 } } };
	REQUIRE(world->transfer(edge, a, ask, Energy{ 0 }) == Refusal::None);
	const StepTrace t = world->close_step();
	const CellState &to = t.after.cells[1];
	const int64_t moved_two = to.amount[static_cast<size_t>(X_TWO.index)], moved_minus = to.amount[static_cast<size_t>(X_MINUS.index)];
	CHECK(2 * moved_two == moved_minus);
	CHECK(moved_two == 6);
	CHECK(moved_minus == 12);
	CHECK(check_all(table(), t).empty());
	// a request that is neutral moves as asked
	std::vector<SpeciesAmount> neutral{ { X_TWO, Amount{ 5 } }, { X_MINUS, Amount{ 10 } }, { X, Amount{ 3 } } };
	neutral_part(table(), neutral);
	CHECK(neutral[0].amount.quanta == 5);
	CHECK(neutral[1].amount.quanta == 10);
	CHECK(neutral[2].amount.quanta == 3);
	// a lone ion does not move; what is uncharged still does
	std::vector<SpeciesAmount> lone{ { X_TWO, Amount{ 1 } }, { X, Amount{ 3 } } };
	neutral_part(table(), lone);
	CHECK(lone[0].amount.quanta == 0);
	CHECK(lone[1].amount.quanta == 3);
}

TEST_CASE("invariants: an unbalanced transform is detected even when recorded: C8, C1 (Stage 1)") {
	StepTrace t = clean();
	t.ledger.push_back(LedgerEntry{ LedgerEntry::Kind::Transform, EdgeId{}, A, CellId{}, { { X, Amount{ -1 } } }, Energy{}, 1 });
	amount(t.after, A, X) -= 1;
	const Violations v = check_all(table(), t);
	CHECK(has(v, "C8"));
	CHECK(has(v, "C1"));
	CHECK_FALSE(has(v, "C5")); // the ledger and the state agree; the entry itself is wrong
}

TEST_CASE("invariants: a negative amount is detected: C6 (Stage 1)") {
	StepTrace t = clean();
	// 200 x from A to B, recorded, though A holds 95: the totals and the ledger agree
	t.ledger.push_back(LedgerEntry{ LedgerEntry::Kind::Transfer, EdgeId{ 0 }, A, B, { { X, Amount{ 200 } } }, Energy{}, 0 });
	amount(t.after, A, X) -= 200;
	amount(t.after, B, X) += 200;
	const Violations v = check_all(table(), t);
	CHECK(has(v, "C6"));
	CHECK_FALSE(has(v, "C1"));
	CHECK_FALSE(has(v, "C5"));
}

TEST_CASE("invariants: a transfer off the topology is detected: C7 (Stage 1)") {
	const StepTrace honest = clean();
	{
		StepTrace t = honest;
		t.ledger[0].edge = EdgeId{ 9 }; // no such edge
		CHECK(has(check_all(table(), t), "C7"));
	}
	{
		StepTrace t = honest;
		t.edges[0].open = false; // a disconnected edge
		CHECK(has(check_all(table(), t), "C7"));
	}
	{
		StepTrace t = honest;
		t.edges[0].phases = PHASES_GAS; // a solid through a gas edge
		CHECK(has(check_all(table(), t), "C7"));
	}
	{
		StepTrace t = honest;
		t.edges[0].b = A; // the edge does not join the two cells
		CHECK(has(check_all(table(), t), "C7"));
	}
	{
		StepTrace t = honest;
		t.ledger[0].delta[0].amount = Amount{ -5 }; // a negative amount moved
		CHECK(has(check_all(table(), t), "C7"));
	}
	CHECK_FALSE(has(check_all(table(), honest), "C7"));
}

TEST_CASE("invariants: a trace of the wrong shape is one SHAPE violation; corrupt ids do not crash (Stage 1)") {
	{
		StepTrace t = clean();
		t.after.cells.pop_back();
		const Violations v = check_all(table(), t);
		REQUIRE(v.size() == 1);
		CHECK(has(v, "SHAPE"));
	}
	{
		StepTrace t = clean();
		t.after.cells[0].amount.push_back(0);
		CHECK(has(check_all(table(), t), "SHAPE"));
	}
	{
		StepTrace t = clean();
		t.ledger[0].from = CellId{ 40 };
		t.ledger[1].delta[0].species = SpeciesId{ 40 };
		const Violations v = check_all(table(), t);
		CHECK(has(v, "C5"));
		CHECK(has(v, "C8"));
	}
	{
		// extreme values wrap, they are not undefined (the sanitizer build runs this too)
		StepTrace t = clean();
		amount(t.after, A, X) = std::numeric_limits<int64_t>::max();
		amount(t.after, B, X2) = std::numeric_limits<int64_t>::max();
		t.after.cells[0].energy = std::numeric_limits<int64_t>::min();
		CHECK(has(check_all(table(), t), "C1"));
	}
}

TEST_CASE("invariants: the mass total is exact past 64 bits (Stage 1)") {
	// 4e18 quanta of a 1000 g/mol species: 4e27 units, far past an int64
	ExactMass big;
	big.add(4000000000000000000, 1000000000);
	ExactMass parts;
	for (int i = 0; i < 4; ++i) {
		parts.add(1000000000000000000, 1000000000);
	}
	CHECK(big == parts);
	CHECK(big.lo >= 0);
	CHECK(big.lo < (int64_t{ 1 } << 32));
	CHECK(big.grams() == doctest::Approx(4e9));
	ExactMass off = parts;
	off.add(1, 1); // one quantum of the lightest thing is seen
	CHECK_FALSE(off == big);
	// (Stage 546) a protein's, 2^36 ug/mol: the same sum as of its mass in a thousand parts, whatever its low bits
	const int64_t protein = 64641448000 + 777;
	ExactMass whole, split;
	whole.add(123456789012345, protein);
	for (int i = 0; i < 1000; ++i) {
		split.add(123456789012345, protein / 1000 + (i < protein % 1000 ? 1 : 0));
	}
	CHECK(whole == split);
	whole.add(-123456789012345, protein);
	CHECK(whole == ExactMass{});
}

// ------------------------------------------------------------------ thermal

namespace {

// One honest thermal step: hot water (cell 0) warms cold water (cell 1) and the room (cell 2).
StepTrace clean_thermal() {
	bool ok = false;
	World::Builder b(builtin_species());
	const CellId hot = b.add_cell("hot");
	const CellId cold = b.add_cell("cold");
	const CellId room = b.add_reservoir("room", 293.15);
	b.add_edge(hot, cold, PHASES_NONE, 5.0);
	b.add_edge(hot, room, PHASES_NONE, 1.0);
	b.set_amount(hot, builtin::water, amount_from_mol(1.0, ok)).set_temperature(hot, 360.0);
	b.set_amount(cold, builtin::water, amount_from_mol(1.0, ok)).set_temperature(cold, 300.0);
	auto world = b.build();
	REQUIRE(world.has_value());
	Simulation sim(std::move(*world));
	return sim.step();
}

} // namespace

TEST_CASE("invariants: an honest thermal step violates nothing (Stage 2)") {
	const StepTrace t = clean_thermal();
	REQUIRE(t.thermal);
	REQUIRE(t.ledger.size() == 2);
	const Violations v = check_all(builtin_species(), t);
	CHECK_MESSAGE(v.empty(), (v.empty() ? "" : v[0]));
	CHECK(entropy_change(builtin_species(), t) > 0.0);
}

TEST_CASE("invariants: heat flowing uphill is detected though energy is conserved: T1, T2 (Stage 2)") {
	StepTrace t = clean_thermal();
	// the first entry reversed, in the ledger and in the state: cold water heats hot water
	const int64_t q = t.ledger[0].energy.quanta;
	REQUIRE(q > 0);
	t.ledger[0].energy.quanta = -q;
	t.after.cells[0].energy += 2 * q;
	t.after.cells[1].energy -= 2 * q;
	const Violations v = check_all(builtin_species(), t);
	CHECK(has(v, "T1"));
	CHECK(has(v, "T2"));
	CHECK_FALSE(has(v, "C3"));
	CHECK_FALSE(has(v, "C5"));
}

TEST_CASE("invariants: T2 reads a cell of 5000 mol of water as finely as its whole amounts stand: nothing made, nothing read; a microjoule taken, seen (Stage 1384)") {
	// 90 L of water (a tap's main) and a little of it in another cell at its own temperature: water from the one into the
	// other makes no entropy but its quanta's rounding (1e-9 J over 293 K). The cell's heat is what is left of its energy
	// less 1.43e9 J of formation, a rounding unit of which is 2.4e-7 J, 8e-10 J/K at 20 C. The limit, set before the first
	// run: 5e-10 J/K, some eight units of the entropies' own sums (3.5e5 J/K), under half of what T2 lets by
	bool ok = false;
	World::Builder b(builtin_species());
	const CellId big = b.add_cell("main"), small = b.add_cell("cup");
	b.set_amount(big, builtin::water, amount_from_mol(5000.0, ok)).set_temperature(big, 293.15);
	b.set_amount(small, builtin::water, amount_from_mol(0.5, ok)).set_temperature(small, 293.15);
	auto world = b.build();
	REQUIRE(world.has_value());
	Simulation sim(std::move(*world));
	const StepTrace still = sim.step();
	REQUIRE(still.thermal);
	const auto w = static_cast<size_t>(builtin::water.index);
	const SpeciesDef &def = builtin_species().species(builtin::water);
	const auto from = static_cast<size_t>(big.index), to = static_cast<size_t>(small.index);
	const double kelvin = thermal_state(builtin_species(), still.before.cells[to]).temperature;
	double most = 0.0;
	int missed = 0;
	for (int i = 1; i <= 200; ++i) {
		StepTrace t = still;
		const int64_t n = 1234567891 * static_cast<int64_t>(i); // 1.2 mmol and up, to 0.25 mol
		const int64_t carried = std::llround(static_cast<double>(n) * 1e-3 * (def.hf + def.cp * (kelvin - T0)));
		t.after.cells[from].amount[w] -= n;
		t.after.cells[to].amount[w] += n;
		t.after.cells[from].energy -= carried;
		t.after.cells[to].energy += carried;
		most = std::max(most, std::fabs(entropy_change(builtin_species(), t)));
		t.after.cells[from].energy -= 1000; // 1 uJ gone: 3.4e-9 J/K
		missed += check_T2(builtin_species(), t).empty() ? 1 : 0;
	}
	MESSAGE("the most read of a move that makes none: " << most << " J/K");
	CHECK(most < 5e-10);
	CHECK(missed == 0);
}

TEST_CASE("invariants: entropy destroyed outside the ledger is detected: T2 (Stage 2)") {
	StepTrace t = clean_thermal();
	t.after.cells[0].energy += 500000000000; // 500 J from the cold cell to the hot one, unrecorded
	t.after.cells[1].energy -= 500000000000;
	const Violations v = check_all(builtin_species(), t);
	CHECK(has(v, "T2"));
	CHECK(has(v, "C5"));
	CHECK_FALSE(has(v, "T1")); // every recorded transfer ran downhill
	CHECK_FALSE(has(v, "C3"));
}

TEST_CASE("invariants: a cell without a temperature is detected: T3 (Stage 2)") {
	{
		StepTrace t = clean_thermal(); // a species without thermodynamic data appears
		t.after.cells[1].amount[static_cast<size_t>(builtin::copper_sulfate_trihydrate.index)] = 1000;
		CHECK(has(check_all(testing::unverified_table(), t), "T3"));
	}
	{
		StepTrace t = clean_thermal(); // a cell emptied: no heat capacity
		t.after.cells[1].amount[static_cast<size_t>(builtin::water.index)] = 0;
		CHECK(has(check_all(builtin_species(), t), "T3"));
	}
	{
		StepTrace t = clean_thermal(); // far below absolute zero
		t.after.cells[1].energy -= 1000000000000000;
		CHECK(has(check_all(builtin_species(), t), "T3"));
	}
}

TEST_CASE("invariants: a value that is not finite is detected: S1 (Stage 2)") {
	StepTrace t = clean_thermal();
	t.meta[2].reservoir_temperature = std::numeric_limits<double>::infinity();
	CHECK(has(check_all(builtin_species(), t), "S1"));
	StepTrace u = clean_thermal();
	u.meta.pop_back(); // and a thermal trace without its cells' kinds is malformed
	CHECK(has(check_all(builtin_species(), u), "SHAPE"));
}

// ---------------------------------------------------------------------- gas

namespace {

// One honest gas step: a flask of air, suddenly at 500 K, pushes air into the open air.
// cell 0: the flask (rigid), cell 1: the air (elastic)
StepTrace clean_gas() {
	bool ok = false;
	World::Builder b(builtin_species());
	const CellId flask = b.add_rigid_cell("flask", 250e-6);
	const CellId air = b.add_cell("air");
	b.add_edge(flask, air, PHASES_GAS);
	b.set_amount(flask, builtin::nitrogen, amount_from_mol(0.0104, ok)).set_amount(flask, builtin::glass, amount_from_mol(1.0, ok));
	b.set_temperature(flask, 500.0);
	b.set_amount(air, builtin::nitrogen, amount_from_mol(10.0, ok)).set_temperature(air, 293.15);
	auto world = b.build();
	REQUIRE(world.has_value());
	Simulation sim(std::move(*world));
	return sim.step();
}

} // namespace

TEST_CASE("invariants: an honest gas step violates nothing (Stage 4)") {
	const StepTrace t = clean_gas();
	REQUIRE(t.ledger.size() == 1);
	CHECK(t.ledger[0].from == CellId{ 0 });
	const Violations v = check_all(builtin_species(), t);
	CHECK_MESSAGE(v.empty(), (v.empty() ? "" : v[0]));
}

TEST_CASE("invariants: a rigid cell that is not exactly full is detected: V1 (Stage 4)") {
	const auto nitrogen = static_cast<size_t>(builtin::nitrogen.index);
	{
		StepTrace t = clean_gas(); // 1% more gas than fits
		t.after.cells[0].amount[nitrogen] += t.after.cells[0].amount[nitrogen] / 100;
		CHECK(has(check_all(builtin_species(), t), "V1"));
	}
	{
		StepTrace t = clean_gas(); // 1% less, and nothing says it was starved
		t.after.cells[0].amount[nitrogen] -= t.after.cells[0].amount[nitrogen] / 100;
		CHECK(has(check_all(builtin_species(), t), "V1"));
		t.starved[0] = 1; // marked starved, under-full is the model's declared limit
		CHECK_FALSE(has(check_all(builtin_species(), t), "V1"));
	}
}

TEST_CASE("invariants: a rigid cell sealed but not marked so is detected: V3 (Stage 4, Stage 28)") {
	StepTrace t = clean_gas();
	t.edges[0].open = false;
	CHECK(has(check_all(builtin_species(), t), "V3"));
	StepTrace u = clean_gas();
	u.edges[0].phases = PHASES_LIQUID; // open, but not to gas
	CHECK(has(check_all(builtin_species(), u), "V3"));
}

TEST_CASE("invariants: gas flowing into a full flask is detected though everything is conserved: T1 (Stage 4)") {
	StepTrace t = clean_gas();
	// the transfer reversed, in the ledger and in the state: air pushed into the over-full flask
	LedgerEntry &entry = t.ledger[0];
	const auto nitrogen = static_cast<size_t>(builtin::nitrogen.index);
	const int64_t n = entry.delta[0].amount.quanta;
	const int64_t e = entry.energy.quanta;
	std::swap(entry.from, entry.to);
	t.after.cells[0].amount[nitrogen] += 2 * n;
	t.after.cells[1].amount[nitrogen] -= 2 * n;
	t.after.cells[0].energy += 2 * e;
	t.after.cells[1].energy -= 2 * e;
	const Violations v = check_all(builtin_species(), t);
	CHECK(has(v, "T1"));
	CHECK(has(v, "V1")); // and the flask is over-full
	CHECK_FALSE(has(v, "C1"));
	CHECK_FALSE(has(v, "C5"));
}

// ------------------------------------------------------------------- phases

namespace {

std::vector<Reaction> shipped_reactions() {
	return std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end());
}

// One honest step of water under dry air: it evaporates to saturation.
StepTrace clean_phase(std::vector<Reaction> &equilibria) {
	bool ok = false;
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("cell");
	b.set_amount(cell, builtin::water, amount_from_mol(1.0, ok)).set_amount(cell, builtin::nitrogen, amount_from_mol(1.0, ok));
	b.set_temperature(cell, 298.15);
	auto world = b.build();
	REQUIRE(world.has_value());
	Simulation sim(std::move(*world), shipped_reactions());
	equilibria = sim.equilibria();
	return sim.step();
}

} // namespace

TEST_CASE("invariants: gas is judged by the room its cell had as it moved: a cell given more room after it is no fault, one given it before is, and one whose ledger does not tell of it: T1 (Stage 1680)") {
	const StepTrace clean = clean_gas();
	REQUIRE(clean.ledger[0].kind == LedgerEntry::Kind::Transfer);
	const auto flask = static_cast<size_t>(clean.ledger[0].from.index); // (over-full: its gas goes out of it)
	const auto with = [&](int at) { // the flask twice as large at the step's end, told of at `at` in the ledger (-1: not told)
		StepTrace t = clean;
		t.volume_before.clear();
		for (const CellMeta &m : t.meta) {
			t.volume_before.push_back(m.volume);
		}
		t.meta[flask].volume *= 2.0;
		if (at >= 0) {
			LedgerEntry grown{ LedgerEntry::Kind::Resize, EdgeId{}, clean.ledger[0].from, CellId{}, {}, Energy{}, 0 };
			grown.volume = t.meta[flask].volume;
			t.ledger.insert(t.ledger.begin() + at, grown);
		}
		return has(check_all(builtin_species(), t), "T1");
	};
	CHECK_FALSE(has(check_all(builtin_species(), clean), "T1"));
	CHECK_FALSE(with(1));
	CHECK(with(0));
	CHECK(with(-1));
}

TEST_CASE("invariants: a cell settled by its solve to less entropy is detected though everything is conserved: T1 (Stage 158)") {
	// one honest step of water under dry air, its settling the solve's (World::settle: an entry of no one reaction)
	bool ok = false;
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("cell");
	b.set_amount(cell, builtin::water, amount_from_mol(1.0, ok)).set_amount(cell, builtin::nitrogen, amount_from_mol(1.0, ok));
	b.set_temperature(cell, 298.15);
	auto world = b.build();
	REQUIRE(world.has_value());
	Simulation sim(std::move(*world), shipped_reactions());
	sim.set_solving(true);
	StepTrace t = sim.step();
	CHECK(check_all(builtin_species(), t, sim.equilibria()).empty());
	size_t settled = t.ledger.size();
	for (size_t i = 0; i < t.ledger.size(); ++i) {
		if (t.ledger[i].kind == LedgerEntry::Kind::Transform && t.ledger[i].extent == 0 && !t.ledger[i].delta.empty()) {
			settled = i;
		}
	}
	REQUIRE(settled < t.ledger.size());
	// the same change three times over, in the ledger and in the state: past the balance, further than it began
	for (SpeciesAmount &d : t.ledger[settled].delta) {
		t.after.cells[0].amount[static_cast<size_t>(d.species.index)] += 2 * d.amount.quanta;
		d.amount.quanta *= 3;
	}
	const Violations v = check_all(builtin_species(), t, sim.equilibria());
	CHECK(has(v, "T1"));
	CHECK(has(v, "P1")); // and it is not at its balance
	CHECK_FALSE(has(v, "C1"));
	CHECK_FALSE(has(v, "C5"));
}

TEST_CASE("invariants: a cell away from its phase equilibrium is detected: P1 (Stage 5)") {
	std::vector<Reaction> equilibria;
	const StepTrace honest = clean_phase(equilibria);
	// water's evaporation; water's ionisation (the neutralisation, Stage 43; in ions, Stage 63), the hydroxide's
	// precipitation and its dissolving in acid (Stage 44; in ions the second is the first and water's ionisation
	// together, kept as the route that works where hydroxide ions are a few quanta, Stage 63), the bisulfate's
	// dissociation and copper's hydrolysis (Stage 63), whose species the cell lacks; the weak acids and bases and
	// the gases' dissolving, the indicators and phthalic acid (Stage 64); the metals' hydrolysis and precipitates (Stage 76);
	// the complexes, EDTA's and its indicator's (Stage 81); triiodide, iodine with thiosulfate, permanganate with iron(II)
	// (Stage 91); copper's hydroxo complexes and its hydroxide dissolving in base (Stage 92); ethanol's, acetone's and
	// cyclohexane's evaporation (Stage 108)
	// (every one the table holds: no count of a table in a test, docs/WORKFLOW.md)
	size_t fast = 0;
	for (const Reaction &r : builtin_reactions()) {
		fast += r.kinetics().law == Kinetics::Law::Equilibrium ? 1 : 0;
	}
	REQUIRE(equilibria.size() == fast);
	CHECK(check_all(builtin_species(), honest, equilibria).empty());
	const auto water = static_cast<size_t>(builtin::water.index);
	const auto steam = static_cast<size_t>(builtin::steam.index);
	{
		StepTrace t = honest; // a tenth of the vapour back in the liquid: the air is too dry
		const int64_t n = t.after.cells[0].amount[steam] / 10;
		t.after.cells[0].amount[steam] -= n;
		t.after.cells[0].amount[water] += n;
		const Violations v = check_all(builtin_species(), t, equilibria);
		CHECK(has(v, "P1"));
		CHECK_FALSE(has(v, "C1"));
	}
	{
		StepTrace t = honest; // more vapour than the air can hold, over the liquid
		const int64_t n = t.after.cells[0].amount[steam] / 10;
		t.after.cells[0].amount[steam] += n;
		t.after.cells[0].amount[water] -= n;
		CHECK(has(check_all(builtin_species(), t, equilibria), "P1"));
	}
	{
		StepTrace t = honest; // the step undone: liquid under dry air
		t.after = t.before;
		t.ledger.clear();
		CHECK(has(check_all(builtin_species(), t, equilibria), "P1"));
	}
	CHECK_FALSE(has(check_all(builtin_species(), honest), "P1")); // not asked: no reactions given
}

TEST_CASE("invariants: P1 allows the rounding of a minor gas, and no more (Stage 19)") {
	// a cold condenser: a little water under dry air at 15 C, its steam a
	// small part of the gas. Gas moved after the equilibrium rounds each
	// species by up to a quantum per species of the table: for the steam that
	// shifts the affinity by RT N / n_steam, far more than RT N / n_gas.
	bool ok = false;
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("condenser");
	b.set_amount(cell, builtin::water, amount_from_mol(1e-4, ok)).set_amount(cell, builtin::nitrogen, amount_from_mol(2e-3, ok));
	b.set_temperature(cell, 288.15);
	auto world = b.build();
	REQUIRE(world.has_value());
	Simulation sim(std::move(*world), shipped_reactions());
	const StepTrace honest = sim.step();
	const std::vector<Reaction> equilibria = sim.equilibria();
	const auto steam = static_cast<size_t>(builtin::steam.index);
	REQUIRE(honest.after.cells[0].amount[static_cast<size_t>(builtin::water.index)] > 0); // liquid left: at saturation
	CHECK(check_all(builtin_species(), honest, equilibria).empty());
	const int64_t slack = builtin_species().species_count() + 1;
	{
		StepTrace t = honest; // what rounding can leave (half the bound: the honest state is up to a quantum short): no violation
		t.after.cells[0].amount[steam] -= slack / 2;
		t.after.cells[0].amount[static_cast<size_t>(builtin::nitrogen.index)] += slack / 2;
		CHECK_FALSE(has(check_P1(builtin_species(), t, equilibria), "P1"));
	}
	{
		StepTrace t = honest; // far more than rounding: the air too dry
		t.after.cells[0].amount[steam] -= 1000 * slack;
		t.after.cells[0].amount[static_cast<size_t>(builtin::nitrogen.index)] += 1000 * slack;
		CHECK(has(check_P1(builtin_species(), t, equilibria), "P1"));
	}
}

TEST_CASE("invariants: P1 takes a direction with no more left than its slack as spent: a film at the activity model's edge (Stage 175)") {
	// alum's dish as its play left it (Stage 175): 31 uL of a film at 19.995 mol/kg, the edge of the activity model's
	// range, where each reaction that would strengthen it stands with an affinity the edge holds. Its hydroxide's
	// dissolution had 13 quanta of hydrogen ion to go with, four of extent, at 21 kJ/mol: the check asked the direction
	// spent after four quanta, found one quantum of the ion left and an affinity still, and named it. (Stage 297) The
	// film is the tables' before potassium sulfate and its acid salt: with them it crystallizes off the edge
	// (Stage 944) and before aluminium sulfate and burnt alum, which dry it the same way
	const struct {
		const char *id;
		int64_t quanta;
	} held[] = { { "carbon_dioxide", 790817 }, { "water", 1702528925 }, { "steam", 6061953 }, { "nitrogen", 1488889526 }, { "oxygen", 395779653 }, { "hydrogen_ion", 13 },
		{ "hydroxide_ion", 1 }, { "sulfate_ion", 197855590 }, { "hydrogen_sulfate_ion", 19890624 }, { "potassium_ion", 415469850 }, { "bicarbonate_ion", 2 }, { "carbon_dioxide_aq", 513 },
		{ "aluminium_ion", 11 }, { "aluminium_hydroxo_ion", 65956 }, { "aluminium_hydroxide", 1856690 }, { "aluminium_tetrahydroxo", 1 }, { "hydrogen", 52323 }, { "ethanol", 283721 },
		{ "ethanol_vapour", 119194 }, { "aluminium", 64150004 }, { "potassium_alum", 15814392250 }, { "alum_trihydrate", 618539 } };
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	const CellId cell = b.add_cell("dish");
	for (const auto &h : held) {
		const SpeciesId s = table.find(h.id);
		REQUIRE(s.index >= 0);
		b.set_amount(cell, s, Amount{ h.quanta });
	}
	b.set_temperature(cell, 292.8404);
	auto world = b.build();
	REQUIRE(world.has_value());
	std::vector<Reaction> reactions;
	for (const Reaction &r : shipped_reactions()) {
		if (r.id() != "potassium_sulfate_crystallization" && r.id() != "potassium_bisulfate_crystallization" && r.id() != "aluminium_sulfate_crystallization" && r.id() != "burnt_alum_crystallization") {
			reactions.push_back(r);
		}
	}
	Simulation sim(std::move(*world), std::move(reactions));
	const StepTrace honest = sim.step();
	const std::vector<Reaction> equilibria = sim.equilibria();
	const auto acid = static_cast<size_t>(table.find("hydrogen_ion").index), bisulfate = static_cast<size_t>(table.find("hydrogen_sulfate_ion").index),
			   sulfate = static_cast<size_t>(table.find("sulfate_ion").index);
	const int64_t slack = table.species_count() + 1;
	// (Stage 321) with Pitzer's mixing terms the film's acid goes to its bisulfate whole (psi of H+, K+ and SO4 2-, at
	// these molalities, raises the ion's ln gamma by some 16): none is left, and the honest step is still not named
	REQUIRE(honest.after.cells[0].amount[acid] < 3 * slack); // (its dissolution's extent left: within the slack)
	CHECK_FALSE(has(check_all(table, honest, equilibria), "P1"));
	{
		// far more acid than the slack, out of its bisulfate: the dissolution has a thousand quanta to go, and is named.
		// (Stage 256) With a hundredth more water, so that the film has room within the activity model's range: the acid
		// alone carried it past, to 20.04, where nothing that would strengthen it is asked of it
		StepTrace t = honest;
		t.after.cells[0].amount[acid] += 3000 * slack;
		t.after.cells[0].amount[bisulfate] -= 3000 * slack;
		t.after.cells[0].amount[sulfate] += 3000 * slack;
		const auto water = static_cast<size_t>(table.find("water").index);
		t.after.cells[0].amount[water] += t.after.cells[0].amount[water] / 100;
		REQUIRE(ionic_strength(table, t.after.cells[0]) < MOST_IONIC_STRENGTH);
		const Violations v = check_P1(table, t, equilibria);
		CHECK(has(v, "P1"));
		CHECK(std::any_of(v.begin(), v.end(), [](const std::string &m) { return m.find("aluminium_hydroxide_dissolution") != std::string::npos; }));
	}
}

TEST_CASE("invariants: more liquid than the vessel holds is detected: V2 (Stage 5)") {
	StepTrace t = clean_gas();
	t.after.cells[0].amount[static_cast<size_t>(builtin::water.index)] = 20000000000000; // 20 mol: 361 mL in 250
	const Violations v = check_all(builtin_species(), t);
	CHECK(has(v, "V2"));
	CHECK(has(v, "V1"));
}

// ---------------------------------------------------------------- solutions

TEST_CASE("invariants: a solid without particles, or particles without a solid, is detected: X1 (Stage 6)") {
	const auto oxide = static_cast<size_t>(builtin::copper_oxide.index);
	const auto water = static_cast<size_t>(builtin::water.index);
	StepTrace honest = clean_thermal();
	REQUIRE(honest.after.cells[0].particles.size() == honest.after.cells[0].amount.size());
	CHECK_FALSE(has(check_all(builtin_species(), honest), "X1"));
	{
		StepTrace t = honest; // particles of a solid that is not there
		t.after.cells[0].particles[oxide] = 3;
		CHECK(has(check_all(builtin_species(), t), "X1"));
	}
	{
		StepTrace t = honest; // a solid in no particles
		t.after.cells[0].amount[oxide] = 1000;
		CHECK(has(check_all(builtin_species(), t), "X1"));
		t.after.cells[0].particles[oxide] = 1;
		CHECK_FALSE(has(check_all(builtin_species(), t), "X1"));
	}
	{
		StepTrace t = honest; // particles of a liquid
		t.after.cells[0].particles[water] = 1;
		CHECK(has(check_all(builtin_species(), t), "X1"));
	}
}

TEST_CASE("invariants: a dissolved species with no liquid is detected: X2 (Stage 6)") {
	StepTrace t = clean_thermal();
	t.after.cells[1].amount[static_cast<size_t>(builtin::copper_sulfate_aq.index)] = 1000000;
	CHECK_FALSE(has(check_all(builtin_species(), t), "X2")); // it has water to be in
	t.after.cells[1].amount[static_cast<size_t>(builtin::water.index)] = 0;
	t.after.cells[1].amount[static_cast<size_t>(builtin::glass.index)] = 1000000000000; // still a temperature
	CHECK(has(check_all(builtin_species(), t), "X2"));
}
