// The rate laws behind their one interface (GAME_SPEC §7 "Rate laws"; Stage 574, docs/TDD_574_RATE_LAWS.md): what every
// law of rates::laws() is held to, one added later too. Asked of each rated reaction of the table, in a cell that holds
// all it names, a law's driver and its extent are finite and never negative; nothing goes in no time, more goes in more
// time, and less where the affinity is less; nuclei come only of a law that bears them, and never fewer than none.
#include "../core/src/rates.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

using namespace chem;

namespace {

constexpr double ROOM_K = 298.15;
constexpr double ROOM_PA = 101325.0;
constexpr double HOT_K = 1200.0; // (where a gas burns)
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

rates::Ask ask_of(const World &world, CellId cell, const Reaction &reaction, double a, double kelvin, const std::vector<Reaction> &fast) {
	const double rt = GAS_CONSTANT * kelvin;
	return rates::Ask{ .table = world.species(),
		.state = world.snapshot_cell(cell),
		.reaction = reaction,
		.meta = &world.meta(cell),
		.a = a,
		.forward = a > 0.0,
		.temperature = kelvin,
		.pressure = ROOM_PA,
		.factor = 1.0 - exp(-std::fabs(a) / rt),
		.dissipation = 0.1,
		.fast = fast };
}

double extent(const rates::Law &law, const rates::Ask &ask, double seconds) {
	rates::Sizes sizes;
	return law.extent(ask, seconds, &sizes);
}

// The first of what every law is held to that `law` breaks, asked at `ask` and at half its affinity; empty: none.
// `moved`: the most it asked over a step (a law that asks nothing in every cell is broken too)
std::string fault(const rates::Law &law, const rates::Ask &ask, const rates::Ask &half, double &moved) {
	const double driver = law.driver(ask);
	if (!std::isfinite(driver) || driver < 0.0) {
		return "a driver not finite, or negative: " + std::to_string(driver);
	}
	// nothing in no time (but the rounding of a cube root, a surface's: a millionth of a quantum and less, either way)
	if (!(std::fabs(extent(law, ask, 0.0)) < ROUNDING)) {
		return "an extent in no time: " + std::to_string(extent(law, ask, 0.0));
	}
	double before = 0.0;
	for (const double seconds : { 1e-3, 0.1, 1.0, 10.0 }) {
		const double e = extent(law, ask, seconds), less = extent(law, half, seconds);
		if (!std::isfinite(e) || e < -ROUNDING) {
			return "an extent not finite, or negative: " + std::to_string(e) + " over " + std::to_string(seconds) + " s";
		}
		if (e < before * (1.0 - 1e-12) - ROUNDING) {
			return "less in more time: " + std::to_string(e) + " over " + std::to_string(seconds) + " s, " + std::to_string(before) + " in less";
		}
		if (less > e * (1.0 + 1e-12) + ROUNDING) {
			return "more at half the affinity: " + std::to_string(less) + " for " + std::to_string(e) + " over " + std::to_string(seconds) + " s";
		}
		before = e;
		moved = std::max(moved, e);
	}
	double per_second = -1.0;
	if (law.nuclei != nullptr && law.nuclei(ask, per_second) && (!std::isfinite(per_second) || per_second < 0.0)) {
		return "nuclei not finite, or fewer than none: " + std::to_string(per_second);
	}
	return {};
}

// Every rated reaction of the table of law `as`, asked of `law` (its own, or one broken on purpose), both ways, at the
// room's temperature and a flame's: the first fault found, or "asks nothing" where it moved nothing in every cell
std::string faults(const rates::Law &law, Kinetics::Law as, const std::vector<Reaction> &fast) {
	double moved = 0.0;
	for (const Reaction &reaction : builtin_reactions()) {
		if (reaction.kinetics().law != as) {
			continue;
		}
		CellId cell;
		const std::optional<World> world = cell_for(reaction, cell);
		if (!world.has_value()) {
			return std::string(reaction.id()) + ": no cell";
		}
		for (const double kelvin : { ROOM_K, HOT_K }) {
			for (const double a : { 2000.0, -2000.0 }) {
				const std::string f = fault(law, ask_of(*world, cell, reaction, a, kelvin, fast), ask_of(*world, cell, reaction, a / 2.0, kelvin, fast), moved);
				if (!f.empty()) {
					return std::string(reaction.id()) + ", A = " + std::to_string(a) + " J/mol at " + std::to_string(kelvin) + " K: " + f;
				}
			}
		}
	}
	return moved > ROUNDING ? std::string() : std::string("asks nothing in every cell");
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
	for (const rates::Law *law : rates::laws()) {
		const std::string found = faults(*law, law->law, fast);
		INFO(law->name);
		CHECK_MESSAGE(found.empty(), found);
	}
}

TEST_CASE("the rate laws' test fires on a law broken on purpose (Stage 574)") {
	const std::vector<Reaction> fast = testing::fast_equilibria();
	const rates::Law &first = rates::FIRST_ORDER;
	rates::Law broken = first;
	broken.extent = [](const rates::Ask &, double seconds, rates::Sizes *) { return 1.0 + seconds; }; // goes in no time
	CHECK(faults(broken, first.law, fast).find("in no time") != std::string::npos);
	broken.extent = [](const rates::Ask &, double seconds, rates::Sizes *) { return seconds < 1.0 ? seconds * 1e3 : 0.0; }; // turns back
	CHECK(faults(broken, first.law, fast).find("less in more time") != std::string::npos);
	broken.extent = [](const rates::Ask &ask, double seconds, rates::Sizes *) { return seconds * 1e3 / ask.factor; }; // more nearer balance
	CHECK(faults(broken, first.law, fast).find("half the affinity") != std::string::npos);
	broken.extent = [](const rates::Ask &, double, rates::Sizes *) { return 0.0; };
	CHECK(faults(broken, first.law, fast) == "asks nothing in every cell");
	broken = first;
	broken.driver = [](const rates::Ask &ask) { return ask.forward ? 1.0 : -1.0; };
	CHECK(faults(broken, first.law, fast).find("a driver not finite, or negative") != std::string::npos);
	rates::Law bears = rates::SURFACE;
	bears.nuclei = [](const rates::Ask &, double &per_second) {
		per_second = -1.0;
		return true;
	};
	CHECK(faults(bears, rates::SURFACE.law, fast).find("fewer than none") != std::string::npos);
}

namespace {

// the table's reactions at their own laws, but `instant`, given as a fast equilibrium (K1)
std::vector<Reaction> with_instant(std::string_view instant) {
	std::vector<Reaction> out;
	for (const Reaction &r : builtin_reactions()) {
		std::string why;
		std::optional<Reaction> again = Reaction::make(builtin_species(), r.id(), r.terms(), &why, r.id() == instant ? equilibrium() : r.kinetics());
		REQUIRE_MESSAGE(again.has_value(), why);
		out.push_back(std::move(*again));
	}
	return out;
}

// a kilogram of water at 25 C supersaturated with potassium chloride (6 mol/kg; its solubility some 4.8), a gram of its crystals
Simulation supersaturated(std::vector<Reaction> reactions) {
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("beaker");
	b.set_amount(cell, builtin::water, Amount{ static_cast<int64_t>(55.51 / MOL_PER_QUANTUM) });
	b.set_amount(cell, builtin::potassium_ion, Amount{ static_cast<int64_t>(6.0 / MOL_PER_QUANTUM) });
	b.set_amount(cell, builtin::chloride_ion, Amount{ static_cast<int64_t>(6.0 / MOL_PER_QUANTUM) });
	b.set_amount(cell, builtin::potassium_chloride, Amount{ static_cast<int64_t>(0.0134 / MOL_PER_QUANTUM) });
	b.set_particles(cell, builtin::potassium_chloride, 100);
	b.set_temperature(cell, ROOM_K);
	std::string why;
	std::optional<World> world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	return Simulation(std::move(*world), std::move(reactions));
}

} // namespace

TEST_CASE("the rate laws: lists changed between steps (K1) ask each reaction its own law, as a simulation built with them does, to the bit (Stage 574)") {
	// the table's first rated reaction made instant: every rated reaction after it one place on in the list
	std::string first;
	for (const Reaction &r : builtin_reactions()) {
		if (rates::law_of(r.kinetics().law) != nullptr) {
			first = std::string(r.id());
			break;
		}
	}
	REQUIRE(!first.empty());
	Simulation changed = supersaturated(with_instant(""));
	const auto own_laws = [](const Simulation &sim) {
		for (size_t r = 0; r < sim.rated().size(); ++r) {
			INFO(sim.rated()[r].id());
			CHECK(sim.rated_law(r) == rates::law_of(sim.rated()[r].kinetics().law));
		}
	};
	own_laws(changed);
	REQUIRE(changed.retable(builtin_species(), with_instant(first)));
	own_laws(changed);
	REQUIRE(changed.retable(builtin_species(), with_instant("")));
	own_laws(changed);
	REQUIRE(changed.retable(builtin_species(), with_instant(first)));
	Simulation built = supersaturated(with_instant(first));
	for (int i = 0; i < 20; ++i) {
		changed.step();
		built.step();
	}
	CHECK(changed.reaction_remainders() == built.reaction_remainders());
	const auto kcl = static_cast<size_t>(builtin::potassium_chloride.index);
	const CellState &a = changed.world().snapshot_cell(CellId{ 0 }), &b = built.world().snapshot_cell(CellId{ 0 });
	CHECK(a.amount[kcl] == b.amount[kcl]);
	CHECK(a.amount[kcl] > static_cast<int64_t>(0.0134 / MOL_PER_QUANTUM)); // (it grew)
	CHECK(a.particles[kcl] == b.particles[kcl]);
}
