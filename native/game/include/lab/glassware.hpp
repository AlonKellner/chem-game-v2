#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// A vessel in its whole shape (GAME_SPEC §12.3, Stage 24): a piece of glassware made to its standard
// (data/glassware.json), its outside profile turned about its axis. One model, read by the lab's capacity,
// the liquid's level, the screen's silhouette and the tracer's surfaces. Lengths in cm.
namespace lab::glass {

// (Stage 71, GAME_SPEC §13) glassware's one drawing scale, pixels a centimetre on a bench of SQUARE_PX squares (the lab's
// bench of 28 x 15 filling the screen's BENCH_W_PX x BENCH_H_PX: the 250 mL beaker 90 px wide); a bench of other squares
// drawn at their share of it, the whole of it in view (its fit). (Stage 650) here for the lab's bounds on its own
// pictures, the screen's scale (Ui::Impl::glass_px_per_cm)
inline constexpr double PX_PER_CM = 11.75, SQUARE_PX = 40.0, BENCH_W_PX = 1120.0, BENCH_H_PX = 600.0;
inline double fit_px_per_cm(int cols, int rows) {
	return cols > 0 && rows > 0 ? PX_PER_CM * std::min(BENCH_W_PX / cols, BENCH_H_PX / rows) / SQUARE_PX : PX_PER_CM;
}

// A place in the half-plane of a section: r from the axis, y up from the base.
struct Point {
	double r = 0.0, y = 0.0;
	bool operator==(const Point &) const = default;
};

// A piece of a profile: a straight piece from a to b, or an arc of the circle (centre, radius) from angle
// t0 to t1 (radians from +r toward +y; t1 < t0 where the arc turns clockwise), from a to b.
struct Piece {
	bool arc = false;
	Point a, b;
	Point centre;
	double radius = 0.0, t0 = 0.0, t1 = 0.0;
	Point at(double s) const; // s from 0 (a) to 1 (b)
	bool operator==(const Piece &) const = default; // (Stage 312: a shape's answers kept by the shape)
};
using Chain = std::vector<Piece>;

// A corner of a polyline: the point, the radius of the arc that rounds it (0: sharp), and how far the
// inside lies from the segment that leaves this corner, measured into the glass.
struct Corner {
	Point p;
	double fillet = 0.0;
	double thickness = 0.0;
};
// The polyline as a chain, each corner rounded by an arc tangent to both its segments (a radius too large
// for them is made as large as fits). Its first corner is on the axis.
Chain rounded(const std::vector<Corner> &corners);
// The same polyline moved into the glass, each segment by its own thickness, each corner's arc tangent to
// the moved segments (smaller where its centre is on the glass's side, larger where not).
std::vector<Corner> inward(const std::vector<Corner> &corners);
// A chain cut at height y: what is above is dropped, a piece across it ends there.
Chain below(const Chain &chain, double y);

struct Vessel {
	// (Stage 1623) which vessel it is: a number of its own for each one made or copied, so that what is worked out of a
	// vessel's shape and kept by its place in memory is held to the one it was worked out of (one made while the screen
	// runs, a balloon's rubber, is let go, and another may be made where it lay)
	struct Serial {
		uint64_t id;
		Serial();
		Serial(const Serial &);
		Serial &operator=(const Serial &);
	};
	Serial serial;
	std::string kind;
	double nominal_ml = 0.0;
	double diameter = 0.0, height = 0.0, wall = 0.0, floor = 0.0; // the outside's greatest; overall; least; at the base
	// The outside from the axis at the base, up to the brim at `height`; the inside from the axis at the
	// floor's top, up to the brim. The top of the wall is the flat ring between their ends.
	Chain outside, inside;
	double capacity() const; // the inside's volume to the brim, cm^3
	double volume_below(double y) const; // the inside's volume under height y, cm^3
	// (Stage 71) the volume its outside encloses under height y over its base, cm^3: what it displaces standing in a
	// liquid to that depth (its glass and its inside both)
	double outside_below(double y) const;
	double level(double cm3) const; // the height where the inside below holds cm3 (the brim if more)
	double radius_outside(double y) const; // 0 outside [0, height]
	double radius_inside(double y) const; // 0 outside [floor, height]
	double widest() const; // the outside's greatest radius: a beaker's brim, a flask's base
	double widest_made() const; // (Stage 312) the same, made again: widest() keeps its answers
	// Pouring (GAME_SPEC §13, Stage 27): a held pour's rate at full tilt, mL/s; the bore of the cap that fits
	// its mouth, cm; its mouth's inside radius, cm; and, upside down with a volume in it, how deep the liquid
	// stands over its mouth (the head an orifice there pours under), cm.
	double pour_ml_s = 0.0, cap_bore = 0.0;
	// Pressure (GAME_SPEC §13, Stage 28): how far over the room's its glass holds, Pa (sealed and past it, it
	// bursts); whether a screw cap fits it, upright, to seal it (a bottle's thread)
	double burst = 0.0;
	bool screw_cap = false;
	// its marks (GAME_SPEC §13, Readings; Stage 50): their spacing, mL (0: none), and how far one may be off its volume, a share
	double marks_ml = 0.0, marks_error = 0.0;
	double mouth() const;
	double head_inverted(double cm3) const;
	// Its open mouth's path for a gas (GAME_SPEC §6, Stage 50: Stefan's tube): the integral of dz / A(z) over the inside
	// from what it holds (cm^3 of solids and liquids) up to its brim, 1/cm, at least `least` cm over the mouth's area.
	// From a table made with the vessel (PATHS + 1 fills from empty to full), interpolated.
	double mouth_path(double held_cm3) const;
	// Volumetric glassware (Stage 52): its class A tolerance and the spacing of its scale, mL (0: none); an outlet at
	// its foot (a burette's, a pipette's) and its tip's bore, cm, made to give the standard's delivery time `delivery_s`
	// (Torricelli's, the orifice's Cd, from its zero line or its mark to empty); a burette's zero line, cm over its tip
	double tolerance_ml = 0.0, graduation_ml = 0.0, delivery_s = 0.0, tip_bore = 0.0, zero = 0.0;
	double empty_ml = 0.0; // (Stage 1631) what a drained tip keeps: no more is an empty one, which draws up (a pipette's: its tolerance; a dropper's: under a drop of any liquid)
	bool classed = true; // a class's tolerance (ISO 648, 385...); false: a design row's spread, no class named
	double tap = 0.0; // (Stage 569) where its liquid's head is over, cm over its base: its stopcock's, its stem dry under it (a separating funnel's); 0: its tip
	bool outlet = false;
	bool mark = false; // one mark it is filled to (a pipette's, a volumetric flask's)
	// (Stage 569) whether its outlet has a stopcock (a burette's, a separating funnel's): a pipette, a filter's paper or frit
	// runs as it stands
	bool stopcock() const { return outlet && !mark && !(paper_herzberg_s > 0.0) && !(frit_area > 0.0) && !(cone_half_angle > 0.0); }
	// (Stage 1858, GAME_SPEC §13 The filter paper) a funnel a paper cone fits, with none in it or with one; and a paper cone itself
	bool takes_paper() const { return outlet && cone_half_angle > 0.0; }
	bool is_paper() const { return !outlet && cone_half_angle > 0.0 && paper_herzberg_s > 0.0; }
	// (Stage 59) a filter funnel's: its stem's length over which its cone starts, cm; its cone's half-angle, radians;
	// its paper's Herzberg time (s for 100 mL of water at 20 C through 10 cm2 under 10 cm of head) and the height its
	// paper cone stands to, cm over the cone's apex (0: no paper)
	double stem = 0.0, cone_half_angle = 0.0, paper_herzberg_s = 0.0, paper_height = 0.0;
	// (Stage 85) a filter crucible's flat frit in its floor: its area, cm2; what it passes, mL of water at 20 C a minute
	// through a cm2 under a bar; the suction under it, bar (a water pump's). A filter's: what its paper or frit holds
	// wet when it has drained, mL, and its cake's porosity (the share of a residue's bulk its water fills when drained)
	double frit_area = 0.0, frit_ml_min_cm2_bar = 0.0, suction_bar = 0.0, holds_ml = 0.0, cake_porosity = 0.0;
	// (Stage 773) the dry air its frit passes, L a minute through a cm2 under a bar (a maker's chart, its porosity's), and the
	// air its suction flask's pump draws at most, L a minute of the room's (a water jet pump's against the atmosphere)
	double frit_air_l_min_cm2_bar = 0.0, pump_l_min = 0.0;
	// (Stage 773) what a filter keeps wet when drained, mL: its paper's or frit's own and a residue's pores (`solid_ml` its
	// solids' own volume)
	double drained_ml(double solid_ml) const { return holds_ml + (cake_porosity > 0.0 ? solid_ml * cake_porosity / (1.0 - cake_porosity) : 0.0); }
	// (Stage 79) a gas syringe's: its plunger's face from fully in (`plunger_least`, cm over its base) to its last mark
	// (`plunger_most`); the plunger's friction, N, and drag, N s/m; its length and its handle's width, cm; what its lock
	// holds it with, N
	bool syringe = false;
	double nozzle_bore = 0.0, nozzle_length = 0.0; // (Stage 79) its nozzle's bore and length, cm
	double plunger_least = 0.0, plunger_most = 0.0, plunger_friction = 0.0, plunger_drag = 0.0, plunger_length = 0.0, handle = 0.0, clamp = 0.0;
	// (Stage 100) a thermometer's: its bulb is the vessel; over it a stem (its length and its outside across, cm) with
	// a fine bore (cm), closed at its top; where its liquid's thread ends at the ice point, cm up the stem; its glass's
	// mean linear expansion, /K, and conductivity, W/(m K)
	bool thermometer = false;
	double stem_tall = 0.0, stem_across = 0.0, stem_bore = 0.0, ice_mark = 0.0, glass_grows = 0.0, glass_conducts = 0.0;
	// (Stage 101) a bell jar's: a chamber on its plate, things stood in it in its air; its neck's stopcock (its bore and
	// its length, cm) to the room's air; its plate's vacuum pump: its sweep (m^3/s), the least pressure it draws to (Pa)
	// and its isothermal efficiency
	bool chamber = false;
	double stopcock_bore = 0.0, stopcock_length = 0.0, pump_sweep = 0.0, pump_least = 0.0, pump_efficiency = 0.0;
	// (Stage 345, GAME_SPEC §12.3, A vessel's print) the graduations printed on its outside (data/glassware.json: a kind's
	// `print`): the enamel it is printed in (a surface of data/optics/media.json; empty: none printed); each line's length
	// along the glass at a plain mark, a major one and a numbered one, its width and the digits' height, cm; or one ring
	// round the glass at its mark (a pipette's, a volumetric flask's)
	struct Print {
		std::string ink;
		double minor = 0.0, major = 0.0, label = 0.0, line = 0.0, digit = 0.0;
		bool ring = false;
	};
	Print print;
	// Its marks, from the lowest up: the volume each stands for, mL (a burette's its scale's reading, counted down from
	// its zero line; a syringe's what its plunger's face holds there); its height on the glass, cm over the base; its rank
	// (0 a plain line, 1 a major one, 2 numbered); and the number printed beside it (under 0: none). None past its last:
	// the nominal volume (a burette's scale's end), never the brim. A piece's print is off its true volumes by a scale `f`
	// of its own (its marks' error, its class's tolerance, drawn from the lab's seed: Lab's readings by them): a value
	// printed stands at its true volume over f, at the height y + slope (1 / f - 1) (to the first order: f is within a
	// few hundredths of 1).
	struct Mark {
		double ml = 0.0, y = 0.0, slope = 0.0;
		int rank = 0;
		double label = -1.0;
	};
	std::vector<Mark> marks;
	void make_marks(double label_ml, double major_ml); // (from its print and its spacing: in make)
	double plunger_area() const; // the bore's, cm^2
	double plunger_y(double cm3) const; // its face's height holding cm3 under it (from fully in, the dead volume)
	static constexpr size_t PATHS = 256; // (Stage 52: a slender pipette's bore changes too fast for 64)
	std::vector<double> paths; // the table: at k / PATHS of its capacity
	double capacity_cached = 0.0; // capacity(), kept with the table
	// (Stage 1110) the boil-over's walk up its inside (lab_boilover.cpp, swell_walk), SWELL_SLICES slices of equal height
	// from its floor to its brim: the inside's volume under each slice's top and its radius at each slice's middle, made
	// with the table above (asked afresh at every step, they were a tenth of mountain's boil)
	static constexpr int SWELL_SLICES = 64;
	std::vector<double> swell_below, swell_radius;
	void make_paths();
};
// the widest mouth a balloon's or a condenser's fitting seals, cm (data/glassware.json: seals_mm)
double seals();
// (Stage 437, GAME_SPEC §13 "Places") a vessel resting on a mouth of an inside radius (cm): the least height over its base
// where its outside reaches that radius, cm (how deep it sinks in: a sphere's R - sqrt(R^2 - m^2), a flat floor wider
// than the mouth nought); below nought where its outside never does (it would go in)
double rests_at(const Vessel &vessel, double mouth_cm);
// (Stage 437) the gap all round a mouth's rim under a vessel resting on it, cm (data/glassware.json: rest_gap_mm)
double rest_gap();
// (Stage 697) the stir bar a stirred vessel turns: its length, cm, and the most of the vessel's width it may be (a share)
double stir_bar_cm();
double stir_bar_most_of_width();
// (Stage 79) the tubing that joins two syringes' nozzles: its bore and length, cm (data/glassware.json: tubing)
double tubing_bore();
// (Stage 780, GAME_SPEC §6) a pinhole plate a syringe's nozzle may carry (data/glassware.json: pinholes): its hole's bore
// and the plate's thickness, cm; none of that name: null. And every one's name, in the table's order
struct Pinhole {
	std::string name;
	double bore = 0.0, plate = 0.0;
};
const Pinhole *pinhole(std::string_view name);
std::vector<std::string> pinhole_names();
// (Stage 94) the side of one of the bench's squares, cm (data/glassware.json: square_mm): a vessel's height on the
// bench is its row's
double square_cm();
double tubing_length();
// (Stage 97, GAME_SPEC §13, Glass tubing) rigid glass tubing laid on the bench (data/glassware.json: glass_tubing):
// its bore and wall, its bends' radius about their centre-line, and a bridge's length along the tube for each layer
// of the picture it crosses, cm
struct GlassTubing {
	double bore = 0.0, wall = 0.0, bend = 0.0, bridge = 0.0;
	double outer() const { return bore + 2.0 * wall; } // its outside diameter
};
const GlassTubing &glass_tubing();
// (Stage 98) glass tubing of a bore, cm, by the stock's proportions (a wall of an eighth of its bore and a millimetre
// at least, bends of two bores); the stock's own for its bore. The bores the lab lays (least, most) and the wide one
// the screen offers, cm.
GlassTubing tubing_of(double bore);
double tubing_bore_least();
// (Stage 100) the bores the screen offers in turn after the stock's, cm (the wide one, then capillary tubing)
std::vector<double> tubing_bores_offered();
double tubing_bore_most();
double tubing_bore_wide();
// how far over the room's a vessel made as no glassware holds, Pa (data/glassware.json: burst_kpa)
double burst_default();

// The vessel of a kind and nominal capacity, from data/glassware.json; none if there is no such row.
std::optional<Vessel> make(std::string_view kind, double nominal_ml, std::string &why);
// The same, made once and kept: null if there is no such row.
const Vessel *find(std::string_view kind, double nominal_ml);
// (Stage 1631) the glassware that is drawn up to its one mark through its tip (a pipette, a dropper: an outlet with a mark; a burette has no mark,
// a volumetric flask no outlet), or null: the one reading of the data that the screen and the offers share
const Vessel *drawing(std::string_view kind, double nominal_ml);
// (Stage 591) whether `v` is one `find` made and keeps: its shape never changes and its address is never another's (what
// is worked out of its shape may be kept by its address)
bool kept(const Vessel *v);
// (Stage 1953) what a vessel's drawing reads of it, as a number: its kind, its measures, its outside's and its inside's pieces,
// field by field. Two vessels of one shape have one, wherever in memory each lies and whenever it was made; what a picture is kept by is made of this, never of an address
uint64_t shape_key(const Vessel &v);
// the same, kept a thread by the vessel's place and serial: for one that is finished (a scene's, asked at every frame)
uint64_t shape_key_kept(const Vessel &v);
// (Stage 1623) a vessel as what is worked out of its shape is kept by: its place in memory and its serial (Vessel::Serial)
struct Known {
	const Vessel *at = nullptr;
	uint64_t serial = 0;
	Known() = default;
	Known(const Vessel *v) : at(v), serial(v != nullptr ? v->serial.id : 0) {}
	bool operator==(const Vessel *v) const { return at == v && v != nullptr && serial == v->serial.id; }
	const Vessel &operator*() const { return *at; }
};
// What the table offers: each kind and its capacities.
struct Offer {
	std::string kind, standard;
	std::vector<double> ml;
};
std::vector<Offer> offered();

// (Stage 773, GAME_SPEC §11 A wet solid holds its liquid) Wakeman's capillary pressure curve of a filter cake
// (glassware.json cake_dewatering; docs/DATA_SOURCES.md, A cake sucked on a frit): the breakthrough pressure's constant
// alpha (sand's), the pore size distribution index lambda, the irreducible saturation's correlation by the capillary
// number, S_inf = irreducible (1 + coefficient N_cap^power), and the capillary numbers it was fitted over
struct CakeDewatering {
	double breakthrough = 0.0, pore_index = 0.0, irreducible = 0.0, irreducible_coefficient = 0.0, irreducible_power = 0.0, capillary_least = 0.0, capillary_most = 0.0;
};
const CakeDewatering &cake_dewatering();
// the pressure under which no air enters a cake's pores, Pa: P_b = alpha (1 - e) sigma cos(theta) / (e d), d its grains'
// diameter (Kozeny's mean), sigma its liquid's surface tension, N/m
double breakthrough_pa(double alpha, double porosity, double sigma, double cos_theta, double grain_m);
// the capillary number of a cake L deep under a drop `pa` (the pump's and its liquid's own weight, rho g L + dP):
// N_cap = e^3 d^2 pa / ((1 - e)^2 L sigma cos(theta))
double capillary_number(double porosity, double grain_m, double depth_m, double pa, double sigma, double cos_theta);
// the share of its pores a cake keeps full under `pa`: 1 under P_b; over it S_inf + (1 - S_inf) (P_b / pa)^lambda
double cake_saturation(double grain_m, double depth_m, double porosity, double pa, double sigma, double alpha, double cos_theta);

} // namespace lab::glass
