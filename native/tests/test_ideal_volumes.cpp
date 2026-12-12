// Ideal volumes (GAME_SPEC §10 "Ideal volumes", §13.19 "Model knobs"; Stage 370, docs/TDD_370_IDEAL_VOLUMES.md): a
// table's volumes with their parts left out, each as its model knob off says (V1 every liquid at its 25 C density,
// V2 none giving under pressure, V3 no pull at a liquid's end), every species and every other number as the table's.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/quantity.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <vector>

using namespace chem;

namespace {

// water (liquid 0) and every liquid of the table after it
std::vector<int32_t> liquids(const SpeciesTable &t) {
	std::vector<int32_t> out{ 0 };
	for (size_t g = 0; g < t.solution().liquids.size(); ++g) {
		out.push_back(static_cast<int32_t>(g + 1));
	}
	return out;
}

} // namespace

TEST_CASE("ideal volumes: V1 off, every liquid (water, mercury, each of the table's) has its 25 C density at every temperature: nothing expands, its molar volumes its 25 C ones (Stage 370)") {
	const SpeciesTable &real = builtin_species();
	const SpeciesTable ideal = real.idealised(IdealParts{ .expansion = true });
	REQUIRE(liquids(real).size() > 2);
	for (const int32_t g : liquids(real)) {
		const double at25 = liquid_density_at(real, g, T0);
		REQUIRE(at25 > 0.0);
		for (const double kelvin : { 250.0, 283.15, T0, 333.15, 373.15, 500.0 }) {
			double slope = 1.0, curve = 1.0;
			CHECK(liquid_density_at(ideal, g, kelvin, &slope, &curve) == doctest::Approx(at25).epsilon(1e-12));
			CHECK(slope == 0.0);
			CHECK(curve == 0.0);
			CHECK(expansion(ideal, g, kelvin) == 1.0);
		}
		CHECK(expansion(real, g, 353.15) != 1.0); // (the real one's does)
	}
	const SpeciesDef &hg = real.species(builtin::mercury);
	CHECK(molar_volume_at(ideal, hg, 373.15) == hg.molar_volume);
	CHECK(molar_volume_at(real, hg, 373.15) > hg.molar_volume * 1.01); // (Hg grows some 1.4 % from 25 to 100 C)
	// every other part as the table's: its compressibility, its pull, its tension
	for (const int32_t g : liquids(real)) {
		CHECK(compressibility(ideal, g, 300.0) == compressibility(real, g, 300.0));
		CHECK(liquid_wetting(ideal, g, 300.0) == liquid_wetting(real, g, 300.0));
	}
	CHECK(ideal.species_count() == real.species_count());
}

TEST_CASE("ideal volumes: V2 off, every liquid a thousandth of its compressibility (never the solvent's whole for want of its own), and of constant density: V1's densities with it (Stage 413)") {
	const SpeciesTable &real = builtin_species();
	const SpeciesTable ideal = real.idealised(IdealParts{ .compressibility = true });
	for (const int32_t g : liquids(real)) {
		CAPTURE(g);
		const double k = compressibility(real, g, 300.0);
		CHECK(k > 0.0);
		double slope = 1.0, real_slope = 1.0;
		compressibility(real, g, 300.0, &real_slope);
		CHECK(compressibility(ideal, g, 300.0, &slope) == doctest::Approx(IDEAL_COMPRESSIBILITY * k).epsilon(1e-12));
		CHECK(slope == doctest::Approx(IDEAL_COMPRESSIBILITY * real_slope).epsilon(1e-9));
		CHECK(expansion(ideal, g, 333.15) == 1.0); // (constant density: nothing expands)
		CHECK(liquid_density_at(ideal, g, 333.15) == doctest::Approx(liquid_density_at(real, g, T0)).epsilon(1e-12));
	}
	CHECK(IdealParts{ .compressibility = true }.bits() != IdealParts{ .expansion = true }.bits()); // (each its own table)
}

TEST_CASE("ideal volumes: V2 off, a sealed rigid cell full of water has a temperature, a pressure and a positive heat capacity, a thousand times stiffer: overfilled a part in a million it stands some thousand times further over the room's (Stage 413)") {
	const SpeciesTable &real = builtin_species();
	const SpeciesTable ideal = real.idealised(IdealParts{ .compressibility = true });
	const auto species = static_cast<size_t>(real.species_count());
	double over[2] = { 0.0, 0.0 };
	int k = 0;
	for (const SpeciesTable *t : { &real, &ideal }) {
		CellState cell{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
		const double mol = 1.0;
		bool ok = false;
		cell.amount[static_cast<size_t>(builtin::water.index)] = amount_from_mol(mol, ok).quanta;
		REQUIRE(ok);
		const Fill f = fill_of(*t, cell, T0);
		REQUIRE(f.defined);
		CellMeta m;
		m.rigid = true;
		m.sealed = true;
		m.volume = f.condensed / (1.0 + 1e-6); // (a part in a million over)
		double joule = 0.0;
		REQUIRE(energy_at(*t, cell, &m, T0, joule));
		cell.energy = std::llround(joule / JOULE_PER_QUANTUM);
		const Thermal th = thermal_state(*t, cell, &m);
		REQUIRE(th.defined);
		CHECK(th.temperature == doctest::Approx(T0).epsilon(1e-6));
		CHECK(th.heat_capacity > 0.0);
		over[k++] = th.pressure - P_ATMOSPHERE;
	}
	MESSAGE("a part in a million over: " << over[0] << " Pa over the room's, incompressible " << over[1]);
	CHECK(over[0] > 0.0);
	CHECK(over[1] == doctest::Approx(over[0] / IDEAL_COMPRESSIBILITY).epsilon(0.01));
}

TEST_CASE("ideal volumes: V3 off, no pull at a liquid's end along glass (water's, which has no row of its own, and mercury's push alike); each liquid's surface tension its own (Stage 370)") {
	const SpeciesTable &real = builtin_species();
	const SpeciesTable ideal = real.idealised(IdealParts{ .capillarity = true });
	CHECK(real.solution().capillarity);
	CHECK_FALSE(ideal.solution().capillarity);
	CHECK(liquid_wetting(real, 0, 293.15) > 0.07); // water wets clean glass
	CHECK(liquid_wetting(real, real.species(builtin::mercury).liquid, 293.15) < -0.2); // mercury does not
	for (const int32_t g : liquids(real)) {
		CHECK(liquid_wetting(ideal, g, 293.15) == 0.0);
		CHECK(liquid_tension(ideal, g, 293.15) == liquid_tension(real, g, 293.15));
	}
	CHECK(IdealParts{ .capillarity = true }.any());
	CHECK(IdealParts{ .expansion = true }.bits() != IdealParts{ .compressibility = true }.bits());
	CHECK(IdealParts{ .electrolyte = true, .expansion = true, .capillarity = true }.bits() == (1 | 8 | 32));
}
