// Other liquids (GAME_SPEC §8, §10, Stage 108): ethanol, acetone and cyclohexane, their vapours, each liquid's own
// density, viscosity and rows, and how they mix (NRTL fitted to measured vapour-liquid equilibria); held to their
// sources at the sources' own conditions (docs/DATA_SOURCES.md, "Other liquids (Stage 108)"); water as it was.
#include "chem/builtin_ids.hpp"
#include "chem/conduit.hpp"
#include "chem/invariants.hpp"
#include "chem/optics.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <thread>
#include <string_view>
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
	// water and cyclohexane separate (Stage 99: two liquids, each at its own liquid's activity; until then they mixed
	// ideally, cyclohexane at 0.5 here)
	CellState split;
	split.amount.assign(static_cast<size_t>(table().species_count()), 0);
	split.amount[static_cast<size_t>(builtin::water.index)] = mol(0.5).quanta;
	split.amount[static_cast<size_t>(builtin::cyclohexane.index)] = mol(0.5).quanta;
	CHECK(activity(table(), split, builtin::cyclohexane) == doctest::Approx(1.0 - 3.7e-4).epsilon(1e-5));
	CHECK(check_L1(table(), split, [&](SpeciesId s) { return activity(table(), split, s); }).empty());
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

// ---- Stage 99 (GAME_SPEC §10, Each liquid's own, the rest; docs/DATA_SOURCES.md, "Mercury, a liquid of its own",
// "Dodecane", "Each liquid's compressibility and surface tension")

namespace {

// where a liquid's vapour pressure is the room's, K, between two temperatures
double boils_between(SpeciesId liquid, SpeciesId vapour, double lo, double hi) {
	for (int i = 0; i < 60; ++i) {
		const double mid = 0.5 * (lo + hi);
		(bubble({ { liquid, 1.0 } }, { vapour }, mid).total < P_ATMOSPHERE ? lo : hi) = mid;
	}
	return 0.5 * (lo + hi);
}

double density_of(SpeciesId liquid, double kelvin) {
	return static_cast<double>(table().molar_mass_ug(liquid)) * 1e-9 / molar_volume_at(table(), table().species(liquid), kelvin);
}

} // namespace

TEST_CASE("measured: mercury's density is Holman and ten Seldam's from -20 to 300 C, its viscosity Assael's, its conduction Ho, Powell and Liley's (Stage 99)") {
	// Holman and ten Seldam 1994: Eq. 9 (0 C), Eq. 7 (Cook's, 20 C), Table 7 (25 and 50 C), kg/m^3
	CHECK(density_of(builtin::mercury, 273.15) == doctest::Approx(13595.08).scale(0.0).epsilon(2e-6));
	CHECK(density_of(builtin::mercury, 293.15) == doctest::Approx(13545.854).scale(0.0).epsilon(1e-6));
	CHECK(density_of(builtin::mercury, 298.15) == doctest::Approx(13533.59).scale(0.0).epsilon(2e-6));
	CHECK(density_of(builtin::mercury, 323.15) == doctest::Approx(13472.52).scale(0.0).epsilon(2e-6));
	// their Eqs. 6 and 8 themselves, over the whole range the equation has (253 to 573 K)
	const auto theirs = [](double kelvin) {
		const auto secant = [](double k) { return 182.3887e-6 - 1.01689e-8 * k + 2.2231e-11 * k * k + 1.5558e-14 * k * k * k; };
		return 13545.854 * (1.0 + secant(293.15) * 20.0) / (1.0 + secant(kelvin) * (kelvin - 273.15));
	};
	for (double kelvin = 253.15; kelvin <= 573.15; kelvin += 10.0) {
		CHECK(density_of(builtin::mercury, kelvin) == doctest::Approx(theirs(kelvin)).scale(0.0).epsilon(2e-6));
	}
	MESSAGE("mercury at 100 C: " << density_of(builtin::mercury, 373.15) << " kg/m3 (the equation's " << theirs(373.15) << ")");
	const int32_t g = table().species(builtin::mercury).liquid;
	REQUIRE(g > 0);
	// Assael et al. 2012, Table 3: mPa s
	for (const auto &[kelvin, mpa_s] : { std::pair{ 300.0, 1.531 }, std::pair{ 350.0, 1.324 }, std::pair{ 400.0, 1.187 }, std::pair{ 450.0, 1.091 }, std::pair{ 500.0, 1.020 }, std::pair{ 550.0, 0.965 } }) {
		CHECK(1000.0 * liquid_viscosity(table(), g, kelvin) == doctest::Approx(mpa_s).scale(0.0).epsilon(0.005));
	}
	// Ho, Powell and Liley 1972, p. 364: W/m/K
	for (const auto &[kelvin, k] : { std::pair{ 273.2, 7.82 }, std::pair{ 298.2, 8.30 }, std::pair{ 373.2, 9.47 }, std::pair{ 473.2, 10.7 } }) {
		CHECK(liquid_at(table(), g, kelvin).k == doctest::Approx(k).scale(0.0).epsilon(0.01));
	}
}

TEST_CASE("measured: mercury's vapour pressure is Huber, Laesecke and Friend's within 0.2 % from 0 C, 0.26 Pa at 25 C; it boils at 629.8 K, its vapour diffusing in air as Lugg measured (Stage 99)") {
	// NISTIR 6643, Eq. 4 evaluated (its own check: 101325 Pa at the 629.7705 K it gives as the equation's boiling point)
	const std::pair<double, double> points[] = { { 273.15, 0.0269883 }, { 293.15, 0.171262 }, { 298.15, 0.261327 }, { 323.15, 1.77093 },
		{ 373.15, 37.2124 }, { 473.15, 2307.11 }, { 573.15, 32965.4 } };
	double worst = 0.0;
	for (const auto &[kelvin, pa] : points) {
		const double p = bubble({ { builtin::mercury, 1.0 } }, { builtin::mercury_vapour }, kelvin).total;
		worst = std::max(worst, std::fabs(p / pa - 1.0));
		CHECK(p == doctest::Approx(pa).scale(0.0).epsilon(0.002));
	}
	const double bp = boils_between(builtin::mercury, builtin::mercury_vapour, 500.0, 700.0);
	MESSAGE("mercury: worst " << 100.0 * worst << " %, boils at " << bp << " K (the equation's 629.7705)");
	CHECK(bp == doctest::Approx(629.77).scale(0.0).epsilon(0.1 / 629.77));
	CHECK(gas_diffusion(table(), builtin::mercury_vapour, 298.15) == doctest::Approx(0.1423e-4).scale(0.0).epsilon(0.005));
}

TEST_CASE("measured: dodecane's vapour pressure is its equation of state's within 2 % from 0 C and Willingham's Antoine fit's within 3 %, boiling within 1 K of 489.4 K; its density, viscosity and conductivity its reference correlations' (Stage 99)") {
	// Lemmon and Huber 2004's saturation pressures, Pa
	const std::pair<double, double> points[] = { { 273.15, 1.75532 }, { 298.15, 17.8782 }, { 323.15, 117.749 }, { 373.15, 2026.88 }, { 413.15, 10699.5 },
		{ 453.15, 39168.4 }, { 489.15, 100624.0 } };
	double worst = 0.0;
	for (const auto &[kelvin, pa] : points) {
		const double p = bubble({ { builtin::dodecane, 1.0 } }, { builtin::dodecane_vapour }, kelvin).total;
		worst = std::max(worst, std::fabs(p / pa - 1.0));
		CHECK(p == doctest::Approx(pa).scale(0.0).epsilon(0.02));
	}
	// Willingham, Taylor, Pignocco and Rossini 1945 (NIST WebBook), 399.53 to 490.49 K
	for (const double kelvin : { 400.0, 430.0, 460.0, 490.0 }) {
		CHECK(bubble({ { builtin::dodecane, 1.0 } }, { builtin::dodecane_vapour }, kelvin).total == doctest::Approx(antoine(4.10549, 1625.928, -92.839, kelvin)).scale(0.0).epsilon(0.03));
	}
	const double bp = boils_between(builtin::dodecane, builtin::dodecane_vapour, 400.0, 600.0);
	MESSAGE("dodecane: worst " << 100.0 * worst << " %, boils at " << bp << " K (measured 489.41)");
	CHECK(bp == doctest::Approx(489.41).scale(0.0).epsilon(1.0 / 489.41));
	CHECK(gas_diffusion(table(), builtin::dodecane_vapour, 298.15) == doctest::Approx(0.049e-4).scale(0.0).epsilon(0.005));
	// Lemmon and Huber 2004; Huber, Laesecke and Perkins 2004: kg/m^3, mPa s, W/m/K at 0.101325 MPa
	const int32_t g = table().species(builtin::dodecane).liquid;
	REQUIRE(g > 0);
	struct Row {
		double kelvin, density, viscosity, conductivity;
	};
	for (const Row &r : { Row{ 293.15, 749.437, 1.48853, 0.13651 }, Row{ 298.15, 745.731, 1.35886, 0.13530 }, Row{ 373.15, 689.999, 0.50830, 0.11850 }, Row{ 473.15, 608.905, 0.22008, 0.09827 } }) {
		CHECK(density_of(builtin::dodecane, r.kelvin) == doctest::Approx(r.density).scale(0.0).epsilon(1e-4));
		CHECK(1000.0 * liquid_viscosity(table(), g, r.kelvin) == doctest::Approx(r.viscosity).scale(0.0).epsilon(0.005));
		CHECK(liquid_at(table(), g, r.kelvin).k == doctest::Approx(r.conductivity).scale(0.0).epsilon(0.005));
	}
	// its index: Mears, Stanley, Compere and Howard 1963's n_D at 20 C, Yahya and Saghir 2015's wavelengths
	const auto &n = optics::refractive_index(builtin::dodecane); // (1 nm rows from 380)
	CHECK(n[589 - 380] == doctest::Approx(1.42174).scale(0.0).epsilon(2e-4));
	CHECK(n[436 - 380] == doctest::Approx(1.43105).scale(0.0).epsilon(2e-4));
	CHECK(n[657 - 380] == doctest::Approx(1.41993).scale(0.0).epsilon(2e-4));
}

TEST_CASE("measured: each liquid's compressibility is its source's at 1 atm, mercury's Holman and ten Seldam's; each one's surface tension Mulero's, mercury's Jasper's line (Stage 99)") {
	struct K {
		SpeciesId liquid;
		double kelvin, kappa; // 1/Pa
	};
	// mercury: Holman and ten Seldam 1994, Tables 11 and 12; the others their equations of state (Schroeder et al. 2014,
	// Lemmon and Span 2006, Zhou et al. 2014, Lemmon and Huber 2004)
	const K kappas[] = {
		{ builtin::mercury, 293.15, 3.995e-11 }, { builtin::mercury, 298.15, 4.018e-11 }, { builtin::mercury, 323.15, 4.135e-11 },
		{ builtin::ethanol, 273.15, 9.86538e-10 }, { builtin::ethanol, 298.15, 1.16443e-9 }, { builtin::ethanol, 343.15, 1.62708e-9 },
		{ builtin::acetone, 273.15, 1.03725e-9 }, { builtin::acetone, 298.15, 1.30024e-9 }, { builtin::acetone, 323.15, 1.66421e-9 },
		{ builtin::cyclohexane, 283.15, 9.97746e-10 }, { builtin::cyclohexane, 298.15, 1.12794e-9 }, { builtin::cyclohexane, 353.15, 1.85791e-9 },
		{ builtin::dodecane, 273.15, 8.42540e-10 }, { builtin::dodecane, 298.15, 9.95481e-10 }, { builtin::dodecane, 373.15, 1.69405e-9 }, { builtin::dodecane, 473.15, 4.07806e-9 },
	};
	for (const K &k : kappas) {
		CHECK(compressibility(table(), table().species(k.liquid).liquid, k.kelvin) == doctest::Approx(k.kappa).scale(0.0).epsilon(2e-3));
	}
	// past its range mercury's goes by its line: within 2 % of Coppens, Beyer and Ballou's fit (the same paper's Eq. 57) at 100 C
	const double coppens = (3.0077e-5 + 23.599e-9 * 373.15 + 37.090e-12 * 373.15 * 373.15) * 1e-6;
	CHECK(compressibility(table(), table().species(builtin::mercury).liquid, 373.15) == doctest::Approx(coppens).scale(0.0).epsilon(0.02));
	// water's is the solvent's, to the bit
	CHECK(compressibility(table(), 0, 300.0) == compressibility(table(), 300.0));
	struct S {
		SpeciesId liquid;
		double kelvin, sigma; // N/m
	};
	// Mulero, Cachadina and Parra 2012's correlations (as CoolProp 8.1.0 evaluates them); mercury: Jasper 1972, Table 60
	const S sigmas[] = {
		{ builtin::ethanol, 293.15, 0.022367 }, { builtin::ethanol, 298.15, 0.021884 }, { builtin::acetone, 293.15, 0.023335 }, { builtin::acetone, 298.15, 0.022707 },
		{ builtin::cyclohexane, 293.15, 0.025024 }, { builtin::cyclohexane, 298.15, 0.024419 }, { builtin::dodecane, 293.15, 0.025390 }, { builtin::dodecane, 298.15, 0.024931 },
		{ builtin::mercury, 293.15, 0.4865 }, { builtin::mercury, 298.15, 0.4855 }, { builtin::mercury, 373.15, 0.4701 }, { builtin::mercury, 473.15, 0.4496 },
	};
	for (const S &s : sigmas) {
		CHECK(liquid_tension(table(), table().species(s.liquid).liquid, s.kelvin) == doctest::Approx(s.sigma).scale(0.0).epsilon(2e-4));
	}
	CHECK(liquid_tension(table(), 0, 293.15) == surface_tension(293.15));
	CHECK(liquid_tension(table(), 0, 293.15) == doctest::Approx(0.07274).scale(0.0).epsilon(1e-3)); // (water's, IAPWS: Stage 98's)
}

TEST_CASE("measured: molten lead is the NEA handbook's, molten zinc Assael's, molten aluminium Assael's and Leitner's: density, viscosity, conduction, compressibility and surface tension at their sources' temperatures (Stage 582)") {
	struct Metal {
		SpeciesId liquid;
		double low, high; // K, the sources' common range here
		double (*rho)(double); // kg/m^3
		double (*mu)(double); // Pa s
		double (*k)(double); // W/m/K
		double (*u)(double); // m/s, sound
		double (*cp)(double); // J/kg/K
		double sigma_a, sigma_b; // N/m: a - b T
		double alpha_b; // kg/m^3/K: the density's line's slope
	};
	const Metal metals[] = {
		// OECD/NEA 2015, Table 2.19.1
		{ builtin::molten_lead, 601.0, 1000.0, [](double t) { return 11441.0 - 1.2795 * t; }, [](double t) { return 4.55e-4 * std::exp(1069.0 / t); },
			[](double t) { return 9.2 + 0.011 * t; }, [](double t) { return 1953.0 - 0.246 * t; },
			[](double t) { return 176.2 - 4.923e-2 * t + 1.544e-5 * t * t - 1.524e6 / (t * t); }, 525.9e-3, 0.113e-3, 1.2795 },
		// Assael et al. 2012 (JPCRD 41, 033101), Eqs. 1, 2; Iida and Guthrie 2015's conduction; Blairs 2007's sound; JANAF's cp
		{ builtin::molten_zinc, 693.0, 1100.0, [](double t) { return 6559.0 - 0.884 * (t - 692.677); }, [](double t) { return 1e-3 * std::pow(10.0, -0.3291 + 631.12 / t); },
			[](double t) { return 9.592 + 0.05760 * t; }, [](double t) { return 3082.0 - 0.337 * t; }, [](double) { return 31.380 / 65.38e-3; },
			0.789 + 0.21e-3 * 693.0, 0.21e-3, 0.884 },
		// Assael et al. 2006 (JPCRD 35, 285), Eqs. 1, 19; Leitner et al. 2017, Table I (conduction, tension); Blairs's sound
		{ builtin::molten_aluminium, 934.0, 1270.0, [](double t) { return 2377.23 - 0.311 * (t - 933.47); }, [](double t) { return 1e-3 * std::pow(10.0, -0.7324 + 803.49 / t); },
			[](double t) { return 33.9 + 7.892e-2 * t - 2.099e-5 * t * t; }, [](double t) { return 5122.0 - 0.474 * t; }, [](double) { return 31.751 / 26.9815385e-3; },
			0.993, 0.127e-3, 0.311 },
	};
	for (const Metal &m : metals) {
		INFO(std::string(table().species(m.liquid).id));
		const int32_t g = table().species(m.liquid).liquid;
		REQUIRE(g > 0);
		for (double kelvin = m.low; kelvin <= m.high; kelvin += 37.0) {
			INFO(kelvin);
			CHECK(density_of(m.liquid, kelvin) == doctest::Approx(m.rho(kelvin)).scale(0.0).epsilon(1e-6));
			CHECK(liquid_viscosity(table(), g, kelvin) == doctest::Approx(m.mu(kelvin)).scale(0.0).epsilon(0.01));
			CHECK(liquid_at(table(), g, kelvin).k == doctest::Approx(m.k(kelvin)).scale(0.0).epsilon(0.002));
			CHECK(liquid_tension(table(), g, kelvin) == doctest::Approx(m.sigma_a - m.sigma_b * kelvin).scale(0.0).epsilon(1e-6));
			// isothermal: the adiabatic by the speed of sound, and T alpha^2 / (rho c_p)
			const double rho = m.rho(kelvin), alpha = m.alpha_b / rho;
			const double kappa = 1.0 / (rho * m.u(kelvin) * m.u(kelvin)) + kelvin * alpha * alpha / (rho * m.cp(kelvin));
			CHECK(compressibility(table(), g, kelvin) == doctest::Approx(kappa).scale(0.0).epsilon(1e-3));
		}
	}
	// zinc's check value, Assael et al. 2012, Table 3: 3.737 mPa s at 700 K
	CHECK(1000.0 * liquid_viscosity(table(), table().species(builtin::molten_zinc).liquid, 700.0) == doctest::Approx(3.737).scale(0.0).epsilon(0.01));
}

TEST_CASE("measured: the pairs that split have the taus of their measured solubilities: at each pair's two measured compositions each liquid has one activity in both (Stage 99)") {
	struct Pair {
		SpeciesId a, b;
		double b_in_a, a_in_b; // mole fractions at 298 K: b in the liquid rich in a, a in the liquid rich in b
	};
	// water and cyclohexane: IUPAC SDS-37 (Stage 108); water and dodecane: IUPAC-NIST SDS 81 part 10; mercury in water, in
	// cyclohexane and in the alkanes: IUPAC SDS-29; in acetone Gallup 2018; in ethanol between SDS-29's alcohols; every
	// liquid in mercury (never measured): a part in 1e9
	const Pair pairs[] = {
		{ builtin::water, builtin::cyclohexane, 1.2e-5, 3.7e-4 }, { builtin::water, builtin::dodecane, 4.0e-10, 6.1e-4 },
		{ builtin::mercury, builtin::water, 1.0e-9, 5.42e-9 }, { builtin::mercury, builtin::cyclohexane, 1.0e-9, 12.8e-7 },
		{ builtin::mercury, builtin::dodecane, 1.0e-9, 1.6e-6 }, { builtin::mercury, builtin::ethanol, 1.0e-9, 1.5e-7 },
		{ builtin::mercury, builtin::acetone, 1.0e-9, 1.5e-7 },
	};
	// the binary NRTL, worked out apart from the model: ln gamma of 1 and of 2 at x1
	const auto ln_gammas = [](double x1, double t12, double t21, double alpha) {
		const double x2 = 1.0 - x1, g12 = std::exp(-alpha * t12), g21 = std::exp(-alpha * t21);
		const double a = g21 / (x1 + x2 * g21), b = g12 / (x2 + x1 * g12);
		return std::pair{ x2 * x2 * (t21 * a * a + t12 * g12 / ((x2 + x1 * g12) * (x2 + x1 * g12))), x1 * x1 * (t12 * b * b + t21 * g21 / ((x1 + x2 * g21) * (x1 + x2 * g21))) };
	};
	size_t found = 0;
	for (const Pair &p : pairs) {
		for (const LiquidPairDef &d : table().solution().liquid_pairs) {
			if (d.a != p.a.index || d.b != p.b.index) {
				continue;
			}
			++found;
			CHECK(d.splits);
			const auto rich_a = ln_gammas(1.0 - p.b_in_a, d.tau_ab, d.tau_ba, d.alpha), rich_b = ln_gammas(p.a_in_b, d.tau_ab, d.tau_ba, d.alpha);
			// a's activity in both, and b's: their logarithms within a thousandth (the solubilities then within 0.1 %; the
			// taus are entered to four decimals)
			CHECK(std::fabs(std::log1p(-p.b_in_a) + rich_a.first - (std::log(p.a_in_b) + rich_b.first)) < 1e-3);
			CHECK(std::fabs(std::log(p.b_in_a) + rich_a.second - (std::log1p(-p.a_in_b) + rich_b.second)) < 1e-3);
		}
	}
	CHECK(found == std::size(pairs));
	// every pair the table says splits is one of these: none entered unmeasured, but (Stage 582) a molten metal's with a
	// molecular liquid, by design apart: each at infinite dilution in the other under exp(-40) of its activity, so a
	// mole of either holds under a quantum of the other
	size_t splitting = 0, molten = 0;
	for (const LiquidPairDef &d : table().solution().liquid_pairs) {
		const bool metal = std::string_view(table().species(SpeciesId{ d.a }).id).rfind("molten_", 0) == 0;
		if (metal) {
			++molten;
			CHECK(d.splits);
			const auto in_b = ln_gammas(1e-12, d.tau_ab, d.tau_ba, d.alpha), in_a = ln_gammas(1.0 - 1e-12, d.tau_ab, d.tau_ba, d.alpha);
			CHECK(in_b.first > 40.0);
			CHECK(in_a.second > 40.0);
			continue;
		}
		splitting += d.splits ? 1 : 0;
	}
	CHECK(splitting == std::size(pairs));
	CHECK(molten == 15);
}

// ---- Stage 99, the hull (GAME_SPEC §10, Liquids that do not mix)

namespace {

CellState cell_of(const std::vector<std::pair<SpeciesId, double>> &held) {
	CellState cell;
	cell.amount.assign(static_cast<size_t>(table().species_count()), 0);
	for (const auto &[s, n] : held) {
		cell.amount[static_cast<size_t>(s.index)] = mol(n).quanta;
	}
	return cell;
}

bool l1_holds(const CellState &cell) {
	const Violations v = check_L1(table(), cell, [&](SpeciesId s) { return activity(table(), cell, s); });
	if (!v.empty()) {
		MESSAGE(v[0]);
	}
	return v.empty();
}

} // namespace

TEST_CASE("liquids: a cell of water and cyclohexane stands as two liquids, each species at one activity whatever their shares, each dissolved in the other to its measured trace; under that trace it is one liquid; L1 holds, and fires on NRTL's own activities in the gap (Stage 99)") {
	// IUPAC SDS-37: cyclohexane in water x 1.2e-5, water in cyclohexane x 3.7e-4, at 298 K
	double water_was = 0.0, cyclohexane_was = 0.0;
	for (const double share : { 0.02, 0.3, 0.5, 0.9, 0.999 }) {
		const CellState cell = cell_of({ { builtin::water, share }, { builtin::cyclohexane, 1.0 - share } });
		const Liquids liquids = liquids_of(table(), cell);
		REQUIRE(liquids.count == 2);
		const double water = activity(table(), cell, builtin::water), cyclohexane = activity(table(), cell, builtin::cyclohexane);
		CHECK(water == doctest::Approx(1.0 - 1.2e-5).scale(0.0).epsilon(2e-6));
		CHECK(cyclohexane == doctest::Approx(1.0 - 3.7e-4).scale(0.0).epsilon(2e-5));
		if (water_was > 0.0) { // the same at every share
			CHECK(water == doctest::Approx(water_was).scale(0.0).epsilon(1e-10));
			CHECK(cyclohexane == doctest::Approx(cyclohexane_was).scale(0.0).epsilon(1e-10));
		}
		water_was = water;
		cyclohexane_was = cyclohexane;
		// its two liquids: the water's holds 1.2e-5 of cyclohexane, the cyclohexane's 3.7e-4 of water; each species' shares whole
		REQUIRE(liquids.kinds == 2);
		const size_t w = liquids.species[0] == builtin::water.index ? 0 : 1, c = 1 - w;
		for (int j = 0; j < 2; ++j) {
			const double n_w = liquids.share[static_cast<size_t>(j)][w] * share, n_c = liquids.share[static_cast<size_t>(j)][c] * (1.0 - share);
			const double x_c = n_c / (n_w + n_c);
			CHECK((x_c == doctest::Approx(1.2e-5).scale(0.0).epsilon(0.01) || 1.0 - x_c == doctest::Approx(3.7e-4).scale(0.0).epsilon(0.01)));
		}
		CHECK(liquids.share[0][w] + liquids.share[1][w] == doctest::Approx(1.0).scale(0.0).epsilon(1e-12));
		CHECK(liquids.share[0][c] + liquids.share[1][c] == doctest::Approx(1.0).scale(0.0).epsilon(1e-12));
		CHECK(l1_holds(cell));
		// NRTL's own activities there, as one liquid's: far over 1, and under the hull's plane lies each liquid
		const LiquidPairDef *pair = nullptr;
		for (const LiquidPairDef &p : table().solution().liquid_pairs) {
			if (p.a == builtin::water.index && p.b == builtin::cyclohexane.index) {
				pair = &p;
			}
		}
		REQUIRE(pair != nullptr);
		const auto plain = [&](SpeciesId s) {
			const double x1 = share, x2 = 1.0 - share, g12 = std::exp(-pair->alpha * pair->tau_ab), g21 = std::exp(-pair->alpha * pair->tau_ba);
			const double a = g21 / (x1 + x2 * g21), b = g12 / (x2 + x1 * g12);
			const double ln1 = x2 * x2 * (pair->tau_ba * a * a + pair->tau_ab * g12 / ((x2 + x1 * g12) * (x2 + x1 * g12)));
			const double ln2 = x1 * x1 * (pair->tau_ab * b * b + pair->tau_ba * g21 / ((x1 + x2 * g21) * (x1 + x2 * g21)));
			return s == builtin::water ? x1 * std::exp(ln1) : x2 * std::exp(ln2);
		};
		CHECK(!check_L1(table(), cell, plain).empty());
	}
	// under its solubility: one liquid, at NRTL's x gamma, and continuous to the gap's edge
	const CellState trace = cell_of({ { builtin::water, 1.0 }, { builtin::cyclohexane, 1.0e-6 } });
	CHECK(liquids_of(table(), trace).count == 1);
	CHECK(activity(table(), trace, builtin::cyclohexane) == doctest::Approx(cyclohexane_was * 1.0e-6 / 1.2e-5).scale(0.0).epsilon(0.01));
	CHECK(l1_holds(trace));
	const CellState edge = cell_of({ { builtin::water, 1.0 }, { builtin::cyclohexane, 1.19e-5 } });
	CHECK(liquids_of(table(), edge).count == 1);
	CHECK(activity(table(), edge, builtin::cyclohexane) < cyclohexane_was);
	CHECK(activity(table(), edge, builtin::cyclohexane) == doctest::Approx(cyclohexane_was).scale(0.0).epsilon(0.02));
}

TEST_CASE("measured: a cell of water and cyclohexane boils at 342.55 K, each at its own vapour pressure: their heteroazeotrope from one cell's activities (Stage 99)") {
	// Verhoeye 1968 and Li 2017: 342.55 K at 101.3 kPa, its vapour y 0.701 of cyclohexane; whatever the liquids' shares
	for (const double share : { 0.2, 0.5, 0.8 }) {
		const Bubble at = bubble({ { builtin::water, share }, { builtin::cyclohexane, 1.0 - share } }, { builtin::steam, builtin::cyclohexane_vapour }, 342.55);
		CHECK(at.total == doctest::Approx(101325.0).scale(0.0).epsilon(0.01));
		CHECK(at.partial[1] / at.total == doctest::Approx(0.701).scale(0.0).epsilon(0.01));
	}
	// and under either's own boiling point: where the two pressures sum to the room's
	double lo = 320.0, hi = 360.0;
	for (int i = 0; i < 50; ++i) {
		const double mid = 0.5 * (lo + hi);
		(bubble({ { builtin::water, 0.5 }, { builtin::cyclohexane, 0.5 } }, { builtin::steam, builtin::cyclohexane_vapour }, mid).total < P_ATMOSPHERE ? lo : hi) = mid;
	}
	MESSAGE("water and cyclohexane in one cell boil at " << 0.5 * (lo + hi) - 273.15 << " C (measured 69.40)");
	CHECK(0.5 * (lo + hi) == doctest::Approx(342.55).scale(0.0).epsilon(0.3 / 342.55));
}

TEST_CASE("liquids: every pair that splits stands as two liquids at its measured solubilities; mercury, water and dodecane in one cell as three; ethanol enough makes water and cyclohexane one (Stage 99)") {
	struct Pair {
		SpeciesId a, b;
		double b_in_a, a_in_b;
	};
	const Pair pairs[] = {
		{ builtin::water, builtin::dodecane, 4.0e-10, 6.1e-4 }, { builtin::mercury, builtin::water, 1.0e-9, 5.42e-9 },
		{ builtin::mercury, builtin::cyclohexane, 1.0e-9, 12.8e-7 }, { builtin::mercury, builtin::dodecane, 1.0e-9, 1.6e-6 },
		{ builtin::mercury, builtin::ethanol, 1.0e-9, 1.5e-7 }, { builtin::mercury, builtin::acetone, 1.0e-9, 1.5e-7 },
	};
	for (const Pair &p : pairs) {
		const CellState cell = cell_of({ { p.a, 0.4 }, { p.b, 0.6 } });
		const Liquids liquids = liquids_of(table(), cell);
		REQUIRE(liquids.count == 2);
		const size_t a = liquids.species[0] == p.a.index ? 0 : 1, b = 1 - a;
		for (int j = 0; j < 2; ++j) {
			const double n_a = liquids.share[static_cast<size_t>(j)][a] * 0.4, n_b = liquids.share[static_cast<size_t>(j)][b] * 0.6;
			const bool rich_in_a = n_a > n_b;
			CHECK((rich_in_a ? n_b / (n_a + n_b) : n_a / (n_a + n_b)) == doctest::Approx(rich_in_a ? p.b_in_a : p.a_in_b).scale(0.0).epsilon(0.01));
		}
		CHECK(activity(table(), cell, p.a) <= 1.0);
		CHECK(activity(table(), cell, p.a) > 0.999);
		CHECK(activity(table(), cell, p.b) > 0.999);
		CHECK(l1_holds(cell));
	}
	// three liquids in one cell
	const CellState three = cell_of({ { builtin::mercury, 1.0 }, { builtin::water, 2.0 }, { builtin::dodecane, 0.5 } });
	CHECK(liquids_of(table(), three).count == 3);
	for (const SpeciesId s : { builtin::mercury, builtin::water, builtin::dodecane }) {
		CHECK(activity(table(), three, s) == doctest::Approx(1.0).scale(0.0).epsilon(1e-3));
	}
	CHECK(l1_holds(three));
	// dodecane and cyclohexane mix (no pair: ideally): with water, two liquids, not three
	const CellState oils = cell_of({ { builtin::water, 1.0 }, { builtin::dodecane, 0.5 }, { builtin::cyclohexane, 0.5 } });
	CHECK(liquids_of(table(), oils).count == 2);
	CHECK(activity(table(), oils, builtin::dodecane) == doctest::Approx(0.5).scale(0.0).epsilon(0.01));
	CHECK(l1_holds(oils));
	// ethanol shared between water and cyclohexane: two liquids with a little of it, one with enough
	const CellState little = cell_of({ { builtin::water, 0.45 }, { builtin::cyclohexane, 0.45 }, { builtin::ethanol, 0.10 } });
	CHECK(liquids_of(table(), little).count == 2);
	CHECK(l1_holds(little));
	const CellState enough = cell_of({ { builtin::water, 0.04 }, { builtin::cyclohexane, 0.04 }, { builtin::ethanol, 0.92 } });
	CHECK(liquids_of(table(), enough).count == 1);
	CHECK(l1_holds(enough));
	MESSAGE("with a tenth of ethanol: water at " << activity(table(), little, builtin::water) << ", cyclohexane at " << activity(table(), little, builtin::cyclohexane) << ", ethanol at "
									   << activity(table(), little, builtin::ethanol));
}

TEST_CASE("liquids: what is dissolved is dissolved in the liquids that dissolve it: salt water over mercury has the molality, the pH and the water activity it has without the mercury, and mercury's activity does not know the salt (Stage 99)") {
	const std::vector<std::pair<SpeciesId, double>> brine = { { builtin::water, 55.508 }, { builtin::sodium_ion, 0.5 }, { builtin::chloride_ion, 0.5 } };
	std::vector<std::pair<SpeciesId, double>> with = brine;
	with.emplace_back(builtin::mercury, 20.0);
	const CellState alone = cell_of(brine), both = cell_of(with);
	CHECK(molality(table(), both, builtin::sodium_ion) == doctest::Approx(molality(table(), alone, builtin::sodium_ion)).scale(0.0).epsilon(1e-12));
	CHECK(molality(table(), both, builtin::sodium_ion) == doctest::Approx(0.5).scale(0.0).epsilon(1e-4));
	CHECK(ionic_strength(table(), both) == doctest::Approx(ionic_strength(table(), alone)).scale(0.0).epsilon(1e-12));
	// water's activity: lowered by the salt as without the mercury (and by the trace of mercury in it, 5e-9)
	CHECK(activity(table(), both, builtin::water) == doctest::Approx(activity(table(), alone, builtin::water)).scale(0.0).epsilon(1e-7));
	CHECK(activity(table(), both, builtin::sodium_ion) == doctest::Approx(activity(table(), alone, builtin::sodium_ion)).scale(0.0).epsilon(1e-9));
	CHECK(activity(table(), both, builtin::mercury) == doctest::Approx(1.0).scale(0.0).epsilon(1e-8));
	// mercury alone holds nothing dissolved: a dissolved species there is undefined (as with no liquid)
	const CellState stranded = cell_of({ { builtin::mercury, 1.0 }, { builtin::sodium_ion, 0.01 }, { builtin::chloride_ion, 0.01 } });
	CHECK(dry_solute(table(), stranded));
	CHECK(molality(table(), stranded, builtin::sodium_ion) == 0.0);
}

namespace {

// (Stage 572) a species' Gibbs energy at T, J/mol, as the solve reads it (hf, s0 and a constant cp from 25 C)
double gibbs_at(SpeciesId s, double kelvin) {
	const SpeciesDef &d = table().species(s);
	return d.hf + d.cp * (kelvin - T0) - kelvin * (d.s0 + d.cp * std::log(kelvin / T0));
}

// the root of a rising f between lo and hi, by halves
template <class F>
double root(F f, double lo, double hi) {
	for (int i = 0; i < 200; ++i) {
		const double mid = 0.5 * (lo + hi);
		(f(mid) < 0.0 ? lo : hi) = mid;
	}
	return 0.5 * (lo + hi);
}

// iodine's activity as the liquid among cyclohexane at its mole fraction x, and as the aqueous species in water at m mol/kg
double iodine_in_oil(double x) {
	return activity(table(), cell_of({ { builtin::cyclohexane, 10.0 * (1.0 - x) }, { builtin::iodine_l, 10.0 * x } }), builtin::iodine_l);
}
double iodine_in_water(double m) {
	return activity(table(), cell_of({ { builtin::water, 55.508 }, { builtin::iodine_aq, m } }), builtin::iodine_aq);
}

} // namespace

TEST_CASE("measured: iodine melts into cyclohexane to x 0.00918 at 25 C (the CRC Handbook's 2.72 g in 100 g) and into water to 1.38e-3 mol/kg (1.34e-3 measured); the two share it some sixty to one, a fifth from McDowell's 66 (Stage 572)") {
	const double rt = GAS_CONSTANT * T0;
	// the solid's activity as the liquid: its ideal solubility, by JANAF's fusion
	const double ideal = std::exp(-(gibbs_at(builtin::iodine_l, T0) - gibbs_at(builtin::iodine, T0)) / rt);
	CHECK(ideal == doctest::Approx(0.2678).scale(0.0).epsilon(1e-3));
	const double x = root([&](double v) { return iodine_in_oil(v) - ideal; }, 1e-6, 0.1);
	MESSAGE("in cyclohexane: x " << x << ", gamma " << ideal / x);
	CHECK(x == doctest::Approx(0.00918).scale(0.0).epsilon(0.01));
	const double in_water = std::exp(-(gibbs_at(builtin::iodine_aq, T0) - gibbs_at(builtin::iodine, T0)) / rt);
	const double m = root([&](double v) { return iodine_in_water(v) - in_water; }, 1e-6, 0.1);
	MESSAGE("in water: " << m << " mol/kg");
	CHECK(m == doctest::Approx(1.34e-3).scale(0.0).epsilon(0.05));
	// at 1 mmol/kg in water, the oil's iodine at one potential with it: I2(aq) -> I2(l)
	const double k = std::exp(-(gibbs_at(builtin::iodine_l, T0) - gibbs_at(builtin::iodine_aq, T0)) / rt);
	const double held = root([&](double v) { return iodine_in_oil(v) - k * iodine_in_water(1e-3); }, 1e-8, 0.1);
	const double oil_l = (1.0 - held) * table().species(builtin::cyclohexane).molar_volume + held * table().species(builtin::iodine_l).molar_volume; // m^3 a mol
	const double share = held / (oil_l * 1e3) / (1e-3 * 0.99705); // mol/L over mol/L
	MESSAGE("shared " << share << " to 1");
	CHECK(share == doctest::Approx(66.0).scale(0.0).epsilon(0.2));
	// the liquid's own form in water a hundred-millionth of the aqueous one (gamma 1.075e12 there)
	const double own = activity(table(), cell_of({ { builtin::water, 55.508 }, { builtin::iodine_l, 1e-6 } }), builtin::iodine_l) / (1e-6 / 55.508);
	CHECK(own == doctest::Approx(1.075e12).scale(0.0).epsilon(0.02));
}

TEST_CASE("liquids: two liquids' flash kept for the mixtures last asked gives each mixture's own activities, to the bit, asked in any order (Stage 571)") {
	// water and cyclohexane at twelve shares, more than are kept: each share's activities worked out first on a thread of
	// its own (nothing kept there yet), then on this one, the shares in turn and again backwards
	std::vector<double> shares;
	for (int k = 0; k < 12; ++k) {
		shares.push_back(0.04 + 0.08 * k);
	}
	const auto read = [&](double share) {
		const CellState cell = cell_of({ { builtin::water, share }, { builtin::cyclohexane, 1.0 - share } });
		return std::array<double, 2>{ activity(table(), cell, builtin::water), activity(table(), cell, builtin::cyclohexane) };
	};
	std::vector<std::array<double, 2>> alone(shares.size());
	for (size_t k = 0; k < shares.size(); ++k) {
		std::thread([&, k] { alone[k] = read(shares[k]); }).join();
	}
	for (int pass = 0; pass < 2; ++pass) {
		for (size_t i = 0; i < shares.size(); ++i) {
			const size_t k = pass == 0 ? i : shares.size() - 1 - i;
			for (int again = 0; again < 2; ++again) {
				const std::array<double, 2> now = read(shares[k]);
				CHECK(std::memcmp(now.data(), alone[k].data(), sizeof now) == 0);
			}
		}
	}
	CHECK(alone[0][0] < 1.0); // (they do part: the flash is what is asked)
}
