// A vessel's wall as a profile (GAME_SPEC §6 "The wall", Stage 591): the fin equation's steady shape by segments, held
// to the means of the wall's two cells
#include "lab/wall_profile.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <vector>

namespace {

using lab::walls::Profile;
using lab::walls::Segment;

constexpr double PI = 3.14159265358979323846;
// a 250 mL beaker's glass: 1.5 mm of borosilicate (1.2 W/(m K), 2230 kg/m^3, 750 J/(kg K)) round 3.5 cm
constexpr double K_GLASS = 1.2, T_GLASS = 1.5e-3, PERIMETER = 2.0 * PI * 0.035;
constexpr double ALONG = K_GLASS * T_GLASS * PERIMETER, HEAT = 2230.0 * 750.0 * T_GLASS * PERIMETER;

Segment segment(double length, double h_in, double t_in, double h_out, double t_out) {
	return Segment{ length, ALONG, h_in * PERIMETER, t_in, h_out * PERIMETER, t_out, HEAT };
}

double close(double a, double b) {
	return std::fabs(a - b) / std::max(1.0, std::fabs(b));
}

} // namespace

TEST_CASE("wall profile: one stretch of glass with its brim passing nothing is the fin's closed form, its heat in K m tanh(m L) theta at the foot (Stage 591)") {
	const double l = 0.10, h = 10.0, room = 293.15, foot = 353.15;
	const std::vector<Segment> wall{ segment(l, h, room, h, room) };
	// first the steady means, so the offsets are nought and the profile is the steady one
	const Profile probe(wall, foot, l / 2.0, foot, foot);
	const Profile p(wall, foot, l / 2.0, probe.steady_mean(0.0, l / 2.0), probe.steady_mean(l / 2.0, l));
	const double m = std::sqrt(2.0 * h * PERIMETER / ALONG), theta = foot - room;
	MESSAGE("1/m " << 100.0 / m << " cm; the brim at " << p.at(l) - 273.15 << " C");
	CHECK(std::fabs(p.wet_source()) < 1e-6);
	CHECK(std::fabs(p.dry_source()) < 1e-6);
	for (int i = 0; i <= 20; ++i) {
		const double s = l * i / 20.0;
		const double want = room + theta * std::cosh(m * (l - s)) / std::cosh(m * l);
		CHECK(close(p.at(s), want) < 1e-12);
	}
	CHECK(close(p.steady_heat(0.0), ALONG * m * std::tanh(m * l) * theta) < 1e-10);
	CHECK(std::fabs(p.steady_heat(l)) < 1e-12);
	// its integral: theta tanh(m l) / m over the room's
	CHECK(close(p.integral(0.0, l), room * l + theta * std::tanh(m * l) / m) < 1e-12);
}

TEST_CASE("wall profile: a wall half in hot liquid and half in the gas is continuous in its temperature and its heat along the glass, and holds the fin equation within each stretch (Stage 591)") {
	const double room = 293.15;
	const std::vector<Segment> wall{ segment(0.04, 400.0, 353.15, 10.0, room), segment(0.03, 8.0, 330.0, 10.0, room), segment(0.03, 8.0, 320.0, 25.0, 300.0) };
	const Profile probe(wall, 360.0, 0.04, 0.0, 0.0);
	const Profile p(wall, 360.0, 0.04, probe.steady_mean(0.0, 0.04), probe.steady_mean(0.04, 0.10));
	CHECK(close(p.at(0.0), 360.0) < 1e-12);
	for (const double s : { 0.04, 0.07 }) {
		CHECK(std::fabs(p.at(s - 1e-12) - p.at(s + 1e-12)) < 1e-6);
		CHECK(std::fabs(p.steady_heat(s - 1e-12) - p.steady_heat(s + 1e-12)) < 1e-6 * std::fabs(p.steady_heat(s)) + 1e-9);
	}
	// the equation's residual by central differences: K T'' = H (T - T_far)
	for (const double s : { 0.01, 0.03, 0.05, 0.085 }) {
		const double d = 1e-4;
		const double second = (p.at(s + d) - 2.0 * p.at(s) + p.at(s - d)) / (d * d);
		const Segment &g = s < 0.04 ? wall[0] : (s < 0.07 ? wall[1] : wall[2]);
		const double far = (g.inside * g.inside_k + g.outside * g.outside_k) / (g.inside + g.outside);
		const double rhs = (g.inside + g.outside) * (p.at(s) - far);
		CHECK(std::fabs(ALONG * second - rhs) < 1e-4 * std::fabs(rhs) + 1e-3);
	}
	// the heat into the glass at the foot is what the stretches pass on
	double passed = 0.0;
	double s = 0.0;
	for (const Segment &g : wall) {
		passed += g.inside * (p.integral(s, s + g.length) - g.inside_k * g.length) + g.outside * (p.integral(s, s + g.length) - g.outside_k * g.length);
		s += g.length;
	}
	CHECK(close(p.steady_heat(0.0), passed) < 1e-9);
}

TEST_CASE("wall profile: each cell's mean is its own temperature, the profile continuous where the cells meet, the floor's at the foot; a stretch thousands of its own lengths long overflows nothing (Stage 591)") {
	const std::vector<Segment> wall{ segment(0.03, 600.0, 280.0, 12.0, 293.15), segment(0.12, 9.0, 300.0, 12.0, 293.15) };
	const Profile p(wall, 285.0, 0.03, 284.0, 297.0);
	CHECK(p.bounded() == 0.0); // (its cells' own sources keep it between what it touches and holds: WP3)
	CHECK(std::fabs(p.mean(0.0, 0.03) - 284.0) < 1e-9);
	CHECK(std::fabs(p.mean(0.03, 0.15) - 297.0) < 1e-9);
	CHECK(std::fabs(p.at(0.0) - 285.0) < 1e-9);
	CHECK(std::fabs(p.at(0.03 - 1e-12) - p.at(0.03 + 1e-12)) < 1e-6);
	// a wall under a boiling liquid's film: m L some 600
	const std::vector<Segment> wet{ segment(0.2, 50000.0, 373.15, 10.0, 293.15) };
	const Profile hot(wet, 380.0, 0.1, 373.2, 373.1);
	for (int i = 0; i <= 10; ++i) {
		CHECK(std::isfinite(hot.at(0.02 * i)));
	}
	CHECK(std::fabs(hot.steady(0.1) - (50000.0 * 373.15 + 10.0 * 293.15) / 50010.0) < 1e-9);
	CHECK(std::fabs(hot.mean(0.0, 0.1) - 373.2) < 1e-9);
	// glass that passes nothing to either side: the floor's temperature up its height
	const std::vector<Segment> bare{ segment(0.1, 0.0, 0.0, 0.0, 0.0) };
	const Profile flat(bare, 330.0, 0.05, 330.0, 330.0);
	CHECK(std::fabs(flat.at(0.08) - 330.0) < 1e-9);
	CHECK(std::fabs(flat.steady_heat(0.02)) < 1e-12);
}

TEST_CASE("wall profile: two cells and their profile through two minutes of a wall cooling, against the glass in half-millimetre nodes: each cell's mean, and the glass's temperature up its height (Stage 591)") {
	// a 10 cm wall of a beaker held at 62 C at its foot by its floor, wet to 4 cm by a liquid at 60 C (h 300), its dry
	// wall over it in air at 40 C (h 5), its outside in a room at 20 C (h 10); all of it at 60 C at first
	const double l = 0.10, split = 0.04, foot = 335.15, start = 333.15;
	const auto wall = [&] { return std::vector<Segment>{ segment(split, 300.0, 333.15, 10.0, 293.15), segment(l - split, 5.0, 313.15, 10.0, 293.15) }; };
	// the reference: the fin equation in time, explicit over nodes 0.5 mm apart
	const int n = 200;
	const double dx = l / n, dt = 0.02;
	std::vector<double> t(n, start);
	// the two cells: their means moved by the profile's conductances, set anew each step as set_walls sets them
	double wet = start, dry = start;
	const double c_wet = HEAT * split, c_dry = HEAT * (l - split);
	for (int step = 0; step < static_cast<int>(120.0 / dt); ++step) {
		std::vector<double> next = t;
		for (int i = 0; i < n; ++i) {
			const double s = (i + 0.5) * dx;
			const Segment g = s < split ? wall()[0] : wall()[1];
			const double below = i == 0 ? foot : t[static_cast<size_t>(i) - 1], above = i == n - 1 ? t[static_cast<size_t>(i)] : t[static_cast<size_t>(i) + 1];
			const double along = ALONG * ((i == 0 ? 2.0 : 1.0) * (below - t[static_cast<size_t>(i)]) + (above - t[static_cast<size_t>(i)])) / (dx * dx);
			const double exchange = g.inside * (g.inside_k - t[static_cast<size_t>(i)]) + g.outside * (g.outside_k - t[static_cast<size_t>(i)]);
			next[static_cast<size_t>(i)] = t[static_cast<size_t>(i)] + dt * (along + exchange) / HEAT;
		}
		t = std::move(next);
		const Profile p(wall(), foot, split, wet, dry);
		const double wet_ss = p.steady_mean(0.0, split), dry_ss = p.steady_mean(split, l);
		const double g0 = p.steady_heat(0.0) / (foot - wet_ss), g1 = p.steady_heat(split) / (wet_ss - dry_ss);
		const std::vector<Segment> w = wall();
		const double loss_wet = (w[0].inside * (p.integral(0.0, split) - w[0].inside_k * split) + w[0].outside * (p.integral(0.0, split) - w[0].outside_k * split));
		const double loss_dry = (w[1].inside * (p.integral(split, l) - w[1].inside_k * (l - split)) + w[1].outside * (p.integral(split, l) - w[1].outside_k * (l - split)));
		const double to_wet = g0 * (foot - wet) - g1 * (wet - dry) - loss_wet, to_dry = g1 * (wet - dry) - loss_dry;
		wet += dt * to_wet / c_wet;
		dry += dt * to_dry / c_dry;
	}
	double ref_wet = 0.0, ref_dry = 0.0;
	for (int i = 0; i < n; ++i) {
		((i + 0.5) * dx < split ? ref_wet : ref_dry) += t[static_cast<size_t>(i)];
	}
	ref_wet /= split / dx;
	ref_dry /= (l - split) / dx;
	const Profile p(wall(), foot, split, wet, dry);
	MESSAGE("after two minutes: the wet wall " << wet - 273.15 << " C (the nodes' " << ref_wet - 273.15 << "), the dry " << dry - 273.15 << " C (" << ref_dry - 273.15 << ")");
	CHECK(std::fabs(wet - ref_wet) < 0.5);
	CHECK(std::fabs(dry - ref_dry) < 1.0);
	double worst = 0.0;
	for (int i = 0; i < n; i += 10) {
		const double s = (i + 0.5) * dx;
		worst = std::max(worst, std::fabs(p.at(s) - t[static_cast<size_t>(i)]));
		MESSAGE("  at " << s * 100.0 << " cm: the profile " << p.at(s) - 273.15 << " C, the nodes " << t[static_cast<size_t>(i)] - 273.15);
	}
	MESSAGE("the profile off the nodes by at most " << worst << " K");
	CHECK(worst < 2.0);
}

TEST_CASE("wall profile: WP1 holds a wall's profile to its cells, continuous at its split and passing nothing at its brim, and fires on each corrupted (Stage 591)") {
	const double l = 0.10, split = 0.04;
	const std::vector<Segment> wall{ segment(split, 300.0, 333.15, 10.0, 293.15), segment(l - split, 5.0, 313.15, 10.0, 293.15) };
	const Profile p(wall, 335.15, split, 330.0, 318.0);
	CHECK(lab::walls::check_WP1(p, 330.0, 318.0).empty());
	const auto at = [&](double s) { return p.at(s); };
	const auto heat = [&](double s) { return p.heat(s); };
	const auto mean = [&](double a, double b) { return p.mean(a, b); };
	// its cells' temperatures not what it holds
	CHECK(lab::walls::check_WP1(p, 330.001, 318.0).find("WP1: the wet wall") == 0);
	CHECK(lab::walls::check_WP1(p, 330.0, 317.999).find("WP1: the dry wall") == 0);
	// a step in its temperature at the split, and in its heat
	const auto stepped = [&](double s) { return p.at(s) + (s > split ? 0.01 : 0.0); };
	CHECK(lab::walls::check_WP1(stepped, heat, mean, split, l, 330.0, 318.0).find("WP1: the profile parts") == 0);
	const auto kinked = [&](double s) { return p.heat(s) * (s > split ? 1.01 : 1.0); };
	CHECK(lab::walls::check_WP1(at, kinked, mean, split, l, 330.0, 318.0).find("WP1: the heat along the glass parts") == 0);
	// heat leaving by its brim
	const auto leaking = [&](double s) { return p.heat(s) + (s >= l ? 1e-6 : 0.0); };
	CHECK(lab::walls::check_WP1(at, leaking, mean, split, l, 330.0, 318.0).find("WP1: the brim passes") == 0);
}

TEST_CASE("wall profile: a split a rounding away from where a stretch of wall ends is that end, with no sliver of wall cut between them (Stage 992)") {
	// a syringe's wall as a random play met it: wet to 5.9641 cm, its air over it; the stretches' lengths add up to
	// 4e-14 m short of the split, or past it
	const double wet = 0.059641, dry = 0.089859, along = 2.9e-4;
	const auto stretch = [&](double length, double exchange, double far) {
		Segment s;
		s.length = length;
		s.along = along;
		s.heat = 300.0;
		s.outside = exchange;
		s.outside_k = far;
		return s;
	};
	const std::vector<Segment> wall{ stretch(wet, 1.35, 318.1), stretch(dry, 0.87, 293.15) };
	const Profile exact(wall, 293.95, wet, 293.95, 293.95);
	const double g = exact.admittance_w_k(1);
	CHECK(g > 0.02);
	CHECK(g < 0.05); // (along (m wet + m dry), some 0.036 W/K)
	for (const double off : { 4e-14, -4e-14, 9e-13, -9e-13 }) {
		CAPTURE(off);
		const Profile p(wall, 293.95, wet + off, 293.95, 293.95);
		CHECK(p.split() == exact.split());
		CHECK(p.admittance_w_k(1) == g); // (a sliver's, its along over its length: 7e9 W/K)
		CHECK(p.heat(0.05) == exact.heat(0.05));
		CHECK(lab::walls::check_WP1(p, 293.95, 293.95).empty());
	}
	// a split that is not at an end is cut where it is
	const Profile apart(wall, 293.95, wet + 1e-6, 293.95, 293.95);
	CHECK(apart.split() == wet + 1e-6);
}

TEST_CASE("wall profile: WP3, a crucible's wall warmed fast from its foot lies between what it touches and holds, where its cells' own sources alone took its rim below the room, and WP3 fires on that (Stage 591)") {
	// 2.85 cm of porcelain over a burner: its floor at 447 C, its wet wall (1.9 mm, by a bed) at 410 C, its dry wall
	// at 79 C (its gas inside at 270 C, h 10; the room outside at 20 C, h 10): the dry wall's one source, which brings
	// its mean down, took its rim below anything it touches (Stage 591's lab, 30 s over a burner: -58 C; these round numbers, -28 C)
	const double l = 0.0285, split = 0.0019, foot = 720.56, wet = 683.4, dry = 352.03;
	const std::vector<Segment> wall{ segment(split, 2000.0, 543.0, 10.0, 293.15), segment(l - split, 10.0, 543.0, 10.0, 293.15) };
	std::vector<double> knots;
	for (int j = 0; j < 32; ++j) {
		knots.push_back(l * (j + 0.5) / 32.0);
	}
	const Profile p(wall, foot, split, wet, dry, knots);
	CHECK(p.low() == doctest::Approx(293.15));
	CHECK(p.high() == doctest::Approx(720.56));
	double fitted_least = 1e9, least = 1e9, most = 0.0;
	for (int k = 0; k <= 200; ++k) {
		fitted_least = std::min(fitted_least, p.sourced_at(l * k / 200.0));
		least = std::min(least, p.at(l * k / 200.0));
		most = std::max(most, p.at(l * k / 200.0));
	}
	MESSAGE("its cells' own sources: the rim at " << p.sourced_at(l) - 273.15 << " C, the least " << fitted_least - 273.15 << " C; bounded by a share of "
			<< p.bounded() << ": " << least - 273.15 << " to " << most - 273.15 << " C, the rim at " << p.at(l) - 273.15 << " C");
	CHECK(fitted_least < 293.15 - 10.0);
	CHECK(p.bounded() > 0.0);
	CHECK(p.bounded() <= 1.0);
	CHECK(lab::walls::check_WP3(p).empty());
	CHECK(lab::walls::check_WP1(p, wet, dry).empty());
	CHECK(least >= 293.15 - 1e-6);
	CHECK(most <= 720.56 + 1e-6);
	// the self-test: its cells' own sources alone, the profile before WP3 held it, fire
	const auto alone = [&](double s) { return p.sourced_at(s); };
	CHECK(lab::walls::check_WP3(alone, split, l, p.low(), p.high(), knots).find("WP3: the wall's profile is") == 0);
	// and a knot read a kelvin over the highest, the rest held
	const auto hot = [&](double s) { return p.at(s) + (std::fabs(s - knots[5]) < 1e-12 ? 430.0 : 0.0); };
	CHECK(lab::walls::check_WP3(hot, split, l, p.low(), p.high(), knots).find("WP3: the wall's profile is") == 0);
	// a wall far from bounds is left as its cells' sources make it, bit for bit
	const Profile mild(wall, foot, split, 690.0, 560.0, knots);
	CHECK(mild.bounded() == 0.0);
	CHECK(mild.at(0.02) == mild.sourced_at(0.02));
}

TEST_CASE("wall profile: WP3 bounds it at every height continuously: the share of its bound rises from nought as a dry wall cools past what its cells' sources can hold, with no step (Stage 591)") {
	const double l = 0.0285, split = 0.0019, foot = 720.56, wet = 683.4;
	const std::vector<Segment> wall{ segment(split, 2000.0, 543.0, 10.0, 293.15), segment(l - split, 10.0, 543.0, 10.0, 293.15) };
	double was = -1.0, at_was = 0.0, worst_step = 0.0;
	for (double dry = 560.0; dry > 300.0; dry -= 0.05) {
		const Profile p(wall, foot, split, wet, dry);
		CHECK(lab::walls::check_WP3(p).empty());
		CHECK(lab::walls::check_WP1(p, wet, dry).empty());
		if (was >= 0.0) {
			worst_step = std::max(worst_step, std::fabs(p.at(l) - at_was));
		}
		was = p.bounded();
		at_was = p.at(l);
	}
	MESSAGE("the rim's most change a 0.05 K step of the dry wall: " << worst_step << " K");
	CHECK(worst_step < 1.0);
}

TEST_CASE("wall profile: a foam cup's wall conducts nothing along it: each height is what it exchanges makes it, each cell's mean its own, its split no join (Stage 591)") {
	// (the specific heat's cup: polystyrene foam, its conductivity none, its loss its own) a cold liquid inside to 1 mm,
	// the room outside
	const std::vector<Segment> wall{ Segment{ 0.001, 0.0, 81.15, 289.64, 0.967, 293.15, 23.42 }, Segment{ 0.0855, 0.0, 0.699, 289.64, 1.250, 293.15, 31.88 } };
	const Profile p(wall, 293.15, 0.001, 293.0, 292.5, {}, 0.005);
	CHECK(!p.joined());
	CHECK(lab::walls::check_WP1(p, 293.0, 292.5).empty());
	CHECK(lab::walls::check_WP3(p).empty());
	CHECK(std::fabs(p.mean(0.0, 0.001) - 293.0) < 1e-9);
	CHECK(std::fabs(p.mean(0.001, 0.0865) - 292.5) < 1e-9);
	CHECK(std::fabs(p.heat(0.04)) < 1e-12);
	// one height as another over a stretch that exchanges alike
	CHECK(std::fabs(p.at(0.02) - p.at(0.07)) < 1e-9);
}

TEST_CASE("WP3 holds a burner-warmed flask's wall whose fit dips 18 K under the room: its 14 cm piece read by parts to each of its 9 mm decay lengths, two since Stage 653 (Stage 591)") {
	// (the flask of "water poured into a hot flask", test_walls, after 300 s over a burner: its floor 640 K, its wet wall a
	// millimetre at 628 K, its dry wall 296.35 K. With eight parts to its 14 cm piece the hot first 2 cm were one node,
	// and no shares were found)
	const std::vector<lab::walls::Segment> sg{
		{0.0010000000000075831,0.0011121756128854221,1.5238602762817313,340.42999999999995,6.4705294596942142,293.14999999999998,2333.4978737385823},
		{0.14187599999999242,0.00018209476529564144,0.92360851036584746,340.43000000000001,1.456662503529712,293.14999999999998,423.90748464297315} };
	const std::vector<double> rd{ -0.001062,0.0022324375,0.006697312500000001,0.0111621875,0.0156270625,0.0200919375,0.024556812500000001,0.029021687500000001,0.033486562499999997,0.037951437499999997,0.042416312500000004,0.046881187500000004,0.051346062500000005,0.055810937499999998,0.060275812499999998,0.064740687500000005,0.069205562499999998,0.073670437500000005,0.078135312499999998,0.082600187500000005,0.087065062499999998,0.091529937500000005,0.095994812499999999,0.10045968750000001,0.1049245625,0.10938943750000001,0.1138543125,0.11831918750000001,0.1227840625,0.12724893749999999,0.1317138125,0.13617868750000001,0.14064356249999999 };
	const lab::walls::Profile p(sg, 640.15999999999997, 0.0010000000000075831, 628.11000000000001, 296.35000000000002, rd, 0.0050000000000000001);
	CHECK(p.sourced_at(0.08) < 276.0);
	CHECK(p.bounded() == 1.0);
	CHECK(lab::walls::check_WP3(p).empty());
	CHECK(p.mean(0.0, p.split()) == doctest::Approx(628.11).epsilon(1e-9));
	CHECK(p.mean(p.split(), p.length()) == doctest::Approx(296.35).epsilon(1e-9));
}

TEST_CASE("WP2 by side: what lies inside and outside a knot moves only by its own side's faces, and the check fires on a trace that moves dew across (Stage 591)") {
	using lab::walls::SideRow;
	const std::vector<double> in{ 4.0, 0.0, 1.0 }, out{ 0.0, 6.0, 2.0 };
	// a step: the inside's face gave back 1 at knot 0, the outside's took 3 at knot 1 and 0.5 at knot 2
	const std::vector<SideRow> rows{ { 0, false, -1.0 }, { 1, true, 3.0 }, { 2, true, 0.5 } };
	CHECK(lab::walls::check_WP2_sides(rows, in, out, { 3.0, 0.0, 1.0 }, { 0.0, 9.0, 2.5 }).empty());
	// corrupted: knot 1's new dew laid inside, as one pool would have it
	CHECK(lab::walls::check_WP2_sides(rows, in, out, { 3.0, 3.0, 1.0 }, { 0.0, 6.0, 2.5 }).find("inside at knot 1") != std::string::npos);
	// corrupted: what lay outside at knot 2 given to the inside's gas (the plunger's strip, Charles's syringe)
	CHECK(lab::walls::check_WP2_sides({ { 2, false, -2.0 } }, in, out, { 4.0, 0.0, 1.0 }, { 0.0, 6.0, 0.0 }).find("inside at knot 2") != std::string::npos);
	CHECK(lab::walls::check_WP2_sides({ { 2, false, -1.0 } }, in, out, { 4.0, 0.0, 1.0 }, { 0.0, 6.0, 1.0 }).find("at knot 2") != std::string::npos);
	// a row at a knot the wall has not
	CHECK(lab::walls::check_WP2_sides({ { 3, false, 1.0 } }, in, out, in, out).find("knot 3") != std::string::npos);
}

TEST_CASE("WP3 holds a sealed beaker's wall whose wet cell is at its water's temperature over a cooler floor: its shares' ramp read by parts of its own (Stage 591)") {
	// (test_knob_areas: a beaker of water at 78 C carried into an area with the room's loss off. Its wet cell at its
	// water's 351.10 K, its floor 0.2 K under, its dry wall 1.5 K under: the shares are there to be found (the wet's 0.92
	// up, the dry's 0.97 down), but read by the pieces' own Simpson parts a ramp of a hundredth of a millimetre lay on a
	// node, a third of a 4 mm part of glass taken to the other cell's share, and none were found)
	const std::vector<lab::walls::Segment> sg{
		{0.029745000000006738,0.00028572156865868417,3.1575358327413969,351.10000000000002,0,0,616.23112016397988},
		{0.062658999999993276,0.00028572156865868417,1.0519593062759771,351.10000000000002,0,0,529.89715699701833} };
	std::vector<double> rd;
	for (int k = 0; k < 33; ++k) {
		rd.push_back(-0.001298 + 0.0028876 * k);
	}
	const lab::walls::Profile p(sg, 350.90000000000003, 0.029745000000006738, 351.10000000000002, 349.61000000000001, rd, 0.005);
	CHECK(p.bounded() == 1.0);
	CHECK(lab::walls::check_WP3(p).empty());
	CHECK(p.mean(0.0, p.split()) == doctest::Approx(351.10).epsilon(1e-9));
	CHECK(p.mean(p.split(), p.length()) == doctest::Approx(349.61).epsilon(1e-9));
}

TEST_CASE("WP3's bounds in closed form: a profile's lowest and highest, from each piece's ends and its one turn, are what 20 000 heights read, and none of them past them (Stage 653)") {
	const double l = 0.0285, split = 0.0019;
	std::vector<std::pair<std::vector<Segment>, std::vector<double>>> walls; // (segments; foot, split, wet, dry)
	// the crucible over a burner (its rim's fit below the room), the same mild, a beaker half in hot water, one cooling
	// from a cold floor, a foam cup that conducts nothing along it, and the burner-warmed flask's long piece
	const std::vector<Segment> crucible{ segment(split, 2000.0, 543.0, 10.0, 293.15), segment(l - split, 10.0, 543.0, 10.0, 293.15) };
	walls.push_back({ crucible, { 720.56, split, 683.4, 352.03 } });
	walls.push_back({ crucible, { 720.56, split, 690.0, 560.0 } });
	const std::vector<Segment> beaker{ segment(0.04, 500.0, 353.15, 10.0, 293.15), segment(0.05, 10.0, 330.0, 10.0, 293.15) };
	walls.push_back({ beaker, { 353.0, 0.04, 352.0, 320.0 } });
	walls.push_back({ beaker, { 280.0, 0.04, 340.0, 300.0 } });
	walls.push_back({ { Segment{ 0.001, 0.0, 81.15, 289.64, 0.967, 293.15, 23.42 }, Segment{ 0.0855, 0.0, 0.699, 289.64, 1.250, 293.15, 31.88 } }, { 293.15, 0.001, 293.0, 292.5 } });
	walls.push_back({ { { 0.001, 0.0011121756128854221, 1.5238602762817313, 340.43, 6.4705294596942142, 293.15, 2333.4978737385823 },
							  { 0.141876, 0.00018209476529564144, 0.92360851036584746, 340.43, 1.456662503529712, 293.15, 423.90748464297315 } },
			{ 640.16, 0.001, 628.11, 296.35 } });
	// (and one stretch of glass alone, short against its decay length, its fit turning inside it)
	walls.push_back({ { segment(0.004, 10.0, 293.15, 10.0, 293.15) }, { 350.0, 0.004, 330.0, 330.0 } });
	for (const auto &[segments, c] : walls) {
		const Profile p(segments, c[0], c[1], c[2], c[3]);
		double lo = 0.0, hi = 0.0;
		p.fitted_range(lo, hi);
		double read_lo = 1e300, read_hi = -1e300;
		for (int k = 0; k <= 20000; ++k) {
			const double t = p.sourced_at(p.length() * k / 20000.0);
			read_lo = std::min(read_lo, t);
			read_hi = std::max(read_hi, t);
		}
		CAPTURE(c[3]);
		CHECK(lo <= read_lo + 1e-9);
		CHECK(hi >= read_hi - 1e-9);
		CHECK(read_lo - lo < 1e-6); // (a 20 000th of the wall from its turn: within a micro-kelvin of it)
		CHECK(hi - read_hi < 1e-6);
	}
}
