// Glass tubing on the bench (GAME_SPEC §13, Glass tubing; §12.3, Tubing layers; Stage 97): where a tubing lies (its
// ends, its layer, its bridges), and the lab's own: laid by a command, a vessel like any other.
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/optics_trace.hpp"
#include "lab/play.hpp"
#include "lab/tubing.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"
#include "reach.hpp"

#include <array>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace lab;
using tubing::End;
using tubing::Laid;
using tubing::Point;
using tubing::Standing;

namespace {

constexpr double BEND = 0.8, OUTER = 0.6; // cm

const glass::Vessel &beaker() {
	const glass::Vessel *g = glass::find("beaker", 250);
	REQUIRE(g != nullptr);
	return *g;
}

// a siphon's path from a centimetre over the floor of a beaker standing at (xa, base_a) to one at (xb, base_b),
// rising `over` cm over the higher brim
std::vector<Point> siphon(double xa, double base_a, double xb, double base_b, double over = 3.4) {
	const glass::Vessel &g = beaker();
	const double top = std::max(base_a, base_b) + g.height + over;
	return { { xa, base_a + g.floor + 1.0 }, { xa, top }, { xb, top }, { xb, base_b + g.floor + 1.0 } };
}

std::unique_ptr<Lab> open(const std::string &bench) {
	std::string why;
	auto l = Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

std::string refused(Lab &l, const std::string &c) {
	std::string why;
	CHECK_MESSAGE(!l.command(c, why), c);
	return why;
}

int index_of(const LabView &v, const std::string &id) {
	for (size_t k = 0; k < v.items.size(); ++k) {
		if (v.items[k].id == id) {
			return static_cast<int>(k);
		}
	}
	FAIL("no " << id);
	return -1;
}

ItemView item(Lab &l, const std::string &id) {
	const LabView v = l.view();
	return v.items[static_cast<size_t>(index_of(v, id))];
}

TubingView laid(Lab &l, const std::string &id) {
	for (const TubingView &t : l.view().tubings) {
		if (t.id == id) {
			return t;
		}
	}
	FAIL("no tubing " << id);
	return TubingView{};
}

std::string beaker_at(const std::string &id, int col, int row, double water_g) {
	return R"({"id": ")" + id + R"(", "at": [)" + std::to_string(col) + ", " + std::to_string(row) + R"(], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": {"water": {"g": )" +
		   std::to_string(water_g) + "}}}";
}

std::string bench_of(const std::string &items, const std::string &grid = "") {
	return R"({"format": "chem-bench/2", "room": {"celsius": 25, "air_mol": 1000}, )" + (grid.empty() ? std::string() : "\"grid\": " + grid + ", ") + R"("items": [)" + items + "]}";
}

// where a vessel stands, in the bench's centimetres: its axis and its base
Point stands(Lab &l, const std::string &id) {
	const LabView v = l.view();
	const ItemView &x = v.items[static_cast<size_t>(index_of(v, id))];
	const double square = glass::square_cm();
	return Point{ (x.col + 0.5 * x.w) * square, (v.rows - (x.row + x.h)) * square };
}

// the command that lays a siphon from a centimetre over one beaker's floor to a centimetre over another's, over a
// level run `over` cm above the higher brim
std::string siphon_command(Lab &l, const std::string &id, const std::string &from, const std::string &to, double over = 3.4) {
	const Point a = stands(l, from), b = stands(l, to);
	const std::vector<Point> points = siphon(a.x, a.z, b.x, b.z, over);
	std::string path;
	for (const Point &p : points) {
		path += (path.empty() ? "[" : ", [") + std::to_string(p.x) + ", " + std::to_string(p.z) + "]";
	}
	return R"({"do":"tubing","id":")" + id + R"(","path":[)" + path + "]}";
}

} // namespace

TEST_CASE("tubing: an end is in a vessel where it lies in its hollow and the tubing goes up out of its mouth: at its height over the floor, to the rim; through the glass, under the floor or beside it, it is in none (Stage 97)") {
	const glass::Vessel &g = beaker();
	const std::vector<Standing> standing = { { 3, 20.0, 0.0, &g }, { 5, 40.0, 6.8, &g } };
	const std::vector<Point> points = siphon(20.0, 0.0, 40.0, 6.8);
	const chem::Path path = tubing::plane_path(points, BEND);
	REQUIRE(path.good());
	const End a = tubing::end_in(path, false, standing), b = tubing::end_in(path, true, standing);
	CHECK(a.item == 3);
	CHECK(a.port == doctest::Approx(1.0));
	CHECK(a.rim == doctest::Approx(g.height - g.floor - 1.0).epsilon(1e-6));
	CHECK(b.item == 5);
	CHECK(b.port == doctest::Approx(1.0));
	CHECK(b.rim == doctest::Approx(g.height - g.floor - 1.0).epsilon(1e-6));
	// off the axis, as far as the hollow is wide
	const std::vector<Point> aside = { { 20.0 + g.radius_inside(2.0) - 0.4, 2.0 }, { 20.0 + g.radius_inside(2.0) - 0.4, 14.0 } };
	CHECK(tubing::end_in(tubing::plane_path(aside, BEND), false, standing).item == 3);
	// out through the glass: in none, though its end lies in the hollow
	const std::vector<Point> through = { { 20.0, 2.0 }, { 32.0, 2.0 } };
	CHECK(tubing::end_in(tubing::plane_path(through, BEND), false, standing).item == -1);
	// under the floor's top, and beside the vessel
	const std::vector<Point> low = { { 20.0, 0.5 * g.floor }, { 20.0, 14.0 } };
	CHECK(tubing::end_in(tubing::plane_path(low, BEND), false, standing).item == -1);
	const std::vector<Point> beside = { { 28.0, 2.0 }, { 28.0, 14.0 } };
	CHECK(tubing::end_in(tubing::plane_path(beside, BEND), false, standing).item == -1);
	CHECK(tubing::end_in(tubing::plane_path(beside, BEND), true, standing).item == -1); // its upper end: in the air
	// all of it within one vessel: both ends in it
	const std::vector<Point> within = { { 19.0, 2.0 }, { 19.0, 6.0 }, { 21.0, 6.0 }, { 21.0, 2.0 } };
	const chem::Path small = tubing::plane_path(within, BEND);
	REQUIRE(small.good());
	CHECK(tubing::end_in(small, false, standing).item == 3);
	CHECK(tubing::end_in(small, true, standing).item == 3);
}

TEST_CASE("tubing: a path that crosses or touches itself is known; one that turns back beside itself a square away is not (Stage 97)") {
	const std::vector<Point> loop = { { 10, 10 }, { 20, 10 }, { 20, 20 }, { 15, 20 }, { 15, 5 } }; // down across its first run
	REQUIRE(tubing::plane_path(loop, BEND).good());
	CHECK(tubing::crosses_itself(tubing::plane_path(loop, BEND), OUTER));
	const std::vector<Point> touching = { { 10, 10 }, { 20, 10 }, { 20, 12 }, { 10, 12 }, { 10, 10.4 }, { 18, 10.4 } };
	CHECK(tubing::crosses_itself(tubing::plane_path(touching, 0.1), OUTER));
	const std::vector<Point> hairpin = { { 10, 10 }, { 20, 10 }, { 20, 11.7 }, { 10, 11.7 } };
	REQUIRE(tubing::plane_path(hairpin, BEND).good());
	CHECK_FALSE(tubing::crosses_itself(tubing::plane_path(hairpin, BEND), OUTER));
	CHECK_FALSE(tubing::crosses_itself(tubing::plane_path(siphon(20, 0, 40, 6.8), BEND), OUTER));
}

TEST_CASE("tubing: layers: one that lies over nothing is in the placed layer; over a vessel, or over another tubing, each has a tubing layer, the lowest not held by one laid before that it lies over; a fifth over four has none (Stage 97)") {
	const glass::Vessel &g = beaker();
	const std::vector<Standing> standing = { { 0, 20.0, 0.0, &g }, { 1, 40.0, 0.0, &g }, { 2, 30.0, 0.0, &g } };
	const auto laid = [&](const chem::Path &path) { return Laid{ &path, tubing::end_in(path, false, standing), tubing::end_in(path, true, standing) }; };
	// a siphon from the first beaker to the second passes over the third's mouth, not its outline: over nothing
	const chem::Path over_mouth = tubing::plane_path(siphon(20, 0, 40, 0), BEND);
	REQUIRE(laid(over_mouth).a.item == 0);
	REQUIRE(laid(over_mouth).b.item == 1);
	{
		const std::vector<Laid> one = { laid(over_mouth) };
		CHECK(tubing::layers(one, standing, OUTER) == std::vector<int>{ 0 });
	}
	// one that comes down between two beakers and runs across in front of the third: a layer of its own
	const std::vector<Point> front_points = { { 20.0, g.floor + 1.0 }, { 20.0, g.height + 3.4 }, { 24.5, g.height + 3.4 }, { 24.5, 4.0 }, { 36.0, 4.0 } };
	const chem::Path front = tubing::plane_path(front_points, BEND);
	REQUIRE(front.good());
	REQUIRE(laid(front).b.item == -1);
	{
		const std::vector<Laid> one = { laid(front) };
		CHECK(tubing::layers(one, standing, OUTER) == std::vector<int>{ 2 });
	}
	// free runs over the bench, well apart: each in the placed layer; crossing, each a layer of its own
	const std::vector<Point> level_a = { { 60, 20 }, { 80, 20 } }, level_b = { { 60, 24 }, { 80, 24 } }, upright = { { 70, 15 }, { 70, 30 } };
	const chem::Path pa = tubing::plane_path(level_a, BEND), pb = tubing::plane_path(level_b, BEND), pu = tubing::plane_path(upright, BEND);
	{
		const std::vector<Laid> apart = { laid(pa), laid(pb) };
		CHECK(tubing::layers(apart, standing, OUTER) == std::vector<int>{ 0, 0 });
		const std::vector<Laid> crossed = { laid(pa), laid(pb), laid(pu) };
		// the two level ones do not lie over each other: one layer for both; the upright over both: the next
		CHECK(tubing::layers(crossed, standing, OUTER) == std::vector<int>{ 2, 2, 3 });
		const std::vector<Laid> first = { laid(pu), laid(pa), laid(pb) };
		CHECK(tubing::layers(first, standing, OUTER) == std::vector<int>{ 2, 3, 3 });
	}
	// five through one place: the fifth has no layer
	std::vector<chem::Path> star;
	for (int k = 0; k < 5; ++k) {
		const double angle = 0.6 * k;
		const std::vector<Point> spoke = { { 70 - 8 * std::cos(angle), 40 - 8 * std::sin(angle) }, { 70 + 8 * std::cos(angle), 40 + 8 * std::sin(angle) } };
		star.push_back(tubing::plane_path(spoke, BEND));
	}
	std::vector<Laid> spokes;
	for (const chem::Path &p : star) {
		spokes.push_back(laid(p));
	}
	CHECK(tubing::layers(spokes, standing, OUTER) == std::vector<int>{ 2, 3, 4, 5, -1 });
	// two ends in one vessel a tube's width apart share a place; a square apart they do not
	const std::vector<Point> dip_a = { { 20.0, 2.0 }, { 20.0, 14.0 } }, dip_b = { { 20.4, 3.0 }, { 20.4, 15.0 } }, dip_c = { { 21.7, 3.0 }, { 21.7, 15.0 } };
	const chem::Path da = tubing::plane_path(dip_a, BEND), db = tubing::plane_path(dip_b, BEND), dc = tubing::plane_path(dip_c, BEND);
	CHECK(tubing::share_a_place(laid(da), laid(db), OUTER));
	CHECK_FALSE(tubing::share_a_place(laid(da), laid(dc), OUTER));
}

TEST_CASE("tubing: the picture's path: in the placed layer's plane to each vessel's rim, a bridge aslant from it toward the eye, the rest at the tubing layer's depth; as seen it is the plane's path; a place along the one is brought to the other (Stage 97)") {
	const glass::Vessel &g = beaker();
	const std::vector<Standing> standing = { { 0, 20.0, 0.0, &g }, { 1, 40.0, 6.8, &g } };
	const std::vector<Point> points = siphon(20.0, 0.0, 40.0, 6.8, 6.8);
	const chem::Path plane = tubing::plane_path(points, BEND);
	const End a = tubing::end_in(plane, false, standing), b = tubing::end_in(plane, true, standing);
	REQUIRE(a.item == 0);
	REQUIRE(b.item == 1);
	const double depth = 20.4, bridge = 6.0; // two layers' gap, cm
	const tubing::Pictured p = tubing::pictured(points, BEND, a, b, depth, bridge);
	REQUIRE(p.path.good());
	const double total = p.path.length();
	MESSAGE("the plane's path " << plane.length() * 100 << " cm, the picture's " << total * 100 << " cm; cut at " << p.cuts[0] * 100 << ", " << p.cuts[1] * 100 << ", " << p.cuts[2] * 100 << ", " << p.cuts[3] * 100 << " cm");
	CHECK(total > plane.length());
	CHECK(p.cuts[0] > 0.0);
	CHECK(p.cuts[0] < p.cuts[1]);
	CHECK(p.cuts[1] < p.cuts[2]);
	CHECK(p.cuts[2] < p.cuts[3]);
	CHECK(p.cuts[3] < total);
	// a vessel's tube ends over its rim, within a bend's width and a half
	CHECK(p.path.point(p.cuts[0]).z * 100 > g.height + 0.3);
	CHECK(p.path.point(p.cuts[0]).z * 100 < g.height + 1.9);
	CHECK(p.path.point(p.cuts[3]).z * 100 > 6.8 + g.height + 0.3);
	CHECK(p.path.point(p.cuts[3]).z * 100 < 6.8 + g.height + 1.9);
	double worst = 0.0;
	for (int k = 0; k <= 2000; ++k) {
		const double s = total * k / 2000.0;
		const chem::Point3 at = p.path.point(s);
		if (s <= p.cuts[0] || s >= p.cuts[3]) {
			CHECK(std::abs(at.y) < 1e-9); // the vessels' tubes: in the placed layer's plane
		} else if (s >= p.cuts[1] && s <= p.cuts[2]) {
			CHECK(at.y == doctest::Approx(-depth * 0.01).epsilon(1e-9)); // the rest: at the tubing layer's depth
		} else {
			CHECK(at.y <= 1e-9); // a bridge: between the two
			CHECK(at.y >= -depth * 0.01 - 1e-9);
		}
		// as seen (its depth dropped), on the plane's path
		double nearest = 1e9;
		for (int j = 0; j <= 4000; ++j) {
			const chem::Point3 q = plane.point(plane.length() * j / 4000.0);
			nearest = std::min(nearest, std::hypot(q.x - at.x, q.z - at.z));
		}
		worst = std::max(worst, nearest);
	}
	MESSAGE("the picture's path as seen is off the plane's by " << worst * 1000 << " mm at most");
	CHECK(worst < 0.003); // (a bend's corner cut where a bridge turns)
	// places along the plane's path, along the picture's: end to end, rising, and the same place as seen
	CHECK(p.picture(0.0) == doctest::Approx(0.0));
	CHECK(p.picture(plane.length()) == doctest::Approx(total));
	double before = -1.0;
	for (int k = 0; k <= 200; ++k) {
		const double s = plane.length() * k / 200.0, t = p.picture(s);
		CHECK(t > before);
		before = t;
		const chem::Point3 on = plane.point(s), seen = p.path.point(t);
		CHECK(std::hypot(on.x - seen.x, on.z - seen.z) < 0.004);
	}
	// with no depth, or no end in a vessel: the plane's own path, cut at the rims
	const tubing::Pictured level = tubing::pictured(points, BEND, a, b, 0.0, bridge);
	CHECK(level.path.length() == doctest::Approx(plane.length()));
	CHECK(level.cuts[0] == doctest::Approx((a.rim + 1.0) * 0.01)); // (a centimetre over the rim: clear of the vessel's own rectangle)
	CHECK(level.cuts[1] == level.cuts[0]);
	CHECK(level.cuts[3] == doctest::Approx(plane.length() - (b.rim + 1.0) * 0.01));
	const tubing::Pictured loose = tubing::pictured(points, BEND, End{}, End{}, depth, bridge);
	CHECK(loose.path.point(0.0).y == doctest::Approx(-depth * 0.01));
	CHECK(loose.cuts[0] == 0.0);
	CHECK(loose.cuts[3] == doctest::Approx(plane.length()));
	// one end in a vessel: one bridge
	const tubing::Pictured half = tubing::pictured(points, BEND, a, End{}, depth, bridge);
	REQUIRE(half.path.good());
	CHECK(half.cuts[0] < half.cuts[1]);
	CHECK(half.cuts[2] == doctest::Approx(half.path.length()));
	CHECK(half.path.point(half.path.length()).y == doctest::Approx(-depth * 0.01));
	// (Stage 98) wide tubing, its bends of 24 mm: the same sections, its bridges through wider turns
	const chem::Path wide_plane = tubing::plane_path(points, 2.4);
	REQUIRE(wide_plane.good());
	const tubing::Pictured wide = tubing::pictured(points, 2.4, tubing::end_in(wide_plane, false, standing), tubing::end_in(wide_plane, true, standing), depth, bridge);
	REQUIRE(wide.path.good());
	CHECK(wide.cuts[0] > 0.0);
	CHECK(wide.cuts[0] < wide.cuts[1]);
	CHECK(wide.cuts[1] < wide.cuts[2]);
	CHECK(wide.cuts[2] < wide.cuts[3]);
	CHECK(wide.path.point(0.5 * (wide.cuts[1] + wide.cuts[2])).y == doctest::Approx(-depth * 0.01));
	for (const chem::PathPiece &piece : wide.path.pieces()) {
		CHECK((piece.radius == 0.0 || piece.radius >= 0.0144 - 1e-12)); // no turn tighter than its glass can make (0.6 of its bend)
	}
}

TEST_CASE("tubing lab: laid between two beakers, its ends are in them at their heights and it holds the room's air; started empty it does not run; refused: a name taken, one point, off the bench, a run too short for its bends, a path across itself (Stage 97)") {
	auto l = open(bench_of(beaker_at("high", 4, 6, 150) + ", " + beaker_at("low", 10, 8, 60)));
	l->set_checking(true);
	ok(*l, R"({"do":"wait","seconds":1})");
	const std::string digest_before = l->digest();
	ok(*l, siphon_command(*l, "siphon", "high", "low"));
	CHECK(l->digest() != digest_before);
	const LabView v = l->view();
	REQUIRE(v.tubings.size() == 1);
	const TubingView &t = v.tubings[0];
	CHECK(t.a.item == index_of(v, "high"));
	CHECK(t.b.item == index_of(v, "low"));
	CHECK(t.a.port_cm == doctest::Approx(1.0).epsilon(1e-4));
	CHECK(t.b.port_cm == doctest::Approx(1.0).epsilon(1e-4));
	CHECK(t.layer == 0); // over no other vessel's outline and no other tubing: in the placed layer
	CHECK(t.bore_mm == doctest::Approx(4.0));
	REQUIRE(t.slugs.size() == 1);
	CHECK_FALSE(t.slugs[0].liquid);
	CHECK(t.slugs[0].to_cm == doctest::Approx(t.length_cm));
	CHECK(t.slugs[0].kpa == doctest::Approx(101.325).epsilon(1e-3));
	CHECK(t.slugs[0].celsius == doctest::Approx(25.0).epsilon(1e-3));
	CHECK(t.slugs[0].ml == doctest::Approx(0.25 * 3.14159265 * 0.4 * 0.4 * t.length_cm).epsilon(1e-6));
	CHECK(v.conserved);
	// started empty: the water rises in each leg to about its own beaker's level and nothing goes over
	const double high = item(*l, "high").liquid_ml, low = item(*l, "low").liquid_ml;
	ok(*l, R"({"do":"wait","seconds":20})");
	CHECK(item(*l, "high").liquid_ml == doctest::Approx(high).epsilon(0.01));
	CHECK(item(*l, "low").liquid_ml == doctest::Approx(low).epsilon(0.02));
	CHECK(laid(*l, "siphon").liquid_ml < 1.5);
	CHECK(l->view().conserved);
	CHECK_FALSE(l->failed());
	// refused
	const Point a = stands(*l, "high");
	const auto path = [](const std::vector<Point> &points) {
		std::string out;
		for (const Point &p : points) {
			out += (out.empty() ? "[" : ", [") + std::to_string(p.x) + ", " + std::to_string(p.z) + "]";
		}
		return out;
	};
	CHECK(refused(*l, siphon_command(*l, "siphon", "high", "low", 6.8)).find("taken") != std::string::npos);
	CHECK(refused(*l, siphon_command(*l, "high", "high", "low", 6.8)).find("taken") != std::string::npos);
	CHECK(refused(*l, R"({"do":"tubing","id":"t","path":[[10, 10]]})").find("two points") != std::string::npos);
	CHECK(refused(*l, R"({"do":"tubing","id":"t","path":[[10, 10], [200, 10]]})").find("on the bench") != std::string::npos);
	CHECK(refused(*l, R"({"do":"tubing","id":"t","path":[[40, 30], [50, 30], [50, 30.5], [60, 30.5]]})").find("bends") != std::string::npos);
	CHECK(refused(*l, R"({"do":"tubing","id":"t","path":[[40, 30], [50, 30], [50, 40], [45, 40], [45, 25]]})").find("cross") != std::string::npos);
	// a second one in the same beaker, a tube's width from the first
	CHECK(refused(*l, R"({"do":"tubing","id":"t","path":[)" + path({ { a.x + 0.3, a.z + 2.0 }, { a.x + 0.3, a.z + 20.0 } }) + "]}").find("there already") != std::string::npos);
	CHECK(refused(*l, R"({"do":"untube","tubing":"none"})").find("no tubing") != std::string::npos);
	CHECK(l->view().tubings.size() == 1);
}

TEST_CASE("tubing lab: a siphon started by suction on the lower beaker (a syringe on its mouth, the tubing through beside it) runs on by itself once the beaker is open again, until the higher beaker's water is down to the tube's end; saved and loaded as it runs, it goes on as it was (Stage 97)") {
	auto l = open(bench_of(beaker_at("high", 4, 6, 150) + ", " + beaker_at("low", 10, 8, 60) +
						   R"(, {"id": "s", "at": [16, 4], "kind": "vessel", "volume_ml": 100, "wall": "glass", "glassware": "gas_syringe", "wall_g": 60, "plunger_ml": 5})"));
	l->set_checking(true);
	ok(*l, siphon_command(*l, "siphon", "high", "low"));
	const double high = item(*l, "high").liquid_ml, low = item(*l, "low").liquid_ml;
	ok(*l, R"({"do":"attach","item":"s","to":"low"})");
	ok(*l, R"({"do":"wait","seconds":1})");
	CHECK(item(*l, "low").sealed); // the syringe closes its mouth, tight about the tubing
	ok(*l, R"({"do":"plunger","item":"s","ml":60})");
	ok(*l, R"({"do":"wait","seconds":20})");
	MESSAGE("after the pull: " << laid(*l, "siphon").liquid_ml << " mL in the tubing, " << item(*l, "high").liquid_ml << " and " << item(*l, "low").liquid_ml << " mL in the beakers, the lower one at " << item(*l, "low").pressure_kpa << " kPa");
	CHECK(laid(*l, "siphon").liquid_ml > 0.9 * laid(*l, "siphon").slugs.back().to_cm * 0.1257); // the tubing full of water
	CHECK(item(*l, "low").liquid_ml > low + 5.0); // over the top and into the lower beaker
	// the syringe taken off: the beaker open, and the siphon runs on by the water's own weight
	ok(*l, R"({"do":"plunger","item":"s","free":true})");
	ok(*l, R"({"do":"detach","item":"s"})");
	ok(*l, R"({"do":"wait","seconds":5})");
	const double at_5 = item(*l, "low").liquid_ml;
	// saved and loaded as it runs
	std::string why;
	auto again = Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	again->set_checking(true);
	CHECK(again->digest() == l->digest());
	REQUIRE(again->view().tubings.size() == 1);
	CHECK(again->view().tubings[0].liquid_ml == doctest::Approx(laid(*l, "siphon").liquid_ml));
	ok(*l, R"({"do":"wait","seconds":5})");
	ok(*again, R"({"do":"wait","seconds":5})");
	CHECK(again->digest() == l->digest());
	const double at_10 = item(*l, "low").liquid_ml;
	MESSAGE("running: " << (at_10 - at_5) / 5.0 << " mL/s");
	CHECK(at_10 > at_5 + 2.0);
	l->set_step_ticks(4 * l->step_ticks()); // (a fifteenth of a second a step: the rest of the run)
	ok(*l, R"({"do":"wait","seconds":80})");
	// the higher beaker down to the tube's end, a centimetre over its floor: its heel left, the rest in the lower
	const glass::Vessel &g = beaker();
	const double heel = g.volume_below(g.floor + 1.0);
	MESSAGE("at rest: " << item(*l, "high").liquid_ml << " mL left in the higher beaker (its heel under the tube's end: " << heel << " mL), " << item(*l, "low").liquid_ml << " mL in the lower, " << laid(*l, "siphon").liquid_ml << " mL in the tubing");
	CHECK(item(*l, "high").liquid_ml == doctest::Approx(heel).epsilon(0.08));
	CHECK(item(*l, "high").liquid_ml + item(*l, "low").liquid_ml + laid(*l, "siphon").liquid_ml == doctest::Approx(high + low).epsilon(2e-3));
	CHECK(l->view().conserved);
	CHECK_FALSE(l->failed());
}

TEST_CASE("tubing lab: two beakers on one level joined by a tubing full of water come level; ends follow the bench: a beaker taken from under an end leaves it open to the room, and one put back under it takes it; taken off, the tubing's water goes to the vessels at its ends (Stage 97)") {
	auto l = open(bench_of(beaker_at("left", 4, 8, 160) + ", " + beaker_at("right", 10, 8, 100) +
						   R"(, {"id": "s", "at": [16, 4], "kind": "vessel", "volume_ml": 100, "wall": "glass", "glassware": "gas_syringe", "wall_g": 60, "plunger_ml": 5})"));
	l->set_checking(true);
	ok(*l, siphon_command(*l, "siphon", "left", "right"));
	const double whole = item(*l, "left").liquid_ml + item(*l, "right").liquid_ml;
	ok(*l, R"({"do":"attach","item":"s","to":"right"})");
	ok(*l, R"({"do":"plunger","item":"s","ml":60})");
	ok(*l, R"({"do":"wait","seconds":20})");
	ok(*l, R"({"do":"plunger","item":"s","free":true})");
	ok(*l, R"({"do":"detach","item":"s"})");
	const int64_t step_ticks = l->step_ticks();
	l->set_step_ticks(4 * step_ticks); // (a fifteenth of a second a step: they come level without passing it at any step's length)
	ok(*l, R"({"do":"wait","seconds":150})");
	l->set_step_ticks(step_ticks);
	MESSAGE("level: " << item(*l, "left").liquid_ml << " and " << item(*l, "right").liquid_ml << " mL, " << laid(*l, "siphon").liquid_ml << " mL in the tubing");
	CHECK(item(*l, "left").liquid_ml == doctest::Approx(item(*l, "right").liquid_ml).epsilon(0.01));
	CHECK(item(*l, "left").liquid_ml + item(*l, "right").liquid_ml + laid(*l, "siphon").liquid_ml == doctest::Approx(whole).epsilon(2e-3));
	// the right beaker taken from under its end: the end is in the room's air
	const int right = index_of(l->view(), "right");
	CHECK(laid(*l, "siphon").b.item == right);
	ok(*l, R"({"do":"place","item":"right","at":[20,8]})");
	CHECK(laid(*l, "siphon").b.item == -1);
	CHECK(laid(*l, "siphon").a.item == index_of(l->view(), "left"));
	ok(*l, R"({"do":"wait","seconds":2})");
	CHECK(l->view().conserved);
	// and put back: the end is in it again
	ok(*l, R"({"do":"place","item":"right","at":[10,8]})");
	CHECK(laid(*l, "siphon").b.item == right);
	ok(*l, R"({"do":"wait","seconds":2})");
	// in the trash, its vessel is no vessel of the bench: the end is open
	ok(*l, R"({"do":"trash","item":"right"})");
	CHECK(laid(*l, "siphon").b.item == -1);
	ok(*l, R"({"do":"wait","seconds":2})");
	ok(*l, R"({"do":"restore"})");
	CHECK(laid(*l, "siphon").b.item == right);
	ok(*l, R"({"do":"wait","seconds":2})");
	// taken off: what it held is in the beakers (or ran out of an end over none), and nothing is lost
	const double in_tube = laid(*l, "siphon").liquid_ml, left_ml = item(*l, "left").liquid_ml, right_ml = item(*l, "right").liquid_ml;
	ok(*l, R"({"do":"untube","tubing":"siphon"})");
	CHECK(l->view().tubings.empty());
	MESSAGE("taken off with " << in_tube << " mL in it: the beakers " << item(*l, "left").liquid_ml - left_ml << " and " << item(*l, "right").liquid_ml - right_ml << " mL the fuller");
	CHECK(item(*l, "left").liquid_ml + item(*l, "right").liquid_ml == doctest::Approx(left_ml + right_ml + in_tube).epsilon(1e-3));
	CHECK(l->view().conserved);
	ok(*l, R"({"do":"wait","seconds":2})");
	// its name is free again; saved and loaded with a tubing taken off and one laid
	ok(*l, siphon_command(*l, "siphon", "left", "right", 6.8));
	std::string why;
	auto again = Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	again->set_checking(true);
	CHECK(again->digest() == l->digest());
	CHECK(again->view().tubings.size() == 1);
	ok(*l, R"({"do":"wait","seconds":3})");
	ok(*again, R"({"do":"wait","seconds":3})");
	CHECK(again->digest() == l->digest());
	CHECK_FALSE(l->failed());
}

// ctest: threads 4
TEST_CASE("tubing ui: a laid tubing is in the scene in its sections: in the placed layer, each vessel's tube of that vessel's complex and the stretch between by itself; crossed by another, a bridge from each rim through every layer to its own, the rest there; what lies in it drawn; the pass's rays the truth's (O9) (Stage 97)") {
	using namespace lab::optics_layout;
	std::string why;
	// (a bench of 28 x 15, drawn at the scale O9's allowance of grazing rays was set at: at the default bench's half
	// scale the free stretch, 3 px across, is nearly all rim, and 2.2 % of its rays graze, each within a thousandth of a
	// pixel of the truth's, over the allowance's one in fifty; Stage 134, docs/TDD_134_TALLER_BENCH.md)
	auto ui = Ui::open(bench_of(beaker_at("high", 4, 6, 150) + ", " + beaker_at("low", 10, 8, 60) +
										R"(, {"id": "s", "at": [16, 4], "kind": "vessel", "volume_ml": 100, "wall": "glass", "glassware": "gas_syringe", "wall_g": 60, "plunger_ml": 5})",
								"[28, 15]"),
					   why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	Lab &l = ui->lab();
	ok(l, siphon_command(l, "siphon", "high", "low"));
	ui->frame(1.0 / 60.0);
	const auto lie = [](const OpticsScene &scene, int b, int k) { return scene.shapes_exact[static_cast<size_t>(b) * SHAPE_BLOCK * 4 + static_cast<size_t>(k)]; };
	const auto layer = [](const OpticsScene &scene, int b) { return static_cast<int>(scene.table[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + REFRACT) * 4 + 1]); };
	const auto first_of = [&](const OpticsScene &scene, int b) { return lie(scene, b, WITHIN_LIE) > 0.5 ? static_cast<int>(lie(scene, b, WITHIN_LIE) - 1.0 + 0.5) % 1024 : b; };
	const auto rect_of = [](const OpticsScene &scene, int b) { return &scene.table[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + RECT) * 4]; };
	// (Stage 246) the bench's sections: not the cabinet's glass tubing, a stretch across its box, left of the bench
	const auto benched = [&](const OpticsScene &scene) {
		std::vector<OpticsSection> out;
		for (const OpticsSection &section : scene.sections) {
			const float *r = rect_of(scene, section.body);
			if (r[0] + r[2] > 255.0f && r[0] < 3000.0f) { // (Stage 679: the cabinet's in its panel's space)
				out.push_back(section);
			}
		}
		return out;
	};
	const auto held_over = [&](const OpticsScene &scene, int b, int step) {
		const float *rect = rect_of(scene, b);
		return check_O9(scene, static_cast<int>(rect[0]) - 2, static_cast<int>(rect[1]) - 30, static_cast<int>(rect[0] + rect[2]) + 3, static_cast<int>(rect[1] + rect[3]) + 3, step);
	};
	const glass::Vessel &g = beaker();
	{
		const OpticsScene &scene = ui->optics();
		const int high = optics_body(scene, "high"), low = optics_body(scene, "low");
		REQUIRE(high >= 0);
		REQUIRE(low >= 0);
		REQUIRE(laid(l, "siphon").layer == 0);
		const std::vector<OpticsSection> sections = benched(scene);
		REQUIRE(sections.size() == 3);
		const OpticsSection *first = nullptr, *rest = nullptr, *last = nullptr;
		for (const OpticsSection &section : sections) {
			(section.from == 0.0 ? first : section.to == doctest::Approx(section.path.length()) ? last : rest) = &section;
		}
		REQUIRE(first != nullptr);
		REQUIRE(rest != nullptr);
		REQUIRE(last != nullptr);
		CHECK(first->to == doctest::Approx((laid(l, "siphon").a.rim_cm + 1.0) * 0.01)); // (cut a centimetre over the rim)
		MESSAGE("bodies: high " << high << " (first " << first_of(scene, high) << "), low " << low << " (first " << first_of(scene, low) << "); sections " << first->body << " within " << lie(scene, first->body, WITHIN_LIE) << ", " << rest->body << " within "
									<< lie(scene, rest->body, WITHIN_LIE) << ", " << last->body << " within " << lie(scene, last->body, WITHIN_LIE) << "; low's within " << lie(scene, low, WITHIN_LIE) << ", high's " << lie(scene, high, WITHIN_LIE));
		CHECK(first_of(scene, first->body) == first_of(scene, high));
		CHECK(lie(scene, first->body, WITHIN_LIE) > 1024.0);
		CHECK(first_of(scene, last->body) == first_of(scene, low));
		CHECK(first_of(scene, rest->body) == rest->body); // by itself
		for (const OpticsSection &section : sections) {
			CHECK(layer(scene, section.body) == 0);
			CHECK(section.bore == doctest::Approx(0.004));
			CHECK(section.wall == doctest::Approx(0.001));
			REQUIRE(!section.slugs.empty());
			CHECK_FALSE(section.slugs.back().second); // the room's air (and, a step on, the first of the water in a leg)
		}
		// where it is drawn: on the beaker's axis, from a centimetre over its inside floor to its rim, at its scale
		const float *tube = rect_of(scene, first->body), *glass = rect_of(scene, high);
		const double px_cm = glass[3] / g.height;
		CHECK(tube[0] + 0.5 * tube[2] == doctest::Approx(glass[0] + 0.5 * glass[2]).epsilon(0.002));
		CHECK(tube[2] == doctest::Approx(0.6 * px_cm).epsilon(0.02)); // 6 mm of glass across
		// (its rectangle its box: a tube's outside radius past each end)
		CHECK(tube[1] + tube[3] == doctest::Approx(glass[1] + glass[3] - (g.floor + 1.0 - 0.3) * px_cm).epsilon(0.002));
		CHECK(tube[1] == doctest::Approx(glass[1] - (1.0 + 0.3) * px_cm).epsilon(0.002));
		for (const int b : { high, low, rest->body }) {
			const std::string held = held_over(scene, b, 5);
			CHECK_MESSAGE(held == "", held);
		}
	}
	// another laid across its leg over the higher beaker's rim: each a layer of its own, the siphon with its bridges
	const Point a = stands(l, "high");
	const double over = a.z + g.height + 1.7;
	ok(l, R"({"do":"tubing","id":"bar","path":[[)" + std::to_string(a.x - 8.0) + ", " + std::to_string(over) + "], [" + std::to_string(a.x + 8.0) + ", " + std::to_string(over) + "]]}");
	for (int k = 0; k < 24; ++k) { // (Stage 1933: it runs out from its first end, and the siphon comes to its layer, in 0.3 s)
		ui->frame(1.0 / 60.0);
	}
	ui->frame(1.0 / 60.0);
	{
		const OpticsScene &scene = ui->optics();
		const int high = optics_body(scene, "high"), low = optics_body(scene, "low");
		CHECK(laid(l, "siphon").layer == 2);
		CHECK(laid(l, "bar").layer == 3);
		// the siphon: its two tubes, its rest, each bridge in layers 0, 1 and 2; the bar, one stretch
		const std::vector<OpticsSection> sections = benched(scene);
		REQUIRE(sections.size() == 10);
		int bridges = 0, rests = 0, tubes = 0;
		const OpticsSection *rest = nullptr;
		for (const OpticsSection &section : sections) {
			const bool bridge = lie(scene, section.body, 20) >= 1.0;
			bridges += bridge ? 1 : 0;
			if (!bridge && layer(scene, section.body) >= 2) {
				++rests;
				CHECK(first_of(scene, section.body) != first_of(scene, high));
				rest = layer(scene, section.body) == 2 ? &section : rest;
			} else if (!bridge) {
				++tubes;
				CHECK(layer(scene, section.body) == 0);
				CHECK(first_of(scene, section.body) == first_of(scene, section.from == 0.0 ? high : low));
			}
		}
		CHECK(bridges == 6);
		CHECK(rests == 2);
		CHECK(tubes == 2);
		CHECK(scene.groups);
		REQUIRE(rest != nullptr);
		for (const int b : { high, low, rest->body }) {
			const std::string held = held_over(scene, b, 5);
			CHECK_MESSAGE(held == "", held);
		}
	}
	// started by suction: water all along it, in every section's slugs
	ok(l, R"({"do":"untube","tubing":"bar"})");
	ok(l, R"({"do":"attach","item":"s","to":"low"})");
	ok(l, R"({"do":"plunger","item":"s","ml":60})");
	ok(l, R"({"do":"wait","seconds":12})");
	ui->frame(1.0 / 60.0);
	{
		const OpticsScene &scene = ui->optics();
		REQUIRE(laid(l, "siphon").liquid_ml > 5.0);
		REQUIRE(!scene.sections.empty());
		bool wet = false;
		for (const std::pair<double, bool> &slug : scene.sections[0].slugs) {
			wet = wet || slug.second;
		}
		CHECK(wet);
		for (const int b : { optics_body(scene, "high"), optics_body(scene, "low") }) {
			const std::string held = held_over(scene, b, 5);
			CHECK_MESSAGE(held == "", held);
		}
	}
}

TEST_CASE("tubing ui: the thin line round what a chosen vessel's tubing joins comes in over frames from nothing, never at its ring's level in one frame; it goes the same way (Stage 1749, review of e8519e662)") {
	std::string why;
	auto ui = Ui::open(bench_of(beaker_at("high", 4, 6, 150) + ", " + beaker_at("low", 10, 8, 60), "[28, 15]"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	Lab &l = ui->lab();
	ok(l, siphon_command(l, "siphon", "high", "low"));
	ui->frame(1.0 / 60.0);
	float hx = 0.0f, hy = 0.0f, lx = 0.0f, ly = 0.0f;
	REQUIRE(reach::locate(*ui, "item:high", hx, hy));
	REQUIRE(reach::locate(*ui, "item:low", lx, ly));
	// the white of a ring about the other end, under full strength (a card's lines are 255 exactly): the strongest piece there
	const auto line_at_low = [&]() {
		int top = 0;
		for (const DrawCommand &c : ui->draw().commands) {
			const int a = static_cast<int>(c.color & 0xffu);
			if (c.type == DrawCommand::Rect && (c.color >> 8) == 0xffffffu && c.w <= 1900.0f && std::min(c.w, c.h) <= 6.0f && a > 0 && a < 255 &&
					std::fabs(c.x + c.w / 2.0f - lx) < 110.0f && std::fabs(c.y + c.h / 2.0f - ly) < 130.0f) {
				top = std::max(top, a);
			}
		}
		return top;
	};
	for (int k = 0; k < 40; ++k) { // (the pointer rests on one end: hovered, not chosen: no line to the other)
		ui->pointer(hx, hy, false);
		ui->frame(1.0 / 60.0);
	}
	CHECK_MESSAGE(line_at_low() == 0, "the joined line stood before the vessel was chosen: " << line_at_low());
	ui->pointer(hx, hy, true, Ui::ModShift); // chosen
	ui->pointer(hx, hy, false, Ui::ModShift);
	ui->pointer(hx, hy, false);
	int was = 0, step = 0, first = -1, most = 0;
	for (int k = 0; k < 40; ++k) {
		ui->frame(1.0 / 60.0);
		const int a = line_at_low();
		first = first < 0 ? a : first;
		step = a == 0 && was >= 200 ? step : std::max(step, std::abs(a - was)); // (full strength is 255, which this reading leaves out: its coming is the end of the climb)
		was = a;
		most = std::max(most, a);
	}
	CHECK_MESSAGE(first <= 80, "the joined line came in at " << first << " of 255 in its first frame");
	CHECK_MESSAGE(step <= 80, "the joined line changed by " << step << " in a frame");
	CHECK_MESSAGE(most >= 200, "the joined line never came in (strongest " << most << " short of full)");
	// (and out: the pointer away and the choice given up by a click on the clear bench, it goes by frames to nothing)
	ui->pointer(960.0f, 120.0f, false);
	ui->pointer(960.0f, 120.0f, true);
	ui->pointer(960.0f, 120.0f, false);
	int out_step = 0, last = most, ended = 255;
	for (int k = 0; k < 40; ++k) {
		ui->frame(1.0 / 60.0);
		const int a = line_at_low();
		out_step = std::max(out_step, last >= 200 && a == 0 ? 0 : std::abs(a - last));
		last = a;
		ended = a;
	}
	CHECK_MESSAGE(out_step <= 80, "the joined line went by " << out_step << " in a frame");
	CHECK_MESSAGE(ended == 0, "the joined line stands after the choice is given up (" << ended << ")");
}
TEST_CASE("tubing ui: the joined line's own level (joined_level) comes in over frames and goes out as it came, no step over 80 of 255, never rising on its way out, 0 at the end, no line in the picture, no 255 exempt (Stage 1749, review of 10c53caaf)") {
	std::string why;
	auto ui = Ui::open(bench_of(beaker_at("high", 4, 6, 150) + ", " + beaker_at("low", 10, 8, 60), "[28, 15]"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	Lab &l = ui->lab();
	ok(l, siphon_command(l, "siphon", "high", "low"));
	ui->frame(1.0 / 60.0);
	float hx = 0.0f, hy = 0.0f, lx = 0.0f, ly = 0.0f;
	REQUIRE(reach::locate(*ui, "item:high", hx, hy));
	REQUIRE(reach::locate(*ui, "item:low", lx, ly));
	// the white of a ring about the other end, under full strength (a card's lines are 255 exactly): the strongest piece there
	const auto line_at_low = [&](int full = 255) {
		int top = 0;
		for (const DrawCommand &c : ui->draw().commands) {
			const int a = static_cast<int>(c.color & 0xffu);
			if (c.type == DrawCommand::Rect && (c.color >> 8) == 0xffffffu && c.w <= 1900.0f && std::min(c.w, c.h) <= 6.0f && a > 0 && a < full &&
					std::fabs(c.x + c.w / 2.0f - lx) < 110.0f && std::fabs(c.y + c.h / 2.0f - ly) < 130.0f) {
				top = std::max(top, a);
			}
		}
		return top;
	};
	for (int k = 0; k < 40; ++k) { // (the pointer rests on one end: hovered, not chosen: no line to the other)
		ui->pointer(hx, hy, false);
		ui->frame(1.0 / 60.0);
	}
	CHECK_MESSAGE(line_at_low() == 0, "the joined line stood before the vessel was chosen: " << line_at_low());
	ui->pointer(hx, hy, true, Ui::ModShift); // chosen
	ui->pointer(hx, hy, false, Ui::ModShift);
	ui->pointer(hx, hy, false);
	// (the way in as the way out below: the line's own level, joined_level, no exemption for 255)
	float was_in = 0.0f, in_step = 0.0f, first_in = -1.0f, most_in = 0.0f;
	for (int k = 0; k < 40; ++k) {
		ui->frame(1.0 / 60.0);
		const float a = ui->joined_level_most();
		first_in = first_in < 0.0f ? a : first_in;
		in_step = std::max(in_step, std::fabs(a - was_in));
		was_in = a;
		most_in = std::max(most_in, a);
	}
	CHECK_MESSAGE(first_in * 255.0f <= 80.0f, "the joined line came in at " << first_in * 255.0f << " of 255 in its first frame");
	CHECK_MESSAGE(in_step * 255.0f <= 80.0f, "the joined line changed by " << in_step * 255.0f << " of 255 in a frame");
	CHECK_MESSAGE(most_in >= 0.99f, "the joined line never came in (strongest " << most_in * 255.0f << " of 255)");
	// (and the choice given up by a click on the clear bench: the line's own level, joined_level, which a card's 255 lines cannot hide, falls
	// over frames, no step over 80 of 255, falling only, and is 0 at the end; then the picture, the card out of the way, shows no line)
	REQUIRE_MESSAGE(ui->joined_level_most() >= 0.99f, "the joined line did not stand at full before it was given up (" << ui->joined_level_most() << ")");
	ui->pointer(900.0f, 620.0f, false);
	ui->pointer(900.0f, 620.0f, true);
	ui->pointer(900.0f, 620.0f, false);
	float level = ui->joined_level_most(), out_step = 0.0f, rose = 0.0f;
	int out_frames = 0;
	for (int k = 0; k < 40; ++k) {
		ui->frame(1.0 / 60.0);
		const float now = ui->joined_level_most();
		out_step = std::max(out_step, std::fabs(now - level));
		rose = std::max(rose, now - level);
		out_frames += now > 0.0f ? 1 : 0;
		level = now;
	}
	CHECK_MESSAGE(out_step * 255.0f <= 80.0f, "the joined line's level changed by " << out_step * 255.0f << " of 255 in a frame on its way out");
	CHECK_MESSAGE(rose <= 0.0f, "the joined line's level rose on its way out");
	CHECK_MESSAGE(out_frames >= 3, "the joined line's way out took " << out_frames << " frames");
	CHECK_MESSAGE(level == 0.0f, "the joined line's level is " << level << " after the choice is given up");
	const int ended = line_at_low(256);
	CHECK_MESSAGE(ended == 0, "the joined line stands in the picture after the choice is given up (" << ended << ")");
}

TEST_CASE("tubing ui: laid by clicks at a person's pace: its button, a click in one beaker and one in another (up over both brims, across and down), the last point again; taken back a point at a time and given up by the keys; a click on a laid one and on its \"take off\" takes it off (Stage 97)") {
	std::string why;
	auto ui = Ui::open(bench_of(beaker_at("high", 4, 6, 150) + ", " + beaker_at("low", 10, 8, 60)), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	Lab &l = ui->lab();
	float at_x = 600.0f, at_y = 300.0f;
	// the pointer brought to a place over a third of a second, pressed and let go
	const auto click = [&](const std::string &what) {
		float x = 0, y = 0;
		std::vector<std::array<float, 2>> way; // (Stage 679: by a booknote, where it is in a shut panel)
		REQUIRE_MESSAGE(reach::way_to(*ui, what, at_x, at_y, false, way), what);
		for (const auto &[wx, wy] : way) {
			x = wx, y = wy;
			for (int k = 1; k <= 20; ++k) {
				ui->pointer(at_x + (x - at_x) * static_cast<float>(k) / 20.0f, at_y + (y - at_y) * static_cast<float>(k) / 20.0f, false);
				ui->frame(1.0 / 60.0);
			}
			at_x = x;
			at_y = y;
		}
		ui->pointer(x, y, true);
		for (int k = 0; k < 4; ++k) {
			ui->frame(1.0 / 60.0);
		}
		ui->pointer(x, y, false);
		for (int k = 0; k < 4; ++k) {
			ui->frame(1.0 / 60.0);
		}
	};
	const auto point = [](double x, double z) { return "tubing-point:" + std::to_string(x) + "," + std::to_string(z); };
	const glass::Vessel &g = beaker();
	const Point a = stands(l, "high"), b = stands(l, "low");
	// given up: a point laid, then Escape
	click("tubing:new");
	click(point(a.x, a.z + g.floor + 1.0));
	ui->key(Ui::KeyEscape);
	ui->frame(1.0 / 60.0);
	CHECK(l.view().tubings.empty());
	// laid: in the higher beaker a centimetre over its floor, in the lower one, and that point again
	click("tubing:new");
	click(point(a.x, a.z + g.floor + 1.0));
	click(point(b.x + 10.0, b.z + 20.4)); // (a point by mistake: taken back)
	ui->key(Ui::KeyBackspace);
	ui->key(Ui::KeyBackspace);
	click(point(b.x, b.z + g.floor + 1.0));
	CHECK(l.view().tubings.empty()); // not until its end is clicked again
	click(point(b.x, b.z + g.floor + 1.0));
	const LabView v = l.view();
	REQUIRE(v.tubings.size() == 1);
	const TubingView &t = v.tubings[0];
	CHECK(t.id == "tubing");
	CHECK(t.a.item == index_of(v, "high"));
	CHECK(t.b.item == index_of(v, "low"));
	CHECK(t.a.port_cm == doctest::Approx(1.0).epsilon(0.1)); // (a click is to the pixel: a twelfth of a centimetre)
	REQUIRE(t.path.size() == 4);
	CHECK(t.path[1][0] == doctest::Approx(a.x)); // straight up out of the higher beaker
	CHECK(t.path[1][1] == t.path[2][1]); // across, level
	CHECK(t.path[1][1] >= a.z + g.height + 3.4); // a square at least over the higher brim
	CHECK(std::fmod(t.path[1][1] + 1e-9, 0.5 * glass::square_cm()) < 1e-6); // on the lattice of half squares
	CHECK(t.path[2][0] == doctest::Approx(b.x)); // and down into the lower one
	CHECK(t.bore_mm == doctest::Approx(4.0)); // the stock's
	// (Stage 98) its button pressed again before a point is laid: the wide one, 12 mm of bore; a third time, the stock's
	click("tubing:new");
	click("tubing:new");
	click(point(a.x + 1.702, a.z + g.floor + 2.0));
	click(point(b.x + 1.702, b.z + g.floor + 2.0));
	click(point(b.x + 1.702, b.z + g.floor + 2.0));
	{
		const LabView two = l.view();
		REQUIRE(two.tubings.size() == 2);
		CHECK(two.tubings[1].id == "tubing2");
		CHECK(two.tubings[1].bore_mm == doctest::Approx(12.0));
		CHECK(two.tubings[1].a.item == index_of(two, "high"));
		CHECK(two.tubings[1].b.item == index_of(two, "low"));
	}
	ok(l, R"({"do":"untube","tubing":"tubing2"})");
	// (Stage 100: after the wide one the capillary bores in turn, 2, 1 and 0.5 mm, then the stock's again)
	click("tubing:new");
	for (int again = 0; again < 5; ++again) {
		click("tubing:new");
	}
	click(point(a.x + 1.702, a.z + g.floor + 2.0));
	click(point(b.x + 1.702, b.z + g.floor + 2.0));
	click(point(b.x + 1.702, b.z + g.floor + 2.0));
	REQUIRE(l.view().tubings.size() == 2);
	CHECK(l.view().tubings[1].bore_mm == doctest::Approx(4.0));
	ok(l, R"({"do":"untube","tubing":"tubing2"})");
	// a click on it, and on its button: taken off
	click("tubing:tubing");
	float x = 0, y = 0;
	REQUIRE(reach::locate(*ui, "tubing:tubing:off", x, y));
	click("tubing:tubing:off");
	CHECK(l.view().tubings.empty());
	CHECK_FALSE(ui->locate("tubing:tubing:off", x, y));
	CHECK(l.view().conserved);
}

namespace {

void siphon_done(pupil::Pupil &p) {
	REQUIRE(p.tutorial().state == TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
	CHECK(p.drawn("Tutorial complete"));
	for (const std::string &r : p.tutorial().results) {
		MESSAGE(r);
	}
	// laid by its clicks from the one beaker to the other; the higher one down to its heel, the rest in the lower
	const LabView v = p.ui->lab().view();
	REQUIRE(v.tubings.size() == 1);
	CHECK(v.tubings[0].a.item == index_of(v, "high"));
	CHECK(v.tubings[0].b.item == index_of(v, "low"));
	CHECK(p.item("high").liquid_ml < 40.0);
	CHECK(p.item("low").liquid_ml > 100.0);
}

} // namespace

TEST_CASE("experiment siphon: followed with its own gestures, strict: the tubing laid by clicks, its air drawn out by the syringe on the lower beaker, it runs on by itself to the tubing's end (Stage 97)") {
	pupil::Pupil p("data/benches/siphon.json", "data/tutorials/siphon.json");
	CHECK(pupil::follow_through(p, 1800) > 3);
	siphon_done(p);
}

TEST_CASE("experiment siphon: played as a person plays it, strict, it completes (Stage 97)") {
	pupil::Pupil p("data/benches/siphon.json", "data/tutorials/siphon.json");
	pupil::play_as_person(p, 1800);
	siphon_done(p);
}

TEST_CASE("experiment siphon: followed with its own gestures, free, it completes (Stage 97)") {
	pupil::Pupil p("data/benches/siphon.json", "data/tutorials/siphon.json", false);
	pupil::follow_through(p, 1800);
	siphon_done(p);
}

TEST_CASE("tubing ui: the play a host times (data/plays/siphon.json): the siphon chosen from the experiments' list, its tubing laid by clicks, the syringe put on the lower beaker and pulled, set down again, the siphon running (Stage 97)") {
	pupil::Pupil p; // the demo, as a host opens it
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
	Play play;
	REQUIRE_MESSAGE(Play::read(pupil::read("data/plays/siphon.json"), play, why), why);
	std::string said;
	for (int i = 0; i < 6000 && play.next(*p.ui); ++i) {
		p.ui->frame(1.0 / 60.0);
		if (!p.ui->message().empty() && p.ui->message() != said) {
			said = p.ui->message();
			MESSAGE("at \"" << play.mark() << "\": " << said);
		}
	}
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), "not on the screen when its step came: " << play.missed());
	CHECK_MESSAGE(play.refused().empty(), play.refused());
	CHECK(said.empty()); // nothing refused on the way
	CHECK(p.ui->experiment() == "siphon");
	const LabView v = p.ui->lab().view();
	REQUIRE(v.tubings.size() == 1);
	CHECK(v.tubings[0].liquid_ml > 5.0); // full of the solution
	CHECK(p.item("s").place == "bench"); // the syringe set down again
	CHECK(p.item("low").liquid_ml > 20.0); // and it runs on
	CHECK(p.item("high").liquid_ml < 130.0);
}

TEST_CASE("tubing lab: a tubing of a bore of its own: 12 mm of bore in its glass by the stock's proportions; refused under half a millimetre (Stage 100: capillary tubing; under 2 mm until then) and over 30; a siphon of it started by a syringe's pull runs out in seconds and breaks with each leg's water its own beaker's (Stage 98)") {
	auto l = open(bench_of(beaker_at("high", 4, 6, 150) + ", " + beaker_at("low", 10, 8, 60) +
						   R"(, {"id": "s", "at": [16, 4], "kind": "vessel", "volume_ml": 100, "wall": "glass", "glassware": "gas_syringe", "wall_g": 60, "plunger_ml": 5})"));
	l->set_checking(true);
	std::string wide = siphon_command(*l, "wide", "high", "low");
	wide.insert(wide.size() - 1, R"(,"bore_mm":12)");
	std::string thin = wide, thick = wide;
	// (Stage 100: capillary tubing is laid down to 0.5 mm of bore)
	thin.replace(thin.find("\"bore_mm\":12"), 12, "\"bore_mm\":0.3");
	thick.replace(thick.find("\"bore_mm\":12"), 12, "\"bore_mm\":40");
	CHECK(refused(*l, thin).find("bore from 0.5 to 30 mm") != std::string::npos);
	CHECK(refused(*l, thick).find("bore from 0.5 to 30 mm") != std::string::npos);
	ok(*l, wide);
	const TubingView t = laid(*l, "wide");
	CHECK(t.bore_mm == doctest::Approx(12.0));
	CHECK(t.wall_mm == doctest::Approx(1.5));
	CHECK(t.bend_mm == doctest::Approx(24.0));
	CHECK(t.a.item == index_of(l->view(), "high"));
	CHECK(t.b.item == index_of(l->view(), "low"));
	MESSAGE("a 12 mm siphon of " << t.length_cm << " cm holds " << t.slugs[0].ml << " mL");
	// started by a syringe's pull, as the stock's: a hand pulls faster than a bubble rises in it (9 cm/s), and it fills
	ok(*l, R"({"do":"attach","item":"s","to":"low"})");
	ok(*l, R"({"do":"plunger","item":"s","ml":95})");
	ok(*l, R"({"do":"wait","seconds":3})");
	CHECK(laid(*l, "wide").liquid_ml > 0.95 * t.slugs[0].ml);
	// open, it runs out in a couple of seconds where the stock's 4 mm takes half a minute (nine times the section,
	// and far less friction), down to the tubing's end in the higher beaker; broken, each leg's water is its own
	// beaker's, air between
	ok(*l, R"({"do":"plunger","item":"s","free":true})");
	ok(*l, R"({"do":"detach","item":"s"})");
	ok(*l, R"({"do":"wait","seconds":4})");
	const glass::Vessel &g = beaker();
	const TubingView broken = laid(*l, "wide");
	MESSAGE("broken after 4 s: " << item(*l, "high").liquid_ml << " mL left in the higher beaker, " << item(*l, "low").liquid_ml << " mL in the lower, " << broken.liquid_ml << " mL in the tubing");
	CHECK(item(*l, "high").liquid_ml == doctest::Approx(g.volume_below(g.floor + 1.0)).epsilon(0.03));
	CHECK(item(*l, "low").liquid_ml > 165.0);
	REQUIRE(broken.slugs.size() >= 3);
	CHECK(broken.slugs.front().liquid);
	CHECK(broken.slugs.back().liquid);
	bool air = false;
	for (const TubingView::Slug &slug : broken.slugs) {
		air = air || (!slug.liquid && slug.ml > 0.5 * t.slugs[0].ml);
	}
	CHECK(air);
	CHECK(l->view().conserved);
	CHECK_FALSE(l->failed());
}

TEST_CASE("tubing: flexible tubing hangs between two places by its length: a V under the lower of the two, deeper the nearer they stand; over the floor it lies along it, its slack to both sides; one over the other, a loop to the side; farther apart than it reaches, none (Stage 98)") {
	const double length = 30.0, floor = 0.6;
	const auto path_of = [](const std::vector<Point> &points) { return tubing::plane_path(points, BEND); };
	// two nozzles on a level, 10 cm apart, 30 cm over the floor: a V 15.7 cm deep (its turn at the foot rounded)
	const std::vector<Point> vee = tubing::hanging({ 20, 30 }, { 30, 30 }, length, BEND, floor);
	REQUIRE(vee.size() == 3);
	CHECK(path_of(vee).length() * 100.0 == doctest::Approx(length).epsilon(1e-9));
	CHECK(vee[1].x == doctest::Approx(25.0));
	CHECK(vee[1].z == doctest::Approx(30.0 - 15.73).epsilon(0.01));
	// nearer: deeper; at different heights: under the lower one
	const std::vector<Point> near = tubing::hanging({ 20, 30 }, { 24, 30 }, length, BEND, floor), uneven = tubing::hanging({ 20, 30 }, { 30, 22 }, length, BEND, floor);
	REQUIRE(near.size() == 3);
	REQUIRE(uneven.size() == 3);
	CHECK(near[1].z < vee[1].z);
	CHECK(uneven[1].z < 22.0 - BEND);
	CHECK(path_of(uneven).length() * 100.0 == doctest::Approx(length).epsilon(1e-9));
	// close over the floor: it lies along it, wider than the two stand apart, the same 30 cm
	const std::vector<Point> lying = tubing::hanging({ 20, 6.8 }, { 30, 6.8 }, length, BEND, floor);
	REQUIRE(lying.size() == 4);
	CHECK(path_of(lying).length() * 100.0 == doctest::Approx(length).epsilon(1e-9));
	CHECK(lying[1].z == doctest::Approx(floor));
	CHECK(lying[2].z == doctest::Approx(floor));
	CHECK(lying[1].x < 20.0);
	CHECK(lying[2].x > 30.0);
	CHECK(lying[0] == Point{ 20, 6.8 }); // from the one to the other, as asked
	CHECK(tubing::hanging({ 30, 6.8 }, { 20, 6.8 }, length, BEND, floor).front() == Point{ 30, 6.8 });
	// a little too long to hang clear of the floor: a short stretch of it lies there, its legs slanting in to it
	const std::vector<Point> touching = tubing::hanging({ 20, 13.6 }, { 33.6, 13.6 }, length, BEND, floor);
	REQUIRE(touching.size() == 4);
	CHECK(path_of(touching).length() * 100.0 == doctest::Approx(length).epsilon(1e-9));
	CHECK(touching[1].z == doctest::Approx(floor));
	CHECK(touching[1].x > 20.0);
	CHECK(touching[2].x < 33.6);
	// one over the other: a loop to the side
	const std::vector<Point> over = tubing::hanging({ 20, 30 }, { 20, 20 }, length, BEND, floor);
	REQUIRE(over.size() == 4);
	CHECK(path_of(over).length() * 100.0 == doctest::Approx(length).epsilon(1e-9));
	CHECK(over[1].x < 20.0); // a loop three bends wide under the lower one
	CHECK(over[2].x > 20.0);
	CHECK(over[1].z < 20.0);
	CHECK_FALSE(tubing::crosses_itself(path_of(over), 0.2));
	// it does not reach 31 cm; 29.5 cm it does, all but taut
	CHECK(tubing::hanging({ 20, 30 }, { 51, 30 }, length, BEND, floor).empty());
	const std::vector<Point> taut = tubing::hanging({ 20, 30 }, { 49.5, 30 }, length, BEND, floor);
	REQUIRE(taut.size() == 3);
	CHECK(taut[1].z > 30.0 - 3.5);
	CHECK(path_of(taut).length() * 100.0 == doctest::Approx(length).epsilon(1e-9));
}

TEST_CASE("tubing lab: a hose between two syringes' nozzles is a real tube: 30 cm of it hanging between them with the room's air in it; hung again when a syringe is moved, what lies in it kept; off by itself when a syringe is moved past its reach or put away; taken off, what it holds runs out onto the bench; saved and loaded (Stage 98)") {
	const auto syringe = [](const char *id, int col, int row, double water_g) {
		return std::string(R"({"id": ")") + id + R"(", "at": [)" + std::to_string(col) + ", " + std::to_string(row) + R"(], "kind": "vessel", "volume_ml": 100, "wall": "glass", "glassware": "gas_syringe", "wall_g": 60, "plunger_ml": 50)" +
			   (water_g > 0.0 ? R"(, "contents": {"water": {"g": )" + std::to_string(water_g) + "}}" : std::string()) + "}";
	};
	auto l = open(R"({"format": "chem-bench/2", "grid": [28, 24], "room": {"celsius": 25, "air_mol": 1000}, "items": [)" + syringe("one", 2, 2, 50.3) + ", " + syringe("two", 6, 2, 0.0) + "]}");
	l->set_checking(true);
	ok(*l, R"({"do":"tube","item":"one","to":"two"})");
	{
		const LabView v = l->view();
		REQUIRE(v.tubings.size() == 1);
		const TubingView &t = v.tubings[0];
		CHECK(t.id == "one~two");
		CHECK(t.flexible);
		CHECK(t.from == index_of(v, "one"));
		CHECK(t.to == index_of(v, "two"));
		CHECK(t.a.item == -1); // its ends are on nozzles, in no vessel
		CHECK(t.b.item == -1);
		CHECK(t.length_cm == doctest::Approx(30.0).epsilon(1e-9));
		CHECK(t.bore_mm == doctest::Approx(4.0));
		REQUIRE(t.path.size() == 3); // a V under the two nozzles
		CHECK(t.path[1][1] < t.path[0][1] - 10.0);
		REQUIRE(t.slugs.size() == 1);
		CHECK_FALSE(t.slugs[0].liquid);
		CHECK(item(*l, "one").tube == index_of(v, "two"));
		CHECK(item(*l, "one").sealed);
	}
	// water pushed into it; then a syringe moved a square nearer: hung again, deeper, the same length, its water in it
	ok(*l, R"({"do":"plunger","item":"one","ml":47})");
	ok(*l, R"({"do":"wait","seconds":5})");
	const double held = l->view().tubings[0].liquid_ml;
	CHECK(held > 2.0);
	const double foot = l->view().tubings[0].path[1][1];
	ok(*l, R"({"do":"place","item":"two","at":[5,2]})");
	{
		const TubingView t = l->view().tubings[0];
		CHECK(t.length_cm == doctest::Approx(30.0).epsilon(1e-9));
		CHECK(t.path[1][1] < foot);
		CHECK(t.liquid_ml == doctest::Approx(held).epsilon(1e-6));
	}
	ok(*l, R"({"do":"wait","seconds":2})");
	// saved and loaded with its hose
	std::string why;
	auto again = Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	again->set_checking(true);
	CHECK(again->digest() == l->digest());
	REQUIRE(again->view().tubings.size() == 1);
	CHECK(again->view().tubings[0].flexible);
	ok(*l, R"({"do":"plunger","item":"one","ml":40})");
	ok(*again, R"({"do":"plunger","item":"one","ml":40})");
	ok(*l, R"({"do":"wait","seconds":3})");
	ok(*again, R"({"do":"wait","seconds":3})");
	CHECK(again->digest() == l->digest());
	// moved past its reach: it comes off, what it held on the bench, both nozzles open to the room again
	ok(*l, R"({"do":"plunger","item":"one","free":true})");
	ok(*l, R"({"do":"place","item":"two","at":[20,2]})");
	CHECK(l->view().tubings.empty());
	CHECK(item(*l, "one").tube == -1);
	CHECK(item(*l, "two").tube == -1);
	CHECK_FALSE(item(*l, "one").sealed);
	bool said = false;
	for (const Notice &n : l->view().notices) {
		said = said || n.says.find("the tube came off") != std::string::npos;
	}
	CHECK(said);
	CHECK(l->view().conserved);
	// on again within reach, and put away with a syringe: off again; refused where it does not reach
	CHECK(refused(*l, R"({"do":"tube","item":"one","to":"two"})").find("does not reach") != std::string::npos);
	ok(*l, R"({"do":"place","item":"two","at":[6,2]})");
	ok(*l, R"({"do":"wait","seconds":2})"); // (each back at the room's pressure through its open nozzle)
	ok(*l, R"({"do":"tube","item":"one","to":"two"})");
	REQUIRE(l->view().tubings.size() == 1);
	ok(*l, R"({"do":"trash","item":"two"})");
	CHECK(l->view().tubings.empty());
	ok(*l, R"({"do":"wait","seconds":1})");
	CHECK(l->view().conserved);
	CHECK_FALSE(l->failed());
}
