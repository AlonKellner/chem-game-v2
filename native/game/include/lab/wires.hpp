#pragma once

#include "lab/glassware.hpp"

#include <span>
#include <string>
#include <string_view>
#include <vector>

// (Stage 1494, GAME_SPEC §13 Wires, §12.3, §18 WR1; docs/TDD_1494_WIRES.md) Where a wire lies on the bench: pure geometry,
// no world, as lab/tubing.hpp. Every wire of the bench (a lead, a part's signal wire, a rig, a monitor's sensing line, a
// viewer's cable) is routed by one router: in the bench's plane (cm, x from its left edge, z up from its lowest row's
// foot), each straight run at a multiple of 45 degrees, round what stands on the bench by a margin, through the places a
// player set (its vias, saved with it). Where two cross, the one laid later is a layer nearer the eye. A change of route
// is drawn over frames (SM1): what was drawn blended into what is routed, a wire made grown from its first end, one taken
// off drawn back into it. A sensor's wire ends in a probe on its vessel's wall, tilted to the wall's slope there.
//
// Stage 1494 as prepared: the declarations its failing tests need, each answering nothing (wires.cpp); the stage builds them.
namespace lab::wires {

struct Point {
	double x = 0.0, z = 0.0; // cm
	bool operator==(const Point &) const = default;
};

// What stands on the bench, by its outline's rectangle, cm (x0 < x1, z0 < z1): a vessel's, an instrument's, a part's
// face's, an electrode's rod's
struct Box {
	double x0 = 0.0, z0 = 0.0, x1 = 0.0, z1 = 0.0;
};

// The eight directions, k * 45 degrees from +x, counter-clockwise (z up)
enum class Heading : int { E = 0, NE, N, NW, W, SW, S, SE };

// A wire's end: its terminal, and the way the wire leaves it (a rod's clip: up; a jack on a face: out of the face, down;
// a part's port: to its right). Its first `stub_cm` go that way whatever stands there (a terminal is on its own body).
struct End {
	Point at;
	Heading leaves = Heading::N;
};

// The router's knobs (data/instruments.json's `wire`): its grid's pitch, the margin kept from every standing box, the
// stub from each end, and its integer costs (a straight pitch, a diagonal one, each 45 degrees turned), so a route is the
// same on every platform and no libm is called; and how long a change of route takes to be drawn (SM1)
struct Knobs {
	double pitch_cm = 0.0, margin_cm = 0.0, stub_cm = 0.0;
	int straight = 0, diagonal = 0, turn = 0;
	double shown_s = 0.0;
};
const Knobs &knobs();

// A routed wire: its corners from its first end to its second, each run between two at a multiple of 45 degrees (the
// stubs along their ends' headings; an end or a via off the grid joined to its nearest free node by at most two runs, one
// diagonal and one straight) (`found` false: no route keeps the margin; it is then drawn straight, and WR1 names it)
struct Route {
	std::vector<Point> corners;
	bool found = false;
	double length_cm() const;
};

// The least-cost route (A* over the octilinear grid: state a node and the heading it was come in by; turns of 45 and 90
// degrees only; ties broken by the node's place, row then column, and the heading's number), through each via in order,
// exactly; a via within a margin taken at the nearest free node (warned, never refused)
Route route(const End &a, const End &b, std::span<const Box> standing, std::span<const Point> via, const Knobs &knobs);

// Each run at a multiple of 45 degrees, to `tolerance_cm` across its length
bool octilinear(const Route &route, double tolerance_cm);
// The least distance from the route, past its stubs (`stub_cm` from each end), to any standing box (negative: inside one)
double clearance(const Route &route, std::span<const Box> standing, double stub_cm);
// WR1 (GAME_SPEC §18): every route found is octilinear past its stubs and keeps the margin from every standing box; one
// not found is named. Empty where it holds, else what broke it (which route, which box, how near)
std::string check_WR1(std::span<const Route> routes, std::span<const Box> standing, const Knobs &knobs);

// Where two routes cross (each pair once, `over` the one laid later), and each route's layer of the picture: 0 for one
// that crosses none, else the lowest of FIRST_LAYER to LAST_LAYER not held by one laid before that it crosses (-1: none)
struct Crossing {
	int over = -1, under = -1;
	Point at;
};
std::vector<Crossing> crossings(std::span<const Route> routes);
constexpr int FIRST_LAYER = 1, LAST_LAYER = 4;
std::vector<int> layers(std::span<const Route> routes);

// SM1: a wire as drawn. `blend`: what was drawn toward what is routed, by `share` (0 the one, 1 the other), each taken at
// `samples` places equally spaced along its length; `grown`: the first `share` of a route's length from its first end
std::vector<Point> blend(std::span<const Point> was, std::span<const Point> now, double share, int samples);
std::vector<Point> grown(std::span<const Point> corners, double share);
// How far a change of route has come `seconds` after it began: 0 to 1 over `knobs`' time, smooth at both ends
double shown_share(double seconds);

// A wire's meaning, and the insulation it is drawn in (data/optics/media.json's surfaces: its dye's reflectance)
enum class Meaning : int { Positive, Negative, Ground, Signal, Sensor };
// A lead's meaning by its terminals: a red jack (a meter's v or mA input, a supply's pos, an LED's anode) Positive; else a
// black one (com, neg, an LED's cathode) Negative; else (rod to rod) Negative. `jack` names are as `lead`'s ends
Meaning lead_meaning(std::string_view a, std::string_view b);
const char *surface(Meaning meaning);

// A sensor's probe on a vessel's wall: where on the outside it touches at `height_cm` over the base (r from the axis),
// and its tilt from upright, radians, the wall's slope there (dr/dy of the outside's radius; outward positive)
struct Probe {
	double r_cm = 0.0, y_cm = 0.0, tilt = 0.0;
};
Probe on_wall(const glass::Vessel &vessel, double height_cm);

} // namespace lab::wires
