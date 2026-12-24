// (Stage 1168, GAME_SPEC §7) Scale: a metal's grains turned into a coat of their own oxide, each atom through what has grown
// already, so the thicker the coat the slower (Wagner's parabolic law, on a sphere: Ginstling and Brounshtein):
// 1 - 2x/3 - (1 - x)^(2/3) grows as k t / r^2, x the share turned, r the grain's first radius
#include "rates.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cmath>

namespace chem {

namespace {

constexpr double PI = 3.14159265358979323846;

// the metal left and turned, in extents of the reaction, and its grains' radius before any was, m
struct Coat {
	double left = 0.0, made = 0.0, radius = 0.0;
};
Coat coat_of(const rates::Ask &ask) {
	const Kinetics &k = ask.reaction.kinetics();
	const size_t in = static_cast<size_t>(k.in.index);
	const double nu = static_cast<double>(-ask.reaction.nu(k.in));
	Coat c;
	c.left = static_cast<double>(ask.state.amount[in]) / nu;
	c.made = static_cast<double>(ask.state.amount[static_cast<size_t>(k.driver.index)]) / static_cast<double>(ask.reaction.nu(k.driver));
	const double grains = in < ask.state.particles.size() ? static_cast<double>(ask.state.particles[in]) : 0.0, metal = (c.left + c.made) * nu * MOL_PER_QUANTUM * ask.table.species(k.in).molar_volume;
	c.radius = grains > 0.0 ? cbrt(metal / grains * 3.0 / (4.0 * PI)) : 0.0;
	return c;
}

double constant(const rates::Ask &ask) {
	const Kinetics &k = ask.reaction.kinetics();
	return k.prefactor * exp(-k.activation / (GAS_CONSTANT * ask.temperature)); // m^2/s
}

double grown(double x) { // 0 at none turned to a third at all
	const double y = cbrt(1.0 - x);
	return 1.0 - 2.0 * x / 3.0 - y * y;
}
double turned(double g) { // its inverse: with (1 - x)^(1/3) = 1/2 + cos t, a cubic of three real roots
	const double w = 2.0 * cos((2.0 * PI - acos(std::clamp(6.0 * g - 1.0, -1.0, 1.0))) / 3.0), y = 0.5 * (1.0 + w);
	return 1.0 - y * y * y;
}

double driver(const rates::Ask &ask) {
	const Coat c = coat_of(ask);
	return ask.forward && c.radius > 0.0 ? constant(ask) / (c.radius * c.radius) * ask.factor : 0.0;
}

double extent(const rates::Ask &ask, double seconds, rates::Sizes *) {
	const Coat c = coat_of(ask);
	if (!ask.forward || !(c.left > 0.0) || !(c.radius > 0.0)) {
		return 0.0; // (a coat does not turn back by this road)
	}
	const double all = c.left + c.made, x = c.made / all;
	// a metal's skin is oxide before it is heated: the coat it grows through is that at least
	const double skin = std::min(3.0 * ask.reaction.kinetics().film / c.radius, 0.5), from = std::max(x, skin);
	const double was = grown(from), more = constant(ask) * ask.factor * seconds / (c.radius * c.radius);
	if (more < 1e-4 * was) { // so little that the two readings' difference would be rounding: its rate now, and its fall
		const double slope = 2.0 / 3.0 * (1.0 / cbrt(1.0 - from) - 1.0), step = more / slope;
		return std::min(step * (1.0 - 0.5 * step / from) * all, c.left);
	}
	return was + more < 1.0 / 3.0 ? std::min((turned(was + more) - from) * all, c.left) : c.left;
}

} // namespace

const rates::Law rates::SCALE{ Kinetics::Law::Scale, "scale", false, true, false, driver, extent, nullptr };

} // namespace chem
