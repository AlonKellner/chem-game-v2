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
		o.least_px = j.at("least_px").get<double>();
		return o;
	}();
	return c;
}

double refractivity(double kelvin) {
	const Constants &c = constants();
	return kelvin > 0.0 ? c.refractivity * c.kelvin / kelvin : 0.0;
}

Shape of(const flame_field::Field &f, double drawn, double room_kelvin) {
	using namespace flame_field;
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
	return s;
}

double reach(const Shape &s, double bend_px, double half_width_px) {
	const double least = constants().least_px;
	if (!(half_width_px > 0.0) || !(s.origin > 0.0)) {
		return 0.0;
	}
	// its bend at its top, at its steepest (pixels), its turbulence's (its waves' steepest a width: some 2 pi) on it
	const double top = bend_px * s.steepest / half_width_px * (1.0 + 4.0 * s.turbulence * 6.2831853);
	if (!(top > least)) {
		return 0.0;
	}
	// s^(-7/3) of it at s = 1 + h / origin
	const double most = pm::pow(top / least, 3.0 / 7.0);
	return std::min((most - 1.0) * s.origin, 64.0);
}

} // namespace lab::shimmer
