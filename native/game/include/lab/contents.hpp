#pragma once

#include "chem/quantity.hpp"
#include "lab/glassware.hpp"
#include "lab/surface.hpp"

#include <string>
#include <vector>

// What lies in a vessel, at any turn (GAME_SPEC §13, §12.3, Stage 30): its liquid level in the room, its
// sediment a flat section with a cone on it, a stirred liquid's vortex a cone hanging from its surface, and how
// far the liquid stands over the pouring lip. One model, read by the lab's pour and by the picture. Pure: no
// state, no engine. Lengths in cm, volumes in cm^3, angles in radians.
//
// The vessel's frame: x across from its axis, y up from its base. It is turned about the eye's axis by `turn`,
// clockwise as seen (its top toward +x, as a vessel pouring from its right lip). The room's up, in the vessel's
// frame, is then (-sin turn, cos turn); a level is a height along it.
namespace lab::contents {

// A level cut through the inside: the line it makes in the vessel's section (seen from the eye), and the area
// of the level surface itself (which reaches into the depth as far as the vessel is round there).
struct Cut {
	bool any = false;
	double x0 = 0.0, y0 = 0.0, x1 = 0.0, y1 = 0.0; // the line's two ends
	double mid_x = 0.0, mid_y = 0.0, half = 0.0; // its middle, and half its length
	double area = 0.0; // cm^2
	double deep() const; // half the surface's reach into the depth, were it an ellipse of that area on that line
};

// A cone standing on a level cut (a pile) or hanging from one (a vortex): its base an ellipse centred on the
// cut's middle, as wide as the cut (so on the screen its edges touch the cut's ends) and as deep as gives it
// the cut's area; its tip on the room's upright through the middle. Its volume is its base's area times its
// height over three, whatever the vessel and the turn.
struct Cone {
	double height = 0.0;
	double x = 0.0, y = 0.0; // the base's middle
	double across = 0.0, deep = 0.0; // the base's half width on the screen, and into the depth
	double base_area() const;
	double volume() const;
};

struct Lying {
	double turn = 0.0;
	double up_x = 0.0, up_y = 1.0; // the room's up, in the vessel's frame
	double lowest = 0.0, highest = 0.0; // the inside's lowest and highest levels
	// the sediment: a flat section up to solid_level, and the pile on it (its height 0 where there is none)
	bool solid = false;
	double solid_level = 0.0;
	Cone pile;
	// the liquid: its surface at liquid_level; the vortex hanging from it (its height 0 where there is none)
	bool liquid = false;
	double liquid_level = 0.0;
	double surface_area = 0.0; // of the liquid's level surface
	double depth = 0.0; // of liquid under the surface's middle, to the glass or the sediment
	Cone vortex;
	// (Stage 165, lab/surface.hpp) the surface's shape, for a liquid with a capillary length: its footprint an
	// ellipse on the level about (foot_x, foot_y), `foot_across` along the level's line and `foot_deep` into the
	// depth; its edge's arcs at the footprint's two ends on that line (lo toward the line's start, hi its end),
	// between them around it (surface::over). `pooled`: the liquid ends at its footprint, a pool on the floor;
	// otherwise the footprint is the level's cut and the liquid reaches the glass under its edge.
	//
	// (Stage 215, Stage 226, GAME_SPEC §11, One shape at any turn) `sliding`: one shape at every amount and turn, its
	// edge's two feet on the glass where they have slid to, one at each end of the footprint; `pooled` where an edge
	// comes down to its foot (the liquid ends there). Its sole: the plane through the two feet, turned `sole_turn` and
	// at `sole_level` in that turn's frame, `sole_middle` the room's level of the feet's middle. What it holds: the
	// inside under its sole, the footprint's prism from the sole to the level, and what the edge adds over the
	// footprint, less `sole_less`, what lay under its sole where it started (glass past it held lower) (H1).
	bool pooled = false, sliding = false;
	double foot_x = 0.0, foot_y = 0.0, foot_across = 0.0, foot_deep = 0.0;
	surface::Arc edge_lo, edge_hi;
	double sole_turn = 0.0, sole_level = 0.0, sole_middle = 0.0, sole_less = 0.0;
	// (Stage 165) with sediment, the wall's arcs at the two ends of the level's line
	surface::Arc wall_lo, wall_hi;
	// the pouring lip (the inner edge of the brim, on the side poured from) and tip (its outer edge), and how far
	// the liquid's surface and the sediment's flat top stand over the lip (0 or less: not at it)
	double lip_x = 0.0, lip_y = 0.0, tip_x = 0.0, tip_y = 0.0;
	double lip_level = 0.0;
	double head = 0.0, solid_head = 0.0;
};

// A vessel's pouring lip (the inner edge of its brim) and tip (its outer edge), on the side poured from, in its
// own frame
struct Lip {
	double lip_x = 0.0, lip_y = 0.0, tip_x = 0.0, tip_y = 0.0;
};
Lip lip_of(const glass::Vessel &vessel, int side);

// the inside's volume under a level, and the level under which it holds a volume
double below(const glass::Vessel &vessel, double turn, double level);
double level_of(const glass::Vessel &vessel, double turn, double cm3);
Cut cut(const glass::Vessel &vessel, double turn, double level);
// (Stage 412) `walked`: every point of the level's line read, as before an upright vessel's line was read once (what the
// tests hold that shortcut to, bit for bit)
Cut cut(const glass::Vessel &vessel, double turn, double level, bool walked);

// The angle of repose's tangent (35 degrees), and how much of a heap of powder is powder (the rest is what it
// lies in): as the heap was drawn before (GAME_SPEC §12.3).
inline constexpr double REPOSE = 0.7, PACKING = 0.5;

// What lies in the vessel turned by `turn`, pouring from its right lip (side 1) or its left (-1): `liquid_cm3` of
// liquid (what is dissolved in it with it), `solid_cm3` of sediment (the solids' own volume: the pile's is that
// over PACKING, and the liquid fills the rest of it where it reaches), a vortex of the share `vortex` (0 to 1)
// of the largest that fits. (Stage 165) `of`: the liquid's surface's (surface::of); none, a level surface. (Stage 316)
// `slope`: the steepest its sediment's pile stands, a dry powder's angle of repose; 0, a sludge of flocs, which flows
// level as it settled (rained onto the whole floor): a flat section alone. (Stage 473) A pile stands at its slope, its
// base no wider than its height over it, and `apex` says where its grains arrived: along the level's line, of the room
// its base leaves between the walls (-1 to 1; 0 the middle); `level_cm3` of its solids lie level under the pile (its
// lowest deposits: a sludge rained over the floor, a pile buried), the rest a pile at its slope on them.
//
// The surface's shape (GAME_SPEC §11, One shape at any turn, Stage 226): with no sediment, one model at every amount
// and turn. Its two feet start at the lowest place of the inside's outline (a loop: round the glass and across the
// mouth) and slide apart along it, each edge standing by Laplace's integral at the glass's slope where its foot is,
// held where the glass climbs faster than the middle rises; a little liquid ends at its feet (a pool where the glass
// is lowest), more reaches up the walls, and at the brim the edge stands no deeper under the middle than a puddle's
// thickness or a capillary length (at the lip a stream runs over, not down to it), the bound easing in as a foot nears
// it. A mouth that leans over the liquid holds a foot at its lip; facing down it is a floor (a vessel upside down holds
// its liquid in its mouth). Upright it is Stage 215's shape; it moves with the turn and the amount without a step. With sediment, the level surface of Stage 165: at each end of the
// level's line the edge stands by Laplace's integral at the glass's slope there, no higher than the glass and no
// lower than the liquid is deep.
Lying lying(const glass::Vessel &vessel, double turn, double liquid_cm3, double solid_cm3, double vortex, int side, const surface::Liquid &of = {}, double slope = REPOSE, double apex = 0.0, double level_cm3 = 0.0);

// (Stage 473, GAME_SPEC §11 A sediment as strata) a sediment kept as the deposits it arrived in, from its floor up
// (each its solids' cm^3, where it fell along the level's line, its slope, whether it rained), as `lying` takes it: a
// level and one pile over it. A point heaps (two at their volumes' mean place); rain with a slope drapes a pile (the
// level rises under it, the pile as it was); rain with none buries it (the level rises round it, the pile above it the
// less by what it covers).
struct Deposit {
	double cm3 = 0.0, apex = 0.0, slope = REPOSE;
	bool rain = false;
};
struct Stack {
	double solid_cm3 = 0.0, level_cm3 = 0.0, apex = 0.0, slope = REPOSE;
	std::vector<double> covered; // (Stage 476) each deposit's: of the pile under it, what it buried (cm^3; 0: none)
};
Stack stack_of(const glass::Vessel &vessel, const std::vector<Deposit> &deposits);

// (Stage 693, GAME_SPEC §11 What floats) A heap of `bulk_cm3` at its `slope` passing from where it lay to another heap (a
// floor's to where it floats), `from` of it (0 to 1) passed: the most more of it that may pass with neither heap's height
// moving by more than `cm`. Each heap's height its free cone's, h = (3 slope^2 V / pi)^(1/3): the steepest a heap's top
// rises with its bulk (a cone in a vessel spreads to its walls, then rises slower), so the bound holds for any heap. A
// heap's last part leaves, and its first arrives, over as many steps as its height asks. 1 - from where nothing bounds it
// (no slope: a level layer, its top moving as its bulk does)
double heap_passes(double bulk_cm3, double slope, double from, double cm);
// (Stage 701, GAME_SPEC §11) the least bulk (cm^3) a free cone of BULK_CM3 at SLOPE may be drawn as a picture later, its
// height fallen by no more than CM: what of a heap that goes (melts, dissolves) a picture still draws (0: no slope, nothing)
double heap_least(double bulk_cm3, double slope, double cm);

// The turn at which nothing is held below the lip (the vessel is poured out), and what it holds below its lip
// at a turn.
double full_tilt(const glass::Vessel &vessel, int side);
double held_at(const glass::Vessel &vessel, double turn, int side);

// ---- pouring over the lip (GAME_SPEC §13, Stage 31)

// What runs out of a round mouth, cm^3 a second: Torricelli's speed, sqrt(2 g depth), over the wet part of the
// opening, contracted as a jet from a sharp edge is. The mouth, a disc of radius `brim` turned by `turn`, rises
// from its lip; what stands `head` over the lip wets it as far as it rises that much. Short of lying on its side
// the liquid leaves level, over the lip, through the opening as it is seen from the side: a weir, for a small
// head Cd sqrt(2 g) (pi / 4) sqrt(2 brim / sin turn) head^2. Turned further it leaves along the mouth's axis,
// through the opening itself: upside down, an orifice under the head, Cd pi brim^2 sqrt(2 g head). One integral.
//
// The contraction: of a jet leaving a slot in a wall, pi / (pi + 2) (Kirchhoff's free streamline, 1869); sharp
// weirs and orifices are measured to discharge 0.60 to 0.62 of the ideal (docs/DATA_SOURCES.md). Air coming in
// against the liquid (a full mouth glugs) is not modelled (GAME_SPEC §20).
inline constexpr double WEIR_CD = 0.6110154703516573;
inline constexpr double GRAVITY = 100.0 * chem::STANDARD_GRAVITY; // cm/s^2, standard (Stage 420: one constant; 980.665 to its bit)
double over_brim(double brim, double turn, double head);

// What a pour by hand asks of a vessel that holds liquid alone, nothing at rest in it and no vortex (Stage 33):
// how far its liquid stands over its lip (cm; under it: less than nothing), what it holds below the lip (cm3),
// and how far the lip is from its axis. The level is read from a table: the volume under 129 levels for the
// vessel at the turn (kept for the last eight asked, Stage 207), a cubic between them that rises as the volume does. The lab
// asks at every step of its clock, as many as 1,200 in a frame; from the table a step costs a search of seven
// numbers, so what a frame of pouring costs does not grow with the clock's speed. Within a thousandth of a
// millimetre of what lying() finds.
struct PlainPour {
	double head = 0.0, lip_holds = 0.0, brim = 0.0;
};
// (Stage 528) A level's volume is found when it is first asked (an answer reads about a dozen of the 129); `whole`: every
// one first, for the test that it makes no difference.
PlainPour plain_pour(const glass::Vessel &vessel, double turn, double liquid_cm3, int side, bool whole = false);
// (Stage 207) How many of those tables have been built, by every thread: each a vessel's volumes at a tilt not kept,
// 129 integrals of it. What a search over tilts costs (a hand's search for the tilt that pours what it means asked at
// forty tilts a frame: 30 ms of its frame).
unsigned long long pour_tables_built();
// (Stage 528) and how many levels' volumes were found for them: what the tables cost
unsigned long long pour_levels_filled();

// ---- a liquid turning in its vessel (GAME_SPEC §11, Stage 32)

// A stirred liquid turns, and its surface dips. For any swirl that turns in columns, its kinetic energy is the
// liquid's weight on a unit of its surface times the volume the dip displaces: E = (M g / A) V (each column's
// pressure holds its turning, and the surface's shape is the sum). The dip is drawn as a cone in the proportions
// of the space it has, the surface's ellipse by the depth D under its middle: a share s of that space displaces
// s^3 A D / 3, so s = cbrt(E / E_most) with E_most = M g D / 3, the energy at which the vortex reaches the glass
// (or the sediment). A heavier liquid holds more energy in a smaller vortex; a shallow one cannot make a deep one.
struct Swirl {
	double most = 0.0; // J: the most its turning can hold
	double depth = 0.0; // cm: of liquid under the surface's middle, with that vortex in it
	double share = 0.0; // the vortex's share (0 to 1) of the largest that fits, for the energy asked
};
// `mass_g`: of the liquid with what is dissolved in it; `energy`: J.
Swirl swirl(const glass::Vessel &vessel, double turn, double liquid_cm3, double solid_cm3, double mass_g, double energy);
// (Stage 1464, GAME_SPEC §6 A stir near the brim) the share whose vortex hangs `depth_cm` deep (1: the whole one is no
// deeper; 0: none)
// (Stage 1464) the steps the two below find a share to: 11 halvings, each a share of 1/2048
inline constexpr int BRIM_HALVINGS = 2048;
double depth_share(const glass::Vessel &vessel, double turn, double liquid_cm3, double solid_cm3, double depth_cm);
// and the largest share whose rim stands `margin_cm` under the pouring lip (1: the whole one does; 0: not a still surface)
double rim_share(const glass::Vessel &vessel, double turn, double liquid_cm3, double solid_cm3, double margin_cm);

// ---- invariants (GAME_SPEC §18): "" or the failure, starting with its id

// H1: what lies in a vessel adds up: the liquid's region, less the powder in the part of the pile under it and
// less the vortex, holds the liquid (Stage 165: with what its edge adds; a pool, its pancake); the flat section and
// the pile hold the sediment's bulk.
std::string check_H1(const glass::Vessel &vessel, const Lying &lying, double liquid_cm3, double solid_cm3);
// H2: a pile is no steeper than the angle of repose, and stands on its flat section; a vortex is no wider than
// the liquid's surface and no deeper than the liquid under its middle.
std::string check_H2(const Lying &lying);

} // namespace lab::contents
