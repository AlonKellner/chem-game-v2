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
	double x_lo = 0.0, x_hi = 0.0, jets_k = 0.0, breaks_log = 0.0, ka = 0.0;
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

namespace {

// (Stage 1186) the splash's constants (data/splash.json)
struct Splashes {
	double phi_fr = 0.0, xi = 0.0, front = 0.0;
	std::vector<std::pair<double, double>> jet; // [Fr, H / D] at the source's Bond number
	double jet_bond = 1.0, jet_least_we = 0.0, jet_half = 0.0;
};
const Splashes &splashes() {
	static const Splashes made = [] {
		Splashes s;
		const nlohmann::json j = nlohmann::json::parse(SPLASH_JSON);
		const nlohmann::json &c = j.at("crater");
		s.phi_fr = c.at("phi_fr").get<double>();
		s.xi = c.at("xi").get<double>();
		s.front = c.at("front").get<double>();
		for (const nlohmann::json &p : j.at("jet")) {
			s.jet.emplace_back(p.at(0).get<double>(), p.at(1).get<double>());
		}
		s.jet_bond = j.at("jet_bond").get<double>();
		s.jet_least_we = j.at("jet_least_we").get<double>();
		s.jet_half = j.at("jet_half").get<double>();
		return s;
	}();
	return made;
}

// the crater's energy balance (SI): its radius's time from nothing to `r`, by the substitution r = Rm (1 - w^2), Simpson's
// rule. What is left of the energy at r, E - 1/4 g r^4 - (sigma / rho) r^2, is (Rm^2 - r^2) (1/4 g (Rm^2 + r^2) + sigma / rho)
// (E the same at Rm), and Rm^2 - r^2 = Rm^2 w^2 (2 - w^2): so dt/dw has no w in its root to cancel, and no difference of
// near numbers is taken near Rm (where a difference rounds otherwise on one machine than another)
struct Balance {
	double gravity = 0.0, tension = 0.0, xi = 0.0, most = 0.0;
	double per_w(double w) const { // dt / dw
		const double r = most * std::max(1.0 - w * w, 0.0);
		return 2.0 * most * std::sqrt(xi * r * r * r / (most * most * (2.0 - w * w) * (0.25 * gravity * (most * most + r * r) + tension)));
	}
	double time_to(double r) const {
		const double from = std::sqrt(std::max(1.0 - r / most, 0.0));
		constexpr int N = 48; // (even)
		const double h = (1.0 - from) / N;
		double sum = 0.0;
		for (int k = 0; k <= N; ++k) {
			sum += per_w(k == N ? 1.0 : from + h * k) * (k == 0 || k == N ? 1.0 : k % 2 == 1 ? 4.0 : 2.0); // (its last point at 1 itself: from + h N rounds past 1, as a multiply-add rounds on one machine and not another, and the root of a negative r^3 is no number)
		}
		return sum * h / 3.0;
	}
	// its radius at `t` from nothing, t up to its time to Rm
	double radius_at(double t) const {
		double lo = 0.0, hi = most;
		for (int k = 0; k < 44; ++k) {
			const double mid = 0.5 * (lo + hi);
			(time_to(mid) < t ? lo : hi) = mid;
		}
		return 0.5 * (lo + hi);
	}
};

} // namespace

Splash splash(double across_cm, double cm_s, double capillary_cm, double age_s) {
	const Splashes &c = splashes();
	Splash out;
	if (!(across_cm > 0.0) || !(cm_s > 0.0) || !(capillary_cm > 0.0) || !(age_s >= 0.0)) {
		out.over = true;
		return out;
	}
	const double d = across_cm * 1.0e-2, u = cm_s * 1.0e-2, a = capillary_cm * 1.0e-2, ri = 0.5 * d;
	const double tension = G * a * a; // (sigma / rho)
	// the crater: its greatest radius, and the time the balance takes to it
	Balance b;
	const double energy = 2.0 / 3.0 * chem::portable::pow(u * u / (G * ri), c.phi_fr) * ri * ri * ri * u * u;
	b.gravity = G;
	b.tension = tension;
	b.xi = c.xi;
	b.most = std::sqrt((std::sqrt(tension * tension + G * energy) - tension) / (0.5 * G));
	const double balance_s = b.time_to(b.most), front = c.front * u;
	const double open_s = std::max(balance_s, b.most / front); // (to its greatest, its front no faster than half the drop)
	const auto opening = [&](double t) { return std::min(front * t, b.radius_at(std::min(t, balance_s))); };
	// closing: in twice the time it took to open, its depth's way back slowing to rest at the level as a thing slowed
	// evenly comes to rest (declared; Worthington's hollow is still there, flattened, at 2.2 times its time to open)
	const double closes_s = 2.0 * open_s, closed_s = open_s + closes_s;
	double r = 0.0;
	if (age_s <= open_s) {
		r = opening(age_s);
	} else if (age_s < closed_s) {
		const double left = (closed_s - age_s) / closes_s;
		r = b.most * left * left;
	}
	// the jet: as high as measured at its Weber number (the source's Froude number at its Bond number), from the crater's
	// closing, thrown up and falling back
	const double we = u * u * d / tension, fr_there = we / c.jet_bond;
	double h = 0.0;
	if (we > c.jet_least_we && !c.jet.empty()) {
		const double from = c.jet_least_we / c.jet_bond;
		if (fr_there <= c.jet.front().first) {
			h = c.jet.front().second * (fr_there - from) / (c.jet.front().first - from);
		} else {
			h = c.jet.back().second;
			for (size_t k = 0; k + 1 < c.jet.size(); ++k) {
				if (fr_there <= c.jet[k + 1].first) {
					const auto &[x0, y0] = c.jet[k];
					const auto &[x1, y1] = c.jet[k + 1];
					h = y0 + (y1 - y0) * (fr_there - x0) / (x1 - x0);
					break;
				}
			}
		}
	}
	// up and back down in the time a thing thrown to its height would take, rising from rest and coming to rest as a
	// sine's square (declared: its time course is not measured)
	const double height = std::max(h, 0.0) * d, up = std::sqrt(2.0 * G * height), lasts = 2.0 * up / G, into = age_s - closed_s;
	double jet = 0.0;
	if (into > 0.0 && into < lasts) {
		const double s = chem::portable::sin(PI * into / lasts);
		jet = height * s * s;
	}
	out.over = age_s >= closed_s + lasts;
	out.closed_s = closed_s;
	out.most = 100.0 * b.most;
	out.depth = 100.0 * r;
	out.half = 100.0 * r;
	out.jet = 100.0 * std::max(jet, 0.0);
	out.jet_half = jet > 0.0 ? 100.0 * c.jet_half * d : 0.0;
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
