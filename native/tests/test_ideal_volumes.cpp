// Ideal volumes (GAME_SPEC §10 "Ideal volumes", §13.19 "Model knobs"; Stage 370, docs/TDD_370_IDEAL_VOLUMES.md): a
// table's volumes with their parts left out, each as its model knob off says (V1 every liquid at its 25 C density,
// V2 none giving under pressure, V3 no pull at a liquid's end), every species and every other number as the table's.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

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

TEST_CASE("ideal volumes: V2 off, no liquid gives under pressure (each one's compressibility nought, never the solvent's for want of its own); V1 and its densities as the table's (Stage 370)") {
	const SpeciesTable &real = builtin_species();
	const SpeciesTable ideal = real.idealised(IdealParts{ .compressibility = true });
	for (const int32_t g : liquids(real)) {
		CHECK(compressibility(real, g, 300.0) > 0.0);
		double slope = 1.0;
		CHECK(compressibility(ideal, g, 300.0, &slope) == 0.0);
		CHECK(slope == 0.0);
		CHECK(expansion(ideal, g, 333.15) == expansion(real, g, 333.15));
	}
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
