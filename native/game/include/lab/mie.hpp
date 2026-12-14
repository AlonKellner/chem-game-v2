#pragma once

// A sphere's scattering by Mie's series (GAME_SPEC §12, Stage 457): Bohren and Huffman's BHMIE (Absorption and
// Scattering of Light by Small Particles, 1983, appendix A), its logarithmic derivative by downward recurrence. The
// lab's grains in their liquid and in air: what they turn away from the light's path, and how far forward. Pure, no
// libm (chem::portable): every machine the same bits.
namespace lab::mie {

struct Scattering {
	double q_ext = 0.0; // extinction over the geometric cross-section
	double q_sca = 0.0; // scattering over it
	double g = 0.0; // the mean cosine of the scattering (the asymmetry parameter)
};

// `x` the size parameter (2 pi r n_medium / wavelength), `n` + i`k` the sphere's index over the medium's
Scattering sphere(double x, double n, double k = 0.0);

// (data/grains.json) a solid's grains' refractive index, the sodium D line's; 0 where none is sourced
double index_of(const char *species);

// A powder's reflectance under a liquid, from its dry one (Stage 457, docs/TDD_457_THIN_HAZE.md): `dry` its deep
// reflectance in air at `nm`, its grains `d_um` across of index `n` (sodium D's, taken at every wavelength), under a
// liquid of index `liquid`. Its deep reflectance is van de Hulst's similarity form, (1 - s) / (1 + s) with s^2 what a
// grain takes over what it takes and turns aside (its transport scattering, Q_sca (1 - g), by Mie): what it takes the
// same in air and in the liquid, what it turns aside less where its index is nearer the liquid's.
double under_liquid(double dry, double d_um, double nm, double n, double liquid);

} // namespace lab::mie
