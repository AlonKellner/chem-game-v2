// A drop's splash's law (Stage 1186, GAME_SPEC §11 A splash): its crater Lherm, Deguen, Alboussiere and Landeau 2022's
// energy balance, its Worthington jet as high as Iqbal et al. 2026 measured and none under Michon, Josserand and Seon
// 2017's onset, one law for any drop and liquid by its Froude and Weber numbers; held to Worthington's 1895 drawings of a
// splash; and nothing in a splash changing at once (§18 SM1).
#include "lab/drops.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

constexpr double G = 9.80665; // m/s^2
constexpr double WATER_CM = 0.271; // water's capillary length sqrt(sigma / rho g), 0.072 N/m (cm)

// the greatest of a splash over its life, and when (s)
struct Most {
	double depth = 0.0, depth_s = 0.0, jet = 0.0, jet_s = 0.0, over_s = 0.0;
};
Most most_of(double across_cm, double cm_s, double capillary_cm) {
	Most m;
	for (double age = 0.0; age < 2.0; age += 1.0e-4) {
		const lab::drops::Splash s = lab::drops::splash(across_cm, cm_s, capillary_cm, age);
		if (s.depth > m.depth) {
			m.depth = s.depth, m.depth_s = age;
		}
		if (s.jet > m.jet) {
			m.jet = s.jet, m.jet_s = age;
		}
		if (s.over) {
			m.over_s = age;
			break;
		}
	}
	return m;
}

} // namespace

TEST_CASE("drop splash: measured, the crater is Lherm et al.'s energy balance, its greatest radius and its time their equations (Stage 1186)") {
	// their eqs. 20, 23 and 27, with no surface tension (a capillary length a thousandth of water's) and the drop as dense
	// as the pool: R_max / Ri = (8/3 phi Fr)^1/4, its time the scale t* U / Ri = 4/5 (8/3)^1/8 phi^1/8 xi^1/2 Fr^5/8 times
	// eq. 27's 5/8 B(1/2, 5/8) = 1.6874, phi = Fr^-0.156, xi 0.34, Fr = U^2 / g Ri; at drops and speeds of theirs (Ri 1.7 to
	// 2.7 mm, 1 to 5 m/s)
	const nlohmann::json j = nlohmann::json::parse(pupil::read("data/splash.json"));
	CHECK(j.at("crater").at("phi_fr").get<double>() == -0.156);
	CHECK(j.at("crater").at("xi").get<double>() == 0.34);
	for (const double ri_mm : { 1.7, 2.0, 2.7 }) {
		for (const double u : { 1.5, 3.0, 5.0 }) {
			CAPTURE(ri_mm);
			CAPTURE(u);
			const double ri = ri_mm * 1.0e-3, fr = u * u / (G * ri), phi = std::pow(fr, -0.156);
			const Most m = most_of(0.2 * ri_mm, 100.0 * u, WATER_CM * 1.0e-3);
			CHECK(m.depth * 1.0e-2 == doctest::Approx(ri * std::pow(8.0 / 3.0 * phi * fr, 0.25)).epsilon(0.005));
			CHECK(m.depth_s == doctest::Approx(ri / u * 0.8 * std::pow(8.0 / 3.0, 0.125) * std::pow(phi, 0.125) * std::sqrt(0.34) * std::pow(fr, 0.625) * 1.6874).epsilon(0.01));
		}
	}
	// and with water's tension, its eq. 25: R / R_max = [sqrt(1 + 3/2 Z^-2) - sqrt(6)/2 Z^-1]^1/2, Z = sqrt(Fr phi) Bo (Bo =
	// rho g Ri^2 / sigma)
	for (const double u : { 1.0, 2.0, 4.0 }) {
		CAPTURE(u);
		const double ri = 2.0e-3, fr = u * u / (G * ri), phi = std::pow(fr, -0.156), bo = ri * ri / (WATER_CM * WATER_CM * 1.0e-4), z = std::sqrt(fr * phi) * bo;
		const double r_max = ri * std::pow(8.0 / 3.0 * phi * fr, 0.25) * std::sqrt(std::sqrt(1.0 + 1.5 / (z * z)) - std::sqrt(6.0) / 2.0 / z);
		CHECK(most_of(0.4, 100.0 * u, WATER_CM).depth * 1.0e-2 == doctest::Approx(r_max).epsilon(0.005));
	}
}

TEST_CASE("drop splash: measured, the jet is as high as Iqbal et al. measured at its Weber number, and there is none under Michon et al.'s onset (Stage 1186)") {
	const nlohmann::json j = nlohmann::json::parse(pupil::read("data/splash.json"));
	// Iqbal et al.'s drop: 2.55 mm of water (its Bond number rho g D^2 / sigma, 0.884); each of their points
	const double d = 0.255, bo = d * d / (WATER_CM * WATER_CM);
	CHECK(j.at("jet_bond").get<double>() == doctest::Approx(bo).epsilon(0.003));
	for (const nlohmann::json &p : j.at("jet")) {
		const double fr = p.at(0).get<double>(), u = std::sqrt(fr * G * d * 1.0e-2);
		CAPTURE(fr);
		CHECK(most_of(d, 100.0 * u, WATER_CM).jet / d == doctest::Approx(p.at(1).get<double>()).epsilon(0.01));
	}
	// Michon et al.: no jet from a 2.7 mm water drop let fall from under 8 cm (their Fr 60, We as much)
	const double u60 = std::sqrt(2.0 * G * 0.075);
	CHECK(most_of(0.27, 100.0 * u60, WATER_CM).jet == 0.0);
	// one law, by the Weber number: a burette's 4.6 mm drop from 2 cm (We 25) throws none, from 10 cm (We 126) one some
	// three diameters high; ethanol's (capillary length 0.17 cm) from 5 cm one, as water's from 5 cm hardly any
	CHECK(most_of(0.46, 100.0 * std::sqrt(2.0 * G * 0.02), WATER_CM).jet == 0.0);
	CHECK(most_of(0.46, 100.0 * std::sqrt(2.0 * G * 0.10), WATER_CM).jet / 0.46 == doctest::Approx(2.9).epsilon(0.1));
	CHECK(most_of(0.46, 100.0 * std::sqrt(2.0 * G * 0.05), 0.17).jet > 4.0 * most_of(0.46, 100.0 * std::sqrt(2.0 * G * 0.05), WATER_CM).jet);
}

// Worthington 1895, "The Splash of a Drop" (Project Gutenberg 27125, its text read), Series II: a drop of 1/5 inch (5.1 mm)
// fallen 3 1/5 inches (8.1 cm). At 9.7 ms its hollow (Fig. 3); at 39.2 ms "the hollow flattens out", the drop "near, but
// still below the surface" (Fig. 4), and then "rising as a column" (Figs. 5 to 8, at 97.9 and 109.5 ms); at 167 ms the
// column gone below the surface, a hollow formed again by the flow down (Fig. 9: no longer the splash)
TEST_CASE("drop splash: as Worthington drew it, a hollow at 10 ms, flattened out by 39 ms, a column at 98 and 110 ms, and that gone by 167 ms (Stage 1186)") {
	const double u = 100.0 * std::sqrt(2.0 * G * 0.081);
	const Most m = most_of(0.51, u, WATER_CM);
	CHECK(lab::drops::splash(0.51, u, WATER_CM, 0.0097).depth > 0.5 * m.depth);
	CHECK(lab::drops::splash(0.51, u, WATER_CM, 0.0392).depth < 0.25 * m.depth);
	for (const double t : { 0.0979, 0.1095 }) {
		CAPTURE(t);
		const lab::drops::Splash s = lab::drops::splash(0.51, u, WATER_CM, t);
		CHECK(s.jet > 0.25); // (a column: over half the drop's diameter)
		CHECK(s.depth == 0.0);
	}
	CHECK(lab::drops::splash(0.51, u, WATER_CM, 0.167).over);
}

TEST_CASE("drop splash: nothing in it changes at once, it starts at nothing and it ends at nothing (Stage 1186)") {
	for (const double capillary : { WATER_CM, 0.17 }) {
		for (const double fall_cm : { 1.0, 2.0, 5.0, 10.0, 20.0, 40.0 }) {
			CAPTURE(capillary);
			CAPTURE(fall_cm);
			const double u = 100.0 * std::sqrt(2.0 * G * fall_cm * 1.0e-2);
			const Most m = most_of(0.46, u, capillary);
			REQUIRE(m.over_s > 0.0);
			CHECK(m.depth > 0.0);
			lab::drops::Splash was = lab::drops::splash(0.46, u, capillary, 0.0);
			CHECK(was.depth == 0.0);
			CHECK(was.jet == 0.0);
			for (double age = 1.0e-4; age < m.over_s + 2.0e-4; age += 1.0e-4) {
				const lab::drops::Splash s = lab::drops::splash(0.46, u, capillary, age);
				CHECK(std::fabs(s.depth - was.depth) <= 0.05 * m.depth);
				CHECK(std::fabs(s.half - was.half) <= 0.05 * m.depth);
				CHECK(std::fabs(s.jet - was.jet) <= 0.05 * m.jet + 1.0e-9);
				if (s.over) {
					CHECK(s.depth == 0.0);
					CHECK(s.jet == 0.0);
				}
				was = s;
			}
		}
	}
}
