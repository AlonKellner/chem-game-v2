#pragma once
// A coat on a vessel's glass drawn as a texture (GAME_SPEC §11 "Deposits", "Drawn as drops", Stage 441): dew's drops and
// frost's crystals, made by the pass's shader at each place it reads (optics_pixel.glsl, coat_seen) from a few numbers
// a ring of the vessel's wall, so a drop is as fine as the view shows it, at any zoom. What this gives the shader: each
// ring's band of the face, the face's radius there, what lies on it (dew's drops' mean radius and the share they cover;
// frost's share grown) and how it is placed on the screen. Pure.
//
// Dew (the user's: "microscopic drops merging again and again, getting bigger and bigger"): drops at sites of a lattice
// nested in octaves on the glass, one site a cell. At a mean radius R its cells are KAPPA R wide, KAPPA = sqrt(pi / eps)
// (eps the share its drops cover: walls::dew_coverage), so as many drops cover eps of the glass. Each cell of the next
// octave holds one of its four children's sites, its winner; as R grows through the octave the winner grows on, each
// loser grows until it meets its winner, stops, and is covered by it as it grows (the larger drop is drawn over the
// smaller where both are), gone by the octave's end: four drops become one, twice as wide, with no pop. A drop's growth is
// its own, a few per cent either way (a hash of its cell), so which is larger is never a tie. Each drop a cap meeting the
// glass at its contact angle: a lens that turns the rays through it toward its middle (the pass bends the ray it is
// seen by: what is behind it, the vessel's contents, its far wall, the room, is seen through it, upside down and small),
// white at its rim where little light gets through. Drops under a pixel are read as their mean: a mist stopping what a
// fog of them stops (print::DEW_STOP_*).
//
// Frost: six-armed crystals (ice is hexagonal; frost on glass at -15 C grows as plates and dendrites), at sites of one
// lattice. Frost nucleates over the whole cold glass at once: every site's crystal starts within the ring's first microns
// of ice and grows with its depth; translucent, each arm a prism that turns the rays across it, whiter as the layer
// thickens, and between them a fine mat too small to draw, read as its share (the user's: frost "barely visible").
#include "lab/glassware.hpp"
#include "lab/optics_print.hpp"
#include "lab/walls.hpp"

#include <cstdint>
#include <vector>

namespace lab::coat {

enum class Kind : int { Drops = 1, Crystals = 2 };

// what the shader's block holds of a ring: its band of the face drawn (cm over the vessel's foot), the face's radius
// at its two ends (cm), and what lies on it: drops' mean radius (cm) and the share of the glass they cover; crystals'
// ice's depth (cm, its volume over the face) and the share their mat covers
struct Ring {
	double from = 0.0, to = 0.0, r_from = 0.0, r_to = 0.0;
	double size = 0.0, covered = 0.0;
	double stop = 0.0; // drops: what a drop under a pixel stops of what it covers (print::DEW_STOP_*'s by its radius);
	// crystals: what a crystal stops at its depth
	double mean_stop = 0.0; // crystals: what the coat stops of the glass, its mean (the flat mode's tint)
};

// where the vessel is drawn: its axis's x and its foot's y on the screen (pixels), its pixels a cm, and its turn about a
// pivot (a held pour's)
struct Placed {
	double axis_x = 0.0, foot_y = 0.0, px_cm = 1.0;
	double pivot_x = 0.0, pivot_y = 0.0, cos_turn = 1.0, sin_turn = 0.0;
};

// a coat's texture: its kind, its face (outside or in), the height under which none of it is drawn (an inside coat's,
// where its liquid meets the glass), its piece's seed, its drops' or crystals' index, what light a crystal lets through,
// its drops' contact angle's sine and the share of the glass they cover grown
struct Texture {
	Kind kind = Kind::Drops;
	bool outside = true;
	double above = 0.0;
	uint32_t seed = 0;
	double index = 1.333, clear = 0.0, sin_theta = 0.0, eps = 1.0;
	std::vector<Ring> rings;
};

// The constants of what is drawn (design: the look, the user's to judge; GAME_SPEC §11 "Drawn as drops")
constexpr double DROP_JITTER = 0.08; // a drop's growth, its own: 1 +- 4 %
constexpr double DROP_ORDER = 0.04; // two drops' overlap passes from one to the other as their radii pass, over this share
constexpr double DROP_FADE = 0.5; // a loser is covered by its octave's end, gone after this share of it
constexpr double DROP_EDGE_STOP = 0.3, DROP_EDGE_WIDTH = 0.2; // its rim's white: what the outer fifth of its radius stops at most
constexpr double FROST_CELL_CM = 0.2, FROST_ARM_CM = 0.09, FROST_HALF_CM = 0.006, FROST_TILT = 0.15;
constexpr double FROST_CLEAR = 0.6; // what a thin crystal lets through of the light behind it (the rest turned back white)
// (the user's: frost "barely visible") every site's crystal started by FROST_START_CM of the ring's ice (some seconds of
// a cold glass in humid air), each grown 1 - exp(-its depth past its start / FROST_GROW_CM) of its most; what a crystal
// lets through falls from FROST_CLEAR to FROST_CLEAR_THICK over FROST_WHITE_CM (a thickening porous layer scatters
// more); a fine mat between the crystals covers 1 - exp(-depth / FROST_MAT_CM) of the rest, stopping FROST_MAT_STOP of
// what a crystal does
constexpr double FROST_START_CM = 2e-4, FROST_GROW_CM = 8e-4;
constexpr double FROST_CLEAR_THICK = 0.2, FROST_WHITE_CM = 1.5e-3;
constexpr double FROST_MAT_CM = 3e-3, FROST_MAT_STOP = 0.5;
constexpr double FROST_MEAN = 0.3078; // a crystal grown whole: its share of its cell (optics_pixel.glsl's FROST_MEAN)
// frost's crystals' mean share of the glass at its ice's depth (cm), as many as overlap at random (optics_pixel.glsl's
// frost_mean): 1 - exp(-FROST_MEAN times the mean of a site's grown size squared)
double frost_cover(double depth_cm);
constexpr int FROST_ARMS = 6;

// a coat's texture from a vessel's coats of one species (all liquid: drops; else crystals), each ring's coat, the drops'
// contact angle (cos), the ice's index, what a crystal lets through. `above`: an inside coat's floor (cm)
Texture of(const glass::Vessel &g, const std::vector<walls::Ring> &rings, const std::vector<print::Coat> &coats, Kind kind, uint32_t seed,
		double above, double index, double clear);

// the shader's block (optics_pixel.glsl's coat_*): a head of four vec4s (kind, rings, seed, side; axis x, foot y, px/cm,
// floor; pivot, its turn's cosine and sine; index, clear, the contact angle's sine, eps), then two a ring (from, to, its
// radii there; size, covered, stop, mean stop)
std::vector<float> block(const Texture &t, const Placed &p);
constexpr int HEAD_VECS = 4, RING_VECS = 2;

// the block's place on the screen moved by a view: a place (x, y) to (ox + scale x, oy + scale y), its pixels a cm times
// `scale`
void move_block(std::vector<float> &b, float scale, float ox, float oy);

} // namespace lab::coat
