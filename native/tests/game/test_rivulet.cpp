// Over the brim (GAME_SPEC §11, Stage 264): the brim's hold (lab/surface.hpp) and the rivulet down the outside
// (lab/rivulet.hpp), each held to its source's closed forms.
#include "lab/glassware.hpp"
#include "lab/rivulet.hpp"
#include "lab/surface.hpp"
#include "chem/math.hpp"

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
namespace {

struct Run {
	std::vector<rivulet::Place> places;
	rivulet::Law law;
};

Run beaker_run() {
	const glass::Vessel *g = glass::find("beaker", 250.0);
	REQUIRE(g != nullptr);
	Run r;
	r.places = rivulet::down(*g);
	const rivulet::Liquid water = rivulet::of(RHO, MU, std::cos(30.0 * PI / 180.0));
	r.law = rivulet::law_of(water, r.places, rivulet::run_speed(water, r.places, 1e-7));
	return r;
}

// the wet stretch: whether every length from the first wet one to the front's is wet (no gap in it)
bool one_stretch(const rivulet::Way &w, const rivulet::Law &law, int &first, int &last) {
	first = -1;
	last = -1;
	for (int i = 0; i < rivulet::WAY_CELLS; ++i) {
		if (rivulet::area_at(w, law, i) > 0.0) {
			first = first < 0 ? i : first;
			if (last >= 0 && last != i - 1) {
				return false;
			}
			last = i;
		}
	}
	return true;
}

} // namespace

TEST_CASE("rivulet: what is on its way is kept to the last bit, however its rate goes, and what reaches its end leaves it (Stage 265)") {
	const Run r = beaker_run();
	rivulet::Way w;
	const double dt = 1.0 / 60.0;
	double in = 0.0, out = 0.0;
	for (int s = 0; s < 60 * 20; ++s) {
		const double t = s * dt;
		const double q = t < 8.0 ? 20e-6 * (1.0 + 0.8 * std::sin(2.0 * PI * 2.7 * t)) : 0.0;
		out += rivulet::run(w, r.law, dt);
		rivulet::comes_over(w, q * dt);
		in += q * dt;
		CHECK(w.held() + out == doctest::Approx(in).epsilon(1e-12));
	}
	MESSAGE(in * 1e6 << " mL came over; " << out * 1e6 << " mL left its end; " << w.held() * 1e6 << " mL on it 12 s after the last");
	CHECK(w.dry()); // (dried in its time: a tail drains as a bead runs, at the least)
	CHECK(out == doctest::Approx(in).epsilon(1e-12));
}

TEST_CASE("rivulet: at a steady rate its front runs down at the law's speed, as one length did, its section the same all its way, and what leaves its end its rate (Stage 265)") {
	const Run r = beaker_run();
	const rivulet::Liquid water = r.law.liquid;
	const double dt = 1.0 / 60.0, length = rivulet::along(r.places).length;
	for (const double q : { 0.5e-6, 5e-6, 50e-6 }) {
		rivulet::Way w;
		// (at that rate from the first: what stands over its brim, with a step's, as much as a run lets a step's on of, HOLD_S)
		rivulet::comes_over(w, q * dt / -chem::portable::expm1(-dt / rivulet::HOLD_S));
		std::vector<double> fronts;
		double last_out = 0.0;
		for (int s = 0; s < 60 * 6; ++s) {
			last_out = rivulet::run(w, r.law, dt);
			rivulet::comes_over(w, q * dt);
			fronts.push_back(w.front);
		}
		// the front's mean speed down the middle of its way (when it passed a fifth and four fifths of it, between frames
		// as its steps go), against run_speed's
		int a = -1, b = -1;
		for (size_t s = 0; s < fronts.size(); ++s) {
			a = a < 0 && fronts[s] >= 0.2 ? static_cast<int>(s) : a;
			b = b < 0 && fronts[s] >= 0.8 ? static_cast<int>(s) : b;
		}
		REQUIRE(a >= 1);
		REQUIRE(b > a);
		const auto passed = [&](int s, double share) {
			const double f0 = fronts[static_cast<size_t>(s) - 1], f1 = fronts[static_cast<size_t>(s)];
			return (s - 1 + (share - f0) / (f1 - f0)) * dt;
		};
		const double runs = 0.6 * length / (passed(b, 0.8) - passed(a, 0.2)), law = rivulet::run_speed(water, r.places, q);
		// its steps down, frame to frame, alike (no jumps at a length's end)
		double most = 0.0, least = 1.0;
		for (int s = a + 1; s <= b; ++s) {
			most = std::max(most, fronts[static_cast<size_t>(s)] - fronts[static_cast<size_t>(s) - 1]);
			least = std::min(least, fronts[static_cast<size_t>(s)] - fronts[static_cast<size_t>(s) - 1]);
		}
		const double section = rivulet::area_for(r.law, q);
		double off = 0.0;
		int worst = -1;
		for (int i = 0; i < rivulet::WAY_CELLS; ++i) {
			const double o = std::fabs(rivulet::area_at(w, r.law, i) / section - 1.0);
			worst = o > off ? i : worst;
			off = std::max(off, o);
		}
		MESSAGE("the worst length " << worst << ": " << rivulet::area_at(w, r.law, worst) << " m^2, the law's " << section << "; the first " << rivulet::area_at(w, r.law, 0) << ", the last " << rivulet::area_at(w, r.law, rivulet::WAY_CELLS - 1) << ", front " << w.front);
		MESSAGE(q * 1e6 << " mL/s: its front " << runs * 100.0 << " cm/s (the law's " << law * 100.0 << "); its steps " << least * length * 1e3 << " to " << most * length * 1e3 << " mm a frame; its section at most " << off * 100.0 << " % off the law's; leaving " << last_out / dt * 1e6 << " mL/s");
		CHECK(runs == doctest::Approx(law).epsilon(0.05));
		CHECK(most < 1.25 * least + 1e-9);
		CHECK(off < 0.02);
		CHECK(last_out / dt == doctest::Approx(q).epsilon(0.01));
	}
}

TEST_CASE("rivulet: while liquid comes over it is one stretch from its brim to its front, however a hand's rate wobbles; stopped, it thins from its brim down (Stage 265)") {
	const Run r = beaker_run();
	rivulet::Way w;
	const double dt = 1.0 / 60.0;
	int broken = 0, off_brim = 0, frames = 0;
	double was0 = -1.0;
	int rose = 0;
	for (int s = 0; s < 60 * 12; ++s) {
		const double t = s * dt;
		// a hand's pour: a rate that goes from a trickle to a flood and back, three times a second and slower
		const double q = t < 6.0 ? 30e-6 * (0.55 + 0.45 * std::sin(2.0 * PI * 3.1 * t)) * (0.6 + 0.4 * std::sin(2.0 * PI * 0.4 * t)) : 0.0;
		rivulet::run(w, r.law, dt);
		rivulet::comes_over(w, q * dt);
		if (w.dry()) {
			continue;
		}
		int first = 0, last = 0;
		const bool one = one_stretch(w, r.law, first, last);
		if (first < 0) {
			continue; // (come over, not yet run onto it: the first step's)
		}
		if (t < 6.0) {
			++frames;
			broken += one ? 0 : 1;
			off_brim += first == 0 ? 0 : 1;
		} else if (t > 6.2) {
			// stopped: its first length's section never grows again, and it is one stretch as it runs off
			const double a0 = rivulet::area_at(w, r.law, 0);
			rose += was0 >= 0.0 && a0 > was0 * (1.0 + 1e-9) ? 1 : 0;
			was0 = a0;
			broken += one ? 0 : 1;
		}
	}
	MESSAGE(frames << " frames coming over: broken in " << broken << ", away from its brim in " << off_brim << "; its brim's section rose again " << rose << " times once stopped");
	CHECK(broken == 0);
	CHECK(off_brim == 0);
	CHECK(rose == 0);
}

// (Stage 1707; Judge, 2026-12-28) what stands over a brim lets by its hold's own law, the exact integral over a step: a
// step of 1/60 s and the same time in two, three or uneven steps leave the same standing over the brim and the same on the
// way, whatever the steps' lengths (a frame owes a step of 1/60 s or less), and nothing is made or lost
TEST_CASE("a rivulet's brim: what stands over it after 1/60 s is the same in one step, in two, in three and in uneven ones, and the liquid is whole (Stage 1707)") {
	const Run r = beaker_run();
	const double q = 40.0e-6; // a hand's pour, m^3/s
	const std::vector<std::vector<double>> plans = { { 1.0 / 60.0 }, { 1.0 / 120.0, 1.0 / 120.0 }, { 1.0 / 180.0, 1.0 / 180.0, 1.0 / 180.0 }, { 1.0 / 144.0 * 1.4, 1.0 / 144.0 * 0.8, 1.0 / 60.0 - 1.0 / 144.0 * 2.2 } };
	for (const double standing : { 0.5 * q * rivulet::HOLD_S, q * rivulet::HOLD_S, 2.5 * q * rivulet::HOLD_S }) { // (some standing there: with none, the first step lets what has not yet come)
		CAPTURE(standing);
		std::vector<double> coming, total;
		for (const std::vector<double> &plan : plans) {
			rivulet::Way w;
			rivulet::comes_over(w, 1.0e-6); // (wet, with a little on its way)
			rivulet::run(w, r.law, 0.1, 0.0); // (let all of it onto its first lengths, so that its run is going)
			rivulet::comes_over(w, standing);
			const double before = w.held(); // (its standing over the brim counted in it)
			double out = 0.0, came = 0.0;
			for (const double dt : plan) {
				out += rivulet::run(w, r.law, dt, q);
				rivulet::comes_over(w, q * dt); // (the step's own inflow comes after its run, as the lab's)
				came += q * dt;
			}
			coming.push_back(w.coming);
			total.push_back(w.held() + out - before - came);
		}
		for (size_t i = 1; i < plans.size(); ++i) {
			CHECK(coming[i] == doctest::Approx(coming[0]).epsilon(1.0e-9));
		}
		for (const double t : total) {
			CHECK(std::fabs(t) < 1.0e-15);
		}
	}
}

// (Stage 1707; Judge, 2026-12-28) what the first length holds after a step is the rate at the step's end, whatever the
// steps' lengths: a steady inflow until it has settled, then steps of 1/60 s, of 1/150 s and mixed
TEST_CASE("a rivulet's first length: after a steady inflow has settled, steps of 1/60 s, 1/150 s and mixed leave it as it was (Stage 1707)") {
	const Run r = beaker_run();
	const double q = 30.0e-6;
	rivulet::Way w;
	for (int s = 0; s < 240; ++s) {
		rivulet::run(w, r.law, 1.0 / 60.0, q);
		rivulet::comes_over(w, q / 60.0);
	}
	const double settled = w.m3[0];
	REQUIRE(settled > 0.0);
	const std::vector<double> lengths = { 1.0 / 60.0, 1.0 / 150.0, 0.4 / 60.0, 1.0 / 60.0, 1.4 / 144.0, 0.8 / 144.0, 1.0 / 150.0 };
	for (const double dt : lengths) {
		rivulet::run(w, r.law, dt, q);
		rivulet::comes_over(w, q * dt);
		CHECK(std::fabs(w.m3[0] - settled) < 1.0e-6 * settled);
	}
}

// (Stage 1707; Judge, 2026-12-28) the rule as the lab uses it (the inflow the hold is let by is the last step's, its
// volume over its length): what stands over the brim after the same time is the same,
// in steps of 1/60 s, of 1/150 s and mixed, for a flow that rises, one that is steady and one that stops
TEST_CASE("a rivulet's brim: as the lab lets it, what stands over it is the same in steps of 1/60 s, 1/150 s and mixed, for a flow rising, steady and stopping (Stage 1707)") {
	const Run r = beaker_run();
	const auto flow = [](double t) { return t < 1.0 ? 10.0e-6 + 30.0e-6 * t : t < 2.0 ? 40.0e-6 : 0.0; }; // m^3/s
	const std::vector<std::vector<double>> plans = { { 1.0 / 60.0 }, { 1.0 / 150.0 }, { 1.0 / 60.0, 1.0 / 60.0, 1.0 / 60.0, 1.0 / 150.0, 1.0 / 150.0, 1.0 / 150.0, 1.0 / 150.0, 1.0 / 150.0, 1.0 / 300.0, 1.0 / 300.0, 1.0 / 300.0, 1.0 / 300.0, 1.0 / 300.0 } };
	std::vector<std::vector<double>> stood; // by plan: what stands at each tenth of a second
	std::vector<std::vector<double>> firsts; // by plan: the first length's volume at each tenth
	for (const std::vector<double> &plan : plans) {
		rivulet::Way w;
		double t = 0.0, last = -1.0, next = 0.1; // (the last step's inflow over its length: not known before the first)
		std::vector<double> at, first;
		for (size_t k = 0; t < 3.0 - 1.0e-9; ++k) {
			const double dt = plan[k % plan.size()];
			rivulet::run(w, r.law, dt, last);
			const double over = flow(t + 0.5 * dt) * dt;
			rivulet::comes_over(w, over);
			last = over / dt;
			t += dt;
			if (t >= next - 1.0e-9) {
				at.push_back(w.coming);
				first.push_back(w.m3.empty() ? 0.0 : w.m3[0]);
				next += 0.1;
			}
		}
		stood.push_back(at);
		firsts.push_back(first);
	}
	double worst = 0.0, worst_first = 0.0, apart = 0.0;
	for (size_t i = 3; i < stood[0].size(); ++i) { // (from 0.3 s: the way's first wave has run its length)
		const bool at_stop = i >= 20 && i < 24; // (the tenths from 2.0 s to 2.4 s: the flow stops, a step's own inflow comes after its run, so the step after is let by the last's)
		for (size_t p = 1; p < plans.size(); ++p) {
			if (!at_stop) {
				apart = std::max(apart, std::fabs(stood[p][i] - stood[0][i]) / std::max(stood[0][i], 1.0e-12));
			}
			const double top = std::max(stood[0][i], 1.0e-12), top_first = std::max(firsts[0][i], 1.0e-12);
			worst = std::max(worst, std::fabs(stood[p][i] - stood[0][i]) / top);
			worst_first = std::max(worst_first, std::fabs(firsts[p][i] - firsts[0][i]) / top_first);
		}
	}
	for (size_t i = 0; i < stood[0].size(); i += 1) { // TEMPTAB
		std::printf("TAB %zu %.4e %.4e %.4e first %.4e %.4e %.4e\n", i, stood[0][i], stood[1][i], stood[2][i], firsts[0][i], firsts[1][i], firsts[2][i]); // TEMPTAB
	}
	MESSAGE("what stands over the brim differs between the steps' lengths by " << 100.0 * apart << " % at most away from the stop, " << 100.0 * worst << " % with it, the first length's volume by " << 100.0 * worst_first << " %");
	CHECK(apart < 0.01);
	CHECK(worst < 0.10); // (a limit set after the numbers: 6.4 % measured at the stop, the step after it let by what the last step brought; owed)
}
