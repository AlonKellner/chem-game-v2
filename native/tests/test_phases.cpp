// A substance's phases (GAME_SPEC §8 "A substance's phases"; Stage 532, docs/TDD_532_PHASE_SIBLINGS.md): the solids
// the data's liquids were given, each melting where it was measured to with the heat it was measured to take, and the
// changes of phase made as a family: freezing from under the melting point, subliming into dry gas. Held to the
// sources of docs/DATA_SOURCES.md, "A substance's phases".
#include "chem/builtin_ids.hpp"
#include "chem/equilibrium.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

using namespace chem;

namespace {

Amount mol(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a;
}

std::vector<Reaction> shipped() {
	return std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end());
}

const Reaction &named(std::string_view id) {
	for (const Reaction &r : builtin_reactions()) {
		if (r.id() == id) {
			return r;
		}
	}
	FAIL("no reaction " << id);
	return builtin_reactions()[0];
}

double kg_per_mol(SpeciesId s) {
	return static_cast<double>(builtin_species().molar_mass_ug(s)) * 1e-9;
}

// where a liquid and its solid have one potential, at one atmosphere
double melting_point(const Reaction &freezing, SpeciesId liquid, double lo, double hi) {
	const SpeciesTable &table = builtin_species();
	CellState state;
	state.amount.assign(static_cast<size_t>(table.species_count()), 0);
	state.particles.assign(static_cast<size_t>(table.species_count()), 0);
	state.amount[static_cast<size_t>(liquid.index)] = mol(1.0).quanta;
	for (int i = 0; i < 60; ++i) {
		const double mid = 0.5 * (lo + hi);
		bool defined = false;
		const double a = affinity(table, state, freezing.terms(), mid, defined);
		REQUIRE(defined);
		(a > 0.0 ? lo : hi) = mid;
	}
	return 0.5 * (lo + hi);
}

// a glass tube of a liquid under nitrogen, against a bath
struct GlassTube {
	std::unique_ptr<Simulation> sim;
	CellId cell;
	double kelvin() const {
		double t = 0.0;
		sim->world().temperature(cell, t);
		return t;
	}
	double have(SpeciesId s) const { return sim->world().amount(cell, s).mol(); }
};
GlassTube tube(SpeciesId what, double grams, double starts, double bath_kelvin, double conductance, bool checking, SpeciesId seed = {}) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	const CellId cell = b.add_rigid_cell("tube", 2e-6);
	const CellId bath = b.add_reservoir("bath", bath_kelvin);
	b.add_edge(cell, bath, PHASES_NONE, conductance);
	b.set_amount(cell, what, mol(grams * 1e-3 / kg_per_mol(what))).set_amount(cell, builtin::glass, mol(1.0 / 60.083));
	if (builtin_species().species(what).phase == Phase::Solid) {
		b.set_particles(cell, what, 500); // (grains: the heat their change carries goes a short way)
	}
	b.set_amount(cell, builtin::nitrogen, mol(P_ATMOSPHERE * (2e-6 - grams * 1.3e-6) / (GAS_CONSTANT * starts)));
	if (seed.index >= 0) {
		b.set_amount(cell, seed, mol(0.02 * grams * 1e-3 / kg_per_mol(seed)));
	}
	b.set_temperature(cell, starts);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	GlassTube out;
	out.sim = std::make_unique<Simulation>(std::move(*world), shipped());
	out.sim->set_checking(checking);
	out.cell = cell;
	return out;
}

struct Melts {
	const char *freezing;
	SpeciesId liquid, solid;
	double kelvin, joule; // at one atmosphere, as measured
};
const std::vector<Melts> &melts() {
	static const std::vector<Melts> rows{
		{ "cyclohexane_freezing", builtin::cyclohexane, builtin::solid_cyclohexane, 279.82, 2676.9 }, // Ruehrwein and Huffman 1943
		{ "dodecane_freezing", builtin::dodecane, builtin::solid_dodecane, 263.59, 36836.0 }, // Finke et al. 1954
		{ "acetone_freezing", builtin::acetone, builtin::solid_acetone, 176.62, 5715.0 }, // Kelley 1929
		{ "ethanol_freezing", builtin::ethanol, builtin::solid_ethanol, 159.00, 4931.0 }, // Haida et al. 1977
		{ "mercury_freezing", builtin::mercury, builtin::solid_mercury, 234.32, 2295.3 }, // Busey and Giauque 1953
	};
	return rows;
}

} // namespace

TEST_CASE("measured: each liquid's solid melts where it was measured to, with the heat it was measured to take (Stage 532)") {
	const SpeciesTable &table = builtin_species();
	for (const Melts &row : melts()) {
		INFO(std::string(row.freezing));
		const double at = melting_point(named(row.freezing), row.liquid, row.kelvin - 40.0, row.kelvin + 40.0);
		const SpeciesDef &l = table.species(row.liquid), &s = table.species(row.solid);
		MESSAGE(std::string(row.freezing) << ": " << at << " K, " << (l.hf - s.hf) + (l.cp - s.cp) * (at - T0) << " J/mol");
		CHECK(std::abs(at - row.kelvin) < 0.02);
		CHECK((l.hf - s.hf) + (l.cp - s.cp) * (at - T0) == doctest::Approx(row.joule).epsilon(1e-3));
		CHECK(s.phase == Phase::Solid);
		CHECK(s.molar_volume < l.molar_volume); // (each of them sinks in its own melt, as ice alone does not)
	}
}

TEST_CASE("measured: each molten metal's solid melts at its fixed point (ITS-90), with the heat NIST-JANAF gives it; the liquid is lighter than its solid (Stage 582)") {
	const SpeciesTable &table = builtin_species();
	const Melts rows[] = {
		{ "molten_lead_freezing", builtin::molten_lead, builtin::lead, 600.612, 4774.0 },
		{ "molten_zinc_freezing", builtin::molten_zinc, builtin::zinc, 692.677, 7322.0 },
		{ "molten_aluminium_freezing", builtin::molten_aluminium, builtin::aluminium, 933.473, 10711.0 },
	};
	for (const Melts &row : rows) {
		INFO(std::string(row.freezing));
		const double at = melting_point(named(row.freezing), row.liquid, row.kelvin - 40.0, row.kelvin + 40.0);
		const SpeciesDef &l = table.species(row.liquid), &s = table.species(row.solid);
		MESSAGE(std::string(row.freezing) << ": " << at << " K, " << (l.hf - s.hf) + (l.cp - s.cp) * (at - T0) << " J/mol");
		CHECK(std::abs(at - row.kelvin) < 0.02);
		CHECK((l.hf - s.hf) + (l.cp - s.cp) * (at - T0) == doctest::Approx(row.joule).epsilon(1e-3));
		CHECK(l.phase == Phase::Liquid);
		CHECK(s.molar_volume < molar_volume_at(table, l, row.kelvin));
	}
}

TEST_CASE("phases: a liquid cooled past its freezing point supercools as it was measured to, freezes at its freezing point, and melts there (Stage 532)") {
	const struct {
		const char *freezing;
		SpeciesId liquid, solid;
		double melts, supercools, bath;
	} rows[] = {
		{ "cyclohexane_freezing", builtin::cyclohexane, builtin::solid_cyclohexane, 279.82, 0.1, 250.0 },
		{ "dodecane_freezing", builtin::dodecane, builtin::solid_dodecane, 263.59, 3.0, 243.0 },
	};
	for (const auto &row : rows) {
		INFO(std::string(row.freezing));
		GlassTube t = tube(row.liquid, 0.3, row.melts + 4.0, row.bath, 0.004, true);
		double first = 0.0;
		for (int s = 0; s < 60 * 1800 && first == 0.0; ++s) {
			t.sim->step();
			first = t.have(row.solid) > 0.0 ? t.kelvin() : 0.0;
		}
		MESSAGE(std::string(row.freezing) << ": first crystal at " << first << " K, " << row.melts - first << " K under");
		REQUIRE(first > 0.0);
		CHECK(std::abs(row.melts - first - row.supercools) < 0.1 * row.supercools + 0.1);
		// seeded a kelvin under its freezing point it warms to it at once, and holds there until it is nearly all solid
		// (unseeded, the glass that supercooled with it may take all the heat it has: cyclohexane's is a tenth of ice's)
		GlassTube seeded = tube(row.liquid, 0.3, row.melts - 1.0, row.bath, 0.004, true, row.solid);
		const double all = seeded.have(row.liquid) + seeded.have(row.solid);
		double least = 1e9, most = 0.0;
		int steps = 0;
		while (seeded.have(row.solid) < 0.9 * all && ++steps < 60 * 3600) {
			seeded.sim->step();
			if (seeded.have(row.solid) > 0.4 * all) {
				least = std::min(least, seeded.kelvin());
				most = std::max(most, seeded.kelvin());
			}
		}
		MESSAGE("held from " << least << " to " << most << " K");
		CHECK(seeded.have(row.solid) >= 0.9 * all);
		CHECK(least > row.melts - 0.15);
		CHECK(most < row.melts + 0.02);
	}
	// solid cyclohexane in a warm bath: at its melting point until none is left
	GlassTube t = tube(builtin::solid_cyclohexane, 0.3, 272.0, 295.0, 0.01, true);
	const double all = t.have(builtin::solid_cyclohexane);
	int steps = 0, held = 0;
	double over = 0.0, half = 0.0;
	while (t.have(builtin::solid_cyclohexane) > 0.1 * all && ++steps < 60 * 3600) {
		t.sim->step();
		const double left = t.have(builtin::solid_cyclohexane) / all;
		if (left < 0.9 && left > 0.2) {
			++held;
			over = std::max(over, t.kelvin() - 279.82);
			half = left > 0.5 ? over : half;
			CHECK(t.kelvin() > 279.82 - 0.05);
		}
	}
	MESSAGE("melting, " << half << " K over its melting point at the half, " << over << " K at its last fifth");
	CHECK(over < 0.5);
	CHECK(held > 10);
	CHECK(t.have(builtin::solid_cyclohexane) <= 0.1 * all);
}

TEST_CASE("phases: ice in dry gas gives its vapour off without melting, to its own vapour pressure and no further (Stage 532)") {
	// IAPWS R14-08 (2011), the sublimation pressure of ice Ih: 259.87 Pa at 263.15 K
	const SpeciesTable &table = builtin_species();
	GlassTube t = tube(builtin::ice, 0.3, 263.15, 263.15, 0.5, true);
	const double before = t.have(builtin::ice);
	for (int s = 0; s < 60 * 600; ++s) {
		t.sim->step();
	}
	const double vapour = t.have(builtin::steam);
	CHECK(t.have(builtin::water) == 0.0);
	CHECK(before - t.have(builtin::ice) == doctest::Approx(vapour).epsilon(1e-9));
	const double gas_m3 = 2e-6 - t.have(builtin::ice) * table.species(builtin::ice).molar_volume;
	const double pressure = vapour * GAS_CONSTANT * t.kelvin() / gas_m3;
	MESSAGE("over ice at " << t.kelvin() << " K: " << pressure << " Pa of vapour");
	CHECK(pressure == doctest::Approx(259.87).epsilon(0.02));
}

TEST_CASE("phases: the family's surface step is the one iodine's listed sublimation has: its vapour pressure's flux into vacuum (Stage 532)") {
	const SpeciesTable &table = builtin_species();
	for (const auto &[id, solid, gas] : { std::tuple{ "iodine_sublimation", builtin::iodine, builtin::iodine_vapour }, std::tuple{ "ice_sublimation", builtin::ice, builtin::steam },
				 std::tuple{ "solid_cyclohexane_sublimation", builtin::solid_cyclohexane, builtin::cyclohexane_vapour } }) {
		INFO(std::string(id));
		const SpeciesDef &s = table.species(solid), &g = table.species(gas);
		const Kinetics &k = named(id).kinetics();
		const double flux = P_STANDARD * std::exp((g.s0 - s.s0) / GAS_CONSTANT) / std::sqrt(2.0 * 3.14159265358979323846 * kg_per_mol(solid) * GAS_CONSTANT * T0);
		CHECK(k.prefactor == doctest::Approx(flux).epsilon(1e-3));
		CHECK(k.activation == doctest::Approx(g.hf - s.hf).epsilon(1e-6));
	}
	// and water's listed barrier is the family's at Wilson and Haymet's undercooling: 22.9 of it there
	const SpeciesDef &w = table.species(builtin::water), &i = table.species(builtin::ice);
	const double at = 273.1525 * (1.0 - 0.0383);
	const double ln_s = -((i.hf - w.hf + (i.cp - w.cp) * (at - T0)) - at * (i.s0 - w.s0 + (i.cp - w.cp) * std::log(at / T0))) / (GAS_CONSTANT * at);
	CHECK(22.9 * ln_s * ln_s == doctest::Approx(named("water_freezing").kinetics().nucleation_barrier).epsilon(0.02));
}

TEST_CASE("phases: films of two liquids that lie apart come each to its own vapour's balance, not to their mean's (Stage 532)") {
	// a tube of frozen cyclohexane's air, its last quanta of melt and of dew: the solve took a step that traded one film for
	// the other by a tenth of a quantum a round for rest, the water's vapour 154 quanta from its balance (P1)
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("tube");
	const std::pair<SpeciesId, int64_t> holds[] = { { builtin::water, 1552 }, { builtin::cyclohexane, 5676 }, { builtin::steam, 3427115 }, { builtin::cyclohexane_vapour, 18743004 },
		{ builtin::nitrogen, 264000000 }, { builtin::oxygen, 70628793 } };
	// (Stage 1042) the steam's balance as it stood before steam was a real gas: its quanta raised by its residual's share
	// in the air, y (2 - y) of pure steam's (its saturation that much higher), so the films stand as near their balance
	const double y = 3427115.0 / (3427115.0 + 18743004.0 + 264000000.0 + 70628793.0); // (its share of the gas)
	const double raised = std::exp(-y * (2.0 - y) * real_gibbs_of(builtin_species().species(builtin::steam), 279.722486666) / (GAS_CONSTANT * 279.722486666));
	for (const auto &[s, n] : holds) {
		b.set_amount(cell, s, Amount{ s == builtin::steam ? static_cast<int64_t>(std::llround(static_cast<double>(n) * raised)) : n });
	}
	b.set_amount(cell, builtin::solid_cyclohexane, mol(0.095)).set_particles(cell, builtin::solid_cyclohexane, 1);
	for (const double kelvin : { 279.722486666, 279.71, 279.65 }) {
		b.set_temperature(cell, kelvin);
		std::string why;
		const auto world = b.build(&why);
		REQUIRE_MESSAGE(world, why);
		std::vector<Reaction> fast;
		for (const Reaction &r : builtin_reactions()) {
			if (r.kinetics().law == Kinetics::Law::Equilibrium) {
				fast.push_back(r);
			}
		}
		const Equilibrium e = equilibrium_open(builtin_species(), fast, world->snapshot_cell(cell));
		REQUIRE_MESSAGE(e.converged, e.why);
		INFO(kelvin << " K: " << e.rounds << " rounds, " << e.quanta[static_cast<size_t>(builtin::water.index)] << " and " << e.quanta[static_cast<size_t>(builtin::cyclohexane.index)]
					<< " quanta of liquid, " << e.affinity << " of RT left");
		CHECK(e.quanta[static_cast<size_t>(builtin::water.index)] > 100.0);
		CHECK(e.affinity < 2e-6); // (a quantum of a film is a thousandth of it, a few of its vapour a millionth)
	}
}
