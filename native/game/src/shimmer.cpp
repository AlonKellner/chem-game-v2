// Heat shimmer (GAME_SPEC §12.5, Heat shimmer; Stage 319): what each flame's shimmer is drawn by.
#include "lab/shimmer.hpp"

#include "chem/math.hpp"
#include "lab/shimmer_data.hpp"
#include "nlohmann/json.hpp"

#include <algorithm>
#include <cmath>

namespace lab::shimmer {

namespace pm = chem::portable;

const Constants &constants() {
	static const Constants c = [] {
		Constants o;
		const nlohmann::json j = nlohmann::json::parse(SHIMMER_JSON);
		o.refractivity = j.at("air").at("refractivity").get<double>();
		o.kelvin = j.at("air").at("kelvin").get<double>();
		o.spread = j.at("plume").at("spread").get<double>();
		o.froude = j.at("plume").at("froude").get<double>();
		o.intensity = j.at("turbulence").at("intensity").get<double>();
		o.path_share = j.at("turbulence").at("path_share").get<double>();
		o.lit_share = j.at("turbulence").at("lit_share").get<double>();
		o.draught_m_s = j.at("sway").at("draught_m_s").get<double>();
		o.tilt_most = j.at("sway").at("tilt_most").get<double>();
		o.least_px = j.at("least_px").get<double>();
		o.eye_rad = j.at("eye").at("acuity_rad").get<double>();
		o.eye_to_wall_m = j.at("eye").at("to_wall_m").get<double>();
		return o;
	}();
	return c;
}

double refractivity(double kelvin) {
	const Constants &c = constants();
	return kelvin > 0.0 ? c.refractivity * c.kelvin / kelvin : 0.0;
}

std::array<double, 8> Shape::slots() const {
	return { half_width_m > 0.0 ? refractivity / half_width_m : 0.0, tilt, origin, rise, turbulence, steepest, tip, least };
}

Shape of(const flame_field::Field &f, const flame_field::Look &look, double room_kelvin) {
	using namespace flame_field;
	const double drawn = look.drawn;
	const Constants &c = constants();
	Shape s;
	if (!(f.half_width_m > 0.0) || !(f.height_m > 0.0) || !(drawn > 0.0)) {
		return s;
	}
	s.refractivity = refractivity(room_kelvin) * drawn;
	s.half_width_m = f.half_width_m * drawn;
	// its top row's width: a Gaussian's e-width from its second moment (<x^2> = b^2 / 2), in half widths; its plume's
	// virtual origin that width over its spread under it
	double sum = 0.0, moment = 0.0, steepest = 0.0;
	for (int x = 0; x < GRID_X; ++x) {
		const double share = (x + 0.5) / GRID_X, col = std::max(static_cast<double>(f.at(x, GRID_Z - 1, HOT)), 0.0);
		sum += col;
		moment += col * share * share;
		if (x > 0) {
			steepest = std::max(steepest, std::abs(col - std::max(static_cast<double>(f.at(x - 1, GRID_Z - 1, HOT)), 0.0)) * GRID_X);
		}
	}
	const double width = sum > 0.0 ? std::sqrt(2.0 * moment / sum) : 1.0;
	s.origin = std::max(width, 0.05) / c.spread;
	// its rise at its box's top: froude times sqrt(g H), in its half widths a second
	s.rise = c.froude * std::sqrt(9.81 * f.height_m * drawn) / s.half_width_m;
	s.turbulence = c.intensity * std::sqrt(c.path_share);
	s.steepest = steepest;
	// where its light ends: each row's brightest line of sight (its channels' columns, each by its light and luminance),
	// the highest row at lit_share of the brightest row's, between rows where it crosses (so it moves smoothly with
	// the field)
	std::array<double, GRID_Z> row{};
	double brightest = 0.0;
	for (int z = 0; z < GRID_Z; ++z) {
		for (int x = 0; x < GRID_X; ++x) {
			double lit = 0.0;
			for (const int ch : { INNER, MANTLE, SOOT }) {
				lit += std::max(static_cast<double>(f.at(x, z, ch)), 0.0) * look.light[static_cast<size_t>(ch)] * look.luminance[static_cast<size_t>(ch)];
			}
			row[static_cast<size_t>(z)] = std::max(row[static_cast<size_t>(z)], lit);
		}
		brightest = std::max(brightest, row[static_cast<size_t>(z)]);
	}
	s.tip = 1.0;
	if (brightest > 0.0) {
		const double least = c.lit_share * brightest;
		for (int z = GRID_Z - 1; z >= 0; --z) {
			if (row[static_cast<size_t>(z)] >= least) {
				// (row z's centre at (z + 0.5) / GRID_Z; where it falls to `least` toward the next)
				const double next = z + 1 < GRID_Z ? row[static_cast<size_t>(z + 1)] : 0.0;
				const double past = row[static_cast<size_t>(z)] > next ? (row[static_cast<size_t>(z)] - least) / (row[static_cast<size_t>(z)] - next) : 0.0;
				s.tip = std::clamp((z + 0.5 + std::clamp(past, 0.0, 1.0)) / GRID_Z, 0.0, 1.0);
				break;
			}
		}
	}
	// its sway: the room's draught over its rise there (m/s: its rise in half widths a second times its half width)
	const double rise_m_s = s.rise * s.half_width_m;
	s.tilt = rise_m_s > 0.0 ? std::min(c.draught_m_s / rise_m_s, c.tilt_most) : 0.0;
	// the least the wall moves that is seen: an eye's resolution at the wall's distance (m), in its half widths
	s.least = c.eye_rad * c.eye_to_wall_m / s.half_width_m;
	return s;
}

double least_px(const Shape &s, double half_width_px) {
	return std::max(constants().least_px, s.least * half_width_px);
}

double reach(const Shape &s, double bend_px, double half_width_px) {
	const double least = least_px(s, half_width_px);
	if (!(half_width_px > 0.0) || !(s.origin > 0.0)) {
		return 0.0;
	}
	// its bend at its top, at its steepest (pixels), its turbulence's (its waves' steepest a width: some 2 pi) on it
	const double top = bend_px * s.steepest / half_width_px * (1.0 + 8.0 * s.turbulence * 6.2831853);
	if (!(top > least)) {
		return 0.0;
	}
	// s^(-7/3) of it at s = 1 + h / origin
	const double most = pm::pow(top / least, 3.0 / 7.0);
	return std::min((most - 1.0) * s.origin, 64.0);
}

} // namespace lab::shimmer
