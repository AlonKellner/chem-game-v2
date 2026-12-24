// A drop's splash's shapes (Stage 1186, GAME_SPEC §11 A splash): the table held to its sources' equations, and nothing in
// a splash changing at once (§18 SM1).
#include "lab/drops.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace {

// Bisighini, Cossali, Tropea and Roisman 2010's crater (as Jain et al. 2019, eqs. 3, 4), solved again here, to the depth
// at `tau` = t U / D from 2 on
struct Crater {
	double depth, half, greatest_tau;
};
Crater solve(double fr, double we, double re, double a0, double tau) {
	using State = std::array<double, 4>;
	const auto rate = [&](const State &y) {
		const double a = y[0], da = y[1], z = y[2], dz = y[3];
		return State{ da, -1.5 * da * da / a - 2.0 / (a * a * we) - z / (a * fr) + 1.75 * dz * dz / a - 4.0 * da / (a * a * re),
			dz, -3.0 * da * dz / a - 4.5 * dz * dz / a - 2.0 / fr - 12.0 * dz / (a * a * re) };
	};
	const auto step = [&](const State &y, const State &k, double h) {
		return State{ y[0] + h * k[0], y[1] + h * k[1], y[2] + h * k[2], y[3] + h * k[3] };
	};
	State y{ a0 + 0.34, 0.17, -a0 + 0.54, 0.27 };
	Crater out{ 0.0, 0.0, 0.0 };
	double t = 2.0, last = y[0] + y[2];
	const double h = 2.0e-3;
	for (;;) {
		if (std::fabs(t - tau) <= 0.5 * h) {
			out.depth = y[0] + y[2];
			out.half = std::sqrt(y[0] * y[0] - y[2] * y[2]);
		}
		const State k1 = rate(y), k2 = rate(step(y, k1, h / 2)), k3 = rate(step(y, k2, h / 2)), k4 = rate(step(y, k3, h));
		for (int i = 0; i < 4; ++i) {
			y[i] += h / 6.0 * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
		}
		t += h;
		if (y[0] + y[2] < last || t > 60.0) {
			out.greatest_tau = t - h;
			return out;
		}
		last = y[0] + y[2];
	}
}

} // namespace

TEST_CASE("drop splash: measured, the table's craters are Bisighini's equations solved, and its jets Iqbal's (Stage 1186)") {
	const nlohmann::json j = nlohmann::json::parse(pupil::read("data/splash.json"));
	const double D = 4.57e-3, g = 9.80665;
	const double falls_cm[] = { 1, 2, 5, 10, 20 };
	REQUIRE(j.at("craters").size() == 5);
	for (size_t i = 0; i < 5; ++i) {
		const nlohmann::json &c = j.at("craters")[i];
		const double u = std::sqrt(2.0 * g * falls_cm[i] / 100.0), fr = u * u / (g * D), we = 1000.0 * u * u * D / 0.072, re = u * D / 1.0e-6;
		CHECK(c.at("fr").get<double>() == doctest::Approx(fr).epsilon(0.002));
		const double tau_max = c.at("tau_max").get<double>();
		const Crater at = solve(fr, we, re, 0.79, tau_max);
		CHECK(std::fabs(at.greatest_tau - tau_max) < 0.01);
		CHECK(std::fabs(c.at("depth").back().get<double>() - at.depth) < 0.01);
		CHECK(std::fabs(c.at("half").back().get<double>() - at.half) < 0.01);
		// (at its greatest, within a fifth of the hemisphere the drop's energy would make: D (Fr / 3)^1/4, TDD 1087 §2.1)
		CHECK(at.depth == doctest::Approx(std::pow(fr / 3.0, 0.25)).epsilon(0.2));
		if (tau_max * 0.75 > 2.0) {
			CHECK(std::fabs(c.at("depth")[6].get<double>() - solve(fr, we, re, 0.79, tau_max * 0.75).depth) < 0.01);
		}
	}
	// the jet's: a burette drop's 5 cm fall (Fr 22) has a jet under half its diameter, as none is counted under Fr 75
	const lab::drops::Splash five = lab::drops::splash(0.457, 99.0, 0.27, 0.06);
	CHECK(five.jet / five.drop < 0.5);
}

TEST_CASE("drop splash: nothing in it changes at once, and it is gone at its end (Stage 1186)") {
	for (const double cm_s : { 44.0, 99.0, 198.0, 400.0 }) {
		CAPTURE(cm_s);
		const double total = lab::drops::splash_seconds();
		std::vector<lab::drops::Splash> all;
		for (double age = 0.0; age < total; age += 1.0e-4) {
			all.push_back(lab::drops::splash(0.457, cm_s, 0.27, age));
		}
		double depth = 0, half = 0, jet = 0, ring = 0, rise = 0;
		for (const lab::drops::Splash &s : all) {
			depth = std::max(depth, s.depth), half = std::max(half, s.half), jet = std::max(jet, s.jet), ring = std::max(ring, s.ring), rise = std::max(rise, s.rise);
		}
		CHECK(depth > 0.0);
		for (size_t k = 1; k < all.size(); ++k) {
			const lab::drops::Splash &a = all[k - 1], &b = all[k];
			CHECK(std::fabs(b.depth - a.depth) <= 0.05 * depth);
			CHECK(std::fabs(b.jet - a.jet) <= 0.05 * jet + 1e-9);
			CHECK(std::fabs(b.ring - a.ring) <= 0.05 * ring);
			CHECK(std::fabs(b.rise - a.rise) <= 0.05 * rise);
			CHECK(std::fabs(b.seen - a.seen) <= 0.01);
		}
		// (the crater starts as nothing deep, and the whole ends at nothing seen)
		CHECK(all.front().depth == 0.0);
		CHECK(all.back().seen < 0.001);
		CHECK(lab::drops::splash(0.457, cm_s, 0.27, total).seen == 0.0);
	}
}
