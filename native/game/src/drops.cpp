// drops: a tip's drop, dripping or a stream, a stream's length before it breaks (GAME_SPEC §11, Drops; Stage 174)
#include "lab/drops.hpp"
#include "chem/math.hpp"

#include "chem/species.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"
#include "lab/drops_data.hpp"
#include "lab/splash_data.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace lab::drops {

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double G = chem::STANDARD_GRAVITY; // m/s^2 (Stage 420: one constant)

struct Data {
	double fit[3] = { 0.0, 0.0, 0.0 };
	double x_lo = 0.0, x_hi = 0.0, jets_k = 0.0, breaks_log = 0.0, ka = 0.0, seen = 1.0;
};
const Data &data() {
	static const Data made = [] {
		Data d;
		const nlohmann::json j = nlohmann::json::parse(DROPS_JSON);
		for (size_t i = 0; i < 3; ++i) {
			d.fit[i] = j.at("weight_fit").at(i).get<double>();
		}
		d.x_lo = j.at("weight_range").at(0).get<double>();
		d.x_hi = j.at("weight_range").at(1).get<double>();
		d.jets_k = j.at("jets_k").get<double>();
		d.breaks_log = j.at("breaks_log").get<double>();
		d.ka = j.at("fastest_ka").get<double>();
		d.seen = j.at("fall_absorbance_times").get<double>();
		return d;
	}();
	return made;
}

// the modified Bessel functions of the first kind, by their series (their arguments here are under a few)
double bessel_i(int order, double x) {
	double term = order == 0 ? 1.0 : 0.5 * x, sum = term;
	for (int k = 1; k < 40; ++k) {
		term *= 0.25 * x * x / (static_cast<double>(k) * static_cast<double>(k + order));
		sum += term;
	}
	return sum;
}

} // namespace

Liquid of(const chem::SpeciesTable &table, const chem::CellState &cell, double kelvin) {
	Liquid out;
	const double tension = chem::cell_liquid_tension(table, cell, kelvin);
	double density = 0.0;
	if (!(tension > 0.0) || !chem::liquid_density(table, cell, kelvin, density) || !(density > 0.0)) {
		return out;
	}
	out.tension = tension;
	out.density = density;
	out.viscosity = chem::cell_liquid_viscosity(table, cell, kelvin);
	return out;
}

double seen_absorbance() {
	return data().seen;
}

namespace {

// (Stage 1186) the splash's table: at each Froude number the crater's depth and half width at even shares of its time to
// its greatest depth (tau = t U / D), the jet's heights against Froude's number
struct Crater {
	double fr = 0.0, tau_max = 0.0;
	std::vector<double> depth, half;
};
struct Splashes {
	std::vector<Crater> craters;
	std::vector<std::pair<double, double>> jet;
	double jet_least_we = 0.0, ring_s = 0.0, times = 1.0;
};
const Splashes &splashes() {
	static const Splashes made = [] {
		Splashes s;
		const nlohmann::json j = nlohmann::json::parse(SPLASH_JSON);
		for (const nlohmann::json &c : j.at("craters")) {
			s.craters.push_back({ c.at("fr").get<double>(), c.at("tau_max").get<double>(), c.at("depth").get<std::vector<double>>(), c.at("half").get<std::vector<double>>() });
		}
		for (const nlohmann::json &p : j.at("jet")) {
			s.jet.emplace_back(p.at(0).get<double>(), p.at(1).get<double>());
		}
		s.jet_least_we = j.at("jet_least_we").get<double>();
		s.ring_s = j.at("ring_s").get<double>();
		s.times = j.at("times").get<double>();
		return s;
	}();
	return made;
}

double at_share(const std::vector<double> &v, double share) {
	const double at = std::min(std::max(share, 0.0), 1.0) * static_cast<double>(v.size() - 1);
	const size_t k = std::min(static_cast<size_t>(at), v.size() - 2);
	return v[k] + (v[k + 1] - v[k]) * (at - static_cast<double>(k));
}

double smooth01(double u) {
	const double x = std::min(std::max(u, 0.0), 1.0);
	return x * x * (3.0 - 2.0 * x);
}

} // namespace

double splash_seconds() {
	return splashes().ring_s;
}

Splash splash(double across_cm, double cm_s, double capillary_cm, double age_s) {
	const Splashes &s = splashes();
	Splash out;
	if (!(across_cm > 0.0) || !(cm_s > 0.0) || !(capillary_cm > 0.0) || age_s < 0.0 || age_s >= s.ring_s) {
		out.seen = 0.0;
		return out;
	}
	const double d = across_cm * 1.0e-2, u = cm_s * 1.0e-2, a = capillary_cm * 1.0e-2;
	const double fr = u * u / (G * d), we = fr * d * d / (a * a); // (We = rho U^2 D / sigma = U^2 D / (g a^2))
	// between the two craters either side of its Froude number (beyond them: the nearer)
	size_t k = 0;
	while (k + 2 < s.craters.size() && fr > s.craters[k + 1].fr) {
		++k;
	}
	const Crater &lo = s.craters[k], &hi = s.craters[k + 1];
	const double w = std::min(std::max((fr - lo.fr) / (hi.fr - lo.fr), 0.0), 1.0);
	const auto mix = [&](double x, double y) { return x + w * (y - x); };
	const double open_s = mix(lo.tau_max, hi.tau_max) * d / u; // (to its greatest depth)
	// it closes in the time it took to open, back along the way it came (declared: the equations hold as it opens)
	const double share = age_s <= open_s ? age_s / open_s : std::max(2.0 - age_s / open_s, 0.0);
	out.depth = mix(at_share(lo.depth, share), at_share(hi.depth, share)) * d;
	out.half = mix(at_share(lo.half, share), at_share(hi.half, share)) * d;
	// the jet, from when the crater has closed: up and down as a thing thrown to its height
	double height = 0.0;
	for (size_t i = 0; i + 1 < s.jet.size(); ++i) {
		if (fr >= s.jet[i].first) {
			const auto &[x0, y0] = s.jet[i];
			const auto &[x1, y1] = s.jet[i + 1];
			height = y0 + (y1 - y0) * std::min((fr - x0) / (x1 - x0), 1.0);
		}
	}
	height *= d * smooth01(we / s.jet_least_we - 1.0);
	const double lasts = height > 0.0 ? 2.0 * std::sqrt(2.0 * height / G) : 0.0, into = age_s - 2.0 * open_s;
	if (into > 0.0 && into < lasts) {
		const double f = into / lasts;
		out.jet = 4.0 * height * f * (1.0 - f);
	}
	// the ring: the crater's rim as it opens, then a wave running out at the slowest a capillary-gravity wave goes,
	// (4 g sigma / rho)^1/4 = sqrt(2 g a), standing a fifth of the drop high and lower as it goes
	const double widest = mix(lo.half.back(), hi.half.back()) * d;
	out.ring = age_s <= open_s ? out.half : widest + std::sqrt(2.0 * G * a) * (age_s - open_s);
	out.rise = 0.2 * d * smooth01(age_s / open_s) * (1.0 - smooth01((age_s - open_s) / (s.ring_s - open_s)));
	out.seen = 1.0 - smooth01((age_s / s.ring_s - 0.6) / 0.4);
	const double cm = 1.0e2 * s.times;
	out.depth *= cm;
	out.half *= cm;
	out.jet *= cm;
	out.ring *= cm;
	out.rise *= cm;
	out.drop = d * cm;
	return out;
}

double weight_factor(double x) {
	const Data &d = data();
	const double at = std::min(std::max(x, d.x_lo), d.x_hi);
	return std::max(d.fit[0] + d.fit[1] * at + d.fit[2] * at * at, 1.0 / (2.0 * PI));
}

double drop_cm3(const Liquid &of, double tip_cm) {
	if (!(of.tension > 0.0) || !(of.density > 0.0) || !(tip_cm > 0.0)) {
		return 0.0;
	}
	const Data &d = data();
	// (metres) V rho g = r gamma / F(r / V^(1/3)); a tip wider than the fit reaches holds the drop of the widest it
	// covers, r = x_hi V^(1/3)
	const double length2 = of.tension / (of.density * G), r = tip_cm * 1.0e-2;
	const auto short_by = [&](double v) {
		const double root = chem::portable::cbrt(v), rim = std::min(r, d.x_hi * root);
		return v - rim * length2 / weight_factor(rim / root);
	};
	// (it holds less than Tate's of the widest: bracketed from nothing to that)
	double lo = 0.0, hi = chem::portable::pow(d.x_hi * length2 * 2.0 * PI, 1.5) + 2.0 * PI * r * length2 + 1.0e-12;
	for (int i = 0; i < 200 && hi - lo > 1.0e-15 * hi; ++i) {
		const double mid = 0.5 * (lo + hi);
		(short_by(mid) >= 0.0 ? hi : lo) = mid;
	}
	return 0.5 * (lo + hi) * 1.0e6;
}

double rim_cm(const Liquid &of, double tip_cm) {
	const double widest = drop_cm3(of, 1.0e3);
	return widest > 0.0 ? std::min(tip_cm, data().x_hi * chem::portable::cbrt(widest)) : tip_cm;
}

double jets_weber(const Liquid &of, double inner_cm, double outer_cm) {
	if (!(of.tension > 0.0) || !(of.density > 0.0) || !(inner_cm > 0.0)) {
		return 0.0;
	}
	const double inner = inner_cm * 1.0e-2, outer = std::max(outer_cm, inner_cm) * 1.0e-2;
	const double bond = std::sqrt(of.density * G * inner * inner / (2.0 * of.tension)), bond_o = std::sqrt(of.density * G * outer * outer / (2.0 * of.tension));
	const double pulls = 1.0 + data().jets_k * bond_o * bond, eased = pulls - std::sqrt(pulls * pulls - 1.0);
	return 4.0 * (bond_o / bond) * eased * eased;
}

double jets_ml_s(const Liquid &of, double inner_cm, double outer_cm) {
	const double weber = jets_weber(of, inner_cm, outer_cm);
	if (!(weber > 0.0)) {
		return 0.0;
	}
	const double inner = inner_cm * 1.0e-2, speed = std::sqrt(weber * of.tension / (of.density * inner));
	return 0.25 * PI * inner * inner * speed * 1.0e6;
}

double breaks_cm(const Liquid &of, double across_cm, double cm_s) {
	if (!(of.tension > 0.0) || !(of.density > 0.0) || !(across_cm > 0.0) || !(cm_s > 0.0)) {
		return 0.0;
	}
	const double across = across_cm * 1.0e-2, speed = cm_s * 1.0e-2;
	const double weber = of.density * speed * speed * across / of.tension, reynolds = of.viscosity > 0.0 ? of.density * speed * across / of.viscosity : 1.0e300;
	return across_cm * std::sqrt(weber) * data().breaks_log * (1.0 + 3.0 * std::sqrt(weber) / reynolds);
}

double growth(double ka) {
	return ka > 0.0 ? ka * bessel_i(1, ka) / bessel_i(0, ka) * (1.0 - ka * ka) : 0.0;
}

double fastest_ka() {
	return data().ka;
}

double thread_drop_cm(double radius_cm) {
	// one wavelength of the thread, 2 pi a / ka long, a drop: (4/3) pi R^3 = pi a^2 (2 pi a / ka)
	return chem::portable::cbrt(1.5 * PI / data().ka) * radius_cm;
}

} // namespace lab::drops
