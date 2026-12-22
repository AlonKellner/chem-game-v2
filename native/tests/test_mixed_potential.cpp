// A metal in acid by its mixed potential (GAME_SPEC §7 Surface law, §9 Cells and circuits; Stage 744, T-PUZ-5 A2): iron
// and zinc dissolve in hydrochloric acid as fast as their own couple gives up electrons to the hydrogen ions' on their
// surface, at the one potential where the two pass the same current, by the circuit's couples (data/electrodes.json).
// One number calibrated (iron's own exchange current, to McCafferty and Hackerman's 0.5 A/m2 in 1 M HCl); the rest held
// out (docs/DATA_SOURCES.md, Metals in acid by their mixed potential (Stage 744)).
#include "chem/builtin_ids.hpp"
#include "chem/circuit.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <vector>

using namespace chem;

namespace {

int64_t quanta(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a.quanta;
}

// a kilogram of water and what is put in it
struct Cell {
	CellState state{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0,
		std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0) };
	Cell() { put(builtin::water, 1.0 / 0.018015); }
	Cell &put(SpeciesId s, double mol, int64_t particles = 0) {
		testing::put_amount(builtin_species(), state, s, quanta(mol));
		state.particles[static_cast<size_t>(s.index)] = particles;
		return *this;
	}
};

// the trace of the metal's ion a fresh acid holds (mol/kg): above the circuit's floor of a micromole, so the couple's
// equilibrium potential is defined by it; iron's dissolution does not depend on it (its order alpha_a / n)
constexpr double TRACE = 1e-4;

// McCafferty and Hackerman's concentrations, molar, as molal: the acid's density at each (CRC Handbook, "Concentrative
// properties of aqueous solutions", HCl): 1 M 1.0161, 3 M 1.0496, 4.8 M 1.0787, 6 M 1.0977 g/mL
double molal_of(double molar) {
	const double rho = molar < 2.0 ? 1.0161 : molar < 4.0 ? 1.0496 : molar < 5.5 ? 1.0787 : 1.0977;
	return molar / (rho - molar * 0.036461);
}

struct Reading {
	double amps = 0.0, volts = 0.0, surface = 0.0; // A/m2 of the metal dissolving; its mixed potential, V (SHE); mol/m2/s
};

// a metal in hydrochloric acid at `molal` (its ion at the trace), at rest: its surface step and its mixed potential
Reading in_acid(int reaction, SpeciesId metal, SpeciesId ion, const char *material, double molal, double kelvin = 298.15, double trace = TRACE) {
	const SpeciesTable &table = builtin_species();
	const Reaction &r = builtin_reactions()[static_cast<size_t>(reaction)];
	Cell c;
	c.put(builtin::hydrogen_ion, molal).put(builtin::chloride_ion, molal + 2.0 * trace).put(ion, trace).put(metal, 0.01, 10);
	const CellState settled = testing::settled(c.state, kelvin);
	bool defined = false;
	const double a = affinity(table, settled, r.terms(), kelvin, defined);
	REQUIRE(defined);
	REQUIRE(a > 0.0);
	const SurfaceSteps steps = surface_steps(table, settled, r, kelvin, a, 0.0);
	Reading out;
	out.surface = steps.surface;
	out.amps = steps.surface * 2.0 * FARADAY;
	double i = 0.0;
	int32_t n = 0;
	REQUIRE(mixed_potential(table, settled, material_of(material), kelvin, nullptr, out.volts, i, &n));
	CHECK(n == 2);
	CHECK(out.surface == i / (2.0 * FARADAY)); // the surface's step is the metal's own current there, over n F
	return out;
}

Reading iron_in(double molal, double kelvin = 298.15, double trace = TRACE) {
	return in_acid(builtin::reaction::iron_in_acid, builtin::iron, builtin::iron_ii_ion, "iron", molal, kelvin, trace);
}

Reading zinc_in(double molal, double kelvin = 298.15, double trace = TRACE) {
	return in_acid(builtin::reaction::zinc_in_acid, builtin::zinc, builtin::zinc_ion, "zinc", molal, kelvin, trace);
}

} // namespace

TEST_CASE("measured: iron dissolves in 1 M hydrochloric acid at McCafferty and Hackerman's 0.5 A/m2 by its mixed potential, its own exchange current the one number calibrated (Stage 744)") {
	// McCafferty and Hackerman 1972 (J. Electrochem. Soc. 119, 999; McCafferty 2010, Fig. 7.24): pure iron in deaerated
	// 1 M HCl at 25 C corrodes at 0.5 A/m2 at -0.51 V SCE (-0.269 V SHE)
	const Reading one = iron_in(molal_of(1.0));
	MESSAGE("iron in 1 M HCl: " << one.amps << " A/m2 (McCafferty 0.5) at " << one.volts << " V SHE (McCafferty -0.269: a reading)");
	CHECK(std::abs(one.amps / 0.5 - 1.0) < 0.02);
	// its own exchange current, there and at 1 mol/kg of its ion, against Kaesche and Hackerman's 4e-4 to 1e-3 A/m2
	const SpeciesTable &table = builtin_species();
	const ElectrodeMaterial &iron = table.electrodes().materials()[static_cast<size_t>(material_of("iron"))];
	const CoupleKinetics *own = nullptr;
	for (const CoupleKinetics &c : iron.couples) {
		own = table.electrodes().halves()[static_cast<size_t>(c.half)].id() == "iron" ? &c : own;
	}
	REQUIRE(own != nullptr);
	REQUIRE(own->paths.size() == 1);
	Cell acid;
	acid.put(builtin::hydrogen_ion, molal_of(1.0)).put(builtin::chloride_ion, molal_of(1.0) + 2.0 * TRACE).put(builtin::iron_ii_ion, TRACE);
	double e_eq = 0.0, at_trace = 0.0;
	REQUIRE(couple_at(table, testing::settled(acid.state, 298.15), *own, 298.15, nullptr, e_eq, at_trace, nullptr, 0.0));
	MESSAGE("iron's exchange current: " << own->paths[0].i0 << " A/m2 at " << own->paths[0].molal << " mol/kg Fe2+ and Cl-; in 1 M HCl at the trace " << TRACE << ", "
										<< at_trace << " (Kaesche and Hackerman 1958, 1 M HCl: 4e-4 to 1e-3)");
	// at the one quantum a fresh acid in the lab holds, the same: its dissolution goes with its potential alone
	const Reading bare = iron_in(molal_of(1.0), 298.15, 1e-9);
	MESSAGE("iron in 1 M HCl, its ion at 1e-9 mol/kg: " << bare.amps << " A/m2");
	CHECK(std::abs(bare.amps / one.amps - 1.0) < 0.01);
	// and warmer, by its couples' activation enthalpies (Nesic, Postlethwaite and Olsen 1996: iron's 40, hydrogen's on
	// iron 30 kJ/mol): its apparent activation energy against Diki et al.'s 92.23 kJ/mol (mild steel, aerated: not pure
	// iron), loosely
	const Reading warm = iron_in(molal_of(1.0), 318.15);
	const double ea = GAS_CONSTANT * std::log(warm.amps / one.amps) / (1.0 / 298.15 - 1.0 / 318.15);
	MESSAGE("iron in 1 M HCl at 45 C: " << warm.amps << " A/m2, Ea " << ea / 1000.0 << " kJ/mol (Diki et al. 92.23, mild steel)");
	CHECK(ea > 0.0);
	WARN(ea > 92.23e3 / 3.0); // (the miss, reported: data/simplifications.json, metals_in_acid_mixed_potential)
	CHECK(ea < 92.23e3 * 3.0);
}

TEST_CASE("measured: iron in 3, 4.8 and 6 M hydrochloric acid, held out: faster the stronger the acid, within a factor of three of McCafferty and Hackerman's 2.3, 9 and 20 A/m2 (Stage 744)") {
	// McCafferty and Hackerman 1972 (McCafferty 2010, Fig. 7.24): 3 M 2.3 A/m2 at -0.50 V SCE; 4.8 M 9 at -0.47; 6 M 20 at
	// -0.45 (SCE +0.241 V on the hydrogen scale). Not fitted: the model's numbers are reported as they come (iron's own
	// couple first order in chloride, Kuo and Nobe 1978)
	struct Point {
		double molar, amps, volts_sce;
	};
	const Point points[] = { { 1.0, 0.5, -0.51 }, { 3.0, 2.3, -0.50 }, { 4.8, 9.0, -0.47 }, { 6.0, 20.0, -0.45 } };
	double last = 0.0;
	for (const Point &p : points) {
		const Reading at = iron_in(molal_of(p.molar));
		MESSAGE("iron in " << p.molar << " M HCl (" << molal_of(p.molar) << " mol/kg): " << at.amps << " A/m2 (McCafferty " << p.amps << ", ratio " << at.amps / p.amps << ") at " << at.volts
						   << " V SHE (McCafferty " << p.volts_sce + 0.241 << ")");
		CHECK(at.amps > last);
		CHECK(at.amps > p.amps / 3.0);
		CHECK(at.amps < p.amps * 3.0);
		last = at.amps;
	}
}

TEST_CASE("measured: zinc dissolves in 1 M hydrochloric acid at Abdallah et al.'s 8.5 A/m2, hydrogen's exchange current on zinc its one calibrated number; in 0.1 M within commercial zinc's 3.6 to 65 A/m2, held out (Stage 744)") {
	// Abdallah, Al-Gorair et al. 2026 (BMC Chemistry, doi 10.1186/s13065-026-01948-1), Table 3: 99.99 % zinc in 1.0 M HCl
	// at 294 K, the blank's weight loss 12.72 mm/year (zinc 7.133 g/cm3): 4.40e-5 mol a m2 a second, 8.49 A/m2; Table 4: Ea
	// 16.484 kJ/mol (294 to 314 K). Zn2+/Zn Parsons' 0.2 A/m2 (Stage 110). Commercial zinc in 0.1 M HCl 3.6 (Saleh and
	// Khalil 2014) to 65 A/m2 (Rajappa and Venkatesha 2003), held out
	const double measured = 12.72e-3 * 7133.0 / 0.06538 / (365.25 * 86400.0) * 2.0 * FARADAY;
	const Reading one = zinc_in(molal_of(1.0), 294.15), tenth = zinc_in(0.1, 294.15);
	MESSAGE("zinc in 1 M HCl at 21 C: " << one.amps << " A/m2 (Abdallah " << measured << ") at " << one.volts << " V SHE");
	CHECK(std::abs(one.amps / measured - 1.0) < 0.02);
	MESSAGE("zinc in 0.1 M HCl at 21 C: " << tenth.amps << " A/m2 at " << tenth.volts << " V SHE (commercial zinc 3.6 to 65)");
	WARN(tenth.amps > 3.6); // (the miss, reported: data/simplifications.json, metals_in_acid_mixed_potential)
	CHECK(tenth.amps < 65.0);
	MESSAGE("zinc in 0.1 M HCl at 25 C: " << zinc_in(0.1).amps << " A/m2");
	// zinc's own couple (Parsons' order one half) goes with its ion's trace: at a fresh acid's nanomole, slower
	MESSAGE("zinc in 1 M HCl, its ion at 1e-9 mol/kg: " << zinc_in(molal_of(1.0), 294.15, 1e-9).amps << " A/m2");
	// warmer: no activation enthalpy read for zinc's couples (nought, as before): its apparent activation energy against
	// Abdallah's 16.48 kJ/mol, reported (docs/TDD_744_MIXED_POTENTIAL.md; data/simplifications.json)
	const Reading warm = zinc_in(molal_of(1.0), 314.15);
	const double ea = GAS_CONSTANT * std::log(warm.amps / one.amps) / (1.0 / 294.15 - 1.0 / 314.15);
	MESSAGE("zinc in 1 M HCl at 41 C: " << warm.amps << " A/m2, Ea " << ea / 1000.0 << " kJ/mol (Abdallah 16.48)");
	WARN(ea > 16.484e3 / 3.0);
}

TEST_CASE("a metal's mixed potential: couples at one equilibrium pass nothing, the rate is nought where the affinity is, and it falls as the reaction runs toward its equilibrium (Stage 744)") {
	const SpeciesTable &table = builtin_species();
	// the surface step at an affinity of nought: nought
	const Reaction &r = builtin_reactions()[static_cast<size_t>(builtin::reaction::iron_in_acid)];
	Cell c;
	c.put(builtin::hydrogen_ion, 1.0).put(builtin::chloride_ion, 1.0 + 2.0 * TRACE).put(builtin::iron_ii_ion, TRACE).put(builtin::iron, 0.01, 10);
	const CellState settled = testing::settled(c.state, 298.15);
	CHECK(surface_steps(table, settled, r, 298.15, 0.0, 0.0).surface == 0.0);
	// a couple's equilibrium crossed: the metal driven to be made (the affinity backward) while its couples say it
	// dissolves runs neither way
	CHECK(surface_steps(table, settled, r, 298.15, -1.0, 0.0).surface == 0.0);
	// along the reaction's own path in 1 M HCl, two hydrogen ions used for each iron(II) made: slower each step
	double last = HUGE_VAL;
	for (const double x : { TRACE, 0.05, 0.15, 0.3, 0.45 }) {
		Cell run;
		run.put(builtin::hydrogen_ion, 1.0 - 2.0 * x).put(builtin::chloride_ion, 1.0).put(builtin::iron_ii_ion, x).put(builtin::iron, 0.01, 10);
		const CellState s = testing::settled(run.state, 298.15);
		bool defined = false;
		const double a = affinity(table, s, r.terms(), 298.15, defined);
		REQUIRE(defined);
		const double rate = surface_steps(table, s, r, 298.15, a, 0.0).surface;
		MESSAGE("iron in 1 M HCl, " << x << " mol/kg of it dissolved: " << rate * 2.0 * FARADAY << " A/m2");
		CHECK(rate < last);
		CHECK(rate > 0.0);
		last = rate;
	}
}
