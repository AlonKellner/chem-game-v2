// (Stage 574, GAME_SPEC §7; T-FND-6) The list of rate laws, and what they share (rates.hpp)
#include "rates.hpp"

#include <array>

namespace chem {
namespace rates {

// (Stage 87) the cell's liquid, quanta (what `molality` reads a species' amount against)
double solvent_quanta(const SpeciesTable &table, const CellState &cell) {
	double solvent = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		if (cell.amount[s] > 0) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			solvent += def.phase == Phase::Liquid && !def.wall && def.dissolves ? static_cast<double>(cell.amount[s]) * def.solvent_weight : 0.0;
		}
	}
	return solvent;
}

double order_of(const Kinetics &kinetics, SpeciesId species) {
	for (int32_t o = 0; o < kinetics.order_count; ++o) {
		if (kinetics.orders[static_cast<size_t>(o)].species == species) {
			return kinetics.orders[static_cast<size_t>(o)].order;
		}
	}
	return 0.0;
}

namespace {
constexpr std::array<const Law *, 6> LIST{ &FIRST_ORDER, &SURFACE, &SOLUTION, &GAS, &AUTOCATALYTIC, &SCALE };
} // namespace

std::span<const Law *const> laws() {
	return LIST;
}

const Law *law_of(Kinetics::Law law) {
	for (const Law *l : LIST) {
		if (l->law == law) {
			return l;
		}
	}
	return nullptr;
}

} // namespace rates
} // namespace chem
