// A glass vessel's own modes (GAME_SPEC §13.22, Stage 745): the shell solver held to Rayleigh's ring where they meet,
// converged in its elements, and the glassware's modes as glass rings: higher in n, lower as it fills.
#include "lab/glassware.hpp"
#include "lab/shell.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace lab::shell;

namespace {

// a cylinder's wall alone, free at both ends: radius, length, thickness (m)
std::vector<Node> tube(double radius, double length, double thickness, int elements) {
	std::vector<Node> out;
	for (int e = 0; e <= elements; ++e) {
		Node n;
		n.r = radius;
		n.z = length * e / elements;
		n.h = thickness;
		out.push_back(n);
	}
	return out;
}

} // namespace

TEST_CASE("measured: a long thin tube free at both ends rings at Rayleigh's inextensional ring's frequencies, n waves round it (Stage 745)") {
	for (int n = 2; n <= 5; ++n) {
		const std::vector<Mode> m = modes(tube(0.035, 0.30, 0.0011, 40), n, 1, 0);
		REQUIRE(m.size() == 1);
		CAPTURE(n);
		CHECK(m[0].hz == doctest::Approx(ring_hz(0.035, 0.0011, n)).epsilon(0.02));
		CHECK(m[0].brim == doctest::Approx(1.0).epsilon(0.05)); // (its shape the same along it)
	}
	MESSAGE("a 7 cm tube of 1.1 mm glass: (2, 0) " << ring_hz(0.035, 0.0011, 2) << " Hz, (3, 0) " << ring_hz(0.035, 0.0011, 3) << " Hz");
}

TEST_CASE("sound: a beaker's shell modes converge in their elements, rise with n, and fall as water fills it (Stage 745)") {
	const lab::glass::Vessel *beaker = lab::glass::find("beaker", 250);
	REQUIRE(beaker != nullptr);
	int at = 0;
	const double f48 = modes(meridian(*beaker, 48, 0.0, 0.0, 2, &at), 2, 1, at).at(0).hz;
	const double f96 = modes(meridian(*beaker, 96, 0.0, 0.0, 2, &at), 2, 1, at).at(0).hz;
	CHECK(f48 == doctest::Approx(f96).epsilon(0.01));
	const double f3 = modes(meridian(*beaker, 48, 0.0, 0.0, 3, &at), 3, 1, at).at(0).hz;
	CHECK(f3 > 1.5 * f48);
	const double full = modes(meridian(*beaker, 48, beaker->height * 0.9, 1000.0, 2, &at), 2, 1, at).at(0).hz;
	const double half = modes(meridian(*beaker, 48, beaker->height * 0.5, 1000.0, 2, &at), 2, 1, at).at(0).hz;
	CHECK(full < half);
	CHECK(half < f48);
	// its base clamps it: stiffer than the open tube of its radius and wall
	CHECK(f48 > ring_hz(0.5 * beaker->diameter * 1e-2, beaker->wall * 1e-2, 2));
	MESSAGE("a 250 mL beaker's (2, 0): " << f48 << " Hz empty (" << f96 << " with twice the elements), " << half << " half full, " << full
	                                     << " nine tenths; (3, 0) " << f3 << " Hz");
}

TEST_CASE("sound: data/glass_modes.json is the solver's table made again (Stage 745)") {
	const std::string made = table_json();
	CHECK(made.find("\"kind\": \"beaker\"") != std::string::npos);
	CHECK(made.find("\"format\": \"chem-glass-modes/3\"") != std::string::npos);
}

TEST_CASE("measured: a test tube bent whole rings near a uniform free-free tube's beam modes, converged in its elements, lower as it fills (Stage 781)") {
	const lab::glass::Vessel *v = lab::glass::find("test_tube", 18);
	REQUIRE(v != nullptr);
	const Material g;
	const std::vector<Mode> m40 = beam_modes(*v, 40, 0.0, 0.0, 2, g), m80 = beam_modes(*v, 80, 0.0, 0.0, 2, g);
	REQUIRE(m40.size() == 2);
	REQUIRE(m80.size() == 2);
	CHECK(m40[0].hz == doctest::Approx(m80[0].hz).epsilon(0.005));
	CHECK(m40[1].hz == doctest::Approx(m80[1].hz).epsilon(0.005));
	// a uniform thin tube of its outside's radius, its wall and its length, free at both ends: (beta L)^2 = 22.37, 61.67
	const double ro = 0.5 * v->diameter * 1e-2, ri = ro - v->wall * 1e-2, length = v->height * 1e-2, pi = 3.14159265358979;
	const double uniform = 22.373 / (2.0 * pi * length * length) * std::sqrt(g.young_pa * 0.25 * (ro * ro * ro * ro - ri * ri * ri * ri) / (g.kg_m3 * (ro * ro - ri * ri)));
	MESSAGE("an 18 mL test tube bent: " << m40[0].hz << " Hz and " << m40[1].hz << " Hz; a uniform tube " << uniform << " Hz; its swing at its foot " << m40[0].base << ", its brim " << m40[0].brim);
	CHECK(m40[0].hz == doctest::Approx(uniform).epsilon(0.2)); // (its round foot's mass at one end lowers it a little)
	CHECK(m40[1].hz / m40[0].hz == doctest::Approx(61.67 / 22.373).epsilon(0.15));
	CHECK(m40[0].base > 0.5);
	CHECK(m40[0].brim > 0.5);
	const std::vector<Mode> full = beam_modes(*v, 40, v->height * 0.9, 1000.0, 1, g);
	REQUIRE(full.size() == 1);
	CHECK(full[0].hz < 0.9 * m40[0].hz);
}

TEST_CASE("sound: a slender vessel's wall gives its beam's clink, a squat one its own ring, from the table (Stage 781)") {
	const Wall tube = wall("test_tube", 18, 0.0, 0.0), beaker = wall("beaker", 250, 0.0, 0.0);
	MESSAGE("a test tube's lowest: " << tube.hz[0] << " Hz, " << tube.hz[1] << " Hz; a beaker's " << beaker.hz[0] << " Hz");
	CHECK(tube.hz[0] > 1000.0);
	CHECK(tube.hz[0] < 8000.0); // (heard: its wall's own ring lies over 18 kHz)
	CHECK(tube.hz[0] < tube.hz[1]);
	CHECK(beaker.hz[0] == doctest::Approx(842.36).epsilon(0.01)); // (a beaker's beam far over its wall's four: its ring as before)
	const Wall full = wall("test_tube", 18, 0.9, 1000.0);
	CHECK(full.hz[0] < tube.hz[0]);
}

TEST_CASE("measured: a beaker's floor drums (n 0) between a simply supported and a clamped disc of its floor, a share of its glass in motion, lower under water (Stage 832)") {
	const lab::glass::Vessel *v = lab::glass::find("beaker", 250);
	REQUIRE(v != nullptr);
	const Material g;
	int at = 0;
	const std::vector<Mode> dry = modes(meridian(*v, 48, 0.0, 0.0, 0, &at), 0, 2, at, g);
	const std::vector<Mode> fine = modes(meridian(*v, 96, 0.0, 0.0, 0, &at), 0, 2, at, g);
	REQUIRE(dry.size() == 2);
	REQUIRE(fine.size() == 2);
	CHECK(dry[0].hz == doctest::Approx(fine[0].hz).epsilon(0.01));
	// a disc of the floor's inside radius and its thickness: (lambda^2 / 2 pi a^2) sqrt(D / rho h), 4.977 supported, 10.216 clamped
	const double a = v->radius_inside(v->floor) * 1e-2, h = v->floor * 1e-2, pi = 3.14159265358979;
	const double plate = std::sqrt(g.young_pa * h * h * h / (12.0 * (1.0 - g.poisson * g.poisson)) / (g.kg_m3 * h)) / (2.0 * pi * a * a);
	MESSAGE("a 250 mL beaker's floor: " << dry[0].hz << " Hz (its modal mass " << dry[0].mass << " of its glass's, its foot " << dry[0].base << "), then " << dry[1].hz << " Hz (" << dry[1].mass << "); a disc " << 4.977 * plate << " to "
	                                    << 10.216 * plate << " Hz");
	CHECK(dry[0].hz > 0.8 * 4.977 * plate);
	CHECK(dry[0].hz < 1.2 * 10.216 * plate);
	CHECK(dry[0].mass > 0.0);
	CHECK(dry[0].mass < 1.0);
	const std::vector<Mode> wet = modes(meridian(*v, 48, v->floor + 0.5 * (v->height - v->floor), 1000.0, 0, &at), 0, 1, at, g);
	REQUIRE(wet.size() == 1);
	CHECK(wet[0].hz < dry[0].hz);
	const Wall w = wall("beaker", 250, 0.0, 0.0);
	bool drum = false;
	for (size_t i = 0; i < w.hz.size(); ++i) {
		drum = drum || (w.n[i] == 0 && w.hz[i] > 1000.0 && w.hz[i] < 8000.0);
	}
	CHECK(drum); // (its sound has its floor's drum)
}
