// A mouth turned from upright (GAME_SPEC §6, Stage 721; plumes P2): the gas a vessel tipped pours out over its lip, the
// room's air in over the other, by buoyancy (lab/walls.hpp's exchange_flow_turned).
#include "lab/walls.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>

namespace {

constexpr double PI = 3.14159265358979323846, G = 9.80665;

// the orifice's exchange over an opening's height by sum: each strip at z from its middle passes its width there at
// Cd (2 g' |z|)^1/2, each side's fluid through its own half (one way's half of the whole)
template <class Width>
double orifice_sum(double half_height, double reduced, Width width) {
	const int n = 200000;
	double q = 0.0;
	for (int i = 0; i < n; ++i) {
		const double z = (i + 0.5) / n * half_height;
		q += width(z) * 0.61 * std::sqrt(2.0 * reduced * z) * half_height / n;
	}
	return q;
}

} // namespace

TEST_CASE("measured: a mouth on its side exchanges as Linden's doorway, each fluid through its half at the orifice's speed (Stage 721)") {
	const double rho_in = 1.84, rho_room = 1.20, reduced = G * (rho_in - rho_room) / (0.5 * (rho_in + rho_room));
	// Linden 1999 (Annu. Rev. Fluid Mech. 31, 201), a rectangular opening W wide, H high: Q = (Cd / 3) W H (g' H)^1/2, the
	// same sum over its height
	const double w = 0.8, h = 2.0;
	CHECK(orifice_sum(0.5 * h, reduced, [&](double) { return w; }) == doctest::Approx(0.61 / 3.0 * w * h * std::sqrt(reduced * h)).epsilon(1e-4));
	// a round mouth on its side: its sum, the closed form
	const double a = 0.033;
	const double sum = orifice_sum(a, reduced, [&](double z) { return 2.0 * std::sqrt(std::max(a * a - z * z, 0.0)); });
	CHECK(lab::walls::exchange_flow_turned(2.0 * a, 0.0, rho_in, rho_room, 0.5 * PI) == doctest::Approx(sum).epsilon(1e-3));
}

TEST_CASE("a mouth turned: upright as before bit for bit, upside down its sides swapped, a heavy gas poured the more the further it is tipped, and no step as it turns (Stage 721)") {
	const double w = 0.066, heavy = 1.84, light = 0.80, room = 1.20;
	CHECK(lab::walls::exchange_flow_turned(w, 0.0, light, room, 0.0) == lab::walls::exchange_flow(w, 0.0, light, room));
	CHECK(lab::walls::exchange_flow_turned(w, 0.0, heavy, room, 0.0) == 0.0); // (a heavy gas upright: it stays)
	CHECK(lab::walls::exchange_flow_turned(w, 0.0, heavy, room, PI) == doctest::Approx(lab::walls::exchange_flow(w, 0.0, room, heavy)));
	CHECK(lab::walls::exchange_flow_turned(w, 0.0, light, room, PI) < 1e-9); // (a light gas upside down: kept)
	double last = 0.0, step = 0.0, most = 0.0;
	for (int i = 0; i <= 1800; ++i) {
		const double q = lab::walls::exchange_flow_turned(w, 0.0, heavy, room, PI * i / 1800.0);
		if (i > 0) {
			step = std::max(step, std::abs(q - last));
		}
		most = std::max(most, q);
		if (i > 0 && i <= 900) {
			CHECK(q >= last * (1.0 - 1e-12)); // (the further tipped, to its side, the more)
		}
		last = q;
	}
	CHECK(step < 0.05 * most);
}
