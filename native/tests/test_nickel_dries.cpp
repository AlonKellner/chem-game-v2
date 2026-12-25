// Nickel sulfate's crystals give up their water when heated (GAME_SPEC §8, Stage 1196): three first-order steps, 6 to 4
// to 1 to 0 waters, as copper sulfate's. Each held at its source's own conditions; docs/TDD_1196_HYDRATES_LOSE_WATER.md.
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <string>
#include <vector>

using namespace chem;

namespace {

const std::array<int, 3> &steps() {
	static const std::array<int, 3> out{ builtin::reaction::nickel_hexahydrate_dehydration, builtin::reaction::nickel_tetrahydrate_dehydration, builtin::reaction::nickel_monohydrate_dehydration };
	return out;
}

const Kinetics &law(size_t k) { return builtin_reactions()[static_cast<size_t>(steps()[k])].kinetics(); }

double rate(size_t k, double kelvin) { return law(k).prefactor * std::exp(-law(k).activation / (GAS_CONSTANT * kelvin)); }

} // namespace

TEST_CASE("sources: nickel sulfate's dry solids have the rows cited (Stage 1196)") {
	const struct {
		SpeciesId id;
		double hf_kj, s0, cp, g_cm3;
	} rows[] = {
		{ builtin::nickel_sulfate_tetrahydrate, -2104.1, 207.6, 250.0, 2.35 }, // NBS 1982 p. 2-167; Koehler and Zaeske 1964
		{ builtin::nickel_sulfate_monohydrate, -872.91 - 315.98, 101.3 + 33.3, 133.1, 3.357 }, // (estimated: five neighbours)
		{ builtin::nickel_sulfate, -872.91, 101.3, 99.08, 4.01 }, // NBS 1982; Stuve 1978 and Weller 1965, by Archer 1999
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
	// the cells: Dimaras 1957 (Cmcm, 256.217 A3, Z 4), and the monohydrate's C2/c, 6.824, 7.594, 7.457 A, 117.79 degrees, Z 4
	const auto cell = [&](SpeciesId s, double a3) { return 4.0 * static_cast<double>(t.molar_mass_ug(s)) * 1e-6 / (0.602214076 * a3); };
	CHECK(std::abs(cell(builtin::nickel_sulfate, 256.217) - 4.01) < 0.005);
	CHECK(std::abs(cell(builtin::nickel_sulfate_monohydrate, 6.824 * 7.594 * 7.457 * std::sin(117.79 * 3.14159265358979 / 180.0)) - 3.357) < 0.005);
}

TEST_CASE("measured: nickel sulfate's hexahydrate has Köhler and Zäske's steam over it, 40 to 54 C (Stage 1196)") {
	// log10(p/Torr) = 9.34 - 2478 K/T, 313.15 to 327.15 K, for 6 to 4 waters (as Archer 1999, section 15, gives it)
	const Reaction &r = builtin_reactions()[static_cast<size_t>(steps()[0])];
	for (const double kelvin : { 313.15, 320.15, 327.15 }) {
		CAPTURE(kelvin);
		double h = 0.0, s = 0.0, waters = 0.0;
		for (const Term &t : r.terms()) {
			const SpeciesDef &d = builtin_species().species(t.species);
			h += t.nu * (d.hf + d.cp * (kelvin - 298.15));
			s += t.nu * (d.s0 + d.cp * std::log(kelvin / 298.15));
			waters += t.species == builtin::steam ? t.nu : 0.0;
		}
		REQUIRE(waters == 2.0);
		const double torr = std::exp(-(h - kelvin * s) / (waters * GAS_CONSTANT * kelvin)) * 750.0617;
		const double measured = std::pow(10.0, 9.34 - 2478.0 / kelvin);
		MESSAGE(kelvin << " K: " << torr << " Torr, measured " << measured);
		CHECK(std::abs(torr / measured - 1.0) < 0.02);
	}
}

TEST_CASE("measured: nickel sulfate's dehydrations peak where Nandi's did, heated at 5 C a minute (Stage 1196)") {
	// Nandi, Deshpande and Kher 1979, DTG of powder at 5 C/min: 134, 178 and 345 C (as Manomenova, Rudneva and Voloshin
	// 2016 give it). The prefactors are made of them, so this holds the numbers and the steps' order, not the energies.
	const std::array<double, 3> peaks{ 134.0, 178.0, 345.0 }, waters{ 2.0, 3.0, 1.0 };
	std::array<double, 4> x{ 1.0, 0.0, 0.0, 0.0 };
	std::array<double, 3> fastest{}, at{};
	const double dt = 0.1, rise = 5.0 / 60.0;
	for (double kelvin = 298.15; kelvin < 723.15; kelvin += rise * dt) {
		std::array<double, 3> gone{};
		for (size_t k = 0; k < 3; ++k) {
			gone[k] = x[k] * (1.0 - std::exp(-rate(k, kelvin) * dt));
		}
		for (size_t k = 0; k < 3; ++k) {
			x[k] -= gone[k];
			x[k + 1] += gone[k];
			if (gone[k] * waters[k] > fastest[k]) {
				fastest[k] = gone[k] * waters[k];
				at[k] = kelvin - 273.15;
			}
		}
	}
	for (size_t k = 0; k < 3; ++k) {
		REQUIRE(law(k).law == Kinetics::Law::FirstOrder);
		MESSAGE("step " << k + 1 << " peaks at " << at[k] << " C, measured " << peaks[k]);
		CHECK(std::abs(at[k] - peaks[k]) < 5.0);
	}
	CHECK(x[3] > 0.999);
}

TEST_CASE("nickel sulfate heated dry in the kernel loses its six waters as steam, its nickel kept (Stage 1196)") {
	// 10 mg in nitrogen on a pan held at 400 C: the last step's half life there is 9 s by its law
	World::Builder w(builtin_species());
	const CellId pan = w.add_cell("pan");
	const CellId furnace = w.add_reservoir("furnace", 673.15);
	w.add_edge(pan, furnace, PHASES_NONE, 1e6);
	bool ok = false;
	const double n0 = 0.010 / 262.86;
	w.set_amount(pan, builtin::nickel_sulfate_hexahydrate, amount_from_mol(n0, ok)).set_amount(pan, builtin::glass, amount_from_mol(1.0, ok));
	w.set_amount(pan, builtin::nitrogen, amount_from_mol(1.0, ok)).set_temperature(pan, 673.15);
	std::string why;
	auto world = w.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	const auto quanta = [&](const Simulation &sim, SpeciesId s) { return sim.world().snapshot_cell(pan).amount[static_cast<size_t>(s.index)]; };
	const int64_t start = world->snapshot_cell(pan).amount[static_cast<size_t>(builtin::nickel_sulfate_hexahydrate.index)];
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_step_seconds(1.0);
	for (int i = 0; i < 300; ++i) {
		sim.step();
	}
	const int64_t dry = quanta(sim, builtin::nickel_sulfate);
	CHECK(dry + quanta(sim, builtin::nickel_sulfate_monohydrate) + quanta(sim, builtin::nickel_sulfate_tetrahydrate) + quanta(sim, builtin::nickel_sulfate_hexahydrate) == start);
	CHECK(static_cast<double>(dry) > 0.99 * static_cast<double>(start));
	CHECK(quanta(sim, builtin::steam) > 5 * start);
}
