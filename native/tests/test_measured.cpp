// Measured kinetics (GAME_SPEC §7, Stage 23): each rate against its source, at the source's own
// conditions; the transport step from measured diffusion and water's viscosity.
#include "chem/conduit.hpp"
#include "chem/builtin_ids.hpp"
#include "tables.hpp"
#include "chem/optics.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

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

const Reaction &reaction(int index) {
	return builtin_reactions()[static_cast<size_t>(index)];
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

// a within rel of b, as a share of b (doctest's Approx has a scale of 1: useless for rates of 1e-5)
bool near(double a, double b, double rel) {
	return b != 0.0 && std::abs(a / b - 1.0) < rel;
}

double affinity_of(const Cell &c, const Reaction &r, double kelvin) {
	bool defined = false;
	const double a = affinity(builtin_species(), c.state, r.terms(), kelvin, defined);
	REQUIRE(defined);
	return a;
}

// the model's saturation of the pentahydrate in pure water, mol/kg
double saturation(double kelvin) {
	const Reaction &r = reaction(builtin::reaction::pentahydrate_crystallization);
	double lo = 0.05, hi = 8.0;
	for (int i = 0; i < 40; ++i) {
		const double middle = 0.5 * (lo + hi);
		Cell c;
		c.put(builtin::copper_sulfate_aq, middle);
		c.state = testing::settled(c.state, kelvin); // at its hydrolysis (Stage 63)
		(affinity_of(c, r, kelvin) > 0.0 ? hi : lo) = middle;
	}
	return 0.5 * (lo + hi);
}

// the volume of a kilogram of water, m^3, as the model has it
double litres_of_water() {
	return 1.0 / 0.018015 * builtin_species().species(builtin::water).molar_volume;
}

} // namespace

TEST_CASE("measured: water's viscosity, and the ions' diffusion as they move together (Stage 23)") {
	const SpeciesTable &t = builtin_species();
	// the table's own points (IAPWS 2008, NIST Chemistry WebBook at 0.5 MPa), and between them in the logarithm
	CHECK(near(solvent_viscosity(t, 298.15), 0.88997e-3, 1e-9));
	CHECK(near(solvent_viscosity(t, 373.15), 0.28169e-3, 1e-9));
	CHECK(near(solvent_viscosity(t, 308.15), std::sqrt(0.79721e-3 * 0.65278e-3), 1e-9));
	CHECK(near(solvent_viscosity(t, 318.15), 0.59584e-3, 0.005)); // 45 C, from the WebBook apart
	CHECK(solvent_viscosity(t, 250.0) == solvent_viscosity(t, 270.0)); // held beyond the ends
	CHECK(solvent_viscosity(t, 600.0) == solvent_viscosity(t, 423.15));
	// Nernst-Hartley: (|z+| + |z-|) D+ D- / (|z+| D+ + |z-| D-), Li and Gregory's ions at 25 C
	const double cu = 7.33e-10, so4 = 1.07e-9, h = 9.31e-9;
	CHECK(near(diffusion(t, builtin::copper_sulfate_aq, 298.15), 4.0 * cu * so4 / (2.0 * cu + 2.0 * so4), 1e-12));
	CHECK(near(diffusion(t, builtin::sulfuric_acid_aq, 298.15), 3.0 * h * so4 / (1.0 * h + 2.0 * so4), 1e-12));
	// Stokes-Einstein: as T / viscosity; Stage 65: an ion's as T / viscosity^p, Walden's rule with its exponent (0.87,
	// H+'s 0.61: test_conductivity.cpp holds them to the KCl standards and HCl's limiting conductance)
	CHECK(diffusion(t, builtin::copper_sulfate_aq, 333.15) / diffusion(t, builtin::copper_sulfate_aq, 298.15) ==
			doctest::Approx(333.15 / 298.15 * std::pow(0.88997 / 0.46613, 0.87)).epsilon(1e-9));
	CHECK(ion_diffusion(t, 0, 333.15) / ion_diffusion(t, 0, 298.15) == doctest::Approx(333.15 / 298.15 * std::pow(0.88997 / 0.46613, 0.61)).epsilon(1e-9));
	CHECK(t.solution().ions[0].name == "H+1");
	// what is not dissolved, or whose particles have no coefficient, has none: transport puts no limit on it
	CHECK(diffusion(t, builtin::water, 298.15) == 0.0);
	const SpeciesTable &neutral = testing::with_neutral_solute();
	CHECK(diffusion(neutral, neutral.find("urea_aq"), 298.15) == 0.0);
}

TEST_CASE("measured: copper oxide dissolves at Majima's rate, half order in the acid, controlled at its surface (Stage 23)") {
	// 2.5e-7 mol/cm2/min in 0.2 M sulfuric acid at 25 C (Nicol and Akilan 2018, Table 4, citing Majima et al.
	// 1980), half order in the acid; the rate does not depend on agitation. (Stage 63: the model's law is in the free
	// hydrogen ions, refitted to give the source's in the acid: docs/DATA_SOURCES.md)
	const Reaction &r = reaction(builtin::reaction::copper_oxide_dissolution);
	const auto steps_at = [&](double acid, double dissipation) {
		Cell c;
		c.put(builtin::sulfuric_acid_aq, acid).put(builtin::copper_oxide, 0.01, 240000000); // grains of 10 um
		c.state = testing::settled(c.state, 298.15); // the acid at its bisulfate (Stage 63: the rate is the free ions')
		return surface_steps(builtin_species(), c.state, r, 298.15, affinity_of(c, r, 298.15), dissipation);
	};
	const SurfaceSteps still = steps_at(0.2, 0.0);
	CHECK(near(still.surface, 2.5e-7 * 1e4 / 60.0, 0.002));
	CHECK(near(steps_at(0.8, 0.0).surface / still.surface, 2.0, 0.002));
	REQUIRE(still.transported);
	CHECK(still.transport > 100.0 * still.surface); // the acid reaches the grains far faster than they use it
	CHECK(steps_at(0.2, 1.0).both / still.both < 1.01); // so stirring hardly matters (1 W/kg: hard stirring, Stage 57)
	CHECK(near(still.both, 1.0 / (1.0 / still.surface + 1.0 / still.transport), 1e-12));
}

TEST_CASE("measured: magnesium oxide dissolves in acid at Segall's rate, half order in the hydrogen ions (Stage 786)") {
	// 1.2e-4 mol/m2/s at pH 1 and 30 C (Segall, Smart and Turner 1978, as Fedorockova and Raschman 2006 tabulate it),
	// half order in the hydrogen ions, 57 kJ/mol (Bugajski and Gamsjager 1986): docs/DATA_SOURCES.md
	const Reaction &r = reaction(builtin::reaction::magnesium_oxide_dissolution);
	const auto steps_at = [&](double acid, double kelvin) {
		Cell c;
		c.put(builtin::hydrogen_ion, acid).put(builtin::chloride_ion, acid).put(builtin::magnesium_oxide, 0.01, 240000000); // grains of 10 um
		return surface_steps(builtin_species(), c.state, r, kelvin, affinity_of(c, r, kelvin), 0.0);
	};
	const SurfaceSteps at = steps_at(0.1, 303.15);
	MESSAGE("MgO at pH 1, 30 C: " << at.surface << " mol/m2/s; transport " << at.transport);
	CHECK(near(at.surface, 1.2e-4, 0.01));
	CHECK(near(steps_at(0.4, 303.15).surface / at.surface, 2.0, 0.01)); // half order
	CHECK(near(steps_at(0.1, 313.15).surface / at.surface, std::exp(57000.0 / GAS_CONSTANT * (1.0 / 303.15 - 1.0 / 313.15)), 0.01));
	REQUIRE(at.transported);
	CHECK(near(at.both, 1.0 / (1.0 / at.surface + 1.0 / at.transport), 1e-12));
	// in water the oxide barely goes: its hydrogen ions a ten-millionth, a thousandth of the rate in 0.1 M acid
	CHECK(steps_at(1e-7, 303.15).surface < 2e-3 * at.surface);
}

TEST_CASE("measured: the pentahydrate grows at Tanimoto's surface rate, in series with transport to it (Stage 23)") {
	// Tanimoto, Kobayashi and Fujita 1963, Table 1: the surface step N = kr (C - C_s), kr in m/h, in series with
	// mass transfer (1/K = 1/kd + 1/kr); seeds of -28+32 mesh, about half a millimetre
	const struct {
		double celsius, kr;
	} rows[] = { { 20.0, 0.030 }, { 30.0, 0.063 }, { 40.0, 0.120 } };
	const Reaction &r = reaction(builtin::reaction::pentahydrate_crystallization);
	for (const auto &row : rows) {
		CAPTURE(row.celsius);
		const double kelvin = row.celsius + 273.15, ms = saturation(kelvin), m = 1.01 * ms;
		Cell c;
		c.put(builtin::copper_sulfate_aq, m).put(builtin::copper_sulfate_pentahydrate, 0.001, 1400); // 1400 crystals of 0.53 mm
		c.state = testing::settled(c.state, kelvin); // at its hydrolysis, as the saturation is (Stage 63)
		const SurfaceSteps still = surface_steps(builtin_species(), c.state, r, kelvin, affinity_of(c, r, kelvin), 0.0);
		const double gap = (m - ms) / litres_of_water(); // mol/m^3
		CHECK(near(still.surface, row.kr / 3600.0 * gap, 0.03));
		// transport: Sh = 2 at rest, the measured diffusion, the gap to the model's own saturation
		const double d = particle_diameter(builtin_species(), c.state, builtin::copper_sulfate_pentahydrate);
		CHECK(near(d, 0.53e-3, 0.02));
		REQUIRE(still.transported);
		CHECK(near(still.transport, 2.0 * diffusion(builtin_species(), builtin::copper_sulfate_aq, kelvin) / d * gap, 0.02));
		CHECK(near(still.both, 1.0 / (1.0 / still.surface + 1.0 / still.transport), 1e-12));
		// stirred at 0.1 W/kg (Stage 57): Sano, Yamaguchi and Adachi's Sh = 2 + 0.4 (eps d^4 / nu^3)^(1/4) Sc^(1/3)
		const SurfaceSteps stirred = surface_steps(builtin_species(), c.state, r, kelvin, affinity_of(c, r, kelvin), 0.1);
		double rho = 0.0; // (Stage 67: the solution's density at its temperature)
		REQUIRE(liquid_density(builtin_species(), c.state, kelvin, rho));
		const double nu = solvent_viscosity(builtin_species(), kelvin) / rho;
		const double dc = diffusion(builtin_species(), builtin::copper_sulfate_aq, kelvin);
		const double sano = 2.0 + 0.4 * std::pow(0.1 * std::pow(d, 4.0) / (nu * nu * nu), 0.25) * std::cbrt(nu / dc);
		CHECK(near(stirred.transport, sano / 2.0 * still.transport, 1e-9));
		CHECK(stirred.surface == still.surface); // stirring brings the salt, and does not change the surface's own step
		CHECK(stirred.both > still.both);
		MESSAGE(row.celsius << " C: surface " << still.surface << ", transport " << still.transport << " mol/m2/s; stirred " << stirred.both / still.both << " times faster");
	}
}

TEST_CASE("measured: a crystal in water dissolves by transport, read from one quantum when none is dissolved yet (Stage 23)") {
	const Reaction &r = reaction(builtin::reaction::pentahydrate_crystallization);
	Cell c;
	c.put(builtin::copper_sulfate_pentahydrate, 0.001, 1400);
	const double a = affinity_of(c, r, 298.15); // -infinity: none of the salt is dissolved
	CHECK(a < 0.0);
	const SurfaceSteps steps = surface_steps(builtin_species(), c.state, r, 298.15, a, 0.0);
	REQUIRE(steps.transported);
	CHECK(near(steps.both, steps.transport, 0.01)); // (Stage 57) dissolving, its surface a thousand times growth's: transport's pace
	// the gap is the whole saturation: transport carries it away as from a solution with none
	const double d = particle_diameter(builtin_species(), c.state, builtin::copper_sulfate_pentahydrate);
	const double saturated = saturation(298.15) / litres_of_water();
	CHECK(near(steps.transport, 2.0 * diffusion(builtin_species(), builtin::copper_sulfate_aq, 298.15) / d * saturated, 0.01));
	CHECK(steps.both > 0.0);
	MESSAGE("dissolving into pure water: transport " << steps.transport << " mol/m2/s, against " << 2.0 * diffusion(builtin_species(), builtin::copper_sulfate_aq, 298.15) / d * saturated << " from the saturation");
}

TEST_CASE("measured: a stirred crystal dissolves by transport at Sano's Sherwood number, many times a still one's (Stage 57)") {
	// Sano, Yamaguchi and Adachi 1974 (J. Chem. Eng. Japan 7, 255): particles of 60 to 1100 um, dissolving granules
	// among them, in stirred vessels: Sh = 2 + 0.4 (eps d^4 / nu^3)^(1/4) Sc^(1/3), within 31 %; at rest, 2
	const Reaction &r = reaction(builtin::reaction::pentahydrate_crystallization);
	Cell c;
	c.put(builtin::copper_sulfate_pentahydrate, 0.001, 1400); // 0.53 mm, into pure water
	const double a = affinity_of(c, r, 298.15), d = particle_diameter(builtin_species(), c.state, builtin::copper_sulfate_pentahydrate);
	const SurfaceSteps still = surface_steps(builtin_species(), c.state, r, 298.15, a, 0.0);
	const double nu = solvent_viscosity(builtin_species(), 298.15) / liquid_density(builtin_species(), c.state);
	const double dc = diffusion(builtin_species(), builtin::copper_sulfate_aq, 298.15);
	for (const double eps : { 0.01, 0.1, 1.0 }) { // W/kg: a gentle stir, a beaker's magnetic stirrer, hard
		CAPTURE(eps);
		const SurfaceSteps stirred = surface_steps(builtin_species(), c.state, r, 298.15, a, eps);
		const double sh = 2.0 + 0.4 * std::pow(eps * std::pow(d, 4.0) / (nu * nu * nu), 0.25) * std::cbrt(nu / dc);
		CHECK(near(stirred.both, stirred.transport, 0.02));
		CHECK(near(stirred.transport / still.transport, sh / 2.0, 1e-9));
		MESSAGE(eps << " W/kg: Sh " << sh);
	}
	CHECK(near(liquid_density(builtin_species(), c.state), 997.0, 0.003));
}

TEST_CASE("measured: malachite at Koga's isothermal run: nearly all gone after 589 minutes at 498 K (Stage 23)") {
	// Aoki, Yamamoto and Koga 2021, ESI: the second (main) step, Ea 147.6 kJ/mol, A 6.05e11 /s; at 498 K,
	// alpha = 0.99 after 589 min
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("pan");
	const CellId bath = b.add_reservoir("furnace", 498.0);
	b.add_edge(cell, bath, PHASES_NONE, 1e6);
	b.set_amount(cell, builtin::malachite, Amount{ quanta(1e-6) }).set_amount(cell, builtin::glass, Amount{ quanta(100.0) });
	b.set_amount(cell, builtin::nitrogen, Amount{ quanta(1.0) }).set_temperature(cell, 498.0);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_step_seconds(1.0);
	const double n0 = sim.world().amount(cell, builtin::malachite).mol();
	for (int s = 0; s < 589 * 60; ++s) {
		sim.step();
	}
	const double alpha = 1.0 - sim.world().amount(cell, builtin::malachite).mol() / n0;
	CHECK(alpha >= 0.99);
	CHECK(near(alpha, 1.0 - std::exp(-6.05e11 * std::exp(-147600.0 / (GAS_CONSTANT * 498.0)) * 589.0 * 60.0), 1e-4));
	MESSAGE("alpha after 589 min at 498 K: " << alpha);
}

TEST_CASE("measured: each dehydration's rate at its DTG peak is the first-order peak condition at 10 C/min (Stage 23)") {
	// Yu 2007, Table 2: DTG peaks at 363.14, 393.39 and 529.08 K at 10 C/min; at a first-order peak,
	// k(Tp) = beta Ea / (R Tp^2) (Kissinger). Ea: Cheng et al. 2019, whose own fits print log10 A of 8.40,
	// 13.23 and 15.09: within a factor of 1.3, 1.5 and 5.1 of these.
	const struct {
		int reaction;
		double peak, cheng_log_a;
	} rows[] = { { builtin::reaction::pentahydrate_dehydration, 363.14, 8.40 }, { builtin::reaction::trihydrate_dehydration, 393.39, 13.23 },
		{ builtin::reaction::monohydrate_dehydration, 529.08, 15.09 } };
	for (const auto &row : rows) {
		const Kinetics &k = reaction(row.reaction).kinetics();
		CAPTURE(row.peak);
		const double rate = k.prefactor * std::exp(-k.activation / (GAS_CONSTANT * row.peak));
		CHECK(near(rate, 10.0 / 60.0 * k.activation / (GAS_CONSTANT * row.peak * row.peak), 1e-3));
		CHECK(std::abs(std::log10(k.prefactor) - row.cheng_log_a) < std::log10(5.2));
	}
}

TEST_CASE("measured: the pentahydrate's first crystal appears at Sheng's induction times (Stage 23)") {
	// Sheng 2012 (PhD thesis, Leeds), Table 5.2: a litre saturated at 30 C, held at 26, 27 and 28 C (S = 1.080,
	// 1.058, 1.036 by concentration), first crystals after 6120-7200, 10600-20000 and 68000-84000 s. The fit counts
	// each as one nucleus in 0.98 kg of water at the geometric mean time (least squares): a lower bound. The first
	// crystal must appear inside each measured range.
	const struct {
		double celsius, s, first, last;
	} rows[] = { { 26.0, 1.080, 6120.0, 7200.0 }, { 27.0, 1.058, 10600.0, 20000.0 }, { 28.0, 1.036, 68000.0, 84000.0 } };
	const double thirty = saturation(303.15);
	for (const auto &row : rows) {
		CAPTURE(row.celsius);
		const double kelvin = row.celsius + 273.15, ms = saturation(kelvin);
		// the model's own supersaturation of Sheng's solution, against Sheng's
		CHECK(near(thirty / ms, row.s, 0.004));
		World::Builder b(builtin_species());
		const CellId cell = b.add_cell("flask");
		const CellId bath = b.add_reservoir("bath", kelvin);
		b.add_edge(cell, bath, PHASES_NONE, 1e6);
		const double water = 0.98 / 0.018015;
		b.set_amount(cell, builtin::water, Amount{ quanta(water) }).set_amount(cell, builtin::copper_sulfate_aq, Amount{ quanta(row.s * ms * 0.98) });
		b.set_temperature(cell, kelvin);
		std::string why;
		auto world = b.build(&why);
		REQUIRE_MESSAGE(world.has_value(), why);
		Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
		const double step = 10.0;
		sim.set_step_seconds(step);
		double seen = 0.0;
		for (int s = 1; s <= 12000 && seen == 0.0; ++s) {
			sim.step();
			if (sim.world().particles(cell, builtin::copper_sulfate_pentahydrate) > 0) {
				seen = s * step;
			}
		}
		REQUIRE(seen > 0.0);
		CHECK(seen >= row.first);
		CHECK(seen <= row.last);
		MESSAGE(row.celsius << " C: the first crystal after " << seen << " s (Sheng: " << row.first << "-" << row.last << " s)");
	}
}

TEST_CASE("measured: the copper sulfate standard's absorbancy is NBS Circular 484's, through the model's own spectrum (Stage 23)") {
	// Gibson 1949, Table 4: 20.000 g CuSO4.5H2O and 10.0 ml H2SO4 a litre (0.07986 mol/L of copper), 10.00 mm, 25 C;
	// the published absorbancy As every 10 nm, 380-750 nm (transcribed here apart from data/optics)
	const double as[] = { 0.0035, 0.0028, 0.0023, 0.0019, 0.0016, 0.0014, 0.0012, 0.0011, 0.0011, 0.0012, 0.0014, 0.0018, 0.0026,
		0.0038, 0.0055, 0.0079, 0.0111, 0.0155, 0.0216, 0.0292, 0.039, 0.0518, 0.068, 0.0885, 0.1125, 0.143, 0.18, 0.224, 0.274,
		0.332, 0.392, 0.459, 0.527, 0.592, 0.656, 0.715, 0.768, 0.817 };
	const optics::Spectrum &salt = optics::spectrum(builtin::copper_ion);
	REQUIRE(optics::kind(builtin::copper_ion) == optics::Kind::Absorb);
	const double molar = 0.07986, cm = 1.0;
	for (int i = 0; i < 38; ++i) {
		const int nm = 380 + 10 * i;
		CAPTURE(nm);
		CHECK(near(salt[static_cast<size_t>(nm - 380)] * molar * cm, as[i], 2e-4));
	}
	// between the rows, straight (650 and 660 nm)
	CHECK(near(salt[275] * molar, 0.5 * (0.224 + 0.274), 2e-4));
	// 760-780 nm: straight from NBS's 750 nm to Davenet et al.'s 12.05 L/mol/cm at 790 nm (interpolated, not measured)
	CHECK(near(salt[400], 0.817 / molar + (12.05 - 0.817 / molar) * 30.0 / 40.0, 2e-4));
}

TEST_CASE("measured: malachite reflects as the USGS library's GDS801, through the model's own spectrum (Stage 23)") {
	// splib07a Record 18922, 'Malachite GDS801 synthetic', absolute reflectance (transcribed here apart from data/optics)
	const struct {
		int nm;
		double reflectance;
	} rows[] = { { 380, 0.08832 }, { 450, 0.30105 }, { 520, 0.40302 }, { 600, 0.24569 }, { 650, 0.16524 }, { 700, 0.13033 }, { 780, 0.10932 } };
	const optics::Spectrum &m = optics::spectrum(builtin::malachite);
	REQUIRE(optics::kind(builtin::malachite) == optics::Kind::Reflect);
	for (const auto &row : rows) {
		CAPTURE(row.nm);
		CHECK(near(m[static_cast<size_t>(row.nm - 380)], row.reflectance, 1e-6));
	}
	// its one peak, near 520 nm as other samples have it: green
	size_t peak = 0;
	for (size_t i = 0; i < m.size(); ++i) {
		peak = m[i] > m[peak] ? i : peak;
	}
	CHECK(peak + 380 >= 510);
	CHECK(peak + 380 <= 530);
}

TEST_CASE("measured: sand reflects as the USGS library's Ottawa quartz sand, each of its channels at its own wavelength (Stage 1811)") {
	// splib07a Record 9302, 'Quartz GDS74 Sand Ottawa', Beckman (BECKc), absolute reflectance: at every 10 nm from 380 to 780,
	// the two channels about it, each at its own wavelength (splib07a_Wavelengths_BECK_Beckman_0.2-3.0_microns), transcribed
	// here apart from data/optics; worked out here again straight between them, and the model's row there held to it within
	// 1e-5
	const struct {
		int nm;
		double nm_a, a, nm_b, b;
	} rows[] = {
		{ 380, 378.60, 0.31257, 381.10, 0.31745 }, { 390, 389.10, 0.32678, 391.10, 0.33016 }, { 400, 399.10, 0.33842, 401.10, 0.34192 },
		{ 410, 409.10, 0.34736, 411.10, 0.34977 }, { 420, 418.80, 0.35514, 421.80, 0.35777 }, { 430, 427.80, 0.36291, 430.80, 0.36699 },
		{ 440, 439.80, 0.37502, 442.80, 0.37769 }, { 450, 448.80, 0.38164, 451.30, 0.38300 }, { 460, 459.30, 0.38459, 461.30, 0.38576 },
		{ 470, 469.30, 0.38819, 471.30, 0.38907 }, { 480, 479.30, 0.39317, 481.30, 0.39417 }, { 490, 489.30, 0.39766, 491.30, 0.39845 },
		{ 500, 499.30, 0.40459, 501.30, 0.40590 }, { 510, 509.30, 0.41233, 511.30, 0.41303 }, { 520, 519.30, 0.41951, 521.30, 0.42238 },
		{ 530, 529.30, 0.42730, 531.30, 0.42826 }, { 540, 539.30, 0.43464, 541.30, 0.43661 }, { 550, 549.30, 0.44147, 551.30, 0.44238 },
		{ 560, 559.30, 0.44677, 561.30, 0.44762 }, { 570, 569.30, 0.45263, 571.30, 0.45359 }, { 580, 579.30, 0.45829, 581.30, 0.45986 },
		{ 590, 589.30, 0.46438, 591.30, 0.46424 }, { 600, 599.30, 0.46588, 601.10, 0.46593 }, { 610, 609.10, 0.46827, 610.70, 0.46928 },
		{ 620, 618.70, 0.47116, 620.30, 0.47205 }, { 630, 629.90, 0.47561, 631.70, 0.47669 }, { 640, 639.70, 0.47820, 641.70, 0.47999 },
		{ 650, 649.70, 0.48166, 651.70, 0.48382 }, { 660, 659.70, 0.48738, 661.70, 0.49101 }, { 670, 667.70, 0.49188, 670.20, 0.49297 },
		{ 680, 679.20, 0.49603, 682.20, 0.49841 }, { 690, 688.20, 0.50094, 691.20, 0.50205 }, { 700, 697.20, 0.50409, 700.20, 0.50562 },
		{ 710, 710.00, 0.50858, 712.00, 0.50967 }, { 720, 720.00, 0.51398, 722.00, 0.51387 }, { 730, 730.00, 0.51893, 732.00, 0.51951 },
		{ 740, 738.00, 0.52238, 740.00, 0.52395 }, { 750, 748.00, 0.52830, 750.50, 0.52855 }, { 760, 759.50, 0.53317, 762.50, 0.53377 },
		{ 770, 768.50, 0.53741, 771.50, 0.53982 }, { 780, 777.50, 0.54010, 781.00, 0.54337 },
	};
	const optics::Spectrum &s = optics::spectrum(builtin::quartz);
	REQUIRE(optics::kind(builtin::quartz) == optics::Kind::Reflect);
	for (const auto &row : rows) {
		CAPTURE(row.nm);
		const double want = row.a + (row.b - row.a) * (row.nm - row.nm_a) / (row.nm_b - row.nm_a);
		CHECK(std::abs(s[static_cast<size_t>(row.nm - 380)] - want) < 1e-5); // (the table written to five places)
	}
	// a pale sand, rising from the blue to the red (its blue a little taken in), under half of the light at 550 nm and past
	// it in the red
	for (size_t i = 10; i < s.size(); i += 10) {
		CHECK(s[i] >= s[i - 10] - 0.005);
	}
	CHECK(s[400] - s[0] > 0.15);
	CHECK(s[170] < 0.5);
	CHECK(s[400] > 0.5);
	CHECK(s[400] < 0.56);
}

TEST_CASE("measured: pink rock salt reflects as table salt's grains holding hematite as the USGS library's 2 % mixture has it, by Kubelka and Munk (Stage 1805)") {
	// splib07a Record 12536, 'Hematite.02+Quartz.98 GDS76' (2 wt% hematite GDS27 in pure crystal quartz under 250 um),
	// Beckman, absolute reflectance, straight between its two channels about each wavelength (transcribed here apart from
	// data/optics). Worked out here again: F = (1 - R)^2 / 2R; hematite's own F at 2 %, the mixture's less its matrix's
	// (taken as the salt's 0.85); in the salt, at its mass share (one Fe2O3, 159.69 g/mol, to 12,000 NaCl, 58.443) and by
	// its grains' weaker scattering, 1000 um over 250 um (S as 1/D); R back from F
	const struct {
		int nm;
		double mixture;
	} rows[] = { { 400, 0.24959 }, { 450, 0.24158 }, { 500, 0.24430 }, { 550, 0.26453 }, { 580, 0.39125 }, { 600, 0.51179 }, { 650, 0.59597 }, { 700, 0.66721 }, { 750, 0.71902 } };
	const auto f = [](double r) { return (1.0 - r) * (1.0 - r) / (2.0 * r); };
	const auto back = [](double k) { return 1.0 + k - std::sqrt(k * (k + 2.0)); };
	const double share = 159.69 / (12000.0 * 58.443 + 159.69);
	const double grain_um = std::cbrt(6.0 * (6.5 / 5720.0) / 2.17 / 3.14159265358979) * 1e4;
	REQUIRE(grain_um == doctest::Approx(1000.0).epsilon(0.01));
	const optics::Spectrum &s = optics::spectrum(builtin::pink_rock_salt);
	REQUIRE(optics::kind(builtin::pink_rock_salt) == optics::Kind::Reflect);
	for (const auto &row : rows) {
		CAPTURE(row.nm);
		const double want = back(f(0.85) + share * (f(row.mixture) - f(0.85)) / 0.02 * grain_um / 250.0);
		CHECK(near(s[static_cast<size_t>(row.nm - 380)], want, 1e-4));
	}
	// hematite's shape: the blue and green taken, the red kept (table salt's 0.85 its ceiling)
	CHECK(s[70] < s[220] - 0.08);
	CHECK(s[320] < 0.85);
}

// ---- the long-wave infrared, 8-14 um (GAME_SPEC §12.1, Stage 46): each value at its source's own conditions

namespace {
// a grey body's band emissivity at normal incidence from its n + ik (opaque: what is not reflected is emitted),
// weighed by a black body at `kelvin` over the sensor's band
double band_emissivity(const optics::LwirSpectrum &n, const optics::LwirSpectrum &k, double kelvin) {
	double emitted = 0.0, all = 0.0;
	for (int i = 0; i < optics::LWIR_COUNT; ++i) {
		const double b = optics::planck(optics::lwir_nm(i), kelvin);
		emitted += b * (1.0 - optics::normal_reflectance(n[static_cast<size_t>(i)], k[static_cast<size_t>(i)]));
		all += b;
	}
	return emitted / all;
}
} // namespace

TEST_CASE("measured: water's long-wave index is Hale and Querry's at 10 um, and it is opaque in a hundredth of a millimetre (Stage 46)") {
	const SpeciesId water = builtin_species().find("water");
	const optics::LwirSpectrum *n = optics::lwir_n(water), *k = optics::lwir_k(water);
	REQUIRE(n != nullptr);
	REQUIRE(k != nullptr);
	const size_t at = (10000 - optics::LWIR_FIRST_NM) / optics::LWIR_STEP_NM;
	CHECK((*n)[at] == doctest::Approx(1.218).epsilon(1e-12)); // Hale and Querry, Appl. Opt. 12, 555 (1973), at 10.0 um
	CHECK((*k)[at] == doctest::Approx(0.0508).epsilon(1e-12));
	CHECK((*k)[(12000 - optics::LWIR_FIRST_NM) / optics::LWIR_STEP_NM] == doctest::Approx(0.199).epsilon(1e-12));
	// 4 pi k / wavelength: 638 per cm at 10 um, so 0.1 mm of water passes e^-6.4
	CHECK(optics::absorption_per_cm((*k)[at], 10000.0) == doctest::Approx(638.37).epsilon(1e-4));
	// its emissivity over the band: at least Fluke's table's 0.93 for water (a guide: theirs is not at normal incidence)
	const double e = band_emissivity(*n, *k, 295.0);
	CHECK(e >= 0.93);
	CHECK(e < 1.0);
}

TEST_CASE("measured: glass's long-wave reflectance peaks as Kitamura's fused silica does, in its Reststrahlen band (Stage 46)") {
	const SpeciesId glass = builtin_species().find("glass");
	const optics::LwirSpectrum *n = optics::lwir_n(glass), *k = optics::lwir_k(glass);
	REQUIRE(n != nullptr);
	REQUIRE(k != nullptr);
	double most = 0.0, at_nm = 0.0;
	for (int i = 0; i < optics::LWIR_COUNT; ++i) {
		const double r = optics::normal_reflectance((*n)[static_cast<size_t>(i)], (*k)[static_cast<size_t>(i)]);
		if (r > most) {
			most = r;
			at_nm = optics::lwir_nm(i);
		}
	}
	// Kitamura, Pilon and Jonasz, Appl. Opt. 46, 8118 (2007), fitted to Popova et al. (1972): n 0.45931, k 1.9693 at
	// 8929.5 nm, a normal reflectance of 0.6942, the band's most
	CHECK(most == doctest::Approx(0.6942).epsilon(0.01));
	CHECK(std::fabs(at_nm - 8929.5) <= optics::LWIR_STEP_NM);
	// opaque: a micrometre at the peak absorbs nearly everything, and a vessel's millimetre of wall all of it
	const size_t at = (9000 - optics::LWIR_FIRST_NM) / optics::LWIR_STEP_NM;
	CHECK(optics::absorption_per_cm((*k)[at], 9000.0) > 1e4);
	CHECK(optics::absorption_per_cm((*k)[(11000 - optics::LWIR_FIRST_NM) / optics::LWIR_STEP_NM], 11000.0) > 1e3);
	// its emissivity over the band, within 0.1 of Fluke's table's 0.85 for plate glass (a soda-lime glass, not silica)
	CHECK(std::fabs(band_emissivity(*n, *k, 295.0) - 0.85) < 0.1);
	// the index the pass bends by gives the same reflectance at normal incidence
	for (int i = 0; i < optics::LWIR_COUNT; ++i) {
		const double nn = (*n)[static_cast<size_t>(i)], kk = (*k)[static_cast<size_t>(i)], m = optics::effective_index(nn, kk);
		CHECK(m >= 1.0);
		CHECK(optics::normal_reflectance(m, 0.0) == doctest::Approx(optics::normal_reflectance(nn, kk)).epsilon(1e-12));
	}
}

TEST_CASE("measured: each long-wave emissivity is its table's: Fluke's for plastics, rubber, glass and oxidised steel (Stage 46)") {
	// Fluke Process Instruments, emissivity of non-metals and of metals, 8-14 um (a guide)
	for (const char *plastic : { "timer_face", "monitor_face", "part_face", "wire", "cap_plastic", "viewer_case", "probe_cable" }) {
		CAPTURE(plastic);
		CHECK(optics::lwir_emissivity(plastic).value_or(-1.0) == 0.95); // plastic, opaque
	}
	CHECK(optics::lwir_emissivity("rubber").value_or(-1.0) == 0.95);
	CHECK(optics::lwir_emissivity("lamp_glass").value_or(-1.0) == 0.85); // glass, plate
	const double steel = optics::lwir_emissivity("burner_metal").value_or(-1.0);
	CHECK(steel >= 0.7); // steel, oxidised: 0.7 to 0.9
	CHECK(steel <= 0.9);
	CHECK(optics::lwir_emissivity("bench_plate").value_or(-1.0) == 0.93); // (Stage 265) the floor, a painted plate: paint, 0.93 (Fluke 64 Max's table)
	CHECK(!optics::lwir_emissivity("no such thing").has_value());
}

TEST_CASE("measured: Planck's law at 10 um and 300 K, and the band's signal as its integral (Stage 46)") {
	// a black body at 300 K, 10 um: 9.924 W / m2 / sr / um
	CHECK(optics::planck(10000.0, 300.0) == doctest::Approx(9.924e-3).epsilon(1e-3));
	// the closed form against the integral itself (Simpson's rule at a nanometre)
	for (const double kelvin : { 230.0, 295.0, 373.15, 900.0, 2200.0 }) {
		CAPTURE(kelvin);
		double sum = 0.0;
		for (int i = 0; i <= 6000; ++i) {
			sum += optics::planck(8000.0 + i, kelvin) * (i == 0 || i == 6000 ? 1.0 : i % 2 == 1 ? 4.0 : 2.0) / 3.0;
		}
		CHECK(optics::band_signal(kelvin) == doctest::Approx(sum).epsilon(1e-9));
	}
}

TEST_CASE("measured: a camera's temperature from its signal round-trips to a millikelvin, any emissivity, any reflection (Stage 46)") {
	for (double kelvin = 230.0; kelvin <= 2500.0; kelvin *= 1.37) {
		for (const double e : { 0.1, 0.5, 0.95, 1.0 }) {
			for (const double reflected : { 250.0, 295.0, 330.0 }) {
				CAPTURE(kelvin);
				CAPTURE(e);
				CAPTURE(reflected);
				const double signal = e * optics::band_signal(kelvin) + (1.0 - e) * optics::band_signal(reflected);
				CHECK(std::fabs(optics::brightness_kelvin(signal, e, reflected) - kelvin) < 1e-3);
			}
		}
	}
	// the room's light as the sensor weighs it: shares of its signal, the whole of it 1
	const optics::EnergyTable t = optics::lwir_energy_table(295.0);
	CHECK(t.entry.front().nm == doctest::Approx(8000.0));
	CHECK(t.entry.back().nm == doctest::Approx(14000.0));
	CHECK(t.total.y == 1.0);
	CHECK(t.at(0.5).up_to.y == doctest::Approx(0.5));
	// half the signal of a room at 295 K lies below its median wavelength
	double below = 0.0;
	const double median = t.at(0.5).nm;
	for (double nm = 8000.25; nm < 14000.0; nm += 0.5) {
		below += nm < median ? optics::planck(nm, 295.0) * 0.5 : 0.0;
	}
	CHECK(below / optics::band_signal(295.0) == doctest::Approx(0.5).epsilon(1e-3));
}

TEST_CASE("measured: water's density is Kell's, within IAPWS-IF97's rows (Stage 67)") {
	// Kell 1975, eq. 16 (data/solutions.json's density): air-free water at 1 atm, 0 to 150 C; held to IAPWS-IF97's rows
	// (data/solutions.json's solvent, saturated liquid: at 1 atm to 100 C, above it at its own vapour pressure), to the
	// density's maximum, 999.972 kg/m^3 at 3.98 C, and to the table's 25 C density of water (data/species.json)
	const SpeciesTable &table = builtin_species();
	for (const SolventPoint &row : table.solution().solvent) {
		CAPTURE(row.kelvin);
		CHECK(std::fabs(solvent_density(table, row.kelvin) - row.rho) < (row.kelvin < 373.2 ? 0.1 : 0.3));
	}
	CHECK(solvent_density(table, 277.13) == doctest::Approx(999.972).epsilon(2e-6));
	double slope = 0.0;
	solvent_density(table, 277.13, &slope);
	CHECK(std::fabs(slope) < 1e-3); // its maximum
	CHECK(solvent_density(table, 298.15) == doctest::Approx(1000.0 * 0.997048).epsilon(5e-6));
	CHECK(solvent_density(table, 373.15) == doctest::Approx(958.36).epsilon(2e-5));
}

TEST_CASE("measured: water's compressibility is Kell's, at Jones and Harris's value and within their fit (Stage 88)") {
	// Kell 1975's isothermal compressibility of air-free water at 1 atm (data/solutions.json's compressibility), as
	// Jones and Harris reprint it (J. Res. NIST 97 (1992) 335, eq. 2, 0 to 100 C); held to that paper's own words,
	// "approximately 46.5 parts per million (ppm)/atmosphere at 20 C", and to its authors' fit of Kell's values on
	// ITS-90 (eq. 7, 5 to 40 C, 1/kPa; its stated residual 4.6e-5 of the value)
	const SpeciesTable &table = builtin_species();
	CHECK(compressibility(table, 293.15) * 101325.0 * 1e6 == doctest::Approx(46.5).epsilon(1e-3));
	const double fit[] = { 50.83101e-8, -3.68293e-9, 7.263725e-11, -6.597702e-13, 2.87767e-15 };
	for (const double t : { 5.0, 10.0, 20.0, 25.0, 30.0, 40.0 }) {
		CAPTURE(t);
		double theirs = 0.0;
		for (size_t k = 5; k-- > 0;) {
			theirs = theirs * t + fit[k];
		}
		CHECK(compressibility(table, t + 273.15) == doctest::Approx(theirs * 1e-3).epsilon(2e-4));
	}
	// its least, near 46.5 C (its slope there nought), and its ends: beyond them its value and slope at the end
	double slope = 0.0, curve = 0.0;
	CHECK(compressibility(table, 46.5 + 273.15, &slope) == doctest::Approx(4.415e-10).epsilon(1e-3));
	CHECK(std::fabs(slope) < 2e-14);
	CHECK(compressibility(table, 273.15) == doctest::Approx(50.88496e-11).epsilon(1e-12));
	const double end = compressibility(table, 373.15, &slope, &curve);
	CHECK(compressibility(table, 383.15, nullptr, &curve) == doctest::Approx(end + 10.0 * slope).epsilon(1e-12));
	CHECK(curve == 0.0);
	// its slopes are its own: against a centred difference
	for (const double kelvin : { 280.0, 298.15, 330.0, 370.0 }) {
		CAPTURE(kelvin);
		const double h = 1e-2;
		compressibility(table, kelvin, &slope, &curve);
		double up = 0.0, down = 0.0;
		const double k_up = compressibility(table, kelvin + h, &up), k_down = compressibility(table, kelvin - h, &down);
		CHECK(slope == doctest::Approx((k_up - k_down) / (2.0 * h)).epsilon(1e-6));
		CHECK(curve == doctest::Approx((up - down) / (2.0 * h)).epsilon(1e-6));
	}
}

TEST_CASE("measured: liquid mercury's index is Inagaki's and turns back Smith and Stromberg's share (Stage 78)") {
	// Inagaki, Arakawa and Williams, Phys. Rev. B 23, 5246 (1981): ellipsometry of liquid mercury at room temperature,
	// tabulated at round photon energies (data/optics/media.json's nk_table: the source's own points); its normal
	// reflectance from air, ((n - 1)^2 + k^2) / ((n + 1)^2 + k^2), at each point inside the visible
	const SpeciesId hg = builtin::mercury;
	const optics::Spectrum &n = optics::refractive_index(hg), &k = optics::extinction_index(hg);
	const auto at = [&](const optics::Spectrum &s, double nm) {
		const double ev = 1239.841984 / nm, lo_nm = std::floor(nm), hi_nm = lo_nm + 1.0; // (between whole nanometres)
		const double t = (ev - 1239.841984 / lo_nm) / (1239.841984 / hi_nm - 1239.841984 / lo_nm);
		return s[static_cast<size_t>(lo_nm) - 380] + t * (s[static_cast<size_t>(hi_nm) - 380] - s[static_cast<size_t>(lo_nm) - 380]);
	};
	struct Row {
		double nm, n, k;
	};
	for (const Row &r : { Row{ 387.4, 0.79824, 3.29351 }, Row{ 413.3, 0.89800, 3.53785 }, Row{ 442.8, 1.02698, 3.80193 }, Row{ 476.9, 1.18600, 4.08981 },
			 Row{ 516.6, 1.38332, 4.40608 }, Row{ 563.6, 1.62088, 4.75050 }, Row{ 619.9, 1.90988, 5.14953 }, Row{ 688.8, 2.28417, 5.58189 },
			 Row{ 774.9, 2.74611, 6.05402 } }) {
		CAPTURE(r.nm);
		CHECK(at(n, r.nm) == doctest::Approx(r.n).epsilon(2e-3));
		CHECK(at(k, r.nm) == doctest::Approx(r.k).epsilon(2e-3));
		CHECK(optics::normal_reflectance(at(n, r.nm), at(k, r.nm)) == doctest::Approx(optics::normal_reflectance(r.n, r.k)).epsilon(5e-4));
	}
	// every visible nanometre: a metal (k several times n), turning back 0.77 to 0.79 (the source's 0.773 to 0.783)
	for (size_t i = 0; i < n.size(); ++i) {
		CAPTURE(380 + i);
		CHECK(k[i] > 2.0 * n[i]);
		const double r = optics::normal_reflectance(n[i], k[i]);
		CHECK(r > 0.770);
		CHECK(r < 0.786);
	}
	// Smith and Stromberg, J. Opt. Soc. Am. 56, 1539 (1966), a second ellipsometry at the green mercury line, 546.1 nm:
	// eps = -18.46 + 13.50 i, so n 1.4849, k 4.5459, R 0.7787 (quoted by Arakawa, Inagaki and Williams, ORNL
	// CONF-790857-1, 1979). Reflectance hardly depends on n and k apart: theirs differ from Inagaki's by 4 and 2 %
	const double n546 = at(n, 546.1), k546 = at(k, 546.1);
	CHECK(optics::normal_reflectance(n546, k546) == doctest::Approx(0.7787).epsilon(2e-3));
	CHECK(n546 == doctest::Approx(1.4849).epsilon(0.05));
	CHECK(k546 == doctest::Approx(4.5459).epsilon(0.03));
	// a clear dielectric has none
	CHECK(optics::extinction_index(builtin::water)[170] == 0.0);
}

TEST_CASE("measured: a smooth pipe's turbulent friction is the Princeton Superpipe's, within 2.5 % of McKeon, Zagarola and Smits's fit of it (Stage 89)") {
	// McKeon, Zagarola and Smits, J. Fluid Mech. 538 (2005) 429: 1 / sqrt(f) = 1.920 log10(Re sqrt(f)) - 0.475 -
	// 7.04 / (Re sqrt(f))^0.55, "within 1.4 % of the Princeton data" (31e3 < Re < 35e6) and within 2.0 % of Blasius at
	// 1e4 to 9e4; as Joseph and Yang quote it (eq. 3.2). Churchill's formula (data/flow.json) at a smooth wall
	for (const double re : { 1e4, 3e4, 1e5, 3e5, 1e6, 1e7, 3.5e7 }) {
		CAPTURE(re);
		double f = 0.02;
		for (int i = 0; i < 200; ++i) {
			const double x = re * std::sqrt(f);
			const double root = 1.920 * std::log10(x) - 0.475 - 7.04 / std::pow(x, 0.55);
			f = 1.0 / (root * root);
		}
		CHECK(friction_factor(re) == doctest::Approx(f).epsilon(0.025));
		CHECK(friction_factor(re) < f); // (Churchill's a little under it throughout: 1.2 to 2.1 %)
	}
}

TEST_CASE("measured: a short sharp-edged tube's discharge is Lichtarowicz, Duggins and Markland's, within 0.03 of their correlation of the measurements (Stage 89)") {
	// Lichtarowicz, Duggins and Markland, J. Mech. Eng. Sci. 7 (1965) 210: the discharge coefficient of a long orifice,
	// Cd = Q / (A sqrt(2 dP / rho)), l/d from 2 to 10, Re_h = d sqrt(2 dP / rho) / nu from 10 to 2e4:
	//   1 / Cd = 1 / Cdu + (20 / Re_h) (1 + 2.25 l/d) - 0.005 (l/d) / (1 + 7.5 log10(0.00015 Re_h)^2), Cdu = 0.827 - 0.0085 l/d
	// "fits all but a few points to better than 0.02". The conduit's law for one piece between two vessels, no number
	// of it fitted to this: within 0.03 everywhere, the worst where the flow turns turbulent (Re_h about 3000)
	const double bore = 2e-3, density = 998.2, viscosity = 1.002e-3, area = 0.25 * 3.14159265358979323846 * bore * bore;
	double worst = 0.0, worst_re = 0.0, worst_ld = 0.0;
	for (const double ld : { 2.0, 3.0, 5.0, 7.0, 10.0 }) {
		Conduit c;
		c.pieces[0] = Piece{ bore, ld * bore };
		c.count = 1;
		for (const double re : { 10.0, 20.0, 30.0, 50.0, 100.0, 200.0, 300.0, 500.0, 1000.0, 1500.0, 2000.0, 3000.0, 4000.0, 5000.0, 7000.0, 10000.0, 20000.0 }) {
			CAPTURE(ld);
			CAPTURE(re);
			const double ideal = re * viscosity / (density * bore); // sqrt(2 dP / rho), m/s
			const double drop = 0.5 * density * ideal * ideal;
			const double ours = liquid_rate(c, 101325.0 + drop, 101325.0, density, viscosity) / (density * area * ideal);
			const double ultimate = 0.827 - 0.0085 * ld, dip = std::log10(0.00015 * re);
			const double theirs = 1.0 / (1.0 / ultimate + 20.0 / re * (1.0 + 2.25 * ld) - 0.005 * ld / (1.0 + 7.5 * dip * dip));
			CHECK(ours == doctest::Approx(theirs).epsilon(0.03 / theirs)); // (within 0.03 of it)
			if (std::fabs(ours - theirs) > worst) {
				worst = std::fabs(ours - theirs);
				worst_re = re;
				worst_ld = ld;
			}
		}
	}
	MESSAGE("the worst: " << worst << " at Re_h " << worst_re << ", l/d " << worst_ld);
	CHECK(worst > 0.015); // (should the law come to fit it better, tighten the gate)
}

TEST_CASE("measured: laminar flow in a curved pipe takes White's measured friction, within 4 % of his table (Stage 95)") {
	// C. M. White, Proc. R. Soc. A 123 (1929) 645: oil and water through coils of d/D = 1/15.15, 1/50 and 1/2050; his
	// table of "typical values of C, taken from the curve" of the measurements (p. 663), C a curved pipe's resistance
	// over a straight one's at the same flow, against Dean's criterion kappa = Re sqrt(d / D). His formula, which the
	// game takes, he gives for kappa from 11.6 to at least 2000.
	const double table[][2] = { { 11.6, 1.0 }, { 13.0, 1.014 }, { 17.0, 1.028 }, { 20.0, 1.045 }, { 25.0, 1.079 }, { 40.0, 1.189 }, { 60.0, 1.309 },
		{ 100.0, 1.503 }, { 200.0, 1.897 }, { 400.0, 2.48 }, { 600.0, 2.85 }, { 1000.0, 3.61 }, { 2000.0, 4.93 } };
	double worst = 0.0;
	for (const auto &row : table) {
		CAPTURE(row[0]);
		CHECK(dean_ratio(row[0]) == doctest::Approx(row[1]).epsilon(0.04));
		worst = std::max(worst, std::fabs(dean_ratio(row[0]) / row[1] - 1.0));
		// and the friction factor itself, in his widest coil (d/D = 1/15.15), where the flow is laminar to the table's end
		const double curvature = 1.0 / 15.15, re = row[0] / std::sqrt(curvature);
		CHECK(curved_friction(re, curvature) == doctest::Approx(64.0 / re * row[1]).epsilon(0.04));
	}
	MESSAGE("the worst: " << 100.0 * worst << " %");
	CHECK(worst > 0.01); // (should the law come to fit it better, tighten the gate)
}

TEST_CASE("measured: turbulent flow in a curved pipe takes Keulegan and Beij's measured rise over a straight pipe's, within 0.012 of each (Stage 95)") {
	// G. H. Keulegan and K. H. Beij, J. Res. NBS 18 (1937) 89 (RP965), Table 5: water in a smooth brass tube of 0.95 cm
	// bent to ten radii, the mean of (f_c - f_s) / f_s over Re from 40 000 to 60 000, against a/R. The game's turbulent
	// ratio is Ito's 1959, read as others quote it: these measurements are not his.
	const double table[][2] = { { 2.04e-4, 0.010 }, { 4.45e-4, 0.006 }, { 8.07e-4, 0.011 }, { 12.8e-4, 0.010 }, { 18.2e-4, 0.017 }, { 24.2e-4, 0.028 },
		{ 36.3e-4, 0.042 }, { 45.3e-4, 0.058 }, { 57.2e-4, 0.057 }, { 69.7e-4, 0.073 } };
	double worst = 0.0;
	for (const auto &row : table) {
		double mean = 0.0;
		for (const double re : { 4.0e4, 5.0e4, 6.0e4 }) {
			mean += (curved_friction(re, row[0]) / friction_factor(re) - 1.0) / 3.0;
		}
		CAPTURE(row[0]);
		CHECK(mean == doctest::Approx(row[1]).epsilon(0.012 / row[1]));
		worst = std::max(worst, std::fabs(mean - row[1]));
	}
	MESSAGE("the worst: " << worst);
	CHECK(worst > 0.004);
}

TEST_CASE("measured: water's surface tension is the IAPWS release's, within 0.01 mN/m of its table (Stage 98)") {
	// IAPWS, Revised Release on Surface Tension of Ordinary Water Substance (2014), Table 1, its calculated column, mN/m
	const double table[][2] = { { 0.01, 75.65 }, { 10, 74.22 }, { 20, 72.74 }, { 25, 71.97 }, { 30, 71.19 }, { 50, 67.94 }, { 75, 63.58 }, { 100, 58.91 }, { 150, 48.74 }, { 200, 37.67 } };
	for (const auto &row : table) {
		CAPTURE(row[0]);
		CHECK(surface_tension(row[0] + 273.15) * 1e3 == doctest::Approx(row[1]).epsilon(0.01 / row[1]));
	}
	CHECK(surface_tension(647.096) == 0.0); // none at the critical point, nor past it
	CHECK(surface_tension(700.0) == 0.0);
}

TEST_CASE("measured: a long bubble's rise up a tube is Viana's correlation, White and Beardmore's and Zukoski's measured speeds within their scatter, and none under Bretherton's bore (Stage 98)") {
	const double g = 9.80665;
	// Viana, Pardo, Yanez, Trallero and Joseph 2003 (J. Fluid Mech. 494, 379), eq. 23: values of it (Eo, R, Fr)
	const double viana[][3] = { { 6, 10, 0.004121 }, { 6, 1000, 0.066143 }, { 10, 1, 0.001357 }, { 10, 100, 0.121715 }, { 10, 10000, 0.145626 }, { 20, 50, 0.178952 }, { 40, 10, 0.074866 },
		{ 40, 200, 0.310870 }, { 100, 1, 0.009390 }, { 100, 1e4, 0.339373 }, { 1000, 1e5, 0.339998 } };
	for (const auto &row : viana) {
		CAPTURE(row[0]);
		CAPTURE(row[1]);
		CHECK(bubble_froude(row[0], row[1]) == doctest::Approx(row[2]).epsilon(2e-4));
	}
	// the speed's own number in a tube of a liquid: U / sqrt(g D (rho - rho_gas) / rho)
	const auto froude = [&](double bore, double sine, double density, double viscosity, double tension) {
		return bubble_rise(bore, sine, density, 1.2, viscosity, tension) / std::sqrt(g * bore * (density - 1.2) / density);
	};
	// White and Beardmore 1962 (Chem. Eng. Sci. 17, 351), their figure 1's water, as Viana's appendix table A2 gives it
	// (R, Eo, Fr): each tube's bore and the water's viscosity from its R and Eo (water at 997 kg/m3 and 72 mN/m)
	const double water[][3] = { { 1693, 5.086, 0.01565 }, { 1892, 5.895, 0.03755 }, { 2154, 7.01, 0.07368 }, { 2316, 7.722, 0.08937 }, { 2608, 9.044, 0.1167 }, { 3970, 15.84, 0.2346 },
		{ 7177, 34.88, 0.3171 }, { 11060, 62.11, 0.3295 }, { 16840, 108.8, 0.3357 }, { 30100, 236, 0.3438 } };
	double worst = 0.0;
	for (const auto &row : water) {
		const double density = 997.0, tension = 0.072, bore = std::sqrt(row[1] * tension / (g * density));
		const double viscosity = std::sqrt(bore * bore * bore * g * (density - 1.2) * density) / row[0];
		const double fr = froude(bore, 1.0, density, viscosity, tension);
		CAPTURE(bore);
		CHECK(fr == doctest::Approx(row[2]).epsilon(0.10));
		worst = std::max(worst, std::fabs(fr / row[2] - 1.0));
	}
	MESSAGE("White and Beardmore's water: within " << 100.0 * worst << " % of each");
	// Zukoski 1966 (J. Fluid Mech. 25, 821), table 1, upright: bore mm, the liquid's density, viscosity and tension,
	// the speed measured, mm/s; water in his 6.95 mm tube rose half again as fast as White and Beardmore's at that
	// bore (the speed is steep in the bore there): within 40 % for it, 10 % for the rest
	const double zukoski[][6] = { { 6.95, 998.2, 1.0016e-3, 0.07274, 22.2, 0.40 }, { 10.55, 998.2, 1.0016e-3, 0.07274, 79.6, 0.10 }, { 6.95, 789.0, 1.19e-3, 0.0223, 66.5, 0.10 },
		{ 10.55, 789.0, 1.19e-3, 0.0223, 104.6, 0.10 } };
	for (const auto &row : zukoski) {
		const double speed = bubble_rise(row[0] * 1e-3, 1.0, row[1], 1.2, row[2], row[3]) * 1e3;
		CAPTURE(row[0]);
		CAPTURE(row[1]);
		CHECK(speed == doctest::Approx(row[4]).epsilon(row[5]));
	}
	// others' water, upright, through Viana's table A1: Dumitrescu's 9.9 and 20 mm, Davies and Taylor's 12.3 mm
	CHECK(bubble_rise(0.0099, 1.0, 998.2, 1.2, 1.0016e-3, 0.07274) * 1e3 == doctest::Approx(63.16).epsilon(0.10));
	CHECK(bubble_rise(0.0123, 1.0, 998.2, 1.2, 1.0016e-3, 0.07274) * 1e3 == doctest::Approx(99.8).epsilon(0.10));
	CHECK(bubble_rise(0.0200, 1.0, 998.2, 1.2, 1.0016e-3, 0.07274) * 1e3 == doctest::Approx(148.5).epsilon(0.10));
	// Bretherton 1961: none where rho g r^2 / sigma is under 0.842: air in water at 20 C, a bore of 5.00 mm
	const double water_20[3] = { 998.2, 1.0016e-3, 0.07274 };
	CHECK(bubble_least(1.0) == doctest::Approx(3.368));
	CHECK(bubble_rise(0.0049, 1.0, water_20[0], 1.2, water_20[1], water_20[2]) == 0.0);
	CHECK(bubble_rise(0.0040, 1.0, water_20[0], 1.2, water_20[1], water_20[2]) == 0.0); // the game's tubing
	CHECK(bubble_rise(0.0052, 1.0, water_20[0], 1.2, water_20[1], water_20[2]) > 0.0);
	CHECK(bubble_rise(0.0052, 1.0, water_20[0], 1.2, water_20[1], water_20[2]) < 0.002); // (barely)
	// aslant (Zukoski's figure 5, read by eye: 10.6 and 13.6 mm of water at 45 degrees, w 0.456 and 0.545, Fr = w / sqrt 2;
	// his 5.08 mm tube stood upright and level, and moved aslant; Marcotte et al. 2024: the least that moves near 48
	// degrees, rho g r^2 / sigma 0.54)
	const double half = std::sqrt(0.5);
	CHECK(froude(0.0106, half, water_20[0], water_20[1], water_20[2]) == doctest::Approx(0.456 * half).epsilon(0.12));
	CHECK(froude(0.0136, half, water_20[0], water_20[1], water_20[2]) == doctest::Approx(0.545 * half).epsilon(0.12));
	CHECK(bubble_least(std::sin(48.0 * 3.14159265358979323846 / 180.0)) == doctest::Approx(4.0 * 0.54));
	CHECK(bubble_rise(0.00508, 1.0, water_20[0], 1.2, water_20[1], water_20[2]) < 0.0005);
	// (at 45 degrees his figure reads w 0.046: 7.3 mm/s; the fit gives 4.7: within 40 %, where the speed is steepest)
	CHECK(bubble_rise(0.00508, half, water_20[0], 1.2, water_20[1], water_20[2]) == doctest::Approx(0.0073).epsilon(0.40));
	CHECK(bubble_rise(0.0038, half, water_20[0], 1.2, water_20[1], water_20[2]) == 0.0);
	// level, a closed tube: nothing drives it, whatever the bore; nor does the lighter sink
	CHECK(bubble_rise(0.02, 0.0, water_20[0], 1.2, water_20[1], water_20[2]) == 0.0);
	CHECK(bubble_rise(0.02, 1.0, 1.2, 998.2, water_20[1], water_20[2]) == 0.0);
	// it fires: with the fit between Bretherton's bore and Viana's range left out, White and Beardmore's 6.1 mm tube
	// would rise three times too fast
	CHECK(bubble_froude(5.086, 1693) > 3.0 * 0.01565);
}

// (Stage 256, docs/DATA_SOURCES.md "Copper sulfate's hydrates in air") the table's own equilibrium water vapour pressure
// over each pair of copper sulfate's hydrates, from its formation enthalpies, entropies and heat capacities, against
// Cotti, Stahlbuhk, Fischer, Steiger, Adan and Huinink (Crystal Growth & Design 24, 10082, 2024): 3-5 at 10 mbar and
// 1-3 at 6 mbar at 25 C; at 30 C, 1-3 at 9 and 3-5 at 14 mbar (whole millibars as the paper gives them). What makes the
// blue crystals keep their water in a laboratory's air and lose it in a drier one (the room's water, GAME_SPEC §6)
TEST_CASE("measured: copper sulfate's hydrates hold their water above the measured equilibrium vapour pressures, 10 and 6 mbar at 25 C, 14 and 9 at 30 C (Stage 256)") {
	const SpeciesTable &t = builtin_species();
	// the pressure of water vapour (Pa) over the pair, the hydrate losing `waters` of them: K = (p / p_standard)^waters
	const auto equilibrium = [&](SpeciesId hydrate, SpeciesId lower, double waters, double kelvin) {
		const SpeciesDef &h = t.species(hydrate), &l = t.species(lower), &w = t.species(builtin::steam);
		const double dh = l.hf + waters * w.hf - h.hf, ds = l.s0 + waters * w.s0 - h.s0, dcp = l.cp + waters * w.cp - h.cp;
		const double g = dh + dcp * (kelvin - T0) - kelvin * (ds + dcp * std::log(kelvin / T0));
		return P_STANDARD * std::exp(-g / (GAS_CONSTANT * kelvin) / waters);
	};
	struct Point {
		double celsius, five_three_mbar, three_one_mbar;
	};
	for (const Point &p : { Point{ 25.0, 10.0, 6.0 }, Point{ 30.0, 14.0, 9.0 } }) {
		const double k = p.celsius + 273.15;
		const double five_three = equilibrium(builtin::copper_sulfate_pentahydrate, builtin::copper_sulfate_trihydrate, 2.0, k) / 100.0;
		const double three_one = equilibrium(builtin::copper_sulfate_trihydrate, builtin::copper_sulfate_monohydrate, 2.0, k) / 100.0;
		MESSAGE(p.celsius << " C: 5-3 " << five_three << " mbar (measured " << p.five_three_mbar << "), 3-1 " << three_one << " mbar (" << p.three_one_mbar << ")");
		// (the 5-3 pair within 6 %; the 3-1 within 15 %: the model's monohydrate a little drier than the paper's figure)
		CHECK(std::fabs(five_three / p.five_three_mbar - 1.0) < 0.06);
		CHECK(std::fabs(three_one / p.three_one_mbar - 1.0) < 0.15);
	}
}

TEST_CASE("measured: sodium chloride solutions boil at Clarke and Glew's points, their elevation within 3 % at 0.5, 1 and 2 mol/kg (Stage 282)") {
	// Clarke and Glew 1985 (J. Phys. Chem. Ref. Data 14, 489), Table 18A at 101.325 kPa: pure water 100.000 C, and
	// 0.5 mol/kg 100.469, 1.0 mol/kg 100.960, 2.0 mol/kg 102.037. The model's boiling point: where water's
	// vaporisation into steam at its standard stops being spontaneous, the solute's lowering of water's activity the
	// whole difference (the experiment boiling_point reads it, two beakers side by side)
	const auto boils = [](double molal) {
		Cell c;
		if (molal > 0.0) {
			c.put(builtin::sodium_chloride_aq, molal);
		}
		c.state.amount[static_cast<size_t>(builtin::steam.index)] = 1000000;
		const auto vaporise = reaction(builtin::reaction::water_vaporization).terms();
		bool defined = false;
		double lo = 370.0, hi = 380.0;
		for (int i = 0; i < 60; ++i) {
			const double middle = 0.5 * (lo + hi);
			(affinity(builtin_species(), c.state, vaporise, middle, defined) < 0.0 ? lo : hi) = middle;
		}
		return lo;
	};
	const double water = boils(0.0);
	const double measured[3][2] = { { 0.5, 0.469 }, { 1.0, 0.960 }, { 2.0, 2.037 } };
	for (const auto &m : measured) {
		INFO(m[0], " mol/kg: the model's elevation ", boils(m[0]) - water, " K, Clarke and Glew's ", m[1]);
		CHECK(boils(m[0]) - water == doctest::Approx(m[1]).epsilon(0.03));
	}
}

// (Stage 441, GAME_SPEC §11 Deposits) frost on a wall takes the vapour down to ice's saturation: the species table's
// ice and steam give ice's vapour pressure as Murphy and Koop's fit does (Q. J. R. Meteorol. Soc. 131 (2005) 1539,
// eq. 7, from 110 K: their p_ice at each temperature here, to the Pa), within 0.2 % from the triple point to -30 C
TEST_CASE("measured: ice's vapour pressure from the tables is Murphy and Koop's, within 0.2 % from 0 to -30 C (Stage 441)") {
	const SpeciesTable &t = builtin_species();
	const Term terms[] = { Term{ builtin::ice, -1 }, Term{ builtin::steam, 1 } };
	const struct {
		double kelvin, pa;
	} rows[] = { { 273.16, 611.657 }, { 263.15, 259.892 }, { 253.15, 103.252 }, { 243.15, 38.0122 } };
	for (const auto &r : rows) {
		const double pa = saturation_fraction(t, terms, r.kelvin, 101325.0) * 101325.0;
		MESSAGE(r.kelvin << " K: " << pa << " Pa, Murphy and Koop's " << r.pa);
		CHECK(std::fabs(pa / r.pa - 1.0) < 2e-3);
	}
	// and it lies under water's there (supercooled): frost, not dew, on a wall under 0 C
	const Term liquid[] = { Term{ builtin::water, -1 }, Term{ builtin::steam, 1 } };
	CHECK(saturation_fraction(t, liquid, 263.15, 101325.0) > saturation_fraction(t, terms, 263.15, 101325.0));
}
