// What lies in a vessel, at any turn (GAME_SPEC §13, §12.3, Stage 30): levels, the sediment's flat section and
// pile, the vortex's cone, the lip; held to closed forms and to its own invariants (H1, H2).
#include "lab/contents.hpp"
#include "../support/approx.hpp"

#include <doctest/doctest.h>

#include <bit>
#include <cmath>
#include <cstdint>
#include <thread>
#include <vector>

using lab::contents::Lying;
using lab::glass::Vessel;

namespace {

constexpr double PI = 3.14159265358979323846;

// a plain cylinder: a flat floor and an upright wall, no glass to speak of
Vessel cylinder(double radius, double height) {
	Vessel v;
	v.kind = "cylinder";
	v.diameter = 2.0 * radius;
	v.height = height;
	lab::glass::Piece floor, wall;
	floor.a = { 0.0, 0.0 };
	floor.b = { radius, 0.0 };
	wall.a = { radius, 0.0 };
	wall.b = { radius, height };
	v.inside = { floor, wall };
	v.outside = v.inside;
	return v;
}

const Vessel &made(const char *kind, double ml) {
	const Vessel *v = lab::glass::find(kind, ml);
	REQUIRE(v != nullptr);
	return *v;
}

} // namespace

TEST_CASE("contents: upright, a level is the vessel's own; upside down, it lies from the mouth (Stage 30)") {
	for (const auto &[kind, ml] : std::vector<std::pair<const char *, double>>{ { "beaker", 250 }, { "conical_flask", 250 }, { "bottle", 500 } }) {
		const Vessel &v = made(kind, ml);
		CAPTURE(kind);
		for (const double share : { 0.1, 0.4, 0.8 }) {
			const double cm3 = share * v.capacity();
			CHECK(lab::contents::level_of(v, 0.0, cm3) == doctest::Approx(v.level(cm3)).epsilon(1e-9));
			CHECK(lab::contents::below(v, 0.0, v.level(cm3)) == doctest::Approx(cm3).epsilon(1e-9));
			// turned half round, the room's up is the vessel's down: its mouth is at the level -height
			CHECK(lab::contents::level_of(v, PI, cm3) + v.height == doctest::Approx(v.head_inverted(cm3)).epsilon(1e-7));
		}
	}
}

TEST_CASE("contents: a cylinder turned holds under a level what its geometry says: a slant cut, and a hoof (Stage 30)") {
	const Vessel v = cylinder(3.0, 10.0);
	for (const double turn : { 0.2, 0.5, -0.5 }) {
		CAPTURE(turn);
		// a level through the axis at the height 4, cutting neither end: the cylinder under that height
		CHECK(lab::contents::below(v, turn, 4.0 * std::cos(turn)) == doctest::Approx(PI * 9.0 * 4.0).epsilon(1e-6));
		// a level through the middle of the floor: a hoof, two thirds of R^3 times the slant
		CHECK(lab::contents::below(v, turn, 0.0) == doctest::Approx(2.0 / 3.0 * 27.0 * std::tan(std::fabs(turn))).epsilon(1e-5));
	}
	// and the surface of the slant cut is an ellipse: as wide as the cylinder over the cosine, as deep as it is round
	const lab::contents::Cut c = lab::contents::cut(v, 0.5, 4.0 * std::cos(0.5));
	REQUIRE(c.any);
	CHECK(c.half == doctest::Approx(3.0 / std::cos(0.5)).epsilon(1e-4));
	CHECK(c.area == doctest::Approx(PI * 9.0 / std::cos(0.5)).epsilon(2e-3));
	CHECK(c.deep() == doctest::Approx(3.0).epsilon(2e-3));
	CHECK(c.mid_x == testing_support::within(0.0, 1e-4, 1e-9)); // (zero to rounding: Stage 128)
	CHECK(c.mid_y == doctest::Approx(4.0).epsilon(1e-4));
}

TEST_CASE("contents: a level rises with what is held and moves smoothly with the turn (Stage 30)") {
	const Vessel &v = made("conical_flask", 250);
	double before = -1e9;
	for (int i = 1; i <= 20; ++i) {
		const double level = lab::contents::level_of(v, 0.7, v.capacity() * i / 40.0);
		CHECK(level > before);
		before = level;
	}
	// a hundredth of a radian moves the surface's middle by little
	double x = 0.0, y = 0.0;
	for (int i = 0; i <= 150; ++i) {
		const double turn = 0.01 * i;
		const Lying l = lab::contents::lying(v, turn, 80.0, 0.0, 0.0, 1);
		const lab::contents::Cut c = lab::contents::cut(v, turn, l.liquid_level);
		REQUIRE(c.any);
		if (i > 0) {
			CAPTURE(turn);
			CHECK(std::hypot(c.mid_x - x, c.mid_y - y) < 0.25);
		}
		x = c.mid_x;
		y = c.mid_y;
	}
}

TEST_CASE("H1, H2: what lies in a vessel adds up, at any turn: liquid, sediment, a pile no steeper than repose, a vortex within the liquid (Stage 30)") {
	int tried = 0;
	for (const auto &[kind, ml] : std::vector<std::pair<const char *, double>>{ { "beaker", 250 }, { "conical_flask", 250 }, { "bottle", 500 } }) {
		const Vessel &v = made(kind, ml);
		for (const double turn : { 0.0, 0.3, 0.8, 1.3, -0.6 }) {
			for (const double liquid : { 0.0, 0.12, 0.45 }) {
				for (const double solid : { 0.0, 0.004, 0.05 }) {
					for (const double vortex : { 0.0, 0.5, 1.0 }) {
						// (no more than it holds below its lip at this turn: the rest would have poured)
						const double room = lab::contents::held_at(v, turn, 1);
						const double liquid_cm3 = std::min(liquid * v.capacity(), 0.6 * room), solid_cm3 = std::min(solid * v.capacity(), 0.1 * room);
						const Lying l = lab::contents::lying(v, turn, liquid_cm3, solid_cm3, vortex, 1);
						CAPTURE(kind);
						CAPTURE(turn);
						CAPTURE(liquid_cm3);
						CAPTURE(solid_cm3);
						CAPTURE(vortex);
						CHECK(lab::contents::check_H1(v, l, liquid_cm3, solid_cm3) == "");
						CHECK(lab::contents::check_H2(l) == "");
						++tried;
					}
				}
			}
		}
	}
	CHECK(tried == 3 * 5 * 3 * 3 * 3);
	// they fire: a surface a few millimetres too high holds more than there is; a pile twice as high is too steep;
	// a vortex deeper than the liquid
	const Vessel &beaker = made("beaker", 250);
	Lying wrong = lab::contents::lying(beaker, 0.4, 100.0, 5.0, 0.5, 1);
	REQUIRE(lab::contents::check_H1(beaker, wrong, 100.0, 5.0) == "");
	wrong.liquid_level += 0.3;
	CHECK(lab::contents::check_H1(beaker, wrong, 100.0, 5.0).rfind("H1", 0) == 0);
	wrong = lab::contents::lying(beaker, 0.0, 100.0, 40.0, 0.5, 1);
	REQUIRE(lab::contents::check_H2(wrong) == "");
	wrong.pile.height *= 2.0;
	CHECK(lab::contents::check_H2(wrong).rfind("H2", 0) == 0);
	wrong = lab::contents::lying(beaker, 0.0, 100.0, 0.0, 1.0, 1);
	wrong.vortex.height = wrong.depth * 1.1;
	CHECK(lab::contents::check_H2(wrong).rfind("H2", 0) == 0);
}

TEST_CASE("contents: a little powder on a flat floor is a cone at repose on the floor (Stage 473: no longer one across it); more raises a flat section under a pile at repose (Stage 30)") {
	const Vessel &v = made("beaker", 250);
	const Lying little = lab::contents::lying(v, 0.0, 0.0, 1.0, 0.0, 1);
	REQUIRE(little.solid);
	CHECK(little.solid_level - little.lowest < 0.02);
	// (Stage 473: at its repose, its base its height over its slope, within the floor's flat)
	CHECK(little.pile.across < v.radius_inside(v.floor + 0.3 * v.height));
	CHECK(little.pile.height == doctest::Approx(lab::contents::REPOSE * little.pile.across).epsilon(1e-6));
	CHECK(little.pile.volume() == doctest::Approx(1.0 / lab::contents::PACKING).epsilon(0.02));
	const Lying more = lab::contents::lying(v, 0.0, 0.0, 40.0, 0.0, 1);
	CHECK(more.solid_level - more.lowest > 0.5);
	CHECK(more.pile.height == doctest::Approx(lab::contents::REPOSE * std::min(more.pile.across, more.pile.deep)).epsilon(1e-3));
	// turned, it lies in the low corner: its middle off the axis, toward the side turned down
	const Lying turned = lab::contents::lying(v, 0.9, 0.0, 3.0, 0.0, 1);
	CHECK(turned.pile.x > 0.3 * v.radius_inside(v.floor + 0.3 * v.height));
}

TEST_CASE("contents: a sludge of no slope lies level, holding the bulk a pile at repose holds; turned, level in the room (Stage 316)") {
	// (the sixth look: a precipitate's sludge rains onto the whole floor and flows level, not a dry powder's cone)
	const Vessel &v = made("beaker", 250);
	for (double solid : { 1.0, 10.0, 40.0 }) {
		const Lying heap = lab::contents::lying(v, 0.0, 30.0, solid, 0.0, 1);
		const Lying level = lab::contents::lying(v, 0.0, 30.0, solid, 0.0, 1, {}, 0.0);
		REQUIRE(level.solid);
		CHECK(level.pile.height == 0.0);
		CHECK(level.solid_level > heap.solid_level);
		CHECK(lab::contents::below(v, 0.0, level.solid_level) == doctest::Approx(solid / lab::contents::PACKING).epsilon(1e-6));
		CHECK((level.liquid_level > level.solid_level) == (solid / lab::contents::PACKING - solid < 30.0)); // (over it where its pores do not hold all the liquid: a heap's peak may stand out of it, a level sludge does not)
		CHECK(lab::contents::check_H1(v, level, 30.0, solid) == "");
		CHECK(lab::contents::check_H2(level) == "");
	}
	const Lying turned = lab::contents::lying(v, 0.5, 30.0, 10.0, 0.0, 1, {}, 0.0);
	CHECK(turned.pile.height == 0.0);
	CHECK(lab::contents::below(v, 0.5, turned.solid_level) == doctest::Approx(10.0 / lab::contents::PACKING).epsilon(1e-6));
}

TEST_CASE("contents: a small dose is a small cone at its repose, its base its height over its slope; more reaches the walls and is today's flat section and pile (Stage 473)") {
	// (a spatula's few grains lie as a steep little cone where they landed, not one as wide as the floor)
	const Vessel &v = made("beaker", 250);
	const double s = lab::contents::REPOSE, pi = 3.14159265358979323846;
	double half = 0.0;
	for (double solid : { 0.01, 0.1, 0.5 }) {
		CAPTURE(solid);
		const Lying l = lab::contents::lying(v, 0.0, 30.0, solid, 0.0, 1);
		REQUIRE(l.solid);
		REQUIRE(l.pile.height > 0.0);
		const double bulk = solid / lab::contents::PACKING;
		CHECK(l.pile.across == doctest::Approx(l.pile.height / s).epsilon(1e-6)); // (at its repose)
		CHECK(l.pile.deep == doctest::Approx(l.pile.across).epsilon(1e-6)); // (round, upright)
		CHECK(l.pile.height == doctest::Approx(std::cbrt(3.0 * bulk * s * s / pi)).epsilon(5e-3)); // (all of it in the cone, but the floor's thinnest slice)
		CHECK(lab::contents::check_H1(v, l, 30.0, solid) == "");
		half = l.pile.across;
	}
	const Lying wide = lab::contents::lying(v, 0.0, 30.0, 40.0, 0.0, 1);
	CHECK(wide.pile.across > half); // (enough to reach the walls: its base the floor's, as before)
	CHECK(wide.pile.height == doctest::Approx(s * std::min(wide.pile.across, wide.pile.deep)).epsilon(1e-3));
}

TEST_CASE("contents: a pile stands where its grains arrived, its base within the walls; where it stands moves nothing else (Stage 473)") {
	const Vessel &v = made("beaker", 250);
	for (const double solid : { 0.1, 2.0, 40.0 }) {
		CAPTURE(solid);
		const Lying middle = lab::contents::lying(v, 0.0, 30.0, solid, 0.0, 1);
		const double wall = v.radius_inside(middle.solid_level);
		for (const double u : { -1.0, -0.5, 0.5, 1.0 }) {
			CAPTURE(u);
			const Lying off = lab::contents::lying(v, 0.0, 30.0, solid, 0.0, 1, {}, lab::contents::REPOSE, u);
			CHECK(off.pile.height == middle.pile.height);
			CHECK(off.pile.across == middle.pile.across);
			CHECK(off.solid_level == middle.solid_level);
			CHECK(off.liquid_level == middle.liquid_level);
			CHECK(std::fabs(off.pile.x) + off.pile.across <= wall + 1e-6); // (within the walls)
			CHECK(off.pile.x * u >= 0.0); // (toward where it arrived)
			if (middle.pile.across < 0.9 * wall) {
				CHECK(std::fabs(off.pile.x) > 0.0);
			}
		}
	}
}

TEST_CASE("contents: what lies level under a pile raises the pile's floor; the liquid over them stands as before (Stage 473)") {
	const Vessel &v = made("beaker", 250);
	for (const double solid : { 0.5, 4.0 }) { // (piles short of the walls: one that reaches them stands as it would on the floor)
		CAPTURE(solid);
		const Lying heap = lab::contents::lying(v, 0.0, 50.0, solid, 0.0, 1);
		const Lying flat = lab::contents::lying(v, 0.0, 50.0, solid, 0.0, 1, {}, 0.0);
		const Lying all = lab::contents::lying(v, 0.0, 50.0, solid, 0.0, 1, {}, lab::contents::REPOSE, 0.0, solid);
		CHECK(all.pile.height == 0.0); // (all of it level: a sludge's)
		CHECK(all.solid_level == doctest::Approx(flat.solid_level).epsilon(1e-9));
		double was = heap.solid_level, tall = heap.pile.height;
		for (const double share : { 0.25, 0.5, 0.75 }) {
			CAPTURE(share);
			const Lying under = lab::contents::lying(v, 0.0, 50.0, solid, 0.0, 1, {}, lab::contents::REPOSE, 0.0, share * solid);
			CHECK(under.solid_level > was); // (its floor rises)
			CHECK(under.solid_level < flat.solid_level);
			CHECK(under.pile.height < tall); // (less of it heaped)
			CHECK(under.pile.height > 0.0);
			CHECK(under.liquid_level == doctest::Approx(heap.liquid_level).epsilon(1e-4)); // (as much under the liquid)
			was = under.solid_level;
			tall = under.pile.height;
		}
	}
}

TEST_CASE("contents: strata stacked: points heap at their mean place, rain at a slope drapes a pile, a sludge's rain buries it (Stage 473)") {
	using lab::contents::Deposit;
	const Vessel &v = made("beaker", 250);
	const double s = lab::contents::REPOSE;
	// two points: one pile at their volumes' mean place
	const auto two = lab::contents::stack_of(v, { Deposit{ 1.0, -0.5, s, false }, Deposit{ 3.0, 0.5, s, false } });
	CHECK(two.solid_cm3 == doctest::Approx(4.0));
	CHECK(two.level_cm3 == 0.0);
	CHECK(two.apex == doctest::Approx(0.25));
	CHECK(two.slope == s);
	// rain first: level, the point on it
	const auto on = lab::contents::stack_of(v, { Deposit{ 2.0, 0.0, 0.0, true }, Deposit{ 1.0, 0.3, s, false } });
	CHECK(on.level_cm3 == doctest::Approx(2.0));
	CHECK(on.apex == doctest::Approx(0.3));
	// rain at a slope over a pile drapes it: the level takes it, the pile as it was
	const auto draped = lab::contents::stack_of(v, { Deposit{ 1.0, 0.0, s, false }, Deposit{ 2.0, 0.0, s, true } });
	CHECK(draped.level_cm3 == doctest::Approx(2.0));
	// a sludge's rain buries it: the level takes the rain and what of the pile it covers
	const auto buried = lab::contents::stack_of(v, { Deposit{ 1.0, 0.0, s, false }, Deposit{ 2.0, 0.0, 0.0, true } });
	CHECK(buried.level_cm3 > 2.0);
	CHECK(buried.level_cm3 < 3.0);
	CHECK(buried.solid_cm3 == doctest::Approx(3.0));
	const auto deep = lab::contents::stack_of(v, { Deposit{ 0.1, 0.0, s, false }, Deposit{ 40.0, 0.0, 0.0, true } });
	CHECK(deep.level_cm3 == doctest::Approx(40.1)); // (all of it under)
	CHECK(deep.slope == 0.0);
	// none
	CHECK(lab::contents::stack_of(v, {}).solid_cm3 == 0.0);
}

TEST_CASE("contents: the more a vessel is turned the less it holds below its lip, to nothing at its full tilt; the liquid stands over the lip when there is more (Stage 30)") {
	for (const auto &[kind, ml] : std::vector<std::pair<const char *, double>>{ { "beaker", 250 }, { "conical_flask", 250 }, { "bottle", 500 } }) {
		const Vessel &v = made(kind, ml);
		CAPTURE(kind);
		const double full = lab::contents::full_tilt(v, 1);
		CHECK(full > 1.2);
		CHECK(full < 3.1);
		double before = lab::contents::held_at(v, 0.0, 1);
		CHECK(before == doctest::Approx(v.capacity()).epsilon(1e-6));
		for (int i = 1; i <= 10; ++i) {
			const double held = lab::contents::held_at(v, full * i / 10.0, 1);
			CHECK(held <= before + 1e-9);
			before = held;
		}
		CHECK(before < 1e-6 * v.capacity());
		// poured to the left, the mirror of it
		CHECK(lab::contents::full_tilt(v, -1) == doctest::Approx(-full).epsilon(1e-9));
		CHECK(lab::contents::held_at(v, -0.7, -1) == doctest::Approx(lab::contents::held_at(v, 0.7, 1)).epsilon(1e-9));
		// at a turn that holds half of what is in it, the rest stands over the lip
		const double cm3 = 0.5 * v.capacity();
		double lo = 0.0, hi = full;
		for (int i = 0; i < 40; ++i) {
			const double mid = 0.5 * (lo + hi);
			(lab::contents::held_at(v, mid, 1) > 0.5 * cm3 ? lo : hi) = mid;
		}
		CHECK(lab::contents::lying(v, hi, cm3, 0.0, 0.0, 1).head > 0.0);
		CHECK(lab::contents::lying(v, 0.2 * hi, 0.2 * cm3, 0.0, 0.0, 1).head < 0.0);
	}
}

TEST_CASE("contents: a vortex is a cone of the liquid's own proportions, the cube of its share of the largest that fits; the liquid stands higher round it (Stage 30)") {
	const Vessel &v = made("beaker", 250);
	const Lying still = lab::contents::lying(v, 0.0, 150.0, 0.0, 0.0, 1);
	const Lying half = lab::contents::lying(v, 0.0, 150.0, 0.0, 0.5, 1);
	const Lying whole = lab::contents::lying(v, 0.0, 150.0, 0.0, 1.0, 1);
	CHECK(still.vortex.height == 0.0);
	CHECK(half.liquid_level > still.liquid_level);
	CHECK(whole.liquid_level > half.liquid_level);
	// its volume: the surface's area times the depth under its middle, over three, times the share cubed
	CHECK(half.vortex.volume() == doctest::Approx(0.125 * half.surface_area * half.depth / 3.0).epsilon(1e-6));
	CHECK(whole.vortex.height == doctest::Approx(whole.depth).epsilon(1e-9));
	CHECK(whole.vortex.across == doctest::Approx(v.radius_inside(whole.liquid_level)).epsilon(5e-3));
	// what the liquid rose by is the vortex's volume over the surface: a third of the depth, for the whole one
	CHECK(whole.liquid_level - still.liquid_level == doctest::Approx(whole.depth / 3.0).epsilon(0.03));
}

TEST_CASE("contents: upside down, the liquid stands over the mouth as the Stage 27 head says: half a turn of the one model is the placed pour's geometry (Stage 30)") {
	constexpr double HALF_TURN = 3.14159265358979323846;
	for (const char *kind : { "beaker", "conical_flask", "bottle" }) {
		const lab::glass::Vessel *g = lab::glass::find(kind, kind == std::string("bottle") ? 500.0 : 250.0);
		REQUIRE(g != nullptr);
		for (const double share : { 0.05, 0.3, 0.6, 0.9 }) {
			const double cm3 = share * g->capacity();
			const lab::contents::Lying l = lab::contents::lying(*g, HALF_TURN, cm3, 0.0, 0.0, 1);
			CAPTURE(kind);
			CAPTURE(share);
			CHECK(l.head == doctest::Approx(g->head_inverted(cm3)).epsilon(2e-3));
		}
	}
}

TEST_CASE("contents: a pour by hand's table says of a vessel of liquid what its lying does: how far it stands over the lip, and what the vessel holds below it (Stage 33)") {
	double worst = 0.0;
	int asked = 0;
	for (const char *kind : { "beaker", "conical_flask", "bottle" }) {
		const lab::glass::Vessel *g = lab::glass::find(kind, kind == std::string("bottle") ? 500.0 : 250.0);
		REQUIRE(g != nullptr);
		const double full = lab::contents::full_tilt(*g, 1);
		for (int k = 1; k <= 9; ++k) {
			const double turn = full * k / 10.0;
			for (const double share : { 0.02, 0.1, 0.3, 0.5, 0.8, 0.97 }) {
				const double liquid = share * g->capacity();
				const lab::contents::Lying l = lab::contents::lying(*g, turn, liquid, 0.0, 0.0, 1);
				const lab::contents::PlainPour p = lab::contents::plain_pour(*g, turn, liquid, 1);
				CAPTURE(kind);
				CAPTURE(turn);
				CAPTURE(share);
				CHECK(std::fabs(p.head - l.head) < 1e-4); // (a thousandth of a millimetre)
				CHECK(std::fabs(p.lip_holds - lab::contents::held_at(*g, turn, 1)) < 1e-9 * g->capacity());
				CHECK(p.brim == doctest::Approx(std::fabs(l.lip_x)));
				worst = std::max(worst, std::fabs(p.head - l.head));
				++asked;
			}
		}
	}
	MESSAGE(asked << " vessels, turns and fills: the table's level within " << worst * 1e4 << " thousandths of a millimetre of lying's");
}

TEST_CASE("contents: a pour by hand's table finds a level's volume when it is first asked: the answer is the whole table's, bit for bit, in whatever order the fills come, and a tilt asked once finds a dozen of its 129 (Stage 528)") {
	int asked = 0;
	unsigned long long most = 0;
	for (const char *kind : { "beaker", "conical_flask", "bottle" }) {
		const lab::glass::Vessel *g = lab::glass::find(kind, kind == std::string("bottle") ? 500.0 : 250.0);
		REQUIRE(g != nullptr);
		const double full = lab::contents::full_tilt(*g, 1);
		for (int k = 1; k <= 9; ++k) {
			// (a tilt no other case asks, so its table is this one's)
			const double turn = full * (k / 10.0 + 0.00528);
			std::vector<lab::contents::PlainPour> found;
			const std::vector<double> shares = { 0.5, 0.02, 0.97, 0.3, 1.0, 0.8, 0.1, 0.0 };
			for (const double share : shares) {
				const unsigned long long was = lab::contents::pour_levels_filled();
				found.push_back(lab::contents::plain_pour(*g, turn, share * g->capacity(), 1));
				most = std::max(most, lab::contents::pour_levels_filled() - was);
			}
			for (size_t i = 0; i < shares.size(); ++i) {
				const lab::contents::PlainPour w = lab::contents::plain_pour(*g, turn, shares[i] * g->capacity(), 1, true);
				CAPTURE(kind);
				CAPTURE(turn);
				CAPTURE(shares[i]);
				CHECK(found[i].head == w.head);
				CHECK(found[i].lip_holds == w.lip_holds);
				CHECK(found[i].brim == w.brim);
				++asked;
			}
		}
	}
	MESSAGE(asked << " fills, at most " << most << " levels found for one");
	CHECK(most <= 14);
}

namespace {

// a Lying's numbers, every one (its padding aside): what two answers are held to, bit for bit
std::vector<double> numbers(const Lying &l) {
	std::vector<double> out{ l.turn, l.up_x, l.up_y, l.lowest, l.highest, l.solid ? 1.0 : 0.0, l.solid_level, l.liquid ? 1.0 : 0.0, l.liquid_level, l.surface_area, l.depth,
		l.pooled ? 1.0 : 0.0, l.sliding ? 1.0 : 0.0, l.foot_x, l.foot_y, l.foot_across, l.foot_deep, l.sole_turn, l.sole_level, l.sole_middle, l.sole_less, l.lip_x, l.lip_y, l.tip_x,
		l.tip_y, l.lip_level, l.head, l.solid_head };
	for (const lab::contents::Cone *c : { &l.pile, &l.vortex }) {
		out.insert(out.end(), { c->height, c->x, c->y, c->across, c->deep });
	}
	for (const lab::surface::Arc *a : { &l.edge_lo, &l.edge_hi, &l.wall_lo, &l.wall_hi }) {
		out.insert(out.end(), { a->height, a->width });
	}
	return out;
}

// what lying answers on a thread that has asked nothing before: none of its kept answers
Lying fresh(const Vessel &v, double turn, double liquid, double solid, double vortex, int side, const lab::surface::Liquid &of) {
	Lying out;
	std::thread([&] { out = lab::contents::lying(v, turn, liquid, solid, vortex, side, of); }).join();
	return out;
}

} // namespace

TEST_CASE("lying: answers kept for several vessels asked in turn are each the answer asked afresh, bit for bit, and a lip a stream runs over is another question (Stage 312)") {
	struct Asked {
		const Vessel *v;
		double turn, liquid, solid, vortex;
		int side;
		lab::surface::Liquid of;
	};
	const Vessel &beaker = made("beaker", 250.0), &flask = made("conical_flask", 250.0), &tall = made("measuring_cylinder", 100.0);
	const lab::surface::Liquid water{ 0.27, 0.9, 0.5, false };
	lab::surface::Liquid running = water;
	running.runs = true;
	// a bench's vessels asked as a frame asks them, each again on the next frame, one of them changed; then a turned
	// beaker's question with a stream over its lip, and again without
	std::vector<Asked> asked;
	for (int frame = 0; frame < 3; ++frame) {
		asked.push_back({ &beaker, 0.0, 120.0 + frame, 4.0, 0.0, 0, water });
		asked.push_back({ &flask, 0.0, 80.0, 0.0, 0.3, 0, water });
		asked.push_back({ &tall, 0.4, 40.0, 1.0, 0.0, 1, water });
		asked.push_back({ &beaker, 1.1, 60.0, 0.0, 0.0, 1, water });
	}
	asked.push_back({ &beaker, 1.1, 60.0, 0.0, 0.0, 1, running });
	asked.push_back({ &beaker, 1.1, 60.0, 0.0, 0.0, 1, water });
	for (size_t k = 0; k < asked.size(); ++k) {
		const Asked &a = asked[k];
		CAPTURE(k);
		const Lying kept = lab::contents::lying(*a.v, a.turn, a.liquid, a.solid, a.vortex, a.side, a.of);
		CHECK(numbers(kept) == numbers(fresh(*a.v, a.turn, a.liquid, a.solid, a.vortex, a.side, a.of)));
	}
	// (the last two questions differ by the stream alone, and so do their answers: a kept answer not asked by it would
	// have been the other's)
	CHECK(numbers(fresh(beaker, 1.1, 60.0, 0.0, 0.0, 1, running)) != numbers(fresh(beaker, 1.1, 60.0, 0.0, 0.0, 1, water)));
}

TEST_CASE("contents: an upright vessel's level line read once is its every point read, bit for bit, in every piece of glass (Stage 412)") {
	// (the sediment's search cuts an upright vessel hundreds of times a frame: its line's radius is read once and its
	// inside found by halving, where the walk read each of 385 points; the shortcut is held to the walk at every level)
	const auto bits = [](double d) { return std::bit_cast<uint64_t>(d); };
	int cuts = 0, inside = 0;
	for (const lab::glass::Offer &o : lab::glass::offered()) {
		for (const double ml : o.ml) {
			const Vessel *g = lab::glass::find(o.kind, ml);
			REQUIRE(g != nullptr);
			for (const double turn : { 0.0, -0.0 }) {
				for (int i = -2; i <= 202; ++i) {
					const double level = g->floor + (g->height - g->floor) * i / 200.0;
					CAPTURE(o.kind);
					CAPTURE(ml);
					CAPTURE(level);
					const lab::contents::Cut once = lab::contents::cut(*g, turn, level), walked = lab::contents::cut(*g, turn, level, true);
					++cuts;
					inside += walked.any ? 1 : 0;
					REQUIRE(once.any == walked.any);
					CHECK(bits(once.x0) == bits(walked.x0));
					CHECK(bits(once.y0) == bits(walked.y0));
					CHECK(bits(once.x1) == bits(walked.x1));
					CHECK(bits(once.y1) == bits(walked.y1));
					CHECK(bits(once.mid_x) == bits(walked.mid_x));
					CHECK(bits(once.mid_y) == bits(walked.mid_y));
					CHECK(bits(once.half) == bits(walked.half));
					CHECK(bits(once.area) == bits(walked.area));
				}
			}
		}
	}
	CHECK(cuts > 1000);
	CHECK(inside > cuts / 2); // (most levels are within the glass: the shortcut is held where it finds a stretch)
}

TEST_CASE("contents: a turned vessel's level line walked where it can be inside is the whole line walked, bit for bit, in every piece of glass (Stage 528)") {
	const auto bits = [](double d) { return std::bit_cast<uint64_t>(d); };
	int cuts = 0, inside = 0;
	for (const lab::glass::Offer &o : lab::glass::offered()) {
		const Vessel *g = lab::glass::find(o.kind, o.ml.front());
		REQUIRE(g != nullptr);
		// (a hair off upright, off lying flat and off upside down too: there one of the line's bounds is nearly none)
		for (const double turn : { 1.0e-12, 1.0e-7, 0.01, 0.4, -0.9, 1.3, 1.5707963267948966, -1.5707963, 2.2, 3.1415926, -3.0 }) {
			const Lying l = lab::contents::lying(*g, turn, 0.0, 0.0, 0.0, 1);
			for (int i = -2; i <= 62; ++i) {
				const double level = l.lowest + (l.highest - l.lowest) * i / 60.0;
				CAPTURE(o.kind);
				CAPTURE(turn);
				CAPTURE(level);
				const lab::contents::Cut near = lab::contents::cut(*g, turn, level), walked = lab::contents::cut(*g, turn, level, true);
				++cuts;
				inside += walked.any ? 1 : 0;
				REQUIRE(near.any == walked.any);
				const bool same = bits(near.x0) == bits(walked.x0) && bits(near.y0) == bits(walked.y0) && bits(near.x1) == bits(walked.x1) && bits(near.y1) == bits(walked.y1) &&
						bits(near.mid_x) == bits(walked.mid_x) && bits(near.mid_y) == bits(walked.mid_y) && bits(near.half) == bits(walked.half) && bits(near.area) == bits(walked.area);
				CHECK(same);
			}
		}
	}
	MESSAGE(cuts << " cuts, " << inside << " with a stretch inside");
	CHECK(inside > cuts / 2);
}

TEST_CASE("contents: a sediment's heaps are found as they are asked: more and less of it at one tilt, in any order, each lie as on a thread that kept nothing (Stage 528)") {
	for (const char *kind : { "beaker", "conical_flask", "bottle" }) {
		const Vessel *g = lab::glass::find(kind, kind == std::string("bottle") ? 500.0 : 250.0);
		REQUIRE(g != nullptr);
		for (const double turn : { 0.0, 0.528, -1.1, 1.9 }) {
			for (const double share : { 0.3, 0.001, 0.9, 0.05, 0.6, 0.01, 1.2 }) {
				CAPTURE(kind);
				CAPTURE(turn);
				CAPTURE(share);
				const double solid = share * lab::contents::PACKING * g->capacity();
				const Lying kept = lab::contents::lying(*g, turn, 0.4 * g->capacity(), solid, 0.0, 1);
				CHECK(numbers(kept) == numbers(fresh(*g, turn, 0.4 * g->capacity(), solid, 0.0, 1, {})));
			}
		}
	}
}
