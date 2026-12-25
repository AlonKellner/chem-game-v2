// Caesium chloride (Stage 508, T-SEP-10): the salt a rotor's density gradient is made of, dense enough in water (1.9 g/mL
// saturated) to band what sinks through every other. Each of its constants held to its source at the source's own
// conditions (docs/DATA_SOURCES.md, "Caesium chloride (Stage 508)"), to saturation; then a tube of it spun to rest in a
// swinging bucket's field, rising down the tube as the radius does, against the gradients Ifft, Voet and Vinograd give.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double T25 = 298.15;
constexpr double WATER_G = 18.015;
constexpr double SALT_G = 168.36;

int64_t quanta(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a.quanta;
}

// a kilogram of water and `m` mol of the salt, as its ions
CellState brine(double m) {
	const auto n = static_cast<size_t>(builtin_species().species_count());
	CellState c{ std::vector<int64_t>(n, 0), 0, std::vector<int64_t>(n, 0) };
	c.amount[static_cast<size_t>(builtin::water.index)] = quanta(1000.0 / WATER_G);
	c.amount[static_cast<size_t>(builtin::caesium_ion.index)] = quanta(m);
	c.amount[static_cast<size_t>(builtin::chloride_ion.index)] = quanta(m);
	return c;
}

// the salt's mean activity (its ions' product's root), mol/kg
double mean_activity(double m) {
	const SpeciesTable &t = builtin_species();
	const CellState c = brine(m);
	return std::sqrt(activity(t, c, builtin::caesium_ion) * activity(t, c, builtin::chloride_ion));
}

double density(double m, double kelvin = T25) { // g/mL
	double d = 0.0;
	REQUIRE(liquid_density(builtin_species(), brine(m), kelvin, d));
	return d * 1e-3;
}

// the molality at which f rises through nought
template <typename F>
double root(double lo, double hi, const F &f) {
	for (int i = 0; i < 60; ++i) {
		const double mid = 0.5 * (lo + hi);
		(f(mid) < 0.0 ? lo : hi) = mid;
	}
	return 0.5 * (lo + hi);
}

// its crystal's affinity to grow, over RT
double growing(double m, double kelvin) {
	bool defined = false;
	const double a = affinity(builtin_species(), testing::settled(brine(m), kelvin), builtin_reactions()[builtin::reaction::caesium_chloride_crystallization].terms(), kelvin, defined);
	REQUIRE(defined);
	return a / (GAS_CONSTANT * kelvin);
}

// Ifft, Voet and Vinograd 1961, Table I: at rest in a rotor d rho/dr = w2 r / beta(rho); beta x 1e-9, cgs units
// (s2 cm3... of rho in g/mL, r in cm), 25 C, compression left out
struct Beta {
	double rho, beta;
};
constexpr std::array<Beta, 15> IFFT{ { { 1.15, 2.491 }, { 1.20, 1.984 }, { 1.25, 1.715 }, { 1.30, 1.546 }, { 1.35, 1.430 }, { 1.40, 1.346 }, { 1.45, 1.286 },
		{ 1.50, 1.245 }, { 1.55, 1.216 }, { 1.60, 1.197 }, { 1.65, 1.190 }, { 1.70, 1.190 }, { 1.75, 1.199 }, { 1.80, 1.215 }, { 1.85, 1.236 } } };

double ifft(double rho) { // straight between its rows
	for (size_t i = 0; i + 1 < IFFT.size(); ++i) {
		if (rho <= IFFT[i + 1].rho) {
			const double f = (rho - IFFT[i].rho) / (IFFT[i + 1].rho - IFFT[i].rho);
			return (IFFT[i].beta + f * (IFFT[i + 1].beta - IFFT[i].beta)) * 1e9;
		}
	}
	return IFFT.back().beta * 1e9;
}

// Hearst, Ifft and Vinograd 1961, eq. 8 and Table 2: the pressure's flattening of the gradient, per atmosphere; its second
// term alone, M2 (dv2/dm) / (d mu2/dm), what its partial volume's rise with density does (the first, the salt's own
// compressibility against its solution's, the kernel has not: docs/TDD_508_ULTRACENTRIFUGE.md)
double pressed(double rho) {
	const double f = rho < 1.5 ? (rho - 1.3) / 0.2 : (rho - 1.5) / 0.2;
	return 1e-6 * (rho < 1.5 ? 42.4 + f * (26.8 - 42.4) : 26.8 + f * (21.8 - 26.8));
}

// the SW 55 Ti's tube (Beckman Coulter L5-TB-062M): 13 mm across, its liquid from 60.8 to 108.5 mm of the axis
constexpr double R_TOP = 0.0608, R_FOOT = 0.1085; // m
constexpr double BORE = 0.0065; // m

struct Bucket {
	CellId top;
	std::unique_ptr<Simulation> sim;
};

Bucket tube(double m) {
	const SpeciesTable &table = builtin_species();
	const double ml = PI * BORE * BORE * (R_FOOT - R_TOP) * 1e6;
	const double water_g = ml * density(m) / (1.0 + m * SALT_G * 1e-3);
	World::Builder b(table);
	Bucket out;
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, Amount{ quanta(6e-4) }).set_amount(air, builtin::oxygen, Amount{ quanta(1.6e-4) }).set_temperature(air, T25);
	out.top = b.add_rigid_cell("tube", 8e-6);
	b.add_edge(out.top, air, PHASES_GAS);
	b.set_amount(out.top, builtin::glass, Amount{ quanta(4.0 / 60.08) }).set_temperature(out.top, T25);
	CellId over = out.top;
	for (int i = 0; i < 8; ++i) {
		const CellId layer = b.add_layer_cell("tube layer " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		if (i == 0) {
			b.set_amount(layer, builtin::water, Amount{ quanta(water_g / WATER_G) }).set_temperature(layer, T25);
			b.set_amount(layer, builtin::caesium_ion, Amount{ quanta(m * water_g * 1e-3) }).set_amount(layer, builtin::chloride_ion, Amount{ quanta(m * water_g * 1e-3) });
		}
		over = layer;
	}
	b.set_column(out.top, PI * BORE * BORE);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_checking(false);
	return out;
}

struct Slice {
	double radius = 0.0, thick = 0.0, rho = 0.0; // its middle's radius and its thickness, cm; g/mL
};

// its layers that hold liquid, top down, by the radius of each one's middle
std::vector<Slice> slices(const Bucket &t) {
	const SpeciesTable &table = builtin_species();
	std::vector<Slice> out;
	double at = R_TOP * 100.0;
	for (CellId c = t.top; c.index >= 0;) {
		const CellState &s = t.sim->world().snapshot_cell(c);
		const double thick = cell_liquid_volume(table, s, T25, true) / (PI * BORE * BORE) * 100.0;
		if (thick > 0.0) {
			Slice l{ at + 0.5 * thick, thick, 0.0 };
			REQUIRE(liquid_density(table, s, T25, l.rho));
			l.rho *= 1e-3;
			out.push_back(l);
			at += thick;
		}
		CellId next{};
		for (const Edge &e : t.sim->world().edges()) {
			if (e.open && e.column && e.b == c) {
				next = e.a;
			}
		}
		c = next;
	}
	return out;
}

} // namespace

TEST_CASE("measured: caesium chloride's ion and crystal are NBS's, its density the crystal's cell's (Stage 508)") {
	// Wagman et al. 1982, p. 2-367: Cs+ ao -258.28 kJ/mol, 133.05 J/mol K; CsCl cr -443.04, 101.17, 52.47; their free
	// energies (-292.02 and -414.53, Cl- -131.228) follow from the rows: dG of dissolving -8.71 kJ/mol
	const SpeciesTable &t = builtin_species();
	const double kj = [&] {
		const auto &cs = t.species(builtin::caesium_ion), &cl = t.species(builtin::chloride_ion), &s = t.species(builtin::caesium_chloride);
		return (cs.hf + cl.hf - s.hf - T25 * (cs.s0 + cl.s0 - s.s0)) * 1e-3;
	}();
	CHECK(std::abs(kj - (-423.24 + 414.53)) < 0.05);
	const SpeciesDef &ion = t.species(builtin::caesium_ion), &crystal = t.species(builtin::caesium_chloride);
	CHECK(ion.hf == doctest::Approx(-258280.0));
	CHECK(ion.s0 == doctest::Approx(133.05));
	CHECK(crystal.hf == doctest::Approx(-443040.0));
	CHECK(crystal.s0 == doctest::Approx(101.17));
	CHECK(crystal.cp == doctest::Approx(52.47));
	// OBIGT on the model's footing: Cp - 216.35 z
	CHECK(ion.cp == doctest::Approx(-6.29 * 4.184 - 216.35).epsilon(1e-5));
	// Boudreau 1997's line at 25 C, 10.3 + 0.416 t (1e-10 m2/s)
	double diffuses = 0.0;
	for (const IonDef &i : t.solution().ions) {
		diffuses = i.name == "Cs+1" ? i.diffusion : diffuses;
	}
	CHECK(diffuses == doctest::Approx((10.3 + 0.416 * 25.0) * 1e-10).epsilon(1e-3));
	// Swanson and Fuyat 1953 (NBS Circular 539, vol. II, p. 45): a = 4.123 A at 25 C, one formula a cell: 3.988 g/cm3
	const double a = 4.123e-8;
	CHECK(std::abs(SALT_G / (6.02214076e23 * a * a * a) - 3.988) < 0.002);
	CHECK(std::abs(SALT_G / (t.species(builtin::caesium_chloride).molar_volume * 1e6) - 3.988) < 0.002);
}

TEST_CASE("measured: caesium chloride's mean activity coefficient is Hamer and Wu's from 0.1 to 11 mol/kg (Stage 508)") {
	// Hamer and Wu 1972 (J. Phys. Chem. Ref. Data 1, 1047), Table 45, p. 1081, gamma at 25 C; the fit's rows within 1 %
	const struct {
		double m, gamma;
	} rows[] = { { 0.1, 0.751 }, { 0.5, 0.607 }, { 1.0, 0.546 }, { 2.0, 0.496 }, { 3.0, 0.478 }, { 4.0, 0.473 }, { 5.0, 0.474 }, { 6.0, 0.480 }, { 7.0, 0.488 },
		{ 8.0, 0.495 }, { 9.0, 0.503 }, { 10.0, 0.508 }, { 11.0, 0.512 } };
	for (const auto &r : rows) {
		const double model = mean_activity(r.m) / r.m;
		INFO(r.m << " mol/kg: " << model << " against " << r.gamma);
		CHECK(std::abs(model / r.gamma - 1.0) < 0.012);
	}
}

TEST_CASE("measured: caesium chloride's apparent molar volume is Krumgalz, Pogorelsky and Pitzer's to 11 mol/kg (Stage 508)") {
	// JPCRD 25, 663 (1996), Eq. 15 and Table 2, p. 670 (test_volumes_mixing.cpp has the other salts): phi_V = V0 +
	// (A_V / b) ln(1 + b sqrt m) + 2 R T (m (beta0 + beta1 g(2 sqrt m)) + m^2 C), A_V 1.875, b 1.2, kg, mol, bar, cm^3
	const double rt = 8.314462618 * 298.15 * 10.0;
	const auto volume = [](double x) { return (1000.0 + x * SALT_G) / density(x); };
	for (const double x : { 0.5, 1.0, 3.0, 6.0, 9.0, 11.0 }) {
		const double s = std::sqrt(x), y = 2.0 * s, g = 2.0 * (1.0 - (1.0 + y) * std::exp(-y)) / (y * y);
		const double phi = 39.155 + 1.875 / 1.2 * std::log(1.0 + 1.2 * s) + 2.0 * rt * (x * (1.0732e-5 + 1.9031e-5 * g) - x * x * 0.5218e-6);
		INFO(x << " mol/kg: " << (volume(x) - volume(0.0)) / x << " cm3/mol against " << phi);
		CHECK(std::abs((volume(x) - volume(0.0)) / x - phi) < 0.03);
	}
}

TEST_CASE("measured: caesium chloride saturates water at Cohen-Adad's evaluated solubilities, as dense as measured (Stage 508)") {
	// IUPAC Solubility Data Series 47, p. 378, Table 2: mass % from 0.3 to 40 C, the fit of forty measurements; at 25 C
	// 65.64 % and 1.918 g/mL
	const struct {
		double celsius, percent, within;
	} rows[] = { { 0.3, 61.89, 0.07 }, { 10.0, 63.48, 0.04 }, { 20.0, 64.96, 0.03 }, { 25.0, 65.64, 0.02 }, { 30.0, 66.29, 0.03 }, { 40.0, 67.50, 0.04 } };
	for (const auto &r : rows) {
		const double kelvin = r.celsius + 273.15, measured = r.percent / (100.0 - r.percent) / (SALT_G * 1e-3);
		const double m = root(5.0, 20.0, [&](double x) { return growing(x, kelvin); });
		MESSAGE(r.celsius << " C: " << m << " mol/kg against " << measured << " (" << 100.0 * (m / measured - 1.0) << " %)");
		CHECK(std::abs(m / measured - 1.0) < r.within);
	}
	CHECK(std::abs(density(65.64 / 34.36 / (SALT_G * 1e-3)) - 1.918) < 0.012);
}

TEST_CASE("measured: the density gradient caesium chloride rests at in a rotor is Ifft, Voet and Vinograd's at every density (Stage 508)") {
	// Ifft, Voet and Vinograd 1961 (J. Phys. Chem. 65, 1138), Table I: beta = d(nu RT ln a)/d rho / (M (1 - v rho)); they
	// measured the gradient itself within 0.7 % of it at 1.287 g/mL
	const SpeciesTable &t = builtin_species();
	for (const Beta &b : IFFT) {
		const double m = root(0.1, 13.0, [&](double x) { return density(x) - b.rho; }), h = 1e-3;
		const double dlna = 2.0 * std::log(mean_activity(m + h) / mean_activity(m - h)), drho = density(m + h) - density(m - h);
		const CellState c = brine(m);
		const double v = (partial_molar_volume(t, c, builtin::caesium_ion, T25) + partial_molar_volume(t, c, builtin::chloride_ion, T25)) * 1e6; // cm3/mol
		const double beta = GAS_CONSTANT * T25 * 1e7 * dlna / drho / (SALT_G * (1.0 - v / SALT_G * b.rho)); // erg/g per g/cm3
		INFO(b.rho << " g/mL (" << m << " mol/kg): beta " << beta * 1e-9 << "e9 against " << b.beta);
		CHECK(std::abs(beta * 1e-9 / b.beta - 1.0) < (b.rho > 1.82 ? 0.05 : 0.025));
	}
}

TEST_CASE("measured: a tube of caesium chloride spun in a swinging bucket makes its own gradient in one cell, its profile Ifft, Voet and Vinograd's under its pressure, steeper as the field rises with the radius (Stage 508; Stage 1041)") {
	// 1.39 g/mL in the SW 55 Ti at 40,000 rpm: at each depth the field is w2 (R_TOP + depth). At rest, between two layers'
	// middles, the integral of beta(rho) d rho is w2 (r2^2 - r1^2) / 2, less phi P of it (pressed(), Hearst's)
	const double w = 40000.0 * 2.0 * PI / 60.0, w2 = w * w;
	const double m = root(0.1, 13.0, [&](double x) { return density(x) - 1.39; });
	Bucket t = tube(m);
	REQUIRE(t.sim->world().set_field(t.top, w2 * R_TOP, w2) == Refusal::None);
	t.sim->set_step_seconds(2000.0);
	const SpeciesTable &table = builtin_species();
	bool unlifted_falls = false;
	for (int i = 0; i < 500; ++i) { // eleven days
		StepTrace trace = t.sim->step();
		const Violations v = check_all(table, trace, {});
		REQUIRE_MESSAGE(v.empty(), v.front());
		// near its rest what its own warming lifts of it is more than its diffusion makes of entropy: T2 reads it
		for (Weighed &x : trace.weighed) {
			x.lift = 0.0;
		}
		unlifted_falls = unlifted_falls || !check_T2(table, trace).empty();
	}
	// (Stage 1041) one cell: its profile's fall within it is not the ledger's (GAME_SPEC §20), so T2 has none to read
	CHECK_FALSE(unlifted_falls);
	// (Stage 1041) one cell, not the top and 32 layers its field split it into: its gradient its profile's, read in 24 slices
	const std::vector<Slice> cells = slices(t);
	REQUIRE(cells.size() == 1);
	CellId liquid = t.top;
	for (CellId c = t.top; c.index >= 0;) {
		liquid = cell_liquid_volume(table, t.sim->world().snapshot_cell(c), T25, true) > 0.0 ? c : liquid;
		CellId next{};
		for (const Edge &e : t.sim->world().edges()) {
			if (e.open && e.column && e.b == c) {
				next = e.a;
			}
		}
		c = next;
	}
	const double h = t.sim->layer_thickness(liquid);
	REQUIRE(h > 0.04);
	std::vector<Slice> s;
	constexpr int SLICES = 24;
	for (int k = 0; k < SLICES; ++k) {
		const double over = h * (SLICES - k - 0.5) / SLICES; // m over the floor, from the top down
		s.push_back(Slice{ cells.front().radius - 0.5 * cells.front().thick + (h - over) * 100.0, h * 100.0 / SLICES, t.sim->density_at(liquid, over) * 1e-3 });
	}
	MESSAGE("the most modes a shape kept: " << t.sim->most_modes());
	double worst = 0.0, over = 0.0; // what stands over a layer, dyn/cm2
	for (size_t i = 0; i + 1 < s.size(); ++i) {
		const double rise = s[i + 1].rho - s[i].rho, rho = 0.5 * (s[i].rho + s[i + 1].rho), made = rise * ifft(rho);
		const double given = 0.5 * w2 * (s[i + 1].radius * s[i + 1].radius - s[i].radius * s[i].radius);
		over += s[i].rho * w2 * s[i].radius * s[i].thick;
		const double off = made / (given * (1.0 - pressed(rho) * over / 1.01325e6)) - 1.0;
		INFO("from " << s[i].radius << " cm (" << s[i].rho << " g/mL) to " << s[i + 1].radius << " (" << s[i + 1].rho << "): " << 100.0 * off << " %");
		CHECK(rise > 0.0);
		if (s[i].rho > 1.15 && s[i + 1].rho < 1.82) {
			worst = std::max(worst, std::abs(off));
			CHECK(std::abs(off) < 0.03);
		}
	}
	MESSAGE(s.size() << " layers, " << s.front().rho << " g/mL at " << s.front().radius << " cm to " << s.back().rho << " at " << s.back().radius << ", " << over / 1.01325e6 << " atm; the gradient at most " << 100.0 * worst << " % off");
}
