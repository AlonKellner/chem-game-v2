#pragma once

#include "chem/species.hpp"

#include <span>
#include <string>
#include <string_view>
#include <vector>

// The planner (GAME_SPEC §13, Stage 60; docs/CURRICULUM.md S3), pure: a target (a species, its mass) and the route the
// student chooses to it, from the target back: each step a reaction that makes what the step before it needs, and the
// yield the student expects of it. Worked back, every step's reaction runs as far as its product is needed over its
// yield, and every reactant it uses is needed in turn: the one the next step makes is carried down the route, the
// others are bought (the acid, the base, the water).
namespace lab::plan {

struct Step {
	int reaction = -1; // into the reactions the planner is given (Stage 148: the lab's, Lab::tables())
	double yield = 1.0; // a share, (0, 1]
};

struct Need {
	chem::SpeciesId species;
	std::string formula;
	double mol = 0.0, g = 0.0;
	int step = 0; // the step that needs it
	bool carried = false; // made by the next step (an intermediate), not bought
};

struct Plan {
	bool ok = false;
	std::string why;
	std::vector<double> extents; // each step's, mol of its reaction
	std::vector<chem::SpeciesId> made; // what each step makes for the one before it (the target for the first)
	std::vector<Need> needs; // every reactant of every step, in the route's order
};

// The route from `target` back, among `reactions` (Stage 148: the lab's own; a step's reaction an index into them). A
// step's reaction must make what it is asked for: the target, or a reactant of the step before it (the first such
// reactant that reaction makes).
Plan work_back(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, chem::SpeciesId target, double target_g, const std::vector<Step> &route);

// The reactions among `reactions` that make a species (the planner's choices for a step), as indices into them
std::vector<int> makers(std::span<const chem::Reaction> reactions, chem::SpeciesId species);

// (Stage 1898) The species TYPED asks for: a formula as it is written; else a substance's name, everyday or scientific, in any case, its
// oxidation numbers left out or not ("copper oxide", "copper(II) oxide"); else a formula in any case ("cuo"), where it can mean only
// one. Of a formula's species the solid first, then dissolved, liquid, gas. None: `several` tells those it could be, if it could be some.
struct Target {
	chem::SpeciesId species;
	std::vector<std::string> several; // names or formulas, as they are to be typed
	bool as_typed = false; // false: what was typed is a formula in another case, and its own writing should be told
};
Target find_target(const chem::SpeciesTable &table, std::string_view typed);

} // namespace lab::plan
