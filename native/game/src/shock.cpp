// Glass that cracks (GAME_SPEC §6 "Glass that cracks", Stage 714): lab/shock.hpp.
#include "lab/shock.hpp"

#include "chem/math.hpp"
#include "chem/quantity.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"
#include "lab/instruments.hpp"
#include "lab/walls_data.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab::shock {

namespace {

constexpr double PI = 3.14159265358979323846;

struct Data {
	double rated_kelvin = 293.15;
	double superheat_limit_k = 0.0;
	std::vector<Material> materials;
	Crack crack;
	double warn = 0.5;
};

const Data &data() {
	static const Data loaded = [] {
		Data d;
		const nlohmann::json j = nlohmann::json::parse(walls::WALLS_JSON).at("shock");
		d.rated_kelvin = j.at("rated_kelvin").get<double>();
		d.superheat_limit_k = j.at("superheat_limit_k").get<double>();
		for (const auto &[id, m] : j.at("materials").items()) {
			Material x;
			x.id = id;
			x.young = m.at("e_gpa").get<double>() * 1e9;
			x.poisson = m.at("poisson").get<double>();
			x.expansion = m.at("expansion_per_k").get<double>();
			x.rated_dt = m.value("rated_dt_k", 0.0);
			x.tensile = m.value("strength_mpa", 0.0) * 1e6;
			x.strength_as = m.value("strength_as", std::string{});
			x.conductivity = m.value("conductivity", 0.0);
			x.density = m.value("density_g_cm3", 0.0) * 1000.0;
			x.cp = m.value("cp_j_kg_k", 0.0);
			d.materials.push_back(std::move(x));
		}
		const nlohmann::json &c = j.at("crack");
		d.crack = Crack{ c.at("width_mm").get<double>() * 1e-3, c.at("length_mm").get<double>() * 1e-3, c.at("discharge").get<double>(), c.at("grows_s").get<double>() };
		d.warn = j.at("warn_share").get<double>();
		return d;
	}();
	return loaded;
}

} // namespace

const std::vector<Material> &materials() { return data().materials; }

const Material *material(std::string_view id) {
	for (const Material &m : data().materials) {
		if (m.id == id) {
			return &m;
		}
	}
	return nullptr;
}

double rated_kelvin() { return data().rated_kelvin; }
double superheat_limit_k() { return data().superheat_limit_k; }
const Crack &crack() { return data().crack; }
double warn_share() { return data().warn; }

Props props(const Material &m, const chem::SpeciesTable &table) {
	if (m.conductivity > 0.0) {
		return Props{ m.conductivity, m.density, m.cp };
	}
	const chem::SpeciesId s = table.find(m.id);
	if (s.index < 0) {
		return {};
	}
	const chem::SpeciesDef &d = table.species(s);
	const double kg_mol = static_cast<double>(table.molar_mass_ug(s)) * 1e-9;
	return Props{ d.conductivity, instruments::wall_density(m.id) * 1000.0, kg_mol > 0.0 ? d.cp / kg_mol : 0.0 };
}

double effusivity(const Props &p) {
	const double v = p.conductivity * p.rho_c();
	return v > 0.0 ? std::sqrt(v) : 0.0;
}

double water_effusivity(const chem::SpeciesTable &table, double kelvin) {
	const chem::SolventPoint w = chem::solvent_at(table, kelvin);
	return effusivity(Props{ w.k, w.rho, w.cp });
}

double strength(const Material &m, const chem::SpeciesTable &table) {
	if (m.tensile > 0.0) {
		return m.tensile;
	}
	const Material *rated = &m;
	if (!(m.rated_dt > 0.0)) {
		rated = m.strength_as.empty() ? nullptr : material(m.strength_as);
	}
	if (rated == nullptr || !(rated->rated_dt > 0.0)) {
		return 0.0;
	}
	return rated_strength(*rated, effusivity(props(*rated, table)), water_effusivity(table, rated_kelvin()));
}

double crack_released_j(double young, double strength, double thickness, double length) {
	return young > 0.0 ? PI * strength * strength * 0.25 * length * length * std::max(thickness, 0.0) / young : 0.0;
}

double stiffness(const Material &m) {
	return m.poisson < 1.0 ? m.young * m.expansion / (1.0 - m.poisson) : 0.0;
}

double contact_share(double own, double other) {
	return own + other > 0.0 ? std::max(other, 0.0) / (own + other) : 0.0;
}

double wets_under_k(double own, double water, double water_k) {
	const double limit = superheat_limit_k();
	return own > 0.0 ? limit + std::max(limit - water_k, 0.0) * std::max(water, 0.0) / own : limit;
}

double rated_strength(const Material &m, double own_e, double water_e) {
	return stiffness(m) * m.rated_dt * contact_share(own_e, water_e);
}

Faces slab(double into_outside, double into_inside, double thickness, double conductivity) {
	if (!(thickness > 0.0) || !(conductivity > 0.0)) {
		return {};
	}
	// x from the outside face (0) to the inside (t), the heat's flux along +x at each face: q0 coming in at the outside,
	// q1 leaving at the inside; T'' = (q0 - q1) / (k t) between them, the parabola's faces over its mean
	const double q0 = into_outside, q1 = -into_inside, t = thickness, k = conductivity;
	return Faces{ t * (2.0 * q0 + q1) / (6.0 * k), -t * (q0 + 2.0 * q1) / (6.0 * k) };
}

double through(const Faces &faces, double into_outside, double into_inside, double thickness, double conductivity, bool plate) {
	if (plate) {
		// a plate free to bow takes its line (its mean and its tilt) unstressed: the parabola's departure from its best
		// line is (q0 - q1) t / 12 k at both faces, a tension where the glass loses heat
		if (!(thickness > 0.0) || !(conductivity > 0.0)) {
			return 0.0;
		}
		return std::max(-(into_outside + into_inside) * thickness / (12.0 * conductivity), 0.0);
	}
	return std::max({ -faces.outside, -faces.inside, 0.0 });
}

double onset(double carried, double now, double before, double fade) {
	return std::max(carried * fade + std::max(now - before, 0.0), 0.0);
}

double relax_s(double thickness, double conductivity, double rho_c) {
	return conductivity > 0.0 ? thickness * thickness * rho_c / (PI * PI * conductivity) : 0.0;
}

double shell_beta(double radius, double thickness, double poisson) {
	if (!(radius > 0.0) || !(thickness > 0.0)) {
		return 0.0;
	}
	return chem::portable::pow(3.0 * (1.0 - poisson * poisson) / (radius * radius * thickness * thickness), 0.25);
}

double hoop(const std::function<double(double)> &at, double length, double from, double beta, int points, double *where) {
	if (!(length > 0.0) || !(beta > 0.0) || points < 1) {
		return 0.0;
	}
	// its ends carried on by their slope: a free shell's end, not a step to what lies past it
	const double d = std::min(1e-4, 0.5 * length), t0 = at(0.0), t1 = at(length);
	const double slope0 = (at(d) - t0) / d, slope1 = (t1 - at(length - d)) / d;
	const auto read = [&](double s) { return s < 0.0 ? t0 + slope0 * s : s > length ? t1 + slope1 * (s - length) : at(s); };
	// the kernel of w'''' + 4 beta^4 w = 4 beta^4 alpha T, (beta / 2) e^(-beta |u|) (cos beta u + sin beta |u|), over
	// two of its wavelengths each side, its weights summed to one
	constexpr int HALF = 24;
	const double reach = 2.0 * PI / beta, h = reach / HALF;
	double weights[2 * HALF + 1];
	double total = 0.0;
	for (int j = -HALF; j <= HALF; ++j) {
		const double u = h * j, a = beta * std::fabs(u);
		weights[j + HALF] = chem::portable::exp(-a) * (chem::portable::cos(beta * u) + chem::portable::sin(a));
		total += weights[j + HALF];
	}
	double most = 0.0;
	const double start = std::clamp(from, 0.0, length);
	for (int i = 0; i <= points; ++i) {
		const double s = start + (length - start) * i / points;
		double sum = 0.0;
		for (int j = -HALF; j <= HALF; ++j) {
			sum += weights[j + HALF] * read(s + h * j);
		}
		const double departure = sum / total - read(s);
		if (departure > most) {
			most = departure;
			if (where != nullptr) {
				*where = s;
			}
		}
	}
	return most;
}

double slit_m3_s(const Crack &c, double bottom, double level, bool across_floor) {
	const double g2 = 2.0 * chem::STANDARD_GRAVITY;
	if (across_floor) {
		return level > 0.0 ? c.discharge * c.width * c.length * std::sqrt(g2 * level) : 0.0;
	}
	if (!(level > bottom)) {
		return 0.0;
	}
	// a slit up the wall: each height under the level lets out by its own head, (2/3) sqrt(2 g) [(H - b)^1.5 - (H - top)^1.5]
	const double top = std::min(bottom + c.length, level), a = level - bottom, b = level - top;
	return c.discharge * c.width * (2.0 / 3.0) * std::sqrt(g2) * (a * std::sqrt(a) - b * std::sqrt(b));
}

std::string check_CR1(const std::vector<Row> &rows) {
	char text[240];
	for (const Row &r : rows) {
		if (r.cracked_at >= 0.0 && r.cracked_at < 1.0) {
			std::snprintf(text, sizeof text, "CR1: %s cracked at %.4g of its glass's strength", r.id.c_str(), r.cracked_at);
			return text;
		}
		if (r.cracked_at < 0.0 && !r.unbreakable && r.ratio >= 1.0) {
			std::snprintf(text, sizeof text, "CR1: %s stands at %.4g of its glass's strength, uncracked", r.id.c_str(), r.ratio);
			return text;
		}
	}
	return {};
}

} // namespace lab::shock
