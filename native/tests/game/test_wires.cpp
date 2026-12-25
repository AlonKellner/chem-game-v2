// Wires on the bench (GAME_SPEC §13 Wires, §12.3, §18 WR1; Stage 1494, docs/TDD_1494_WIRES.md): every wire routed in
// runs at multiples of 45 degrees round what stands by a margin, through a player's vias; crossings a layer apart; a
// change of route drawn over frames (SM1); a lead's colour by its meaning; a sensor's probe on a wall, tilted to it.
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/wires.hpp"
#include "chem/math.hpp"
#include "chem/optics.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <set>
#include <string>
#include <vector>

using namespace lab;
using wires::Box;
using wires::End;
using wires::Heading;
using wires::Point;
using wires::Route;

namespace {

// the router's knobs for its geometry's tests, apart from the data's (whose own test is below)
wires::Knobs test_knobs() {
	wires::Knobs k;
	k.pitch_cm = 0.5;
	k.margin_cm = 1.0;
	k.stub_cm = 1.0;
	k.straight = 10;
	k.diagonal = 14;
	k.turn = 3;
	k.shown_s = 0.3;
	return k;
}

// a beaker's outline standing between two terminals: 7 cm wide, 9.5 tall, its foot on the bench
constexpr Box BEAKER{ 10.0, 0.0, 17.0, 9.5 };

double highest(const Route &r) {
	double z = -1e9;
	for (const Point &p : r.corners) {
		z = std::max(z, p.z);
	}
	return z;
}

// the least distance from p to any segment of the corners
double off(const std::vector<Point> &corners, const Point &p) {
	double best = 1e9;
	for (size_t i = 0; i + 1 < corners.size(); ++i) {
		const Point a = corners[i], b = corners[i + 1];
		const double ux = b.x - a.x, uz = b.z - a.z, uu = ux * ux + uz * uz;
		const double t = uu > 0.0 ? std::clamp(((p.x - a.x) * ux + (p.z - a.z) * uz) / uu, 0.0, 1.0) : 0.0;
		best = std::min(best, chem::portable::hypot(p.x - (a.x + t * ux), p.z - (a.z + t * uz)));
	}
	return best;
}

double length(const std::vector<Point> &corners) {
	double s = 0.0;
	for (size_t i = 0; i + 1 < corners.size(); ++i) {
		s += chem::portable::hypot(corners[i + 1].x - corners[i].x, corners[i + 1].z - corners[i].z);
	}
	return s;
}

} // namespace

TEST_CASE("wires: a routed wire's runs are each at a multiple of 45 degrees and keep the margin from every standing body: from a jack on the bench's left to a rod's clip on its right, round the beaker between (Stage 1494)") {
	const wires::Knobs k = test_knobs();
	const End a{ Point{ 4.0, 3.0 }, Heading::E }, b{ Point{ 24.0, 12.0 }, Heading::N };
	const std::array<Box, 1> standing{ BEAKER };
	const Route r = wires::route(a, b, standing, {}, k);
	REQUIRE(r.found);
	REQUIRE(r.corners.size() >= 2);
	CHECK(r.corners.front() == a.at);
	CHECK(r.corners.back() == b.at);
	CHECK(wires::octilinear(r, 1e-9));
	CHECK(wires::clearance(r, standing, k.stub_cm) >= k.margin_cm - 1e-9);
	CHECK(highest(r) >= BEAKER.z1 + k.margin_cm - 1e-9); // (over the beaker: the bench is its floor, so not under it)
	CHECK(wires::check_WR1(std::span<const Route>(&r, 1), standing, k).empty());
}

TEST_CASE("wires: a route is the same asked twice and with its boxes in another order; with nothing between two level ends facing each other it is one straight run (Stage 1494)") {
	const wires::Knobs k = test_knobs();
	const End a{ Point{ 4.0, 3.0 }, Heading::E }, b{ Point{ 30.0, 3.0 }, Heading::W };
	const std::array<Box, 2> two{ BEAKER, Box{ 20.0, 0.0, 26.0, 6.0 } };
	const std::array<Box, 2> turned{ two[1], two[0] };
	const Route once = wires::route(a, b, two, {}, k), again = wires::route(a, b, two, {}, k), other = wires::route(a, b, turned, {}, k);
	REQUIRE(once.found);
	CHECK(once.corners == again.corners);
	CHECK(once.corners == other.corners);
	const Route open = wires::route(a, b, {}, {}, k);
	REQUIRE(open.found);
	CHECK(open.corners == std::vector<Point>{ a.at, b.at });
	CHECK(open.length_cm() == doctest::Approx(26.0));
}

TEST_CASE("wires: through a player's via in order; a via within a box's margin is taken at the nearest place clear of it, not refused (Stage 1494)") {
	const wires::Knobs k = test_knobs();
	const End a{ Point{ 4.0, 3.0 }, Heading::E }, b{ Point{ 24.0, 3.0 }, Heading::W };
	const std::array<Box, 1> standing{ BEAKER };
	const std::array<Point, 1> high{ Point{ 13.5, 16.0 } };
	const Route r = wires::route(a, b, standing, high, k);
	REQUIRE(r.found);
	CHECK(off(r.corners, high[0]) < 1e-9);
	CHECK(wires::octilinear(r, 1e-9));
	const std::array<Point, 1> in_margin{ Point{ 13.5, BEAKER.z1 + 0.4 } }; // (0.4 cm over its top: within the 1 cm margin)
	const Route moved = wires::route(a, b, standing, in_margin, k);
	REQUIRE(moved.found);
	CHECK(off(moved.corners, in_margin[0]) <= k.margin_cm + k.pitch_cm);
	CHECK(wires::clearance(moved, standing, k.stub_cm) >= k.margin_cm - 1e-9);
}

TEST_CASE("wires: WR1: holds of routes found clear; fires on a corner moved into a body's margin, on a run off the 45 degrees, and on a route not found (Stage 1494)") {
	const wires::Knobs k = test_knobs();
	const End a{ Point{ 4.0, 3.0 }, Heading::E }, b{ Point{ 24.0, 12.0 }, Heading::N };
	const std::array<Box, 1> standing{ BEAKER };
	Route r = wires::route(a, b, standing, {}, k);
	REQUIRE(r.found);
	REQUIRE(r.corners.size() >= 3);
	REQUIRE(wires::check_WR1(std::span<const Route>(&r, 1), standing, k).empty());
	Route into = r; // a corner within the beaker's margin
	into.corners[into.corners.size() / 2] = Point{ 13.5, BEAKER.z1 + 0.2 };
	CHECK(!wires::check_WR1(std::span<const Route>(&into, 1), standing, k).empty());
	Route aslant = wires::route(a, b, {}, {}, k); // a run at no multiple of 45 degrees
	aslant.corners = { a.at, Point{ 5.0, 3.0 }, Point{ 23.0, 11.0 }, b.at };
	CHECK(!wires::octilinear(aslant, 1e-6));
	CHECK(!wires::check_WR1(std::span<const Route>(&aslant, 1), {}, k).empty());
	const std::array<Box, 1> walled{ Box{ 0.0, 0.0, 50.0, 40.0 } }; // (an end shut in: no route)
	const Route none = wires::route(End{ Point{ 25.0, 20.0 }, Heading::N }, b, walled, {}, k);
	CHECK(!none.found);
	CHECK(!wires::check_WR1(std::span<const Route>(&none, 1), walled, k).empty());
}

TEST_CASE("wires: crossings: two routes that cross as an X cross once, the later laid over; their layers are the lowest free, in the order laid, and one that crosses nothing is in the bench's plane (Stage 1494)") {
	Route one, two, apart;
	one.found = two.found = apart.found = true;
	one.corners = { Point{ 0.0, 0.0 }, Point{ 10.0, 10.0 } };
	two.corners = { Point{ 0.0, 10.0 }, Point{ 10.0, 0.0 } };
	apart.corners = { Point{ 20.0, 0.0 }, Point{ 30.0, 0.0 } };
	const std::array<Route, 3> laid{ one, two, apart };
	const std::vector<wires::Crossing> met = wires::crossings(laid);
	REQUIRE(met.size() == 1);
	CHECK(met[0].over == 1);
	CHECK(met[0].under == 0);
	CHECK(met[0].at.x == doctest::Approx(5.0));
	CHECK(met[0].at.z == doctest::Approx(5.0));
	CHECK(wires::layers(laid) == std::vector<int>{ wires::FIRST_LAYER, wires::FIRST_LAYER + 1, 0 });
}

TEST_CASE("wires: SM1: a change of route is drawn over frames: grown from its first end by its share of length, blended from what was drawn, its share smooth over its time and never more than a tenth in a frame at 60 Hz (Stage 1494)") {
	const std::vector<Point> was{ Point{ 0.0, 0.0 }, Point{ 10.0, 0.0 } }, now{ Point{ 0.0, 0.0 }, Point{ 0.0, 5.0 }, Point{ 10.0, 5.0 }, Point{ 10.0, 0.0 } };
	const std::vector<Point> half = wires::grown(now, 0.5);
	CHECK(length(half) == doctest::Approx(0.5 * length(now)));
	CHECK(half.front() == now.front());
	CHECK(length(wires::grown(now, 0.0)) == doctest::Approx(0.0));
	const int n = 32;
	const std::vector<Point> b0 = wires::blend(was, now, 0.0, n), b1 = wires::blend(was, now, 1.0, n), bh = wires::blend(was, now, 0.5, n);
	REQUIRE(b0.size() == static_cast<size_t>(n));
	REQUIRE(b1.size() == static_cast<size_t>(n));
	REQUIRE(bh.size() == static_cast<size_t>(n));
	for (int i = 0; i < n; ++i) {
		CAPTURE(i);
		CHECK(off(was, b0[static_cast<size_t>(i)]) < 1e-9); // (all on what was drawn)
		CHECK(off(now, b1[static_cast<size_t>(i)]) < 1e-9); // (all on what is routed)
		const Point &p = bh[static_cast<size_t>(i)], &p0 = b0[static_cast<size_t>(i)], &p1 = b1[static_cast<size_t>(i)];
		CHECK(p.x == doctest::Approx(0.5 * (p0.x + p1.x)));
		CHECK(p.z == doctest::Approx(0.5 * (p0.z + p1.z)));
	}
	CHECK(wires::shown_share(0.0) == doctest::Approx(0.0));
	CHECK(wires::shown_share(60.0) == doctest::Approx(1.0));
	double before = 0.0;
	for (int f = 1; f <= 120; ++f) {
		const double s = wires::shown_share(f / 60.0);
		CAPTURE(f);
		CHECK(s >= before);
		CHECK(s - before <= 0.1);
		before = s;
	}
}

TEST_CASE("wires: the router's knobs are the data's: a positive pitch, margin and stub, a diagonal's cost within 1 % of a straight's times the root of two, a change drawn over a positive time (Stage 1494)") {
	const wires::Knobs &k = wires::knobs();
	CHECK(k.pitch_cm > 0.0);
	CHECK(k.margin_cm > 0.0);
	CHECK(k.stub_cm > 0.0);
	REQUIRE(k.straight > 0);
	CHECK(static_cast<double>(k.diagonal) / k.straight == doctest::Approx(1.41421356).epsilon(0.01));
	CHECK(k.turn > 0);
	CHECK(k.shown_s > 0.0);
}

TEST_CASE("wires: a lead's colour by its meaning: a red jack's end positive, a black jack's negative; each meaning its own insulation, each a plastic of the long-wave table (Stage 1494)") {
	CHECK(wires::lead_meaning("copper1", "meter.v") == wires::Meaning::Positive);
	CHECK(wires::lead_meaning("meter.a", "r.b") == wires::Meaning::Positive);
	CHECK(wires::lead_meaning("psu.pos", "zinc") == wires::Meaning::Positive);
	CHECK(wires::lead_meaning("led.anode", "copper1") == wires::Meaning::Positive);
	CHECK(wires::lead_meaning("zinc1", "meter.com") == wires::Meaning::Negative);
	CHECK(wires::lead_meaning("led.cathode", "zinc1") == wires::Meaning::Negative);
	std::set<std::string> seen;
	for (const wires::Meaning m : { wires::Meaning::Positive, wires::Meaning::Negative, wires::Meaning::Ground, wires::Meaning::Signal, wires::Meaning::Sensor }) {
		const std::string s = wires::surface(m);
		CAPTURE(s);
		CHECK(seen.insert(s).second);
		CHECK(chem::optics::lwir_emissivity(s).value_or(-1.0) == 0.95); // (Fluke's: plastic, opaque)
	}
	CHECK(std::string(wires::surface(wires::Meaning::Positive)) == "lead_red"); // (Stage 110's, kept)
	CHECK(std::string(wires::surface(wires::Meaning::Negative)) == "lead_black");
}

TEST_CASE("wires: a sensor's probe on a vessel's wall: on its outside at the height asked, tilted to the wall's slope there; a conical flask's leans in, a beaker's stands upright (Stage 1494)") {
	const glass::Vessel *flask = glass::find("conical_flask", 250), *beaker = glass::find("beaker", 250);
	REQUIRE(flask != nullptr);
	REQUIRE(beaker != nullptr);
	for (const glass::Vessel *v : { flask, beaker }) {
		const double h = 0.4 * v->height, d = 0.05;
		const wires::Probe p = wires::on_wall(*v, h);
		CAPTURE(v->kind);
		CHECK(p.y_cm == doctest::Approx(h));
		CHECK(p.r_cm == doctest::Approx(v->radius_outside(h)));
		const double slope = (v->radius_outside(h + d) - v->radius_outside(h - d)) / (2.0 * d);
		CHECK(p.tilt == doctest::Approx(chem::portable::atan(slope)).epsilon(1e-3));
	}
	CHECK(wires::on_wall(*flask, 0.4 * flask->height).tilt < -0.2); // (its wall leans in: the probe with it)
	CHECK(std::abs(wires::on_wall(*beaker, 0.4 * beaker->height).tilt) < 0.05);
}

// ---- the lab: a lead's vias, the player's adjustment, saved with it

namespace {

std::unique_ptr<lab::Lab> battery() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/benches/battery.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

} // namespace

TEST_CASE("wires lab: a lead's route set by the player (route, its vias in cm) is saved with it and loaded the same; set to none it is routed by itself again and saves as before; a lead off takes its vias with it (Stage 1494)") {
	auto l = battery();
	ok(*l, R"({"do": "stand", "item": "zinc1", "in": "pot1"})");
	ok(*l, R"({"do": "stand", "item": "copper1", "in": "pot1"})");
	ok(*l, R"({"do": "lead", "a": "copper1", "b": "meter.v"})");
	const std::string before = l->save();
	ok(*l, R"({"do": "route", "a": "copper1", "b": "meter.v", "via": [[40.0, 30.0]]})");
	const std::string with = l->save();
	CHECK(with.find("\"via\"") != std::string::npos);
	std::string why;
	auto again = lab::Lab::load(with, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->save() == with);
	CHECK(again->digest() == l->digest());
	ok(*l, R"({"do": "route", "a": "copper1", "b": "meter.v", "via": []})");
	CHECK(l->save() == before);
	ok(*l, R"({"do": "route", "a": "copper1", "b": "meter.v", "via": [[40.0, 30.0]]})");
	ok(*l, R"({"do": "unlead", "a": "copper1", "b": "meter.v"})");
	CHECK(l->save().find("\"via\"") == std::string::npos);
	CHECK(!l->command(R"({"do": "route", "a": "copper1", "b": "meter.v", "via": [[40.0, 30.0]]})", why)); // (no such lead)
	MESSAGE("refused: ", why);
}
