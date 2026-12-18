// The rate laws behind their one interface (GAME_SPEC §7 "Rate laws"; Stage 574, docs/TDD_574_RATE_LAWS.md): what every
// law of rates::laws() is held to, one added later too. Asked of each rated reaction of the table, in a cell that holds
// all it names, a law's driver and its extent are finite and never negative; nothing goes in no time, more goes in more
// time, and less where the affinity is less; nuclei come only of a law that bears them, and never fewer than none.
#include "../core/src/rates.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <set>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double ROOM_K = 298.15;
constexpr double ROOM_PA = 101325.0;
constexpr double ROUNDING = 1e-3; // quanta of extent

// a cell of a litre's water and a millimole of each species the reaction names (by its coefficient), a solid as a
// thousand grains, its charge made nought by sodium's or chloride's ions
std::optional<World> cell_for(const Reaction &reaction, CellId &cell) {
	World::Builder b(builtin_species());
	cell = b.add_cell("cell");
	b.set_amount(cell, builtin::water, Amount{ static_cast<int64_t>(55.5 / MOL_PER_QUANTUM) });
	const int64_t each = static_cast<int64_t>(1e-3 / MOL_PER_QUANTUM);
	int64_t charge = 0; // (quanta of charge: what a spectator's ions make nought)
	for (const Term &t : reaction.terms()) {
		if (t.species == builtin::water) {
			continue;
		}
		const int64_t put = each * (t.nu < 0 ? -t.nu : t.nu);
		b.set_amount(cell, t.species, Amount{ put });
		charge += put * builtin_species().species(t.species).charge;
		if (builtin_species().species(t.species).phase == Phase::Solid) {
			b.set_particles(cell, t.species, 1000);
		}
	}
	if (charge != 0) {
		b.set_amount(cell, charge > 0 ? builtin::chloride_ion : builtin::sodium_ion, Amount{ charge > 0 ? charge : -charge });
	}
	b.set_temperature(cell, ROOM_K);
	std::string why;
	std::optional<World> world = b.build(&why);
	if (!world) {
		MESSAGE((std::string(reaction.id()) + ": " + why));
	}
	return world;
}

rates::Ask ask_of(const World &world, CellId cell, const Reaction &reaction, double a, const std::vector<Reaction> &fast) {
	const double rt = GAS_CONSTANT * ROOM_K;
	return rates::Ask{ .table = world.species(),
		.state = world.snapshot_cell(cell),
		.reaction = reaction,
		.meta = &world.meta(cell),
		.a = a,
		.forward = a > 0.0,
		.temperature = ROOM_K,
		.pressure = ROOM_PA,
		.factor = 1.0 - exp(-std::fabs(a) / rt),
		.dissipation = 0.1,
		.fast = fast };
}

double extent(const rates::Law &law, const rates::Ask &ask, double seconds) {
	rates::Sizes sizes;
	return law.extent(ask, seconds, &sizes);
}

} // namespace

TEST_CASE("the list of rate laws: each law once, found by its kind; none for an equilibrium (Stage 574)") {
	std::set<Kinetics::Law> kinds;
	std::set<std::string> names;
	for (const rates::Law *law : rates::laws()) {
		REQUIRE(law != nullptr);
		CHECK(kinds.insert(law->law).second);
		CHECK(names.insert(law->name).second);
		CHECK(rates::law_of(law->law) == law);
		CHECK(law->driver != nullptr);
		CHECK(law->extent != nullptr);
		CHECK((law->nuclei != nullptr) == law->surface); // (a law at a solid's surface bears its nuclei)
	}
	CHECK(rates::law_of(Kinetics::Law::Equilibrium) == nullptr);
	CHECK(rates::law_of(Kinetics::Law::None) == nullptr);
	// every reaction the table rates goes by a law of the list
	for (const Reaction &r : builtin_reactions()) {
		if (r.kinetics().law != Kinetics::Law::Equilibrium && r.kinetics().law != Kinetics::Law::None) {
			CHECK_MESSAGE(rates::law_of(r.kinetics().law) != nullptr, r.id());
		}
	}
}

TEST_CASE("every rate law: its driver and extent finite and never negative, none in no time, more in more time and at more affinity (Stage 574)") {
	const std::vector<Reaction> fast = testing::fast_equilibria();
	int asked = 0;
	std::set<Kinetics::Law> seen;
	for (const Reaction &reaction : builtin_reactions()) {
		const rates::Law *law = rates::law_of(reaction.kinetics().law);
		if (law == nullptr) {
			continue;
		}
		CellId cell;
		const std::optional<World> world = cell_for(reaction, cell);
		REQUIRE(world.has_value());
		for (const double a : { 2000.0, -2000.0 }) {
			INFO(reaction.id() << ", A = " << a << " J/mol");
			const rates::Ask ask = ask_of(*world, cell, reaction, a, fast), half = ask_of(*world, cell, reaction, a / 2.0, fast);
			const double driver = law->driver(ask);
			CHECK(std::isfinite(driver));
			CHECK(driver >= 0.0);
			// nothing in no time (but the rounding of a cube root, a surface's: a millionth of a quantum and less, either way)
			CHECK(std::fabs(extent(*law, ask, 0.0)) < ROUNDING);
			double before = 0.0;
			for (const double seconds : { 1e-3, 0.1, 1.0, 10.0 }) {
				const double e = extent(*law, ask, seconds);
				CHECK(std::isfinite(e));
				CHECK(e >= -ROUNDING);
				CHECK(e >= before * (1.0 - 1e-12) - ROUNDING);
				CHECK(extent(*law, half, seconds) <= e * (1.0 + 1e-12) + ROUNDING);
				before = e;
			}
			double per_second = -1.0;
			if (law->nuclei != nullptr && law->nuclei(ask, per_second)) {
				CHECK(std::isfinite(per_second));
				CHECK(per_second >= 0.0);
			}
			++asked;
		}
		seen.insert(law->law);
	}
	CHECK(asked > 0);
	CHECK(seen.size() == rates::laws().size()); // (the table rates a reaction by each)
}
