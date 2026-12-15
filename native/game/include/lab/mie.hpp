#pragma once

// A sphere's scattering by Mie's series (GAME_SPEC §12, Stage 457): Bohren and Huffman's BHMIE (Absorption and
// Scattering of Light by Small Particles, 1983, appendix A), its logarithmic derivative by downward recurrence. The
// lab's grains in their liquid and in air: what they turn away from the light's path, and how far forward. Pure, no
// libm (chem::portable): every machine the same bits.
#include <vector>

namespace lab::mie {

struct Scattering {
	double q_ext = 0.0; // extinction over the geometric cross-section
	double q_sca = 0.0; // scattering over it
	double g = 0.0; // the mean cosine of the scattering (the asymmetry parameter)
};

// `x` the size parameter (2 pi r n_medium / wavelength), `n` + i`k` the sphere's index over the medium's
Scattering sphere(double x, double n, double k = 0.0);
// (Stage 502) A grain past this size, um, scatters as one of this size: light goes through it as rays, and what it turns
// aside over its shadow no longer follows its size (ice, salts and oxides of 1.31 to 2.4 in water and a glycol, 1 mm
// against 4 mm: a powder's reflectance within 0.005, at the most 0.014; docs/TDD_502_SIDE_BY_SIDE_COST.md), where the
// series has as many terms as the size parameter
inline constexpr double RAYS_UM = 1000.0;

// (Stage 502) the same, the last few kept by their exact `x` and `n`: a scene asks each suspended solid's again at every
// frame, and its terms are as many as `x` (a 4 mm crystal's 30,000: 0.6 ms)
Scattering sphere_kept(double x, double n);

// (data/grains.json) a solid's grains' refractive index, the sodium D line's; 0 where none is sourced
double index_of(const char *species);
// (data/grains.json's `placed_in`) the index of what a solid's colour row was placed in: water's (1.333) for a
// precipitate's placed by eye as it is seen in its liquid, else air's (1: a dry powder's)
double placed_in(const char *species);

// A powder's reflectance under a liquid, from its dry one (Stage 457, docs/TDD_457_THIN_HAZE.md): `dry` its deep
// reflectance in air at `nm`, its grains `d_um` across of index `n` (sodium D's, taken at every wavelength), under a
// liquid of index `liquid`. Its deep reflectance is van de Hulst's similarity form, (1 - s) / (1 + s) with s^2 what a
// grain takes over what it takes and turns aside (its transport scattering, Q_sca (1 - g), by Mie): what it takes the
// same in air and in the liquid, what it turns aside less where its index is nearer the liquid's.
double under_liquid(double dry, double d_um, double nm, double n, double liquid);

// The same by a grain's scattering in the liquid over in air (`ratio`, Q_sca (1 - g) each): the dry reflectance's
// similarity s^2 becomes s^2 / (s^2 + (1 - s^2) ratio)
double wet_reflectance(double dry, double ratio);

// That ratio at each nm from `first_nm`, `count` of them (Mie at every 20 nm, read between linearly), kept for the
// grain's index, its size to a 200th (to RAYS_UM at the most) and the liquid's index to a thousandth: a scene asks it of each solid every frame
// (a copy: the next call may move what is kept)
std::vector<double> scatter_ratio(double n, double d_um, double liquid, double first_nm, int count);

// (Stage 502) A colour row (each nm from `first_nm`, `darker` its factor) as its grains stand in what is around them
// (index `around`), where it was placed in `placed`: wet_reflectance at each nm by the one ratio over the other. Kept
// as scatter_ratio's are, by the same steps of size and index and the row itself: the same bits as worked out anew.
// (The kept one: until the next call on this thread)
const std::vector<double> &wet_row(const double *row, int count, double darker, double n, double d_um, double around, double placed, double first_nm);

} // namespace lab::mie
