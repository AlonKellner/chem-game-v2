// The soluble salts by how much of them water holds (GAME_SPEC §8 "A salt by its solubility"; Stage 563,
// docs/TDD_563_FAMILIES.md): each salt's curve against its source's, by the game's own activities, and the hydrate that
// stands at each temperature. The sources: docs/DATA_SOURCES.md "Salts by how much of them water holds (Stage 563)".
#include "chem/optics.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

using namespace chem;

namespace {

struct Curve {
	const char *id;
	double within; // the share of the measured molality the game's own is held to, at every temperature
	std::vector<std::pair<double, double>> points; // C, mol of the formula in a kilogram of water
};
const std::vector<Curve> &curves() {
	// International Critical Tables IV (1928), each held beside Seidell (1919); potassium dihydrogen phosphate's and the
	// rest as docs/DATA_SOURCES.md lists them
	static const std::vector<Curve> all{
		{ "potassium_nitrate", 0.15, { { 0, 1.3 }, { 10, 2.08 }, { 20, 3.08 }, { 25, 3.74 }, { 30, 4.47 }, { 40, 6.22 }, { 50, 8.42 }, { 60, 10.89 }, { 70, 13.72 }, { 80, 16.78 }, { 90, 20.4 }, { 100, 24.5 } } },
		{ "sodium_nitrate", 0.15, { { 0, 8.62 }, { 10, 9.43 }, { 20, 10.31 }, { 25, 10.8 }, { 30, 11.31 }, { 40, 12.39 }, { 50, 13.5 }, { 60, 14.7 }, { 70, 16.02 }, { 80, 17.42 }, { 90, 18.96 }, { 100, 20.64 } } },
		{ "ammonium_nitrate", 0.15, { { 0, 15.47 }, { 10, 19.71 }, { 20, 24.36 }, { 30, 29.76 }, { 32.3, 30.95 }, { 40, 35.79 }, { 60, 52.07 }, { 80, 79.88 }, { 84, 87.93 } } },
		{ "silver_nitrate", 0.15, { { 0, 6.65 }, { 5, 7.8 }, { 10, 9.2 }, { 15, 10.75 }, { 20, 12.3 }, { 25, 14 }, { 30, 15.95 }, { 40, 19.4 }, { 50, 23.79 }, { 75, 38.58 }, { 100, 57.78 } } },
		{ "potassium_iodide", 0.15, { { 0, 7.72 }, { 10, 8.18 }, { 20, 8.63 }, { 30, 9.1 }, { 40, 9.55 }, { 100, 12.5 } } },
		{ "magnesium_sulfate_heptahydrate", 0.15, { { 1.8, 2.22 }, { 10, 2.53 }, { 20, 2.88 }, { 30, 3.3 }, { 40, 3.7 }, { 48.2, 4.1 } } },
		{ "magnesium_sulfate_hexahydrate", 0.15, { { 48.2, 4.1 }, { 50, 4.15 }, { 60, 4.55 }, { 68, 4.88 } } },
		{ "magnesium_sulfate_monohydrate", 0.15, { { 68.5, 4.85 }, { 80, 4.62 }, { 90, 4.38 }, { 100, 4.1 } } },
		{ "sodium_sulfate_decahydrate", 0.15, { { 0, 0.342 }, { 5, 0.428 }, { 10, 0.628 }, { 15, 0.92 }, { 20, 1.33 }, { 25, 1.96 }, { 30, 2.88 }, { 32.48, 3.5 } } },
		{ "sodium_sulfate", 0.15, { { 32.48, 3.5 }, { 35, 3.45 }, { 40, 3.4 }, { 50, 3.28 }, { 60, 3.19 }, { 70, 3.11 }, { 80, 3.05 }, { 90, 3 }, { 100, 2.97 } } },
		{ "zinc_sulfate_heptahydrate", 0.15, { { 0, 2.595 }, { 5, 2.76 }, { 10, 2.952 }, { 15, 3.151 }, { 20, 3.358 }, { 25, 3.588 }, { 30, 3.844 }, { 35, 4.11 }, { 39, 4.34 } } },
		{ "zinc_sulfate_hexahydrate", 0.15, { { 39, 4.34 }, { 40, 4.36 }, { 50, 4.76 }, { 60, 5.27 } } },
		{ "zinc_sulfate_monohydrate", 0.15, { { 80, 5.364 }, { 90, 5.185 }, { 100, 5.005 } } },
		{ "iron_ii_sulfate_heptahydrate", 0.15, { { 0, 1.03 }, { 10, 1.35 }, { 20, 1.74 }, { 30, 2.16 }, { 40, 2.65 }, { 50, 3.17 }, { 56.6, 3.6 } } },
		{ "iron_ii_sulfate_tetrahydrate", 0.15, { { 56.6, 3.6 }, { 60, 3.62 }, { 64, 3.66 } } },
		{ "iron_ii_sulfate_monohydrate", 0.15, { { 64, 3.66 }, { 70, 3.36 }, { 80, 2.88 }, { 90, 2.46 } } },
		{ "nickel_sulfate_heptahydrate", 0.15, { { 0, 1.692 }, { 6, 1.957 }, { 15.65, 2.293 }, { 20, 2.436 }, { 25, 2.611 }, { 30, 2.797 } } },
		{ "nickel_sulfate_hexahydrate", 0.15, { { 31.5, 2.82 }, { 35, 2.84 }, { 40, 2.93 }, { 50, 3.24 }, { 53.6, 3.39 } } },
		{ "cobalt_sulfate_heptahydrate", 0.15, { { 0, 1.64 }, { 10, 1.95 }, { 20, 2.33 }, { 30, 2.72 }, { 40, 3.14 }, { 40.7, 3.17 } } },
		{ "cobalt_sulfate_hexahydrate", 0.15, { { 40.7, 3.17 }, { 50, 3.49 } } },
		{ "manganese_sulfate_pentahydrate", 0.15, { { 9, 3.92 }, { 10, 3.94 }, { 20, 4.16 }, { 27, 4.36 } } },
		{ "manganese_sulfate_monohydrate", 0.15, { { 27, 4.36 }, { 30, 4.31 }, { 40, 4.1 }, { 50, 3.85 }, { 60, 3.6 }, { 70, 3.32 }, { 80, 3.02 } } },
		{ "magnesium_chloride_hexahydrate", 0.15, { { 0, 5.5 }, { 20, 5.76 }, { 60, 6.39 }, { 80, 6.82 } } },
		{ "calcium_chloride_hexahydrate", 0.15, { { 0, 5.35 }, { 10, 5.85 }, { 20, 6.7 }, { 25, 7.38 } } },
		{ "calcium_chloride_tetrahydrate", 0.15, { { 30, 9.14 }, { 35, 9.74 }, { 40, 10.41 }, { 45.5, 11.73 } } },
		{ "calcium_chloride_dihydrate", 0.17, { { 45.5, 11.73 }, { 60, 12.3 }, { 80, 13.2 }, { 100, 14.2 } } },
		{ "barium_chloride_dihydrate", 0.15, { { 0, 1.52 }, { 10, 1.61 }, { 20, 1.72 }, { 30, 1.83 }, { 40, 1.94 }, { 100, 2.82 } } },
		{ "strontium_chloride_hexahydrate", 0.15, { { 0, 2.81 }, { 10, 3.05 }, { 20, 3.33 }, { 30, 3.69 }, { 40, 4.13 }, { 50, 4.65 }, { 60, 5.24 }, { 61.34, 5.31 } } },
		{ "strontium_chloride_dihydrate", 0.15, { { 61.34, 5.31 }, { 70, 5.54 }, { 80, 5.82 }, { 90, 6.08 } } },
		{ "cobalt_chloride_hexahydrate", 0.15, { { 0, 3.2 }, { 10, 3.55 }, { 20, 3.95 }, { 30, 4.42 }, { 40, 5.03 } } },
		{ "nickel_chloride_hexahydrate", 0.15, { { 0, 4.155 }, { 10, 4.59 }, { 20, 4.954 }, { 25, 5.144 }, { 30, 5.318 }, { 40, 5.657 }, { 50, 6.038 }, { 60, 6.339 }, { 70, 6.573 } } },
		{ "manganese_chloride_tetrahydrate", 0.15, { { 0, 5.04 }, { 10, 5.47 }, { 20, 5.93 }, { 30, 6.42 }, { 40, 7.04 }, { 50, 7.77 } } },
		{ "barium_nitrate", 0.15, { { 0, 0.19 }, { 10, 0.262 }, { 20, 0.359 }, { 30, 0.445 }, { 40, 0.55 }, { 50, 0.66 }, { 60, 0.78 }, { 100, 1.32 } } },
		{ "potassium_chromate", 0.15, { { 0, 2.96 }, { 20, 3.22 }, { 40, 3.49 }, { 60, 3.78 }, { 80, 4.09 }, { 100, 4.45 } } },
		{ "potassium_dichromate", 0.15, { { 0, 0.158 }, { 10, 0.24 }, { 20, 0.39 }, { 30, 0.616 }, { 40, 0.9 }, { 50, 1.21 }, { 60, 1.54 }, { 80, 2.31 }, { 100, 3.3 } } },
		{ "potassium_permanganate", 0.15, { { 0, 0.18 }, { 10, 0.272 }, { 20, 0.405 }, { 25, 0.484 }, { 30, 0.569 }, { 40, 0.793 }, { 50, 1.065 }, { 65, 1.584 } } },
		{ "sodium_thiosulfate_pentahydrate", 0.15, { { 0, 3.2 }, { 10, 3.77 }, { 20, 4.43 }, { 30, 5.24 }, { 40, 6.5 }, { 45, 7.7 } } },
		{ "potassium_dihydrogen_phosphate", 0.15, { { 0, 0.98 }, { 5, 1.13 }, { 10, 1.29 }, { 15, 1.46 }, { 20, 1.64 }, { 25, 1.83 }, { 30, 2.04 }, { 35, 2.25 }, { 40, 2.48 }, { 50, 2.99 }, { 60, 3.58 }, { 70, 4.27 }, { 80, 5.1 }, { 90, 6.11 }, { 100, 7.39 } } },
		{ "disodium_hydrogen_phosphate_dodecahydrate", 0.15, { { 0, 0.116 }, { 5, 0.174 }, { 10, 0.254 }, { 15, 0.336 }, { 20, 0.55 }, { 25, 0.86 }, { 29.8, 1.67 }, { 30, 1.69 }, { 32, 1.94 }, { 34, 2.44 }, { 35.1, 3 } } },
		{ "disodium_hydrogen_phosphate_heptahydrate", 0.25, { { 35.1, 3 }, { 36, 3.16 }, { 40, 3.81 }, { 44, 4.6 }, { 48, 5.59 }, { 48.1, 5.64 } } },
		{ "disodium_hydrogen_phosphate_dihydrate", 0.15, { { 48.1, 5.64 }, { 50, 5.66 }, { 60, 5.82 }, { 70, 6.16 }, { 80, 6.61 }, { 90, 7.24 }, { 95, 7.6 } } },
		{ "sodium_dihydrogen_phosphate_dihydrate", 0.15, { { 0, 4.82 }, { 10, 5.82 }, { 15, 6.39 }, { 20, 7.07 }, { 25, 7.89 }, { 30, 8.85 }, { 35, 10.03 }, { 40, 11.52 }, { 40.8, 11.85 } } },
		{ "sodium_dihydrogen_phosphate_monohydrate", 0.15, { { 40.8, 11.85 }, { 45, 12.39 }, { 50, 13.23 }, { 55, 14.24 }, { 57.4, 14.72 } } },
		{ "sodium_dihydrogen_phosphate", 0.15, { { 57.4, 14.72 }, { 60, 14.94 }, { 70, 15.87 }, { 80, 17.23 }, { 90, 18.8 }, { 100, 20.74 } } },
		{ "potassium_bicarbonate", 0.15, { { 0, 2.24 }, { 10, 2.77 }, { 20, 3.32 }, { 30, 3.89 }, { 60, 6 } } },
	};
	return all;
}

SpeciesId species(const std::string &id) {
	const SpeciesTable &table = builtin_species();
	for (int32_t s = 0; s < table.species_count(); ++s) {
		if (table.species(SpeciesId{ s }).id == id) {
			return SpeciesId{ s };
		}
	}
	FAIL("no species " << id);
	return SpeciesId{};
}
// the salt's own crystals coming out of its ions: the change that makes the solid from what is dissolved and the solvent
const Reaction &coming_out(SpeciesId solid) {
	const SpeciesTable &table = builtin_species();
	for (const Reaction &r : builtin_reactions()) {
		bool made = false, dissolved = true;
		for (const Term &t : r.terms()) {
			made = made || (t.species == solid && t.nu == 1);
			dissolved = dissolved && (t.species == solid || (t.nu < 0 && (table.species(t.species).phase == Phase::Aqueous || table.species(t.species).phase == Phase::Liquid)));
		}
		if (made && dissolved) {
			return r;
		}
	}
	FAIL("nothing makes " << table.species(solid).id);
	return builtin_reactions().front();
}
// (Stage 1456) what else is dissolved in the kilogram of water, mol of each: a solution that is not the salt's own
using Beside = std::vector<std::pair<std::string, double>>;
void put_beside(CellState &cell, const Beside &beside) {
	for (const auto &[id, mol] : beside) {
		put_amount(builtin_species(), cell, species(id), static_cast<int64_t>(mol * 1e12));
	}
}
// the affinity of its coming out of its own solution, m of it in a kilogram of water
double over(const Reaction &r, double molality, double celsius, const Beside &beside = {}) {
	const SpeciesTable &table = builtin_species();
	CellState cell;
	cell.amount.assign(static_cast<size_t>(table.species_count()), 0);
	cell.particles.assign(static_cast<size_t>(table.species_count()), 0);
	for (const Term &t : r.terms()) {
		if (table.species(t.species).phase == Phase::Aqueous) {
			put_amount(table, cell, t.species, static_cast<int64_t>(molality * -t.nu * 1e12));
		}
	}
	put_amount(table, cell, species("water"), static_cast<int64_t>(55.508 * 1e12));
	put_beside(cell, beside);
	bool defined = false;
	const double a = affinity(table, cell, r.terms(), celsius + 273.15, defined);
	REQUIRE(defined);
	return a;
}
// how much a kilogram of water holds: climbed to from a dilute solution, as a solution that takes it up is
double holds(const Reaction &r, double celsius, const Beside &beside = {}) {
	double hi = 1e-3;
	while (hi < 200.0 && over(r, hi, celsius, beside) <= 0.0) {
		hi *= 1.05;
	}
	double lo = hi / 1.05;
	for (int k = 0; k < 30; ++k) {
		const double m = 0.5 * (lo + hi);
		(over(r, m, celsius, beside) > 0.0 ? hi : lo) = m;
	}
	return lo;
}

// (Stage 1456) what the film carries from a crystal of it, mol/m^2/s, into m of it in a kilogram of water: a tenth of a
// mole of the solid in a hundred grains
double film(const Reaction &r, SpeciesId solid, double molality, double celsius, const Beside &beside = {}) {
	const SpeciesTable &table = builtin_species();
	CellState cell;
	cell.amount.assign(static_cast<size_t>(table.species_count()), 0);
	cell.particles.assign(static_cast<size_t>(table.species_count()), 0);
	for (const Term &t : r.terms()) {
		if (table.species(t.species).phase == Phase::Aqueous) {
			put_amount(table, cell, t.species, static_cast<int64_t>(molality * -t.nu * 1e12));
		}
	}
	put_amount(table, cell, species("water"), static_cast<int64_t>(55.508 * 1e12));
	put_amount(table, cell, solid, static_cast<int64_t>(0.1 * 1e12));
	put_beside(cell, beside);
	cell.particles[static_cast<size_t>(solid.index)] = 100;
	bool defined = false;
	const double a = affinity(table, cell, r.terms(), celsius + 273.15, defined);
	REQUIRE(defined);
	REQUIRE(a < 0.0); // it dissolves
	const SurfaceSteps steps = surface_steps(table, cell, r, celsius + 273.15, a, 0.0);
	REQUIRE(steps.transported);
	return steps.transport;
}

} // namespace

TEST_CASE("a crystal dissolving: the film's gap is to the salt's own saturation from any solution under it, a hydrate's from a dilute one too (Stage 1456)") {
	// The film carries D Sh / d (C_eq - C) (GAME_SPEC §7, Surface law), C_eq where the crystal's affinity is nought with
	// the water held: one C_eq for one water and one temperature, so from two solutions of the salt in a kilogram of
	// water J(m1) / J(m2) = (m* - m1) / (m* - m2), m* what the water holds (`holds`, this file's own climb). The search's
	// own tolerance is 2 % in C_eq (a last step under 0.02 in ln n); with m at most a quarter of m*, under 3 % here: held
	// to 5 %. A hydrate's affinity turns down past its own composition (55.5 / n mol/kg: each mole takes n of water), and
	// a search thrown past that turn gave a dilute solution a C_eq of e^14 times its own
	struct Row {
		const char *id;
		double celsius;
	};
	for (const Row &row : { Row{ "magnesium_sulfate_heptahydrate", 55.0 }, Row{ "magnesium_sulfate_heptahydrate", 25.0 }, Row{ "iron_ii_sulfate_heptahydrate", 50.0 },
				 Row{ "zinc_sulfate_heptahydrate", 30.0 }, Row{ "sodium_sulfate_decahydrate", 30.0 }, Row{ "sodium_sulfate_decahydrate", 15.0 }, Row{ "calcium_chloride_hexahydrate", 20.0 },
				 Row{ "potassium_nitrate", 25.0 }, Row{ "potassium_iodide", 25.0 } }) {
		const SpeciesId solid = species(row.id);
		const Reaction &r = coming_out(solid);
		const double most = holds(r, row.celsius);
		const double reference = film(r, solid, most / 4.0, row.celsius);
		REQUIRE(reference > 0.0);
		for (const double share : { 1e-4, 1e-3, 0.01, 0.02, 0.05, 0.1, 0.2 }) {
			const double m = most * share;
			const double j = film(r, solid, m, row.celsius);
			CAPTURE(std::string(row.id));
			CAPTURE(row.celsius);
			CAPTURE(m);
			CAPTURE(most);
			CHECK(j / reference == doctest::Approx((most - m) / (most - most / 4.0)).epsilon(0.05));
		}
	}
}

TEST_CASE("a crystal dissolving into a solution that uses up its ion: the film's gap is to the crystal's own saturation in that solution, from one quantum of its ion on (Stage 1456)") {
	// Blue vitriol under caustic soda (the calculator's pair, Stage 1404; Watch's case): the hydroxide takes the copper
	// out as fast as it comes, so the liquid by the crystal holds next to none of its ion, down to a single quantum. C_eq
	// is still one number for one solution, "all else held": where the crystal's own affinity is nought with the soda
	// beside it, found here by this file's own climb (`holds`, the soda in the water). J(m1) / J(m2) = (m* - m1) /
	// (m* - m2), held to 5 % as above. The search thrown past the hydrate's turn gave the one quantum a C_eq of e^13
	// times the saturation's, and the lump in the calculator's tube went at fifteen times its film's rate
	const SpeciesId solid = species("copper_sulfate_pentahydrate");
	const Reaction &r = coming_out(solid);
	for (const double soda : { 0.1, 1.0, 2.0 }) {
		const Beside beside = { { "sodium_ion", soda }, { "hydroxide_ion", soda } };
		const double most = holds(r, 25.0, beside);
		MESSAGE("beside " << soda << " mol/kg of caustic soda a kilogram of water holds " << most << " mol of blue vitriol's ions (" << holds(r, 25.0) << " alone)");
		const double reference = film(r, solid, most / 4.0, 25.0, beside);
		REQUIRE(reference > 0.0);
		for (const double m : { 1e-12, 1e-9, 1e-6, most * 1e-3, most * 0.01, most * 0.1, most * 0.2 }) {
			CAPTURE(soda);
			CAPTURE(m);
			CAPTURE(most);
			CHECK(film(r, solid, m, 25.0, beside) / reference == doctest::Approx((most - m) / (most - most / 4.0)).epsilon(0.05));
		}
	}
}

TEST_CASE("a crystal dissolving: a hydrate past its own melting has no saturation under its own composition, and the film's gap is to that composition (Stage 1456)") {
	// Sodium sulfate decahydrate at 45 C, 12.6 K over where it melts in its own water: its affinity to come out stays
	// under nought up to its turn (by 55.5 / 10 mol/kg) and falls again past it. The gap is then to the turn, the
	// crystal's own composition at its face: J(m1) / J(m2) = (m_turn - m1) / (m_turn - m2), the turn found here by
	// halving on the affinity's rise; held to 5 % (the search's last step, under 0.02 in ln n)
	const SpeciesId solid = species("sodium_sulfate_decahydrate");
	const Reaction &r = coming_out(solid);
	const double celsius = 45.0;
	double lo = 1.0, hi = 12.0;
	for (int k = 0; k < 40; ++k) {
		const double m = 0.5 * (lo + hi);
		(over(r, m * 1.001, celsius) > over(r, m, celsius) ? lo : hi) = m;
	}
	const double turn = lo;
	MESSAGE("the decahydrate's affinity to come out turns at " << turn << " mol/kg, " << over(r, turn, celsius) << " J/mol there");
	REQUIRE(turn > 2.0);
	REQUIRE(turn < 11.0);
	REQUIRE(over(r, turn, celsius) < 0.0); // no saturation under it
	const double reference = film(r, solid, turn / 2.0, celsius);
	REQUIRE(reference > 0.0);
	for (const double share : { 1e-3, 0.02, 0.1, 0.25, 0.75 }) {
		CAPTURE(share);
		CHECK(film(r, solid, turn * share, celsius) / reference == doctest::Approx((1.0 - share) / 0.5).epsilon(0.05));
	}
}

TEST_CASE("measured: water holds as much of each soluble salt as was measured, over its crystal's own temperatures (Stage 563)") {
	for (const Curve &c : curves()) {
		const Reaction &r = coming_out(species(c.id));
		double worst = 0.0;
		std::string line;
		for (const auto &[celsius, molality] : c.points) {
			const double off = holds(r, celsius) / molality - 1.0;
			worst = std::abs(off) > std::abs(worst) ? off : worst;
			char b[40];
			std::snprintf(b, sizeof(b), " %g:%+.1f", celsius, 100.0 * off);
			line += b;
		}
		CHECK_MESSAGE(std::abs(worst) < c.within, std::string(c.id), ", % off by C:", line);
		MESSAGE(std::string(c.id) << " worst " << 100.0 * worst << " %:" << line);
	}
}

TEST_CASE("measured: the hydrate that stands on the bench is each salt's own, and sodium sulfate's changes at 32.4 C (Stage 563)") {
	const struct {
		const char *stands;
		std::vector<const char *> others;
	} salts[] = {
		{ "sodium_sulfate_decahydrate", { "sodium_sulfate" } },
		{ "magnesium_sulfate_heptahydrate", { "magnesium_sulfate_hexahydrate", "magnesium_sulfate_monohydrate" } },
		{ "zinc_sulfate_heptahydrate", { "zinc_sulfate_hexahydrate", "zinc_sulfate_monohydrate" } },
		{ "iron_ii_sulfate_heptahydrate", { "iron_ii_sulfate_tetrahydrate", "iron_ii_sulfate_monohydrate" } },
		{ "nickel_sulfate_heptahydrate", { "nickel_sulfate_hexahydrate" } },
		{ "cobalt_sulfate_heptahydrate", { "cobalt_sulfate_hexahydrate" } },
		{ "manganese_sulfate_pentahydrate", { "manganese_sulfate_monohydrate" } },
		{ "calcium_chloride_hexahydrate", { "calcium_chloride_tetrahydrate", "calcium_chloride_dihydrate" } },
		{ "strontium_chloride_hexahydrate", { "strontium_chloride_dihydrate" } },
		{ "disodium_hydrogen_phosphate_dodecahydrate", { "disodium_hydrogen_phosphate_heptahydrate", "disodium_hydrogen_phosphate_dihydrate" } },
		{ "sodium_dihydrogen_phosphate_dihydrate", { "sodium_dihydrogen_phosphate_monohydrate", "sodium_dihydrogen_phosphate" } },
	};
	for (const double celsius : { 10.0, 20.0, 25.0 }) {
		for (const auto &salt : salts) {
			const double held = holds(coming_out(species(salt.stands)), celsius);
			for (const char *other : salt.others) {
				const double more = holds(coming_out(species(other)), celsius);
				CHECK_MESSAGE(held < more, std::string(salt.stands), " ", held, " against ", std::string(other), " ", more, " at ", celsius, " C");
			}
		}
	}
	double lo = 20.0, hi = 45.0;
	for (int k = 0; k < 20; ++k) {
		const double c = 0.5 * (lo + hi);
		(holds(coming_out(species("sodium_sulfate_decahydrate")), c) < holds(coming_out(species("sodium_sulfate")), c) ? lo : hi) = c;
	}
	CHECK_MESSAGE(std::abs(lo - 32.38) < 1.0, "changes at ", lo, " C");
	MESSAGE("sodium sulfate changes at " << lo << " C (32.38, measured)");
}

TEST_CASE("measured: each soluble salt is as dense as its crystal's unit cell (Stage 563)") {
	// the Crystallography Open Database's cells (docs/DATA_SOURCES.md has each entry): their volume in A^3, and formula units
	const struct {
		const char *id;
		double volume, units;
	} cells[] = {
		{ "potassium_nitrate", 319.14, 4 },
		{ "sodium_nitrate", 374.432, 6 },
		{ "ammonium_nitrate", 154.99, 2 },
		{ "silver_nitrate", 518.642, 8 },
		{ "potassium_iodide", 352.726, 4 },
		{ "magnesium_sulfate_heptahydrate", 976.221, 4 },
		{ "magnesium_sulfate_hexahydrate", 1761.17, 8 },
		{ "magnesium_sulfate_monohydrate", 355.992, 4 },
		{ "sodium_sulfate_decahydrate", 1460.3, 4 },
		{ "sodium_sulfate", 709.537, 8 },
		{ "zinc_sulfate_heptahydrate", 974.236, 4 },
		{ "zinc_sulfate_hexahydrate", 1732.05, 8 },
		{ "zinc_sulfate_monohydrate", 353.748, 4 },
		{ "iron_ii_sulfate_heptahydrate", 973.287, 4 },
		{ "iron_ii_sulfate_tetrahydrate", 650.916, 4 },
		{ "iron_ii_sulfate_monohydrate", 364.4, 4 },
		{ "nickel_sulfate_heptahydrate", 951.8, 4 },
		{ "nickel_sulfate_hexahydrate", 840.522, 4 },
		{ "cobalt_sulfate_heptahydrate", 961.665, 4 },
		{ "cobalt_sulfate_hexahydrate", 1733.21, 8 },
		{ "manganese_sulfate_pentahydrate", 379.62, 2 },
		{ "manganese_sulfate_monohydrate", 381.134, 4 },
		{ "magnesium_chloride_hexahydrate", 424.736, 2 },
		{ "calcium_chloride_hexahydrate", 212.431, 1 },
		{ "calcium_chloride_tetrahydrate", 331.003, 2 },
		{ "calcium_chloride_dihydrate", 531.3, 4 },
		{ "barium_chloride_dihydrate", 522.8, 4 },
		{ "strontium_chloride_hexahydrate", 226.289, 1 },
		{ "strontium_chloride_dihydrate", 119.722, 1 },
		{ "cobalt_chloride_hexahydrate", 411.432, 2 },
		{ "nickel_chloride_hexahydrate", 401.091, 2 },
		{ "manganese_chloride_tetrahydrate", 649.2, 4 },
		{ "barium_nitrate", 535.071, 4 },
		{ "potassium_chromate", 471.41, 4 },
		{ "potassium_dichromate", 726.12, 4 },
		{ "potassium_permanganate", 388.793, 4 },
		{ "sodium_thiosulfate_pentahydrate", 937.6, 4 },
		{ "potassium_dihydrogen_phosphate", 384.8, 4 },
		{ "disodium_hydrogen_phosphate_dodecahydrate", 1545.04, 4 },
		{ "disodium_hydrogen_phosphate_heptahydrate", 1058.47, 4 },
		{ "disodium_hydrogen_phosphate_dihydrate", 1153.35, 8 },
		{ "sodium_dihydrogen_phosphate_dihydrate", 547.1, 4 },
		{ "sodium_dihydrogen_phosphate", 672.478, 8 },
		{ "potassium_bicarbonate", 306.626, 4 },
	};
	const SpeciesTable &table = builtin_species();
	for (const auto &c : cells) {
		const SpeciesDef &salt = table.species(species(c.id));
		const double cm3 = c.volume * 0.602214076 / c.units; // (a mole's)
		CHECK_MESSAGE(std::abs(salt.molar_volume * 1e6 / cm3 - 1.0) < 0.005, std::string(c.id), ": ", salt.molar_volume * 1e6, " cm3/mol against its cell's ", cm3);
	}
	// (no cell read: the CRC Handbook (1926)'s 2.040 g/cm3)
	CHECK(std::abs(137.99 / (table.species(species("sodium_dihydrogen_phosphate_monohydrate")).molar_volume * 1e6) - 2.04) < 0.001);
}

namespace {

// (Stage 673) the experiment entropy's four beakers: grams of potassium nitrate in 10.0 g of water, and K = c^2 as its
// tutorial has it written, c the solution's mol/L with 45 mL more a mole (its own volume's, within 3 %)
struct Beaker {
	double grams, k;
	double molality() const { return grams / 101.103 / 0.0100; }
};
constexpr Beaker BEAKERS[4] = { { 4.0, 11.3 }, { 5.0, 16.4 }, { 6.5, 24.9 }, { 8.0, 34.0 } };

// van 't Hoff's line through the first and the last: the heat, J/mol, and the entropy, J/(mol K)
struct Line {
	double heat, entropy;
};
Line line_of(const double (&celsius)[4]) {
	const double t0 = celsius[0] + 273.15, t3 = celsius[3] + 273.15, r = 8.314462618;
	const double heat = r * std::log(BEAKERS[3].k / BEAKERS[0].k) / (1.0 / t0 - 1.0 / t3);
	return Line{ heat, r * std::log(BEAKERS[3].k) + heat / t3 };
}

} // namespace

TEST_CASE("measured: potassium nitrate's four beakers are just full where ICT's curve says, their K the solution's own volume's, and van 't Hoff's line through them gives the curve's own heat within 15 %, over the tables' at no salt (Stage 673)") {
	const SpeciesTable &table = builtin_species();
	const std::vector<Curve> &all = curves();
	const Curve &ict = *std::find_if(all.begin(), all.end(), [](const Curve &c) { return std::string(c.id) == "potassium_nitrate"; });
	const Reaction &r = coming_out(species("potassium_nitrate"));
	double model[4] = {}, curve[4] = {};
	for (int k = 0; k < 4; ++k) {
		const double m = BEAKERS[k].molality();
		double lo = 0.0, hi = 100.0;
		for (int i = 0; i < 40; ++i) {
			const double t = 0.5 * (lo + hi);
			(holds(r, t) < m ? lo : hi) = t;
		}
		model[k] = 0.5 * (lo + hi);
		for (size_t i = 1; i < ict.points.size(); ++i) { // (between its points, ln m against 1/T)
			const auto &[c0, m0] = ict.points[i - 1];
			const auto &[c1, m1] = ict.points[i];
			if (m0 <= m && m <= m1) {
				const double x0 = 1.0 / (c0 + 273.15), x1 = 1.0 / (c1 + 273.15);
				curve[k] = 1.0 / (x0 + (x1 - x0) * std::log(m / m0) / std::log(m1 / m0)) - 273.15;
			}
		}
		// its volume, for the K the tutorial has written
		CellState cell;
		cell.amount.assign(static_cast<size_t>(table.species_count()), 0);
		cell.particles.assign(static_cast<size_t>(table.species_count()), 0);
		for (const Term &t : r.terms()) {
			if (table.species(t.species).phase == Phase::Aqueous) {
				put_amount(table, cell, t.species, static_cast<int64_t>(m * -t.nu * 1e12));
			}
		}
		put_amount(table, cell, species("water"), static_cast<int64_t>(55.508 * 1e12));
		const double litres = 1000.0 * chem::cell_liquid_volume(table, cell, model[k] + 273.15, true), c = m / litres;
		MESSAGE(BEAKERS[k].grams << " g: " << m << " mol/kg, just full at " << model[k] << " C (ICT " << curve[k] << "), K " << c * c << " against the tutorial's " << BEAKERS[k].k);
		CHECK(std::abs(model[k] - curve[k]) < 3.0); // (Stage 563 holds what a kilogram of water holds within 15 %: 3 C here)
		CHECK(c * c == doctest::Approx(BEAKERS[k].k).epsilon(0.03));
	}
	const Line ours = line_of(model), theirs = line_of(curve);
	MESSAGE("heat " << ours.heat / 1000.0 << " kJ/mol, entropy " << ours.entropy << " J/(mol K); on ICT's curve " << theirs.heat / 1000.0 << " and " << theirs.entropy);
	CHECK(ours.heat == doctest::Approx(theirs.heat).epsilon(0.15));
	CHECK(ours.entropy == doctest::Approx(theirs.entropy).epsilon(0.15));
	CHECK(theirs.heat > 34890.0); // (crowded ions: counted by concentration, more than the tables' at no salt)
}
