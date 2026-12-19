// (Stage 574, GAME_SPEC §7; T-FND-6) First order: the reactant decays exponentially over the step, k = prefactor e^(-Ea / RT) times |f|
#include "rates.hpp"

#include "chem/math.hpp"

#include <cmath>
#include <cstdint>

namespace chem {

using rates::liquid_quanta;
using rates::order_of;
using rates::WATER_KG_PER_MOL;

namespace {

double driver(const rates::Ask &ask) {
	const Kinetics &kinetics = ask.reaction.kinetics();
	const double rt = GAS_CONSTANT * ask.temperature;
	return kinetics.prefactor * exp(-kinetics.activation / rt) * ask.factor;
}

// the exact solution of first-order decay over the step
double extent(const rates::Ask &ask, double seconds, rates::Sizes *) {
	const Kinetics &kinetics = ask.reaction.kinetics();
	const double rt = GAS_CONSTANT * ask.temperature;
	const double rate = kinetics.prefactor * exp(-kinetics.activation / rt);
	const int64_t have = ask.state.amount[static_cast<size_t>(kinetics.in.index)];
	return static_cast<double>(have) / static_cast<double>(-ask.reaction.nu(kinetics.in)) * (1.0 - exp(-rate * ask.factor * seconds));
}

} // namespace

const rates::Law rates::FIRST_ORDER{ Kinetics::Law::FirstOrder, "first_order", false, true, false, driver, extent, nullptr };

} // namespace chem
