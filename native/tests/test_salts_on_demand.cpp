// Salts by their solubility (GAME_SPEC §8 "A salt by its solubility"; Stage 539, docs/TDD_539_SALTS_ON_DEMAND.md): each gives back the
// constant its row was given, and comes out of a solution of its two ions, where nothing happened before.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

using namespace chem;

namespace {

constexpr double NONE = 1e9; // (no measured heat)

// minteq.v4.dat's, in each salt's own ions (docs/DATA_SOURCES.md, "Salts by their solubility"): log K and kJ/mol at 25 C
struct Salt {
	const char *id;
	double log_k, kj;
};
constexpr Salt SALTS[] = {
	{ "silver_iodide", -16.08, 110 },
	{ "silver_chromate", -11.59, 62 },
	{ "barium_chromate", -9.67, 33 },
	{ "strontium_sulfate", -6.62, 2 },
	{ "silver_sulfate", -4.82, 17 },
	{ "silver_carbonate", -11.09, 42.15 },
	{ "zinc_carbonate", -10.0, -15.84 },
	{ "nickel_carbonate", -6.87, -41.589 },
	{ "cobalt_carbonate", -9.98, -12.761 },
	{ "manganese_carbonate", -10.58, -1.88 },
	{ "calcium_hydrogen_phosphate", -6.62, 8.0 },
	{ "magnesium_hydrogen_phosphate", -5.8, NONE },
	{ "zinc_phosphate", -35.42, NONE },
	{ "nickel_phosphate", -31.3, NONE },
	{ "nickel_hydroxide", -15.2, 15.66 },
	{ "manganese_hydroxide", -12.8, 14.61 },
	{ "strontium_carbonate", -9.27, -1.67 },
	{ "iron_ii_carbonate", -10.24, -16 },
	{ "barium_hydrogen_phosphate", -7.4, NONE },
	{ "cobalt_phosphate", -34.688, NONE },
	{ "iron_ii_phosphate", -35.77, 5.05 },
	{ "silver_phosphate", -17.59, NONE },
	{ "magnesium_carbonate", -5.27, -17.0 }, // (nesquehonite; Harrison et al. 2019's)
};

const Reaction &named(const std::string &id) {
	for (const Reaction &r : builtin_reactions()) {
		if (r.id() == id) {
			return r;
		}
	}
	FAIL("no reaction " << id);
	return builtin_reactions()[0];
}

} // namespace

TEST_CASE("salts: the table gives back the solubility product each salt's row was given (Stage 539)") {
	const SpeciesTable &table = builtin_species();
	for (const Salt &salt : SALTS) {
		CAPTURE(salt.id);
		double h = 0.0, s = 0.0;
		for (const Term &t : named(std::string(salt.id) + "_precipitation").terms()) {
			const SpeciesDef &def = table.species(t.species);
			h += t.nu * def.hf;
			s += t.nu * def.s0;
			if (def.phase == Phase::Solid) {
				CHECK(def.id == salt.id);
				CHECK(def.s0 > 0.0);
				CHECK(def.cp > 0.0);
			}
		}
		CHECK(std::abs((h - 298.15 * s) / (GAS_CONSTANT * 298.15 * std::log(10.0)) - salt.log_k) < 1e-9); // (of going into the solution)
		CHECK((salt.kj == NONE || std::abs(-h * 1e-3 - salt.kj) < 1e-9));
		MESSAGE(salt.id << ": a mole takes " << -h * 1e-3 << " kJ going into the solution");
	}
}

TEST_CASE("salts: two clear solutions mixed give their precipitate, nearly all of it (Stage 539)") {
	using namespace chem::builtin;
	const SpeciesTable &table = builtin_species();
	const struct {
		SpeciesId a, b, solid;
		double of_a, most_left; // (solid a mole of a; the most of it still dissolved, as a share)
	} mixed[] = {
		{ silver_nitrate_aq, potassium_iodide_aq, silver_iodide, 1.0, 1e-3 },
		{ barium_chloride_aq, potassium_chromate_aq, barium_chromate, 1.0, 0.02 },
		{ silver_nitrate_aq, potassium_chromate_aq, silver_chromate, 0.5, 0.02 },
		{ strontium_chloride_aq, sodium_sulfate_aq, strontium_sulfate, 1.0, 0.2 },
	};
	for (const auto &m : mixed) {
		CAPTURE(table.species(m.solid).id);
		CellState state;
		state.amount.assign(static_cast<size_t>(table.species_count()), 0);
		state.particles.assign(static_cast<size_t>(table.species_count()), 0);
		put_amount(table, state, water, static_cast<int64_t>(5.55 * 1e12));
		put_amount(table, state, m.a, static_cast<int64_t>(0.005 * 1e12));
		put_amount(table, state, m.b, static_cast<int64_t>(0.005 * 1e12));
		const double solid = testing::formula_mol(table, testing::settled(state, 298.15), m.solid);
		MESSAGE(std::string(table.species(m.solid).id) << ": " << solid * 1e3 << " mmol of " << 5.0 * m.of_a);
		CHECK(solid <= 0.005 * m.of_a * (1.0 + 1e-9));
		CHECK(solid > 0.005 * m.of_a * (1.0 - m.most_left));
	}
}

TEST_CASE("salts: a metal's salt and washing soda give its carbonate and its hydroxide together (Stage 539)") {
	// (a carbonate's solution is alkaline: nickel's and zinc's come out of it as basic carbonates. Each hydroxide that comes
	// out leaves two carbonates as hydrogen carbonate, so of equal amounts some metal has no carbonate left: nickel's, the
	// more soluble carbonate, a third)
	using namespace chem::builtin;
	const SpeciesTable &table = builtin_species();
	const struct {
		SpeciesId salt, carbonate, hydroxide;
		double least; // mol of the 0.005 that comes out
	} metals[] = { { nickel_sulfate_aq, nickel_carbonate, nickel_hydroxide, 0.0033 }, { zinc_sulfate_aq, zinc_carbonate, zinc_hydroxide, 0.0049 } };
	for (const auto &m : metals) {
		CAPTURE(table.species(m.salt).id);
		CellState state;
		state.amount.assign(static_cast<size_t>(table.species_count()), 0);
		state.particles.assign(static_cast<size_t>(table.species_count()), 0);
		put_amount(table, state, water, static_cast<int64_t>(5.55 * 1e12));
		put_amount(table, state, m.salt, static_cast<int64_t>(0.005 * 1e12));
		put_amount(table, state, sodium_carbonate_aq, static_cast<int64_t>(0.005 * 1e12));
		const CellState after = testing::settled(state, 298.15);
		const double carbonate = testing::formula_mol(table, after, m.carbonate), hydroxide = testing::formula_mol(table, after, m.hydroxide);
		MESSAGE(std::string(table.species(m.salt).id) << ": " << carbonate * 1e3 << " mmol carbonate, " << hydroxide * 1e3 << " mmol hydroxide, of 5");
		CHECK(carbonate > 0.0);
		CHECK(carbonate + hydroxide > m.least);
		CHECK(carbonate + hydroxide <= 0.005 * (1.0 + 1e-9));
		CHECK(carbonate + 2.0 * hydroxide <= 0.005 * 1.05); // (the carbonate there was, its own water's hydroxide beside it)
	}
}

TEST_CASE("salts: silver takes iodide before chloride, and chloride before chromate, as Mohr's titration needs (Stage 539)") {
	using namespace chem::builtin;
	const SpeciesTable &table = builtin_species();
	const auto with = [&](double moles, SpeciesId first, SpeciesId second) {
		CellState state;
		state.amount.assign(static_cast<size_t>(table.species_count()), 0);
		state.particles.assign(static_cast<size_t>(table.species_count()), 0);
		put_amount(table, state, water, static_cast<int64_t>(5.55 * 1e12));
		put_amount(table, state, first, static_cast<int64_t>(0.005 * 1e12));
		put_amount(table, state, second, static_cast<int64_t>(0.005 * 1e12));
		put_amount(table, state, silver_nitrate_aq, static_cast<int64_t>(moles * 1e12));
		return testing::settled(state, 298.15);
	};
	const CellState halides = with(0.004, potassium_iodide_aq, sodium_chloride_aq);
	CHECK(testing::formula_mol(table, halides, silver_iodide) > 0.00399);
	CHECK(testing::formula_mol(table, halides, silver_chloride) == 0.0);
	const CellState mohr = with(0.004, sodium_chloride_aq, potassium_chromate_aq);
	CHECK(testing::formula_mol(table, mohr, silver_chloride) > 0.0039);
	CHECK(testing::formula_mol(table, mohr, silver_chromate) == 0.0);
	const CellState past = with(0.007, sodium_chloride_aq, potassium_chromate_aq); // (2 mmol past the chloride's end)
	CHECK(testing::formula_mol(table, past, silver_chromate) > 0.0008);
}

TEST_CASE("salts: each is as dense as its crystal's unit cell (Stage 539)") {
	// the Crystallography Open Database's cells (docs/DATA_SOURCES.md has each entry): formula units, and their volume in A^3
	const struct {
		const char *id;
		double units, volume;
	} cells[] = {
		{ "silver_iodide", 2, 137.2 },
		{ "silver_chromate", 4, 391.86 },
		{ "barium_chromate", 4, 369.074 },
		{ "strontium_sulfate", 4, 306.846 },
		{ "silver_sulfate", 8, 759.204 },
		{ "silver_carbonate", 2, 150.8 },
		{ "zinc_carbonate", 6, 281.692 },
		{ "nickel_carbonate", 6, 271.396 },
		{ "cobalt_carbonate", 6, 281.616 },
		{ "manganese_carbonate", 6, 308.60 },
		{ "calcium_hydrogen_phosphate", 4, 492.91 },
		{ "magnesium_hydrogen_phosphate", 8, 1091.11 },
		{ "zinc_phosphate", 4, 982.423 },
		{ "nickel_phosphate", 2, 276.883 },
		{ "nickel_hydroxide", 1, 38.863 },
		{ "manganese_hydroxide", 1, 45.214 },
		{ "strontium_carbonate", 4, 258.998 },
		{ "iron_ii_carbonate", 6, 292.681 },
		{ "barium_hydrogen_phosphate", 12, 1126.222 },
		{ "cobalt_phosphate", 2, 319.505 },
		{ "iron_ii_phosphate", 2, 617.9 },
		{ "silver_phosphate", 2, 216.432 },
		{ "magnesium_carbonate", 4, 501.277 },
	};
	static_assert(std::size(cells) == std::size(SALTS));
	const SpeciesTable &table = builtin_species();
	for (const auto &cell : cells) {
		CAPTURE(cell.id);
		const SpeciesDef *salt = nullptr;
		for (int32_t s = 0; s < table.species_count(); ++s) {
			salt = table.species(SpeciesId{ s }).id == cell.id ? &table.species(SpeciesId{ s }) : salt;
		}
		REQUIRE(salt != nullptr);
		const double cm3 = cell.volume * 0.602214076 / cell.units; // (a mole's)
		CHECK(std::abs(salt->molar_volume * 1e6 / cm3 - 1.0) < 2e-3);
	}
}
