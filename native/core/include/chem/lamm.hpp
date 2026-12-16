// A solute's own front down a column (GAME_SPEC §6 "A front kept inside a layer", Stage 546): Lamm's equation (1929)
//   dc/dt = -1/A d/dz [ A (v c - D dc/dz) ],  v = D sigma(z) the fall of what is dissolved in the column's field
// on PARTS parts of the column, each of one volume, from its top down; closed at both ends. What a part holds is a share
// of the solute's whole in the column: the column's layers hold the whole numbers, a front only where in them it lies.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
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

// What `share` holds between two places, in parts from the top (even within a part)
double held_between(const std::vector<double> &share, double from, double to);

// FR1 (GAME_SPEC §18): a front is its layers': PARTS shares, none under nought, their sum one to a part in 1e9; and each
// layer's whole quanta, `held` (its reach in parts ending at `ends`), the front's between its ends to SLACK quanta, what the
// whole quanta of a gap's two sides leave it behind by. Empty where it holds, else what is off.
constexpr double SLACK = 2.5;
std::string check_FR1(const std::vector<double> &share, const std::vector<double> &ends, const std::vector<int64_t> &held);

} // namespace chem::lamm
