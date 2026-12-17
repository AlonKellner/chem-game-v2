// Bent cylinders in the truth's tracer (GAME_SPEC §12.3, Stage 96): a patch in a frame of its own, a torus's ring
// swept about its own axis, a tube's shape made from its path, what lies in it along it. O30: closed forms (a piece's
// frame, a tube seen across, a turn, an interface); O31: a path's shape is closed. Each with what makes it fire.
#include "chem/optics.hpp"
#include "chem/path.hpp"
#include "lab/bent_demo.hpp"
#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/optics_trace.hpp"

#include "scene_file.hpp"

#include <doctest/doctest.h>

#include <array>
#include <chrono>
#include <cmath>
#include <numbers>
#include <random>
#include <string>
#include <vector>

using namespace lab;
using trace::Vec3;

namespace {

constexpr double N_GLASS = 1.47, N_WATER = 1.33, TAKES = 0.7; // the water's absorption, per cm
constexpr double BORE = 0.004, WALL = 0.001; // m: a tube of 4 mm bore and 1 mm wall
const std::array<double, trace::MAX_MEDIA> INDEX{ 1.0, N_GLASS, N_WATER, 1.0 }, ABSORB{ 0.0, 0.0, TAKES, 0.0 };

trace::Shape made(const chem::Path &path, double bore = BORE, double wall = WALL) {
	trace::Shape s;
	std::string why;
	REQUIRE_MESSAGE(trace::tube(path, bore, wall, s, &why), why);
	return s;
}

// a place and a way of the path's own metres (x across, y away from the eye, z up) in a shape's frame, and back
Vec3 at(const trace::Shape &s, const chem::Point3 &p) {
	return Vec3{ 100.0 * p.x + s.datum.x, 100.0 * p.z + s.datum.y, 100.0 * p.y + s.datum.z };
}
Vec3 way(const chem::Point3 &v) {
	return Vec3{ v.x, v.z, v.y };
}
chem::Point3 back(const trace::Shape &s, const Vec3 &p) {
	return chem::Point3{ (p.x - s.datum.x) / 100.0, (p.z - s.datum.z) / 100.0, (p.y - s.datum.y) / 100.0 };
}
chem::Point3 back_way(const Vec3 &v) {
	return chem::Point3{ v.x, v.z, v.y };
}

chem::Point3 plus(const chem::Point3 &a, const chem::Point3 &b, double k = 1.0) {
	return chem::Point3{ a.x + k * b.x, a.y + k * b.y, a.z + k * b.z };
}
double dot(const chem::Point3 &a, const chem::Point3 &b) {
	return a.x * b.x + a.y * b.y + a.z * b.z;
}
chem::Point3 cross(const chem::Point3 &a, const chem::Point3 &b) {
	return chem::Point3{ a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
}
chem::Point3 unit(const chem::Point3 &v) {
	const double l = std::sqrt(dot(v, v));
	return chem::Point3{ v.x / l, v.y / l, v.z / l };
}
double angle_between(const chem::Point3 &a, const chem::Point3 &b) {
	const chem::Point3 c = cross(a, b);
	return std::atan2(std::sqrt(dot(c, c)), dot(a, b));
}

// what a surface between two media passes head on, and aslant (unpolarised) at an angle from its normal
double head_on(double n1, double n2) {
	const double r = (n1 - n2) / (n1 + n2);
	return 1.0 - r * r;
}
double aslant(double n1, double n2, double theta) {
	const double cos_i = std::cos(theta), sin_t = n1 / n2 * std::sin(theta), cos_t = std::sqrt(1.0 - sin_t * sin_t);
	const double rs = (n1 * cos_i - n2 * cos_t) / (n1 * cos_i + n2 * cos_t), rp = (n1 * cos_t - n2 * cos_i) / (n1 * cos_t + n2 * cos_i);
	return 1.0 - 0.5 * (rs * rs + rp * rp);
}

// O30 (a): a ray through a tube lying along `lying`'s path is the same ray, turned by (e1, e2, d) and moved to
// `start`, through the tube upright. "" where it is.
std::string same_turned(const trace::Shape &upright, const trace::Shape &lying, const chem::Point3 &start, const chem::Point3 &e1, const chem::Point3 &e2, const chem::Point3 &d, const chem::Point3 &from,
		const chem::Point3 &toward) {
	const auto turn = [&](const chem::Point3 &v) { return plus(plus(chem::Point3{ e1.x * v.x, e1.y * v.x, e1.z * v.x }, e2, v.y), d, v.z); };
	const trace::Landing a = trace::trace(upright, at(upright, from), way(toward), 1.0e9, INDEX, nullptr, &ABSORB);
	const trace::Landing b = trace::trace(lying, at(lying, plus(start, turn(from))), way(turn(toward)), 1.0e9, INDEX, nullptr, &ABSORB);
	// (not its route: a route ends with whether the ray leaves away from the eye, which a turn changes)
	if (a.meetings != b.meetings || b.astray != 0 || b.mismatched != 0) {
		return "the turned ray meets " + std::to_string(b.meetings) + " surfaces, the upright one " + std::to_string(a.meetings);
	}
	if (std::fabs(a.pass - b.pass) > 1.0e-9 || std::fabs(a.turned - b.turned) > 1.0e-9 || std::fabs(a.absorbed - b.absorbed) > 1.0e-9) {
		return "the turned ray passes " + std::to_string(b.pass) + ", the upright one " + std::to_string(a.pass);
	}
	for (const int medium : { trace::GLASS, trace::CORE }) {
		if (std::fabs(a.chord[static_cast<size_t>(medium)] - b.chord[static_cast<size_t>(medium)]) > 1.0e-9) {
			return "the turned ray's chord in medium " + std::to_string(medium) + " is " + std::to_string(b.chord[static_cast<size_t>(medium)]) + " cm, the upright one's " +
				   std::to_string(a.chord[static_cast<size_t>(medium)]);
		}
	}
	const chem::Point3 left = plus(start, turn(back(upright, a.at))), went = turn(back_way(a.toward));
	const chem::Point3 is = back(lying, b.at), goes = back_way(b.toward);
	if (std::fabs(left.x - is.x) + std::fabs(left.y - is.y) + std::fabs(left.z - is.z) > 1.0e-11 || std::fabs(went.x - goes.x) + std::fabs(went.y - goes.y) + std::fabs(went.z - goes.z) > 1.0e-9) {
		return "the turned ray leaves somewhere else";
	}
	return "";
}

// O30 (c): through a quarter turn (up 10 cm, then across, a fillet of 3 cm: in the screen's plane, its axis the
// eye's), a ray in the arc's plane from its centre through its middle, and one along its axis through the bore's
// middle there, each meet four surfaces head on; one along the axis through the circle's far side meets nothing.
std::string turn_head_on(const trace::Shape &bent) {
	const chem::Point3 centre{ 0.03, 0.0, 0.07 }, out = unit(chem::Point3{ -1.0, 0.0, 1.0 }), axis{ 0.0, 1.0, 0.0 };
	const double r = 50.0 * BORE, wall = 100.0 * WALL;
	const double passes = head_on(1.0, N_GLASS) * head_on(N_GLASS, N_WATER) * head_on(N_WATER, N_GLASS) * head_on(N_GLASS, 1.0) * std::exp(-TAKES * 2.0 * r);
	const chem::Point3 middle = plus(centre, out, 0.03);
	const struct {
		chem::Point3 from, toward;
		const char *name;
	} rays[2] = { { centre, out, "in the arc's plane from its centre" }, { plus(middle, axis, -0.05), axis, "along the arc's axis" } };
	for (const auto &ray : rays) {
		const trace::Landing l = trace::trace(bent, at(bent, ray.from), way(ray.toward), 1.0e9, INDEX, nullptr, &ABSORB);
		if (l.meetings != 4 || l.astray != 0 || l.mismatched != 0) {
			return std::string("the ray ") + ray.name + " meets " + std::to_string(l.meetings) + " surfaces";
		}
		if (std::fabs(l.pass - passes) > 1.0e-9 || std::fabs(l.chord[trace::CORE] - 2.0 * r) > 1.0e-9 || std::fabs(l.chord[trace::GLASS] - 2.0 * wall) > 1.0e-9) {
			return std::string("the ray ") + ray.name + " passes " + std::to_string(l.pass) + " of " + std::to_string(passes) + ", its chords " + std::to_string(l.chord[trace::CORE]) + " and " +
				   std::to_string(l.chord[trace::GLASS]) + " cm";
		}
		if (angle_between(back_way(l.toward), ray.toward) > 1.0e-9) {
			return std::string("the ray ") + ray.name + " is bent";
		}
	}
	// past the sweep: the far side of the arc's circle, and a little beyond each of its ends
	for (const double a : { std::numbers::pi, -0.6, 0.5 * std::numbers::pi + 0.6 }) {
		// (the arc runs from straight left of its centre, a = 0, up and round to straight over it, a quarter turn)
		const chem::Point3 on = plus(centre, chem::Point3{ -0.03 * std::cos(a), 0.0, 0.03 * std::sin(a) });
		const trace::Landing l = trace::trace(bent, at(bent, plus(on, axis, -0.05)), way(axis), 1.0e9, INDEX, nullptr, &ABSORB);
		// (just past an end the next run is there: 3 (1 - cos 0.6) cm off its axis, beyond its glass)
		if (l.meetings != 0) {
			return "a ray past the arc's sweep meets " + std::to_string(l.meetings) + " surfaces";
		}
	}
	return "";
}

// O30 (d): a wide short tube upright (4 cm bore, 1 cm long), air under water, the interface half way up
struct Layered {
	trace::Shape shape;
	trace::Inside inside;
};
void layered(Layered &l, double n_under = 1.0, double n_over = N_WATER) {
	l.shape = made(chem::straight_path(chem::Point3{ 0, 0, 0 }, chem::Point3{ 0, 0, 0.01 }), 0.04, 0.002);
	l.inside = trace::Inside{};
	l.inside.tube = &l.shape;
	l.inside.slug_count = 2;
	l.inside.slugs[0] = trace::Slug{ 0.5, false, n_under, 0.0, 0.0 };
	l.inside.slugs[1] = trace::Slug{ 1.0, true, n_over, 0.0, 0.0 };
}
std::string interface_holds(const Layered &l) {
	// along the axis, from under its mouth: the mouth (air into air), the interface, the upper mouth (water into air)
	const trace::Landing up = trace::trace(l.shape, at(l.shape, chem::Point3{ 0, 0, -0.01 }), way(chem::Point3{ 0, 0, 1 }), 1.0e9, INDEX, &l.inside);
	const double once = head_on(1.0, N_WATER);
	if (up.meetings != 3 || up.astray != 0 || std::fabs(up.pass - once * once) > 1.0e-12 || std::fabs(up.slug[0] - 0.5) > 1.0e-9 || std::fabs(up.slug[1] - 0.5) > 1.0e-9 ||
			std::fabs(up.chord[trace::CORE] - 0.5) > 1.0e-9 || std::fabs(up.chord[trace::CORE_AIR] - 0.5) > 1.0e-9) {
		return "along the axis it passes " + std::to_string(up.pass) + " of " + std::to_string(once * once) + " in " + std::to_string(up.meetings) + " meetings, " + std::to_string(up.slug[0]) + " and " +
			   std::to_string(up.slug[1]) + " cm in its slugs";
	}
	// aslant by 30 degrees from a millimetre under the mouth: Snell's angle in the water, the way it had on leaving
	const double theta = std::numbers::pi / 6.0, in_water = std::asin(std::sin(theta) / N_WATER);
	const chem::Point3 toward{ std::sin(theta), 0.0, std::cos(theta) };
	const trace::Landing tilt = trace::trace(l.shape, at(l.shape, chem::Point3{ 0, 0, -0.001 }), way(toward), 1.0e9, INDEX, &l.inside);
	const double across = 0.006 * std::tan(theta) + 0.005 * std::tan(in_water), passes = aslant(1.0, N_WATER, theta) * aslant(N_WATER, 1.0, in_water);
	const chem::Point3 left = back(l.shape, tilt.at);
	if (tilt.meetings != 3 || std::fabs(left.x - across) > 1.0e-11 || std::fabs(left.z - 0.01) > 1.0e-11 || std::fabs(tilt.slug[1] - 0.5 / std::cos(in_water)) > 1.0e-9 || std::fabs(tilt.pass - passes) > 1.0e-12 ||
			angle_between(back_way(tilt.toward), toward) > 1.0e-9) {
		return "aslant it leaves at " + std::to_string(left.x * 100.0) + " cm across, Snell's " + std::to_string(across * 100.0) + "; it passes " + std::to_string(tilt.pass) + " of " + std::to_string(passes);
	}
	return "";
}

} // namespace

TEST_CASE("bent: a tube's shape from its path: its pieces in order along it, its box on its frame's floor about its middle, the place along it of a point in its bore; refused with no fillet, with one tighter than its glass, with more pieces than a shape holds (Stage 96)") {
	const chem::Point3 corners[3] = { { 0, 0, 0 }, { 0, 0, 0.10 }, { 0.10, 0, 0.10 } };
	const chem::Path path = chem::bent_path(corners, 0.03);
	REQUIRE(path.good());
	const trace::Shape s = made(path);
	REQUIRE(s.pieces.size() == 5); // a cap, a run, an arc, a run, a cap
	CHECK(s.patches.size() == 10);
	CHECK(s.bore == doctest::Approx(0.2));
	CHECK(s.outer == doctest::Approx(0.3));
	CHECK(s.length == doctest::Approx(100.0 * path.length()));
	CHECK(s.pieces[2].major == doctest::Approx(3.0));
	CHECK(s.pieces[2].sweep == doctest::Approx(0.5 * std::numbers::pi));
	double along = 0.0;
	for (const trace::Piece &k : s.pieces) {
		CHECK(k.from == doctest::Approx(along).epsilon(1e-12));
		along += k.length;
		for (int i = 0; i < 3; ++i) { // a turn: its rows units, each across the others
			for (int j = 0; j < 3; ++j) {
				CHECK(k.r[i][0] * k.r[j][0] + k.r[i][1] * k.r[j][1] + k.r[i][2] * k.r[j][2] == doctest::Approx(i == j ? 1.0 : 0.0).epsilon(1e-12));
			}
		}
	}
	// its box: 10 cm and its glass each way, standing on y = 0 about x = 0, as deep as its glass
	CHECK(s.box_lo.x == doctest::Approx(-5.3));
	CHECK(s.box_hi.x == doctest::Approx(5.3));
	CHECK(s.box_lo.y == doctest::Approx(0.0).epsilon(1e-12));
	CHECK(s.box_hi.y == doctest::Approx(10.6));
	CHECK(s.box_lo.z == doctest::Approx(-0.3));
	CHECK(s.box_hi.z == doctest::Approx(0.3));
	// every place of the centre-line is at its own length along it; a place in the glass is not in the bore
	for (double at_m = 0.0; at_m <= path.length(); at_m += path.length() / 37.0) {
		double found = -1.0;
		REQUIRE(trace::place_along(s, at(s, path.point(at_m)), found));
		CHECK(found == doctest::Approx(100.0 * at_m).epsilon(1e-9));
	}
	double none = 0.0;
	CHECK_FALSE(trace::place_along(s, at(s, chem::Point3{ 0.0025, 0, 0.05 }), none));
	// what has no shape
	trace::Shape out;
	std::string why;
	CHECK_FALSE(trace::tube(chem::bent_path(corners, 0.0), BORE, WALL, out, &why)); // a corner with no fillet
	CHECK(why.find("fold") != std::string::npos);
	CHECK_FALSE(trace::tube(chem::bent_path(corners, 0.002), BORE, WALL, out, &why)); // a fillet of 2 mm for glass 3 mm out
	CHECK_FALSE(trace::tube(chem::Path{}, BORE, WALL, out, &why));
	std::vector<chem::Point3> zigzag;
	for (int k = 0; k < 40; ++k) {
		zigzag.push_back(chem::Point3{ 0.05 * k, 0, k % 2 == 0 ? 0.0 : 0.05 });
	}
	const chem::Path longer = chem::bent_path(zigzag, 0.01);
	REQUIRE(longer.good());
	CHECK_FALSE(trace::tube(longer, BORE, WALL, out, &why)); // 39 runs and 38 arcs
	CHECK(why.find("two tubes") != std::string::npos);
}

TEST_CASE("bent: a section of a tube is that stretch of it, cut flat across: closed by itself, its pieces at their places along the whole path, a ray across its middle what it is across the whole tube's (Stage 96)") {
	// (the user, 2026-11-29: the part of a tube that is in a vessel is drawn with that vessel, the rest by itself)
	const chem::Point3 corners[4] = { { 0, 0, 0 }, { 0, 0, 0.10 }, { 0.10, 0, 0.10 }, { 0.10, 0.05, 0.02 } };
	const chem::Path path = chem::bent_path(corners, 0.025);
	REQUIRE(path.good());
	const trace::Shape whole = made(path);
	// from the middle of the first run to the middle of the second arc; and the rest
	const double cut_a = 0.04, cut_b = path.pieces()[3].start + 0.5 * path.pieces()[3].length;
	REQUIRE(path.pieces()[3].radius > 0.0);
	trace::Shape first, middle, last;
	std::string why;
	REQUIRE_MESSAGE(trace::tube(path, BORE, WALL, first, &why, 0.0, cut_a), why);
	REQUIRE_MESSAGE(trace::tube(path, BORE, WALL, middle, &why, cut_a, cut_b), why);
	REQUIRE_MESSAGE(trace::tube(path, BORE, WALL, last, &why, cut_b), why);
	CHECK(first.length + middle.length + last.length == doctest::Approx(whole.length).epsilon(1e-12));
	CHECK(middle.from == doctest::Approx(100.0 * cut_a));
	CHECK(last.from == doctest::Approx(100.0 * cut_b));
	for (const trace::Shape *section : { &first, &middle, &last }) {
		const std::string held = check_O31(*section);
		CHECK_MESSAGE(held == "", held);
		// every place of its centre-line at its length along the whole path
		for (double s = section->from + 1e-6; s < section->from + section->length; s += section->length / 23.0) {
			double found = -1.0;
			REQUIRE(trace::place_along(*section, at(*section, path.point(s / 100.0)), found));
			CHECK(found == doctest::Approx(s).epsilon(1e-9));
		}
		double none = 0.0;
		CHECK_FALSE(trace::place_along(*section, at(*section, path.point((section->from + section->length) / 100.0 + 0.004 < path.length() ? (section->from + section->length) / 100.0 + 0.004 : section->from / 100.0 - 0.004)), none));
	}
	// rays across the middle section, well within it: what they are across the whole tube
	std::mt19937_64 rng(7);
	std::uniform_real_distribution<double> uniform(0.0, 1.0);
	int elsewhere = 0; // (rays that go on to meet the whole tube again somewhere outside the section)
	for (int k = 0; k < 300; ++k) {
		const double s = cut_a + 0.01 + (cut_b - cut_a - 0.02) * uniform(rng);
		const chem::Point3 on = path.point(s), along = path.tangent(s);
		// a way across the tube there, and a point within its glass
		const chem::Point3 any{ 2.0 * uniform(rng) - 1.0, 2.0 * uniform(rng) - 1.0, 2.0 * uniform(rng) - 1.0 };
		const chem::Point3 across = unit(cross(along, any)), other = cross(along, across);
		const chem::Point3 aim = plus(on, other, 0.0028 * (2.0 * uniform(rng) - 1.0));
		const chem::Point3 from = plus(aim, across, -0.004);
		const trace::Landing a = trace::trace(whole, at(whole, from), way(across), 1.0e9, INDEX, nullptr, &ABSORB);
		const trace::Landing b = trace::trace(middle, at(middle, from), way(across), 1.0e9, INDEX, nullptr, &ABSORB);
		if (a.meetings != b.meetings) {
			++elsewhere;
			continue;
		}
		CHECK(b.astray == 0); // (four meetings, or two through the glass alone, or three turned back at the water)
		CHECK(b.pass == doctest::Approx(a.pass).epsilon(1e-9));
		CHECK(b.chord[trace::CORE] == doctest::Approx(a.chord[trace::CORE]).epsilon(1e-9));
		CHECK(b.chord[trace::GLASS] == doctest::Approx(a.chord[trace::GLASS]).epsilon(1e-9));
	}
	CHECK(elsewhere < 30);
	trace::Shape none;
	CHECK_FALSE(trace::tube(path, BORE, WALL, none, &why, 0.05, 0.05));
}

TEST_CASE("bent: a tube as seen: every ray straight in that meets it is at a place it is over and in one of its rectangles; the rectangles close about it (an arch's a tenth of its box), and away from its glass it is over nothing (Stage 96)") {
	const chem::Point3 arch[4] = { { 0, 0, 0 }, { 0, 0, 0.20 }, { 0.25, 0, 0.20 }, { 0.25, 0, 0.03 } };
	const chem::Point3 aslant[5] = { { 0, 0, 0 }, { 0, 0, 0.04 }, { 0.08, -0.03, 0.10 }, { 0.14, 0.02, 0.07 }, { 0.14, 0.02, 0.16 } };
	std::mt19937_64 rng(11);
	std::uniform_real_distribution<double> uniform(0.0, 1.0);
	for (const chem::Path &path : { chem::bent_path(arch, 0.03), chem::bent_path(aslant, 0.015) }) {
		REQUIRE(path.good());
		const trace::Shape s = made(path);
		const std::vector<trace::Footprint> prints = trace::tube_footprints(s);
		const double width = s.box_hi.x - s.box_lo.x, height = s.box_hi.y - s.box_lo.y;
		double area = 0.0;
		for (const trace::Footprint &f : prints) {
			area += (f.x1 - f.x0) * (f.y1 - f.y0);
			CHECK(f.x0 >= s.box_lo.x - 0.1); // within the box (but a chord's sag about an arc)
			CHECK(f.y1 <= s.box_hi.y + 0.1);
		}
		int met = 0, over = 0, covered = 0;
		for (int k = 0; k < 20000; ++k) {
			const double x = s.box_lo.x - 0.5 + (width + 1.0) * uniform(rng), y = s.box_lo.y - 0.5 + (height + 1.0) * uniform(rng);
			const trace::Landing l = trace::trace(s, Vec3{ x, y, s.box_lo.z - 1.0 }, Vec3{ 0, 0, 1 }, 1.0e9, INDEX);
			const bool is_over = trace::tube_over(s, x, y);
			bool in_print = false;
			for (const trace::Footprint &f : prints) {
				in_print = in_print || (x >= f.x0 && x <= f.x1 && y >= f.y0 && y <= f.y1);
			}
			if (l.meetings > 0) {
				++met;
				CHECK(is_over);
				CHECK(in_print);
			}
			over += is_over ? 1 : 0;
			covered += in_print ? 1 : 0;
			CHECK((in_print || !is_over)); // what it is over is in a rectangle
		}
		CAPTURE(prints.size());
		CHECK(met > 200);
		// close about it: what it is over is little more than what its rays meet (a chord's sag, the caps' ends), and its
		// rectangles less than four times that (a stretch aslant is the worst: a square about a band)
		CHECK(over < met * 1.15 + 20);
		CHECK(covered < met * 4);
		MESSAGE(prints.size() << " rectangles, " << area << " cm^2 of them for a box of " << width * height << "; of 20000 places " << met << " met, " << over << " over, " << covered << " in a rectangle");
	}
	// the arch: its box is the bench's, its rectangles a tenth of it
	const trace::Shape s = made(chem::bent_path(arch, 0.03));
	double area = 0.0;
	for (const trace::Footprint &f : trace::tube_footprints(s)) {
		area += (f.x1 - f.x0) * (f.y1 - f.y0);
	}
	CHECK(area < 0.1 * (s.box_hi.x - s.box_lo.x) * (s.box_hi.y - s.box_lo.y));
	CHECK_FALSE(trace::tube_over(s, 0.0, 5.0)); // under the middle of the arch
	CHECK(trace::tube_over(s, s.box_lo.x + 0.3, 5.0)); // on its first leg
	CHECK(trace::tube_over(s, s.box_lo.x + 0.3 + 0.35, 5.0, 0.1)); // a millimetre beside it, with a millimetre's slack
	CHECK_FALSE(trace::tube_over(s, s.box_lo.x + 0.3 + 0.35, 5.0));
}

TEST_CASE("invariant O30: a bent cylinder's closed forms in the truth's tracer: a tube lying along any direction is the tube upright, turned; it fires on a piece read in the shape's frame (Stage 96)") {
	const double length = 0.06;
	const trace::Shape upright = made(chem::straight_path(chem::Point3{ 0, 0, 0 }, chem::Point3{ 0, 0, length }));
	std::mt19937_64 rng(96);
	std::uniform_real_distribution<double> uniform(0.0, 1.0);
	int fired = 0, rays = 0;
	for (int k = 0; k < 40; ++k) {
		// a way in space, two units across it, and a place
		const double z = 2.0 * uniform(rng) - 1.0, turn = 2.0 * std::numbers::pi * uniform(rng), r = std::sqrt(1.0 - z * z);
		const chem::Point3 d{ r * std::cos(turn), r * std::sin(turn), z };
		const chem::Point3 e1 = unit(cross(d, std::fabs(d.x) < 0.9 ? chem::Point3{ 1, 0, 0 } : chem::Point3{ 0, 1, 0 })), e2 = cross(d, e1);
		const chem::Point3 start{ 0.3 * uniform(rng), 0.3 * uniform(rng), 0.3 * uniform(rng) };
		const trace::Shape lying = made(chem::straight_path(start, plus(start, d, length)));
		trace::Shape unturned = lying; // (its run read in the shape's own frame: what the check is for)
		unturned.pieces[1] = trace::Piece{};
		unturned.pieces[1].length = lying.pieces[1].length;
		for (int n = 0; n < 25; ++n) {
			// from 5 cm off its axis toward a point within its glass
			const double a = 2.0 * std::numbers::pi * uniform(rng), b = 2.0 * std::numbers::pi * uniform(rng), off = 0.003 * uniform(rng);
			const chem::Point3 from{ 0.05 * std::cos(a), 0.05 * std::sin(a), length * (1.4 * uniform(rng) - 0.2) }, aim{ off * std::cos(b), off * std::sin(b), length * uniform(rng) };
			const chem::Point3 toward = unit(plus(aim, from, -1.0));
			const std::string held = same_turned(upright, lying, start, e1, e2, d, from, toward);
			CHECK_MESSAGE(held == "", held);
			fired += same_turned(upright, unturned, start, e1, e2, d, from, toward) != "" ? 1 : 0;
			++rays;
		}
	}
	CHECK(fired > rays * 9 / 10);
}

TEST_CASE("invariant O30: a tube seen across keeps n r sin i through its four circles (Bouguer): its chords, the angle it is turned through, what it passes along a diameter (Stage 96)") {
	const trace::Shape upright = made(chem::straight_path(chem::Point3{ 0, 0, 0 }, chem::Point3{ 0, 0, 0.06 }));
	const double r = 50.0 * BORE, outer = r + 100.0 * WALL; // cm
	for (const double share : { 0.0, 0.2, 0.5, 0.8, 0.95 }) {
		const double b = share * r; // how far from the axis the ray comes in, cm
		const chem::Point3 toward{ 0, 1, 0 };
		const trace::Landing l = trace::trace(upright, at(upright, chem::Point3{ b / 100.0, -0.05, 0.03 }), way(toward), 1.0e9, INDEX, nullptr, &ABSORB);
		CAPTURE(share);
		CHECK(l.meetings == 4);
		CHECK(l.astray == 0);
		const double in_core = 2.0 * std::sqrt(r * r - b * b / (N_WATER * N_WATER));
		const double in_glass = 2.0 * (std::sqrt(outer * outer - b * b / (N_GLASS * N_GLASS)) - std::sqrt(r * r - b * b / (N_GLASS * N_GLASS)));
		CHECK(l.chord[trace::CORE] == doctest::Approx(in_core).epsilon(1e-10));
		CHECK(l.chord[trace::GLASS] == doctest::Approx(in_glass).epsilon(1e-10));
		const double turned = 2.0 * (std::asin(b / outer) - std::asin(b / (N_GLASS * outer)) + std::asin(b / (N_GLASS * r)) - std::asin(b / (N_WATER * r)));
		CHECK(angle_between(back_way(l.toward), toward) == doctest::Approx(std::fabs(turned)).epsilon(1e-9));
		CHECK(l.pass + l.absorbed + l.turned == doctest::Approx(1.0).epsilon(1e-12));
		if (share == 0.0) {
			CHECK(l.pass == doctest::Approx(head_on(1.0, N_GLASS) * head_on(N_GLASS, N_WATER) * head_on(N_WATER, N_GLASS) * head_on(N_GLASS, 1.0) * std::exp(-TAKES * 2.0 * r)).epsilon(1e-12));
		}
	}
}

TEST_CASE("invariant O30: a turn in the screen's plane: a ray through the arc's centre in its plane and one along its axis meet four surfaces head on, one past its sweep nothing; it fires on a ring read about the shape's axis (Stage 96)") {
	const chem::Point3 corners[3] = { { 0, 0, 0 }, { 0, 0, 0.10 }, { 0.10, 0, 0.10 } };
	const trace::Shape bent = made(chem::bent_path(corners, 0.03));
	const std::string held = turn_head_on(bent);
	CHECK_MESSAGE(held == "", held);
	trace::Shape about_y = bent; // (the arc's frame lost: its rings about the shape's own upright axis)
	const trace::Piece was = bent.pieces[2];
	about_y.pieces[2] = trace::Piece{};
	about_y.pieces[2].o = was.o;
	about_y.pieces[2].major = was.major;
	about_y.pieces[2].sweep = was.sweep;
	about_y.pieces[2].from = was.from;
	about_y.pieces[2].length = was.length;
	CHECK(turn_head_on(about_y) != "");
	trace::Shape all_round = bent; // (no sweep: the whole torus)
	for (trace::Patch &p : all_round.patches) {
		p.sweep = 0.0;
	}
	CHECK(turn_head_on(all_round) != "");
}

TEST_CASE("invariant O30: an interface across a tube's bore: along the axis from air into water what Fresnel passes head on, each slug its own chord; aslant, Snell's angle; it fires on the two slugs' indices changed about (Stage 96)") {
	Layered l;
	layered(l);
	const std::string held = interface_holds(l);
	CHECK_MESSAGE(held == "", held);
	Layered wrong;
	layered(wrong, N_WATER, 1.0); // (the water's index on the air under it)
	CHECK(interface_holds(wrong) != "");
	Layered none;
	layered(none);
	none.inside.slug_count = 1; // (no interface: one slug of air the whole way)
	CHECK(interface_holds(none) != "");
}

TEST_CASE("invariant O31: a path's shape is closed: random paths in space, no surface met from the wrong side, the inside's volume the bore's section times the length; it fires on a piece turned a degree, an arc swept short, a bore not the surfaces' (Stage 96)") {
	std::mt19937_64 rng(31);
	std::uniform_real_distribution<double> uniform(0.0, 1.0);
	int made_paths = 0;
	for (int k = 0; k < 40 && made_paths < 10; ++k) {
		// three to five runs, each on rightward (so it never comes back through itself), up or down, nearer or further
		std::vector<chem::Point3> points{ chem::Point3{ 0, 0, 0 } };
		const int runs = 3 + static_cast<int>(3.0 * uniform(rng));
		for (int n = 0; n < runs; ++n) {
			const chem::Point3 toward = unit(chem::Point3{ 0.6 + 0.4 * uniform(rng), 1.6 * uniform(rng) - 0.8, 1.6 * uniform(rng) - 0.8 });
			points.push_back(plus(points.back(), toward, 0.06 + 0.06 * uniform(rng)));
		}
		const chem::Path path = chem::bent_path(points, 0.012 + 0.012 * uniform(rng));
		trace::Shape s;
		if (!path.good() || !trace::tube(path, BORE, WALL, s)) {
			continue;
		}
		++made_paths;
		const std::string held = check_O31(s);
		CHECK_MESSAGE(held == "", held);
		if (made_paths > 3) {
			continue;
		}
		// what makes it fire
		trace::Shape gap = s; // its first arc turned a degree about its own x: its ends no longer where its runs end
		for (trace::Piece &piece : gap.pieces) {
			if (piece.major > 0.0) {
				const double c = std::cos(std::numbers::pi / 180.0), sn = std::sin(std::numbers::pi / 180.0);
				for (int j = 0; j < 3; ++j) {
					const double y = piece.r[1][j], z = piece.r[2][j];
					piece.r[1][j] = c * y + sn * z;
					piece.r[2][j] = -sn * y + c * z;
				}
				break;
			}
		}
		CHECK(check_O31(gap) != "");
		trace::Shape shorter = s; // an arc swept a tenth short
		for (trace::Patch &p : shorter.patches) {
			p.sweep *= 0.9;
		}
		CHECK(check_O31(shorter) != "");
		trace::Shape wider = s; // a bore a fifth wider than its surfaces
		wider.bore *= 1.2;
		CHECK(check_O31(wider) != "");
	}
	CHECK(made_paths == 10);
}

namespace {

// a section's item: its glass, and water in it
ItemView glass_of_tube(bool wet) {
	ItemView it;
	it.id = "tubing";
	it.kind = "vessel";
	it.celsius = 20.0;
	it.liquid_ml = it.condensed_ml = wet ? 1.0 : 0.0;
	SubstanceView glass;
	glass.species = "glass";
	glass.phase = 's';
	glass.mol = 0.1;
	glass.g = 6.0;
	glass.wall = true;
	it.contents.push_back(glass);
	if (wet) {
		SubstanceView water;
		water.species = "water";
		water.phase = 'l';
		water.mol = 1.0 / 18.015;
		water.g = water.ml = 1.0;
		it.contents.push_back(water);
	}
	return it;
}

} // namespace

TEST_CASE("bent scene: a tube's section is a body of the scene: its rectangle its box as seen at the room's scale about where its path's origin stands, what lies in it given, its slugs kept; its shape in the shapes' buffer with its pieces; the scene file writes it and reads it back (Stage 96)") {
	using namespace lab::optics_layout;
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	const double px_per_cm = room.wall_px / 20.0;
	const chem::Point3 corners[4] = { { 0, 0, 0 }, { 0, 0, 0.20 }, { 0.25, 0, 0.20 }, { 0.25, 0, 0.03 } };
	lab::OpticsTube tube;
	tube.path = chem::bent_path(corners, 0.03);
	tube.bore = BORE;
	tube.wall = WALL;
	tube.slugs = { { 0.12, true }, { 0.5, false }, { tube.path.length(), true } };
	const ItemView glass = glass_of_tube(true);
	lab::OpticsBody whole;
	whole.item = &glass;
	whole.x = 300.0f; // where the path's origin stands on the screen: the foot of its first leg
	whole.y = 600.0f;
	whole.tubing = &tube;
	lab::OpticsBody part = whole; // the stretch from 5 cm to 30 cm along it, on a layer of its own
	part.tubing_from = 0.05;
	part.tubing_to = 0.30;
	part.layer = 2;
	lab::OpticsScene scene;
	lab::optics_compose(scene, room, { whole, part });
	REQUIRE(static_cast<int>(scene.table[0]) == 2);
	REQUIRE(scene.sections.size() == 2);
	trace::Shape shapes[2];
	REQUIRE(trace::tube(tube.path, BORE, WALL, shapes[0]));
	REQUIRE(trace::tube(tube.path, BORE, WALL, shapes[1], nullptr, 0.05, 0.30));
	for (const lab::OpticsSection &section : scene.sections) {
		const int b = section.body;
		const trace::Shape &shape = shapes[section.from > 0.0 ? 1 : 0];
		CAPTURE(b);
		CHECK(section.to - section.from == doctest::Approx(shape.length / 100.0).epsilon(1e-12));
		REQUIRE(section.slugs.size() == 3);
		CHECK(section.slugs[0].first == doctest::Approx(12.0).epsilon(1e-3)); // (to a sixty-fourth of a pixel)
		CHECK(section.slugs[0].second);
		CHECK_FALSE(section.slugs[1].second);
		CHECK(section.slugs[2].first == doctest::Approx(100.0 * tube.path.length()).epsilon(1e-12));
		// its rectangle: the shape's box as seen, the path's origin at (300, 600)
		const float *rect = &scene.table[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + RECT) * 4];
		CHECK(rect[2] == doctest::Approx((shape.box_hi.x - shape.box_lo.x) * px_per_cm).epsilon(1e-6));
		CHECK(rect[3] == doctest::Approx(shape.box_hi.y * px_per_cm).epsilon(1e-6));
		// (its frame's origin, under its rectangle's middle at its foot, is where the shape's is: the path's origin there)
		CHECK(rect[0] + rect[2] / 2 + shape.datum.x * px_per_cm == doctest::Approx(300.0).epsilon(1e-6));
		CHECK(rect[1] + rect[3] - shape.datum.y * px_per_cm == doctest::Approx(600.0).epsilon(1e-6));
		const float *form = &scene.table[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + FORM) * 4], *refract = &scene.table[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + REFRACT) * 4];
		CHECK(form[0] == 0.0f);
		CHECK(form[1] == doctest::Approx(1.0 / px_per_cm).epsilon(1e-6)); // the room's scale
		CHECK(refract[0] == doctest::Approx(100.0 * WALL).epsilon(1e-6)); // its wall, cm
		CHECK(refract[1] == (section.from > 0.0 ? 2.0f : 0.0f)); // its layer
		CHECK(refract[3] == 1.0f);
		// the head: made from a path, what lies in it given, upright
		const double *head = &scene.shapes_exact[static_cast<size_t>(b) * SHAPE_BLOCK * 4];
		CHECK(head[1] == 2.0);
		CHECK(head[2] == 1.0);
		CHECK(head[3] == 0.0);
		CHECK(head[14] == 1.0);
		// its shape: its patches, each with its piece; then its pieces
		const size_t at = static_cast<size_t>(head[0]) * 4;
		REQUIRE(head[0] > 0.0);
		REQUIRE(scene.shapes_exact.size() >= at + 4 + shape.patches.size() * 24 + OUTLINE_BANDS + 8 + shape.pieces.size() * PIECE_VECS * 4 + section.slugs.size() * 4);
		CHECK(scene.shapes_exact[at] == static_cast<double>(shape.patches.size()));
		CHECK(scene.shapes_exact[at + 1] > 1.0e29); // no reach about an axis
		CHECK(scene.shapes_exact[at + 2] == 0.0); // no outline: its top under its foot says it is made from a path
		CHECK(scene.shapes_exact[at + 3] == -1.0);
		for (size_t k = 0; k < shape.patches.size(); ++k) {
			CHECK(scene.shapes_exact[at + 4 + k * 24 + 23] == static_cast<double>(shape.patches[k].piece + 1));
		}
		const size_t pieces = at + 4 + shape.patches.size() * 24 + OUTLINE_BANDS;
		CHECK(scene.shapes_exact[pieces] == static_cast<double>(shape.pieces.size()));
		CHECK(scene.shapes_exact[pieces + 1] == shape.bore);
		CHECK(scene.shapes_exact[pieces + 2] == shape.outer);
		CHECK(scene.shapes_exact[pieces + 3] == shape.from);
		CHECK(scene.shapes_exact[pieces + 5] == static_cast<double>(section.slugs.size())); // its second: its reach, its slugs, its box's middle
		CHECK(scene.shapes_exact[pieces + 6] == doctest::Approx(0.5 * shape.box_hi.y));
		for (size_t j = 0; j < section.slugs.size(); ++j) {
			const double *slug = &scene.shapes_exact[pieces + 8 + shape.pieces.size() * PIECE_VECS * 4 + j * 4];
			CHECK(slug[0] == section.slugs[j].first);
			CHECK(slug[1] == (section.slugs[j].second ? 1.0 : 0.0));
		}
		for (size_t k = 0; k < shape.pieces.size(); ++k) {
			const double *piece = &scene.shapes_exact[pieces + 8 + k * PIECE_VECS * 4];
			const trace::Piece &is = shape.pieces[k];
			CHECK(piece[0] == is.r[0][0]);
			CHECK(piece[3] == is.o.x);
			CHECK(piece[5] == is.r[1][1]);
			CHECK(piece[11] == is.o.z);
			CHECK(piece[15] == is.radius);
			CHECK(piece[16] == is.from);
			CHECK(piece[17] == is.length);
			CHECK(piece[18] == is.major);
			CHECK(piece[19] == is.sweep);
		}
	}
	// written and read back, it is the scene it was
	const std::string written = scene_file::write(scene);
	lab::OpticsScene back;
	REQUIRE(scene_file::read(written, back));
	REQUIRE(back.sections.size() == 2);
	CHECK(back.sections[1].path == scene.sections[1].path);
	CHECK(back.sections[1].slugs == scene.sections[1].slugs);
	CHECK(scene_file::write(back) == written);
	// a path glass cannot make is not drawn; a body with no tube is as it was
	lab::OpticsTube folded = tube;
	folded.path = chem::bent_path(corners, 0.0);
	lab::OpticsBody none = whole;
	none.tubing = &folded;
	lab::OpticsScene empty;
	lab::optics_compose(empty, room, { none });
	CHECK(static_cast<int>(empty.table[0]) == 0);
	CHECK(empty.sections.empty());
}

TEST_CASE("bent scene: the truth's ray through a tube of the scene is the ray through its shape: an upright tube half water, half air, seen across at places off its axis; where it lands on the wall, what it passes, its path in the water (Stage 96)") {
	using namespace lab::optics_layout;
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	const double px_per_cm = room.wall_px / 20.0;
	lab::OpticsTube tube;
	tube.path = chem::straight_path(chem::Point3{ 0, 0, 0 }, chem::Point3{ 0, 0, 0.12 });
	tube.bore = 0.012; // (a wide one: a dozen pixels across its bore at the room's scale)
	tube.wall = 0.0015;
	tube.slugs = { { 0.06, true }, { 0.12, false } };
	const ItemView glass = glass_of_tube(true);
	lab::OpticsBody body;
	body.item = &glass;
	body.x = 500.0f;
	body.y = 700.0f;
	body.tubing = &tube;
	lab::OpticsScene scene;
	lab::optics_compose(scene, room, { body });
	REQUIRE(scene.sections.size() == 1);
	trace::Shape shape;
	REQUIRE(trace::tube(tube.path, tube.bore, tube.wall, shape));
	trace::Inside inside;
	inside.tube = &shape;
	inside.slug_count = 2;
	const double nm = 550.0;
	const size_t set = static_cast<size_t>(scene.table[static_cast<size_t>(HEADER_VECS + SET) * 4]), at_nm = static_cast<size_t>(nm - 380.0);
	const double n_water = scene.rows[(set * ROWS_PER_SET + LIQUID_INDEX_ROW) * ROW + at_nm], n_glass = scene.rows[(set * ROWS_PER_SET + WALL_INDEX_ROW) * ROW + at_nm];
	CHECK(n_water == doctest::Approx(1.333).epsilon(0.01));
	CHECK(n_glass > 1.4);
	inside.slugs[0] = trace::Slug{ scene.sections[0].slugs[0].first, true, n_water, 0.0, 0.0 };
	inside.slugs[1] = trace::Slug{ scene.sections[0].slugs[1].first, false, 1.0, 0.0, 0.0 };
	const std::array<double, trace::MAX_MEDIA> index{ 1.0, n_glass, n_water, 1.0 };
	int bent = 0;
	for (const double high : { 3.0, 9.0 }) { // cm up the tube: in its water, in its air
		for (const double off : { -0.55, -0.3, 0.0, 0.2, 0.5, 0.7 }) { // cm from its axis (its bore's radius 0.6, its glass's 0.75)
			CAPTURE(high);
			CAPTURE(off);
			const double x = 500.0 + off * px_per_cm, y = 700.0 - high * px_per_cm;
			const lab::OpticsRay ray = lab::optics_exact_ray(scene, x, y, nm);
			const trace::Landing l = trace::trace(shape, Vec3{ shape.datum.x + off, shape.datum.y + high, -50.0 }, Vec3{ 0, 0, 1 }, room.wall_px / px_per_cm, index, &inside);
			// (to a millionth: a body's rectangle and its scale are the scene's, in single precision)
			REQUIRE(l.meetings >= 3); // (four surfaces; in the glass alone beside the air, turned back at the bore: three)
			REQUIRE(ray.bent == 1);
			++bent;
			CHECK(ray.body[0] == 0);
			CHECK(ray.pass[0] == doctest::Approx(l.pass).epsilon(3e-6)); // (Stage 128: a few millionths)
			CHECK(ray.chord[0] == doctest::Approx(l.chord[trace::CORE]).epsilon(2e-6)); // its path in the water: none in its air
			CHECK((high > 6.0) == (ray.chord[0] == 0.0));
			if (l.lands) {
				CHECK(ray.lands);
				CHECK(ray.x == doctest::Approx(500.0 + (l.x - shape.datum.x) * px_per_cm).epsilon(2e-5)); // (a ray bent far: a thousandth of a pixel in 250)
				CHECK(ray.y == doctest::Approx(700.0 - (l.y - shape.datum.y) * px_per_cm).epsilon(2e-6));
			}
		}
	}
	CHECK(bent == 12);
	// beside it, the ray goes straight to the wall
	const lab::OpticsRay past = lab::optics_exact_ray(scene, 500.0 + 1.0 * px_per_cm, 700.0 - 3.0 * px_per_cm, nm);
	CHECK(past.bent == 0);
	CHECK(past.x == doctest::Approx(500.0 + px_per_cm).epsilon(1e-12));
}

TEST_CASE("bent scene: a tube's tags: its shape tag is its path's (never its slugs': two paths with one box have two), its content tag its slugs'; where a front moves, the rows that stand again are those of the stretch it moved along, its glass about them (Stage 96)") {
	using namespace lab::optics_layout;
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	const double px_per_cm = room.wall_px / 20.0;
	// an arch: up 20 cm, across 25, down 17; the path's origin at (300, 600)
	const chem::Point3 corners[4] = { { 0, 0, 0 }, { 0, 0, 0.20 }, { 0.25, 0, 0.20 }, { 0.25, 0, 0.03 } };
	const chem::Point3 other[4] = { { 0, 0, 0.03 }, { 0, 0, 0.20 }, { 0.25, 0, 0.20 }, { 0.25, 0, 0 } }; // (its mirror: the same box)
	lab::OpticsTube tube;
	tube.path = chem::bent_path(corners, 0.03);
	tube.bore = BORE;
	tube.wall = WALL;
	const ItemView glass = glass_of_tube(true);
	lab::OpticsBody body;
	body.item = &glass;
	body.x = 300.0f;
	body.y = 600.0f;
	body.tubing = &tube;
	const auto head = [&](const lab::OpticsScene &scene) { return &scene.shapes_exact[0]; };
	lab::OpticsScene scene;
	const auto front_at = [&](double metres) {
		tube.slugs = { { metres, true }, { tube.path.length(), false } };
		lab::optics_compose(scene, room, { body });
		REQUIRE(scene.sections.size() == 1);
	};
	front_at(0.05);
	const double shape = head(scene)[28], content = head(scene)[30];
	CHECK(shape > 0.0);
	CHECK(content > 0.0);
	// the same again: nothing changed, no rows
	front_at(0.05);
	CHECK(head(scene)[28] == shape);
	CHECK(head(scene)[30] == content);
	CHECK(head(scene)[31] == -1.0); // (as the first compose left it: new to the scene)
	// the front up its first leg from 5 cm to 8: the shape as it was, the content another, the rows of that stretch
	front_at(0.08);
	CHECK(head(scene)[28] == shape);
	CHECK(head(scene)[30] != content);
	CHECK(head(scene)[31] == content); // (as the scene before had it)
	const double outer = 100.0 * (0.5 * BORE + WALL);
	CHECK(head(scene)[32] == doctest::Approx(600.0 - (8.0 + outer) * px_per_cm).epsilon(1e-3)); // from the row of 8 cm up, its glass over it
	CHECK(head(scene)[33] == doctest::Approx(600.0 - (5.0 - outer) * px_per_cm).epsilon(1e-3)); // to the row of 5 cm up
	// along the level run (20 cm up) from 30 cm along the path to 35: the run's own rows, no others
	front_at(0.30);
	front_at(0.35);
	CHECK(head(scene)[32] == doctest::Approx(600.0 - (20.0 + outer) * px_per_cm).epsilon(1e-3));
	CHECK(head(scene)[33] == doctest::Approx(600.0 - (20.0 - outer) * px_per_cm).epsilon(1e-3));
	// a slug more: everywhere
	tube.slugs = { { 0.10, true }, { 0.20, false }, { tube.path.length(), true } };
	lab::optics_compose(scene, room, { body });
	CHECK(head(scene)[28] == shape);
	CHECK(head(scene)[32] < -1.0e29);
	CHECK(head(scene)[33] > 1.0e29);
	// another path in the same box: another shape
	lab::OpticsTube mirrored = tube;
	mirrored.path = chem::bent_path(other, 0.03);
	lab::OpticsBody second = body;
	second.tubing = &mirrored;
	lab::OpticsScene two;
	lab::optics_compose(two, room, { second });
	REQUIRE(two.sections.size() == 1);
	const float *rect_a = &scene.table[static_cast<size_t>(HEADER_VECS + RECT) * 4], *rect_b = &two.table[static_cast<size_t>(HEADER_VECS + RECT) * 4];
	CHECK(rect_a[2] == rect_b[2]);
	CHECK(rect_a[3] == rect_b[3]);
	CHECK(head(two)[28] != shape);
}

TEST_CASE("bent scene: a tube goes round a beaker without making it its own: a complex only where its glass is over the beaker's rectangle; the tracing passes' rectangles its footprints', the grid's squares those its footprints reach (Stage 96, on Stage 114's complexes)") {
	using namespace lab::optics_layout;
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	const double px_per_cm = room.wall_px / 20.0;
	const chem::Point3 corners[4] = { { 0, 0, 0 }, { 0, 0, 0.20 }, { 0.25, 0, 0.20 }, { 0.25, 0, 0.03 } };
	lab::OpticsTube tube;
	tube.path = chem::bent_path(corners, 0.03);
	tube.bore = BORE;
	tube.wall = WALL;
	const ItemView glass = glass_of_tube(true);
	lab::OpticsBody arch;
	arch.item = &glass;
	arch.x = 300.0f; // its first leg's foot; its other leg 355 px to the right, its top run 284 px up
	arch.y = 700.0f;
	arch.tubing = &tube;
	// a 250 mL beaker of water at the room's scale
	const lab::glass::Vessel *made = lab::glass::find("beaker", 250);
	REQUIRE(made != nullptr);
	ItemView beaker;
	beaker.id = "beaker";
	beaker.kind = "vessel";
	beaker.glassware = "beaker";
	beaker.nominal_ml = 250;
	beaker.volume_ml = made->capacity();
	beaker.celsius = 20.0;
	beaker.liquid_ml = beaker.condensed_ml = 100.0;
	beaker.wall_mm = 10.0 * made->wall;
	beaker.floor_mm = 10.0 * made->floor;
	{
		SubstanceView water, wall;
		water.species = "water";
		water.phase = 'l';
		water.mol = 100.0 / 18.015;
		water.g = water.ml = 100.0;
		wall.species = "glass";
		wall.phase = 's';
		wall.mol = 0.8;
		wall.g = 50.0;
		wall.wall = true;
		beaker.contents = { water, wall };
	}
	const float bw = static_cast<float>(2.0 * made->widest() * px_per_cm), bh = static_cast<float>(made->height * px_per_cm);
	const auto standing_at = [&](float middle) { return lab::OpticsBody{ &beaker, middle - bw / 2, 700.0f - bh, bw, bh }; };
	const auto within = [](const lab::OpticsScene &scene, int b) { return scene.shapes_exact[static_cast<size_t>(b) * SHAPE_BLOCK * 4 + WITHIN_LIE]; };
	// under the middle of the arch: inside the tube's box, nowhere near its glass
	lab::OpticsScene apart;
	lab::optics_compose(apart, room, { arch, standing_at(300.0f + 177.0f) });
	REQUIRE(static_cast<int>(apart.table[0]) == 2);
	CHECK(within(apart, 0) == 0.0); // each alone
	CHECK(within(apart, 1) == 0.0);
	// at the arch's first leg: its glass over the beaker's rectangle, one complex of the two
	lab::OpticsScene together;
	lab::optics_compose(together, room, { arch, standing_at(300.0f) });
	REQUIRE(static_cast<int>(together.table[0]) == 2);
	CHECK(within(together, 0) != 0.0);
	CHECK(within(together, 1) != 0.0);
	// the passes' rectangles: the beaker's one, and one a footprint of the tube; theirs far less than the tube's box
	const int tube_body = static_cast<int>(apart.sections.at(0).body);
	const float *box = &apart.table[static_cast<size_t>(HEADER_VECS + tube_body * BODY_VECS + RECT) * 4];
	trace::Shape shape;
	REQUIRE(trace::tube(tube.path, BORE, WALL, shape));
	int of_tube = 0, of_beaker = 0;
	double area = 0.0;
	for (size_t k = 0; k < apart.rectangle_bodies.size(); ++k) {
		const float *r = &apart.rectangles[k * 4];
		if (apart.rectangle_bodies[k] == tube_body) {
			++of_tube;
			area += static_cast<double>(r[2] - r[0]) * (r[3] - r[1]);
			CHECK(r[0] >= box[0] - 5.0f); // within its box (a chord's sag and the passes' two pixels about it)
			CHECK(r[2] <= box[0] + box[2] + 5.0f);
		} else {
			++of_beaker;
		}
	}
	CHECK(of_beaker == 1);
	CHECK(of_tube == static_cast<int>(trace::tube_footprints(shape, 1.0).size()));
	CHECK(area < 0.2 * static_cast<double>(box[2]) * box[3]);
	// the grid: a square under the middle of the arch does not list the tube; one on its first leg does
	const auto listed = [&](const lab::OpticsScene &scene, double x, double y, int body) {
		const double side = scene.table[5 * 4 + 2], ox = scene.table[5 * 4], oy = scene.table[5 * 4 + 1];
		const int c = static_cast<int>(std::floor((x - ox) / side)), r = static_cast<int>(std::floor((y - oy) / side));
		const float *cell = &scene.table[static_cast<size_t>(GRID_BASE + GRID_VECS * (r * GRID_COLS + c)) * 4];
		for (int k = 0; k < static_cast<int>(cell[0]); ++k) {
			if (static_cast<int>(cell[1 + k]) == body) {
				return true;
			}
		}
		return false;
	};
	CHECK_FALSE(listed(apart, 300.0 + 177.0, 600.0, tube_body));
	CHECK(listed(apart, 300.0, 600.0, tube_body));
	CHECK(listed(apart, 300.0 + 177.0, 700.0 - 20.0 * px_per_cm, tube_body)); // on its top run
	CHECK(listed(apart, 300.0 + 177.0, 650.0, 1 - tube_body)); // (the beaker in its own squares)
}

namespace {

// a scene of one tube, its path's origin at (400, 800), on a ruled wall
lab::OpticsScene tube_scene(const lab::OpticsTube &tube, const ItemView &glass) {
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	for (int c = 0; c < 12; ++c) {
		room.shapes.push_back(lab::OpticsShape{ 40.0f + 60.0f * static_cast<float>(c), 0.0f, 1.0f, 1000.0f, 0.55 });
		room.shapes.push_back(lab::OpticsShape{ 0.0f, 30.0f + 60.0f * static_cast<float>(c), 1000.0f, 1.0f, 0.55 });
	}
	lab::OpticsBody body;
	body.item = &glass;
	body.x = 400.0f;
	body.y = 800.0f;
	body.tubing = &tube;
	lab::OpticsScene scene;
	lab::optics_compose(scene, room, { body });
	return scene;
}

// O9 over a tube's own rectangle (its box, two pixels about it)
std::string rays_held(const lab::OpticsScene &scene, int step) {
	using namespace lab::optics_layout;
	const float *rect = &scene.table[static_cast<size_t>(HEADER_VECS + RECT) * 4];
	return lab::check_O9(scene, static_cast<int>(rect[0]) - 2, static_cast<int>(rect[1]) - 2, static_cast<int>(rect[0] + rect[2]) + 3, static_cast<int>(rect[1] + rect[3]) + 3, step);
}

} // namespace

TEST_CASE("invariant O9: the pass's rays through a tube are the truth's: a straight tube half water, a quarter turn in the screen's plane, an S in depth, an arch with water, air and a drop (Stage 96)") {
	const ItemView glass = glass_of_tube(true);
	lab::OpticsTube tube;
	tube.bore = 0.008; // (a bore of 8 mm: a dozen pixels across at the room's scale)
	tube.wall = 0.0012;
	SUBCASE("a straight tube, water under air") {
		tube.path = chem::straight_path(chem::Point3{ 0, 0, 0 }, chem::Point3{ 0, 0, 0.10 });
		tube.slugs = { { 0.045, true }, { 0.10, false } };
		const lab::OpticsScene scene = tube_scene(tube, glass);
		REQUIRE(scene.sections.size() == 1);
		const std::string held = rays_held(scene, 1);
		CHECK_MESSAGE(held == "", held);
	}
	SUBCASE("a quarter turn in the screen's plane, full of water") {
		const chem::Point3 corners[3] = { { 0, 0, 0 }, { 0, 0, 0.08 }, { 0.08, 0, 0.08 } };
		tube.path = chem::bent_path(corners, 0.025);
		const lab::OpticsScene scene = tube_scene(tube, glass);
		REQUIRE(scene.sections.size() == 1);
		const std::string held = rays_held(scene, 2);
		CHECK_MESSAGE(held == "", held);
	}
	SUBCASE("an S in depth") {
		const chem::Point3 corners[5] = { { 0, 0, 0 }, { 0, 0, 0.04 }, { 0.04, -0.03, 0.06 }, { 0.08, 0.02, 0.08 }, { 0.08, 0.02, 0.12 } };
		tube.path = chem::bent_path(corners, 0.015);
		const lab::OpticsScene scene = tube_scene(tube, glass);
		REQUIRE(scene.sections.size() == 1);
		const std::string held = rays_held(scene, 2);
		CHECK_MESSAGE(held == "", held);
	}
	SUBCASE("an arch: water up one leg and round the first turn, air, a drop at the far end") {
		const chem::Point3 corners[4] = { { 0, 0, 0 }, { 0, 0, 0.10 }, { 0.09, 0, 0.10 }, { 0.09, 0, 0.02 } };
		tube.path = chem::bent_path(corners, 0.025);
		tube.slugs = { { 0.45 * tube.path.length(), true }, { 0.85 * tube.path.length(), false }, { tube.path.length(), true } };
		const lab::OpticsScene scene = tube_scene(tube, glass);
		REQUIRE(scene.sections.size() == 1);
		REQUIRE(scene.sections[0].slugs.size() == 3);
		const std::string held = rays_held(scene, 2);
		CHECK_MESSAGE(held == "", held);
		// the check is of the tube: a ray at the middle of its first leg is bent by it, in water there; and it fires
		// where the pass is given another tube than the truth's (its first slug taken for air; an arc's sweep lost)
		using namespace lab::optics_layout;
		const double px_per_cm = 284.0 / 20.0;
		const lab::OpticsRay in_water = lab::optics_ray(scene, 400.0 + 0.1 * px_per_cm, 800.0 - 3.0 * px_per_cm, 550.0);
		CHECK(in_water.bent == 1);
		CHECK(in_water.chord[0] > 0.5);
		const lab::OpticsRay in_air = lab::optics_ray(scene, 400.0 + 4.5 * px_per_cm, 800.0 - 10.0 * px_per_cm, 550.0); // on its top run, past the water
		CHECK(in_air.bent == 1);
		CHECK(in_air.chord[0] == 0.0);
		trace::Shape shape;
		REQUIRE(trace::tube(tube.path, tube.bore, tube.wall, shape));
		const size_t at = static_cast<size_t>(scene.shapes_exact[0]) * 4, table = at + 4 + shape.patches.size() * 24 + OUTLINE_BANDS;
		const size_t first_slug = table + 8 + shape.pieces.size() * PIECE_VECS * 4;
		REQUIRE(scene.shapes_exact[first_slug + 1] == 1.0);
		lab::OpticsScene dry = scene;
		dry.shapes_exact[first_slug + 1] = 0.0;
		dry.shapes[first_slug + 1] = 0.0f;
		CHECK(rays_held(dry, 2) != "");
		lab::OpticsScene round = scene; // (its first arc's sweep lost: the whole torus)
		const size_t arc = table + 8 + 2 * PIECE_VECS * 4; // (a cap, a run, then the arc)
		REQUIRE(round.shapes_exact[arc + 19] > 1.0);
		round.shapes_exact[arc + 19] = 0.0;
		round.shapes[arc + 19] = 0.0f;
		CHECK(rays_held(round, 2) != "");
	}
}

TEST_CASE("invariant O9: the pass's rays through a tube's section standing in a beaker of water are the truth's: one complex, the tube inside the beaker's water, its own water and air in it (Stage 96)") {
	using namespace lab::optics_layout;
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	for (int c = 0; c < 12; ++c) {
		room.shapes.push_back(lab::OpticsShape{ 40.0f + 60.0f * static_cast<float>(c), 0.0f, 1.0f, 1000.0f, 0.55 });
		room.shapes.push_back(lab::OpticsShape{ 0.0f, 30.0f + 60.0f * static_cast<float>(c), 1000.0f, 1.0f, 0.55 });
	}
	const double px_per_cm = room.wall_px / 20.0;
	const lab::glass::Vessel *made = lab::glass::find("beaker", 250);
	REQUIRE(made != nullptr);
	ItemView beaker;
	beaker.id = "beaker";
	beaker.kind = "vessel";
	beaker.glassware = "beaker";
	beaker.nominal_ml = 250;
	beaker.volume_ml = made->capacity();
	beaker.celsius = 20.0;
	beaker.liquid_ml = beaker.condensed_ml = 120.0;
	beaker.wall_mm = 10.0 * made->wall;
	beaker.floor_mm = 10.0 * made->floor;
	{
		SubstanceView water, wall;
		water.species = "water";
		water.phase = 'l';
		water.mol = 120.0 / 18.015;
		water.g = water.ml = 120.0;
		wall.species = "glass";
		wall.phase = 's';
		wall.mol = 0.8;
		wall.g = 50.0;
		wall.wall = true;
		beaker.contents = { water, wall };
	}
	const float bw = static_cast<float>(2.0 * made->widest() * px_per_cm), bh = static_cast<float>(made->height * px_per_cm);
	lab::OpticsBody outer{ &beaker, 400.0f, 700.0f - bh, bw, bh };
	// a tube of 8 mm bore upright in it, a centimetre off its axis, its foot a centimetre over the inside floor: the
	// stretch of it under the rim
	const ItemView glass = glass_of_tube(true);
	lab::OpticsTube tube;
	tube.path = chem::straight_path(chem::Point3{ 0, 0, 0 }, chem::Point3{ 0, 0, 0.15 });
	tube.bore = 0.008;
	tube.wall = 0.0012;
	tube.slugs = { { 0.03, true }, { 0.15, false } }; // 3 cm of water drawn up it, air over that
	lab::OpticsBody inner;
	inner.item = &glass;
	inner.x = 400.0f + bw / 2 + static_cast<float>(1.0 * px_per_cm);
	inner.y = 700.0f - static_cast<float>((made->floor + 1.0) * px_per_cm);
	inner.tubing = &tube;
	inner.tubing_to = (made->height - made->floor - 1.0 - 0.5) / 100.0; // to half a centimetre under the rim
	inner.within = 0;
	lab::OpticsScene scene;
	lab::optics_compose(scene, room, { outer, inner });
	REQUIRE(static_cast<int>(scene.table[0]) == 2);
	REQUIRE(scene.sections.size() == 1);
	CHECK(scene.groups);
	const int tube_body = scene.sections[0].body, beaker_body = 1 - tube_body;
	CHECK(scene.shapes_exact[static_cast<size_t>(tube_body) * SHAPE_BLOCK * 4 + WITHIN_LIE] > 1024.0); // a member, a level deep
	const float *rect = &scene.table[static_cast<size_t>(HEADER_VECS + beaker_body * BODY_VECS + RECT) * 4];
	const std::string held = lab::check_O9(scene, static_cast<int>(rect[0]) - 2, static_cast<int>(rect[1]) - 2, static_cast<int>(rect[0] + rect[2]) + 3, static_cast<int>(rect[1] + rect[3]) + 3, 2);
	CHECK_MESSAGE(held == "", held);
	// through the tube under the beaker's water line: both bodies bend it, the beaker met first
	const lab::OpticsRay through = lab::optics_ray(scene, inner.x + 0.1 * px_per_cm, 700.0 - (made->floor + 2.0) * px_per_cm, 550.0);
	CHECK(through.bent == 2);
	CHECK(through.body[0] == beaker_body);
	CHECK(through.body[1] == tube_body);
	CHECK(through.chord[1] > 0.5); // the tube's own water
	// it fires where the pass takes the tube's water for air
	trace::Shape shape;
	REQUIRE(trace::tube(tube.path, tube.bore, tube.wall, shape, nullptr, 0.0, inner.tubing_to));
	const size_t at = static_cast<size_t>(scene.shapes_exact[static_cast<size_t>(tube_body) * SHAPE_BLOCK * 4]) * 4;
	const size_t first_slug = at + 4 + shape.patches.size() * 24 + OUTLINE_BANDS + 8 + shape.pieces.size() * PIECE_VECS * 4;
	REQUIRE(scene.shapes_exact[first_slug + 1] == 1.0);
	lab::OpticsScene dry = scene;
	dry.shapes_exact[first_slug + 1] = 0.0;
	dry.shapes[first_slug + 1] = 0.0f;
	CHECK(lab::check_O9(dry, static_cast<int>(rect[0]) - 2, static_cast<int>(rect[1]) - 2, static_cast<int>(rect[0] + rect[2]) + 3, static_cast<int>(rect[1] + rect[3]) + 3, 2) != "");
}

namespace {

double eye_apart(const double a[3], const double b[3]) {
	const auto seen = [](const double c[3]) {
		return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2],
				0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	return lab::eye_difference(seen(a), seen(b));
}

} // namespace

TEST_CASE("bent scene: a tube is over the pixels its glass is over and no others; a settled pixel of a tube is what the truth's rays bring, in double and in single precision (O16) (Stage 96)") {
	using namespace lab::optics_layout;
	const ItemView glass = glass_of_tube(true);
	lab::OpticsTube tube;
	tube.bore = 0.008;
	tube.wall = 0.0012;
	const chem::Point3 corners[4] = { { 0, 0, 0 }, { 0, 0, 0.08 }, { 0.07, 0, 0.08 }, { 0.07, 0, 0.02 } };
	tube.path = chem::bent_path(corners, 0.02);
	tube.slugs = { { 0.45 * tube.path.length(), true }, { tube.path.length(), false } };
	const lab::OpticsScene scene = tube_scene(tube, glass);
	REQUIRE(scene.sections.size() == 1);
	const float *rect = &scene.table[static_cast<size_t>(HEADER_VECS + RECT) * 4];
	trace::Shape shape;
	REQUIRE(trace::tube(tube.path, tube.bore, tube.wall, shape));
	const double px_per_cm = 284.0 / 20.0, axis = rect[0] + 0.5 * rect[2], foot = rect[1] + rect[3];
	// the cover: over its glass (more than a pixel within it) the pixel is its; more than two pixels beyond it, not
	int over = 0, off = 0;
	for (int y = static_cast<int>(rect[1]) - 3; y < static_cast<int>(rect[1] + rect[3]) + 3; ++y) {
		for (int x = static_cast<int>(rect[0]) - 3; x < static_cast<int>(rect[0] + rect[2]) + 3; ++x) {
			const double cx = (x + 0.5 - axis) / px_per_cm, cy = (foot - (y + 0.5)) / px_per_cm;
			const double cover = lab::optics_cover(scene, x, y);
			if (trace::tube_over(shape, cx, cy, -1.5 / px_per_cm)) {
				CHECK_MESSAGE(cover > 0.0, "(" << x << ", " << y << ") is over its glass");
				++over;
			} else if (!trace::tube_over(shape, cx, cy, 2.5 / px_per_cm)) {
				CHECK_MESSAGE(cover == 0.0, "(" << x << ", " << y << ") is beyond it");
				++off;
			}
		}
	}
	CHECK(over > 500);
	CHECK(off > 3 * over); // (most of its box is not it)
	// settled: the pass's frames, in double and in single precision, and the truth's own rays, 8 by 8 a pixel
	const int x0 = static_cast<int>(rect[0]) - 2, y0 = static_cast<int>(rect[1]) - 2, step = 2;
	const int w = (static_cast<int>(rect[2]) + 5) / step, h = (static_cast<int>(rect[3]) + 5) / step;
	lab::OpticsFrames exact(x0, y0, w, h, 16.0, step), single(x0, y0, w, h, 16.0, step, true);
	int frames = 0;
	for (; frames < 600 && (frames < 8 || exact.asked() > 0.0 || single.asked() > 0.0); ++frames) {
		exact.frame(scene);
		single.frame(scene);
	}
	double stats[4] = {};
	const std::string held = lab::check_O16(exact, single, scene, x0, y0, x0 + w * step, y0 + h * step, step, stats);
	CHECK_MESSAGE(held == "", held);
	MESSAGE(stats[0] << " pixels of the tube, " << stats[1] << " visibly apart in single precision after " << frames << " frames, the worst " << stats[2]);
	double worst = 0.0, sum = 0.0;
	int compared = 0, visible = 0;
	for (int row = 0; row < h; row += 2) {
		for (int col = 0; col < w; col += 2) {
			const int x = x0 + col * step, y = y0 + row * step;
			if (lab::optics_cover(scene, x, y) <= 0.0) {
				continue;
			}
			double shown[3], truth[3];
			exact.colour(scene, x, y, shown);
			lab::optics_area_truth(scene, x, y, 8, truth);
			const double e = eye_apart(shown, truth);
			visible += e > lab::EYE_VISIBLE ? 1 : 0;
			worst = std::max(worst, e);
			sum += e;
			++compared;
		}
	}
	MESSAGE(compared << " pixels of a tube against 64 rays each: " << visible << " visibly off, the worst " << worst << ", the mean " << sum / std::max(compared, 1));
	CHECK(compared > 100);
	CHECK(visible * 20 <= compared); // (its edges' grazing rays: one in twenty at most)
	CHECK(sum / std::max(compared, 1) < 2.0);
}

// ctest: threads 4
TEST_CASE("bent scene: the tubes' scene: a siphon as the user ruled tubing with a layer of its own: the vessel's tube of each beaker's complex, a bridge a member of every layer it goes through and met by a ray once, the rest alone in the tubing layer; the pass's rays the truth's over each (O9) (Stage 96)") {
	using namespace lab::optics_layout;
	lab::BentDemo demo;
	const lab::OpticsScene &scene = demo.optics();
	// the two beakers, the siphon's two tubes and its rest, each bridge thrice (layers 0, 1 and 2), the arch, the S
	REQUIRE(static_cast<int>(scene.table[0]) == 13);
	REQUIRE(scene.sections.size() == 11);
	const int higher = lab::optics_body(scene, "higher"), lower = lab::optics_body(scene, "lower");
	REQUIRE(higher >= 0);
	REQUIRE(lower >= 0);
	const auto lie = [&](int b, int k) { return scene.shapes_exact[static_cast<size_t>(b) * SHAPE_BLOCK * 4 + static_cast<size_t>(k)]; };
	const auto layer = [&](int b) { return static_cast<int>(scene.table[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + REFRACT) * 4 + 1]); };
	const auto first_of = [&](int b) { return lie(b, WITHIN_LIE) > 0.5 ? static_cast<int>(lie(b, WITHIN_LIE) - 1.0 + 0.5) % 1024 : b; };
	const lab::OpticsBody &given_first = demo.bodies()[2], &given_bridge = demo.bodies()[3], &given_rest = demo.bodies()[4];
	// the siphon's sections by where along the path they begin
	std::vector<const lab::OpticsSection *> tubes, bridges_a, bridges_b;
	const lab::OpticsSection *rest = nullptr;
	for (const lab::OpticsSection &section : scene.sections) {
		if (!(section.path == given_first.tubing->path)) {
			continue;
		}
		if (section.from == doctest::Approx(given_bridge.tubing_from)) {
			bridges_a.push_back(&section);
		} else if (section.from == doctest::Approx(given_rest.tubing_from)) {
			rest = &section;
		} else if (section.from == 0.0 || section.to == doctest::Approx(given_first.tubing->path.length())) {
			tubes.push_back(&section);
		} else {
			bridges_b.push_back(&section);
		}
	}
	REQUIRE(tubes.size() == 2);
	REQUIRE(rest != nullptr);
	REQUIRE(bridges_a.size() == 3);
	REQUIRE(bridges_b.size() == 3);
	// each vessel's tube: of its beaker's complex, a level deep, in the placed layer
	for (const lab::OpticsSection *tube : tubes) {
		const int beaker = tube->from == 0.0 ? higher : lower;
		CHECK(lie(tube->body, WITHIN_LIE) > 1024.0);
		CHECK(first_of(tube->body) == first_of(beaker));
		CHECK(layer(tube->body) == 0);
		CHECK(lie(tube->body, 20) == 0.0); // no bridge
	}
	// the rest: of the tubing layer alone
	CHECK(layer(rest->body) == 2);
	CHECK(lie(rest->body, 20) == 0.0);
	// a bridge: one vessel in layers 0, 1 and 2, at one place in the room; with its beaker's complex in the placed
	// layer and with the rest in the tubing layer; listed on the screen once (its nearest copy)
	for (const std::vector<const lab::OpticsSection *> *bridge : { &bridges_a, &bridges_b }) {
		int in_layers = 0, listed = 0;
		const double span = lie((*bridge)[0]->body, 20);
		CHECK(span >= 1.0);
		const double gap = scene.table[3 * 4];
		const double z = -layer((*bridge)[0]->body) * gap + lie((*bridge)[0]->body, DEPTH_LIE);
		for (const lab::OpticsSection *copy : *bridge) {
			const int b = copy->body;
			in_layers |= 1 << layer(b);
			CHECK(lie(b, 20) == span); // the same vessel
			CHECK(-layer(b) * gap + lie(b, DEPTH_LIE) == doctest::Approx(z).epsilon(1e-9)); // at the same place in the room
			if (layer(b) == 0) {
				CHECK(first_of(b) == first_of(bridge == &bridges_a ? higher : lower)); // with its beaker and its tube
			} else if (layer(b) == 2) {
				CHECK(first_of(b) == first_of(rest->body)); // with the rest
			}
			for (const int body : scene.rectangle_bodies) {
				listed += body == b ? 1 : 0;
			}
			if (layer(b) != 2) {
				bool on_grid = false;
				for (int cell = 0; cell < GRID_COLS * GRID_ROWS; ++cell) {
					const float *at = &scene.table[static_cast<size_t>(GRID_BASE + GRID_VECS * cell) * 4];
					for (int k = 0; k < static_cast<int>(at[0]); ++k) {
						on_grid = on_grid || static_cast<int>(at[1 + k]) == b;
					}
				}
				CHECK_FALSE(on_grid); // (an echo: no body of the screen's)
			}
		}
		CHECK(in_layers == 0b111);
		CHECK(listed > 0);
	}
	CHECK(lie(bridges_a[0]->body, 20) != lie(bridges_b[0]->body, 20)); // two bridges, two vessels
	CHECK(scene.groups);
	// the pass's rays the truth's: over each beaker (its tube and its bridge's foot), the rest, the arch and the S
	const auto held_over = [&](int b, int step) {
		const float *rect = &scene.table[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + RECT) * 4];
		return lab::check_O9(scene, static_cast<int>(rect[0]) - 2, static_cast<int>(rect[1]) - 30, static_cast<int>(rect[0] + rect[2]) + 3, static_cast<int>(rect[1] + rect[3]) + 3, step);
	};
	for (const int b : { higher, lower, rest->body }) {
		const std::string held = held_over(b, 5);
		CHECK_MESSAGE(held == "", held);
	}
	for (const lab::OpticsSection &section : scene.sections) {
		if (!(section.path == given_first.tubing->path)) {
			const std::string held = held_over(section.body, 4);
			CHECK_MESSAGE(held == "", held);
		}
	}
	// a ray straight in at the bridge's stub over the higher beaker's rim (where the tube stands a centimetre over it,
	// before it turns toward the eye): it meets the bridge once, in the tubing layer, though the bridge is a member of
	// three layers; the same in the truth
	const double ppc = lab::BentDemo::PX_PER_CM;
	const lab::glass::Vessel *made = lab::glass::find("beaker", 250);
	REQUIRE(made != nullptr);
	const double stub_x = given_first.x + 1.0, stub_y = given_first.y - (made->height - made->floor - 1.0 + 0.3) * ppc; // 0.3 cm over the rim
	const auto bridges_met = [&](const lab::OpticsRay &ray) {
		int n = 0;
		for (int k = 0; k < ray.bent && k < 3; ++k) {
			n += ray.body[k] >= 0 && lie(ray.body[k], 20) == lie(bridges_a[0]->body, 20) ? 1 : 0;
		}
		return n;
	};
	const lab::OpticsRay pass = lab::optics_ray(scene, stub_x, stub_y, 550.0), truth = lab::optics_exact_ray(scene, stub_x, stub_y, 550.0);
	CHECK(bridges_met(pass) == 1);
	CHECK(bridges_met(truth) == 1);
	CHECK(pass.bent == truth.bent);
	CHECK(pass.bent >= 1);
	CHECK(layer(pass.body[0]) == 2); // (met where the ray came to it first: the layer nearest the eye)
	// without the rule (its copies taken for three vessels) the ray would meet it in every layer
	lab::OpticsScene thrice = scene;
	for (const lab::OpticsSection *copy : bridges_a) {
		thrice.shapes_exact[static_cast<size_t>(copy->body) * SHAPE_BLOCK * 4 + 20] = 0.0;
		thrice.shapes[static_cast<size_t>(copy->body) * SHAPE_BLOCK * 4 + 20] = 0.0f;
	}
	const lab::OpticsRay unruled = lab::optics_ray(thrice, stub_x, stub_y, 550.0);
	CHECK(unruled.bent > pass.bent);
}

// Where a bridge meets the rest (a turn seen aslant, the tube going off in depth), the solution is seen along the turn:
// a dark mark at each side of the tube. It is the truth's.
TEST_CASE("bent scene: the tubes' scene: where a bridge meets the rest, a turn seen aslant, the pass's settled pixels are what the truth's own rays bring, the dark of the solution seen along the turn with them (Stage 96)") {
	using namespace lab::optics_layout;
	lab::BentDemo demo;
	const lab::OpticsScene &scene = demo.optics();
	const lab::OpticsBody &given_rest = demo.bodies()[4];
	const lab::OpticsSection *rest = nullptr;
	for (const lab::OpticsSection &section : scene.sections) {
		if (section.path == given_rest.tubing->path && section.from == doctest::Approx(given_rest.tubing_from)) {
			rest = &section;
		}
	}
	REQUIRE(rest != nullptr);
	const float *rest_rect = &scene.table[static_cast<size_t>(HEADER_VECS + rest->body * BODY_VECS + RECT) * 4];
	const int corners[2][2] = { { static_cast<int>(rest_rect[0]) - 8, static_cast<int>(rest_rect[1]) - 6 }, { static_cast<int>(rest_rect[0] + rest_rect[2]) - 40, static_cast<int>(rest_rect[1] + rest_rect[3]) - 28 } };
	for (const int *corner : corners) {
		// (a pixel in thirty-six)
		const int step = 6, w = 8, h = 10;
		lab::OpticsFrames settled(corner[0], corner[1], w, h, 16.0, step);
		int frames = 0;
		for (; frames < 600 && (frames < 8 || settled.asked() > 0.0); ++frames) {
			settled.frame(scene);
		}
		double worst = 0.0, sum = 0.0, darkest[2] = { 1e30, 1e30 };
		int compared = 0, visible = 0;
		for (int row = 0; row < h; ++row) {
			for (int col = 0; col < w; ++col) {
				const int x = corner[0] + col * step, y = corner[1] + row * step;
				if (lab::optics_cover(scene, x, y) <= 0.0) {
					continue;
				}
				double shown[3], by_rays[3];
				settled.colour(scene, x, y, shown);
				darkest[0] = std::min(darkest[0], shown[0] + shown[1] + shown[2]);
				if ((row + col) % 3 != 0) {
					continue; // (the truth's colour of a pixel is a ray for every wavelength of every one of its rays: a third of them)
				}
				lab::optics_area_truth(scene, x, y, 6, by_rays);
				const double e = eye_apart(shown, by_rays);
				visible += e > lab::EYE_VISIBLE ? 1 : 0;
				worst = std::max(worst, e);
				sum += e;
				darkest[1] = std::min(darkest[1], by_rays[0] + by_rays[1] + by_rays[2]);
				++compared;
			}
		}
		MESSAGE(compared << " pixels where a bridge meets the rest, settled in " << frames << " frames, against 36 rays each: " << visible << " visibly off, the worst " << worst << ", the mean " << sum / std::max(compared, 1) << "; the darkest of them all " << darkest[0] / 3.0 << " (the truth's " << darkest[1] / 3.0 << ")");
		CHECK(compared > 10);
		CHECK(visible * 10 <= compared); // (its edges' grazing rays: one in ten at most)
		CHECK(sum / std::max(compared, 1) < 2.0);
		CHECK(darkest[0] / 3.0 < 0.45); // (the dark is there to be compared: the tube elsewhere shows 0.6 of the room's white)
	}
}

namespace {

// a liquid of a tube: a millilitre of water with so much of a coloured species in it
lab::LayerView solution(const char *species, double molar) {
	lab::LayerView layer;
	layer.liquid_ml = 1.0;
	layer.celsius = 20.0;
	SubstanceView water;
	water.species = "water";
	water.phase = 'l';
	water.mol = 1.0 / 18.015;
	water.g = water.ml = 1.0;
	SubstanceView solute;
	solute.species = species;
	solute.phase = 'a';
	solute.mol = molar / 1000.0;
	layer.contents = { water, solute };
	return layer;
}

} // namespace

TEST_CASE("bent scene: each slug of a tube its own liquid's colour: a slug's pixels are those of a tube wholly of its liquid, in the truth and in the pass; with the slugs' liquids changed about they are not; a slug's liquid changed under settled pixels, they come to show the new one (Stage 96)") {
	lab::OpticsTube tube;
	tube.path = chem::straight_path(chem::Point3{ 0, 0, 0 }, chem::Point3{ 0, 0, 0.12 });
	tube.bore = 0.012;
	tube.wall = 0.0015;
	// copper sulfate to 4 cm, air to 6, chromate to 9, then the item's own liquid (water) to the top
	tube.slugs = { { 0.04, true, 0 }, { 0.06, false, -1 }, { 0.09, true, 1 }, { 0.12, true, -1 } };
	ItemView glass = glass_of_tube(true);
	glass.layers = { solution("copper_sulfate_aq", 0.5), solution("chromate_ion", 0.003) };
	const lab::OpticsScene scene = tube_scene(tube, glass);
	REQUIRE(scene.sections.size() == 1);
	{
		// its bands: a liquid slug each, its own rows, from where along the path to where
		using namespace lab::optics_layout;
		const size_t set = static_cast<size_t>(scene.table[static_cast<size_t>(HEADER_VECS + SET) * 4]);
		const float *bands = &scene.rows[(set * ROWS_PER_SET + BANDS_ROW) * ROW];
		REQUIRE(bands[0] == 3.0f);
		const float *first = bands + 1, *second = first + BAND_STRIDE, *third = second + BAND_STRIDE;
		CHECK(first[0] != static_cast<float>(set));
		CHECK(first[1] == 0.0f);
		CHECK(first[2] == doctest::Approx(4.0).epsilon(1e-3));
		CHECK(first[3] == doctest::Approx(2.0).epsilon(1e-3)); // (Stage 455: its middle; a slug meets the next at a step)
		CHECK(second[0] != first[0]);
		CHECK(second[1] == doctest::Approx(6.0).epsilon(1e-3));
		CHECK(second[2] == doctest::Approx(9.0).epsilon(1e-3));
		CHECK(third[0] == static_cast<float>(set)); // (no layer of its own: the item's liquid)
		CHECK(third[2] == doctest::Approx(12.0).epsilon(1e-3));
		for (const float *each : { first, second, third }) {
			CHECK((each[4] == 0.0f && each[5] == 0.0f));
			CHECK((each[BAND_INDEX_RUNS] == 0.0f && each[BAND_INDEX_RUNS + 1] == 0.0f)); // (Stage 537)
		}
	}
	// a tube wholly of each liquid
	lab::OpticsTube whole = tube;
	whole.slugs = { { 0.12, true, -1 } };
	const auto wholly = [&](const lab::LayerView *of) {
		ItemView item = glass_of_tube(true);
		if (of != nullptr) {
			item.contents.push_back(of->contents[1]);
		}
		return tube_scene(whole, item);
	};
	const lab::OpticsScene blue = wholly(&glass.layers[0]), yellow = wholly(&glass.layers[1]), water = wholly(nullptr);
	const double px_per_cm = 284.0 / 20.0;
	const auto apart = [&](const lab::OpticsScene &one, const lab::OpticsScene &other, double cm, int dx, bool pass) {
		const int x = 400 + dx, y = static_cast<int>(800.0 - cm * px_per_cm);
		double a[4], b[4];
		if (pass) {
			lab::optics_pixel(one, x, y, a);
			lab::optics_pixel(other, x, y, b);
		} else {
			lab::optics_truth(one, x, y, a);
			lab::optics_truth(other, x, y, b);
		}
		return eye_apart(a, b);
	};
	for (const bool pass : { false, true }) {
		for (const int dx : { -4, 0, 5 }) {
			CAPTURE(pass);
			CAPTURE(dx);
			// (a centimetre and more from every interface: a bore's length)
			CHECK(apart(scene, blue, 2.0, dx, pass) < 1.0);
			CHECK(apart(scene, yellow, 7.5, dx, pass) < 1.0);
			CHECK(apart(scene, water, 10.5, dx, pass) < 1.0);
			// and they are three colours
			CHECK(apart(blue, yellow, 2.0, dx, pass) > 1.5 * lab::EYE_VISIBLE);
			CHECK(apart(blue, water, 2.0, dx, pass) > 1.5 * lab::EYE_VISIBLE);
			CHECK(apart(yellow, water, 2.0, dx, pass) > 1.5 * lab::EYE_VISIBLE);
		}
	}
	// it fires: the slugs' liquids changed about
	lab::OpticsTube swapped = tube;
	swapped.slugs[0].layer = 1;
	swapped.slugs[2].layer = 0;
	const lab::OpticsScene other = tube_scene(swapped, glass);
	CHECK(apart(other, blue, 2.0, 0, true) > 1.5 * lab::EYE_VISIBLE);
	CHECK(apart(other, yellow, 2.0, 0, true) < 1.0);
	CHECK(apart(other, blue, 7.5, 0, false) < 1.0);
	// a slug's liquid changed under settled pixels: they come to show the new liquid's (a band's rows are in the
	// body's signature, which a pixel's history follows)
	const int x0 = 392, y0 = static_cast<int>(800.0 - 2.5 * px_per_cm);
	lab::OpticsFrames frames(x0, y0, 16, 8);
	int settling = 0;
	for (; settling < 600 && (settling < 8 || frames.asked() > 0.0); ++settling) {
		frames.frame(scene);
	}
	double shown[3], is[4];
	frames.colour(scene, 400, y0 + 4, shown);
	lab::optics_truth(scene, 400, y0 + 4, is);
	CHECK(eye_apart(shown, is) < lab::EYE_VISIBLE);
	for (settling = 0; settling < 600 && (settling < 8 || frames.asked() > 0.0); ++settling) {
		frames.frame(other);
	}
	frames.colour(other, 400, y0 + 4, shown);
	lab::optics_truth(other, 400, y0 + 4, is);
	CHECK(eye_apart(shown, is) < lab::EYE_VISIBLE);
	double was[4];
	lab::optics_truth(scene, 400, y0 + 4, was);
	CHECK(eye_apart(shown, was) > 1.5 * lab::EYE_VISIBLE);
}

namespace {

// a tracer that is not the pass's in single precision: the pass's in double, begun a hundredth of a centimetre aside
lab::OpticsPassage aside(const lab::OpticsScene &scene, int body, const double from[3], const double heading[3], double n_glass, double n_core) {
	const double moved[3] = { from[0] + 0.01, from[1] + 0.01, from[2] };
	return lab::optics_passage(scene, body, moved, heading, n_glass, n_core, false);
}

} // namespace

TEST_CASE("bent scene: the pass's rays through a tube in single precision are its rays in double (O15): rays over each tube's box, straight in and aslant, those that meet it; an arch with the solution, air and a drop, an S in depth; it fires on a tracer begun a hundredth of a centimetre aside (Stage 96)") {
	const ItemView glass = glass_of_tube(true);
	lab::OpticsTube arch;
	const chem::Point3 legs[4] = { { 0, 0, 0 }, { 0, 0, 0.10 }, { 0.08, 0, 0.10 }, { 0.08, 0, 0.02 } };
	arch.path = chem::bent_path(legs, 0.02);
	arch.bore = BORE;
	arch.wall = WALL;
	arch.slugs = { { 0.45 * arch.path.length(), true }, { 0.88 * arch.path.length(), false }, { arch.path.length(), true } };
	lab::OpticsTube wave;
	const chem::Point3 bends[5] = { { 0, 0, 0 }, { 0, 0, 0.04 }, { 0.04, -0.03, 0.065 }, { 0.08, 0.02, 0.09 }, { 0.08, 0.02, 0.13 } };
	wave.path = chem::bent_path(bends, 0.015);
	wave.bore = BORE;
	wave.wall = WALL;
	wave.slugs = { { wave.path.length(), true } };
	for (const lab::OpticsTube *tube : { &arch, &wave }) {
		const lab::OpticsScene scene = tube_scene(*tube, glass);
		REQUIRE(scene.sections.size() == 1);
		const std::string held = lab::check_O15(scene);
		CHECK_MESSAGE(held == "", held);
		CHECK(lab::check_O15(scene, aside) != "");
	}
}

// What a frame of the tubes' scene costs, counted where no GPU runs (as test_cost.cpp's, over data/plays/cost.json):
// over each body's rectangle on the screen, the rays a pixel follows, what each tries, and the time the pass's own
// tracer takes on the CPU.
TEST_CASE("bent scene: cost: a ray's work over the tubes' scene, body by body (counts and times, printed where LAB_RAY_STATS is set) (Stage 96)") {
	if (std::getenv("LAB_RAY_STATS") == nullptr) {
		return;
	}
	using namespace lab::optics_layout;
	lab::BentDemo demo;
	const lab::OpticsScene &scene = demo.optics();
	// the tracing passes' rectangles (a frame's pixels on the GPU): what they come to
	double area = 0.0, grouped = 0.0;
	for (size_t k = 0; k < scene.rectangle_bodies.size(); ++k) {
		const float *r = &scene.rectangles[k * 4];
		const bool group = k < scene.rectangle_groups.size() && scene.rectangle_groups[k] != 0;
		area += static_cast<double>(r[2] - r[0]) * (r[3] - r[1]);
		grouped += group ? static_cast<double>(r[2] - r[0]) * (r[3] - r[1]) : 0.0;
	}
	std::printf("%zu rectangles, %.0f thousand pixels, %.0f thousand of them a complex's\n", scene.rectangle_bodies.size(), area / 1000.0, grouped / 1000.0);
	const int bodies = static_cast<int>(scene.table[0]);
	for (int b = 0; b < bodies; ++b) {
		bool listed = false;
		for (const int body : scene.rectangle_bodies) {
			listed = listed || body == b;
		}
		if (!listed) {
			continue; // (a bridge's copy in another layer: no body of the screen's)
		}
		const float *rect = &scene.table[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + RECT) * 4];
		int64_t work[9], pixels = 0;
		lab::optics_work(work, true);
		const auto start = std::chrono::steady_clock::now();
		for (int y = static_cast<int>(rect[1]); y < static_cast<int>(rect[1] + rect[3]); y += 2) {
			for (int x = static_cast<int>(rect[0]); x < static_cast<int>(rect[0] + rect[2]); x += 2) {
				pixels += lab::optics_rays_for(scene, x, y) > 0 ? 1 : 0;
			}
		}
		const double us = static_cast<double>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
		lab::optics_work(work, true);
		const double rays = static_cast<double>(std::max<int64_t>(work[0], 1)), read = static_cast<double>(std::max<int64_t>(pixels, 1));
		std::printf("body %2d (%4.0f x %4.0f): %6lld pixels read by rays, %5.1f rays each, %6.1f us a pixel, %5.2f us a ray; a ray tries %.2f bodies, searches %.2f meetings, tries %.1f quadrics and %.1f tori, solves %.2f; past eight meetings %.2f%%, to the last allowed %.2f%%\n",
				b, rect[2], rect[3], static_cast<long long>(pixels), rays / read, us / read, us / rays, static_cast<double>(work[1]) / rays, static_cast<double>(work[2]) / rays, static_cast<double>(work[3]) / rays, static_cast<double>(work[4]) / rays,
				static_cast<double>(work[5]) / rays, 100.0 * static_cast<double>(work[7]) / rays, 100.0 * static_cast<double>(work[8]) / rays);
		// the pass's own frames over it, in double and as the GPU's arithmetic has them: the first (every history
		// starting) and the eight after it
		for (const bool single : { false, true }) {
			lab::OpticsFrames frames(static_cast<int>(rect[0]), static_cast<int>(rect[1]), static_cast<int>(rect[2]) / 2, static_cast<int>(rect[3]) / 2, 16.0, 2, single);
			double ms[2] = { 0.0, 0.0 };
			int64_t followed[2] = { 0, 0 };
			for (int f = 0; f < 9; ++f) {
				const auto from = std::chrono::steady_clock::now();
				frames.frame(scene);
				ms[f == 0 ? 0 : 1] += static_cast<double>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - from).count()) / 1000.0;
				followed[f == 0 ? 0 : 1] += frames.rays();
			}
			std::printf("        frames in %s: the first %7.1f ms (%lld rays), each of the next eight %7.1f ms (%lld rays)\n", single ? "single" : "double", ms[0], static_cast<long long>(followed[0]), ms[1] / 8.0, static_cast<long long>(followed[1] / 8));
		}
	}
}
