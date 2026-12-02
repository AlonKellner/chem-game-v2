// The third primitive (GAME_SPEC §4.3, §9 "Cells and circuits"; Stage 110): a circuit's step, its legs applied at
// once. Alone a leg carries charge; the whole leaves every cell as charged as it was, balanced in every element with
// the electrons one electrode gives the other taking.
#include "chem/invariants.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <vector>

using namespace chem;

namespace {

// element M; m(s) a metal, m2+(aq) its ion, a-(aq) an anion
const SpeciesTable &table() {
	static const SpeciesTable t = [] {
		auto made = SpeciesTable::make({ { "M", 1000000 }, { "A", 1000000 } },
				{
						{ "m", "M", Phase::Solid, 0, Atoms{ { 1, 0 } } },
						{ "m_two", "M", Phase::Aqueous, 2, Atoms{ { 1, 0 } } },
						{ "a_minus", "A", Phase::Aqueous, -1, Atoms{ { 0, 1 } } },
						{ "a2", "A2", Phase::Gas, 0, Atoms{ { 0, 2 } } },
				});
		REQUIRE(made.has_value());
		return *made;
	}();
	return t;
}
constexpr SpeciesId M{ 0 }, M_TWO{ 1 }, A_MINUS{ 2 }, A2{ 3 };

// a rod, the liquid it stands in, a second liquid beside it, the second rod in that
struct Cell {
	World world;
	CellId rod, left, right, rod2, room;
	EdgeId touch, across, touch2, loose, heat;
};

Cell made() {
	World::Builder b(table());
	const CellId rod = b.add_cell("rod"), left = b.add_cell("left"), right = b.add_cell("right"), rod2 = b.add_cell("rod2");
	const CellId room = b.add_cell("sink"); // (a reservoir would make the world thermal: these species have no thermodynamics)
	const EdgeId touch = b.add_edge(rod, left, PHASES_NONE), across = b.add_edge(left, right, PHASES_LIQUID), touch2 = b.add_edge(right, rod2, PHASES_NONE);
	const EdgeId loose = b.add_edge(rod, right, PHASES_NONE), heat = b.add_edge(left, room, PHASES_NONE);
	b.set_amount(rod, M, Amount{ 1000 }).set_amount(rod2, M, Amount{ 1000 });
	b.set_amount(left, M_TWO, Amount{ 100 }).set_amount(left, A_MINUS, Amount{ 200 });
	b.set_amount(right, M_TWO, Amount{ 100 }).set_amount(right, A_MINUS, Amount{ 200 });
	for (const CellId c : { rod, left, right, rod2, room }) {
		b.set_energy(c, Energy{ 1000000 });
	}
	std::string why;
	auto world = b.build(&why);
	INFO(why);
	REQUIRE(world.has_value());
	return Cell{ std::move(*world), rod, left, right, rod2, room, touch, across, touch2, loose, heat };
}

// the rod dissolves 3 quanta (6 electrons out), the second takes 3 out of its liquid (6 in), and 6 anions move from
// the right to the left: every cell as charged as it was
std::vector<Leg> legs(const Cell &c) {
	return {
		Leg{ Leg::Kind::Electrode, c.touch, c.rod, c.left, { { M, Amount{ -3 } } }, { { M_TWO, Amount{ 3 } } }, -6, Energy{ 11 } },
		Leg{ Leg::Kind::Electrode, c.touch2, c.rod2, c.right, { { M, Amount{ 3 } } }, { { M_TWO, Amount{ -3 } } }, 6, Energy{ -11 } },
		Leg{ Leg::Kind::Migration, c.across, c.right, c.left, {}, { { A_MINUS, Amount{ 6 } } }, 0, Energy{ 5 } },
		Leg{ Leg::Kind::Energy, c.heat, c.left, c.room, {}, {}, 0, Energy{ 2 } },
	};
}

int64_t held(const World &w, CellId c, SpeciesId s) {
	return w.snapshot_cell(c).amount[static_cast<size_t>(s.index)];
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

} // namespace

TEST_CASE("conduct: a circuit's legs applied at once leave every cell neutral and the world whole (Stage 110)") {
	Cell c = made();
	const std::vector<Leg> l = legs(c);
	REQUIRE(c.world.conduct(l) == Refusal::None);
	CHECK(held(c.world, c.rod, M) == 997);
	CHECK(held(c.world, c.rod2, M) == 1003);
	CHECK(held(c.world, c.left, M_TWO) == 103);
	CHECK(held(c.world, c.left, A_MINUS) == 206);
	CHECK(held(c.world, c.right, M_TWO) == 97);
	CHECK(held(c.world, c.right, A_MINUS) == 194);
	CHECK(c.world.snapshot_cell(c.rod).energy == 1000000 - 11);
	CHECK(c.world.snapshot_cell(c.left).energy == 1000000 + 11 + 5 - 2);
	const StepTrace t = c.world.close_step();
	REQUIRE(t.ledger.size() == 1);
	CHECK(t.ledger[0].kind == LedgerEntry::Kind::Conduct);
	CHECK(t.ledger[0].legs == l);
	CHECK(check_all(table(), t).empty());
}

TEST_CASE("conduct: a circuit that would charge a cell, or whose electrons do not cancel, is refused and changes nothing (Stage 110)") {
	const auto refused = [](auto &&spoil, Refusal expected) {
		Cell c = made();
		std::vector<Leg> l = legs(c);
		spoil(c, l);
		const Snapshot before = c.world.snapshot();
		CHECK(c.world.conduct(l) == expected);
		const Snapshot after = c.world.snapshot();
		CHECK(after.cells == before.cells);
		CHECK(c.world.close_step().ledger.empty());
	};
	// the migration left out: the left gains 6 of charge, the right loses 6
	refused([](Cell &, std::vector<Leg> &l) { l.erase(l.begin() + 2); }, Refusal::Charged);
	// half of the migration: each still charged by 3
	refused([](Cell &, std::vector<Leg> &l) { l[2].liquid[0].amount.quanta = 3; }, Refusal::Charged);
	// an electrode's electrons not its species' charge
	refused([](Cell &, std::vector<Leg> &l) { l[0].electrons = -4; }, Refusal::Unbalanced);
	// balanced electrodes whose electrons do not cancel: the first gives 6, the second takes 4 (2 quanta)
	refused(
			[](Cell &, std::vector<Leg> &l) {
				l[1].metal[0].amount.quanta = 2;
				l[1].liquid[0].amount.quanta = -2;
				l[1].electrons = 4;
			},
			Refusal::Unbalanced);
	// an atom made from nothing at an electrode
	refused([](Cell &, std::vector<Leg> &l) { l[0].metal[0].amount.quanta = -2; }, Refusal::Unbalanced);
	// a leg along an edge that does not join its cells
	refused([](Cell &c, std::vector<Leg> &l) { l[0].edge = c.loose; }, Refusal::NotOnEdge);
	// more of the metal than the rod holds
	refused(
			[](Cell &, std::vector<Leg> &l) {
				l[0].metal[0].amount.quanta = -2000;
				l[0].liquid[0].amount.quanta = 2000;
				l[0].electrons = -4000;
				l[1].metal[0].amount.quanta = 2000;
				l[1].liquid[0].amount.quanta = -2000;
				l[1].electrons = 4000;
				l[2].liquid[0].amount.quanta = 4000;
			},
			Refusal::Insufficient);
	// a gas migrating
	refused([](Cell &, std::vector<Leg> &l) { l[2].liquid.push_back({ A2, Amount{ 1 } }); }, Refusal::PhaseNotAllowed);
	// a leg's own matter that is not there: an energy leg carrying an ion
	refused([](Cell &, std::vector<Leg> &l) { l[3].liquid.push_back({ A_MINUS, Amount{ 1 } }); }, Refusal::BadValue);
}

TEST_CASE("conduct: C5 and C8 replay and judge a circuit's entry as a whole (Stage 110)") {
	Cell c = made();
	REQUIRE(c.world.conduct(legs(c)) == Refusal::None);
	const StepTrace clean = c.world.close_step();
	REQUIRE(check_all(table(), clean).empty());
	SUBCASE("C5: a leg the state does not show") {
		StepTrace t = clean;
		t.ledger[0].legs[2].liquid[0].amount.quanta = 4;
		CHECK(has(check_all(table(), t), "C5"));
	}
	SUBCASE("C8: the half-reactions together not balanced") {
		StepTrace t = clean;
		t.ledger[0].legs[0].metal[0].amount.quanta = -4; // an atom of the metal from nowhere, as the ledger has it
		CHECK(has(check_all(table(), t), "C8"));
	}
	SUBCASE("N1: a cell left charged, as the state has it") {
		StepTrace t = clean;
		t.after.cells[static_cast<size_t>(c.left.index)].amount[static_cast<size_t>(A_MINUS.index)] -= 6;
		CHECK(has(check_all(table(), t), "N1"));
	}
}
