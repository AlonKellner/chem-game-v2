// A buoyant plume (GAME_SPEC §12.5, Heat shimmer; Stage 319): its heat carried up and spread, never lost.
#include "lab/plume.hpp"

#include "chem/math.hpp"
#include "lab/plume_data.hpp"
#include "nlohmann/json.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace lab::plume {

namespace pm = chem::portable;

namespace {
constexpr double PI = 3.14159265358979323846;
// a Gaussian column's steepest, a unit of its centre's deficit: sqrt(2 pi / e)
constexpr double STEEPEST = 1.5203469010662807;
} // namespace

const Constants &constants() {
	static const Constants c = [] {
		Constants o;
		const nlohmann::json j = nlohmann::json::parse(PLUME_JSON);
		const nlohmann::json &h = j.at("heskestad");
		o.speed = h.at("speed").get<double>();
		o.excess = h.at("excess").get<double>();
		o.width = h.at("width").get<double>();
		o.ratio = h.at("ratio").get<double>();
		o.origin = h.at("origin_q").get<double>();
		o.origin_bore = h.at("origin_bore").get<double>();
		o.most_k = h.at("most_k").get<double>();
		o.intensity = j.at("turbulence").at("intensity").get<double>();
		o.eddy = j.at("turbulence").at("eddy").get<double>();
		o.least_rad = j.at("least_rad").get<double>();
		o.cp = j.at("air").at("cp").get<double>();
		o.r_air = j.at("air").at("r").get<double>();
		return o;
	}();
	return c;
}

namespace {
double rho_room(const Plume &p) {
	return p.room_pa / (constants().r_air * p.room_k);
}
// its deficit's 1/e radius over zeta, at a centreline as hot as the room
double growth() {
	return constants().width;
}
// u0 zeta^(1/3), m^(4/3)/s
double speed_at_one(const Plume &p) {
	const Constants &c = constants();
	return c.speed * pm::pow(c.g / (c.cp * rho_room(p) * p.room_k), 1.0 / 3.0) * pm::pow(std::abs(p.heat_w), 1.0 / 3.0);
}
// A at zeta = 1 (A goes as zeta^(5/3)): rho c_p T u0 pi c^2 zeta^2 / (1 + lambda^2)
double a_at_one(const Plume &p, double speed_one) {
	const Constants &c = constants();
	const double g = growth();
	const double lambda = 1.0 / c.ratio; // the temperature's width over the speed's
	return rho_room(p) * c.cp * p.room_k * speed_one * PI * g * g / (1.0 + lambda * lambda);
}
double a_at_one(const Plume &p) {
	return a_at_one(p, speed_at_one(p));
}
} // namespace

Slice at(const Plume &p, double zeta_m) {
	Slice s;
	if (!(zeta_m > 0.0) || p.heat_w == 0.0) {
		return s;
	}
	const double speed_one = speed_at_one(p); // (Stage 559: its two powers taken once, not for A and again for the speed)
	const double a = a_at_one(p, speed_one) * pm::pow(zeta_m, 5.0 / 3.0);
	// (a cold plume's excess no colder than the absolute zero's share: its deficit bounded either way)
	s.excess = std::max(p.heat_w / a, -0.99);
	s.delta = s.excess / (1.0 + s.excess);
	s.radius_m = growth() * zeta_m * std::sqrt(1.0 + s.excess);
	s.speed_m_s = speed_one * pm::pow(zeta_m, -1.0 / 3.0);
	return s;
}

double flux_w(const Plume &p, const Slice &s) {
	const Constants &c = constants();
	const double lambda = 1.0 / c.ratio;
	return rho_room(p) * c.cp * p.room_k * s.delta * s.speed_m_s * PI * s.radius_m * s.radius_m / (1.0 + lambda * lambda);
}

double travel_s(const Plume &p, double from_m, double to_m) {
	const double k = speed_at_one(p);
	if (!(k > 0.0)) {
		return 0.0;
	}
	return 0.75 * (pm::pow(std::max(to_m, 0.0), 4.0 / 3.0) - pm::pow(std::max(from_m, 0.0), 4.0 / 3.0)) / k;
}

double zeta_for_radius(const Plume &p, double radius_m) {
	if (!(radius_m > 0.0) || p.heat_w == 0.0) {
		return 0.0;
	}
	// (its radius grows with zeta: as zeta^(1/6) near its origin, as zeta far over it) by halves of its logarithm
	const double one = a_at_one(p);
	double lo = -14.0, hi = 6.0;
	for (int i = 0; i < 80; ++i) {
		const double mid = 0.5 * (lo + hi);
		const bool last = mid == lo || mid == hi; // (Stage 559: nothing between them: any halving more asks the same again)
		// (Stage 559) the radius alone of `at` there: of its six powers, the one that moves with the height
		const double zeta = pm::exp(mid);
		const double excess = std::max(p.heat_w / (one * pm::pow(zeta, 5.0 / 3.0)), -0.99);
		(growth() * zeta * std::sqrt(1.0 + excess) < radius_m ? lo : hi) = mid;
		if (last) {
			break;
		}
	}
	return pm::exp(0.5 * (lo + hi));
}

double reach_m(const Plume &p, double refractivity, double most) {
	const Constants &c = constants();
	if (p.heat_w == 0.0 || !(refractivity > 0.0)) {
		return 0.0;
	}
	// the deficit whose steepest bends by least_rad, as an excess: H / A(zeta) falls to it
	const double d = std::min(c.least_rad / (refractivity * STEEPEST * (1.0 + std::max(most, 0.0))), 0.5);
	const double e = p.heat_w > 0.0 ? d / (1.0 - d) : -d / (1.0 + d);
	return pm::pow(p.heat_w / (e * a_at_one(p)), 3.0 / 5.0);
}

double zeta_for_excess(const Plume &p, double excess) {
	// H / A(zeta) = excess, A(zeta) = A(1) zeta^(5/3)
	if (p.heat_w == 0.0 || excess == 0.0 || (p.heat_w > 0.0) != (excess > 0.0)) {
		return 0.0;
	}
	return pm::pow(p.heat_w / (excess * a_at_one(p)), 3.0 / 5.0);
}

double origin_m(const Plume &p, double total_w, double bore_m) {
	const Constants &c = constants();
	if (!(bore_m > 0.0)) {
		return 0.0;
	}
	const double q = std::abs(total_w) / (rho_room(p) * c.cp * p.room_k * std::sqrt(c.g * bore_m) * bore_m * bore_m);
	return bore_m * (c.origin * pm::pow(q, 0.4) - c.origin_bore);
}

double fluctuation() {
	// a line of sight's column through it: its eddies (integral scale L, a share `eddy` of its width b) each a share of
	// it, so its column's rms a share i sqrt(2 L sqrt(pi / 2) / (pi b)) of its mean's (its deficit's fluctuation i of
	// its mean's, Gaussian over b)
	const Constants &c = constants();
	return c.intensity * std::sqrt(2.0 * c.eddy * std::sqrt(PI / 2.0) / PI);
}

double eddy_cycles() {
	// a field correlated as exp(-(x / l)^2) over l = 2 L / sqrt(pi) has its gradient's rms sqrt(2) / l of its own: a wave
	// that steep, in cycles a width
	const Constants &c = constants();
	return std::sqrt(2.0) / (2.0 * c.eddy / std::sqrt(PI)) / (2.0 * PI);
}

double heskestad_k(const Plume &p, double zeta_m) {
	const Constants &c = constants();
	const double rho = rho_room(p);
	if (!(zeta_m > 0.0)) {
		return 0.0;
	}
	const double k = c.excess * pm::pow(p.room_k / (c.g * c.cp * c.cp * rho * rho), 1.0 / 3.0) * pm::pow(std::abs(p.heat_w), 2.0 / 3.0) * pm::pow(zeta_m, -5.0 / 3.0);
	return p.heat_w < 0.0 ? -k : k;
}

std::string check_heat(const Plume &p, const std::vector<double> &zetas_m, double share) {
	std::vector<std::pair<double, Slice>> slices;
	slices.reserve(zetas_m.size());
	for (const double z : zetas_m) {
		slices.emplace_back(z, at(p, z));
	}
	return check_heat(p, slices, share);
}

std::string check_heat(const Plume &p, const std::vector<std::pair<double, Slice>> &slices, double share) {
	for (const auto &[z, s] : slices) {
		const double f = flux_w(p, s);
		if (!(std::abs(f - p.heat_w) <= share * std::abs(p.heat_w))) {
			std::ostringstream o;
			o << "its heat flux " << f << " W at " << z << " m over its origin, not its source's " << p.heat_w << " W";
			return o.str();
		}
	}
	return "";
}

} // namespace lab::plume
