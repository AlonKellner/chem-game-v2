#pragma once
// An analytical ultracentrifuge's scan (GAME_SPEC §13 analytical ultracentrifuge; Stage 546, T-SEP-10): the absorbance of
// the cell in its first place against radius, read while the rotor turns, its solvent's taken off as its reference
// sector's; and what is read of a boundary in it. Pure.
#include "chem/optics.hpp"

#include <cstdint>
#include <optional>
#include <vector>

namespace lab::scan {

// The scanner (data/centrifuges.json, `analytical_ultracentrifuge`, `scan`)
struct Model {
	double first_nm = 380.0, last_nm = 780.0; // its light here (the simulation's; the machine's own 190 to 800)
	double path_cm = 1.2; // what the light crosses of a sector
	double inner_mm = 57.5, outer_mm = 72.0, step_mm = 0.1; // the radii it scans
	double resolution = 0.001, most = 2.0; // absorbance: what it reads to, and at most
	double radius_mm = 0.01; // a radius: what it reads to
};
const Model &model();
// the radii it scans, mm
const std::vector<double> &radii();

// A boundary in a scan `a` over `mm` (rising radii): where the absorbance passes half the plateau ahead of it, and its
// spread, the standard deviation of the error function whose quarters stand where its quarters do. None where the cell is
// not cleared behind it, or has no plateau ahead (it has reached the foot, or is at its rest).
struct Boundary {
	double middle_mm = 0.0, spread_mm = 0.0, plateau = 0.0;
};
std::optional<Boundary> boundary(const std::vector<double> &mm, const std::vector<double> &a);

// A colour by daylight (D65) through an absorbance at each nanometre, as a screen shows it (0xRRGGBBAA)
uint32_t seen_through(const chem::optics::Spectrum &a);
inline constexpr size_t SEEN_EVERY = 1; // (its radii a colour is made at)

} // namespace lab::scan
