// A sphere's scattering by Mie's series (Stage 457): held to Bohren and Huffman's own sample and to its limits.
#include "lab/mie.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <vector>

TEST_CASE("mie: Bohren and Huffman's sample sphere, a 0.525 um radius of index 1.55 in light of 0.6328 um: Q_ext = Q_sca = 3.10543 (Stage 457)") {
	// (BHMIE's own run, Absorption and Scattering of Light by Small Particles, 1983, appendix A: x = 5.213, m = 1.55)
	const double x = 2.0 * 3.14159265358979323846 * 0.525 / 0.6328;
	const lab::mie::Scattering s = lab::mie::sphere(x, 1.55);
	CHECK(s.q_ext == doctest::Approx(3.10543).epsilon(1e-5));
	CHECK(s.q_sca == doctest::Approx(3.10543).epsilon(1e-5));
	CHECK(s.g > 0.5);
	CHECK(s.g < 0.9);
}

TEST_CASE("mie: a small sphere scatters as Rayleigh's dipole, its asymmetry none; a large one's extinction is twice its shadow (Stage 457)") {
	const double x = 0.01, m = 1.5, f = (m * m - 1.0) / (m * m + 2.0);
	const lab::mie::Scattering small = lab::mie::sphere(x, m);
	CHECK(small.q_sca == doctest::Approx(8.0 / 3.0 * x * x * x * x * f * f).epsilon(1e-4));
	CHECK(std::fabs(small.g) < 1e-3);
	const lab::mie::Scattering large = lab::mie::sphere(400.0, 1.2);
	CHECK(large.q_ext == doctest::Approx(2.0).epsilon(0.02)); // (the extinction paradox)
	CHECK(large.g > 0.85); // (a weak refractor scatters forward)
	// absorbing: what it does not scatter it takes, and it scatters less
	const lab::mie::Scattering dark = lab::mie::sphere(10.0, 1.5, 0.1);
	CHECK(dark.q_sca < dark.q_ext);
}

TEST_CASE("mie: Zhang and Voss's spheres, 100 um across in radius at 633 nm: their albedo and asymmetry (Stage 457)") {
	// (Zhang and Voss 2006, Applied Optics 45, 8753, table 1: Mie spheres of a mean radius of 100 um at 633 nm, (n, k):
	// single-scattering albedo, asymmetry)
	const double x = 2.0 * 3.14159265358979323846 * 100.0 / 0.633;
	struct Row {
		double n, k, albedo, g;
	};
	for (const Row r : { Row{ 1.6, 1e-8, 0.999981, 0.7995 }, Row{ 1.2, 1e-8, 0.999984, 0.9305 }, Row{ 1.6, 1e-6, 0.998184, 0.8000 }, Row{ 1.2, 1e-6, 0.998388, 0.9307 },
			 Row{ 1.6, 1e-5, 0.982443, 0.8045 }, Row{ 1.2, 1e-5, 0.984285, 0.9321 }, Row{ 1.6, 1e-4, 0.858256, 0.8396 }, Row{ 1.2, 1e-4, 0.867680, 0.9434 } }) {
		const lab::mie::Scattering s = lab::mie::sphere(x, r.n, r.k);
		CAPTURE(r.n);
		CAPTURE(r.k);
		CHECK(s.q_sca / s.q_ext == doctest::Approx(r.albedo).epsilon(r.k > 5e-5 ? 5e-3 : r.k > 5e-6 ? 1e-3 : 1e-4)); // (their radii a distribution about 100 um: the more a grain takes, the further apart, 0.4 % where it takes a tenth)
		CHECK(s.g == doctest::Approx(r.g).epsilon(5e-3));
	}
	// (and Bohren and Huffman's sample's asymmetry, miepython's: 0.63314)
	CHECK(lab::mie::sphere(2.0 * 3.14159265358979323846 * 0.525 / 0.6328, 1.55).g == doctest::Approx(0.6331368).epsilon(1e-5));
}

TEST_CASE("mie: a powder under a liquid is darker than dry where its grains' index is near the liquid's, the darker the nearer; white and black as they were (Stage 457)") {
	// copper hydroxide's grains (0.3 um, index 1.76) under water: each band darker; under a liquid matching them, black
	for (const double dry : { 0.2, 0.5, 0.8 }) {
		const double wet = lab::mie::under_liquid(dry, 0.3, 550.0, 1.76, 1.333);
		CAPTURE(dry);
		CHECK(wet < dry);
		CHECK(wet > 0.0);
		CHECK(lab::mie::under_liquid(dry, 0.3, 550.0, 1.76, 1.5) < wet); // (a liquid nearer the grain's index)
		CHECK(lab::mie::under_liquid(dry, 0.3, 550.0, 1.76, 1.0) == dry); // (air: as dry)
		CHECK(lab::mie::under_liquid(dry, 0.3, 550.0, 0.0, 1.333) == dry); // (no index: as dry)
	}
	CHECK(lab::mie::under_liquid(1.0, 0.3, 550.0, 1.76, 1.333) == 1.0);
	CHECK(lab::mie::under_liquid(0.0, 0.3, 550.0, 1.76, 1.333) == 0.0);
	CHECK(lab::mie::index_of("copper_hydroxide") == 1.76);
	CHECK(lab::mie::index_of("copper") == 0.0);
	MESSAGE("copper hydroxide 0.3 um under water at 550 nm: dry 0.5 -> " << lab::mie::under_liquid(0.5, 0.3, 550.0, 1.76, 1.333) << ", 0.8 -> " << lab::mie::under_liquid(0.8, 0.3, 550.0, 1.76, 1.333)
			<< "; 1 um: 0.5 -> " << lab::mie::under_liquid(0.5, 1.0, 550.0, 1.76, 1.333) << "; 10 um: 0.5 -> " << lab::mie::under_liquid(0.5, 10.0, 550.0, 1.76, 1.333));
}

TEST_CASE("mie: a precipitate's row placed in water is as placed under water and paler dry; a dry powder's darker under water (Stage 457)") {
	// (each a grain's transport scattering in a medium over in air: from what its row was placed in to what it lies in)
	CHECK(lab::mie::placed_in("copper_hydroxide") == 1.333);
	CHECK(lab::mie::placed_in("brochantite") == 1.333);
	CHECK(lab::mie::placed_in("barium_sulfate") == 1.0);
	CHECK(lab::mie::placed_in("copper") == 1.0);
	const std::vector<double> water = lab::mie::scatter_ratio(1.76, 0.3, 1.333, 380.0, 401);
	for (const double row : { 0.2, 0.5, 0.8 }) {
		CAPTURE(row);
		const size_t at = 550 - 380;
		CHECK(lab::mie::wet_reflectance(row, water[at] / water[at]) == doctest::Approx(row).epsilon(1e-12)); // (as placed: under water)
		const double dry = lab::mie::wet_reflectance(row, 1.0 / water[at]);
		CHECK(dry > row); // (dry: paler)
		CHECK(lab::mie::wet_reflectance(dry, water[at]) == doctest::Approx(row).epsilon(1e-9)); // (and back under water: as placed)
	}
}

TEST_CASE("mie: a freezer's ice's air bubbles scatter as Mullen and Warren's bubbly ice, k_sca = 1.5 V_f / r, g 0.86; the same in air and under water (Stage 490)") {
	// (Mullen and Warren 1988, J. Geophys. Res. 93, 8403, as Smedley et al. 2019 give it: bubbles of radius r filling V_f
	// of ice scatter k_sca = 1.5 V_f / r, Q_sca 2 in the geometric limit; their asymmetry about 0.86, Light et al. 2004)
	const double pi = 3.14159265358979323846, r_um = 43.0, ice = 1.310;
	const lab::mie::Scattering bubble = lab::mie::sphere(2.0 * pi * r_um * ice / 0.589, 1.0 / ice);
	CHECK(bubble.q_sca == doctest::Approx(2.0).epsilon(0.01));
	CHECK(bubble.g > 0.84);
	CHECK(bubble.g < 0.89);
	const double vf = 0.002, per_um = lab::mie::inner_per_um(vf, r_um, 1.0, ice);
	CHECK(per_um == doctest::Approx(1.5 * vf / r_um * (1.0 - bubble.g) * 2.0 / 3.0).epsilon(0.01)); // (k_sca (1 - g) 2D/3 over the shadow, a µm of D)
	CHECK(lab::mie::inner_per_um("ice") == doctest::Approx(per_um).epsilon(1e-12)); // (data/grains.json's)
	CHECK(lab::mie::inner_per_um("barium_sulfate") == 0.0);
	CHECK(lab::mie::inner_per_um(0.0, r_um, 1.0, ice) == 0.0);
	// a freezer's cube, 4.9 mm across, its dry row snow's 0.85: under water without its bubbles its grains turn aside
	// almost nothing and it lies grey; with them, its bubbles turn aside what they did dry and it stays pale
	const double d_um = 4900.0;
	const size_t at = 550 - 380;
	const double clear = lab::mie::scatter_ratio(ice, d_um, 1.333, 380.0, 401)[at];
	const double bubbly = lab::mie::scatter_ratio(ice, d_um, 1.333, 380.0, 401, per_um)[at];
	CHECK(clear < 0.02);
	CHECK(bubbly > 5.0 * clear);
	CHECK(bubbly < 1.0);
	CHECK(lab::mie::wet_reflectance(0.85, bubbly) > lab::mie::wet_reflectance(0.85, clear) + 0.2);
	// a grain all inner scatterers (an opaque grain: Zhang and Voss's ooids) is as dry under any liquid
	CHECK(lab::mie::scatter_ratio(ice, d_um, 1.333, 380.0, 401, 1e3)[at] == doctest::Approx(1.0).epsilon(1e-3));
	MESSAGE("ice's bubbles: Q_sca " << bubble.q_sca << ", g " << bubble.g << "; a 4.9 mm cube under water: ratio " << clear << " -> " << bubbly << ", 0.85 -> "
			<< lab::mie::wet_reflectance(0.85, clear) << " -> " << lab::mie::wet_reflectance(0.85, bubbly));
}

TEST_CASE("mie: a large weakly absorbing sphere takes in alpha (2D/3) m^2 (1 - (1 - 1/m^2)^(3/2)) of its shadow, as Mie's series gives it; ice's grains from Warren and Brandt's k, white and faintly blue (Stage 490)") {
	// (geometric optics: Bohren and Huffman 1983, section 7.2, the weakly absorbing large sphere; m its index over the medium)
	const double pi = 3.14159265358979323846;
	for (const double m : { 1.05, 1.31, 1.6 }) {
		const double x = 600.0, k = 1e-6, alpha_r = 4.0 * pi * k * x / (2.0 * pi); // (alpha a = 4 pi k a / lambda = 2 k x)
		const lab::mie::Scattering s = lab::mie::sphere(x, m, k);
		const double q_abs = s.q_ext - s.q_sca;
		const double expected = 2.0 * alpha_r * 2.0 / 3.0 * lab::mie::absorption_share(m); // (alpha (2D/3) = alpha (4a/3))
		CAPTURE(m);
		CHECK(q_abs == doctest::Approx(expected).epsilon(0.06));
	}
	CHECK(lab::mie::absorption_share(1.0) == 1.0);
	CHECK(lab::mie::absorption_share(0.98) == 1.0);
	// ice (Warren and Brandt 2008's k): crushed, 4.9 mm with its bubbles, in air white and bluer than red; under water paler
	// than its 0.9 row made it (0.48 at 100 um), a faint haze; fine (100 um) white in either
	CHECK(lab::mie::absorbs("ice"));
	CHECK_FALSE(lab::mie::absorbs("barium_sulfate"));
	const double per = lab::mie::inner_per_um("ice");
	const std::vector<double> air = lab::mie::grain_reflectance("ice", 1.310, 4900.0, 1.0, 380.0, 401, per);
	const std::vector<double> water = lab::mie::grain_reflectance("ice", 1.310, 4900.0, 1.333, 380.0, 401, per);
	const std::vector<double> fine = lab::mie::grain_reflectance("ice", 1.310, 100.0, 1.333, 380.0, 401, per);
	REQUIRE(air.size() == 401);
	const size_t blue = 450 - 380, green = 550 - 380, red = 700 - 380;
	MESSAGE("crushed ice in air " << air[blue] << " / " << air[green] << " / " << air[red] << "; under water " << water[blue] << " / " << water[green] << " / " << water[red] << "; 100 um under water " << fine[green]);
	CHECK(air[green] > 0.93);
	CHECK(air[blue] > air[red]);
	CHECK(water[green] > 0.8);
	CHECK(water[green] < air[green]);
	CHECK(fine[green] > 0.93);
	CHECK(lab::mie::grain_reflectance("barium_sulfate", 1.64, 1.0, 1.333, 380.0, 401).empty());
}
