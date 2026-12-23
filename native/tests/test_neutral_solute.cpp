// A neutral solute's own terms (Stage 850, GAME_SPEC §10, A neutral solute): sucrose's lambda and mu
#include "chem/builtin_ids.hpp"
#include "tables.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

using namespace chem;

namespace {

constexpr double MW = 0.018015; // kg/mol

int64_t quanta_of(double n) { return static_cast<int64_t>(std::llround(n / MOL_PER_QUANTUM)); }

struct Sucrose {
	const SpeciesTable &t;
	SpeciesId s;
	CellState cell;
	explicit Sucrose(const SpeciesTable &table) : t(table), s(table.find("sucrose_aq")), cell{ std::vector<int64_t>(static_cast<size_t>(table.species_count()), 0), 0, {} } {
		cell.amount[static_cast<size_t>(builtin::water.index)] = quanta_of(1.0 / MW); // a kilogram
	}
	void molal(double m) { cell.amount[static_cast<size_t>(s.index)] = quanta_of(m); }
	double a_w() { return activity(t, cell, builtin::water); }
	double phi(double m) {
		molal(m);
		return -std::log(a_w()) / (MW * m);
	}
};

} // namespace

TEST_CASE("measured: sucrose: water's activity at 25 C against three sets it was not fitted to (Stage 850)") {
	Sucrose x(builtin_species());
	REQUIRE(x.s.index >= 0);
	// (doi 10.1016/j.jct.2017.08.023; 10.1021/acs.jced.9b00694; 10.1021/acs.jced.7b00682; 298.15 K, by Chemeo's compilation)
	const std::vector<std::pair<double, double>> checks{ { 0.5592, 0.9895 }, { 0.6366, 0.9878 }, { 0.7481, 0.9855 }, { 1.0747, 0.9781 },
		{ 0.8346, 0.9839 }, { 1.331, 0.9738 }, { 1.7077, 0.9658 }, { 2.0845, 0.9538 }, { 2.3538, 0.9464 }, { 0.5202, 0.9902 }, { 0.7235, 0.9857 },
		{ 0.9648, 0.9802 }, { 1.0253, 0.9791 } };
	for (const auto &[m, a] : checks) {
		x.molal(m);
		CAPTURE(m);
		CHECK(std::fabs(x.a_w() - a) < 0.0025);
	}
	// and the set it was fitted to (doi 10.1016/j.fluid.2016.12.024), within its own scatter
	for (const auto &[m, a] : std::vector<std::pair<double, double>>{ { 0.4335, 0.9919 }, { 1.0002, 0.9807 }, { 1.7817, 0.9633 }, { 2.8242, 0.9360 }, { 4.2075, 0.8994 }, { 5.328, 0.8697 } }) {
		x.molal(m);
		CAPTURE(m);
		CHECK(std::fabs(x.a_w() - a) < 0.0015);
	}
	// its osmotic coefficient at one molal: 1 + lambda + 2 mu
	CHECK(x.phi(1.0) == doctest::Approx(1.0 + 0.1182 + 2.0 * -0.00286).epsilon(1e-6));
}

TEST_CASE("a neutral solute: its ln gamma and water's ln a are one excess's (Gibbs and Duhem) (Stage 850)") {
	Sucrose x(builtin_species());
	// n_w d ln a_w + n_s d ln a_s = 0 along a path of rising molality, by central differences
	const double n_w = 1.0 / MW;
	for (const double m : { 0.1, 0.5, 1.0, 2.0, 3.0 }) {
		const double h = 1e-4 * m;
		x.molal(m + h);
		const double aw_hi = std::log(x.a_w()), as_hi = std::log(activity(x.t, x.cell, x.s));
		x.molal(m - h);
		const double aw_lo = std::log(x.a_w()), as_lo = std::log(activity(x.t, x.cell, x.s));
		CAPTURE(m);
		CHECK(std::fabs(n_w * (aw_hi - aw_lo) + m * (as_hi - as_lo)) < 1e-6 * m * std::fabs(as_hi - as_lo) + 1e-9);
		// ln gamma 2 lambda m + 3 mu m^2
		x.molal(m);
		CHECK(std::log(activity(x.t, x.cell, x.s) / m) == doctest::Approx((2.0 * 0.1182 + 3.0 * -0.00286 * m) * m).epsilon(1e-6));
	}
}

TEST_CASE("a neutral solute: with ions' interactions off (the knob S1) it mixes ideally, as before (Stage 850)") {
	const SpeciesTable ideal = builtin_species().idealised(IdealParts{ .electrolyte = true });
	CHECK(ideal.solution().neutrals.empty());
	Sucrose x(ideal);
	x.molal(1.0);
	CHECK(x.a_w() == doctest::Approx(std::exp(-MW)).epsilon(1e-9)); // Raoult's, one particle a mole
	CHECK(activity(x.t, x.cell, x.s) == doctest::Approx(1.0).epsilon(1e-9));
}
