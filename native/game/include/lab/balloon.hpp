#pragma once

#include "lab/glassware.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// A balloon's shape (GAME_SPEC §13 "A balloon's shape", Stage 1429): its rubber, a thin hyperelastic membrane (Gent-Gent,
// Mangan & Destrade 2015 fitted to Merritt & Weinhaus 1978's balloon) whose neck is held at the mouth it is on, inflated to
// the volume of gas it holds. Its shapes were simulated at build time (native/datagen/balloongen.cpp) and are kept as a few
// numbers for each of a few volumes and mouths (data/balloon.json; never a grid of points); here they are read back,
// interpolated, and made the balloon's profile and its rubber's thickness, which thins as it stretches (h0 / (l1 l2)).
// Drawn by the optics as any vessel's wall: its profile turned about its axis, its rubber latex's index and absorbance.
namespace lab::balloon {

// Its rubber's inside (what its gas fills) from its top (r 0, y 0) down to its neck (r the mouth's, y its height), cm (y downward from
// the top: a vessel's y up from its base, the balloon being a vessel upside down), and at each point its rubber's thickness
// over its rest thickness, 1 / (l1 l2)
struct Profile {
	std::vector<glass::Point> points;
	std::vector<double> thinned;
	double height = 0.0, widest = 0.0;
};
// the corners its profile is drawn by (its rubber a vessel's glass of as many pieces, each corner rounded)
inline constexpr int CORNERS = 16;
// The profile of a balloon holding `ml` of gas on a mouth of radius `mouth_cm` (its outside, where the neck is held).
Profile profile(double ml, double mouth_cm);
// (Stage 1430, pace) the same at the volume held to a thousandth (its area, 0.07 % at most) (its area and height are read each step by the rubber and the
// burner: a pure function of the held volume and the mouth, remembered per thread, so a balloon changing by less than a
// thousandth in a step is not traced anew)
Profile step_profile(double ml, double mouth_cm);
// The neck's own radius at rest, cm (a balloon on no mouth is held at it), and the rest shape's radius (Merritt & Weinhaus's)
double neck_cm();
double rest_cm();
// The volume its rubber holds at rest on a mouth, mL: under it the rubber is slack (a limp sleeve)
double rest_ml(double mouth_cm);
// The least volume of its shapes, mL (less is drawn as that)
double least_ml();
// Its rubber's rest thickness: `wall_g` of latex (its density) over the rest shape's area, cm
double rest_thickness_cm(double wall_g);
// The thickness of latex whose transmittance data/optics/media.json's "latex" curve is, cm (traced, its rubber absorbs
// by the curve's optical depth over it, per cm)
double curve_cm();
// (the tests', the TDD's) each stored shape: its mouth, its volume, how far its few numbers lie from the simulated shape
// at worst (cm), the rubber's pressure there (Pa; 0 where slack or past the law's reach), and what it is (0 simulated,
// 1 a limp sleeve under the least taut volume, 2 past the most the law reaches, drawn out)
struct Stored {
	double mouth_cm = 0.0, ml = 0.0, worst_cm = 0.0, pressure_pa = 0.0;
	int kind = 0;
};
std::vector<Stored> stored();
// Its rubber as a vessel's glass: upside down (its base its top, its brim its neck), each piece as thick as its rubber is
// there. Made once for each (ml, mouth, wall) and kept a while.
std::shared_ptr<const glass::Vessel> vessel(double ml, double mouth_cm, double wall_g);
// what a balloon's glass was made of (a scene written to a file names it so, and is read back by `vessel`); false for any
// glass `vessel` did not make (its kind not "balloon")
bool made_of(const glass::Vessel &v, double &ml, double &mouth_cm, double &wall_g);

// (Stage 1430, GAME_SPEC §13 "A balloon bursts") the volume at which it bursts by stretch on a mouth, mL: where the most
// stretched point of its simulated rubber reaches the law's own limit, I1 = 3 + Jm (found at build, BURST_ML)
double burst_ml(double mouth_cm);
// (Stage 1430, the tests') each stored mouth's: its burst, the most its simulated family reaches (MOST_ML), mL, and the most
// any point of that last shape is stretched (I1)
struct Burst {
	double mouth_cm = 0.0, burst_ml = 0.0, most_ml = 0.0, reached_i1 = 0.0;
};
std::vector<Burst> bursts();
// (Stage 1430) the temperature its rubber fails at, K: a patch of it past it melts a hole (data/balloon.json "film": the
// thermogravimetric onset of a latex balloon's film, declared an upper bound)
double fail_kelvin();
// (Stage 1430) `wall_g` of latex's volume, cm^3 (its density)
double rubber_cm3(double wall_g);
// (Stage 1430) the volume a torn balloon's rubber is drawn at, mL: back at its rest lengths, slack on its mouth (the least
// of its shapes; its tear not drawn: data/simplifications.json balloon_tear_undrawn)
double torn_ml();
// (Stage 1430) a picture's volume `share` of the way from one volume to another (0 to 1), mL: straight in the volume's
// cube root, the balloon's size (its snap-back's frames)
double between_ml(double from_ml, double to_ml, double share);

// (Stage 1430, GAME_SPEC §18 BB1) a burst balloon holds no gas after the step it burst in: each balloon's id, whether it
// burst before this step, and the quanta of gas its bag holds now. "" where it holds; else the first that does not
struct BurstRow {
	std::string id;
	bool burst_before = false;
	int64_t gas_quanta = 0;
};
std::string check_BB1(const std::vector<BurstRow> &rows);

} // namespace lab::balloon
