// Calcium chloride's dihydrate gives up its water when heated, and the dry salt is left (GAME_SPEC §8, §10; Stage 1932): two
// first-order steps, each held to its source; docs/TDD_1932_CALCIUM_CHLORIDE_DRIES.md.
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

using namespace chem;

namespace {

const Reaction &step_of(int k) { return builtin_reactions()[static_cast<size_t>(k == 0 ? builtin::reaction::calcium_dihydrate_dehydration : builtin::reaction::calcium_monohydrate_dehydration)]; }

// where a step that gives off one steam stands in balance with so much of it, C: its heat and entropy carried from 25 C by the heat capacities
double stands_at(const Reaction &r, double bar) {
	double low = 250.0, high = 500.0;
	for (int i = 0; i < 60; ++i) {
		const double kelvin = 0.5 * (low + high);
		double g = GAS_CONSTANT * kelvin * std::log(bar);
		for (const Term &t : r.terms()) {
			const SpeciesDef &d = builtin_species().species(t.species);
			g += t.nu * (d.hf + d.cp * (kelvin - 298.15) - kelvin * (d.s0 + d.cp * std::log(kelvin / 298.15)));
		}
		(g > 0.0 ? low : high) = kelvin;
	}
	return 0.5 * (low + high) - 273.15;
}

// a pan held at a temperature under a room's air of so much steam (mol in a mol of nitrogen)
struct Pan {
	CellId pan{};
	Simulation sim;
	int64_t has(SpeciesId s) const { return sim.world().snapshot_cell(pan).amount[static_cast<size_t>(s.index)]; }
};

Pan held(double celsius, std::vector<std::pair<SpeciesId, double>> mol) {
	World::Builder w(builtin_species());
	const CellId pan = w.add_cell("pan");
	const CellId furnace = w.add_reservoir("furnace", celsius + 273.15);
	w.add_edge(pan, furnace, PHASES_NONE, 1e6);
	bool ok = false;
	for (const auto &[s, n] : mol) {
		w.set_amount(pan, s, amount_from_mol(n, ok));
	}
	w.set_amount(pan, builtin::glass, amount_from_mol(1.0, ok)).set_temperature(pan, celsius + 273.15);
	std::string why;
	auto world = w.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	return { pan, Simulation(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end())) };
}

} // namespace

TEST_CASE("sources: calcium chloride's dry salts have the rows cited (Stage 1932)") {
	const struct {
		SpeciesId id;
		double hf_kj, s0, cp, g_cm3;
	} rows[] = {
		{ builtin::calcium_chloride, -795.8, 104.6, 72.59, 2.187 }, // NBS 1982 p. 2-267
		{ builtin::calcium_chloride_monohydrate, -1102.7, 155.1, 111.5, 2.316 }, // (estimated: see its source's row)
	};
	const SpeciesTable &t = builtin_species();
	for (const auto &row : rows) {
		const SpeciesDef &d = t.species(row.id);
		CAPTURE(d.id);
		CHECK(std::abs(d.hf - row.hf_kj * 1e3) < 11.0);
		CHECK(std::abs(d.s0 - row.s0) < 0.01);
		CHECK(std::abs(d.cp - row.cp) < 0.01);
		CHECK(std::abs(static_cast<double>(t.molar_mass_ug(row.id)) * 1e-6 / (d.molar_volume * 1e6) - row.g_cm3) < 1e-3);
	}
	// the cells: van Bever and Nieuwenkamp 1935 (Pnnm, 168.5 A3, Z 2); Eberbach 2025 (Pmmn, 0.185 nm3, Z 2)
	const auto cell = [&](SpeciesId s, double a3) { return 2.0 * static_cast<double>(t.molar_mass_ug(s)) * 1e-6 / (0.602214076 * a3); };
	CHECK(std::abs(cell(builtin::calcium_chloride, 168.5) - 2.187) < 0.005);
	CHECK(std::abs(cell(builtin::calcium_chloride_monohydrate, 185.0) - 2.316) < 0.005);
}

TEST_CASE("sources: calcium chloride's drying has Kato's rates (Stage 1932)") {
	const std::array<std::array<double, 2>, 2> cited{ { { 1.16e8, 72.5e3 }, { 1.06e9, 81.5e3 } } };
	for (int k = 0; k < 2; ++k) {
		const Kinetics &law = step_of(k).kinetics();
		REQUIRE(law.law == Kinetics::Law::FirstOrder);
		CHECK(law.prefactor == doctest::Approx(cited[static_cast<size_t>(k)][0]));
		CHECK(law.activation == doctest::Approx(cited[static_cast<size_t>(k)][1]));
	}
}

TEST_CASE("measured: calcium chloride's dihydrate loses its first water where Eberbach's did, and the monohydrate its last one hotter (Stage 1932)") {
	// Eberbach and others 2025, under 12 mbar, 12 h at each temperature: the monohydrate the stable one from 67 to 61 C, the dihydrate
	// forming at 59. The monohydrate's heat is set by it. The last water was gone by 110 C: that is not set, it follows
	const double first = stands_at(step_of(0), 0.012), last = stands_at(step_of(1), 0.012);
	MESSAGE("under 12 mbar: 2 to 1 at " << first << " C, 1 to 0 at " << last << " C");
	CHECK(first > 59.0);
	CHECK(first < 61.0);
	CHECK(last > first);
	CHECK(last < 110.0);
}

TEST_CASE("calcium chloride's dihydrate keeps its water in a room and loses it on a hot pan, its calcium kept (Stage 1932)") {
	// 0.15 g under a mole of air with 12 mbar of steam, an hour at 21 C and ten minutes at 150 C
	const double n0 = 0.15 / 147.01;
	const auto after = [&](double celsius, double seconds) {
		Pan p = held(celsius, { { builtin::calcium_chloride_dihydrate, n0 }, { builtin::nitrogen, 1.0 }, { builtin::steam, 0.012 } });
		const int64_t start = p.has(builtin::calcium_chloride_dihydrate);
		p.sim.set_step_seconds(1.0);
		for (double t = 0.0; t < seconds; t += 1.0) {
			p.sim.step();
		}
		const int64_t two = p.has(builtin::calcium_chloride_dihydrate), one = p.has(builtin::calcium_chloride_monohydrate), dry = p.has(builtin::calcium_chloride);
		CHECK(two + one + dry == start);
		MESSAGE(celsius << " C: " << static_cast<double>(two) / static_cast<double>(start) << " dihydrate, " << static_cast<double>(one) / static_cast<double>(start) << " monohydrate, " << static_cast<double>(dry) / static_cast<double>(start) << " dry");
		return std::array<double, 2>{ static_cast<double>(two) / static_cast<double>(start), static_cast<double>(dry) / static_cast<double>(start) };
	};
	CHECK(after(21.0, 3600.0)[0] > 0.999);
	CHECK(after(150.0, 600.0)[1] > 0.99);
}

TEST_CASE("calcium chloride with some water in it takes more from damp air, slowly, and the wholly dry salt none: what is left out (Stage 1932)") {
	// 1.11 g under ten moles of air with 12 mbar of steam, an hour at 21 C
	const auto after = [&](std::vector<std::pair<SpeciesId, double>> salt) {
		salt.insert(salt.end(), { { builtin::nitrogen, 10.0 }, { builtin::steam, 0.12 } });
		Pan p = held(21.0, salt);
		p.sim.set_step_seconds(1.0);
		for (int i = 0; i < 3600; ++i) {
			p.sim.step();
		}
		const double two = static_cast<double>(p.has(builtin::calcium_chloride_dihydrate)) * MOL_PER_QUANTUM, one = static_cast<double>(p.has(builtin::calcium_chloride_monohydrate)) * MOL_PER_QUANTUM,
					 dry = static_cast<double>(p.has(builtin::calcium_chloride)) * MOL_PER_QUANTUM;
		MESSAGE(two << " mol dihydrate, " << one << " monohydrate, " << dry << " dry");
		return two + one;
	};
	// (the simplification calcium_chloride_dries_by_two_steps says so; a law for it changes the first line)
	CHECK(after({ { builtin::calcium_chloride, 0.01 } }) == 0.0);
	CHECK(after({ { builtin::calcium_chloride, 0.009 }, { builtin::calcium_chloride_monohydrate, 0.001 } }) > 0.00101);
}

TEST_CASE("the dry calcium chloride dissolves in water again and heats it by NBS's 81 kJ a mole (Stage 1932)") {
	// 1.11 g in grains of 0.3 mm in 100 g of water, unstirred: the heat against what warms the water by
	World::Builder w(builtin_species());
	const CellId cup = w.add_cell("cup");
	bool ok = false;
	w.set_amount(cup, builtin::water, amount_from_mol(5.551, ok)).set_amount(cup, builtin::calcium_chloride, amount_from_mol(0.01, ok)).set_particles(cup, builtin::calcium_chloride, 36000).set_temperature(cup, 298.15);
	std::string why;
	auto world = w.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_step_seconds(1.0);
	for (int i = 0; i < 3600; ++i) {
		sim.step();
	}
	const CellState end = sim.world().snapshot_cell(cup);
	CHECK(end.amount[static_cast<size_t>(builtin::calcium_chloride.index)] == 0);
	const double kelvin = thermal_state(builtin_species(), end).temperature - 298.15;
	MESSAGE("warmed by " << kelvin << " K");
	CHECK(std::abs(kelvin - 813.0 / (5.551 * 75.3)) < 0.1); // NBS: -81.3 kJ/mol to infinite dilution
}
