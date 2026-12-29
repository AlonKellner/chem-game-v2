// (Stage 574, GAME_SPEC §7; T-FND-6) The rate laws behind one interface. A rated reaction goes by a law: its driver as
// a step begins (what the guide reads), its extent over the step (what react() takes), and for a solid's surface the
// sizes its grains come to and the nuclei it bears. Each law is a file (rate_first_order.cpp, rate_surface.cpp,
// rate_solution.cpp, rate_gas.cpp); the step asks through the list alone, and a law added later is a file and a row.
// Each law's arithmetic is what the step's was, in its order: a digest depends on the last bit.
#pragma once

#include "chem/grades.hpp"
#include "chem/sim.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <span>

namespace chem::rates {

inline constexpr double WATER_KG_PER_MOL = 0.018015; // (molality's own: a kg of solvent is 55.51 mol of its liquid)

// (Stage 87; Stage 1448) the cell's solvent, quanta of water's weight: the liquids that hold what is dissolved, each by
// its mass over water's (what `molality` reads a species' amount against: thermo.cpp's Mix::solvent, term for term;
// in water alone its quanta, to the bit)
double solvent_quanta(const SpeciesTable &table, const CellState &cell);
// a species' order in the rate, nought where it has none
double order_of(const Kinetics &kinetics, SpeciesId species);

// What a law is asked of a rated reaction in a cell: the cell as the step met it (or as the guide reads it), the reaction's
// affinity there (not nought), its temperature and pressure (the cell's, or its room's), and |1 - e^(-A/RT)|
struct Ask {
	const SpeciesTable &table;
	const CellState &state;
	const Reaction &reaction;
	const CellMeta *meta = nullptr;
	double a = 0.0; // J/mol
	bool forward = true; // the affinity's way
	double temperature = 0.0; // K
	double pressure = 0.0; // Pa
	double factor = 0.0;
	double dissipation = 0.0; // W/kg of the cell's liquid: a stirrer's and its bubbles' (a law that is `stirred`)
	bool salted = true; // (Stage 386, K6) the activities' salt effect on a solution's rate
	bool breeds = true; // (Stage 270, K4) stirring breeds nuclei from crystals
	std::span<const Reaction> fast; // the cell's fast equilibria (a molecule carried as what it is bound in)
};

// (Stage 509) a solid's sizes, where it keeps them: as the step began and as the law's rate alone leaves them, and the
// change of all of them, quanta
struct Sizes {
	Grades before, after;
	double change = 0.0;
};

struct Law {
	Kinetics::Law law = Kinetics::Law::None;
	const char *name = "";
	// at a solid's surface: its grains are what it grows on or wears away, a stirrer's dissipation reaches it, and it bears
	// nuclei (`nuclei`)
	bool surface = false;
	// (Stage 509) a reaction of a solid's whole (its water's going) takes each grain alike
	bool whole = false;
	// (Stage 108) among a cell's gases, at its pressure: what a burner's mouth burns as it comes
	bool gases = false;
	// its driver as the step begins, in its law's own measure (a first order's 1/s, a surface's mol/m^2/s): what the guide
	// holds a step to by its change over the step; |f| in it
	double (*driver)(const Ask &ask) = nullptr;
	// the extent the step asks over `seconds`, quanta, in the affinity's way; `sizes`: a surface law's grains
	double (*extent)(const Ask &ask, double seconds, Sizes *sizes) = nullptr;
	// nuclei a second, where this way makes its solid from a supersaturated solution; false: it bears none this way
	bool (*nuclei)(const Ask &ask, double &per_second) = nullptr;
	// (Stage 1045) between what is dissolved: where its two reactants lie apart in a front, it goes on their overlap
	bool meets = false;
};

// The laws a reaction may be rated by, in the order they were written
std::span<const Law *const> laws();
// A reaction's law; nullptr where it is not rated (an equilibrium, none)
const Law *law_of(Kinetics::Law law);

// each law's row (the list's, rates.cpp)
extern const Law FIRST_ORDER, SURFACE, SOLUTION, GAS, AUTOCATALYTIC, SCALE;

} // namespace chem::rates
