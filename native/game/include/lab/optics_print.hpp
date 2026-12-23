#pragma once

#include "lab/glassware.hpp"
#include "lab/walls.hpp"

#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

// A vessel's print (GAME_SPEC §12.3, "A vessel's print"; Stage 345): its graduations and their numbers, enamel on the
// outside of its glass, facing the eye. Each line and each stroke of a number is a straight stroke; the pass reads the
// print as one opaque thing of the lab whose outline is within half its width of its nearest stroke (OpticsBody::Print).
namespace lab::print {

// a stroke in the vessel's own frame: x across from its axis as seen (cm: the place on its outside's arc, as the
// eye sees it), y up from its foot (cm); `half` half its width (cm); (Stage 584) a crystal's face toward the eye, its
// unit normal in the same frame (z away from the eye: under nought facing it), none (0, 0, 0) for a mark's stroke
struct Stroke {
	double x0 = 0.0, y0 = 0.0, x1 = 0.0, y1 = 0.0, half = 0.0;
	double nx = 0.0, ny = 0.0, nz = 0.0;
};

// every stroke of a piece's print whose marks are off by its print's scale `scale` (a value P printed at its true volume
// P / scale: ItemView::print_scale); none for a piece without a print
std::vector<Stroke> strokes(const glass::Vessel &g, double scale);
// (Stage 401) how many prints `strokes` has made in this process: what a study or a test counts (a screen makes each
// piece's print once, not at every frame)
int64_t strokes_made();

// a number's strokes, its digits in a box `height` tall whose bottom left is at (x, y) along `x` across (a digit 0.6 of
// its height wide, one every 0.8): what the print writes its numbers with
void number(std::vector<Stroke> &out, double value, double x, double y, double height, double half);

// (Stage 425, GAME_SPEC §11 A vapour on a cold wall) a deposit on a ring of a vessel's wall: the ring (walls::rings_of's
// index), the crystals' volume, cm^3, and whether on its outside (the gas of a vessel it stands in) or its inside
struct Coat {
	size_t ring = 0;
	double cm3 = 0.0;
	bool outside = false;
	bool liquid = false; // (Stage 441) a liquid's: drops of dew meeting the glass at an angle of cosine `cos_theta`
	double cos_theta = 1.0;
	double g = 0.0; // (Stage 538) soot's: its mass, all its film is drawn by
};
// a coat's crystals as strokes, needles at sites fixed on each ring (a hash of its piece, the ring and the site): a ring's share
// covered, 1 - exp(-V / (A COAT_CM)) (COAT_CM a deposit's crystals' size, some 50 um: a coat of them covers its
// share of the glass), shows each site whose hash (in [0, 1 - GROWN)) is under it, its needle growing from nothing to
// NEEDLE_CM long and NEEDLE_HALF_CM half wide as the share passes on by GROWN (a print of strokes each its own width:
// OpticsPrint::own). A smooth growth draws a smooth growth (decision 6): nothing comes or goes but through size nought.
// A ring's sites as many as SITES_CM2 a cm^2 of its face as seen, at most SITES_CM a cm of its height (the pass reads
// up to 96 strokes that begin within the longest's reach of a place: optics_pixel.glsl PRINT_TRIED)
constexpr double COAT_CM = 0.005, NEEDLE_CM = 0.25, NEEDLE_HALF_CM = 0.015, GROWN = 0.2, SITES_CM2 = 100.0, SITES_CM = 200.0;
// (Stage 441, GAME_SPEC §11 "Deposits") a liquid's coat is drawn as drops (lab/coat.hpp), not here: its depth h (its volume
// over its face's area) covers a share c = eps (1 - exp(-h / DEW_FILM_CM)) of the face (eps: walls::dew_coverage), by
// drops of mean radius R = h / (c f) (f a cap's volume over its base's area and radius: walls::dew_radius_m's); a drop
// under a pixel stops DEW_STOP_BEAD + (DEW_STOP_MIST - DEW_STOP_BEAD) DEW_MIST_CM / (DEW_MIST_CM + R) of what it covers (a
// fog of drops far under a pixel turns the light back white; a bead of a millimetre, little). Strokes here are crystals'
// alone: a liquid's coat gives none.
// (Stage 584, GAME_SPEC §12.3 "A crystal's face is a mirror") a crystal's face: the glass's own normal where it grew (the
// face of the vessel's section, x / r across it), turned by a tilt uniform over a cone SHEEN_TILT (radians) about it,
// its way round it uniform (a hash of its site: two more of its numbers, so no crystal moves). Design: a deposit's
// plates and needles lie near the glass they grew on; the user's eye judges it with the faces' index
constexpr double SHEEN_TILT = 0.5236;
constexpr double DEW_FILM_CM = 1e-4, DEW_MIST_CM = 0.005, DEW_STOP_MIST = 0.8, DEW_STOP_BEAD = 0.15;
// (`seed`: its piece's own, `seed_of` its id: two pieces alike and as coated are not crystal for crystal alike)
std::vector<Stroke> deposit(const glass::Vessel &g, const std::vector<walls::Ring> &rings, const std::vector<Coat> &coats, uint64_t seed);
// (Stage 714, GAME_SPEC §6 "Glass that cracks") a crack: a hairline running both ways from `at_cm` over its base (0: across
// its floor, seen just over its foot), `grown` (0 to 1) of `length_cm` long, its turns fixed by `seed`: CRACK_PIECE_CM a
// piece, each turned within CRACK_TURN (radians) of the one before it, CRACK_HALF_CM half wide; grown from nothing (SM1).
// Design: a fracture's face seen edge on, its look the user's eye at the sign-off
constexpr double CRACK_PIECE_CM = 0.2, CRACK_TURN = 0.6, CRACK_HALF_CM = 0.012;
std::vector<Stroke> crack(const glass::Vessel &g, double at_cm, double grown, double length_cm, uint64_t seed);
// a piece's seed for its crystals: its id's FNV-1a (the same on every platform and in every replay: an id is saved)
uint64_t seed_of(std::string_view id);

} // namespace lab::print
