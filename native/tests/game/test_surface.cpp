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

#include "part.hpp"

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
	for (const auto &[kind, ml] : std::vector<std::pair<const char *, double>>{ { "beaker", 250 }, { "conical_flask", 250 }, { "bottle", 500 }, { "test_tube", 18 } }) {
		// (Stage 1508) each in data/glassware.json's tables: a 20 mL test tube, never there, was skipped without a word
		const lab::glass::Vessel *v = lab::glass::find(kind, ml);
		REQUIRE_MESSAGE(v != nullptr, kind << " " << ml << " mL");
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
	// a vessel with sediment on its floor holds no pool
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

TEST_CASE("surface: a little water in a turned beaker runs to where its glass is lowest, a pool that holds it all; mercury's is thicker; a spirit's lies along the glass (Stage 226)") {
	const lab::glass::Vessel &v = made("beaker", 250);
	const double puddle = S::puddle(WATER_ON_GLASS);
	for (const double turn : { 0.2, 0.9, 1.3, 1.5 }) {
		for (const double cm3 : { 0.05, 0.2, 0.6 }) {
			CAPTURE(turn);
			CAPTURE(cm3);
			const C::Lying l = C::lying(v, turn, cm3, 0.0, 0.0, 1, WATER_ON_GLASS);
			REQUIRE(l.sliding);
			CHECK(C::check_H1(v, l, cm3, 0.0) == "");
			// in the low corner: its footprint's middle nearer the corner than the axis
			const double corner_level = C::lying(v, turn, 1e-6, 0.0, 0.0, 1).liquid_level;
			CHECK(l.liquid_level - corner_level < 1.0);
			CHECK(l.foot_x > 0.25 * v.diameter);
		}
	}
	// at its full tilt with a twentieth of a millilitre (what a lip's hold keeps back): a pool, not a film along the wall
	const double full = C::full_tilt(v, 1);
	const C::Lying side = C::lying(v, full, 0.05, 0.0, 0.0, 1, WATER_ON_GLASS), film = C::lying(v, full, 0.05, 0.0, 0.0, 1);
	CHECK(film.liquid_level - film.lowest < 0.5 * puddle);
	CHECK(side.liquid_level - side.lowest > 0.7 * puddle);
	CHECK(side.pooled);
	// mercury's is thicker; a spirit, which spreads on dry glass, lies as thin as a film does
	const C::Lying heavy = C::lying(v, full, 0.3, 0.0, 0.0, 1, MERCURY_ON_GLASS), spirit = C::lying(v, full, 0.05, 0.0, 0.0, 1, SPIRIT_ON_GLASS);
	CHECK(heavy.liquid_level - heavy.lowest > 1.5 * puddle);
	CHECK(spirit.liquid_level - spirit.lowest < side.liquid_level - side.lowest);
}

TEST_CASE("surface: a vessel turned past its side holds its liquid in its mouth, its feet up the glass from the brims, where the level surface would be (Stage 226)") {
	for (const auto &[kind, ml] : std::vector<std::pair<const char *, double>>{ { "beaker", 250 }, { "round_flask", 250 }, { "conical_flask", 250 } }) {
		const lab::glass::Vessel &v = made(kind, ml);
		for (const double turn : { 2.2, 2.8, 3.14159265358979 }) {
			for (const double share : { 0.05, 0.3 }) {
				const std::string named = kind;
				CAPTURE(named);
				CAPTURE(turn);
				CAPTURE(share);
				const double cm3 = share * v.capacity();
				const C::Lying l = C::lying(v, turn, cm3, 0.0, 0.0, 1, WATER_ON_GLASS), level = C::lying(v, turn, cm3, 0.0, 0.0, 1);
				REQUIRE(l.sliding);
				CHECK(C::check_H1(v, l, cm3, 0.0) == "");
				// where the level surface is, within its edge's reach, and its footprint about the level's cut
				const C::Cut c = C::cut(v, turn, level.liquid_level);
				REQUIRE(c.any);
				CHECK(std::fabs(l.liquid_level - level.liquid_level) < 2.0 * WATER_ON_GLASS.length);
				CHECK(std::hypot(l.foot_x - c.mid_x, l.foot_y - c.mid_y) < 0.25 * c.half + 2.0 * WATER_ON_GLASS.length);
				CHECK(l.foot_across == doctest::Approx(c.half).epsilon(0.25));
			}
		}
	}
}

namespace {

// (Stage 226) what of a surface the eye sees move: its middle, its feet and its edges, in the room
struct Seen {
	double middle = 0.0, place = 0.0, place_y = 0.0, across = 0.0, lo_foot = 0.0, hi_foot = 0.0, lo = 0.0, hi = 0.0, lo_wide = 0.0, hi_wide = 0.0;
};
Seen seen(const C::Lying &l) {
	Seen s;
	s.middle = l.liquid_level - l.lowest;
	// the footprint's middle in the vessel (which is turned with it on the screen), and its half length
	s.place = l.foot_x;
	s.place_y = l.foot_y;
	s.across = l.foot_across;
	s.lo_foot = s.middle + l.edge_lo.height;
	s.hi_foot = s.middle + l.edge_hi.height;
	s.lo = l.edge_lo.height;
	s.hi = l.edge_hi.height;
	s.lo_wide = l.edge_lo.width;
	s.hi_wide = l.edge_hi.width;
	return s;
}
double moved(const Seen &a, const Seen &b) {
	return std::max({ std::fabs(a.middle - b.middle), std::fabs(a.place - b.place), std::fabs(a.place_y - b.place_y),std::fabs(a.across - b.across), std::fabs(a.lo_foot - b.lo_foot), std::fabs(a.hi_foot - b.hi_foot),
		std::fabs(a.lo - b.lo), std::fabs(a.hi - b.hi), std::fabs(a.lo_wide - b.lo_wide), std::fabs(a.hi_wide - b.hi_wide) });
}

} // namespace

TEST_CASE("surface: H3, as a vessel tips from upright nothing of its surface jumps: at a thousandth of a radian it is where it was upright, to within a hair (Stage 226)") {
	for (const auto &[kind, ml] : std::vector<std::pair<const char *, double>>{ { "round_flask", 250 }, { "test_tube", 18 }, { "beaker", 250 }, { "conical_flask", 250 } }) {
		const lab::glass::Vessel &v = made(kind, ml);
		for (const S::Liquid &of : { WATER_ON_GLASS, MERCURY_ON_GLASS, SPIRIT_ON_GLASS }) {
			const std::string named = kind;
			CAPTURE(named);
			CAPTURE(of.wall_cos);
			double worst = 0.0, worst_cm3 = 0.0;
			for (double cm3 = 1e-3 * v.capacity(); cm3 < 0.95 * v.capacity(); cm3 *= 1.15) {
				CAPTURE(cm3);
				const C::Lying up = C::lying(v, 0.0, cm3, 0.0, 0.0, 1, of);
				for (const double turn : { 1e-3, -1e-3 }) {
					const C::Lying l = C::lying(v, turn, cm3, 0.0, 0.0, 1, of), tenth = C::lying(v, 0.1 * turn, cm3, 0.0, 0.0, 1, of);
					CHECK(C::check_H1(v, l, cm3, 0.0) == "");
					const double m = moved(seen(up), seen(l)), m_tenth = moved(seen(up), seen(tenth));
					// and no step: a tenth of the turn moves it about a tenth as far
					CHECK(m_tenth < 0.2 * m + 1e-4);
					if (m > worst) {
						worst = m;
						worst_cm3 = cm3;
					}
				}
			}
			// (a pool of a few millilitres on a level floor creeps toward the low side, a millimetre for each two
			// milliradians: about where a real one lets go, Furmidge's balance of its weight and its edge's hysteresis)
			MESSAGE(named, " (", of.wall_cos, "): at a milliradian, the most anything of it moved ", worst, " cm (", worst_cm3, " mL)");
			CHECK(worst < 0.1);
		}
	}
}

// ctest: parts 4
TEST_CASE("surface: H3, as a vessel turns, nothing of its surface jumps: each step of a ninth of a degree moves it by little, from upright to its side (Stage 226)") {
	int vessel = -1;
	for (const auto &[kind, ml] : std::vector<std::pair<const char *, double>>{ { "round_flask", 250 }, { "test_tube", 18 }, { "beaker", 250 }, { "conical_flask", 250 } }) {
		if (++vessel % part().count != part().index) { // (as ctest runs it, a vessel an entry)
			continue;
		}
		const lab::glass::Vessel &v = made(kind, ml);
		for (const S::Liquid &of : { WATER_ON_GLASS, MERCURY_ON_GLASS }) {
			for (const double share : { 0.002, 0.02, 0.3 }) {
				const std::string named = kind;
				CAPTURE(named);
				CAPTURE(of.wall_cos);
				CAPTURE(share);
				const double cm3 = share * v.capacity();
				Seen was;
				double worst = 0.0, worst_turn = 0.0;
				bool first = true;
				constexpr double STEP = 0.002;
				for (int i = 0; i * STEP < 1.5; ++i) {
					const double turn = i * STEP;
					CAPTURE(turn);
					const C::Lying l = C::lying(v, turn, cm3, 0.0, 0.0, 1, of);
					CHECK(C::check_H1(v, l, cm3, 0.0) == "");
					const Seen now = seen(l);
					if (!first) {
						const double m = moved(was, now);
						if (m > worst) {
							worst = m;
							worst_turn = turn;
						}
					}
					first = false;
					was = now;
				}
				// the largest step is no jump: in eight steps over it, none moves it by more than a few eighths of that (a
				// jump would stay whole in one of them)
				double finest = 0.0;
				Seen sub = seen(C::lying(v, worst_turn - STEP, cm3, 0.0, 0.0, 1, of));
				for (int k = 1; k <= 8; ++k) {
					const Seen next = seen(C::lying(v, worst_turn - STEP + STEP * k / 8.0, cm3, 0.0, 0.0, 1, of));
					finest = std::max(finest, moved(sub, next));
					sub = next;
				}
				MESSAGE(named, " (", of.wall_cos, ", ", share, "): in a step of 0.002, the most anything of it moved ", worst, " cm (at ", worst_turn, "); in an eighth of it, ", finest);
				CHECK(worst < 0.15);
				CHECK(finest < 0.3 * worst + 1e-4);
			}
		}
	}
}

namespace {

// (Stage 215) every upright vessel of the table, the round-bottomed flask among them
const std::vector<std::pair<const char *, double>> &upright_kinds() {
	static const std::vector<std::pair<const char *, double>> kinds = { { "beaker", 50 }, { "beaker", 250 }, { "beaker", 1000 }, { "conical_flask", 250 }, { "round_flask", 250 },
		{ "bottle", 500 }, { "test_tube", 18 }, { "volumetric_flask", 100 }, { "measuring_cylinder", 10 }, { "cuvette", 5 }, { "crucible", 30 }, { "foam_cup", 237 }, { "sector_cell", 0.45 },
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

namespace {

// (Stage 350) A sessile drop's evaporation by diffusion through still air, exactly (Popov 2005, Phys. Rev. E 71,
// 036313): pi R D dc f(theta), f = sin(theta) / (1 + cos(theta)) + 4 int_0^inf (1 + cosh 2 theta t) / sinh(2 pi t)
// tanh((pi - theta) t) dt; 4 / pi for a flat disc, 2 for a hemisphere
double exact_share(double theta) {
	const int n = 40000;
	const double most = 12.0;
	double sum = 0.0;
	for (int i = 0; i < n; ++i) {
		const double t = (i + 0.5) * most / n;
		sum += (1.0 + std::cosh(2.0 * theta * t)) / std::sinh(2.0 * PI * t) * std::tanh((PI - theta) * t);
	}
	return std::sin(theta) / (1.0 + std::cos(theta)) + 4.0 * sum * most / n;
}

} // namespace

TEST_CASE("surface: derived, a sessile drop's evaporation is Hu and Larson's eq. 19, within 2.5 % of the exact solution at every angle to a hemisphere, and the flat disc's and the hemisphere's at its ends (Stage 350)") {
	// the exact solution's own ends: 4 / pi and 2
	CHECK(exact_share(0.0) == doctest::Approx(4.0 / PI).epsilon(1e-6));
	CHECK(exact_share(0.5 * PI) == doctest::Approx(2.0).epsilon(1e-6));
	const double r = 1e-3, d = 2.5e-5, dc = 1.0;
	double worst = 0.0, sum = 0.0;
	int n = 0;
	for (int degrees = 0; degrees <= 90; ++degrees) {
		const double theta = degrees * PI / 180.0;
		const double rate = S::sessile_rate(r, theta, d, dc);
		CHECK(rate == doctest::Approx(PI * r * d * dc * (0.27 * theta * theta + 1.30)).epsilon(1e-12));
		const double off = std::fabs(rate / (PI * r * d * dc * exact_share(theta)) - 1.0);
		worst = std::max(worst, off);
		sum += off;
		++n;
	}
	MESSAGE("against the exact solution: at most " << 100.0 * worst << " %, " << 100.0 * sum / n << " % on average");
	CHECK(worst < 0.025);
	// the flat disc's 4 R D dc (eq. 21) within 2.1 %, the hemisphere's 2 pi R D dc (eq. 20) within 1.7 %
	CHECK(S::sessile_rate(r, 0.0, d, dc) == doctest::Approx(4.0 * r * d * dc).epsilon(0.021));
	CHECK(S::sessile_rate(r, 0.5 * PI, d, dc) == doctest::Approx(2.0 * PI * r * d * dc).epsilon(0.017));
	// past a hemisphere the law's range ends: held there; condensing, the same rate the other way; none without a radius
	CHECK(S::sessile_rate(r, 2.0, d, dc) == S::sessile_rate(r, 0.5 * PI, d, dc));
	CHECK(S::sessile_rate(r, 0.3, d, -dc) == -S::sessile_rate(r, 0.3, d, dc));
	CHECK(S::sessile_rate(0.0, 0.3, d, dc) == 0.0);
	CHECK(S::cap_angle(1.0, 1.0) == doctest::Approx(0.5 * PI));
	CHECK(S::cap_angle(1.0, 0.0) == 0.0);
}

TEST_CASE("surface: measured, Hu and Larson's water drop (R 0.95 mm, h 0.364 mm, 25 C, 38 %) dries, its contact line pinned, within 6 % of their eq. 21's 379 s, which they find within 3.6 % of their experiment (Stage 350)") {
	// their Figure 9: R = 0.95 mm, h0 = 0.364 mm, D = 26.1 mm^2/s, H = 0.38, c_v = 2.32e-8 g/mm^3 at 25 C; water
	// 1 g/cm^3. Pinned (their drops' line held until their angle was 2 to 4 degrees): the cap's height falls, its
	// volume pi h (3 R^2 + h^2) / 6, its angle 2 atan(h / R)
	const double r = 0.95e-3, h0 = 0.364e-3, d = 26.1e-6, excess = (1.0 - 0.38) * 23.2, density = 1.0e6; // m, m^2/s, g/m^3
	CHECK(S::cap_angle(r, h0) * 180.0 / PI == doctest::Approx(41.93).epsilon(1e-3));
	const int n = 20000;
	double seconds = 0.0;
	for (int i = 0; i < n; ++i) {
		const double h = h0 * (1.0 - (i + 0.5) / n);
		const double volume_per_h = PI * (r * r + h * h) / 2.0;
		seconds += density * volume_per_h * (h0 / n) / S::sessile_rate(r, S::cap_angle(r, h), d, excess);
	}
	const double eq21 = density * PI * h0 * (3.0 * r * r + h0 * h0) / 6.0 / (4.0 * r * d * excess);
	MESSAGE("dried in " << seconds << " s; eq. 21: " << eq21 << " s");
	CHECK(eq21 == doctest::Approx(379.4).epsilon(1e-3));
	// the source's 3.6 % of eq. 21 against its experiment, and the law's own 2.3 % at most against the exact solution
	CHECK(seconds == doctest::Approx(eq21).epsilon(0.06));
}



