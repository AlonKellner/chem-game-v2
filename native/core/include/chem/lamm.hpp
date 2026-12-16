// A solute's own front down a column (GAME_SPEC §6 "A front kept inside a layer", Stage 546): Lamm's equation (1929)
//   dc/dt = -1/A d/dz [ A (v c - D dc/dz) ],  v = D sigma(z) the fall of what is dissolved in the column's field
// on PARTS parts of the column, each of one volume, from its top down; closed at both ends. What a part holds is a share
// of the solute's whole in the column: the column's layers hold the whole numbers, a front only where in them it lies.
#pragma once

#include <cstddef>
#include <vector>

namespace chem::lamm {

constexpr size_t PARTS = 512;

// The column a front runs down, part by part from the top: `volume` one part's (m^3); for each of the PARTS - 1 gaps the
// cross-section between two parts' middles `across` (m^2) and their distance `apart` (m), and the solute's rest exponent
// there `sigma` (1/m, (M - v rho) a / RT: positive, it goes down)
struct Path {
	double volume = 0.0;
	std::vector<double> across, apart, sigma;
};

// `share` (PARTS of them, summing to one) carried `dt` seconds on at diffusion `d` (m^2/s), each gap's flux Scharfetter
// and Gummel's (at rest the thermodynamic rest exactly), in steps in which nothing falls past FALLS parts' length: each
// of two implicit stages (Alexander's, second order, L-stable). Its sum is kept.
void carry(std::vector<double> &share, const Path &path, double d, double dt);

} // namespace chem::lamm
