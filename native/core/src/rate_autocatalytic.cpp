// (Stage 914, GAME_SPEC §7) Autocatalytic: a solid turned into another where the two meet, its new solid's nuclei branching through it
// (Prout and Tompkins's law with Bond and Clark's seed, ORNL-2815): dx/dt = k (a + x)(1 - x), x the share turned
#include "rates.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace chem {

namespace {

double constant(const rates::Ask &ask) {
	const Kinetics &kinetics = ask.reaction.kinetics();
	return kinetics.prefactor * exp(-kinetics.activation / (GAS_CONSTANT * ask.temperature));
}

// what is left and what is made, in extents of the reaction
double left_of(const rates::Ask &ask) {
	const SpeciesId in = ask.reaction.kinetics().in;
	return static_cast<double>(ask.state.amount[static_cast<size_t>(in.index)]) / static_cast<double>(-ask.reaction.nu(in));
}
double made_of(const rates::Ask &ask) {
	const SpeciesId out = ask.reaction.kinetics().driver;
	return static_cast<double>(ask.state.amount[static_cast<size_t>(out.index)]) / static_cast<double>(ask.reaction.nu(out));
}

// (its constant alone, as a first order's: what x gains over the step is in the extent already, and the step's trapezoid,
// close_rates, would count it twice)
double driver(const rates::Ask &ask) {
	return constant(ask) * ask.factor;
}

// the law's exact solution over the step: (a + x) / (1 - x) grows as e^((1 + a) k t)
double extent(const rates::Ask &ask, double seconds, rates::Sizes *) {
	const double left = left_of(ask), made = made_of(ask), all = left + made, a = ask.reaction.kinetics().nuclei_share;
	if (!(left > 0.0)) {
		return 0.0;
	}
	// 1 - x after: (1 + a) / (1 + y), y = (a all + made) / left * e^(...)
	const double after = (1.0 + a) * all / (1.0 + (a * all + made) / left * exp(std::min((1.0 + a) * constant(ask) * ask.factor * seconds, 600.0)));
	return left - after;
}

} // namespace

const rates::Law rates::AUTOCATALYTIC{ Kinetics::Law::Autocatalytic, "autocatalytic", false, true, false, driver, extent, nullptr };

} // namespace chem
