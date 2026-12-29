// (Stage 574, GAME_SPEC §7; T-FND-6) In solution: k(T) times each species' molality to its order (GAME_SPEC §7, Stage 87), the activities' salt effect
#include "rates.hpp"

#include "chem/math.hpp"

#include <cmath>
#include <cstdint>

namespace chem {

using rates::solvent_quanta;
using rates::order_of;
using rates::WATER_KG_PER_MOL;

namespace {

// k(T) times each species' molality to its order, but `skip`'s
double solution_rate_without(const CellState &cell, const Kinetics &kinetics, double temperature, double liquid, SpeciesId skip) {
	double rate = kinetics.prefactor * exp(-kinetics.activation / (GAS_CONSTANT * temperature));
	for (int32_t o = 0; o < kinetics.order_count; ++o) {
		const RateOrder &order = kinetics.orders[static_cast<size_t>(o)];
		if (order.species == skip || order.order == 0.0) {
			continue;
		}
		const double m = static_cast<double>(cell.amount[static_cast<size_t>(order.species.index)]) / (liquid * WATER_KG_PER_MOL);
		rate *= order.order == 1.0 ? m : pow(m, order.order);
	}
	return rate;
}

} // namespace

double solution_rate(const SpeciesTable &table, const CellState &cell, const Kinetics &kinetics, double temperature, bool salt_effect) {
	const double liquid = solvent_quanta(table, cell);
	if (!(liquid > 0.0) || !(temperature > 0.0)) {
		return 0.0;
	}
	// (Stage 386, K6 off: no salt effect, its activity factor 1)
	const double rest = solution_rate_without(cell, kinetics, temperature, liquid, kinetics.in) * (salt_effect ? exp(rate_activity(table, cell, kinetics, temperature)) : 1.0);
	const double n = order_of(kinetics, kinetics.in);
	const double m = static_cast<double>(cell.amount[static_cast<size_t>(kinetics.in.index)]) / (liquid * WATER_KG_PER_MOL);
	return rest * (n == 1.0 ? m : pow(m, n));
}

double solution_extent(const SpeciesTable &table, const CellState &cell, const Kinetics &kinetics, int32_t nu, double rt, double factor, bool forward, double seconds,
		bool salt_effect) {
	const double liquid = solvent_quanta(table, cell);
	if (!(liquid > 0.0) || nu <= 0) {
		return 0.0;
	}
	const double temperature = rt / GAS_CONSTANT;
	const double per = liquid * WATER_KG_PER_MOL; // quanta of a species per mol/kg of it
	const double m = static_cast<double>(cell.amount[static_cast<size_t>(kinetics.in.index)]) / per;
	const double n = order_of(kinetics, kinetics.in);
	// k', mol/kg/s per m^n: the activities as they are at the step's start (Brønsted and Bjerrum's salt effect)
	const double held = solution_rate_without(cell, kinetics, temperature, liquid, kinetics.in) * (salt_effect ? exp(rate_activity(table, cell, kinetics, temperature)) : 1.0) * factor;
	if (!forward) {
		return held * (n == 1.0 ? m : pow(m, n)) * seconds * per;
	}
	const double decay = static_cast<double>(nu) * held * seconds;
	double after = 0.0;
	if (n == 1.0) {
		after = m * exp(-decay);
	} else {
		const double base = pow(m, 1.0 - n) + (n - 1.0) * decay;
		after = base > 0.0 ? pow(base, 1.0 / (1.0 - n)) : 0.0; // (an order under 1 runs out in a finite time)
	}
	return (m - after) / static_cast<double>(nu) * per;
}

namespace {

double driver(const rates::Ask &ask) {
	const SpeciesTable &table = ask.table;
	const CellState &state = ask.state;
	const Kinetics &kinetics = ask.reaction.kinetics();
	double driver = 0.0;
	const double liquid = solvent_quanta(table, state);
	if (liquid > 0.0) {
		driver = solution_rate_without(state, kinetics, ask.temperature, liquid, kinetics.in) * (ask.salted ? exp(rate_activity(table, state, kinetics, ask.temperature)) : 1.0) * ask.factor;
		if (!ask.forward) { // (made, not used up: nothing of it is integrated)
			const double m = static_cast<double>(state.amount[static_cast<size_t>(kinetics.in.index)]) / (liquid * WATER_KG_PER_MOL), n = order_of(kinetics, kinetics.in);
			driver *= n == 1.0 ? m : pow(m, n);
		}
	}
	return driver;
}

double extent(const rates::Ask &ask, double seconds, rates::Sizes *) {
	const Kinetics &kinetics = ask.reaction.kinetics();
	return solution_extent(ask.table, ask.state, kinetics, -ask.reaction.nu(kinetics.in), GAS_CONSTANT * ask.temperature, ask.factor, ask.forward, seconds, ask.salted);
}

} // namespace

const rates::Law rates::SOLUTION{ Kinetics::Law::Solution, "solution", false, false, false, driver, extent, nullptr, true };

} // namespace chem
