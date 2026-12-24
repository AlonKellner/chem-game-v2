// drops: a tip's drop, dripping or a stream, a stream's length before it breaks (GAME_SPEC §11, Drops; Stage 174)
#include "lab/drops.hpp"
#include "chem/math.hpp"

#include "chem/species.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"
#include "lab/drops_data.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>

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
