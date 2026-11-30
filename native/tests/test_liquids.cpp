// Other liquids (GAME_SPEC §8, §10, Stage 108): ethanol, acetone and cyclohexane, their vapours, each liquid's own
// density, viscosity and rows, and how they mix (NRTL fitted to measured vapour-liquid equilibria); held to their
// sources at the sources' own conditions (docs/DATA_SOURCES.md, "Other liquids (Stage 108)"); water as it was.
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/optics.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <utility>
#include <vector>

using namespace chem;

namespace {

const SpeciesTable &table() {
	return builtin_species();
}

Amount mol(double n) {
	return Amount{ static_cast<int64_t>(std::llround(n / MOL_PER_QUANTUM)) };
}

// the liquids of a cell at T with a trace of each vapour over them in nitrogen: what each vapour's partial pressure
// stands at in equilibrium with them (Pa), from the vaporisation's affinity there, A = RT ln(p* / p)
struct Bubble {
	std::vector<double> partial; // Pa, each liquid's, in the order given
	double total = 0.0;
};
Bubble bubble(const std::vector<std::pair<SpeciesId, double>> &liquids, const std::vector<SpeciesId> &vapours, double kelvin) {
	World::Builder b(table());
	const CellId cell = b.add_cell("flask");
	for (const auto &[s, mol_] : liquids) {
		b.set_amount(cell, s, mol(mol_));
	}
	for (const SpeciesId v : vapours) {
		b.set_amount(cell, v, mol(1e-4));
	}
	b.set_amount(cell, builtin::nitrogen, mol(1.0));
	b.set_temperature(cell, kelvin);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	const CellState &state = world->snapshot_cell(cell);
	double gas = 1.0 + 1e-4 * static_cast<double>(vapours.size());
	Bubble out;
	for (size_t i = 0; i < liquids.size(); ++i) {
		const Term terms[] = { { liquids[i].first, -1 }, { vapours[i], 1 } };
		bool defined = false;
		const double a = affinity(table(), state, terms, kelvin, defined);
		REQUIRE(defined);
		const double p = 1e-4 / gas * P_ATMOSPHERE * std::exp(a / (GAS_CONSTANT * kelvin));
		out.partial.push_back(p);
		out.total += p;
	}
	return out;
}

double antoine(double a, double b, double c, double kelvin) {
	return 1e5 * std::pow(10.0, a - b / (kelvin + c));
}

// a liquid's own boiling point at 1 atm, K: where its vapour pressure is the room's
double boils(SpeciesId liquid, SpeciesId vapour) {
	double lo = 250.0, hi = 450.0;
	for (int i = 0; i < 60; ++i) {
		const double mid = 0.5 * (lo + hi);
		(bubble({ { liquid, 1.0 } }, { vapour }, mid).total < P_ATMOSPHERE ? lo : hi) = mid;
	}
	return 0.5 * (lo + hi);
}

// a binary's measured point (T K, x of the first, y of the first) against the model at its pressure: the model's total
// vapour pressure there over the measured pressure, and its y
struct Measured {
	double kelvin, x, y;
};
void holds(SpeciesId a, SpeciesId va, SpeciesId b, SpeciesId vb, double pressure, std::initializer_list<Measured> points, double p_within, double y_within) {
	for (const Measured &m : points) {
		const Bubble at = bubble({ { a, m.x }, { b, 1.0 - m.x } }, { va, vb }, m.kelvin);
		const double y = at.partial[0] / at.total;
		MESSAGE("x " << m.x << " at " << m.kelvin << " K: P " << at.total / 1000.0 << " kPa (measured " << pressure / 1000.0 << "), y " << y << " (measured " << m.y << ")");
		CHECK(at.total == doctest::Approx(pressure).epsilon(p_within));
		CHECK(y == doctest::Approx(m.y).epsilon(y_within / std::max(m.y, 1e-9)));
	}
}

} // namespace

TEST_CASE("measured: ethanol's, acetone's and cyclohexane's vapour pressures are NIST's Antoine fits within 0.5 %, and they boil within 0.1 K of the measured (Stage 108)") {
	struct Liquid {
		SpeciesId liquid, vapour;
		double a, b, c, low, high, boiling;
	};
	// NIST WebBook's Antoine rows (Kretschmer and Wiebe 1949; Ambrose, Sprake and Townsend 1974; Willingham et al.
	// 1945), each over its own range to the boiling point; the boiling points NIST's averages
	const Liquid liquids[] = {
		{ builtin::ethanol, builtin::ethanol_vapour, 5.37229, 1670.409, -40.191, 273.15, 351.7, 351.45 },
		{ builtin::acetone, builtin::acetone_vapour, 4.42448, 1312.253, -32.445, 259.16, 330.0, 329.42 },
		{ builtin::cyclohexane, builtin::cyclohexane_vapour, 3.96988, 1203.526, -50.287, 293.06, 354.73, 353.89 },
	};
	for (const Liquid &l : liquids) {
		double worst = 0.0;
		for (int i = 0; i <= 20; ++i) {
			const double t = l.low + (l.high - l.low) * i / 20.0;
			const double model = bubble({ { l.liquid, 1.0 } }, { l.vapour }, t).total, measured = antoine(l.a, l.b, l.c, t);
			worst = std::max(worst, std::fabs(model / measured - 1.0));
		}
		const double bp = boils(l.liquid, l.vapour);
		MESSAGE(table().species(l.liquid).id << ": worst " << 100.0 * worst << " %, boils at " << bp << " K (measured " << l.boiling << ")");
		CHECK(worst < 0.005);
		CHECK(bp == doctest::Approx(l.boiling).epsilon(0.1 / l.boiling));
	}
}

TEST_CASE("measured: each liquid's density, viscosity and conductivity are its reference correlation's at its source's points (Stage 108)") {
	struct Point {
		SpeciesId liquid;
		double kelvin, density, viscosity, conductivity; // kg/m^3, mPa s, W/m K; 0: none here
	};
	// ethanol: Schroeder et al. 2014 by Sotiriadou et al. 2023's REFPROP values; Sotiriadou et al. 2023's Table 7;
	// Assael et al. 2013's 0.1 MPa line. acetone: Lemmon and Span 2006, Sotiriadou et al. 2025's REFPROP values and
	// their Tables 10 and 11. cyclohexane: NIST WebBook's isobar (Zhou et al. 2014; Tariq et al. 2014; Koutian et al.
	// 2017)
	const Point points[] = {
		{ builtin::ethanol, 280.0, 800.61, 1.570, 0.17147 },
		{ builtin::ethanol, 300.0, 783.54, 1.051, 0.16638 },
		{ builtin::ethanol, 320.0, 766.01, 0.7287, 0.16129 },
		{ builtin::ethanol, 340.0, 747.63, 0.5202, 0.15620 },
		{ builtin::acetone, 300.0, 782.63, 0.30440, 0.15649 },
		{ builtin::cyclohexane, 293.15, 778.68, 0.97251, 0.0 },
		{ builtin::cyclohexane, 323.15, 750.02, 0.60689, 0.0 },
		{ builtin::cyclohexane, 300.0, 0.0, 0.0, 0.11761 },
		{ builtin::cyclohexane, 340.0, 0.0, 0.0, 0.10783 },
	};
	for (const Point &p : points) {
		const SpeciesDef &def = table().species(p.liquid);
		const double grams = static_cast<double>(table().molar_mass_ug(p.liquid)) * 1e-6;
		if (p.density > 0.0) {
			const double rho = grams * 1e-3 / molar_volume_at(table(), def, p.kelvin);
			CHECK(rho == doctest::Approx(p.density).epsilon(0.0005)); // (the EOS's 0.2 %, the fit's 0.002 %)
		}
		if (p.viscosity > 0.0) {
			CHECK(1000.0 * liquid_viscosity(table(), def.liquid, p.kelvin) == doctest::Approx(p.viscosity).epsilon(0.025));
		}
		if (p.conductivity > 0.0) {
			CHECK(liquid_at(table(), def.liquid, p.kelvin).k == doctest::Approx(p.conductivity).epsilon(0.03));
		}
	}
}

TEST_CASE("measured: the liquids' vapours diffuse in air as Tang et al. 2015 evaluate them (Stage 108)") {
	CHECK(gas_diffusion(table(), builtin::ethanol_vapour, 298.15) == doctest::Approx(0.129e-4).epsilon(0.005));
	CHECK(gas_diffusion(table(), builtin::acetone_vapour, 298.15) == doctest::Approx(0.107e-4).epsilon(0.005));
	CHECK(gas_diffusion(table(), builtin::cyclohexane_vapour, 298.15) == doctest::Approx(0.083e-4).epsilon(0.005));
	// acetone's and cyclohexane's T^1.75 (Nagata and Hasegawa 1970, in N2): 0.140 and 0.124 cm2/s at 343.1 and 363.2 K
	CHECK(gas_diffusion(table(), builtin::acetone_vapour, 343.1) == doctest::Approx(0.140e-4).epsilon(0.06));
	CHECK(gas_diffusion(table(), builtin::cyclohexane_vapour, 363.2) == doctest::Approx(0.124e-4).epsilon(0.06));
}

TEST_CASE("measured: ethanol and water boil as Kamihama et al. 2012 measured at 101.3 kPa, their azeotrope where Lai et al. 2014 found it (Stage 108)") {
	holds(builtin::ethanol, builtin::ethanol_vapour, builtin::water, builtin::steam, 101300.0,
			{ { 360.5, 0.079, 0.418 }, { 355.38, 0.244, 0.567 }, { 352.96, 0.488, 0.652 }, { 351.64, 0.711, 0.760 }, { 351.27, 0.869, 0.873 }, { 351.29, 0.940, 0.937 } }, 0.012, 0.01);
	// the azeotrope: 351.32 K at x 0.891 (Lai et al. 2014): its vapour as its liquid, at the room's pressure
	const Bubble az = bubble({ { builtin::ethanol, 0.891 }, { builtin::water, 0.109 } }, { builtin::ethanol_vapour, builtin::steam }, 351.32);
	MESSAGE("at the azeotrope: P " << az.total << " Pa, y " << az.partial[0] / az.total);
	CHECK(az.total == doctest::Approx(101300.0).epsilon(0.005));
	CHECK(az.partial[0] / az.total == doctest::Approx(0.891).epsilon(0.005));
}

TEST_CASE("measured: acetone boils with water, with ethanol and with cyclohexane as measured (Stage 108)") {
	// Reinders and de Minjer 1947 at 101.33 kPa (to x 0.736; the weakest set, its fit's worst point 1.9 K off where the
	// dilute acetone's vapour pressure rises 3 % a kelvin: within 6 % and 0.04)
	holds(builtin::acetone, builtin::acetone_vapour, builtin::water, builtin::steam, 101330.0, { { 355.25, 0.033, 0.479 }, { 340.75, 0.117, 0.738 }, { 334.15, 0.42, 0.839 } }, 0.06, 0.04);
	// Ku and Tu 2005 at 101.32 kPa
	holds(builtin::acetone, builtin::acetone_vapour, builtin::ethanol, builtin::ethanol_vapour, 101320.0, { { 344.53, 0.132, 0.325 }, { 336.24, 0.433, 0.651 }, { 331.2, 0.796, 0.867 } }, 0.02,
			0.015);
	// Mejia et al. 2008 at 94 kPa, and its azeotrope near x 0.74 at 324.28 K
	holds(builtin::acetone, builtin::acetone_vapour, builtin::cyclohexane, builtin::cyclohexane_vapour, 94000.0,
			{ { 334.38, 0.099, 0.474 }, { 325.39, 0.453, 0.678 }, { 324.28, 0.714, 0.741 }, { 325.36, 0.935, 0.887 } }, 0.015, 0.01);
}

TEST_CASE("measured: ethanol and cyclohexane boil as Zhao et al. 2006 measured at 101.3 kPa, their azeotrope where Li et al. 2018 found it (Stage 108)") {
	// an alcohol in an alkane, its gamma held at every temperature: within 5 % and 0.05 (GAME_SPEC §10, Open)
	holds(builtin::ethanol, builtin::ethanol_vapour, builtin::cyclohexane, builtin::cyclohexane_vapour, 101325.0,
			{ { 338.37, 0.202, 0.402 }, { 338.25, 0.56, 0.451 }, { 339.06, 0.788, 0.486 }, { 344.26, 0.933, 0.703 } }, 0.05, 0.05);
	const Bubble az = bubble({ { builtin::ethanol, 0.4345 }, { builtin::cyclohexane, 0.5655 } }, { builtin::ethanol_vapour, builtin::cyclohexane_vapour }, 337.65);
	CHECK(az.total == doctest::Approx(101300.0).epsilon(0.01));
	CHECK(az.partial[0] / az.total == doctest::Approx(0.4482).epsilon(0.05));
}

TEST_CASE("measured: water and cyclohexane, which do not mix, boil together at 342.55 K, each at its own vapour pressure (Stage 108)") {
	// Verhoeye 1968 and Li 2017: the heteroazeotrope at 101.3 kPa, 342.55 K, its vapour y 0.701 of cyclohexane
	const double water = bubble({ { builtin::water, 1.0 } }, { builtin::steam }, 342.55).total;
	const double cyclohexane = bubble({ { builtin::cyclohexane, 1.0 } }, { builtin::cyclohexane_vapour }, 342.55).total;
	MESSAGE("at 342.55 K: water " << water << " Pa, cyclohexane " << cyclohexane << " Pa");
	CHECK(water + cyclohexane == doctest::Approx(101325.0).epsilon(0.01));
	CHECK(cyclohexane / (water + cyclohexane) == doctest::Approx(0.701).epsilon(0.01));
}

TEST_CASE("liquids: water's density, expansion, viscosity and rows are as they were before Stage 108, to the bit (Stage 108)") {
	const SpeciesDef &w = table().species(builtin::water);
	CHECK(w.liquid == 0);
	for (const double t : { 273.15, 298.15, 333.15, 373.15, 420.0 }) {
		double s1 = 0.0, c1 = 0.0, s2 = 0.0, c2 = 0.0;
		CHECK(liquid_density_at(table(), 0, t, &s1, &c1) == solvent_density(table(), t, &s2, &c2));
		CHECK(s1 == s2);
		CHECK(c1 == c2);
		CHECK(expansion(table(), 0, t) == expansion(table(), t));
		CHECK(liquid_viscosity(table(), 0, t) == solvent_viscosity(table(), t));
		CHECK(liquid_at(table(), 0, t).k == solvent_at(table(), t).k);
		// a cell of water alone: its own liquid's are water's
		CellState cell;
		cell.amount.assign(static_cast<size_t>(table().species_count()), 0);
		cell.amount[static_cast<size_t>(builtin::water.index)] = mol(1.0).quanta;
		CHECK(cell_liquid_viscosity(table(), cell, t) == solvent_viscosity(table(), t));
		CHECK(cell_liquid_at(table(), cell, t).nu == solvent_at(table(), t).nu);
		CHECK(cell_liquid_volume(table(), cell, t, true) == static_cast<double>(cell.amount[static_cast<size_t>(builtin::water.index)]) * MOL_PER_QUANTUM * w.molar_volume * expansion(table(), t));
	}
	// each other liquid grows by its own, not by water's
	CHECK(table().species(builtin::ethanol).liquid > 0);
	CHECK(expansion(table(), table().species(builtin::ethanol).liquid, 343.15) > 1.05 * expansion(table(), 343.15) - 0.05);
}

TEST_CASE("invariants: L1 holds over every mixture of the liquids, and fires on a gamma left out (Stage 108)") {
	for (const double x : { 0.05, 0.3, 0.5, 0.8, 0.97 }) {
		for (const auto &[a, b] : { std::pair{ builtin::ethanol, builtin::water }, std::pair{ builtin::acetone, builtin::ethanol }, std::pair{ builtin::ethanol, builtin::cyclohexane } }) {
			CellState cell;
			cell.amount.assign(static_cast<size_t>(table().species_count()), 0);
			cell.amount[static_cast<size_t>(a.index)] = mol(x).quanta;
			cell.amount[static_cast<size_t>(b.index)] = mol(1.0 - x).quanta;
			CHECK(check_L1(table(), cell, [&](SpeciesId s) { return activity(table(), cell, s); }).empty());
			// its gamma left out: the ideal mixture's x
			const auto ideal = [&](SpeciesId s) { return static_cast<double>(cell.amount[static_cast<size_t>(s.index)]) / static_cast<double>(cell.amount[static_cast<size_t>(a.index)] + cell.amount[static_cast<size_t>(b.index)]); };
			CHECK(!check_L1(table(), cell, ideal).empty());
		}
	}
	// three liquids at once
	CellState three;
	three.amount.assign(static_cast<size_t>(table().species_count()), 0);
	three.amount[static_cast<size_t>(builtin::ethanol.index)] = mol(0.3).quanta;
	three.amount[static_cast<size_t>(builtin::acetone.index)] = mol(0.3).quanta;
	three.amount[static_cast<size_t>(builtin::water.index)] = mol(0.4).quanta;
	CHECK(check_L1(table(), three, [&](SpeciesId s) { return activity(table(), three, s); }).empty());
	// water and cyclohexane separate: until layers of liquids, they mix ideally (no gamma)
	CellState split;
	split.amount.assign(static_cast<size_t>(table().species_count()), 0);
	split.amount[static_cast<size_t>(builtin::water.index)] = mol(0.5).quanta;
	split.amount[static_cast<size_t>(builtin::cyclohexane.index)] = mol(0.5).quanta;
	CHECK(activity(table(), split, builtin::cyclohexane) == doctest::Approx(0.5).epsilon(1e-9));
}

TEST_CASE("invariants: L2, the liquids' gammas are one excess Gibbs energy's; fires on Margules' two unequal constants (Stage 108)") {
	const double step = 1e-4;
	for (const double x : { 0.1, 0.4, 0.7, 0.9 }) {
		std::vector<double> before, after;
		for (const double at : { x - 0.5 * step, x + 0.5 * step }) {
			CellState cell;
			cell.amount.assign(static_cast<size_t>(table().species_count()), 0);
			cell.amount[static_cast<size_t>(builtin::ethanol.index)] = mol(at).quanta;
			cell.amount[static_cast<size_t>(builtin::water.index)] = mol(1.0 - at).quanta;
			std::vector<double> &g = at < x ? before : after;
			const double n = static_cast<double>(cell.amount[static_cast<size_t>(builtin::ethanol.index)] + cell.amount[static_cast<size_t>(builtin::water.index)]);
			g.push_back(std::log(activity(table(), cell, builtin::ethanol) * n / static_cast<double>(cell.amount[static_cast<size_t>(builtin::ethanol.index)])));
			g.push_back(std::log(activity(table(), cell, builtin::water) * n / static_cast<double>(cell.amount[static_cast<size_t>(builtin::water.index)])));
		}
		const std::vector<double> mid{ x, 1.0 - x };
		CHECK(check_L2(mid, before, after, step).empty());
		// ln gamma_1 = A x2^2, ln gamma_2 = B x1^2 with A != B: no one G^E gives both
		const auto margules = [](double x1, double a, double b) { return std::vector<double>{ a * (1.0 - x1) * (1.0 - x1), b * x1 * x1 }; };
		CHECK(!check_L2(mid, margules(x - 0.5 * step, 1.2, 0.4), margules(x + 0.5 * step, 1.2, 0.4), step).empty());
	}
}

TEST_CASE("measured: each liquid's index is its measured dispersion, n_D the CRC Handbook's at 20 C (Stage 108)") {
	// Kedenburg et al. 2012 (ethanol), Chang et al. 2024 (acetone), Kozma, Krok and Riedle 2005 (cyclohexane), each read at
	// 589 nm against the CRC Handbook's n_D at 20 C (1.3611, 1.3588, 1.42662), within their sources' 20 to 22 C
	const std::pair<SpeciesId, double> liquids[] = { { builtin::ethanol, 1.3611 }, { builtin::acetone, 1.3588 }, { builtin::cyclohexane, 1.42662 } };
	for (const auto &[s, n_d] : liquids) {
		const auto &n = optics::refractive_index(s);
		const double at589 = n[589 - 380]; // (1 nm rows from 380)
		MESSAGE(table().species(s).id << ": n(589) " << at589 << " (n_D " << n_d << ")");
		CHECK(at589 == doctest::Approx(n_d).epsilon(0.0015 / n_d));
		CHECK(n[0] > n[400]); // normal dispersion: higher in the violet
	}
}
