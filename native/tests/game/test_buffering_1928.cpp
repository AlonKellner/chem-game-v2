// How far a change moves a solution's pH (GAME_SPEC §13.24, Stage 1928), held to the kernel's own: the same pinch of acid put
// in the cell, its equilibrium solved again and its pH read (chem::ph).
#include "lab/buffering.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"
#include "chem/equilibrium.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <optional>
#include <string>

using namespace chem;

namespace {
struct Put {
	const char *species;
	double mol;
};
struct Read {
	std::vector<double> quanta;
	double ph = 0.0;
};
std::vector<Reaction> all() {
	return std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end());
}
Read solved(const std::vector<Put> &puts) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	const CellId x = b.add_cell("x");
	for (const Put &p : puts) {
		const SpeciesId s = table.find(p.species);
		REQUIRE_MESSAGE(s.index >= 0, p.species);
		b.set_amount(x, s, Amount{ static_cast<int64_t>(std::llround(p.mol / MOL_PER_QUANTUM)) });
	}
	b.set_temperature(x, 298.15);
	std::string why;
	std::optional<World> world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	Simulation sim(*world, all());
	sim.set_checking(false);
	Read out;
	out.quanta = sim.speciation(sim.world().snapshot_cell(x), sim.world().meta(x));
	REQUIRE(chem::ph(table, out.quanta, 298.15, out.ph));
	return out;
}
int32_t at(const char *s) { return builtin_species().find(s).index; }
} // namespace

TEST_CASE("buffering: a pinch of acid moves the pH as the kernel's own solve of the cell with it in does: strong acid, strong base, a buffer, carbonate (Stage 1928)") {
	const struct {
		const char *what;
		std::vector<Put> puts;
		double pinch;
	} rows[] = {
		{ "0.1 mol/kg hydrochloric acid", { { "water", 5.55 }, { "hydrogen_ion", 0.01 }, { "chloride_ion", 0.01 } }, 1e-5 },
		{ "0.1 mol/kg lye", { { "water", 5.55 }, { "sodium_ion", 0.01 }, { "hydroxide_ion", 0.01 } }, 1e-5 },
		{ "an acetate buffer", { { "water", 5.55 }, { "acetic_acid_aq", 0.005 }, { "sodium_ion", 0.005 }, { "acetate_ion", 0.005 } }, 1e-5 },
		{ "bicarbonate", { { "water", 5.55 }, { "sodium_ion", 0.01 }, { "bicarbonate_ion", 0.01 } }, 1e-6 },
	};
	const std::vector<Reaction> equilibria = all();
	for (const auto &row : rows) {
		INFO(std::string(row.what));
		const Read before = solved(row.puts);
		std::vector<Put> more = row.puts;
		more.push_back({ "hydrogen_ion", 0.0 });
		more.push_back({ "chloride_ion", 0.0 });
		double h = row.pinch, cl = row.pinch;
		for (const Put &p : row.puts) {
			h += std::string(p.species) == "hydrogen_ion" ? p.mol : 0.0;
			cl += std::string(p.species) == "chloride_ion" ? p.mol : 0.0;
		}
		more[more.size() - 2].mol = h;
		more[more.size() - 1].mol = cl;
		const double kernel = solved(more).ph - before.ph;
		const std::pair<int32_t, double> pinch[] = { { at("hydrogen_ion"), row.pinch }, { at("chloride_ion"), row.pinch } };
		const std::optional<double> told = lab::Buffering(builtin_species(), equilibria, before.quanta).ph_per_second(pinch);
		REQUIRE(told.has_value());
		MESSAGE(std::string(row.what) << ": pH " << before.ph << ", kernel " << kernel << ", told " << *told);
		CHECK(*told < 0.0);
		CHECK(*told == doctest::Approx(kernel).epsilon(0.15)); // (ideal slopes: the activities' own change is left out)
	}
}

TEST_CASE("buffering: neutralisation, and an acid giving its hydrogen up, move no pH of their own; no water, no number (Stage 1928)") {
	const std::vector<Reaction> equilibria = all();
	const Read r = solved({ { "water", 5.55 }, { "acetic_acid_aq", 0.005 }, { "sodium_ion", 0.005 }, { "acetate_ion", 0.005 } });
	const lab::Buffering b(builtin_species(), equilibria, r.quanta);
	const std::pair<int32_t, double> acid[] = { { at("hydrogen_ion"), 1e-3 } };
	const std::pair<int32_t, double> neutral[] = { { at("hydrogen_ion"), -1e-3 }, { at("hydroxide_ion"), -1e-3 }, { at("water"), 1e-3 } };
	const std::pair<int32_t, double> gives[] = { { at("acetic_acid_aq"), -1e-3 }, { at("acetate_ion"), 1e-3 }, { at("hydrogen_ion"), 1e-3 } };
	const double whole = std::fabs(b.ph_per_second(acid).value());
	CHECK(whole > 1e-3);
	CHECK(std::fabs(b.ph_per_second(neutral).value()) < 1e-6 * whole);
	CHECK(std::fabs(b.ph_per_second(gives).value()) < 1e-6 * whole);
	const std::vector<double> dry(r.quanta.size(), 0.0);
	CHECK(!lab::Buffering(builtin_species(), equilibria, dry).ph_per_second(acid).has_value());
}
