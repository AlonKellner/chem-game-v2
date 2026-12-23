// Bromine and chlorine water (Stage 898, GAME_SPEC §8; docs/TDD_898_BROMINE_AND_CHLORINE_WATER.md): the halogens' balances in water by the
// NBS tables, held to solubilities nothing here was set by. The limits were written before any was run.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>

using namespace chem;
using namespace chem::builtin;

namespace {

// a flask of 2 L with a kilogram of water, settled with what `put` gives it
template <typename Put>
World settled(double celsius, const Put &put) {
	World::Builder b(builtin_species());
	bool ok = false;
	const CellId room = b.add_cell("room"), flask = b.add_rigid_cell("flask", 2e-3);
	b.set_amount(room, nitrogen, amount_from_mol(40.0, ok));
	b.set_amount(flask, water, amount_from_mol(1.0 / 0.018015, ok));
	put(b, flask);
	b.set_temperature(room, celsius + 273.15).set_temperature(flask, celsius + 273.15);
	std::string why;
	auto world = build_settled(b, builtin_reactions(), &why);
	REQUIRE_MESSAGE(world, why);
	return std::move(*world);
}
constexpr CellId FLASK{ 1 };
double warm(const World &w) {
	double kelvin = 0.0;
	REQUIRE(w.temperature(FLASK, kelvin));
	return kelvin;
}

// chlorine dissolved in all, mol/kg, under `bar` of it: two flasks about it, straight between
double chlorine_under(double celsius, double bar) {
	double warms = 0.0; // (it warms as it goes in, half a degree: begun as much cooler, so that it ends at `celsius`)
	const auto at = [&](double mol, double &p) {
		const World w = settled(celsius - warms, [&](World::Builder &b, CellId f) { bool ok = false; b.set_amount(f, chlorine, amount_from_mol(mol, ok)); });
		const double gas = w.amount(FLASK, chlorine).mol(), t = warm(w);
		warms += t - 273.15 - celsius;
		p = gas * GAS_CONSTANT * t / 1.0e-3 * 1e-5; // (a litre of gas over the water, within its swelling)
		return mol - gas;
	};
	double lo = 0.01, hi = 0.4, p = 0.0, in = 0.0;
	for (int k = 0; k < 24; ++k) {
		const double mid = 0.5 * (lo + hi);
		in = at(mid, p);
		if (k == 23) {
			CHECK(std::abs(warms) < 2.0);
		}
		(p < bar ? lo : hi) = mid;
	}
	return in;
}

} // namespace

TEST_CASE("measured: chlorine dissolves in water as the IUPAC series and Whitney and Vivian give (Stage 898)") {
	const struct {
		const char *who;
		double celsius, bar, mol; // mol/kg
	} points[] = {
		{ "IUPAC", 10.0, 1.01325, 2.48e-3 / (1 - 2.48e-3) * 55.51 }, { "IUPAC", 20.0, 1.01325, 1.88e-3 / (1 - 1.88e-3) * 55.51 }, { "IUPAC", 30.0, 1.01325, 1.50e-3 / (1 - 1.50e-3) * 55.51 },
		{ "IUPAC", 40.0, 1.01325, 1.23e-3 / (1 - 1.23e-3) * 55.51 }, { "IUPAC", 50.0, 1.01325, 1.06e-3 / (1 - 1.06e-3) * 55.51 }, { "IUPAC", 60.0, 1.01325, 0.939e-3 / (1 - 0.939e-3) * 55.51 },
		{ "Whitney", 15.0, 0.951 * 1.01325, 8.25 / 70.906 }, { "Whitney", 20.0, 0.965 * 1.01325, 7.25 / 70.906 }, { "Whitney", 25.0, 0.961 * 1.01325, 6.28 / 70.906 },
	};
	for (const auto &p : points) {
		const double ours = chlorine_under(p.celsius, p.bar);
		MESSAGE(std::string(p.who) << " " << p.celsius << " C: " << ours << " mol/kg, measured " << p.mol << ", " << ours / p.mol << " times");
		CHECK(std::abs(ours / p.mol - 1.0) < 0.10);
	}
}

TEST_CASE("measured: bromine dissolves in potassium bromide as Boericke and Worley measured (Stage 898)") {
	// free bromine held at what water alone holds, 34 g/L; the total by the flask's own tribromide
	const double free = 34.0 / 159.808;
	const struct {
		double kbr, grams;
	} points[] = { { 0.01, 35 }, { 0.05, 41 }, { 0.1, 49.3 }, { 0.2, 67.3 }, { 0.5, 119 }, { 1.0, 216.5 } };
	for (const auto &p : points) {
		double lo = free, hi = free + 2.0, held = 0.0;
		for (int k = 0; k < 22; ++k) {
			const double mid = 0.5 * (lo + hi);
			const World w = settled(25.0, [&](World::Builder &b, CellId f) {
				bool ok = false;
				b.set_amount(f, bromine_aq, amount_from_mol(mid, ok)).set_amount(f, bromide_ion, amount_from_mol(p.kbr, ok)).set_amount(f, potassium_ion, amount_from_mol(p.kbr, ok));
			});
			held = mid - w.amount(FLASK, bromine_vapour).mol();
			(w.amount(FLASK, bromine_aq).mol() < free ? lo : hi) = mid;
		}
		const double ours = held * 159.808;
		MESSAGE(p.kbr << " mol/L of KBr: " << ours << " g, measured " << p.grams << ", " << ours / p.grams << " times");
		CHECK(std::abs(ours / p.grams - 1.0) < 0.15);
	}
}

TEST_CASE("displacement: chlorine turns bromide to bromine and bromine iodide to iodine, none the other way (Stage 898)") {
	const auto mix = [](SpeciesId halogen, SpeciesId halide) {
		return settled(25.0, [&](World::Builder &b, CellId f) {
			bool ok = false;
			b.set_amount(f, halogen, amount_from_mol(0.01, ok)).set_amount(f, halide, amount_from_mol(0.1, ok)).set_amount(f, sodium_ion, amount_from_mol(0.1, ok));
		});
	};
	const auto all = [](const World &w, SpeciesId a, SpeciesId g, SpeciesId three) { return w.amount(FLASK, a).mol() + (g.index >= 0 ? w.amount(FLASK, g).mol() : 0.0) + w.amount(FLASK, three).mol(); };
	CHECK(all(mix(chlorine_aq, bromide_ion), bromine_aq, bromine_vapour, tribromide_ion) == doctest::Approx(0.01).epsilon(0.01));
	CHECK(all(mix(bromine_aq, iodide_ion), iodine_aq, iodine_vapour, triiodide_ion) == doctest::Approx(0.01).epsilon(0.01));
	CHECK(mix(bromine_aq, chloride_ion).amount(FLASK, chlorine_aq).mol() < 1e-6);
	CHECK(mix(iodine_aq, bromide_ion).amount(FLASK, bromine_aq).mol() < 1e-6);
}
