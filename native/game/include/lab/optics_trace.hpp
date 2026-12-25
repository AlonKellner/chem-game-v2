#pragma once

#include "chem/path.hpp"
#include "lab/glassware.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

// The truth's tracer (GAME_SPEC §12.3, Stage 20). Rays are traced on the CPU, in float64, through bodies
// made of surface patches. The renderer traces a pixel's rays by a tracer of its own, the same method written
// again (native/game/shader/optics_pixel.glsl), and is held to this one ray by ray (O9).
namespace lab::trace {

// A body's media: 0 is the air outside it.
inline constexpr int MAX_MEDIA = 4;
inline constexpr int GLASS = 1, CORE = 2;

struct Vec3 {
	double x = 0.0, y = 0.0, z = 0.0;
};

// One surface of a body: where f(p) = a.x x^2 + a.y y^2 + a.z z^2 + l . p + c is zero, within its
// bounds: a plane (a = 0), an upright cylinder, a sphere, a cone. x is across, y up, z away from the
// eye, in centimetres from the body's centre.
// Or (Stage 24) a torus about the upright axis: the circle of radius `minor` about (major, cy) in the
// half-plane of a section, turned about the axis; f = (rho - major)^2 + (y - cy)^2 - minor^2, rho the
// distance from the axis. It has no quadratic: a ray meets it where the torus's quartic changes sign,
// found by stepping along the ray within the patch's bounds and halving. Its arc: the angles from t_lo to
// t_hi (radians, from +rho toward +y), within its bounds.
struct Patch {
	Vec3 a, l;
	double c = 0.0;
	Vec3 lo{ -1.0e300, -1.0e300, -1.0e300 }, hi{ 1.0e300, 1.0e300, 1.0e300 };
	double rho_lo = 0.0, rho_hi = 1.0e300; // bounds on the distance from the upright axis (Stage 24)
	bool torus = false;
	double major = 0.0, cy = 0.0, minor = 0.0, t_lo = 0.0, t_hi = 0.0;
	int below = 0, above = 0; // the medium where f < 0, and where f > 0
	// (Stage 96) the piece whose frame it is read in (-1: the shape's own), and a bound about that frame's y: from its
	// x toward its z by `sweep` radians (0: all the way round)
	int piece = -1;
	double sweep = 0.0;
	// (Stage 172, GAME_SPEC §12.3, A stream) Or a stream's surface over one piece of its path: about the piece's
	// centre-line (a run's y; an arc's circle of radius `t_hi` about its frame's y) a section that is an ellipse, `b`
	// across in the path's plane and `a` into the depth, both changing along the path (`stream_radii`), f = n^2 / b^2
	// + d^2 / a^2 - 1 (n the place's distance from the centre-line in the plane, d its depth). It has no closed
	// form along a ray: met by stepping, as far each time as the surface cannot be nearer, and halving where f
	// changes sign. Its numbers lie in the quadric's: a = (a0, b0, the speed's head), c = the length it draws in
	// over, l = (where along the path it leaves its vessel, the path's length, its least half-thickness); `major` how far
	// its frame's origin is under the path's start, `cy` and `minor` the room's up in its frame (a run: along its y;
	// an arc: along its x and its z), `t_lo` where along the path the piece begins.
	bool stream = false;
};
// (Stage 172) A stream's form along its path (cm): at its start, under its vessel's surface, a nose `b0` long; to
// `leaves`, where it goes out over the lip, a section `a0` into the depth and `b0` across; from there its section's
// area falls as its speed grows with the height fallen (a b = a0 b0 / sqrt(1 + fallen / head), `head` its speed's own
// at the lip, v^2 / 2g), and its depth comes to its thickness over `draws` (a = r + (a0 - sqrt(a0 b0)) exp(-(s -
// leaves) / draws), r = sqrt(a b), a round thread's radius); at its last end a nose STREAM_TAPER long. `least`: its
// half-thickness is drawn no less than this (half a pixel of the screen and a little: while a scene moves a pixel is
// read by rays at its corners, which a thing thinner than a pixel slips between).
// (Stage 174, GAME_SPEC §12.3, A drop) With `leaves` under nought it is a drop: a ball along a straight path twice
// its radius long, `a0` into the depth and `b0` across at its middle (a0 = b0: a sphere), its section there by the
// root of 1 - x^2, x from -1 at the path's start to 1 at its end.
// (Stage 174, The air between) `profile`: its section's area as a share of that law's, at STREAM_NODES places evenly
// along the stretch of it that is there (from where it begins to where it ends), straight between them: a stream
// whose rate changed as it left is wider and thinner along its length by what left when.
inline constexpr int STREAM_NODES = 8;
struct Stream {
	double a0 = 0.0, b0 = 0.0, head = 1.0, draws = 1.0, leaves = 0.0, least = 0.0;
	double profile[STREAM_NODES] = { 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0 };
};
inline constexpr double STREAM_TAPER = 0.03;

// (Stage 96, GAME_SPEC §12.3, Bent cylinders) A piece of a shape: a frame of its own for some of its patches, a turn
// in space and a place, no scale: a place p of the shape's frame is r (p - o) in the piece's (r's rows the piece's
// x, y and z in the shape's frame). In its own frame a patch is what it was: a quadric with no cross terms, a ring
// of a torus about the frame's y. A tube's piece is a run (its y along it, from its start) or an arc (its origin the
// arc's centre, its y the arc's axis, its x toward the arc's start: the path goes from x toward z through `sweep`),
// `from` and `length` along the path, cm; an end's cap has no length. The ball holds it (the pass's cull).
struct Piece {
	double r[3][3]{ { 1.0, 0.0, 0.0 }, { 0.0, 1.0, 0.0 }, { 0.0, 0.0, 1.0 } };
	Vec3 o;
	double from = 0.0, length = 0.0;
	double major = 0.0, sweep = 0.0; // an arc's radius (cm; 0: a run) and its angle
	Vec3 centre;
	double radius = 0.0;
};

struct Shape {
	std::vector<Patch> patches;
	// (Stage 96) a shape made from a path: its pieces, its bore's and its glass's radius and its length along the path
	// (cm), its box in its own frame, and where the path's own origin lies in that frame
	std::vector<Piece> pieces;
	double bore = 0.0, outer = 0.0, length = 0.0;
	double from = 0.0; // where along the path it begins, cm (a section of a tube: its pieces' places are the path's own)
	Vec3 box_lo, box_hi, datum;
};
inline constexpr int PIECES_MOST = 64;

// (Stage 96) What lies in a tube lies along it: its slugs, each from the one before to `to` (cm along the path), a
// liquid or not, with its own index, absorption (per cm) and k at the wavelength traced. A ray in a tube's core is in
// the slug that holds its place: medium SLUG + its number.
struct Slug {
	double to = 0.0;
	bool liquid = false;
	double index = 1.0, absorb = 0.0, extinction = 0.0;
};
inline constexpr int SLUGS_MOST = 16;
inline constexpr int SLUG = 8;
inline constexpr int BANDS_MOST = 41; // (Stage 460: optics_layout::MAX_BANDS; 41 since Stage 537)

// What lies in a body's core (GAME_SPEC §12.3, Stage 30; lab/contents.hpp makes it), in the body's frame: its
// liquid under a level of the room, less a vortex's cone hanging from that surface; its sediment under another
// level, and a pile's cone standing on it. `up` is the room's up; a cone's base is an ellipse about its middle
// (x, y), `across` along the level's line on the screen and `deep` into the depth. With this, a ray in the core
// is in the liquid (medium 2: CORE), in the air over it (medium 3) or ends in the sediment, by where it is; and
// it bends, or is turned back, at the liquid's surface and the vortex's.
struct Inside {
	double up_x = 0.0, up_y = 1.0;
	bool liquid = false;
	double liquid_level = 0.0;
	double vortex = 0.0, vortex_across = 0.0, vortex_deep = 0.0, vortex_x = 0.0, vortex_y = 0.0; // its depth; 0: none
	bool solid = false;
	double solid_level = 0.0;
	bool block = false; // (Stage 554) its sediment has grown into one piece: its level is of its vessel's frame, not the room's
	// (Stage 891, GAME_SPEC §11 A thin sediment covers by its depth) the share of its floor a thin opaque sediment leaves
	// open (0: it covers all, as before): a cell of the floor COVER_CELL_CM across is covered where its number is not under it
	double open = 0.0;
	double pile = 0.0, pile_across = 0.0, pile_deep = 0.0, pile_x = 0.0, pile_y = 0.0; // its height; 0: none
	// (Stage 96) a tube's: its shape (for the place along its path) and its slugs in order, the last to the path's
	// end; between two an interface flat across the bore (in a run a plane, in an arc a half-plane through its axis),
	// met as a liquid's surface is. With these, none of the above.
	const Shape *tube = nullptr;
	int slug_count = 0;
	std::array<Slug, SLUGS_MOST> slugs{};
	// (Stage 127, GAME_SPEC §12.3, A vessel's liquids, each its own medium) With no tube and two slugs or more
	// (STRATA_MOST at most), they are its liquid's strata from the bottom: each from the one under it to a level of the
	// room (`to`, cm along up as liquid_level; the last to the liquid's own top), a liquid with its own index and k. A
	// ray in the liquid is in the stratum that holds its place (medium SLUG + its number); between two a level surface,
	// met as the liquid's top is. The vortex, the sediment and its pile are as above.
	//
	// (Stage 165, GAME_SPEC §11, lab/surface.hpp) Its liquid's surface's shape. `edge` 0: level. 1: over its footprint
	// (an ellipse on the level about (foot_x, foot_y), `foot_across` along the level's line and `foot_deep` into the
	// depth) the surface stands over the level by its edge's arc, whose height and width at the line's two ends are
	// `lo_` and `hi_`, between them around it; beyond the footprint, as at its edge (the liquid reaches the glass).
	// 2: a pool, the same and the liquid ends at its footprint. A ray meets the surface where it is, and bends there.
	int edge = 0;
	double foot_x = 0.0, foot_y = 0.0, foot_across = 0.0, foot_deep = 0.0;
	double lo_height = 0.0, lo_width = 0.0, hi_height = 0.0, hi_width = 0.0;
	//
	// (Stage 460, GAME_SPEC §12.3 "A gradient bends light") Its liquid's index graded by its bands (lab/optics_scene.hpp's
	// band table; a split vessel's left side's), from the lowest: each from a level to a level (cm along up, as the
	// liquid's level; the lowest from far under, the highest to far over), its middle, its index squared at the
	// wavelength traced, and how far it runs on into the band under it and the one over it (`down`, `up`: its colour's
	// own, Stage 455). In each half of a band the index's square is linear in the level: the band's own at its middle,
	// running on toward its neighbour's, as its colour does. A ray in the liquid goes along the parabola that makes
	// (Graded below); where two halves meet with a step, it crosses by Snell or is turned back whole (no Fresnel). With
	// none (band_count 0), the liquid's index is its strata's, or its own, everywhere.
	int band_count = 0;
	std::array<double, BANDS_MOST> band_from{}, band_to{}, band_middle{}, band_n2{}, band_down{}, band_up{};
	//
	// (Stage 485, GAME_SPEC §11 What floats) The slabs of solids in its liquid off its floor (a cream, beads on a boundary
	// between its liquids): each from a level to a level (the two alike: none), where its liquid is. A ray that comes to
	// one ends there, as in its sediment.
	std::array<double, 4> slab_from{}, slab_to{};
	// (Stage 645) What floats at its surface, the heap it stood as on its floor: a cone standing on its top slab's top
	// (raft_level), its height (0: none), its base's half width and half depth, its middle
	double raft = 0.0, raft_across = 0.0, raft_deep = 0.0, raft_level = 0.0, raft_x = 0.0, raft_y = 0.0;
	bool slabs_over = false; // its slabs' levels their own over its surface (else the top one's drawn past it, cut by it)
	// (Stage 1186, GAME_SPEC §11 A splash) A drop's crater, hanging where it landed from its liquid's surface: an ellipsoid
	// of air, round about the room's up, `crater_half` its half width (0: none) and `crater_depth` its half height, its
	// middle `crater_x` across the level's line and `crater_under` under the level
	double crater_half = 0.0, crater_depth = 0.0, crater_x = 0.0, crater_under = 0.0;
};
inline constexpr int CORE_AIR = 3;
inline constexpr int STRATA_MOST = 4;

// (Stage 460) A graded liquid's index's square where a level lies: n^2 = a + b * level over [lo, hi], a half of one band;
// none where the liquid is not graded (b = 0, lo and hi without end). A half's end at its stratum's boundary is no end
// of it (that boundary is the strata's surface, met as it is: Stage 127).
struct Graded {
	double a = 1.0, b = 0.0, lo = -1.0e300, hi = 1.0e300;
};
// the half that holds `level` (a ray on a half's end asks a little way into the one it goes into), within the stratum
// from `floor` to `ceiling`
Graded graded_at(const Inside &in, double level, double floor, double ceiling);
// How far a ray in a graded liquid goes along one chord of its way (Stage 460): from o along u (a unit vector), the
// index's square a + b * level over [lo, hi], it goes along r(tau) = o + p tau + (b / 4) up tau^2 with p = n u (n^2 its
// square at o), its momentum p + (b / 2) up tau, exactly (the ray equation, d(n u)/ds = grad n, where n^2 is linear).
// A chord ends where the way reaches lo or hi (`knot`), or where it has bent away from the chord by BEND_SAG (cm); none
// (`length` without end) where it goes straight and reaches neither.
struct Bend {
	Vec3 chord; // the chord's way (a unit vector)
	double length = 1.0e300; // its length (cm)
	Vec3 p; // the momentum at its start
	double c = 0.0; // b / 4
	double tau = 0.0; // the parameter at its end
	bool knot = false;
	Vec3 up;
};
inline constexpr double BEND_SAG = 2.0e-3;
// the chords a ray's way through a graded liquid is allowed in one shape, after which it goes straight (Stage 460)
inline constexpr int BENDS_MOST = 24;
Bend bend_of(const Inside &in, const Graded &g, const Vec3 &o, const Vec3 &u);
// its way at a share of a chord (0 its start, 1 its end), a unit vector
Vec3 bend_way(const Bend &b, double share);
// its way on past a chord's end `at` (a knot): the momentum along the level kept, across it from the next half's index
// (turned back whole where that is too little: `turned`); `nudge` how far into the next half its index is asked
Vec3 bend_on(const Inside &in, const Bend &b, const Vec3 &at, double floor, double ceiling, double nudge, bool &turned);

// (Stage 1186) the rays a core's surface `which` (10: a drop's crater) turned back whole on this thread, in trace and
// trace_group, since the count was last reset
int64_t turned_whole(int which, bool reset);
// What becomes of one ray.
struct Landing {
	bool lands = false; // it leaves the body going away from the eye, and reaches the wall
	double x = 0.0, y = 0.0; // where, on the wall's plane
	double pass = 1.0; // what its surfaces let through (Fresnel at each crossing), less what its media took in
	// (Stage 46) what its media took in on the way (each medium's `absorb`, per cm), and what its surfaces turned
	// away: pass + absorbed + turned = 1 (O22)
	double absorbed = 0.0, turned = 0.0;
	std::array<double, MAX_MEDIA> chord{}; // its path in each medium, cm
	// (Stage 96) and in each slug of a tube (also counted in `chord`: a liquid's as the core's, a gas's as the air's)
	std::array<double, SLUGS_MOST> slug{};
	uint32_t route = 0; // the surfaces it crossed and where it was turned back: the same for rays that go the same way
	int meetings = 0;
	// crossings of a surface with the same medium on both sides, not grazing: none in a shape whose
	// surfaces name their media consistently (a test of a shape, Stage 24)
	int mismatched = 0;
	// (Stage 96) surfaces met from a medium they do not bound (the side the ray came from is not what it was in): none
	// in a shape that is closed (O31)
	int astray = 0;
	// where it last was and which way it went on (cm, the body's frame): a ray carried on beyond (Stage 24);
	// whether it left the body (not still inside after every meeting allowed)
	Vec3 at, toward;
	bool left = true;
	bool solid = false; // it ended in the sediment (Stage 30): what it shows is the sediment, lit by the room
};

// One ray from `origin` along `direction` (a unit vector) through the shape, to the wall's plane
// z = wall; `index` is each medium's refractive index. At each surface it refracts by vector Snell,
// losing what Fresnel reflects; where it cannot pass it is turned back, all of it.
// (Stage 46) `absorb`: each medium's absorption per cm (none: nothing absorbs).
// (Stage 78) `extinction`: each medium's k, the imaginary part of its index (none: every medium clear). A ray that
// comes to a medium with k (a metal) is turned back by its complex Fresnel reflectance and the rest is absorbed within
// the metal's skin: it never goes in.
Landing trace(const Shape &shape, Vec3 origin, Vec3 direction, double wall, const std::array<double, MAX_MEDIA> &index, const Inside *inside = nullptr,
		const std::array<double, MAX_MEDIA> *absorb = nullptr, const std::array<double, MAX_MEDIA> *extinction = nullptr);
// A group of bodies traced at once (GAME_SPEC §12.3, Stage 83): a body and those standing in it, and in them. Each
// member is its shape in its own frame, and how a place of the group's frame (the outermost's: cm from its axis, y up
// from its foot) is put in its own: p' = scale R (p - offset), R turning (x, y) by (c, s) to (c x + s y, -s x + c y),
// z kept. Its media as trace's (0: outside it), and how deep it stands (the outermost 0).
struct Member {
	const Shape *shape = nullptr;
	Vec3 offset;
	double c = 1.0, s = 0.0, scale = 1.0;
	std::array<double, MAX_MEDIA> index{ 1.0, 1.0, 1.0, 1.0 }, absorb{}, extinction{};
	const Inside *inside = nullptr;
	int level = 0;
	double top = 1.0e300; // (Stage 114) its rim's height in its frame: a ray in its core over it has left by its mouth
	// (Stage 96) not there for this ray: a bridge it has met in another layer (the same vessel: met once)
	bool gone = false;
};
inline constexpr int GROUP_MOST = 4;
// What becomes of one ray in a group: each member's own share (what its surfaces passed and turned away, what it took
// in, its core's chord in its own cm, its route, its meetings), the order the ray first met them, how far (the group's
// cm) it went before it met any, and where it last was and which way it went on, in the group's frame. Where the ray
// is, is the innermost member it is in: a member's surface between that medium and its own bends by both their
// indices; what of an outer one lies within an inner one is not met there.
struct GroupLanding {
	std::array<double, GROUP_MOST> pass{ 1.0, 1.0, 1.0, 1.0 }, absorbed{}, turned{}, chord{};
	std::array<std::array<double, SLUGS_MOST>, GROUP_MOST> slug{}; // (Stage 96) a tube member's chord in each of its slugs
	std::array<double, GROUP_MOST> gas{}; // (Stage 382) its core's chord in the gas over what lies in it (CORE_AIR), its own cm
	std::array<uint32_t, GROUP_MOST> route{};
	std::array<int, GROUP_MOST> meetings{};
	std::array<int, GROUP_MOST> order{ -1, -1, -1, -1 }; // the members it met, the first first
	int met = 0;
	double first = 0.0;
	Vec3 at, toward;
	bool left = true;
	int solid = -1; // the member in whose sediment it ended
	int mismatched = 0;
	// (Stage 109) the first clear surface it met: its share of what was turned away there, where (the group's frame), the
	// way it turned back, and whose surface it was (-1: none). What it shows is the room read along that way: the
	// pass's beam's mirror (GAME_SPEC §12.3), the truth's alike
	double m_share = 0.0;
	Vec3 m_at, m_toward;
	int m_member = -1;
	// (Stage 133) every clear surface its own path crossed, the first first: a branch of what was turned away there (its
	// share, where, which way, the media each member held it in on the side it came from, and whose surface). A branch
	// is this tracer started from its state (`from` below), which follows no reflection: a reflected ray is not
	// reflected again (the user's rule)
	struct Fork {
		double share = 0.0;
		Vec3 at, toward;
		std::array<int, GROUP_MOST> here{};
		int member = -1;
	};
	std::vector<Fork> forks;
};
// a ray through a complex from `origin` along `direction` (the first member's frame); `from`: a branch's start, the media
// each member holds it in there (it then keeps no branches of its own)
GroupLanding trace_group(const std::vector<Member> &members, Vec3 origin, Vec3 direction, const std::array<int, GROUP_MOST> *from = nullptr);

// The meetings a ray is allowed in one shape (Stage 33). Straight through a vessel is four, through its
// liquid's surface five, through a vortex and a floor more. Measured over the play (Stage 33): 2% of passages
// take more than eight. On the GPU a group of pixels pays for its longest ray.
inline constexpr int MEETINGS_MOST = 16;
// How often a ray may be turned back inside one shape (total reflection). A ray through a vessel, its liquid's
// surface, a vortex and a floor crosses many surfaces and is turned back at none: those are followed (to
// MEETINGS_MOST). Light held in the glass of a rim or a fillet is turned back again and again: after
// TURNS_MOST it goes straight on from where it is, as if the rest of the body were not there, and so does a ray
// still inside after MEETINGS_MOST. (The user's call, 2026-11-23: with a ray simply ended after eight meetings
// and bringing nothing, a vortex in a shallow liquid showed grey patches where its rays were cut short.)
inline constexpr int TURNS_MOST = 4;

// An upright cylinder of radius `outer` (cm) with a wall of `glass` (cm) around its core; with no
// glass, the core alone.
Shape cylinder(double outer, double glass);
// An upright prism: a triangle of glass seen from above, its corners (x, z).
Shape prism(const double corners[3][2]);
// A ball of glass (the tracer's rays bend up and down as well as across).
Shape ball(double radius);
// A vessel's glass, its profile turned about the upright axis (GAME_SPEC §12.3, Stage 24): y up from its
// base, cm. Its straight pieces are cones (cylinders, flat rings), its arcs tori (spheres where centred on
// the axis); the outside has air beyond it and glass within, the inside glass beyond and the core within.
Shape revolved(const glass::Vessel &vessel);
// The same, made once for each vessel and kept.
const Shape &revolved_of(const glass::Vessel &vessel);
// (Stage 96, GAME_SPEC §12.3, Bent cylinders) A tube's glass from its path (metres: x across, y away from the eye, z
// up), its bore and its wall (metres): a run a piece with an outer and an inner cylinder, an arc a piece with an
// outer and an inner ring of a torus over its sweep, no surface between two pieces; at each end a flat ring of glass
// and a disc across the bore (its mouth). In the shape's frame (cm: x across, y up, z away) the path's box as seen
// stands on y = 0 about x = 0, its depth as the path's own (`datum`: where the path's origin lies). False, with why,
// for no path, a corner with no fillet or one tighter than the glass's outer radius (glass does not fold), or more
// than PIECES_MOST pieces.
// A section of it (the user, 2026-11-29: the part of a tube that is in a vessel is drawn with that vessel, the rest
// by itself): the stretch of the path from `from` to `to` (metres along it; `to` under nought: its end), cut flat
// across at each end as a tube's own ends are. Its pieces keep their places along the whole path (what lies in it is
// given along the path, whichever section shows it).
bool tube(const chem::Path &path, double bore, double wall, Shape &out, std::string *why = nullptr, double from = 0.0, double to = -1.0);
// (Stage 172, GAME_SPEC §12.3, A stream) A stream's liquid from its path (in the picture's plane: metres, as a
// tube's) and its form: a shape of a path's kind with no glass, each piece one surface (`Patch::stream`) between its
// liquid (the core) and the air, closed at both ends by its own taper. Its `bore` and `outer` are the furthest its
// surface stands from its centre-line. False, with why, for no path, a form with no section, or an arc tighter than
// the section is thick there.
// (Stage 174, The air between) From `begins` to `ends` along the path (metres; an end under nought: the path's): a
// stream whose front has not come to the path's end has its last nose there, and one that has ended at its lip its
// first where its top is. Each of its pieces has, after its surface's patch, one no ray meets that holds where it
// begins and its profile (as the pass's table has them: a place of its own for neither).
bool stream(const chem::Path &path, const Stream &form, Shape &out, std::string *why = nullptr, double ends = -1.0, double begins = 0.0);
// a stream's section at a length along its path: its half-depth (x) and its half-thickness (y), cm
struct Radii {
	double a = 0.0, b = 0.0;
};
Radii stream_radii(const Patch &of, double s, double fallen);
// The length along a tube's path (cm) of a place within its bore (the shape's frame); false outside it.
bool place_along(const Shape &tube, const Vec3 &p, double &s);
// (Stage 96) A tube as seen by rays straight in (along z): whether it is over a place (x, y) of its frame, within
// `slack` cm: the place within its glass's radius of a piece's centre-line as seen (a run's a segment, an arc's a
// chain of chords). No ray straight in at a place it is not over meets it.
bool tube_over(const Shape &tube, double x, double y, double slack = 0.0);
// And rectangles of its frame that hold all it is over, close about it: one a run that lies along x or y as seen,
// else one a stretch of about `step` cm of its centre-line (a run aslant, an arc), each `slack` wider all round.
struct Footprint {
	double x0 = 0.0, y0 = 0.0, x1 = 0.0, y1 = 0.0;
};
std::vector<Footprint> tube_footprints(const Shape &tube, double step = 1.0, double slack = 0.0);

} // namespace lab::trace

namespace lab {

// O31 (GAME_SPEC §18, Stage 96): a path's shape is closed. Along rays through it (from every side, bent by real
// indices) no surface is met from a medium it does not bound and none with one medium on both sides; and what
// straight rays across its box go through of its core comes to the bore's section times the path's length, of its
// glass to the wall's section times it (within three standard errors of the count). "" where it holds.
std::string check_O31(const trace::Shape &tube, int rays = 6000, uint64_t seed = 96);

} // namespace lab
