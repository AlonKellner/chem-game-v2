// A liquid's surface as a shape (GAME_SPEC §11, Stage 165; lab/surface.hpp): the edge's height held to Laplace's
// equation integrated step by step, its arc and what it adds to a volume to their sums, a pool to a sphere's cap.
#include "lab/surface.hpp"

#include "chem/builtin_ids.hpp"
#include "chem/quantity.hpp"
#include "chem/species.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace S = lab::surface;

namespace {

constexpr double PI = 3.14159265358979323846;

// Laplace's equation for a long edge, by its arc length s: the surface's inclination psi turns as its height z
// over its level, d psi / d s = z / l^2, and it runs d z / d s = sin psi. From far out, where it is level and
// z grows as exp(s / l), to the inclination asked: the height it stands at there (Runge and Kutta's fourth order).
double climbed(double length, double psi_asked) {
	double z = 1e-9 * length, psi = z / length;
	const double ds = 1e-4 * length;
	const auto dz = [](double p) { return std::sin(p); };
	const auto dpsi = [&](double h) { return h / (length * length); };
	for (int i = 0; i < 100000000 && psi < psi_asked; ++i) {
		const double z1 = dz(psi), p1 = dpsi(z);
		const double z2 = dz(psi + 0.5 * ds * p1), p2 = dpsi(z + 0.5 * ds * z1);
		const double z3 = dz(psi + 0.5 * ds * p2), p3 = dpsi(z + 0.5 * ds * z2);
		const double z4 = dz(psi + ds * p3), p4 = dpsi(z + ds * z3);
		const double z_next = z + ds * (z1 + 2.0 * z2 + 2.0 * z3 + z4) / 6.0, psi_next = psi + ds * (p1 + 2.0 * p2 + 2.0 * p3 + p4) / 6.0;
		if (psi_next >= psi_asked) {
			// the last step, as far as the inclination asked
			return z + (z_next - z) * (psi_asked - psi) / (psi_next - psi);
		}
		z = z_next;
		psi = psi_next;
	}
	return z;
}

// water at 20 C: Richards and Carver's capillary constant, a^2 = 2 l^2 = 14.877 mm^2 (docs/DATA_SOURCES.md)
const double WATER = std::sqrt(0.5 * 14.877) * 0.1; // cm

} // namespace

TEST_CASE("surface: derived, an edge stands where Laplace's equation, integrated from the level, brings it (Stage 165)") {
	const double l = WATER;
	// glass sloping `slope`, met at `contact`: the surface leaves it inclined by their difference
	struct Case {
		double slope, contact;
	};
	for (const Case &c : { Case{ 0.5 * PI, 0.0 }, Case{ 0.5 * PI, 0.4 }, Case{ 1.0, 0.2 }, Case{ 0.0, 0.63 }, Case{ 0.0, 2.33 }, Case{ 0.5 * PI, 2.33 }, Case{ 0.3, 0.63 } }) {
		CAPTURE(c.slope);
		CAPTURE(c.contact);
		const double psi = c.slope - c.contact;
		const double high = S::edge_height(l, c.slope, std::cos(c.contact));
		CHECK(std::fabs(high) == doctest::Approx(climbed(l, std::fabs(psi))).epsilon(2e-6));
		CHECK((high >= 0.0) == (psi >= 0.0));
	}
}

TEST_CASE("surface: measured, water climbs clean upright glass by the root of its capillary constant, 3.857 mm (Stage 165)") {
	// Richards and Carver (1921): a^2 = 14.877 mm^2 for water at 20 C, wetting clean glass (its angle nought). At a
	// wide upright wall the edge's height is l sqrt(2) = a.
	CHECK(S::edge_height(WATER, 0.5 * PI, 1.0) == doctest::Approx(std::sqrt(14.877) * 0.1).epsilon(1e-12));
	// and on a floor it advances over at 36.1 degrees (Aouad et al. 2016), a puddle of it is 1.69 mm thick
	const S::Liquid water{ WATER, 1.0, std::cos(36.1 * PI / 180.0) };
	CHECK(S::puddle(water) == doctest::Approx(2.0 * WATER * std::sin(0.5 * 36.1 * PI / 180.0)).epsilon(1e-12));
	CHECK(S::puddle(water) * 10.0 == doctest::Approx(1.690).epsilon(1e-3));
	// a liquid that wets dry glass has no puddle: it spreads
	CHECK(S::puddle(S::Liquid{ WATER, 1.0, 1.0 }) == 0.0);
}

TEST_CASE("surface: an edge's arc stands at its height, leaves the glass at its inclination and lies along the level (Stage 165)") {
	const double l = WATER;
	for (const double contact : { 0.0, 0.3, 0.63, 1.2, 2.33 }) {
		for (const double slope : { 0.0, 0.4, 0.5 * PI }) {
			CAPTURE(contact);
			CAPTURE(slope);
			const S::Arc a = S::arc(l, slope, std::cos(contact), 100.0);
			const double psi = slope - contact;
			if (std::fabs(psi) < 1e-9) {
				CHECK(a.height == 0.0);
				continue;
			}
			CHECK(a.height == doctest::Approx(S::edge_height(l, slope, std::cos(contact))).epsilon(1e-12));
			CHECK(a.over(0.0) == doctest::Approx(a.height).epsilon(1e-12));
			CHECK(a.over(a.width) == 0.0);
			CHECK(a.over(2.0 * a.width) == 0.0);
			CHECK(a.width >= std::fabs(a.height) * (1.0 - 1e-12));
			// where it meets the level it lies along it: its height there falls off as the square of the way
			CHECK(std::fabs(a.over(a.width * (1.0 - 1e-4))) < 1e-7 * a.radius());
			// and at the glass it is inclined as it leaves it (upright at most)
			const double step = 1e-7 * a.width;
			const double fall = std::fabs(a.over(0.0) - a.over(step)) / step;
			const double drawn = std::min(std::fabs(psi), 0.5 * PI);
			if (drawn < 0.5 * PI - 1e-6) {
				CHECK(fall == doctest::Approx(std::tan(drawn)).epsilon(1e-4));
			} else {
				CHECK(fall > 1e3);
			}
			// its section's area and moment, against their sums
			constexpr int N = 200000;
			double area = 0.0, moment = 0.0;
			for (int i = 0; i < N; ++i) {
				const double x = a.width * (i + 0.5) / N;
				area += a.over(x) * a.width / N;
				moment += x * a.over(x) * a.width / N;
			}
			CHECK(a.area() == doctest::Approx(area).epsilon(1e-6));
			CHECK(a.moment() == doctest::Approx(moment).epsilon(1e-6));
		}
	}
}

TEST_CASE("surface: in a vessel narrower than its edge is wide, the surface is a sphere's cap, as a tube's meniscus (Stage 165)") {
	// water in a tube of 1 mm radius, its angle nought: half a sphere of the tube's radius
	const S::Arc cap = S::arc(WATER, 0.5 * PI, 1.0, 0.1);
	CHECK(cap.width == doctest::Approx(0.1).epsilon(1e-12));
	CHECK(cap.height == doctest::Approx(0.1).epsilon(1e-12));
	// met at 60 degrees, the cap's radius is the tube's over the cosine of the angle: psi = 30 degrees
	const S::Arc at60 = S::arc(WATER, 0.5 * PI, 0.5, 0.1);
	CHECK(at60.radius() == doctest::Approx(0.1 / 0.5).epsilon(1e-9));
	// and as the vessel widens the edge's height comes to the wide wall's without a step
	double before = S::arc(WATER, 0.5 * PI, 1.0, 0.01 / 1.02).height;
	for (double room = 0.01; room < 2.0; room *= 1.02) {
		const double high = S::arc(WATER, 0.5 * PI, 1.0, room).height;
		CHECK(high >= before);
		CHECK(high - before < 0.025 * S::edge_height(WATER, 0.5 * PI, 1.0));
		before = high;
	}
	CHECK(before == doctest::Approx(S::edge_height(WATER, 0.5 * PI, 1.0)).epsilon(1e-12));
}

TEST_CASE("surface: what an edge adds under a surface is the sum of its heights over the surface's ellipse (Stage 165)") {
	const S::Arc up = S::arc(WATER, 0.5 * PI, 1.0, 3.0), down = S::arc(WATER, 0.0, std::cos(0.63), 3.0), none;
	struct Case {
		S::Arc lo, hi;
		double across, deep;
	};
	for (const Case &c : { Case{ up, up, 3.0, 3.0 }, Case{ up, down, 3.0, 2.0 }, Case{ none, up, 1.5, 4.0 }, Case{ down, down, 2.0, 2.0 } }) {
		// the sum, ring by ring and around (an upright edge's foot is a root's corner: the sum is good to 1e-4)
		constexpr int RINGS = 4000, AROUND = 720;
		double sum = 0.0;
		for (int i = 0; i < RINGS; ++i) {
			const double q = (i + 0.5) / RINGS;
			for (int k = 0; k < AROUND; ++k) {
				const double phi = 2.0 * PI * (k + 0.5) / AROUND;
				sum += S::over(c.lo, c.hi, c.across, q * std::cos(phi), q * std::sin(phi)) * c.across * c.deep * q / RINGS * 2.0 * PI / AROUND;
			}
		}
		CHECK(S::band(c.lo, c.hi, c.across, c.deep) == doctest::Approx(sum).epsilon(1e-4));
	}
	CHECK(S::band(none, none, 3.0, 3.0) == 0.0);
	// an edge all round a round surface: its section's area carried round at its own distance (Pappus)
	CHECK(S::band(up, up, 3.0, 3.0) == doctest::Approx(2.0 * PI * (3.0 * up.area() - up.moment())).epsilon(1e-12));
}

TEST_CASE("surface: a small pool is a sphere's cap at the liquid's angle, a large one a pancake as thick as a puddle (Stage 165)") {
	for (const double degrees : { 36.1, 70.0, 90.0, 133.5 }) {
		CAPTURE(degrees);
		const double theta = degrees * PI / 180.0;
		const S::Liquid liquid{ WATER, 1.0, std::cos(theta) };
		const double thick = S::puddle(liquid);
		// a cap of base radius a at the angle theta is a tan(theta / 2) high and holds pi h (3 a^2 + h^2) / 6
		// (over upright, its foot is drawn upright: half a sphere)
		const double drawn = std::min(theta, 0.5 * PI);
		const double a = 0.02;
		const double high = a * std::tan(0.5 * drawn);
		CHECK(S::pool_volume(liquid, a) == doctest::Approx(PI * high * (3.0 * a * a + high * high) / 6.0).epsilon(1e-9));
		// a wide pool is as thick as a puddle, and all but its edge is flat
		const S::Pool wide = S::pool(liquid, 5.0);
		REQUIRE(wide.any);
		CHECK(wide.thickness == doctest::Approx(thick).epsilon(1e-12));
		CHECK(S::pool_volume(liquid, wide.radius) == doctest::Approx(5.0).epsilon(1e-9));
		CHECK(wide.radius == doctest::Approx(std::sqrt(5.0 / (PI * thick))).epsilon(0.2));
		// what it holds rises with its radius, and its thickness comes to the puddle's without a step
		double before = 0.0, thickness = 0.0;
		for (double r = 0.001; r < 4.0; r *= 1.03) {
			const double v = S::pool_volume(liquid, r);
			CHECK(v > before);
			before = v;
			const S::Arc edge = S::arc(liquid.length, 0.0, liquid.dry_cos, r);
			CHECK(-edge.height >= thickness);
			CHECK(-edge.height - thickness < 0.035 * thick);
			thickness = -edge.height;
		}
		CHECK(thickness == doctest::Approx(thick).epsilon(1e-12));
	}
	// a liquid that wets dry glass makes no pool
	CHECK(!S::pool(S::Liquid{ WATER, 1.0, 1.0 }, 1.0).any);
	CHECK(!S::pool(S::Liquid{}, 1.0).any);
}

TEST_CASE("surface: measured, a cell's liquid: water's length Richards and Carver's, its angle on dry glass Aouad's 36.1 degrees; mercury's 133.5 on both; the alcohols spread (Stage 165)") {
	const chem::SpeciesTable &table = chem::builtin_species();
	const auto cell_of = [&](std::initializer_list<std::pair<chem::SpeciesId, double>> holds) {
		chem::CellState s{ std::vector<int64_t>(static_cast<size_t>(table.species_count()), 0), 0, std::vector<int64_t>(static_cast<size_t>(table.species_count()), 0) };
		for (const auto &[species, moles] : holds) {
			s.amount[static_cast<size_t>(species.index)] = std::llround(moles / chem::MOL_PER_QUANTUM);
		}
		return s;
	};
	const chem::SpeciesId ethanol = table.find("ethanol");
	REQUIRE(ethanol.index >= 0);
	// water at 20 C: a^2 = 2 l^2 = 14.877 mm^2, measured (the model's own tension and density: within 0.2 %)
	const S::Liquid water = S::of(table, cell_of({ { chem::builtin::water, 1.0 } }), 293.15);
	CHECK(2.0 * water.length * water.length * 100.0 == doctest::Approx(14.877).epsilon(2e-3));
	CHECK(water.wall_cos == doctest::Approx(1.0).epsilon(1e-12));
	CHECK(water.dry_cos == doctest::Approx(std::cos(36.1 * PI / 180.0)).epsilon(1e-12));
	// so it climbs clean upright glass by 3.86 mm, and a puddle of it on dry glass is 1.69 mm thick
	CHECK(S::edge_height(water.length, 0.5 * PI, water.wall_cos) * 10.0 == doctest::Approx(3.857).epsilon(2e-3));
	CHECK(S::puddle(water) * 10.0 == doctest::Approx(1.690).epsilon(2e-3));
	// mercury stands at 133.5 degrees on glass wetted or dry: 1.4 mm lower at a wall, a puddle 3.5 mm thick
	const S::Liquid mercury = S::of(table, cell_of({ { chem::builtin::mercury, 1.0 } }), 293.15);
	CHECK(mercury.wall_cos == doctest::Approx(std::cos(133.5 * PI / 180.0)).epsilon(1e-12));
	CHECK(mercury.dry_cos == doctest::Approx(mercury.wall_cos).epsilon(1e-12));
	CHECK(S::edge_height(mercury.length, 0.5 * PI, mercury.wall_cos) < -0.1);
	CHECK(S::puddle(mercury) * 10.0 == doctest::Approx(2.0 * mercury.length * 10.0 * std::sin(0.5 * 133.5 * PI / 180.0)).epsilon(1e-9));
	CHECK(S::puddle(mercury) * 10.0 == doctest::Approx(3.5).epsilon(0.03));
	// ethanol wets glass, wetted or dry: no puddle; with water, between the two by volume and tension
	const S::Liquid spirit = S::of(table, cell_of({ { ethanol, 1.0 } }), 293.15);
	CHECK(spirit.dry_cos == doctest::Approx(1.0).epsilon(1e-12));
	CHECK(S::puddle(spirit) == 0.0);
	CHECK(spirit.length < water.length);
	const S::Liquid mixed = S::of(table, cell_of({ { ethanol, 1.0 }, { chem::builtin::water, 1.0 } }), 293.15);
	CHECK(mixed.dry_cos > water.dry_cos);
	CHECK(mixed.dry_cos < 1.0);
	// a smooth change of what it holds is a smooth change of its surface (R-LIQ-8): ethanol added to water a part at a time
	double before = S::puddle(water);
	for (int i = 1; i <= 200; ++i) {
		const double now = S::puddle(S::of(table, cell_of({ { ethanol, 0.01 * i }, { chem::builtin::water, 1.0 } }), 293.15));
		CHECK(now <= before);
		CHECK(before - now < 0.02 * S::puddle(water));
		before = now;
	}
	// a cell with no liquid has no surface
	CHECK(S::of(table, cell_of({ { chem::builtin::nitrogen, 1.0 } }), 293.15).length == 0.0);
}

// ---- what lies in a vessel, with its surface's shape (lab/contents.hpp)

#include "lab/contents.hpp"

namespace {

namespace C = lab::contents;

const lab::glass::Vessel &made(const char *kind, double ml) {
	const lab::glass::Vessel *v = lab::glass::find(kind, ml);
	REQUIRE(v != nullptr);
	return *v;
}

const S::Liquid WATER_ON_GLASS{ WATER, 1.0, std::cos(36.1 * PI / 180.0) };
const S::Liquid MERCURY_ON_GLASS{ 0.1914, std::cos(133.5 * PI / 180.0), std::cos(133.5 * PI / 180.0) };
const S::Liquid SPIRIT_ON_GLASS{ 0.17, 1.0, 1.0 };

} // namespace

TEST_CASE("surface: H1, a vessel's liquid adds up with its surface's shape, at any turn, for water, mercury and a liquid that spreads (Stage 165)") {
	int pooled = 0, edged = 0;
	for (const auto &[kind, ml] : std::vector<std::pair<const char *, double>>{ { "beaker", 250 }, { "conical_flask", 250 }, { "bottle", 500 }, { "test_tube", 20 } }) {
		const lab::glass::Vessel *v = lab::glass::find(kind, ml);
		if (v == nullptr) {
			continue;
		}
		for (const S::Liquid &of : { WATER_ON_GLASS, MERCURY_ON_GLASS, SPIRIT_ON_GLASS }) {
			for (const double turn : { 0.0, 0.3, 0.9, 1.4, -0.6 }) {
				for (const double share : { 0.0005, 0.004, 0.02, 0.1, 0.5, 0.9 }) {
					for (const double vortex : { 0.0, 0.5 }) {
						CAPTURE(kind);
						CAPTURE(turn);
						CAPTURE(share);
						CAPTURE(of.wall_cos);
						const double cm3 = share * v->capacity();
						const C::Lying l = C::lying(*v, turn, cm3, 0.0, vortex, 1, of);
						CHECK(C::check_H1(*v, l, cm3, 0.0) == "");
						CHECK(C::check_H2(l) == "");
						pooled += l.pooled ? 1 : 0;
						edged += !l.pooled && (l.edge_lo.height != 0.0 || l.edge_hi.height != 0.0) ? 1 : 0;
						// an edge is an arc: as wide as it is high at least
						CHECK(l.edge_lo.width >= std::fabs(l.edge_lo.height) * (1.0 - 1e-9));
						CHECK(l.edge_hi.width >= std::fabs(l.edge_hi.height) * (1.0 - 1e-9));
					}
				}
			}
		}
	}
	CHECK(pooled > 0);
	CHECK(edged > 100);
	// a liquid with no length lies as it lay: a level surface, to the bit
	const lab::glass::Vessel &beaker = made("beaker", 250);
	const C::Lying plain = C::lying(beaker, 0.4, 80.0, 0.0, 0.0, 1), same = C::lying(beaker, 0.4, 80.0, 0.0, 0.0, 1, S::Liquid{});
	CHECK(plain.liquid_level == same.liquid_level);
	CHECK(plain.edge_hi.height == 0.0);
	CHECK(plain.foot_across == 0.0);
}

TEST_CASE("surface: water in a beaker climbs its wall by 3.86 mm and mercury stands 1.4 mm lower at it; the level lies under the plain one by what the edge holds (Stage 165)") {
	const lab::glass::Vessel &beaker = made("beaker", 250);
	const C::Lying plain = C::lying(beaker, 0.0, 100.0, 0.0, 0.0, 1), water = C::lying(beaker, 0.0, 100.0, 0.0, 0.0, 1, WATER_ON_GLASS), mercury = C::lying(beaker, 0.0, 100.0, 0.0, 0.0, 1, MERCURY_ON_GLASS);
	CHECK(!water.pooled);
	CHECK(water.edge_hi.height * 10.0 == doctest::Approx(3.857).epsilon(2e-3));
	CHECK(water.edge_lo.height == doctest::Approx(water.edge_hi.height).epsilon(1e-9));
	CHECK(water.liquid_level < plain.liquid_level);
	CHECK(plain.liquid_level - water.liquid_level == doctest::Approx(S::band(water.edge_lo, water.edge_hi, water.foot_across, water.foot_deep) / water.surface_area).epsilon(1e-3));
	CHECK(mercury.edge_hi.height * 10.0 == doctest::Approx(-1.42).epsilon(0.02));
	CHECK(mercury.liquid_level > plain.liquid_level);
	// turned, the two ends of its line stand at glass of two slopes: the edge is higher where the wall leans over it
	const C::Lying turned = C::lying(beaker, 0.5, 100.0, 0.0, 0.0, 1, WATER_ON_GLASS);
	CHECK(turned.edge_lo.height > 0.0);
	CHECK(turned.edge_hi.height > 0.0);
	CHECK(turned.edge_lo.height != doctest::Approx(turned.edge_hi.height).epsilon(0.01));
}

TEST_CASE("surface: a little water in a beaker is a pool on its floor's middle, 1.69 mm thick; a little ethanol spreads; mercury's pool is 3.5 mm thick (Stage 165)") {
	const lab::glass::Vessel &beaker = made("beaker", 250);
	const C::Lying drop = C::lying(beaker, 0.0, 1.0, 0.0, 0.0, 1, WATER_ON_GLASS);
	REQUIRE(drop.pooled);
	CHECK(drop.foot_x == 0.0);
	CHECK((drop.liquid_level - drop.lowest) * 10.0 == doctest::Approx(1.690).epsilon(2e-3));
	CHECK(drop.foot_across < 0.5 * beaker.diameter - 1.0);
	// (a pancake of that thickness and volume, less what its rounded edge leaves out: a little wider)
	CHECK(drop.foot_across > std::sqrt(1.0 / (PI * 0.169)));
	CHECK(drop.foot_across < 1.2 * std::sqrt(1.0 / (PI * 0.169)));
	// a level surface of it would be a film half a millimetre thick, across the whole floor
	CHECK(C::lying(beaker, 0.0, 1.0, 0.0, 0.0, 1).liquid_level - drop.lowest < 0.06);
	const C::Lying spirit = C::lying(beaker, 0.0, 1.0, 0.0, 0.0, 1, SPIRIT_ON_GLASS);
	CHECK(!spirit.pooled);
	const C::Lying quick = C::lying(beaker, 0.0, 1.0, 0.0, 0.0, 1, MERCURY_ON_GLASS);
	REQUIRE(quick.pooled);
	CHECK((quick.liquid_level - quick.lowest) * 10.0 == doctest::Approx(3.5).epsilon(0.03));
	// a vessel turned, or with sediment on its floor, holds no pool
	CHECK(!C::lying(beaker, 0.3, 1.0, 0.0, 0.0, 1, WATER_ON_GLASS).pooled);
	CHECK(!C::lying(beaker, 0.0, 1.0, 2.0, 0.0, 1, WATER_ON_GLASS).pooled);
}

TEST_CASE("surface: H3, as a vessel fills nothing of its surface jumps: a pool grows to the wall and its edge turns up it (Stage 165)") {
	for (const S::Liquid &of : { WATER_ON_GLASS, MERCURY_ON_GLASS, SPIRIT_ON_GLASS }) {
		for (const auto &[kind, ml] : std::vector<std::pair<const char *, double>>{ { "beaker", 250 }, { "conical_flask", 250 } }) {
			const lab::glass::Vessel &v = made(kind, ml);
			CAPTURE(kind);
			CAPTURE(of.wall_cos);
			// where the surface stands at its middle and at its edge, and how far it reaches: each step of a
			// hundredth of the volume moves each by a little more than it moves a level surface's (which a narrow
			// neck moves fast)
			double middle = 0.0, edge = 0.0, reach = 0.0, plain_middle = 0.0, plain_reach = 0.0;
			bool first = true, was_pooled = false, met_wall = false;
			for (double cm3 = 0.02; cm3 < 0.95 * v.capacity(); cm3 *= 1.01) {
				CAPTURE(cm3);
				const C::Lying l = C::lying(v, 0.0, cm3, 0.0, 0.0, 1, of), plain = C::lying(v, 0.0, cm3, 0.0, 0.0, 1);
				const double m = l.liquid_level - l.lowest, e = m + l.edge_hi.height, r = l.foot_across;
				const double pm = plain.liquid_level - plain.lowest, pr = C::cut(v, 0.0, plain.liquid_level).half;
				if (!first) {
					const double level_moved = std::fabs(pm - plain_middle), reach_moved = std::fabs(pr - plain_reach);
					CHECK(std::fabs(m - middle) < 0.01 + 1.5 * level_moved);
					CHECK(std::fabs(e - edge) < 0.02 + 1.5 * level_moved);
					CHECK(std::fabs(r - reach) < 0.04 + 0.01 * reach + 1.5 * reach_moved);
				}
				// (Stage 215: a pool is one whose edge comes down to its foot, mercury's at a wall too; it has met the wall
				// when its foot leaves the floor)
				const bool on_floor = l.liquid_level + l.edge_hi.height <= l.lowest + 1e-9;
				met_wall = met_wall || (was_pooled && !on_floor);
				was_pooled = on_floor;
				first = false;
				middle = m;
				edge = e;
				reach = r;
				plain_middle = pm;
				plain_reach = pr;
			}
			CHECK(met_wall == (S::puddle(of) > 0.0));
		}
	}
}

TEST_CASE("surface: as a vessel turns, its liquid's edge moves without a step (Stage 165)") {
	const lab::glass::Vessel &v = made("conical_flask", 250);
	double lo = 0.0, hi = 0.0;
	bool first = true;
	for (double turn = 0.0; turn < 1.2; turn += 0.004) {
		CAPTURE(turn);
		const C::Lying l = C::lying(v, turn, 120.0, 0.0, 0.0, 1, WATER_ON_GLASS);
		if (!first) {
			CHECK(std::fabs(l.edge_lo.height - lo) < 0.02);
			CHECK(std::fabs(l.edge_hi.height - hi) < 0.02);
		}
		first = false;
		lo = l.edge_lo.height;
		hi = l.edge_hi.height;
	}
}

TEST_CASE("surface: a little water in a turned beaker gathers where its glass is lowest, a pool as thick as a puddle that holds it all; mercury's is thicker; a spirit's lies as it lay (Stage 172)") {
	const lab::glass::Vessel &v = made("beaker", 250);
	const double puddle = S::puddle(WATER_ON_GLASS);
	int gathered = 0;
	for (const double turn : { 0.2, 0.9, 1.3, 1.5 }) {
		for (const double cm3 : { 0.05, 0.2, 0.6 }) {
			CAPTURE(turn);
			CAPTURE(cm3);
			const C::Lying level = C::lying(v, turn, cm3, 0.0, 0.0, 1), l = C::lying(v, turn, cm3, 0.0, 0.0, 1, WATER_ON_GLASS);
			CHECK(C::check_H1(v, l, cm3, 0.0) == "");
			if (!l.gathered) {
				// (deep enough where it lies level: in a corner of the glass)
				CHECK(level.liquid_level - level.lowest > 0.9 * puddle);
				continue;
			}
			++gathered;
			CHECK(l.pooled);
			// lying level it was thinner than a puddle; gathered it is as thick as one, over a smaller footprint
			CHECK(level.liquid_level - level.lowest < puddle);
			if (l.to_wall == 0.0) {
				CHECK(l.liquid_level - l.lowest == doctest::Approx(puddle).epsilon(1e-9));
				const C::Cut whole = C::cut(v, turn, l.gather_level);
				CHECK(l.foot_across < whole.half);
				CHECK(l.edge_lo.height < 0.0); // its edge comes down toward the glass, as a puddle's
			}
		}
	}
	CHECK(gathered >= 4);
	// at its full tilt with a twentieth of a millilitre (what a lip's hold keeps back): a puddle, not a film along the wall
	const double full = C::full_tilt(v, 1);
	const C::Lying side = C::lying(v, full, 0.05, 0.0, 0.0, 1, WATER_ON_GLASS), film = C::lying(v, full, 0.05, 0.0, 0.0, 1);
	REQUIRE(side.gathered);
	CHECK(film.liquid_level - film.lowest < 0.5 * puddle);
	CHECK(side.liquid_level - side.lowest > 0.9 * puddle);
	CHECK(side.foot_across > 0.2);
	CHECK(side.foot_across < 0.8 * C::cut(v, full, film.liquid_level).half);
	// mercury's is thicker; a spirit, which spreads on dry glass, is not gathered
	const C::Lying heavy = C::lying(v, full, 0.3, 0.0, 0.0, 1, MERCURY_ON_GLASS), spirit = C::lying(v, full, 0.05, 0.0, 0.0, 1, SPIRIT_ON_GLASS);
	REQUIRE(heavy.gathered);
	CHECK(heavy.liquid_level - heavy.lowest > 1.5 * puddle);
	CHECK_FALSE(spirit.gathered);
}

TEST_CASE("surface: H3, a little water's pool as its vessel turns and as it grows: from a level floor's pool, gathered on turned glass, to lying level in a corner, nothing of it jumps (Stage 172)") {
	const lab::glass::Vessel &v = made("beaker", 250);
	double worst_level = 0.0, worst_across = 0.0, worst_place = 0.0;
	for (const double cm3 : { 0.2, 2.0 }) {
		C::Lying was;
		bool first = true;
		for (double turn = 0.0; turn < 1.53; turn += 0.002) {
			const C::Lying l = C::lying(v, turn, cm3, 0.0, 0.0, 1, WATER_ON_GLASS);
			CAPTURE(turn);
			CAPTURE(cm3);
			CHECK(C::check_H1(v, l, cm3, 0.0) == "");
			if (!first) {
				// its depth where it is deepest, its footprint's width and where its middle is in the room
				const auto place = [](const C::Lying &x) { return x.foot_x * std::cos(x.turn) + x.foot_y * std::sin(x.turn); };
				worst_level = std::max(worst_level, std::fabs((l.liquid_level - l.lowest) - (was.liquid_level - was.lowest)));
				worst_across = std::max(worst_across, std::fabs(l.foot_across - was.foot_across));
				worst_place = std::max(worst_place, std::fabs(place(l) - place(was)));
			}
			first = false;
			was = l;
		}
	}
	MESSAGE("in a step of a ninth of a degree: its depth by ", worst_level, " cm at the most, its footprint's half width by ", worst_across, ", its middle by ", worst_place);
	CHECK(worst_level < 0.012);
	CHECK(worst_across < 0.15);
	CHECK(worst_place < 0.25);
	// and growing, on its side: from a puddle to the level's own cut
	C::Lying was;
	double jump = 0.0;
	bool first = true;
	for (double cm3 = 0.02; cm3 < 12.0; cm3 *= 1.01) {
		const C::Lying l = C::lying(v, 1.45, cm3, 0.0, 0.0, 1, WATER_ON_GLASS);
		CAPTURE(cm3);
		CHECK(C::check_H1(v, l, cm3, 0.0) == "");
		if (!first) {
			jump = std::max(jump, std::fabs(l.liquid_level - was.liquid_level));
			CHECK(l.foot_across >= was.foot_across - 0.05);
		}
		first = false;
		was = l;
	}
	MESSAGE("growing by a hundredth at a time on its side, its level by ", jump, " cm at the most");
	CHECK(jump < 0.008);
}

namespace {

// (Stage 215) every upright vessel of the table, the round-bottomed flask among them
const std::vector<std::pair<const char *, double>> &upright_kinds() {
	static const std::vector<std::pair<const char *, double>> kinds = { { "beaker", 50 }, { "beaker", 250 }, { "beaker", 1000 }, { "conical_flask", 250 }, { "round_flask", 250 },
		{ "bottle", 500 }, { "test_tube", 18 }, { "volumetric_flask", 100 }, { "measuring_cylinder", 10 }, { "cuvette", 5 }, { "crucible", 30 }, { "foam_cup", 237 },
		{ "filter_crucible", 30 }, { "burette", 50 }, { "pipette", 5 }, { "thermometer", 0.6 } };
	return kinds;
}

// how far a point (r, y) is from a vessel's inside outline
double off_glass(const lab::glass::Vessel &v, double r, double y) {
	double best = 1e300;
	for (const lab::glass::Piece &p : v.inside) {
		const auto off = [&](double t) {
			const lab::glass::Point at = p.at(std::clamp(t, 0.0, 1.0));
			return std::hypot(at.r - r, at.y - y);
		};
		// the nearest of 200 samples, then a golden search about it
		int nearest = 0;
		for (int i = 1; i <= 200; ++i) {
			nearest = off(i / 200.0) < off(nearest / 200.0) ? i : nearest;
		}
		double a = (nearest - 1) / 200.0, b = (nearest + 1) / 200.0;
		for (int k = 0; k < 40; ++k) {
			const double m1 = b - 0.618034 * (b - a), m2 = a + 0.618034 * (b - a);
			if (off(m1) < off(m2)) {
				b = m2;
			} else {
				a = m1;
			}
		}
		best = std::min({ best, off(0.5 * (a + b)), off(nearest / 200.0) });
	}
	return best;
}

} // namespace

TEST_CASE("surface: upright, a liquid is one shape at every amount: its edge's foot slides along the glass from a drop to a pool to a meniscus, its middle never falling, holding what there is (Stage 215)") {
	int pools = 0, climbs = 0, held = 0;
	for (const auto &[kind, ml] : upright_kinds()) {
		const lab::glass::Vessel *v = lab::glass::find(kind, ml);
		REQUIRE_MESSAGE(v != nullptr, kind);
		for (const S::Liquid &of : { WATER_ON_GLASS, MERCURY_ON_GLASS, SPIRIT_ON_GLASS }) {
			const std::string named = kind;
			CAPTURE(named);
			CAPTURE(of.wall_cos);
			double middle = -1e300, foot = -1e300;
			for (double cm3 = 1e-3 * v->capacity(); cm3 < 0.999 * v->capacity(); cm3 *= 1.03) {
				CAPTURE(cm3);
				const C::Lying l = C::lying(*v, 0.0, cm3, 0.0, 0.0, 1, of);
				REQUIRE(l.sliding);
				CHECK(C::check_H1(*v, l, cm3, 0.0) == "");
				// its edge's foot on the glass, the edge an arc as wide as it is high
				const double y = l.liquid_level + l.edge_hi.height;
				CHECK(off_glass(*v, l.foot_across, y) < 2e-3);
				CHECK(l.edge_hi.width >= std::fabs(l.edge_hi.height) * (1.0 - 1e-9));
				CHECK(l.edge_lo.height == l.edge_hi.height);
				// growing, its middle and its foot never come down
				CHECK(l.liquid_level >= middle - 1e-9);
				CHECK(y >= foot - 1e-9);
				pools += l.pooled ? 1 : 0;
				climbs += l.edge_hi.height > 0.0 ? 1 : 0;
				held += l.pooled && y > l.lowest + 1e-6 ? 1 : 0;
				middle = l.liquid_level;
				foot = y;
			}
		}
	}
	MESSAGE(pools, " pools (an edge down to its foot), ", climbs, " edges climbing, ", held, " pools with their foot off the floor");
	CHECK(pools > 100);
	CHECK(climbs > 100);
	CHECK(held > 10);
}

TEST_CASE("surface: H3, as a round-bottomed flask or a test tube fills nothing of its surface jumps: a drop, a pool and a meniscus are one (Stage 215)") {
	for (const auto &[kind, ml] : std::vector<std::pair<const char *, double>>{ { "round_flask", 250 }, { "test_tube", 18 }, { "beaker", 250 } }) {
		const lab::glass::Vessel &v = made(kind, ml);
		for (const S::Liquid &of : { WATER_ON_GLASS, MERCURY_ON_GLASS, SPIRIT_ON_GLASS }) {
			const std::string named = kind;
			CAPTURE(named);
			CAPTURE(of.wall_cos);
			// each step of a hundredth of the volume: where its middle stands, where its foot stands and how far out,
			// and its edge's height and width, each moved by little more than a level surface's middle and its cut's half
			// width move (a sphere's shoulder narrows fast as it rises)
			double worst = 0.0;
			C::Lying was;
			C::Lying plain_was;
			bool first = true;
			for (double cm3 = 0.002; cm3 < 0.98 * v.capacity(); cm3 *= 1.01) {
				CAPTURE(cm3);
				const C::Lying l = C::lying(v, 0.0, cm3, 0.0, 0.0, 1, of), plain = C::lying(v, 0.0, cm3, 0.0, 0.0, 1);
				if (!first) {
					const double level_moved = std::max(std::fabs(plain.liquid_level - plain_was.liquid_level),
						std::fabs(C::cut(v, 0.0, plain.liquid_level).half - C::cut(v, 0.0, plain_was.liquid_level).half));
					const double foot = l.liquid_level + l.edge_hi.height, foot_was = was.liquid_level + was.edge_hi.height;
					const double moved = std::max({ std::fabs(l.liquid_level - was.liquid_level), std::fabs(foot - foot_was), std::fabs(l.foot_across - was.foot_across),
						std::fabs(l.edge_hi.height - was.edge_hi.height), std::fabs(l.edge_hi.width - was.edge_hi.width) });
					worst = std::max(worst, moved / (0.01 + 1.5 * level_moved));
					CAPTURE(level_moved);
					CAPTURE(l.liquid_level - was.liquid_level);
					CAPTURE(foot - foot_was);
					CAPTURE(l.foot_across - was.foot_across);
					CAPTURE(l.edge_hi.height - was.edge_hi.height);
					CAPTURE(l.edge_hi.width - was.edge_hi.width);
					CHECK(moved < 0.01 + 1.5 * level_moved + 0.01 * l.foot_across);
				}
				first = false;
				was = l;
				plain_was = plain;
			}
			MESSAGE(named, " (", of.wall_cos, "): the most a step moved, over its bound's first part: ", worst);
		}
	}
}
