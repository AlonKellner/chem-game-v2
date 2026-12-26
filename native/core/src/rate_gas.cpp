// (Stage 574, GAME_SPEC §7; T-FND-6) Among gases (Stage 108): k(T) times each ordered gas's concentration to its order, at the cell's pressure
#include "rates.hpp"

#include "chem/math.hpp"

#include <cmath>
#include <cstdint>

namespace chem {

using rates::solvent_quanta;
using rates::order_of;
using rates::WATER_KG_PER_MOL;

namespace {

// (Stage 108) the cell's gas volume at T and P, cm^3; and k(T) times each ordered gas's concentration (mol/cm^3) to its
// order, but `skip`'s
double gas_cm3(const SpeciesTable &table, const CellState &cell, double temperature, double pressure) {
	double gas = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		if (cell.amount[s] > 0 && table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas) {
			gas += static_cast<double>(cell.amount[s]);
		}
	}
	return pressure > 0.0 ? gas * MOL_PER_QUANTUM * GAS_CONSTANT * temperature / pressure * 1e6 : 0.0;
}

double gas_rate_without(const CellState &cell, const Kinetics &kinetics, double temperature, double cm3, SpeciesId skip) {
	double rate = kinetics.prefactor * exp(-kinetics.activation / (GAS_CONSTANT * temperature));
	for (int32_t o = 0; o < kinetics.order_count; ++o) {
		const RateOrder &order = kinetics.orders[static_cast<size_t>(o)];
		if (order.species == skip || order.order == 0.0) {
			continue;
		}
		const double c = static_cast<double>(cell.amount[static_cast<size_t>(order.species.index)]) * MOL_PER_QUANTUM / cm3;
		rate *= order.order == 1.0 ? c : pow(c, order.order);
	}
	return rate;
}

} // namespace

double gas_rate(const SpeciesTable &table, const CellState &cell, const Kinetics &kinetics, double temperature, double pressure) {
	const double cm3 = gas_cm3(table, cell, temperature, pressure);
	if (!(cm3 > 0.0) || !(temperature > 0.0)) {
		return 0.0;
	}
	const double n = order_of(kinetics, kinetics.in);
	const double c = static_cast<double>(cell.amount[static_cast<size_t>(kinetics.in.index)]) * MOL_PER_QUANTUM / cm3;
	return gas_rate_without(cell, kinetics, temperature, cm3, kinetics.in) * (n == 1.0 ? c : pow(c, n)) * cm3;
}

double gas_extent(const SpeciesTable &table, const CellState &cell, const Kinetics &kinetics, int32_t nu, double temperature, double pressure, double factor, bool forward, double seconds) {
	const double cm3 = gas_cm3(table, cell, temperature, pressure);
	if (!(cm3 > 0.0) || nu <= 0 || !(temperature > 0.0)) {
		return 0.0;
	}
	const double per = cm3 / MOL_PER_QUANTUM; // quanta of a gas per mol/cm^3 of it
	const double c = static_cast<double>(cell.amount[static_cast<size_t>(kinetics.in.index)]) / per;
	const double n = order_of(kinetics, kinetics.in);
	const double held = gas_rate_without(cell, kinetics, temperature, cm3, kinetics.in) * factor; // mol/cm^3/s per C_in^n
	if (!forward) {
		return held * (n == 1.0 ? c : pow(c, n)) * seconds * per;
	}
	const double decay = static_cast<double>(nu) * held * seconds;
	double after = 0.0;
	if (n == 1.0) {
		after = c * exp(-decay);
	} else {
		const double base = pow(c, 1.0 - n) + (n - 1.0) * decay;
		after = base > 0.0 ? pow(base, 1.0 / (1.0 - n)) : 0.0; // (an order under 1 runs out in a finite time)
	}
	return (c - after) / static_cast<double>(nu) * per;
}

namespace {

double driver(const rates::Ask &ask) {
	const CellState &state = ask.state;
	const Kinetics &kinetics = ask.reaction.kinetics();
	double driver = 0.0;
	const double cm3 = gas_cm3(ask.table, state, ask.temperature, ask.pressure);
	if (cm3 > 0.0) {
		driver = gas_rate_without(state, kinetics, ask.temperature, cm3, kinetics.in) * ask.factor;
		if (!ask.forward) {
			const double conc = static_cast<double>(state.amount[static_cast<size_t>(kinetics.in.index)]) * MOL_PER_QUANTUM / cm3, n = order_of(kinetics, kinetics.in);
			driver *= n == 1.0 ? conc : pow(conc, n);
		}
	}
	return driver;
}

double extent(const rates::Ask &ask, double seconds, rates::Sizes *) {
	const Kinetics &kinetics = ask.reaction.kinetics();
	return gas_extent(ask.table, ask.state, kinetics, -ask.reaction.nu(kinetics.in), ask.temperature, ask.pressure, ask.factor, ask.forward, seconds);
}

} // namespace

const rates::Law rates::GAS{ Kinetics::Law::Gas, "gas", false, false, true, driver, extent, nullptr };

} // namespace chem
