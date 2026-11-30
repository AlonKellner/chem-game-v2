#pragma once

#include "chem/path.hpp"
#include "lab/glassware.hpp"

#include <span>
#include <string>
#include <utility>
#include <vector>

// (Stage 97, GAME_SPEC §13, Glass tubing; §12.3, Tubing layers) Where a tubing laid on the bench lies: pure geometry,
// no world. A tubing's path is points in the bench's plane, cm: x from the bench's left edge, z up from its lowest
// row's foot. What the lab asks of it: the core's path, whether it crosses itself, which vessel each end is in, which
// layer of the picture it lies in, and the picture's own path, with its bridges toward the eye.
namespace lab::tubing {

struct Point {
	double x = 0.0, z = 0.0; // cm
	bool operator==(const Point &) const = default;
};

// The path through the points, each inner one rounded by the bend: the core's (metres, y nought, z up). Not good
// where the core's is not (a run too short for its bends, two points at one place, a run doubling back).
chem::Path plane_path(std::span<const Point> points, double bend_cm);

// How far over its footprint's foot a vessel stands with a burner under it, on a balance's pan and in a
// spectrophotometer's well, cm (where the screen draws it: 94, 44 and 64 px at its 11.75 px a centimetre).
inline constexpr double OVER_BURNER_CM = 94.0 / 11.75, ON_BALANCE_CM = 44.0 / 11.75, IN_SPECTRO_CM = 64.0 / 11.75;

// A vessel standing on the bench: its axis's x and its base's z, cm, and its glass.
struct Standing {
	int item = -1;
	double x = 0.0, base = 0.0;
	const glass::Vessel *glass = nullptr;
};

// Where an end lies: in a vessel (its index in the lab's items) at a height over its inside's floor, the tubing
// leaving through its mouth `rim` cm along the path from that end; or in none (the room).
struct End {
	int item = -1;
	double port = 0.0, rim = 0.0; // cm
	bool operator==(const End &) const = default;
};
// An end is in a vessel when it lies within the vessel's hollow and the path from it goes up out of the mouth
// without leaving the hollow (its centre-line within the inside's radius at every height).
End end_in(const chem::Path &path, bool end_b, std::span<const Standing> standing);

// Two stretches of the centre-line that are not neighbours along the path come within the tube's outside diameter
// of each other: it crosses or touches itself.
bool crosses_itself(const chem::Path &path, double outer_cm);

// What the picture needs of one tubing on the bench: its path, its ends, and the stretch between the vessels it
// ends in (from `from` to `to` along the path, cm: the whole of it with no end in a vessel).
struct Laid {
	const chem::Path *path = nullptr;
	End a, b;
	double from() const { return a.item >= 0 ? a.rim : 0.0; }
	double to() const { return path->length() * 100.0 - (b.item >= 0 ? b.rim : 0.0); }
};
// Two tubings' stretches between vessels lie over each other on the screen (within an outside diameter).
bool lie_over(const Laid &one, const Laid &other, double outer_cm);
// A tubing's stretch between vessels lies over a vessel's outline on the screen.
bool lies_over(const Laid &one, const Standing &vessel, double outer_cm);
// A stretch within a vessel comes within an outside diameter of another tubing's stretch within the same vessel.
bool share_a_place(const Laid &one, const Laid &other, double outer_cm);

// Each tubing's layer of the picture (§12.3, Tubing layers), in the order laid: 0, the placed layer, for one whose
// stretch between vessels lies over no vessel and no other tubing; else the lowest of the tubing layers (FIRST to
// LAST) not held by one laid before it that it lies over; -1 where none is free.
constexpr int FIRST_LAYER = 2, LAST_LAYER = 5;
std::vector<int> layers(std::span<const Laid> laid, std::span<const Standing> standing, double outer_cm);

// The picture's path (§12.3: a bridge from each vessel's rim, aslant toward the eye): the plane's path with a depth,
// y, in metres, nought in the placed layer's plane and `depth_cm` toward the eye (negative y) in the tubing's own;
// from each end that is in a vessel, the path comes from nought at the rim to the full depth over `bridge_cm` along
// it. With no depth, or no end in a vessel, the plane's own path (at the depth, where no end is in a vessel).
// `cuts`: where the sections meet, along the picture's path, m: the end of the first vessel's tube, the end of its
// bridge, the start of the other bridge, the start of the other vessel's tube (each equal to its neighbour where
// there is no such section). `along`: pairs (along the plane's path, along the picture's), m, rising, to bring a
// slug's place from the one to the other.
struct Pictured {
	chem::Path path;
	double cuts[4] = { 0.0, 0.0, 0.0, 0.0 };
	std::vector<std::pair<double, double>> along;
	double picture(double plane_m) const; // a place along the plane's path, along the picture's
};
Pictured pictured(std::span<const Point> points, double bend_cm, const End &a, const End &b, double depth_cm, double bridge_cm);

// (Stage 98, GAME_SPEC §13, Flexible tubing) How a length of flexible tubing hangs between two places of the bench's
// plane: the points of its path (rounded by `bend_cm` as any tubing's), its whole length `length_cm` to a billionth.
// It hangs as a V under the lower of the two, as deep as its length takes it; where that would be under `floor_cm`
// it lies along the floor instead, its slack spread to both sides. Empty where it does not reach (the two farther
// apart than its length lets it hang with its bends).
std::vector<Point> hanging(const Point &from, const Point &to, double length_cm, double bend_cm, double floor_cm);

} // namespace lab::tubing
