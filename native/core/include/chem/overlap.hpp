// (Stage 1045, GAME_SPEC §7 "Reactions on an overlap") Where two reactants that lie apart meet: the overlap of their two
// profiles across a front between two layers (Stage 909: a front is an age on its link). A shape of a few numbers, read at
// points that hold nothing: the layers' amounts, the front's age and what has reacted in it are all it is made of
#pragma once

namespace chem {

// One reaction, first order in each of two dissolved species a and b, across one front
struct Overlap {
	double age = 0.0; // s
	double reach = 0.0; // m: the layers' middles apart, past which a front is no wider (as its path is, Stage 909)
	double upper = 0.0, lower = 0.0; // m: the layers' depths
	double d_a = 0.0, d_b = 0.0; // m^2/s
	double nu_a = 0.0, nu_b = 0.0; // what an extent uses up of each (nought: it is no reactant, a catalyst)
	double a_upper = 0.0, a_lower = 0.0, b_upper = 0.0, b_lower = 0.0; // mol/m^3: the layers' means
	double reacted_upper = 0.0, reacted_lower = 0.0; // mol/m^2: the reaction's extent in the front since it was made, in each layer
};

struct OverlapRead {
	double upper = 1.0, lower = 1.0; // the reaction's rate in each layer, of its rate with that layer mixed
	double front_upper = 0.0, front_lower = 0.0; // the share of that rate that is in the front, not in the layer past it
};

// a mixed layer's read (1, 1) where there is no front: no age, or nothing apart
OverlapRead read_overlap(const Overlap &o);

} // namespace chem
