// Over the brim (GAME_SPEC §11, Stage 264): the brim's hold (lab/surface.hpp) and the rivulet down the outside
// (lab/rivulet.hpp), each held to its source's closed forms.
#include "lab/glassware.hpp"
#include "lab/rivulet.hpp"
#include "lab/surface.hpp"

#include <doctest/doctest.h>

#include <cmath>

using namespace lab;

namespace {
constexpr double PI = 3.14159265358979323846;
// water at 20 C: 72.8 mN/m, 998.2 kg/m^3, 1.002 mPa s; its capillary length, cm
constexpr double GAMMA = 0.0728, RHO = 998.2, MU = 1.002e-3;
const double L_CM = 100.0 * std::sqrt(GAMMA / (RHO * 9.80665));
} // namespace

TEST_CASE("brim: the middle stands l sqrt(2 (1 + sin theta)) over a wide brim (Gibbs' edge, Laplace's first integral) (Stage 264)") {
	for (const double theta_deg : { 0.0, 20.0, 30.0, 60.0 }) {
		const double theta = theta_deg * PI / 180.0;
		surface::Liquid water;
		water.length = L_CM;
		water.wall_cos = std::cos(theta);
		const surface::Brim b = surface::brim(water, 5.0);
		const double law = L_CM * std::sqrt(2.0 * (1.0 + std::sin(theta)));
		MESSAGE("theta " << theta_deg << " degrees: " << b.height * 10.0 << " mm over the brim (the law's " << law * 10.0 << ")");
		CHECK(b.height == doctest::Approx(law).epsilon(1e-9));
	}
	surface::Liquid clean; // water on clean glass: 3.86 mm (l = 2.73 mm)
	clean.length = L_CM;
	CHECK(surface::brim(clean, 5.0).height * 10.0 == doctest::Approx(3.86).epsilon(2e-3));
}

TEST_CASE("brim: a wide mouth holds its level less its edge's; a narrow one a cap; the hold rises with the mouth, no step (Stage 264)") {
	surface::Liquid water;
	water.length = L_CM;
	const double h = surface::brim(water, 5.0).height;
	// a 250 mL beaker's brim, 3.5 cm: the level over the mouth less a quarter circle's want of it all round
	const double r = 3.5, wide = PI * r * r * h - 2.0 * PI * r * h * h * (1.0 - PI / 4.0);
	const double beaker = surface::brim(water, r).volume;
	MESSAGE("a 3.5 cm brim holds " << beaker << " mL of water; a test tube's 0.8 cm " << surface::brim(water, 0.8).volume << " mL");
	CHECK(beaker == doctest::Approx(wide).epsilon(0.02));
	// from one 0.1 mm of radius to the next, up to 4 cm: never less, and never more than the level's ring adds (2 pi r h dr)
	double was = 0.0;
	for (int i = 1; i <= 400; ++i) {
		const double v = surface::brim(water, 0.01 * i).volume;
		CHECK(v >= was);
		CHECK(v - was <= 2.0 * PI * 0.01 * i * h * 0.01 * 1.05 + 1e-9);
		was = v;
	}
	surface::Liquid none;
	CHECK(surface::brim(none, 3.0).volume == 0.0);
}

TEST_CASE("rivulet: its flux is Duffy and Moffatt's small-flux limit of Wilson and Duffy's full form, and its width inverts it (Stage 264)") {
	const rivulet::Liquid water = rivulet::of(RHO, MU, std::cos(30.0 * PI / 180.0));
	const double alpha = 80.0 * PI / 180.0;
	const double m = std::sqrt(RHO * 9.80665 * std::cos(alpha) / GAMMA);
	for (const double ma : { 0.02, 0.05, 0.1 }) {
		const double a = ma / m;
		const double limit = 4.0 * RHO * 9.80665 * std::sin(alpha) * std::pow(water.beta, 3.0) * std::pow(a, 4.0) / (105.0 * MU);
		const double full = rivulet::flux_full(water, GAMMA, a, alpha);
		MESSAGE("ma " << ma << ": the limit " << limit << " m^3/s, the full form " << full);
		CHECK(full == doctest::Approx(limit).epsilon(ma * ma));
		CHECK(rivulet::half_width(water, limit, std::sin(alpha), 0.0) == doctest::Approx(a).epsilon(1e-12));
	}
	// on an upright wall, 10 mL a minute of water at 30 degrees: 1.33 mm each side of its middle
	CHECK(1000.0 * rivulet::half_width(water, 10e-6 / 60.0, 1.0, 0.0) == doctest::Approx(1.33).epsilon(0.01));
	// no wider than its wall: then a sheet, its speed a falling film's mean (Nusselt)
	const double q = 1e-5, most = 1e-3, per = q / (2.0 * most), nu = MU / RHO;
	const double film = std::cbrt(3.0 * nu * per / 9.80665);
	CHECK(rivulet::speed(water, q, 1.0, most) == doctest::Approx(per / film).epsilon(1e-12));
	// a liquid that wets wholly: 5 degrees
	CHECK(rivulet::of(RHO, MU, 1.0).beta == doctest::Approx(rivulet::LEAST_BETA));
}

TEST_CASE("rivulet: its way runs down a beaker's outside from its brim to its foot, or to a bath's liquid (Stage 264)") {
	const glass::Vessel *g = glass::find("beaker", 250.0);
	REQUIRE(g != nullptr);
	const std::vector<rivulet::Place> way = rivulet::down(*g);
	REQUIRE(way.size() > 2);
	CHECK(way.front().y == doctest::Approx(g->height));
	CHECK(way.back().y < 0.5);
	for (size_t i = 1; i < way.size(); ++i) {
		CHECK(way[i].y <= way[i - 1].y + 1e-12);
	}
	const std::vector<rivulet::Place> bath = rivulet::down(*g, 3.0);
	CHECK(bath.back().y == doctest::Approx(3.0));
	const rivulet::Liquid water = rivulet::of(RHO, MU, std::cos(30.0 * PI / 180.0));
	const double slow = rivulet::seconds(water, way, 1e-7), fast = rivulet::seconds(water, way, 1e-5);
	MESSAGE("down a 250 mL beaker's outside: " << slow << " s at 0.1 mL/s, " << fast << " s at 10 mL/s");
	CHECK(slow > fast);
	CHECK(fast > 0.0);
}
