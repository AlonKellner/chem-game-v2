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
// Frost: six-armed crystals (ice is hexagonal; frost on glass at -15 C grows as plates and dendrites), drawn from what
// frost is measured to be (the user's: "based on actual data"). Its layer's thickness from its mass by the measured
// thickness and density (FROST_LAYER_CM); its crystals as tall as it is and as close as they are wide, from the frozen
// drops it starts from (FROST_BASE_CM), the one of each four the next octave keeps growing on as the others are buried
// (dew's octaves); what it stops by its optical depth, its grains the frozen drops' size (FROST_GRAIN_CM); translucent,
// each arm a prism that turns the rays across it.
//
// Soot (Stage 538, GAME_SPEC §11 "Soot"): a film of grains far under a pixel, dark and turning nothing: it stops
// 1 - exp(-s m) of what is seen through it, m its grams a square metre along the line of sight (a face seen aslant holds
// more of it: 1 / cos, as far as FILM_ASLANT), smooth up the wall from ring to ring.
#include "lab/glassware.hpp"
#include "lab/optics_print.hpp"
#include "lab/walls.hpp"

#include <cstdint>
#include <vector>

namespace lab::coat {

enum class Kind : int { Drops = 1, Crystals = 2, Film = 3 };

// what the shader's block holds of a ring: its band of the face drawn (cm over the vessel's foot), the face's radius
// at its two ends (cm), and what lies on it: drops' mean radius (cm) and the share of the glass they cover; frost's
// layer's thickness (cm) and its optical depth; a film's, FILM_CM, its optical depth straight through it (FILM_DEPTH at
// most: black), and what it stops seen aslant and straight
struct Ring {
	double from = 0.0, to = 0.0, r_from = 0.0, r_to = 0.0;
	double size = 0.0, covered = 0.0;
	double stop = 0.0; // drops: what a drop under a pixel stops of what it covers (print::DEW_STOP_*'s by its radius)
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
// Frost from the data (docs/DATA_SOURCES.md "Frost's layer, Stage 441"). Its layer's thickness, cm, FROST_LAYER_CM
// sqrt(its mass in g/m^2): Okoroafor and Newborough's delta = 0.20 t^0.50 (mm, min; -10 C, 80 % RH, Sommers et al. 2016
// eq. 7) and Hermes et al.'s rho = 2.2 Ja^-1.5 sqrt(t) (kg/m^3, s; Ja 1.15) give m = 2.76 g/m^2 a minute, so delta =
// 0.120 mm sqrt(m). Its crystals start from frozen drops 69 um apart (Micromachines 13 (2022) 1906: 2.11e8 a m^2,
// 63.0 um across, -15 C): the octaves' cells FROST_BASE_CM 2^n, the layer from one to two of them; each crystal's arms
// FROST_ARM_SHARE of the layer (a crystal as wide as the layer is tall), their width FROST_HALF_SHARE of an arm. Its
// optical depth tau = 1.5 m / (rho_ice r) (porous ice of grains r, each stopping twice its section: FROST_GRAIN_CM, the
// frozen drops' radius), so it stops 1 - exp(-tau) of what is seen through it, turned back white: on its crystals
// FROST_GAIN times the mean (design), between them the rest
constexpr double FROST_LAYER_CM = 0.01203, FROST_BASE_CM = 0.00688, FROST_GRAIN_CM = 0.00315;
constexpr double FROST_ARM_SHARE = 0.5, FROST_HALF_SHARE = 0.0667, FROST_GAIN = 2.0, FROST_TILT = 0.15;
constexpr double FROST_AREA = 1.52; // a crystal's area over its arm squared: six arms and their branches
constexpr double ICE_G_CM3 = 0.917;
// a frost's layer's thickness (cm) and optical depth at its mass a face (g/m^2)
double frost_layer_cm(double g_m2);
double frost_tau(double g_m2);
// what a frost stops of the glass, its mean (optics_pixel.glsl's frost_octave and frost_taus)
double frost_stop(double layer_cm, double tau);
constexpr int FROST_ARMS = 6;
// Soot's film (docs/DATA_SOURCES.md "Soot on glass, Stage 538"): it stops SOOT_M2_G of light a gram (8.7 +- 1.1 m^2/g at
// 633 nm, Mulholland and Johnsson 1999; taken for the whole of the visible: a thin film's brown is lost)
constexpr double SOOT_M2_G = 8.7, FILM_DEPTH = 8.0, FILM_ASLANT = 4.0, FILM_CM = 1e-4;
double film_depth(double g_m2); // straight through it
constexpr double FILM_UNSEEN = 0.002; // what a film stops, seen aslant, under which it is not drawn (half a screen's shade)

// a coat's texture from a vessel's coats of one species (all liquid: drops; else crystals), each ring's coat, the drops'
// contact angle (cos), the ice's index, what a crystal lets through. `above`: an inside coat's floor (cm)
Texture of(const glass::Vessel &g, const std::vector<walls::Ring> &rings, const std::vector<print::Coat> &coats, Kind kind, uint32_t seed,
		double above, double index, double clear);

// the shader's block (optics_pixel.glsl's coat_*): a head of four vec4s (kind, rings, seed, side; axis x, foot y, px/cm,
// floor; pivot, its turn's cosine and sine; index, clear, the contact angle's sine, eps), then two a ring (from, to, its
// radii there; size, covered, stop, mean stop)
std::vector<float> block(const Texture &t, const Placed &p);
constexpr int HEAD_VECS = 4, RING_VECS = 2;
// where in a block the height is under which none of it is drawn, and what stands there of a coat whose edge is its vessel's
// liquid's surface as drawn (OpticsPrint::over)
constexpr size_t EDGE = 7;
constexpr float EDGE_OVER = -1.0f;

// (Stage 518) A coat is drawn as it was until it can be told from that: a kept ray that it turns stands until then (its
// block is of its body's shape tag), and a coat moves at every step of the lab, by a ten-thousandth. `now` can be
// told from `was` (two blocks about their own foot, placed nowhere: block(t, Placed{})) at `px_cm` pixels a cm: a ring's
// drops' radius or its frost's layer by HELD_SIZE of it and HELD_PX of a pixel (a mist's drops, under a pixel, are seen by
// what they stop alone; a frost by the light through it and its crystals' arms' reach, Stage 568), a share of light or of the
// glass by HELD_SHARE, the liquid's edge by HELD_PX, or anything else of it at all
constexpr double HELD_SIZE = 0.01, HELD_SHARE = 0.01, HELD_PX = 1.0 / 16.0;
// a mist's and a frost's: drops under half a pixel in radius, told by the cube root of the light through them (OPTICS_COLOUR_HELD)
constexpr double MIST_PX = 0.5, HELD_LIGHT = 1.0 / 200.0;
// `now` with each ring that cannot be told from what it was as it was, until one can be, and then those half as far too: what is drawn. All of it where anything but its
// rings can be told
std::vector<float> held(const std::vector<float> &was, std::vector<float> now, double px_cm);
// (Stage 577, the user's choice) and taken up by a coat at most every TAKEN_EVERY_MS of the screen's clock: what held() would draw
// anew waits, `was` drawn as it was, until that long since the coat last took any up (`taken_ms`, set when it does). A coat
// growing on many rings, each told apart at its own frame, had the pixels about them traced again before they settled, and
// never settled (a boiling mixture's tubes: TDD 570 §4); taken up together, they do between. A first block, or one whose
// head can be told (another coat), is taken at once
constexpr double TAKEN_EVERY_MS = 250.0;
std::vector<float> taken(const std::vector<float> &was, std::vector<float> now, double px_cm, double screen_ms, double &taken_ms);
// Between which heights (cm over the vessel's foot) a block placed on the screen shows anything else than another did: what
// lies on the rings that changed reaches their neighbours' middles, and a drop its radius past that. False where that is
// not said: all of it (a vessel turned, placed elsewhere, another's coat)
bool changed(const std::vector<float> &was, const std::vector<float> &now, double &from, double &to);
// the heights (cm over the vessel's foot) a block's coat lies between: its rings with something on them, over its liquid's
// edge; false where nothing lies anywhere
bool heights(const std::vector<float> &b, double &lo, double &hi);
// a block placed on the screen
void place_block(std::vector<float> &b, const Placed &p);

// the block's place on the screen moved by a view: a place (x, y) to (ox + scale x, oy + scale y), its pixels a cm times
// `scale`
void move_block(std::vector<float> &b, float scale, float ox, float oy);

} // namespace lab::coat
