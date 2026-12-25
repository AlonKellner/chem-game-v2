// A field-ordered layer's profile as few-parameter shapes (Stage 1041, GAME_SPEC §6 "Cells and profiles";
// docs/TDD_1041_FIELD_PROFILE.md "The design built"): Mason and Weaver's series with N by its own bound and the early
// half-lines, a stopped column's relaxing, the Galerkin, a bead's band and a layer's quadrature points. Each held against
// an independent solution of the same equation (a fine finite-volume Crank and Nicolson), to the bound set first: 1 % L1.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/math.hpp"
#include "chem/sediment.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double KELVIN = 298.15;
constexpr double RADIUS = 0.0075; // m: a 15 mL centrifuge tube's inside
constexpr double AREA = PI * RADIUS * RADIUS;

Amount amount_of(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
	REQUIRE(ok);
	return a;
}

// c_t = d (c_zz + sigma c_z) on [0, h] (z up from the floor), no flux at either end, from `start`: Crank and Nicolson on
// `nodes` finite volumes, Scharfetter and Gummel's flux between them; each volume's mean, from the floor up
std::vector<double> solved(const std::vector<double> &start, double sigma, double d, double h, double age, int steps) {
	const int nodes = static_cast<int>(start.size());
	const double dz = h / nodes, dt = age / steps;
	const auto bern = [](double x) { return std::fabs(x) < 1e-8 ? 1.0 - 0.5 * x : x / std::expm1(x); };
	// the flux down, from volume k + 1 (over) to k: d / dz^2 (B(-sigma dz) c_{k+1} - B(sigma dz) c_k) (sigma > 0 sinks)
	const double from_over = d / (dz * dz) * bern(-sigma * dz), from_under = d / (dz * dz) * bern(sigma * dz);
	std::vector<double> c = start;
	for (int s = 0; s < steps; ++s) {
		std::vector<double> a(nodes, 0.0), b(nodes, 0.0), u(nodes, 0.0), r(nodes, 0.0);
		for (int k = 0; k < nodes; ++k) {
			double lk = 0.0, mk = 0.0, uk = 0.0; // of c_{k-1}, c_k, c_{k+1}
			if (k + 1 < nodes) { // what comes down from over it, less what goes up
				uk += from_over;
				mk -= from_under;
			}
			if (k > 0) { // what goes down to under it, less what comes up
				mk -= from_over;
				lk += from_under;
			}
			const size_t i = static_cast<size_t>(k);
			const double cm = k > 0 ? c[i - 1] : 0.0, cp = k + 1 < nodes ? c[i + 1] : 0.0;
			a[i] = -0.5 * dt * lk;
			b[i] = 1.0 - 0.5 * dt * mk;
			u[i] = -0.5 * dt * uk;
			r[i] = c[i] + 0.5 * dt * (lk * cm + mk * c[i] + uk * cp);
		}
		for (int k = 1; k < nodes; ++k) {
			const size_t i = static_cast<size_t>(k);
			const double m = a[i] / b[i - 1];
			b[i] -= m * u[i - 1];
			r[i] -= m * r[i - 1];
		}
		c[static_cast<size_t>(nodes - 1)] = r[static_cast<size_t>(nodes - 1)] / b[static_cast<size_t>(nodes - 1)];
		for (int k = nodes - 2; k >= 0; --k) {
			const size_t i = static_cast<size_t>(k);
			c[i] = (r[i] - u[i] * c[i + 1]) / b[i];
		}
	}
	return c;
}

// a shape's L1 against a finite-volume solution: each volume's mean of the shape (Gauss's eight points) against it
template <typename F>
double l1_against(const std::vector<double> &c, double h, F shape) {
	const size_t nodes = c.size();
	double sum = 0.0;
	for (size_t k = 0; k < nodes; ++k) {
		double mean = 0.0;
		for (size_t q = 0; q < sediment::PARTS; ++q) {
			mean += 0.5 * sediment::GAUSS_W[q] * shape((static_cast<double>(k) + 0.5 + 0.5 * sediment::GAUSS_X[q]) * h / static_cast<double>(nodes));
		}
		sum += std::fabs(mean - c[k]) / static_cast<double>(nodes);
	}
	return sum;
}

double structure_of(const std::vector<double> &c) {
	double sum = 0.0;
	for (const double x : c) {
		sum += std::fabs(x - 1.0) / static_cast<double>(c.size());
	}
	return sum;
}

} // namespace

TEST_CASE("sediment shapes: the core's erfc is the C library's to 2e-15, and its scaled form does not underflow (Stage 1041)") {
	double worst = 0.0;
	for (double x = -6.0; x < 26.0; x += 0.00731) {
		const double want = std::erfc(x);
		worst = std::max(worst, std::fabs(sediment::erfc(x) - want) / want);
	}
	CHECK(worst < 2e-15);
	CHECK(sediment::erfcx(40.0) == doctest::Approx(1.0 / (40.0 * std::sqrt(PI)) * (1.0 - 1.0 / 3200.0)).epsilon(1e-6));
	CHECK(sediment::erfcx(0.0) == 1.0);
}

TEST_CASE("sediment shapes: Mason and Weaver's series, N by its own bound, and the early half-lines hold the equation's solution within 1 % (and 1 % of its structure) at every age, sucrose's to BSA's (Stage 1041)") {
	// the study's cases (docs/TDD_1041_FIELD_PROFILE.md): sucrose at 4,000 g over 5 cm (sigma h 0.103), a mild and a steep
	// field between, and BSA at 100,000 g over 1.2 cm (sigma h 85)
	struct Case {
		double sigma_h, d, h;
	};
	int most = 0;
	for (const Case &k : { Case{ 0.103, 5.2e-10, 0.05 }, Case{ 2.0, 5.2e-10, 0.05 }, Case{ 20.0, 6e-11, 0.012 }, Case{ 85.0, 6e-11, 0.012 } }) {
		const double sigma = k.sigma_h / k.h, scale = k.h * k.h / k.d;
		const int nodes = k.sigma_h > 40.0 ? 4000 : 800;
		std::vector<double> c(static_cast<size_t>(nodes), 1.0);
		double clock = 0.0;
		for (const double tau : { 1e-3, 4e-3, 6e-3, 1e-2, 3e-2, 0.1, 0.5 }) {
			c = solved(c, sigma, k.d, k.h, tau * scale - clock, 2000);
			clock = tau * scale;
			const sediment::Series s = sediment::series(sigma, k.d, k.h, clock);
			most = std::max(most, s.modes);
			const double l1 = l1_against(c, k.h, [&](double z) { return s.at(z); }), own = structure_of(c);
			INFO("sigma h " << k.sigma_h << ", t D/h^2 " << tau << ": " << (s.early ? "the half-lines" : std::to_string(s.modes) + " modes") << ", L1 " << l1 << " of a structure " << own);
			CHECK(s.early == (tau < sediment::EARLY));
			CHECK(l1 < sediment::BOUND);
			CHECK(l1 < std::max(sediment::BOUND * own, 2e-4)); // (the solver's own: some 1e-4 at the steepest)
		}
	}
	MESSAGE("the most modes the series kept: " << most);
	CHECK(most <= 32);
}

TEST_CASE("sediment shapes: spun to rest and stopped, a column relaxes by its own diffusion: the floor's image while it is steep and young, then its cosines, within 1 % (Stage 1041)") {
	struct Case {
		double sigma_h, d, h;
	};
	for (const Case &k : { Case{ 2.0, 5.2e-10, 0.05 }, Case{ 85.0, 6e-11, 0.012 } }) {
		const double sigma = k.sigma_h / k.h, scale = k.h * k.h / k.d;
		const int nodes = 4000;
		std::vector<double> c(static_cast<size_t>(nodes));
		for (size_t i = 0; i < c.size(); ++i) { // the rest's mean over each volume, exactly
			const double lo = static_cast<double>(i) * k.h / nodes, hi = lo + k.h / nodes;
			c[i] = (std::exp(-sigma * lo) - std::exp(-sigma * hi)) / (sigma * (k.h / nodes)) * k.sigma_h / -std::expm1(-k.sigma_h);
		}
		double clock = 0.0;
		for (const double tau : { 1e-3, 0.01, 0.05, 0.2 }) {
			c = solved(c, 0.0, k.d, k.h, tau * scale - clock, 2000);
			clock = tau * scale;
			const bool steep = k.sigma_h > sediment::STEEP && tau < sediment::IMAGE_UNTIL;
			const sediment::Relaxing r = steep ? sediment::image(sigma, k.d, k.h, clock)
											   : sediment::relax([&](double z) { return sediment::rest(sigma, k.h, z); }, sigma, 0.0, k.d, k.h, clock);
			const double l1 = l1_against(c, k.h, [&](double z) { return 1.0 + r.at(z); });
			INFO("sigma h " << k.sigma_h << ", t D/h^2 " << tau << " since the stop: " << (steep ? "the floor's image" : std::to_string(r.b.size()) + " cosines") << ", L1 " << l1);
			CHECK(l1 < sediment::BOUND);
		}
	}
}

TEST_CASE("sediment shapes: the Galerkin at a sigma that does not vary is Mason and Weaver's series, its mean 1 exactly (Stage 1041)") {
	const double h = 0.012, d = 2.05e-9, sb = 16.6;
	sediment::Galerkin g = sediment::galerkin_uniform(sb, h, sediment::GALERKIN_MODES);
	const sediment::Sigma flat = [&](double, double) { return sb; };
	double clock = 0.0;
	for (const double tau : { 0.01, 0.1, 1.0 }) {
		const double until = tau * h * h / d;
		sediment::galerkin_step(g, d, until - clock, flat);
		clock = until;
		const sediment::Series s = sediment::series(sb, d, h, clock);
		double worst = 0.0, mean = 0.0;
		for (int k = 0; k < 200; ++k) {
			const double down = (k + 0.5) * h / 200.0;
			worst = std::max(worst, std::fabs(g.at(down) - s.at(h - down)));
			mean += g.at(down) / 200.0;
		}
		INFO("t D/h^2 " << tau << ": the most apart " << worst);
		CHECK(worst < 2e-3);
		CHECK(mean == doctest::Approx(1.0).epsilon(1e-4));
	}
}

namespace {

struct Spun {
	CellId top;
	std::unique_ptr<Simulation> sim;
};

// a 15 mL tube of `water_g` of water and `sucrose_mol` of sucrose under air, its column of eight layer cells, the first filled
Spun sugar(double water_g, double sucrose_mol, double salt_mol = 0.0) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	Spun out;
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, amount_of(6e-4)).set_amount(air, builtin::oxygen, amount_of(1.6e-4)).set_temperature(air, KELVIN);
	out.top = b.add_rigid_cell("tube", 15e-6);
	b.add_edge(out.top, air, PHASES_GAS);
	b.set_amount(out.top, builtin::glass, amount_of(8.0 / 60.08)).set_temperature(out.top, KELVIN);
	CellId over = out.top;
	for (int i = 0; i < 8; ++i) {
		const CellId layer = b.add_layer_cell("tube layer " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		if (i == 0) {
			b.set_amount(layer, builtin::water, amount_of(water_g / 18.015)).set_temperature(layer, KELVIN);
			if (sucrose_mol > 0.0) {
				b.set_amount(layer, builtin::sucrose_aq, amount_of(sucrose_mol));
			}
			if (salt_mol > 0.0) {
				b.set_amount(layer, builtin::sodium_ion, amount_of(salt_mol)).set_amount(layer, builtin::chloride_ion, amount_of(salt_mol));
			}
		}
		over = layer;
	}
	b.set_column(out.top, AREA);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_checking(false);
	return out;
}

// the column's cell that holds its liquid (one, its field orders it whole)
CellId liquid_cell(const Spun &t) {
	CellId out{};
	int holding = 0;
	for (CellId c = t.top; c.index >= 0;) {
		if (cell_liquid_volume(builtin_species(), t.sim->world().snapshot_cell(c), KELVIN, true) > 0.0) {
			out = c;
			++holding;
		}
		CellId next{};
		for (const Edge &e : t.sim->world().edges()) {
			if (e.open && e.column && e.b == c) {
				next = e.a;
			}
		}
		c = next;
	}
	REQUIRE(holding == 1);
	return out;
}

} // namespace

TEST_CASE("sediment shapes: a dilute sugar spun at 100,000 g and stopped stays one cell; its profile relaxes from its rest by its own diffusion, as the equation solved apart has it (Stage 1041)") {
	Spun t = sugar(8.0, 1.5e-4); // (0.6 % of its mass: dilute)
	REQUIRE(t.sim->world().set_field(t.top, 1e5 * STANDARD_GRAVITY, 0.0) == Refusal::None);
	t.sim->set_step_seconds(1e5);
	const std::vector<Reaction> eq;
	for (int i = 0; i < 150; ++i) { // 174 days: at rest
		const StepTrace trace = t.sim->step();
		const Violations v = check_all(builtin_species(), trace, eq);
		REQUIRE_MESSAGE(v.empty(), v.front());
	}
	const CellId cell = liquid_cell(t);
	const double h = t.sim->layer_thickness(cell);
	const int nodes = 1000;
	std::vector<double> c(static_cast<size_t>(nodes));
	for (size_t i = 0; i < c.size(); ++i) {
		c[i] = t.sim->profile(cell, builtin::sucrose_aq, (static_cast<double>(i) + 0.5) * h / nodes);
	}
	const double foot = c.front(), structure = structure_of(c);
	MESSAGE("at rest: " << foot << " of its mean at its foot, " << c.back() << " at its top; its structure " << structure);
	REQUIRE(foot > 1.5);
	// stopped: its field g's, a step of a day at a time
	REQUIRE(t.sim->world().set_field(t.top, STANDARD_GRAVITY, 0.0) == Refusal::None);
	t.sim->set_step_seconds(86400.0);
	const double d = diffusion(builtin_species(), builtin::sucrose_aq, KELVIN);
	for (int day = 1; day <= 30; ++day) {
		t.sim->step();
		if (day == 1 || day == 5 || day == 30) {
			const std::vector<double> want = solved(c, 0.0, d, h, 86400.0 * day, 400 * day);
			const double l1 = l1_against(want, h, [&](double z) { return t.sim->profile(cell, builtin::sucrose_aq, z); });
			MESSAGE("day " << day << ": " << t.sim->profile(cell, builtin::sucrose_aq, 0.0) << " at its foot, the equation's " << want.front() << "; L1 " << l1);
			CHECK(l1 < sediment::BOUND * structure);
		}
	}
	CHECK(liquid_cell(t) == cell);
}

TEST_CASE("sediment shapes: a layer's eight quadrature points hold its amounts exactly, by its profile, and nothing of its state (Stage 1041)") {
	Spun t = sugar(8.0, 0.004, 0.02); // (a strong brine and sugar: both concentrated, each its Galerkin's)
	REQUIRE(t.sim->world().set_field(t.top, 1e5 * STANDARD_GRAVITY, 0.0) == Refusal::None);
	t.sim->set_step_seconds(2e4);
	for (int i = 0; i < 20; ++i) {
		t.sim->step();
	}
	const CellId cell = liquid_cell(t);
	const CellState before = t.sim->world().snapshot_cell(cell);
	const std::vector<Simulation::LayerPart> parts = t.sim->parts(cell);
	REQUIRE(parts.size() == sediment::PARTS);
	double share = 0.0;
	for (const Simulation::LayerPart &p : parts) {
		share += p.share;
	}
	CHECK(share == doctest::Approx(1.0).epsilon(1e-12));
	for (const SpeciesId s : { builtin::water, builtin::sucrose_aq, builtin::sodium_ion, builtin::chloride_ion }) {
		int64_t sum = 0;
		for (const Simulation::LayerPart &p : parts) {
			sum += p.quanta[static_cast<size_t>(s.index)];
		}
		CHECK(sum == before.amount[static_cast<size_t>(s.index)]);
	}
	// deeper, more sugar: its profile's
	CHECK(parts.front().mol_m3[static_cast<size_t>(builtin::sucrose_aq.index)] > parts.back().mol_m3[static_cast<size_t>(builtin::sucrose_aq.index)]);
	CHECK(t.sim->world().snapshot_cell(cell).amount == before.amount);
	MESSAGE("Galerkin modes kept: " << t.sim->profiles().size() << " species; the most modes " << t.sim->most_modes());
	CHECK_FALSE(t.sim->profiles().empty());
}

TEST_CASE("sediment shapes: in a sector cell whose field grows with the radius, the early half-lines carry the boundary out as e^(s w2 t), thin the plateau as (r_m / r_b)^2, stretch the spread, and hold the amount (Stage 1041)") {
	// haemoglobin in the analytical rotor at 60,000 rpm: a sector from 59.5 to 72 mm (its section as the radius)
	const double w2 = std::pow(60000.0 * 2.0 * PI / 60.0, 2.0), meniscus = 0.0595, foot = 0.072, h = foot - meniscus;
	const double s = 4.22e-13, d = 6.02e-11, mid = 0.5 * (meniscus + foot), sigma = s * w2 * mid / d;
	for (const double t : { 1200.0, 3600.0, 7200.0 }) {
		CAPTURE(t);
		const sediment::Series p = sediment::series(sigma, d, h, t, 1.0 / mid, std::log(foot / meniscus) / h);
		REQUIRE(p.early);
		const double boundary = meniscus * std::exp(s * w2 * t);
		// its plateau, over its floor's pile
		const double r_plateau = foot - 0.0015;
		CHECK(p.at(foot - r_plateau) == doctest::Approx(std::pow(meniscus / boundary, 2.0)).epsilon(0.01));
		// the boundary at half its plateau
		double r = meniscus;
		while (r < foot && p.at(foot - r) < 0.5 * p.at(foot - r_plateau)) {
			r += 1e-6;
		}
		CHECK(r == doctest::Approx(boundary).epsilon(0.002));
		// its amount by its section (fine where the floor's pile is)
		double held = 0.0, room = 0.0;
		constexpr int N = 400000;
		for (int i = 0; i < N; ++i) {
			const double z = (i + 0.5) * h / N, at = foot - z; // (z over the floor)
			held += p.at(z) * at;
			room += at;
		}
		CHECK(held / room == doctest::Approx(1.0).epsilon(0.01));
	}
}

TEST_CASE("sediment shapes: a young steep profile let go at no field (haemoglobin stopped after 90 min at 60,000 rpm) is its closed form, then its cosines, within 1 % of its structure (Stage 1041)") {
	const double h = 0.0125, d = 6.02e-11, sigma = 17100.0, age = 5400.0;
	constexpr int NODES = 20000;
	std::vector<double> c = solved(std::vector<double>(NODES, 1.0), sigma, d, h, age, 2000);
	const sediment::Series held = sediment::series(sigma, d, h, age);
	REQUIRE(held.early);
	const double st = structure_of(c);
	double clock = 0.0;
	for (const double t : { 60.0, 3600.0, 30000.0, 40000.0, 86400.0, 400000.0 }) {
		CAPTURE(t);
		c = solved(c, 0.0, d, h, t - clock, 1000);
		clock = t;
		const sediment::Relaxing r = sediment::let_go(held, 0.0, t);
		CHECK(l1_against(c, h, [&](double z) { return 1.0 + r.at(z); }) < sediment::BOUND * st);
	}
}

namespace {

// (Stage 1041) a 50 mL conical tube's inside: 1.3 cm across its barrel, its cone 3 cm to a 2 mm tip; 9.5 cm of liquid, its
// top 5.6 cm from a rotor's axis at 4000 rpm; a salt's s and D
constexpr double CONE_H = 0.095, CONE = 0.03, BARREL = 0.013, TIP = 0.002, SURFACE_R = 0.056, OMEGA2 = 1.7546e5, SALT_S = 1.03e-14, SALT_D = 1.47e-9;
double cone_area(double down) {
	const double z = CONE_H - down, r = z < CONE ? TIP + (BARREL - TIP) * z / CONE : BARREL;
	return PI * r * r;
}
double salt_sigma(double down) {
	return SALT_S * OMEGA2 * (SURFACE_R + down) / SALT_D;
}
// Lamm's equation over the cone by finite volumes (central drift, implicit Euler, 400 cells, 30 s steps): each cell's
// concentration over the mean, from the top down
std::vector<double> cone_by_volumes(double seconds) {
	constexpr int N = 400;
	const double dy = CONE_H / N, dt = 30.0;
	std::vector<double> area(N), lo(N, 0.0), di(N), up(N, 0.0), p(N, 1.0);
	for (int i = 0; i < N; ++i) {
		area[static_cast<size_t>(i)] = cone_area((i + 0.5) * dy);
		di[static_cast<size_t>(i)] = area[static_cast<size_t>(i)] * dy / dt;
	}
	for (int i = 0; i + 1 < N; ++i) { // the face under cell i: F = A d (sigma (p_i + p_i+1) / 2 - (p_i+1 - p_i) / dy), down
		const double a = cone_area((i + 1) * dy) * SALT_D, s = salt_sigma((i + 1) * dy);
		const double ci = a * (0.5 * s + 1.0 / dy), cj = a * (0.5 * s - 1.0 / dy); // F = ci p_i + cj p_i+1
		const auto u = static_cast<size_t>(i), v = static_cast<size_t>(i + 1);
		di[u] += ci;
		up[u] += cj; // (cell i loses F)
		lo[v] -= ci;
		di[v] -= cj; // (cell i+1 gains it)
	}
	std::vector<double> m(N);
	m[0] = di[0];
	for (int i = 1; i < N; ++i) {
		m[static_cast<size_t>(i)] = di[static_cast<size_t>(i)] - lo[static_cast<size_t>(i)] * up[static_cast<size_t>(i - 1)] / m[static_cast<size_t>(i - 1)];
	}
	for (int step = 0; step < static_cast<int>(seconds / dt); ++step) {
		std::vector<double> y(N);
		y[0] = area[0] * dy / dt * p[0] / m[0];
		for (int i = 1; i < N; ++i) {
			const auto u = static_cast<size_t>(i);
			y[u] = (area[u] * dy / dt * p[u] - lo[u] * y[u - 1]) / m[u];
		}
		p[N - 1] = y[N - 1];
		for (int i = N - 2; i >= 0; --i) {
			const auto u = static_cast<size_t>(i);
			p[u] = y[u] - up[u] * p[u + 1] / m[u];
		}
	}
	return p;
}

} // namespace

TEST_CASE("sediment shapes: in a section that varies, the Galerkin's weak form keeps what the column holds, and given an even one it is the even system (Stage 1041)") {
	const sediment::Sigma by = [](double down, double) { return salt_sigma(down); };
	const double sb = salt_sigma(0.5 * CONE_H);
	sediment::Galerkin cone = sediment::galerkin_uniform(sb, CONE_H, sediment::GALERKIN_MODES), even = cone, flat = cone;
	const auto held = [](const sediment::Galerkin &g) {
		double sum = 0.0, whole = 0.0;
		for (int q = 0; q < 2000; ++q) {
			const double y = (q + 0.5) * CONE_H / 2000.0;
			sum += cone_area(y) * g.at(y);
			whole += cone_area(y);
		}
		return sum / whole;
	};
	const double before = held(cone);
	for (int hour = 0; hour < 24; ++hour) {
		sediment::galerkin_step(cone, SALT_D, 3600.0, by, cone_area);
		sediment::galerkin_step(even, SALT_D, 3600.0, by, [](double) { return 1.0; });
		sediment::galerkin_step(flat, SALT_D, 3600.0, by);
		CHECK(held(cone) == doctest::Approx(before).epsilon(1e-6)); // (to the check's own 2000 parts; the form keeps it exactly)
	}
	for (const double y : { 0.0, 0.25 * CONE_H, 0.5 * CONE_H, 0.75 * CONE_H, CONE_H }) {
		CHECK(even.at(y) - 1.0 == doctest::Approx(flat.at(y) - 1.0).epsilon(0.01).scale(1e-5));
	}
}

TEST_CASE("sediment shapes: a salt spun a day in a conical tube's rotor field reads, by the Galerkin's weak form, what Lamm's equation by finite volumes reads; an even column does not (Stage 1041)") {
	const sediment::Sigma by = [](double down, double) { return salt_sigma(down); };
	sediment::Galerkin g = sediment::galerkin_uniform(salt_sigma(0.5 * CONE_H), CONE_H, sediment::GALERKIN_MODES), even = g;
	for (int k = 0; k < 24 * 6; ++k) {
		sediment::galerkin_step(g, SALT_D, 600.0, by, cone_area);
		sediment::galerkin_fit(g); // (its N by the bound, as the kernel's)
		sediment::galerkin_step(even, SALT_D, 600.0, by);
	}
	const std::vector<double> fv = cone_by_volumes(86400.0);
	double structure = 0.0;
	for (const double p : fv) {
		structure = std::max(structure, std::fabs(p - 1.0));
	}
	REQUIRE(structure > 1e-3);
	double most_off = 0.0, even_foot = 0.0;
	for (int i = 0; i < 400; i += 8) {
		const double y = (i + 0.5) * CONE_H / 400.0;
		most_off = std::max(most_off, std::fabs(g.at(y) - fv[static_cast<size_t>(i)]));
	}
	even_foot = even.at(CONE_H) - 1.0;
	MESSAGE("at its foot: by volumes " << fv[399] - 1.0 << ", the weak form " << g.at(CONE_H) - 1.0 << ", an even column " << even_foot << "; at its top "
									  << fv[0] - 1.0 << ", " << g.at(0.0) - 1.0 << "; most apart " << most_off << " of a structure " << structure << "; its modes " << g.a.size());
	CHECK(most_off < 0.05 * structure);
	CHECK(std::fabs(even_foot - (fv[399] - 1.0)) > 0.2 * structure); // (the cone's narrowing gathers at its foot)
}

TEST_CASE("sediment shapes: a rest whose sigma reads no concentration is the same, read once at each depth (Stage 1287)") {
	const sediment::Sigma by = [](double down, double) { return salt_sigma(down); };
	const sediment::Rest each = sediment::equilibrium(CONE_H, by), once = sediment::equilibrium(CONE_H, by, true);
	REQUIRE(each.ln_p.size() == once.ln_p.size());
	for (size_t j = 0; j < each.ln_p.size(); ++j) {
		CHECK(each.ln_p[j] == once.ln_p[j]); // (bit for bit: the same sums, made once)
	}
}

TEST_CASE("sediment shapes: the weak form's matrices, made as a step first needs them, read the same as made at once, linear or not (Stage 1287)") {
	const double sb = salt_sigma(0.5 * CONE_H), per = SALT_S * OMEGA2 / SALT_D;
	const sediment::Linear linear{ salt_sigma(0.0), per };
	const sediment::Sigma by = [](double down, double) { return salt_sigma(down); };
	const sediment::Sigma stiff = [](double down, double p) { return salt_sigma(down) * (1.0 + 0.1 * p); };
	for (const bool dilute : { true, false }) {
		const sediment::Sigma &sigma = dilute ? by : stiff;
		const sediment::Linear *lin = dilute ? &linear : nullptr;
		sediment::Galerkin ten = sediment::galerkin_uniform(sb, CONE_H, 10);
		sediment::galerkin_step(ten, SALT_D, 600.0, sigma, cone_area, lin); // (a weak form out of the step's matrices for ten modes)
		const std::vector<double> start = ten.a;
		sediment::Galerkin fresh = sediment::galerkin_uniform(sb, CONE_H, 10), grown = sediment::galerkin_uniform(sb, CONE_H, 6);
		fresh.a = start;
		sediment::galerkin_step(grown, SALT_D, 600.0, sigma, cone_area, lin); // (its form made for six modes)
		grown.a = start;
		const std::vector<double> areas = sediment::weak_areas(CONE_H, cone_area);
		sediment::Galerkin made = ten;
		made.a = start;
		double whole_made = 0.0, whole_part = 0.0;
		CHECK(sediment::galerkin_held(made, areas, whole_made) == sediment::galerkin_held(grown, areas, whole_part)); // (six modes' entries made, ten read)
		sediment::galerkin_step(fresh, SALT_D, 600.0, sigma, cone_area, lin);
		sediment::galerkin_step(grown, SALT_D, 600.0, sigma, cone_area, lin); // (the same form, its entries for ten made now)
		REQUIRE(fresh.a.size() == grown.a.size());
		for (size_t m = 0; m < fresh.a.size(); ++m) {
			CHECK(fresh.a[m] == grown.a[m]);
		}
		double whole_fresh = 0.0, whole_grown = 0.0;
		CHECK(sediment::galerkin_held(fresh, areas, whole_fresh) == sediment::galerkin_held(grown, areas, whole_grown));
	}
}
