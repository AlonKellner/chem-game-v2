#pragma once

#include "chem/species.hpp"
#include "chem/world.hpp"

#include <span>
#include <string>
#include <vector>

// A cell's fast equilibrium as one solve (GAME_SPEC §8, A cell's equilibrium; docs/TDD_152_EQUILIBRIUM.md): the
// amounts and the temperature at which no fast reaction of the cell can go, found in the potentials of what those
// reactions conserve (chem/components.hpp), with the activities the step's affinities are made of. Real numbers
// throughout: what it gives is not a state. Nothing in the step reads it yet.
namespace chem {

struct Equilibrium {
	// false: no answer (`why` says where it stopped): what it gives is then where it stood
	bool converged = false;
	std::string why;
	int rounds = 0;
	double temperature = 0.0; // K
	// each species' amount, in quanta as CellState::amount counts them, real
	std::vector<double> quanta;
	// what is left at the answer: the largest affinity over RT among the reactions that can go, and the largest
	// component's imbalance over the cell's reacting matter
	double affinity = 0.0, imbalance = 0.0;
	// how many of the reactions given can go in the cell, how many of those are independent, and how many sums of
	// species they conserve
	int live = 0, rank = 0, components = 0;
	// the cell stands at the edge of the activity model's range (its ionic strength at MOST_IONIC_STRENGTH): what would
	// take it past is held, so some reaction that could still go stands
	bool bounded = false;
};

// An open cell's (GAME_SPEC §6: at its room's pressure, its energy its enthalpy): the amounts of greatest entropy
// that keep its enthalpy and what its fast reactions conserve. `fast`: the reactions of the equilibrium law.
// A mixture that is not there forms where it would: a liquid in a dry cell, pure, past its saturation; a gas in a cell
// that holds none where the gases that could be there would together press harder than the cell's pressure. The
// ionic strength stays within the activity model's range (`bounded`).
Equilibrium equilibrium_open(const SpeciesTable &table, std::span<const Reaction> fast, const CellState &cell, double room_pressure = P_ATMOSPHERE);

} // namespace chem
