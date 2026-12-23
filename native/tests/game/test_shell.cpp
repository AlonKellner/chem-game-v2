// A glass vessel's own modes (GAME_SPEC §13.22, Stage 745): the shell solver held to Rayleigh's ring where they meet,
// converged in its elements, and the glassware's modes as glass rings: higher in n, lower as it fills.
#include "lab/glassware.hpp"
#include "lab/shell.hpp"

#include <doctest/doctest.h>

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
	CHECK(made.find("\"format\": \"chem-glass-modes/1\"") != std::string::npos);
}
