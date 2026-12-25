// Hydrohalite, NaCl.2H2O (GAME_SPEC §8, §9, Stage 1282): the solid a strong salt solution grows below about 0 C. Where it
// meets ice in brine, and where it meets salt, held to the measurements Archer 1992 (JPCRD 21, 793) collects.
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <utility>
#include <vector>

using namespace chem;

namespace {

// the affinity of `reaction` to grow its solid in a kilogram of water with `m` mol of sodium chloride, J/mol
double grows(size_t reaction, double m, double kelvin) {
	const SpeciesTable &t = builtin_species();
	CellState c{ std::vector<int64_t>(static_cast<size_t>(t.species_count()), 0), 0, std::vector<int64_t>(static_cast<size_t>(t.species_count()), 0) };
	const auto put = [&](SpeciesId s, double mol) {
		bool ok = false;
		const Amount a = amount_from_mol(mol, ok);
		REQUIRE(ok);
		testing::put_amount(t, c, s, a.quanta);
	};
	put(builtin::water, 1.0 / 0.018015);
	put(builtin::sodium_chloride_aq, m);
	bool defined = false;
	const double a = affinity(t, testing::settled(c, kelvin), builtin_reactions()[reaction].terms(), kelvin, defined);
	REQUIRE(defined);
	return a;
}

// the molality at which `reaction`'s solid neither grows nor dissolves (salt's grow in the stronger, ice in the weaker)
double saturated(size_t reaction, double kelvin) {
	const bool ice = reaction == builtin::reaction::water_freezing;
	double lo = 1.0, hi = 9.0;
	for (int i = 0; i < 50; ++i) {
		const double mid = 0.5 * (lo + hi);
		((grows(reaction, mid, kelvin) > 0.0) == ice ? lo : hi) = mid;
	}
	return 0.5 * (lo + hi);
}

// where two solids stand in one brine, between two temperatures: K, mol/kg
std::pair<double, double> meet(size_t a, size_t b, double lo, double hi) {
	const auto apart = [&](double kelvin) { return saturated(a, kelvin) - saturated(b, kelvin); };
	const bool rising = apart(lo) < 0.0;
	REQUIRE(rising != (apart(hi) < 0.0));
	for (int i = 0; i < 40; ++i) {
		const double mid = 0.5 * (lo + hi);
		((apart(mid) < 0.0) == rising ? lo : hi) = mid;
	}
	return { 0.5 * (lo + hi), saturated(a, 0.5 * (lo + hi)) };
}

} // namespace

TEST_CASE("sources: hydrohalite has the row cited (Stage 1282)") {
	const SpeciesTable &t = builtin_species();
	const SpeciesDef &d = t.species(builtin::sodium_chloride_dihydrate);
	CHECK(std::abs(d.s0 - 162.51) < 0.01); // Archer 1992, Table 2
	CHECK(std::abs(d.cp - 137.0) < 0.01); // his equation 28
	CHECK(std::abs(static_cast<double>(t.molar_mass_ug(builtin::sodium_chloride_dihydrate)) * 1e-6 / (d.molar_volume * 1e6) - 1.629) < 1e-3); // section 5
	// its Gibbs energy of solution, Table 2: -8.953775 +- 0.041 kJ/mol (made from this table's salt, 38 J/mol from Archer's)
	double g = 0.0;
	for (const auto &term : builtin_reactions()[builtin::reaction::sodium_chloride_dihydrate_crystallization].terms()) {
		const SpeciesDef &s = t.species(term.species);
		g -= term.nu * (s.hf - 298.15 * s.s0);
	}
	CHECK(std::abs(g / 1e3 + 8.953775) < 0.041);
}

TEST_CASE("measured: ice, hydrohalite and salt meet in brine where Archer's collected measurements have them (Stage 1282)") {
	namespace rx = builtin::reaction;
	// Archer 1992, Table 5, "Reported": ice with hydrohalite in seven works, 251.55 to 252.34 K and 5.08 to 5.26 mol/kg;
	// hydrohalite with salt in seven, 273.20 to 273.35 K and 5.89 to 6.103 mol/kg
	const auto cold = meet(rx::water_freezing, rx::sodium_chloride_dihydrate_crystallization, 245.0, 262.0);
	const auto warm = meet(rx::sodium_chloride_dihydrate_crystallization, rx::sodium_chloride_crystallization, 262.0, 285.0);
	MESSAGE("ice and hydrohalite: " << cold.first << " K, " << cold.second << " mol/kg; hydrohalite and salt: " << warm.first << " K, " << warm.second << " mol/kg");
	CHECK(cold.first > 251.55);
	CHECK(cold.first < 252.34);
	CHECK(cold.second > 5.08);
	CHECK(cold.second < 5.26);
	CHECK(warm.first > 273.20);
	CHECK(warm.first < 273.35);
	CHECK(warm.second > 5.89);
	CHECK(warm.second < 6.103);
}

TEST_CASE("measured: hydrohalite takes days to come of cold brine at rest, as in Bode et al.'s vials at -18 C (Stage 1282)") {
	// Bode et al. 2015 (Cryst. Growth Des. 15, 3166), supporting information, SI-2 and Table SI4-1, not shaken: 10 mL of brine at
	// -18 C, c over its saturation by 15, 10, 8 and 5 %, has its first crystal after 1.9, 2.2, 4.3 and 8.1 days in the mean.
	// Their brine is salt's saturated at 20 C (359 g to a litre of water) with a little water: 8.9 g of water to the vial.
	const Kinetics &k = builtin_reactions()[builtin::reaction::sodium_chloride_dihydrate_crystallization].kinetics();
	const double kelvin = 255.15, full = saturated(builtin::reaction::sodium_chloride_dihydrate_crystallization, kelvin);
	MESSAGE("hydrohalite's saturation at -18 C: " << full << " mol/kg");
	for (const auto &[over, days] : { std::pair{ 0.15, 1.9 }, std::pair{ 0.10, 2.2 }, std::pair{ 0.08, 4.3 }, std::pair{ 0.05, 8.1 } }) {
		const double excess = std::exp(grows(builtin::reaction::sodium_chloride_dihydrate_crystallization, full * (1.0 + over), kelvin) / (GAS_CONSTANT * kelvin)) - 1.0;
		const double mean = 1.0 / (k.nucleation * 0.0089 * std::pow(excess, k.nucleation_order)) / 86400.0;
		MESSAGE(100.0 * over << " % over: S - 1 = " << excess << ", " << mean << " days (measured " << days << ")");
		CHECK(mean < days * 1.5);
		CHECK(mean > days / 1.5);
	}
}

TEST_CASE("hydrohalite: with some of it there, ice and salt water settle where the three stand together, from the colder side, every invariant held (Stage 1282)") {
	// 100 g of ice, 60 g of water with 6 mol/kg of salt and 10 g of salt grains at 247 K, on the side where ice meets plain salt;
	// alone, with 2 g of hydrohalite in fine grains: it grows, its heat warms them all to the point of the test above
	using namespace builtin;
	const SpeciesTable &t = builtin_species();
	const auto quanta = [](double mol) {
		bool ok = false;
		const Amount a = amount_from_mol(mol, ok);
		REQUIRE(ok);
		return a.quanta;
	};
	World::Builder b(t);
	const CellId bath = b.add_cell("bath");
	const auto grains = [&](SpeciesId s, double grams, int64_t pieces) {
		b.set_amount(bath, s, Amount{ quanta(grams / (static_cast<double>(t.molar_mass_ug(s)) * 1e-6)) });
		b.set_particles(bath, s, pieces);
	};
	b.set_amount(bath, water, Amount{ quanta(60.0 / 18.015) });
	b.set_amount(bath, sodium_ion, Amount{ quanta(0.36) });
	b.set_amount(bath, chloride_ion, Amount{ quanta(0.36) });
	grains(ice, 100.0, 2000);
	grains(sodium_chloride, 10.0, 250000);
	grains(sodium_chloride_dihydrate, 2.0, 1000000);
	b.set_temperature(bath, 247.0);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	const double point = meet(reaction::water_freezing, reaction::sodium_chloride_dihydrate_crystallization, 245.0, 262.0).first;
	double kelvin = 0.0;
	for (int step = 1; step <= 60 * 3600; ++step) {
		const StepTrace trace = sim.step();
		if (step % 36000 == 0) {
			const Violations v = check_all(t, trace, sim.equilibria());
			REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
			REQUIRE(sim.world().temperature(bath, kelvin));
			const int minutes = step / 3600;
			MESSAGE("after " << minutes << " min: " << kelvin << " K");
		}
	}
	CHECK(std::abs(kelvin - point) < 0.1);
}
