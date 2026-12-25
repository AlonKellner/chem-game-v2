// (Stage 1294) Saltpetre's crystals grow by its own measured law (GAME_SPEC §7, §9): Miller and Rawlings 1994
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"


#include <doctest/doctest.h>

#include <cmath>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

using namespace chem;

namespace {

int64_t quanta(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a.quanta;
}

// a kilogram of water and what is put in it (mol), settled at its fast equilibria at T
CellState settled_with(std::initializer_list<std::pair<SpeciesId, double>> put, double kelvin, int64_t pieces = 0) {
	CellState state{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0,
		std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0) };
	testing::put_amount(builtin_species(), state, builtin::water, quanta(1.0 / 0.018015));
	for (const auto &[s, mol] : put) {
		testing::put_amount(builtin_species(), state, s, quanta(mol));
		if (s == builtin::potassium_nitrate) {
			state.particles[static_cast<size_t>(s.index)] = pieces;
		}
	}
	return testing::settled(state, kelvin);
}

double affinity_at(double m, double kelvin) {
	m = std::round(m * 1e12) / 1e12;
	bool defined = false;
	const double a = affinity(builtin_species(), settled_with({ { builtin::potassium_ion, m }, { builtin::nitrate_ion, m } }, kelvin),
			builtin_reactions()[builtin::reaction::potassium_nitrate_crystallization].terms(), kelvin, defined);
	REQUIRE(defined);
	return a;
}

// the model's own saturation molality at T, by halves
double saturated_at(double kelvin) {
	double low = 0.5, high = 12.0;
	for (int i = 0; i < 40; ++i) {
		(affinity_at(0.5 * (low + high), kelvin) > 0.0 ? high : low) = 0.5 * (low + high);
	}
	return 0.5 * (low + high);
}

} // namespace

TEST_CASE("measured: saltpetre grows at Miller and Rawlings' rate at their supersaturations, 30 C (Stage 1294)") {
	// Miller and Rawlings, AIChE J. 40(8) 1312 (1994), Table 4: G = exp(8.849) S^1.32, S = (C - Csat) / Csat, C in g of
	// KNO3 per g of water; G in um/min (the paper prints no unit: its Table 5's seeds, 212 um grown to 895-1042 um over its
	// 80-minute runs, hold only that). A size's growth, so each face moves at G / 2: the surface step's moles a m2 a second,
	// G / 2 rho / M (2104 kg/m3, 0.10110 kg/mol). Their runs cooled from about 32 to 28 C: held at 30 C
	using namespace builtin;
	const Reaction &r = builtin_reactions()[reaction::potassium_nitrate_crystallization];
	const double kelvin = 303.15;
	const double saturated = saturated_at(kelvin);
	MESSAGE("the model's saturation at 30 C: " << saturated << " mol/kg (the table's 4.47)");
	for (const double over : { 0.005, 0.01, 0.02, 0.04 }) {
		const double m = std::round(saturated * (1.0 + over) * 1e12) / 1e12;
		const CellState s = settled_with({ { potassium_ion, m }, { nitrate_ion, m } }, kelvin);
		bool defined = false;
		const double a = affinity(builtin_species(), s, r.terms(), kelvin, defined);
		REQUIRE(defined);
		const SurfaceSteps steps = surface_steps(builtin_species(), s, r, kelvin, a, 0.0);
		const double measured = std::exp(8.849) * std::pow(over, 1.32) * 1e-6 / 60.0 / 2.0 * 2104.0 / 0.10110;
		MESSAGE("saltpetre " << 100 * over << " % over saturation (S_a - 1 = " << std::expm1(a / (GAS_CONSTANT * kelvin)) << "): surface " << steps.surface
							 << " mol/m2/s, with transport (still) " << steps.both << " (Miller and Rawlings " << measured << "): ratio " << steps.surface / measured);
		CHECK(std::abs(steps.surface / measured - 1.0) < 0.1);
	}
}

TEST_CASE("saltpetre at Miller and Rawlings' rate carried to 15 C and 0 C by Helt and Larson's 31 kJ/mol: Rolfs, Lacmann and Kipp's faces at 15 C beside it (Stage 1294)") {
	// Rolfs, Lacmann and Kipp 1997 (J. Cryst. Growth 171, 174; as Centurier-Harris's UCT thesis, 2000, Table 5, reprints
	// them): single faces at 15 C, 23.8 to 195 um/s (S - 1)^1.15 to 1.60, about 70 to 120 nm/s at 1 % for {111}, {010},
	// {100}, {011}: a check, setting nothing
	using namespace builtin;
	const Reaction &r = builtin_reactions()[reaction::potassium_nitrate_crystallization];
	for (const double celsius : { 15.0, 0.0 }) {
		const double kelvin = celsius + 273.15, saturated = saturated_at(kelvin), m = std::round(saturated * 1.01 * 1e12) / 1e12;
		const CellState s = settled_with({ { potassium_ion, m }, { nitrate_ion, m } }, kelvin);
		bool defined = false;
		const double a = affinity(builtin_species(), s, r.terms(), kelvin, defined);
		REQUIRE(defined);
		const double face = surface_steps(builtin_species(), s, r, kelvin, a, 0.0).surface * 0.10110 / 2104.0;
		MESSAGE("at " << celsius << " C, 1 % over its saturation (" << saturated << " mol/kg): a face at " << face * 1e9 << " nm/s");
		if (celsius == 15.0) {
			CHECK(face > 50e-9); // Rolfs et al.'s slowest of the four, 70 nm/s, within its scatter
			CHECK(face < 150e-9);
		}
	}
}

TEST_CASE("saltpetre's seeds take a solution 1 % over its saturation down to it within minutes, its growth's order 1.32 holding no step (Stage 1294)") {
	// 10 g of water at 30 C, 1 % over the model's saturation, 0.5 g of seeds in 100 000 (about 170 um): the excess goes,
	// and the last of it too (an order over one slows only near nothing)
	using namespace builtin;
	const double kelvin = 303.15, saturated = saturated_at(kelvin), m = saturated * 1.01 * 0.01;
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("cup");
	const CellId bath = b.add_reservoir("bath", kelvin);
	b.add_edge(cell, bath, PHASES_NONE, 1e6);
	b.set_amount(cell, water, Amount{ quanta(0.01 / 0.018015) });
	b.set_amount(cell, potassium_ion, Amount{ quanta(m) });
	b.set_amount(cell, nitrate_ion, Amount{ quanta(m) });
	b.set_amount(cell, potassium_nitrate, Amount{ quanta(0.5 / 101.1032) });
	b.set_particles(cell, potassium_nitrate, 100000);
	b.set_temperature(cell, kelvin);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	const auto excess = [&] {
		bool defined = false;
		const double a = affinity(builtin_species(), sim.world().snapshot_cell(cell), builtin_reactions()[reaction::potassium_nitrate_crystallization].terms(), kelvin, defined);
		return std::expm1(a / (GAS_CONSTANT * kelvin));
	};
	const double first = excess();
	double at_minute = 0.0;
	for (int step = 1; step <= 60 * 60 * 10; ++step) {
		const StepTrace trace = sim.step();
		if (step == 60 * 60) {
			at_minute = excess();
		}
		if (step % 6000 == 0) {
			const Violations v = check_all(builtin_species(), trace, sim.equilibria());
			REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
		}
	}
	const double last = excess();
	MESSAGE("S_a - 1: " << first << " at first, " << at_minute << " at a minute, " << last << " at ten minutes");
	CHECK(last < 0.05 * first);
	CHECK(last > -1e-4); // to saturation, not past it
}

TEST_CASE("stirred saltpetre breeds by Miller and Rawlings' law, B = exp(17.142) S^1.78 mu3, through its two declared numbers, kv 1 and 0.3 W/kg (Stage 1294)") {
	// Not a measurement of its own: it holds the row to their law through the declared numbers (the growth's gate and
	// Rolfs's faces are the evidence)
	// Miller and Rawlings 1994, Table 4: B = kb S^1.78 mu3, kb = exp(17.142) particles a minute a cm3 of solvent for each cm3
	// of the crystals' L^3 a g of solvent (the units as Nagy and Braatz 2003, AIChE J. 49, 1776, Table 1, print them), S
	// (C - Csat) / Csat. The game's breeding goes with the stirring's W per kg (its own assumption: theirs has no stirring
	// term) at 0.3 W/kg, their 3 L vessel's assumed; mu3 the crystals' volume over kv = 1 (both declared, each worth x3)
	using namespace builtin;
	const double kelvin = 303.15, saturated = saturated_at(kelvin), water_kg = 0.1, seed_g = 2.0;
	const auto bred_in_10_s = [&](double over) {
		const double m = saturated * (1.0 + over) * water_kg;
		World::Builder b(builtin_species());
		const CellId cell = b.add_rigid_cell("beaker", 250e-6);
		const CellId bath = b.add_reservoir("bath", kelvin);
		b.add_edge(cell, bath, PHASES_NONE, 1e6);
		b.set_amount(cell, water, Amount{ quanta(water_kg / 0.018015) });
		b.set_amount(cell, potassium_ion, Amount{ quanta(m) });
		b.set_amount(cell, nitrate_ion, Amount{ quanta(m) });
		b.set_amount(cell, potassium_nitrate, Amount{ quanta(seed_g / 101.1032) });
		b.set_particles(cell, potassium_nitrate, 1000);
		b.set_temperature(cell, kelvin);
		std::string why;
		auto world = b.build(&why);
		REQUIRE_MESSAGE(world.has_value(), why);
		Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
		const double liquid_kg = water_kg + m * 0.10110;
		REQUIRE(sim.world().set_stirring(cell, 0.3 * liquid_kg) == Refusal::None);
		for (int i = 0; i < static_cast<int>(10.0 / STEP_SECONDS + 0.5); ++i) {
			sim.step();
		}
		return static_cast<double>(sim.world().particles(cell, potassium_nitrate) - 1000);
	};
	for (const double over : { 0.01, 0.02 }) {
		const double mu3 = seed_g / 2.104 / (water_kg * 1000.0); // cm3 of L^3 a g of water, kv = 1
		const double measured = std::exp(17.142) * std::pow(over, 1.78) * mu3 * (water_kg * 1000.0) / 60.0 * 10.0;
		const double model = bred_in_10_s(over);
		MESSAGE("saltpetre " << 100 * over << " % over saturation, 2 g of crystals in 100 g of water stirred at 0.3 W/kg: " << model << " bred in 10 s (Miller and Rawlings " << measured << ")");
		CHECK(std::abs(model / measured - 1.0) < 0.1);
	}
}

TEST_CASE("saltpetre's growth on a grain of 0.2 mm at 1 % and 30 C: its surface in series with transport, still and stirred, beside the exact join of an order 1.32 (Stage 1294)") {
	// The engine joins the surface step and transport as s t / (s + t), exact for two linear steps. With the surface's
	// order 1.32 the exact join shares the driving force u at the surface, 1 - u across the film: s u^1.32 = t (1 - u)
	using namespace builtin;
	const Reaction &r = builtin_reactions()[reaction::potassium_nitrate_crystallization];
	const double kelvin = 303.15, m = std::round(saturated_at(kelvin) * 1.01 * 1e12) / 1e12, d = 2e-4;
	// a thousand grains of 0.2 mm (spheres: 4.2e-12 m3, 8.8 ug each), too few to move the solution
	const double grain_mol = 3.14159265358979 / 6.0 * d * d * d * 2104.0 / 0.10110;
	const CellState s = settled_with({ { potassium_ion, m }, { nitrate_ion, m }, { potassium_nitrate, 1000 * grain_mol } }, kelvin, 1000);
	MESSAGE("the grains' diameter: " << particle_diameter(builtin_species(), s, potassium_nitrate) * 1e3 << " mm");
	bool defined = false;
	const double a = affinity(builtin_species(), s, r.terms(), kelvin, defined);
	REQUIRE(defined);
	for (const double w_kg : { 0.0, 0.3 }) {
		const SurfaceSteps steps = surface_steps(builtin_species(), s, r, kelvin, a, w_kg);
		REQUIRE(steps.transported);
		const double carried = steps.still / d + steps.stirred, series = steps.on(d);
		double low = 0.0, high = 1.0;
		for (int i = 0; i < 60; ++i) {
			const double u = 0.5 * (low + high);
			(steps.surface * std::pow(u, 1.32) > carried * (1.0 - u) ? high : low) = u;
		}
		const double exact = carried * (1.0 - 0.5 * (low + high));
		MESSAGE(std::string(w_kg > 0.0 ? "stirred at 0.3 W/kg" : "at rest") << ": surface " << steps.surface << ", transport " << carried << " mol/m2/s; in series "
				<< series << " (" << series / steps.surface << " of Miller's), the exact join " << exact << " (" << exact / steps.surface << "): the series "
				<< series / exact << " of it");
		CHECK(series <= steps.surface);
		// the approximation's size, reported with no limit (it read 11 % at rest, 6 % stirred: a limit chosen after them is
		// the user's word, the inbox on q1428; a later stage sets it)
		CHECK(std::isfinite(series / exact));
	}
}
