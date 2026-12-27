// Sal ammoniac heated (GAME_SPEC §7 Surface law, §8, Stage 1364; docs/TDD_1364_SAL_AMMONIAC_HEATED.md): it parts into
// ammonia and hydrogen chloride; the gas against its sources (docs/DATA_SOURCES.md, "Sal ammoniac's vapour (Stage 1364)")
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <utility>
#include <vector>

using namespace chem;

namespace {

Amount mol(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a;
}

const SpeciesDef &def(SpeciesId s) {
	return builtin_species().species(s);
}

// Kp of NH4Cl(s) = NH3(g) + HCl(g), bar^2, from the three's own rows
double parting(double kelvin) {
	double dh = 0.0, ds = 0.0;
	for (const auto &[s, nu] : { std::pair{ builtin::ammonia, 1.0 }, std::pair{ builtin::hydrogen_chloride, 1.0 }, std::pair{ builtin::ammonium_chloride, -1.0 } }) {
		dh += nu * (def(s).hf + def(s).cp * (kelvin - T0));
		ds += nu * (def(s).s0 + def(s).cp * std::log(kelvin / T0));
	}
	return std::exp((ds - dh / kelvin) / GAS_CONSTANT);
}

Simulation heated(double salt_mol, int64_t grains, double air_mol, double kelvin) {
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("cell");
	b.set_amount(cell, builtin::ammonium_chloride, mol(salt_mol)).set_particles(cell, builtin::ammonium_chloride, grains);
	b.set_amount(cell, builtin::glass, mol(20.0));
	b.set_amount(cell, builtin::nitrogen, mol(0.79 * air_mol)).set_amount(cell, builtin::oxygen, mol(0.21 * air_mol));
	b.set_temperature(cell, kelvin);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(true);
	return sim;
}

} // namespace

TEST_CASE("measured: hydrogen chloride over hydrochloric acid at 25 C is Bates and Kirschman's; it diffuses in air as Tang, Cox and Kalberer give it (Stage 1364)") {
	const SpeciesTable &t = builtin_species();
	CHECK(gas_diffusion(t, builtin::hydrogen_chloride, 296.0) == doctest::Approx(118.0 / 760.0 * 1e-4).epsilon(1e-3));
	// Table I, mmHg at 25 C. The limit, 7 %, written before the first run: the ions' activity is held to 2 % up to 3 mol/kg
	// (Stage 64), twice in the pressure, and the paper's own mean deviation is 2.8 %. Stronger, nothing holds the activity:
	// told, not held
	const Reaction &r = builtin_reactions()[static_cast<size_t>(builtin::reaction::hydrogen_chloride_dissolution)];
	const struct {
		double m, mmhg;
	} rows[] = { { 3.240, 0.00780 }, { 5.041, 0.0557 }, { 7.148, 0.385 }, { 9.990, 4.260 } };
	for (const auto &row : rows) {
		World::Builder b(t);
		const CellId cell = b.add_cell("acid");
		b.set_amount(cell, builtin::water, mol(1.0 / 0.0180153)).set_amount(cell, builtin::hydrogen_ion, mol(row.m)).set_amount(cell, builtin::chloride_ion, mol(row.m));
		b.set_amount(cell, builtin::nitrogen, mol(1.0)).set_amount(cell, builtin::hydrogen_chloride, mol(1e-5)).set_temperature(cell, 298.15);
		std::string why;
		auto world = b.build(&why);
		REQUIRE_MESSAGE(world.has_value(), why);
		bool defined = false;
		const double a = affinity(t, world->snapshot_cell(cell), r.terms(), 298.15, defined);
		REQUIRE(defined);
		const double model = P_ATMOSPHERE * 1e-5 / (1.0 + 1e-5) * std::exp(-a / (GAS_CONSTANT * 298.15)) / 133.322;
		MESSAGE(row.m << " mol/kg: " << model << " mmHg, measured " << row.mmhg << " (" << (model / row.mmhg - 1.0) * 100.0 << " %)");
		if (row.m < 4.0) {
			CHECK(std::fabs(model / row.mmhg - 1.0) < 0.07);
		}
	}
}

TEST_CASE("measured: hydrogen chloride leaves hot water as Simonson and Palmer measured it: boiling salt water gives off a trace (Stage 1364)") {
	// Simonson, Palmer and Carter 1994 (OSTI 889220), Fig. 4: log KD of HCl, its mol per kg of steam over its ions' activities,
	// at water's own vapour pressure; read off the plot, -0.8 at 150 C and 0.0 at 200. The limit, 0.2, is how finely the plot
	// can be read (its axis goes by 2), written before the first run. The steam tables' vapour pressures of water, kPa
	const SpeciesTable &t = builtin_species();
	const Reaction &r = builtin_reactions()[static_cast<size_t>(builtin::reaction::hydrogen_chloride_dissolution)];
	const struct {
		double celsius, steam_kpa, log_kd;
	} rows[] = { { 150.0, 476.2, -0.8 }, { 200.0, 1554.9, 0.0 } };
	for (const auto &row : rows) {
		const double kelvin = row.celsius + 273.15, m = 1e-4, share = 1e-5; // (so dilute that an ion's activity is its molality)
		World::Builder b(t);
		const CellId cell = b.add_cell("acid");
		b.set_amount(cell, builtin::water, mol(1.0 / 0.0180153)).set_amount(cell, builtin::hydrogen_ion, mol(m)).set_amount(cell, builtin::chloride_ion, mol(m));
		b.set_amount(cell, builtin::nitrogen, mol(1.0)).set_amount(cell, builtin::hydrogen_chloride, mol(share)).set_temperature(cell, kelvin);
		std::string why;
		auto world = b.build(&why);
		REQUIRE_MESSAGE(world.has_value(), why);
		bool defined = false;
		const double a = affinity(t, world->snapshot_cell(cell), r.terms(), kelvin, defined);
		REQUIRE(defined);
		const double pascal = P_ATMOSPHERE * share / (1.0 + share) * std::exp(-a / (GAS_CONSTANT * kelvin));
		const double log_kd = std::log10(pascal / (row.steam_kpa * 1e3) / 0.0180153 / (m * m));
		MESSAGE(row.celsius << " C: log KD " << log_kd << ", measured " << row.log_kd);
		CHECK(std::fabs(log_kd - row.log_kd) < 0.2);
	}
}

TEST_CASE("measured: hydrogen chloride over boiling salt water is the law's, with its acid's activity as Mesmer and Holmes give it: a trace (Stage 1364)") {
	// The law apart from the tables: HCl(g) = H+ + Cl-, dG -35.93 and dH -74.85 kJ/mol, dCp -165.5 J/(mol K) at 25 C. The acid's mean
	// activity coefficient at 100 C: 0.691 in 1 mol/kg of salt, measured (Mesmer and Holmes 1991, OSTI 5388530, Table V); 1.236 in
	// 4.7, by the USGS's pitzer.dat, which gives 0.678 at 1. Held to 20 %. (The limits first written, before a source was in hand,
	// were guesses: a coefficient of 0.5 to 1.1. The game passed them at 1 mol/kg and not at 4.7, where the source lies past them too)
	const SpeciesTable &t = builtin_species();
	const Reaction &r = builtin_reactions()[static_cast<size_t>(builtin::reaction::hydrogen_chloride_dissolution)];
	const double kelvin = 373.15, acid = 1e-6;
	const double constant = std::exp(35.93e3 / (GAS_CONSTANT * T0) + 74.85e3 / GAS_CONSTANT * (1.0 / kelvin - 1.0 / T0) - 165.5 / GAS_CONSTANT * (std::log(kelvin / T0) + T0 / kelvin - 1.0));
	const struct {
		double salt, coefficient;
	} rows[] = { { 1.0, 0.691 }, { 4.7, 1.236 } };
	for (const auto &row : rows) {
		const double share = 1e-9;
		World::Builder b(t);
		const CellId cell = b.add_cell("brine");
		b.set_amount(cell, builtin::water, mol(1.0 / 0.0180153)).set_amount(cell, builtin::sodium_ion, mol(row.salt)).set_amount(cell, builtin::chloride_ion, mol(row.salt + acid));
		b.set_amount(cell, builtin::hydrogen_ion, mol(acid)).set_amount(cell, builtin::nitrogen, mol(1.0)).set_amount(cell, builtin::hydrogen_chloride, mol(share)).set_temperature(cell, kelvin);
		std::string why;
		auto world = b.build(&why);
		REQUIRE_MESSAGE(world.has_value(), why);
		bool defined = false;
		const double a = affinity(t, world->snapshot_cell(cell), r.terms(), kelvin, defined);
		REQUIRE(defined);
		const double bar = P_ATMOSPHERE / 1e5 * share * std::exp(-a / (GAS_CONSTANT * kelvin));
		const double law = acid * row.salt * row.coefficient * row.coefficient / constant;
		MESSAGE(row.salt << " mol/kg: " << bar << " bar, the law's " << law);
		CHECK(bar == doctest::Approx(law).epsilon(0.2));
	}
}

TEST_CASE("measured: sal ammoniac's two gases press as its rows say, over Smith and Calvert's by a quarter: known wrong, its one crystal's (Stage 1364)") {
	// KNOWN WRONG (sal_ammoniac_pressure_high; Stage 1364, docs/TDD_1364_SAL_AMMONIAC_HEATED.md, 3): the salt's one row
	// Table VI, mmHg. The 4 % it is held to is missed (docs/TDD_1364, 3): what is held here is the miss itself, both ways
	const struct {
		double celsius, mmhg;
	} rows[] = { { 250.0, 49.5 }, { 300.0, 252.5 }, { 330.0, 610.6 }, { 350.0, 1063.0 } };
	for (const auto &row : rows) {
		const double model = 2.0 * std::sqrt(parting(row.celsius + 273.15)) * P_STANDARD / 133.322;
		MESSAGE(row.celsius << " C: " << model << " mmHg, measured " << row.mmhg);
		CHECK(model / row.mmhg > 1.13);
		CHECK(model / row.mmhg < 1.28);
	}
}

TEST_CASE("sal ammoniac: heated dry it leaves as ammonia and hydrogen chloride, as fast as the two spread from it through the air (Stage 1364)") {
	for (const double kelvin : { 450.0, 520.0 }) {
		CAPTURE(kelvin);
		Simulation sim = heated(0.02, 2000, 5.0, kelvin);
		sim.set_step_seconds(0.05);
		const CellId cell{ 0 };
		const Totals genesis = totals(builtin_species(), sim.world().snapshot());
		// none of either about: each grain gives off pi d^2 J, J = 2 sqrt(D1 D2) c / d, c = sqrt(Kp) P / RT (Sh 2, still air)
		const double d = particle_diameter(builtin_species(), sim.world().snapshot_cell(cell), builtin::ammonium_chloride);
		const double both = std::sqrt(gas_diffusion(builtin_species(), builtin::ammonia, kelvin) * gas_diffusion(builtin_species(), builtin::hydrogen_chloride, kelvin));
		const double want = 2000.0 * 2.0 * 3.14159265358979 * d * both * std::sqrt(parting(kelvin)) * P_STANDARD / (GAS_CONSTANT * kelvin);
		const StepTrace first = sim.step();
		const double left = 0.02 - sim.world().amount(cell, builtin::ammonium_chloride).mol();
		MESSAGE("at " << kelvin << " K: " << left / 0.05 * 53.49e3 << " mg/s at first, the spreading's " << want * 53.49e3);
		CHECK(left / 0.05 == doctest::Approx(want).scale(0.0).epsilon(0.03));
		CHECK(entropy_change(builtin_species(), first) > 0.0);
		CHECK(sim.world().amount(cell, builtin::ammonia).quanta == sim.world().amount(cell, builtin::hydrogen_chloride).quanta);
		for (int i = 0; i < 400; ++i) {
			sim.step();
		}
		CHECK(totals(builtin_species(), sim.world().snapshot()) == genesis);
	}
}
