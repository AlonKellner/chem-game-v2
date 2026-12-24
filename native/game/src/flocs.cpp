// A precipitate's flocs (GAME_SPEC §11, A precipitate's flocs; Stage 316): their laws.
#include "lab/flocs.hpp"

#include "chem/math.hpp"
#include "chem/quantity.hpp"
#include "lab/flocs_data.hpp"
#include "nlohmann/json.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace lab::flocs {

namespace pm = chem::portable;

namespace {
constexpr double BOLTZMANN = 1.380649e-23; // J/K (SI, exact)
constexpr double PI = 3.14159265358979323846;
} // namespace

const Constants &constants() {
	static const Constants c = [] {
		Constants o;
		const nlohmann::json j = nlohmann::json::parse(FLOCS_JSON);
		const nlohmann::json &f = j.at("floc");
		o.fractal = f.at("fractal").get<double>();
		o.cap_m = f.at("cap_um").get<double>() * 1e-6;
		o.cap_shear_s = f.at("cap_shear_s").get<double>();
		o.breakup = f.at("breakup").get<double>();
		o.cohesive_m = f.at("cohesive_um").get<double>() * 1e-6;
		for (const auto &[solid, um] : f.at("cohesive_um_of").items()) {
			o.cohesive_of.emplace(solid, um.get<double>() * 1e-6);
		}
		for (const auto &[solid, own] : f.at("charged").items()) {
			o.charged.emplace(solid, Constants::Charged{ own.at("critical_mol_m3").get<double>(), own.at("valence").get<double>(), own.at("slope").get<double>() });
		}
		o.spread = f.at("spread").get<double>();
		o.c1 = j.at("drag").at("c1").get<double>();
		o.c2 = j.at("drag").at("c2").get<double>();
		o.hindered = j.at("hindered").at("n").get<double>();
		o.porosity = j.at("network").at("porosity").get<double>();
		o.kozeny = j.at("network").at("kozeny").get<double>();
		o.drained_rise = j.at("drained").at("rise").get<double>();
		o.drained_film = j.at("drained").at("film").get<double>();
		o.drained_power = j.at("drained").at("power").get<double>();
		o.packing = j.at("network").at("packing").get<double>();
		return o;
	}();
	return c;
}

double fall_m_s(double excess_kg_m3, double diameter_m, double liquid_kg_m3, double viscosity, double field) {
	if (!(excess_kg_m3 > 0.0) || !(diameter_m > 0.0) || !(liquid_kg_m3 > 0.0) || !(viscosity > 0.0)) {
		return 0.0;
	}
	const Constants &c = constants();
	const double r = excess_kg_m3 / liquid_kg_m3, nu = viscosity / liquid_kg_m3;
	return r * field * diameter_m * diameter_m / (c.c1 * nu + std::sqrt(0.75 * c.c2 * r * field * diameter_m * diameter_m * diameter_m));
}

double excess_kg_m3(double diameter_m, double grain_m, double grain_excess_kg_m3) {
	if (!(diameter_m > grain_m) || !(grain_m > 0.0)) {
		return grain_excess_kg_m3;
	}
	return grain_excess_kg_m3 * pm::pow(diameter_m / grain_m, constants().fractal - 3.0);
}

static double stuck(double grain_m, double cohesive_m) {
	const double x = std::max(grain_m, 0.0) / cohesive_m;
	return 1.0 / (1.0 + x * x * x * x);
}

double sticks(double grain_m) { return stuck(grain_m, constants().cohesive_m); }

double sticks(std::string_view solid, double grain_m) {
	const auto own = constants().cohesive_of.find(solid);
	return own == constants().cohesive_of.end() ? stuck(grain_m, constants().cohesive_m) : own->second > 0.0 ? stuck(grain_m, own->second) : 0.0;
}

const Constants::Charged *charged(std::string_view solid) {
	const auto own = constants().charged.find(solid);
	return own == constants().charged.end() ? nullptr : &own->second;
}

double screening(const Constants::Charged &c, int32_t z, double mol_m3) {
	return z > 0 && mol_m3 > 0.0 ? mol_m3 / c.critical_mol_m3 * pm::pow(static_cast<double>(z), c.valence) : 0.0;
}

double attachment(const Constants::Charged &c, double screened) {
	return screened >= 1.0 ? 1.0 : screened > 0.0 ? pm::pow(screened, c.slope) : 0.0;
}

double cap_m(double shear_s, double grain_m, double grains_share) {
	const Constants &c = constants();
	const double shear = shear_s > c.cap_shear_s ? c.cap_m * pm::pow(c.cap_shear_s / shear_s, c.breakup) : c.cap_m;
	const double gel = grains_share > 0.0 && grain_m > 0.0 ? grain_m * pm::pow(grains_share, -1.0 / (3.0 - c.fractal)) : std::numeric_limits<double>::infinity();
	return std::max(grain_m, std::min(shear, gel));
}

double floc_fall_m_s(double floc_m, const Suspension &s) {
	const double d = std::max(floc_m, s.grain_m);
	return fall_m_s(excess_kg_m3(d, s.grain_m, s.grain_excess_kg_m3), d, s.liquid_kg_m3, s.viscosity, s.field);
}

double floc_share(double floc_m, double grain_m, double grains_share) {
	if (!(grain_m > 0.0) || !(grains_share > 0.0)) {
		return 0.0;
	}
	return grains_share * pm::pow(std::max(floc_m, grain_m) / grain_m, 3.0 - constants().fractal);
}

double grains_share(const Suspension &s) {
	return s.grains_m3 * PI / 6.0 * s.grain_m * s.grain_m * s.grain_m;
}

double network_m_s(double share, const Suspension &s) {
	const Constants &c = constants();
	if (!(share > 0.0) || !(s.grain_m > 0.0) || !(s.grain_excess_kg_m3 > 0.0) || !(s.viscosity > 0.0)) {
		return 0.0;
	}
	const double mesh = s.grain_m * pm::pow(share, -1.0 / (3.0 - c.fractal)), e = c.porosity;
	const double permeability = e * e * e * mesh * mesh / (c.kozeny * (1.0 - e) * (1.0 - e));
	return permeability * s.grain_excess_kg_m3 * share * s.field / s.viscosity;
}

double settling_m_s(double floc_m, const Suspension &s) {
	const double share = grains_share(s), filled = std::min(floc_share(floc_m, s.grain_m, share), 1.0), n = constants().hindered;
	return std::max(floc_fall_m_s(floc_m, s) * pm::pow(1.0 - filled, n), network_m_s(share, s) * pm::pow(filled, n));
}

double sludge_share(double floc_m, const Suspension &s) {
	const double d = std::max(floc_m, s.grain_m);
	if (!(s.grain_m > 0.0)) {
		return constants().packing;
	}
	return std::min(pm::pow(d / s.grain_m, constants().fractal - 3.0), constants().packing);
}

double packed_share(double share, double seconds, double solids_m, const Suspension &s) {
	const Constants &c = constants();
	if (!(share > 0.0) || !(seconds > 0.0) || !(solids_m > 0.0) || share >= c.packing) {
		return std::min(share, c.packing);
	}
	// w(share) = k share^(1 - 2 / (3 - D)); d(share)/dt = share^2 w / solids = k share^(3 - 2 / (3 - D)) / solids
	const double k = network_m_s(share, s) / pm::pow(share, 1.0 - 2.0 / (3.0 - c.fractal));
	const double p = 2.0 / (3.0 - c.fractal) - 2.0; // share^(-(1 - p)) d(share) = k / solids dt: share^p / p grows linearly
	const double rate = k * seconds / solids_m;
	const double after = std::fabs(p) < 1e-9 ? share * pm::exp(rate) : pm::pow(pm::pow(share, p) + p * rate, 1.0 / p);
	return std::isfinite(after) && after > share ? std::min(after, c.packing) : c.packing;
}

double grown_m(double floc_m, double seconds, const Suspension &s) {
	if (!(s.grain_m > 0.0)) {
		return 0.0;
	}
	const Constants &c = constants();
	const double grains_share = s.grains_m3 * PI / 6.0 * s.grain_m * s.grain_m * s.grain_m;
	const double most = cap_m(s.shear_s, s.grain_m, grains_share);
	double d = std::min(std::max(floc_m, s.grain_m), most); // (past its cap the shear breaks it at once)
	const double stick = sticks(s.grain_m) * s.attaches;
	if (!(seconds > 0.0) || !(s.grains_m3 > 0.0) || !(stick > 0.0) || !(d < most)) {
		return d;
	}
	const double brownian = 8.0 * BOLTZMANN * s.kelvin / (3.0 * s.viscosity);
	// grains a floc of k gains a second: Smoluchowski's three rates at its size, half its meetings' with a like floc
	const auto rate = [&](double k) {
		const double size = s.grain_m * pm::pow(k, 1.0 / c.fractal);
		// (zone settling: crowded, they fall together, past each other as slowly as they fall)
		return 0.5 * stick * s.grains_m3 * (brownian + 4.0 / 3.0 * s.shear_s * size * size * size + PI * size * size * c.spread * settling_m_s(size, s));
	};
	const double k_most = pm::pow(most / s.grain_m, c.fractal);
	double k = pm::pow(d / s.grain_m, c.fractal), t = 0.0;
	for (int i = 0; i < 400 && t < seconds && k < k_most; ++i) {
		// a midpoint's step, a tenth of k at most
		const double r0 = rate(k);
		if (!(r0 > 0.0)) {
			break;
		}
		const double h = std::min(seconds - t, 0.1 * k / r0);
		k += rate(k + 0.5 * h * r0) * h;
		t += h;
	}
	return std::min(s.grain_m * pm::pow(k, 1.0 / c.fractal), most);
}

double drained_share(double grain_m, double solids, double height_m, double wetting, double weight) {
	if (!(grain_m > 0.0) || !(solids > 0.0) || !(solids < 1.0) || !(height_m > 0.0) || !(wetting > 0.0) || !(weight > 0.0)) {
		return 0.0;
	}
	const Constants &c = constants();
	const double porosity = 1.0 - solids;
	const double permeability = porosity * porosity * porosity * grain_m * grain_m / (c.kozeny * solids * solids); // m^2
	const double full = std::min(c.drained_rise * wetting / (weight * std::sqrt(permeability)) / height_m, 1.0);
	const double film = std::min(pm::pow(permeability * weight / wetting, -c.drained_power) / c.drained_film, 1.0);
	return full + (1.0 - full) * film;
}

double settling_share(size_t k) {
	return SETTLING_LEAST * pm::pow(SETTLING_MOST / SETTLING_LEAST, static_cast<double>(k) / static_cast<double>(SETTLING_POINTS - 1));
}

double settling_speed(const Law &law, double phi) {
	if (!(phi > SETTLING_LEAST)) {
		return law[0];
	}
	const double x = pm::log(phi / SETTLING_LEAST) / pm::log(SETTLING_MOST / SETTLING_LEAST) * static_cast<double>(SETTLING_POINTS - 1);
	const size_t k = std::min(static_cast<size_t>(x), SETTLING_POINTS - 2);
	const double f = std::min(x - static_cast<double>(k), 1.0);
	return law[k] * (1.0 - f) + law[k + 1] * f;
}

} // namespace lab::flocs
