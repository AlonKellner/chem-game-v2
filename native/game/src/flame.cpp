// A flame's light from what is in it (GAME_SPEC §12, Stage 82).
#include "lab/flame.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/math.hpp"
#include "chem/quantity.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"
#include "lab/glassware.hpp"
#include "lab/optics_scene.hpp"
#include "lab/walls.hpp"

#include "lab/flame_data.hpp"

#include "chem/optics.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>
#include <regex>

namespace lab::flame {

namespace {

constexpr double HC_K = 1.438776877; // second radiation constant, cm K
constexpr double REFERENCE_K = 2200.15; // the lab burner's flame, 1927 C: where a brightness is 1 for sodium

struct Data {
	std::map<std::string, std::vector<std::array<double, 4>>> lines; // nm, A, g, E (cm-1)
	std::map<std::string, std::vector<std::array<double, 2>>> bands; // nm, relative
	// (Stage 1195) each molecule's bands as its spectrum read at its peaks: each peak's hat (its centre, how far it falls
	// to nought on either side, nm) and its light, the hat's area
	struct Hat {
		double nm = 0.0, left = 0.0, right = 0.0, light = 0.0;
	};
	std::map<std::string, std::vector<Hat>> hats;
	std::map<std::string, double> ground_g, band_light, mass;
	std::map<std::string, std::string> band_of;
	struct Chloride {
		std::string band;
		double light = 0.0, at_mol = 1.0;
	};
	std::map<std::string, Chloride> chloride_of; // (Stage 498; Stage 1195: every metal whose chloride's bands are held)
	double fade = 3.0, drop = 0.01;
	// (Stage 1222) each element's lines' Voigt damping measured in a flame at a temperature (van Trigt, Hollander and
	// Alkemade), going as T to `damping_power`; an element unmeasured takes `damping_else`'s
	std::map<std::string, std::pair<double, double>> damping;
	double damping_power = 0.0;
	std::string damping_else;
	// (Stage 1222) a flame photometer's feed: its solution's uptake (mL/min), the share of it that reaches the flame, its
	// air (L/min) and the room's temperature that air is metered at (K)
	double feed_ml_min = 0.0, feed_reaching = 0.0, feed_air_l_min = 0.0, feed_room_k = 0.0;
	// (Stage 1296; Stage 1936: by equilibrium) what an element's free-atom fraction is made of: log10 of the constants of formation
	// of the burnt gas's molecules, of each metal's atoms and of the molecules that bind them (its hydrogens and oxygens), at
	// `free_k`, and the bench burner's fuel and mixture
	struct Bound {
		int h = 0, o = 0;
		std::vector<double> log10_k;
	};
	struct Metal {
		std::vector<double> atom;
		std::vector<Bound> bound;
	};
	std::vector<double> free_k;
	std::map<std::string, std::vector<double>> burnt;
	std::map<std::string, Metal> metals;
	FuelAir burner_gas;
	double n2_per_o2 = 0.0;
	// (Stage 1195) a line's optical depth at its centre per unit of its strength (line_strength) and per mol of its atoms
	// in the flame; a loop's drop of the measured solution in the flame (mol); sodium's light so taken back there, the unit
	double drop_mol = 0.0;
	Spirit spirit;
	Bunsen bunsen; // (Stage 514)
	Bunsen cartridge; // (Stage 565)
	Bunsen meker; // (Stage 595)
	Safety safety; // (Stage 608)
	// (Stage 1575) a dipped loop (model "loop"): its breadth and its wire's thickness (m), its wire's heat capacity (J/K);
	// each salt's formula's kg/mol and its rows (K, log10 p in bar), Clausius and Clapeyron's law between each two (log p
	// straight in 1/T), past the ends the nearest two's; `like`, the salt of a metal with none
	struct Salt {
		double kg_mol = 0.0;
		std::vector<std::pair<double, double>> rows;
	};
	struct Loop {
		double loop_m = 0.0, wire_m = 0.0, wire_j_k = 0.0;
		// (Stage 1575) the film: Fuller, Schettler and Giddings's constants and air's volume and mass, the diffusion volume
		// every salt's vapour is taken at
		std::vector<std::pair<double, double>> emissivity; // (Stage 1575) platinum's total emissivity: K, e (Foote 1915's Table 1)
		double fuller_constant = 0.0, fuller_power = 0.0, air_volume = 0.0, air_mass = 0.0, vapour_volume = 0.0;
		std::string like;
		std::map<std::string, Salt> salts;
	} loop;
	std::map<std::string, Spirit> spirits; // (Stage 587) the spirit burner's other fuels
	// (Stage 770) the measured limits the critical flame temperature is taken from: carbon dioxide's share at each, and
	// each fuel (a species of the table's, or its own formula and enthalpy of formation)
	struct Limit {
		std::string species;
		Fuel own;
		double co2 = 0.0;
	};
	std::vector<Limit> limits;
};

// (Stage 1195) what of a line's light leaves a flame whose atoms take it back, at its optical depth `tau` at its centre
// (its Doppler profile's): its curve of growth over its thin light, W(tau) / tau, W(tau) = 2/sqrt(pi) of the integral
// over x > 0 of 1 - exp(-tau phi(x)); (Stage 1222) phi a Voigt profile of damping `a` (its Lorentz half width over its
// Doppler 1/e width, van Trigt, Hollander and Alkemade's a'), H(a, x), exp(-x^2) at a = 0: a line's collisional wings, which
// let a deep line grow as the root of its atoms, not of their logarithm. Tabled in ln tau (a tenth apart, from e^-12 to
// e^14; past it on as the last tenth goes) at each of a few dampings (0, then 1/16 to 4 by the root of 2), each made at
// its first use; read straight between depths, and between dampings in the logarithms of both (a deep line's W goes as
// the root of its damping: so read, exactly); under 1/16, straight from no damping
namespace {
constexpr double KEPT_FROM = -12.0, KEPT_STEP = 0.1;
constexpr int KEPT_N = 261;
constexpr double KEPT_A[] = { 0.0, 0.0625, 0.0883883476483184, 0.125, 0.1767766952966369, 0.25, 0.3535533905932738, 0.5, 0.7071067811865476, 1.0, 1.4142135623730951, 2.0, 2.8284271247461903, 4.0 };
constexpr int KEPT_AS = static_cast<int>(sizeof KEPT_A / sizeof KEPT_A[0]);

std::array<double, KEPT_N> kept_table(double a) {
	constexpr double SQRT_PI = 1.7724538509055160273, PI = 3.14159265358979323846;
	// the profile's one grid for every depth: a twentieth of a Doppler width out to 7.35, where tau exp(-x^2) is under
	// 1e-17 at the deepest; damped, on to x = 8 at a tenth, then 3 % farther each point out to 1e6, and past it the
	// Lorentz wing's own integral (tau a / (sqrt(pi) x), thin there)
	std::vector<double> xs, phi;
	if (!(a > 0.0)) {
		for (int k = 0; k <= 147; ++k) {
			xs.push_back(0.05 * k);
		}
	} else {
		for (int k = 0; k <= 80; ++k) {
			xs.push_back(0.1 * k);
		}
		for (double x = 8.0 * 1.03; x < 1e6; x *= 1.03) {
			xs.push_back(x);
		}
	}
	for (const double x : xs) {
		if (!(a > 0.0)) {
			phi.push_back(chem::portable::exp(-x * x));
		} else if (x > 12.0) {
			phi.push_back(a / (SQRT_PI * x * x) * (1.0 + 1.5 / (x * x))); // (the wing's series)
		} else {
			// H(a, x) = a / pi of the integral of exp(-y^2) / ((x - y)^2 + a^2) over y, its Gaussian's whole width
			constexpr int Q = 1400;
			constexpr double LO = -7.0, HY = 14.0 / Q;
			double sum = 0.0;
			for (int q = 0; q <= Q; ++q) {
				const double y = LO + HY * q;
				sum += (q == 0 || q == Q ? 0.5 : 1.0) * chem::portable::exp(-y * y) / ((x - y) * (x - y) + a * a);
			}
			phi.push_back(a / PI * sum * HY);
		}
	}
	std::array<double, KEPT_N> t{};
	for (int i = 0; i < KEPT_N; ++i) {
		const double tau = chem::portable::exp(KEPT_FROM + KEPT_STEP * i);
		double sum = 0.0;
		for (size_t k = 0; k + 1 < xs.size(); ++k) {
			sum += 0.5 * (-chem::portable::expm1(-tau * phi[k]) - chem::portable::expm1(-tau * phi[k + 1])) * (xs[k + 1] - xs[k]);
		}
		if (a > 0.0) {
			sum += tau * a / (SQRT_PI * xs.back());
		}
		t[static_cast<size_t>(i)] = 2.0 / SQRT_PI * sum / tau;
	}
	return t;
}

const std::array<double, KEPT_N> &kept_at(int k) {
	static std::array<std::array<double, KEPT_N>, KEPT_AS> tables{};
	static std::array<std::once_flag, KEPT_AS> made; // (Stage 1676: a recording's playback has a lab on a thread of its own)
	std::call_once(made[static_cast<size_t>(k)], [&] { tables[static_cast<size_t>(k)] = kept_table(KEPT_A[k]); });
	return tables[static_cast<size_t>(k)];
}

double kept_read(const std::array<double, KEPT_N> &table, double tau) {
	const double at = (chem::portable::log(tau) - KEPT_FROM) / KEPT_STEP;
	if (at >= KEPT_N - 1) { // (past the table: on as its last tenth goes, a power of tau)
		const double last = table[KEPT_N - 1], slope = chem::portable::log(last / table[KEPT_N - 2]);
		return last * chem::portable::exp(slope * (at - (KEPT_N - 1)));
	}
	const int i = static_cast<int>(at);
	const double f = at - i;
	return table[static_cast<size_t>(i)] + (table[static_cast<size_t>(i + 1)] - table[static_cast<size_t>(i)]) * f;
}
} // namespace

double kept(double tau, double a = 0.0) {
	if (!(tau > chem::portable::exp(KEPT_FROM))) {
		return 1.0 - (tau > 0.0 ? tau : 0.0) / (2.0 * std::sqrt(2.0)); // (the series' first terms: thin, its profile's peak alone)
	}
	const double d = std::clamp(a, 0.0, KEPT_A[KEPT_AS - 1]);
	int k = 0;
	while (k + 2 < KEPT_AS && KEPT_A[k + 1] < d) {
		++k;
	}
	const double lo = kept_read(kept_at(k), tau), hi = kept_read(kept_at(k + 1), tau);
	if (k == 0) {
		return lo + (hi - lo) * d / KEPT_A[1];
	}
	return lo * chem::portable::exp(chem::portable::log(hi / lo) * chem::portable::log(d / KEPT_A[k]) / chem::portable::log(KEPT_A[k + 1] / KEPT_A[k]));
}

// (Stage 1222) an element's lines' damping at a temperature: its measured one (or the stand-in's) as T to its power
double damping(const std::string &el, const std::array<double, 4> &, double kelvin);

// (Stage 1195) a line's optical depth at its centre over the atoms in the flame and the scale the measured one sets: as
// its lower level's population times its absorption's strength over its Doppler width, g_k A_ki lambda^3 exp(-hc E_i /
// kT) sqrt(mass / T) over the ground level's g, E_i its upper level's less its photon's (lambda in air, to vacuum)
double line_strength(double mass, double ground_g, const std::array<double, 4> &l, double kelvin) {
	constexpr double AIR = 1.000277;
	const double lower = std::max(l[3] - 1.0e7 / (l[0] * AIR), 0.0), um = l[0] * 1e-3;
	return l[2] * l[1] * um * um * um * chem::portable::exp(-HC_K * lower / kelvin) * std::sqrt(mass / kelvin) / ground_g;
}

const Data &data();

// (Stage 1936) a constant of formation between its rows: its log straight in 1/T, the ends' past them
double formed(const std::vector<double> &log10_k, double kelvin) {
	const std::vector<double> &at = data().free_k;
	const double t = std::clamp(kelvin, at.front(), at.back());
	size_t i = 0;
	while (i + 2 < at.size() && at[i + 1] < t) {
		++i;
	}
	const double f = (1.0 / t - 1.0 / at[i]) / (1.0 / at[i + 1] - 1.0 / at[i]);
	return chem::portable::exp((log10_k[i] + (log10_k[i + 1] - log10_k[i]) * f) * 2.302585092994046);
}

// (Stage 1936) the roots of the hydrogen's and the oxygen's pressures (bar) in a fuel's burnt gas at equilibrium at 1 bar:
// its carbon as CO2 and CO, its hydrogen as H2O, H2, H and OH, its oxygen with them as O2 and O, and the air's nitrogen
struct Burnt {
	double h = 0.0, o = 0.0;
};
Burnt burnt_gas(const FuelAir &gas, double kelvin) {
	const Data &d = data();
	const auto k = [&](const char *is) { return formed(d.burnt.at(is), kelvin); };
	const double k_h = k("H"), k_o = k("O"), k_oh = k("OH"), k_h2o = k("H2O"), k_co = k("CO"), k_co2 = k("CO2");
	const double o2 = (gas.c + 0.25 * gas.h) / gas.phi; // mol a mol of fuel
	double whole = 0.0, oxygen = 0.0; // the gas's pressure, and its oxygen atoms to its hydrogen's
	const auto made_of = [&](double h, double o) {
		const double water = k_h2o * h * h * o, oh = k_oh * h * o, atoms_h = k_h * h, atoms_o = k_o * o;
		const double hydrogens = 2.0 * h * h + atoms_h + 2.0 * water + oh, carbon = hydrogens * gas.c / gas.h;
		const double to_co2 = k_co2 * o / (k_co + k_co2 * o);
		whole = h * h + o * o + atoms_h + atoms_o + water + oh + carbon + hydrogens * o2 * d.n2_per_o2 / gas.h;
		oxygen = (2.0 * o * o + atoms_o + water + oh + carbon * (1.0 + to_co2)) / hydrogens;
	};
	constexpr int HALVINGS = 60;
	Burnt out;
	double o_least = 1e-10, o_most = 1.0;
	for (int n = 0; n < HALVINGS; ++n) {
		out.o = std::sqrt(o_least * o_most);
		double h_least = 1e-10, h_most = 2.0;
		for (int q = 0; q < HALVINGS; ++q) {
			out.h = std::sqrt(h_least * h_most);
			made_of(out.h, out.o);
			(whole > 1.0 ? h_most : h_least) = out.h;
		}
		(oxygen > 2.0 * o2 / gas.h ? o_most : o_least) = out.o;
	}
	return out;
}

double free_in(const std::string &el, const Burnt &gas, double kelvin) {
	const auto found = data().metals.find(el);
	if (found == data().metals.end()) {
		return 1.0; // (an element shown by no molecule)
	}
	const double atom = formed(found->second.atom, kelvin);
	double bound = 0.0;
	for (const Data::Bound &b : found->second.bound) {
		double p = formed(b.log10_k, kelvin);
		for (int n = 0; n < b.h; ++n) {
			p *= gas.h;
		}
		for (int n = 0; n < b.o; ++n) {
			p *= gas.o;
		}
		bound += p;
	}
	return atom / (atom + bound);
}

// (Stage 1296; Stage 1936) an element's free-atom fraction in the bench burner's burnt gas at a temperature: from a table made
// once, a row each FREE_STEP kelvin, its log straight between two
double free_share(const std::string &el, double kelvin) {
	constexpr double FREE_STEP = 25.0;
	static const std::map<std::string, std::vector<double>> table = [] {
		std::map<std::string, std::vector<double>> out;
		const Data &d = data();
		for (double t = d.free_k.front(); t <= d.free_k.back() + 0.5; t += FREE_STEP) {
			const Burnt gas = burnt_gas(d.burner_gas, t);
			for (const auto &[metal, rows] : d.metals) {
				(void)rows;
				out[metal].push_back(chem::portable::log(free_in(metal, gas, t)));
			}
		}
		return out;
	}();
	const auto found = table.find(el);
	if (found == table.end()) {
		return 1.0;
	}
	const double x = std::clamp((kelvin - data().free_k.front()) / FREE_STEP, 0.0, static_cast<double>(found->second.size() - 1));
	const size_t i = std::min(static_cast<size_t>(x), found->second.size() - 2);
	return chem::portable::exp(found->second[i] + (found->second[i + 1] - found->second[i]) * (x - static_cast<double>(i)));
}

double damping(const std::string &el, const std::array<double, 4> &, double kelvin) {
	const Data &d = data();
	auto found = d.damping.find(el);
	if (found == d.damping.end()) {
		found = d.damping.find(d.damping_else);
	}
	if (found == d.damping.end() || !(kelvin > 0.0)) {
		return 0.0;
	}
	return found->second.first * chem::portable::pow(kelvin / found->second.second, d.damping_power);
}

const Data &data() {
	static const Data d = [] {
		Data o;
		const nlohmann::json j = nlohmann::json::parse(FLAME_JSON);
		for (const auto &[el, rows] : j.at("lines").items()) {
			for (const auto &r : rows) {
				o.lines[el].push_back({ r.at(0).get<double>(), r.at(1).get<double>(), r.at(2).get<double>(), r.at(3).get<double>() });
			}
		}
		for (const auto &[b, rows] : j.at("bands").items()) {
			for (const auto &r : rows) {
				o.bands[b].push_back({ r.at(0).get<double>(), r.at(1).get<double>() });
			}
		}
		const nlohmann::json &m = j.at("model");
		for (const auto &[el, g] : m.at("ground_g").items()) {
			o.ground_g[el] = g.get<double>();
		}
		for (const auto &[el, s] : m.at("band_light").items()) {
			o.band_light[el] = s.get<double>();
		}
		for (const auto &[el, b] : m.at("band_of").items()) {
			o.band_of[el] = b.get<std::string>();
		}
		// (Stage 1195) each molecule's bands as its spectrum read at its peaks: straight between two within the gap, to
		// nought `edge` past one with none so near; each peak's light its hat's area
		const double edge = m.at("band_edge_nm").get<double>(), gap = m.at("band_gap_nm").get<double>();
		for (const auto &[molecule, rows] : o.bands) {
			std::vector<std::array<double, 2>> sorted = rows;
			std::sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) { return a[0] < b[0]; });
			for (size_t i = 0; i < sorted.size(); ++i) {
				const double before = i > 0 ? sorted[i][0] - sorted[i - 1][0] : gap + 1.0, after = i + 1 < sorted.size() ? sorted[i + 1][0] - sorted[i][0] : gap + 1.0;
				Data::Hat h;
				h.nm = sorted[i][0];
				h.left = before <= gap ? before : edge;
				h.right = after <= gap ? after : edge;
				h.light = sorted[i][1] * 0.5 * (h.left + h.right);
				o.hats[molecule].push_back(h);
			}
		}
		for (const auto &[el, g] : m.at("mass").items()) {
			o.mass[el] = g.get<double>();
		}
		o.drop = m.at("drop_ml").get<double>();
		{
			// (Stage 1575) the loop: its wire's heat capacity, the loop's length of it; each salt's JANAF rows
			const nlohmann::json &l = m.at("loop");
			o.loop.loop_m = l.at("loop_mm").get<double>() * 1e-3;
			o.loop.wire_m = l.at("wire_mm").get<double>() * 1e-3;
			const double wire_m3 = 0.25 * 3.14159265358979323846 * o.loop.wire_m * o.loop.wire_m * 3.14159265358979323846 * o.loop.loop_m;
			o.loop.wire_j_k = wire_m3 * l.at("wire").at("density_g_cm3").get<double>() * 1e3 * l.at("wire").at("cp_j_kg_k").get<double>();
			o.loop.like = l.at("like").get<std::string>();
			{
				const nlohmann::json &e = l.at("emissivity");
				const std::vector<double> c = e.at("celsius").get<std::vector<double>>(), v = e.at("value").get<std::vector<double>>();
				for (size_t k = 0; k < c.size(); ++k) {
					o.loop.emissivity.emplace_back(c[k] + 273.15, v.at(k));
				}
			}
			const nlohmann::json &film = l.at("film");
			o.loop.fuller_constant = film.at("constant").get<double>();
			o.loop.fuller_power = film.at("power").get<double>();
			o.loop.air_volume = film.at("air_volume").get<double>();
			o.loop.air_mass = film.at("air_mass").get<double>();
			o.loop.vapour_volume = film.at("vapour_volume").get<double>();
			const std::vector<double> kelvin = l.at("kelvin").get<std::vector<double>>();
			for (const auto &[el, salt] : l.at("salts").items()) {
				Data::Salt x;
				x.kg_mol = salt.at("g_mol").get<double>() * 1e-3;
				const std::vector<double> gas = salt.at("log_kf").at("gas").get<std::vector<double>>(), condensed = salt.at("log_kf").at("condensed").get<std::vector<double>>();
				for (size_t k = 0; k < kelvin.size(); ++k) {
					x.rows.emplace_back(kelvin[k], gas.at(k) - condensed.at(k));
				}
				o.loop.salts[el] = x;
			}
		}
		// (Stage 1195) the solution a brightness is told at (a loop's drop of it); (Stage 1222) the lines' depth from the
		// flame as it is fed (`taken`, made only when a flame shows a metal), not fitted to any salt's colour
		o.drop_mol = o.drop * 1e-3 * m.at("taken_back").at("molar").get<double>();
		{
			const nlohmann::json &dm = m.at("damping");
			for (const auto &[el, v] : dm.at("measured").items()) {
				o.damping[el] = { v.at("a").get<double>(), v.at("kelvin").get<double>() };
			}
			o.damping_power = dm.at("power").get<double>();
			o.damping_else = dm.at("else").get<std::string>();
		}
		// (Stage 1195) a chloride's light against its hydroxide's where the flame holds `at_umol` of chloride: its strongest
		// band's peak `peak` of the hydroxide's, each molecule's light its hats' over its strongest peak
		{
			const nlohmann::json &c = m.at("chloride");
			const auto per_peak = [&](const std::string &molecule) {
				double sum = 0.0, top = 0.0;
				for (const Data::Hat &h : o.hats.at(molecule)) {
					sum += h.light;
				}
				for (const auto &b : o.bands.at(molecule)) {
					top = std::max(top, b[1]);
				}
				return sum / top;
			};
			for (const auto &[el, band] : c.at("bands").items()) {
				const std::string molecule = band.get<std::string>();
				o.chloride_of[el] = Data::Chloride{ molecule, c.at("peak").get<double>() * per_peak(molecule) / per_peak(o.band_of.at(el)), c.at("at_umol").get<double>() * 1e-6 };
			}
		}
		o.fade = m.at("fade_s").get<double>();
		{
			// (Stage 1936) the free atoms' constants (data/flame.json's "free_atoms")
			const nlohmann::json &f = m.at("free_atoms"), &burner = f.at("burner");
			o.free_k = f.at("kelvin").get<std::vector<double>>();
			o.burner_gas = FuelAir{ burner.at("c").get<double>(), burner.at("h").get<double>(), burner.at("phi").get<double>() };
			o.n2_per_o2 = burner.at("n2_per_o2").get<double>();
			for (const auto &[gas, rows] : f.at("gas").items()) {
				o.burnt[gas] = rows.get<std::vector<double>>();
			}
			for (const auto &[el, metal] : f.at("metals").items()) {
				Data::Metal &to = o.metals[el];
				to.atom = metal.at("atom").get<std::vector<double>>();
				for (const auto &b : metal.at("bound")) {
					to.bound.push_back(Data::Bound{ b.at("h").get<int>(), b.at("o").get<int>(), b.at("log10_k").get<std::vector<double>>() });
				}
			}
		}
		{
			const nlohmann::json &f = m.at("feed");
			o.feed_ml_min = f.at("uptake_ml_min").get<double>();
			o.feed_reaching = f.at("reaching").get<double>();
			o.feed_air_l_min = f.at("air_l_min").get<double>();
			o.feed_room_k = f.at("room_k").get<double>();
		}
		if (j.contains("bunsen") && j.contains("field")) { // (Stage 514)
			const nlohmann::json &b = j.at("bunsen"), &make = j.at("field").at("bunsen"), &gas = j.at("field").at("fuels").at("methane");
			o.bunsen.over_laminar = b.at("over_laminar").get<double>();
			o.bunsen.soot_drift = b.at("soot_drift").get<double>();
			o.bunsen.soot_burns = { b.at("soot_burns").at("rate").get<double>(), b.at("soot_burns").at("kj_mol").get<double>() * 1e3, b.at("soot_burns").at("m2_g").get<double>() * 1e3 };
			o.bunsen.fall = b.at("fall").get<double>();
			o.bunsen.gap = b.at("gap_mm").get<double>() * 1e-3;
			o.bunsen.zone_mol = b.at("zone_mol").get<double>();
			o.bunsen.main_mol = b.at("main_mol").get<double>();
			o.bunsen.back = b.at("limits").at("strikes_back_per_s").get<std::array<double, 3>>();
			o.bunsen.off = b.at("limits").at("blows_off_per_s").get<std::array<double, 2>>();
			o.bunsen.nusselt = b.at("barrel").at("nusselt").get<double>();
			o.bunsen.barrel = b.at("barrel").at("length_mm").get<double>() * 1e-3;
			o.bunsen.gas_ml_min = make.at("gas_ml_min").get<double>();
			o.bunsen.least = make.at("least").get<double>();
			o.bunsen.primary_air = make.at("primary_air").get<double>();
			o.bunsen.bore = make.at("bore_mm").get<double>() * 1e-3;
			o.bunsen.air_per_mol = gas.at("air_mol_per_mol").get<double>();
			o.bunsen.adiabatic_k = gas.at("adiabatic_k").get<double>();
			o.bunsen.metered_k = j.at("field").at("air").at("kelvin").get<double>();
			const auto fastest = [](const nlohmann::json &f) {
				const std::vector<double> s = f.at("flame_speed").at("cm_s").get<std::vector<double>>();
				return *std::max_element(s.begin(), s.end());
			};
			o.bunsen.burning_m_s = fastest(gas) * 1e-2; // (Stage 842)
			// (Stage 565) a cartridge burner: the Bunsen's but for its make, its fuel and its can
			if (j.contains("cartridge") && j.at("field").contains("cartridge")) {
				const nlohmann::json &c = j.at("cartridge"), &own = j.at("field").at("cartridge");
				Bunsen &k = o.cartridge;
				k = o.bunsen;
				k.kind = "cartridge";
				k.fuel = own.at("fuel").get<std::string>();
				const nlohmann::json &fuel = j.at("field").at("fuels").at(k.fuel);
				k.gas_ml_min = own.at("gas_ml_min").get<double>();
				k.least = own.at("least").get<double>();
				k.primary_air = own.at("primary_air").get<double>();
				k.bore = own.at("bore_mm").get<double>() * 1e-3;
				k.air_per_mol = fuel.at("air_mol_per_mol").get<double>();
				k.adiabatic_k = fuel.at("adiabatic_k").get<double>();
				const double ratio = fastest(fuel) / fastest(gas);
				k.back_scale = ratio * ratio;
				k.burning_m_s = fastest(fuel) * 1e-2;
				k.can_volume = c.at("can_ml").get<double>() * 1e-6;
				k.fuel_g = c.at("fuel_g").get<double>();
				k.rated_pa = c.at("rated_kpa").get<double>() * 1e3;
				k.rated_k = c.at("rated_c").get<double>() + 273.15;
				k.can_w_k = c.at("can_w_k").get<double>();
			}
			// (Stage 595) a Meker burner: the Bunsen's on the main, its gas all through its head's grid, premixed with
			// the air each hole needs; its bore its head (its holes light one another: it holds as one mouth); it never
			// strikes back where its holes are narrower than its gas's quenching distance (a square hole quenches more than a
			// slit as wide)
			if (j.contains("meker") && j.at("field").contains("meker")) {
				const nlohmann::json &head = j.at("meker"), &hole = j.at("field").at("meker");
				Bunsen &k = o.meker;
				k = o.bunsen;
				k.kind = "meker";
				k.fuel = hole.at("fuel").get<std::string>();
				const nlohmann::json &fuel = j.at("field").at("fuels").at(k.fuel);
				k.gas_ml_min = head.at("gas_ml_min").get<double>();
				k.least = hole.at("least").get<double>();
				k.primary_air = hole.at("primary_air").get<double>();
				k.bore = hole.at("grid").at("head_mm").get<double>() * 1e-3;
				k.air_per_mol = fuel.at("air_mol_per_mol").get<double>();
				k.adiabatic_k = fuel.at("adiabatic_k").get<double>();
				k.back_scale = hole.at("bore_mm").get<double>() < head.at("quenching_mm").get<double>() ? 0.0 : 1.0;
				k.burning_m_s = fastest(fuel) * 1e-2;
			}
		}
		if (j.contains("safety")) { // (Stage 608) a flame-failure device's tip: a cap of a thin wall, its end and its side
			const nlohmann::json &t = j.at("safety");
			const auto f_to_k = [](double f) { return (f - 32.0) / 1.8 + 273.15; };
			constexpr double pi = 3.14159265358979323846;
			const nlohmann::json &engage = t.at("engage_f");
			o.safety.engage_k = f_to_k(0.5 * (engage.at(0).get<double>() + engage.at(1).get<double>()));
			o.safety.drop_k = f_to_k(t.at("drop_f").get<double>());
			const double d = t.at("diameter_mm").get<double>() * 1e-3, l = t.at("length_mm").get<double>() * 1e-3, wall = t.at("wall_mm").get<double>() * 1e-3;
			o.safety.diameter = d;
			o.safety.area = pi * d * l + 0.25 * pi * d * d;
			o.safety.capacity = t.at("density").get<double>() * t.at("cp").get<double>() * o.safety.area * wall;
			o.safety.down_w_k = t.at("k").get<double>() * pi * d * wall / (t.at("to_base_mm").get<double>() * 1e-3);
			o.safety.emissivity = t.at("emissivity").get<double>();
		}
		if (j.contains("spirit")) { // (Stage 124)
			const nlohmann::json &s = j.at("spirit");
			o.spirit.b_number = s.at("b_number").get<double>();
			o.spirit.film_k_over_cp = s.at("film_k_over_cp_kg_m_s").get<double>();
			o.spirit.wick_radius = s.at("wick_radius_mm").get<double>() * 1e-3;
			o.spirit.autoignition = s.at("autoignition_c").get<double>() + 273.15;
			o.spirit.radiant_fraction = s.at("radiant_fraction").get<double>();
			o.spirit.zone_volume = s.at("zone_ml").get<double>() * 1e-6;
			o.spirit.wick_volume = s.at("wick_ml").get<double>() * 1e-6;
			o.spirit.wick_w_k = s.at("wick_w_k").get<double>();
			o.spirit.plume_mol_s = s.at("plume_mol_s").get<double>();
			o.spirit.air_exchange = s.at("air_exchange_m").get<double>();
			o.spirit.bottle_volume = s.at("bottle_ml").get<double>() * 1e-6;
			o.spirit.glass_g = s.at("glass_g").get<double>();
			// (Stage 1096) its burnt gas's: its flame's field's gap over its wick, its fuel's in "field" "fuels"
			const auto gas_of_its = [&](Spirit &to, const std::string &field, const std::string &fuel) {
				const nlohmann::json &f = j.at("field").at("fuels").at(fuel);
				constexpr double O2_G_MOL = 31.998, AIR_O2 = 0.21;
				to.gap = j.at("field").at(field).at("bench_gap_mm").get<double>() * 1e-3;
				to.adiabatic_k = f.at("adiabatic_k").get<double>();
				to.air_per_mol = f.at("oxygen_per_fuel").get<double>() * f.at("molar_mass").get<double>() / O2_G_MOL / AIR_O2;
			};
			gas_of_its(o.spirit, "spirit", o.spirit.fuel);
			o.spirit.sibulkin = s.at("sibulkin").get<double>();
			o.spirit.match_w = s.at("match_w").get<double>();
			o.spirit.match_s = s.at("match_s").get<double>();
			o.spirit.wick_mm = s.at("wick_mm").get<double>(); // (Stage 587)
			o.spirit.outside_diameter = s.at("outside_mm").at("diameter").get<double>() * 1e-3; // (Stage 783)
			o.spirit.outside_height = s.at("outside_mm").at("height").get<double>() * 1e-3;
			o.spirit.wick_least_mm = s.at("wick_least_mm").get<double>();
			o.spirit.wick_most_mm = s.at("wick_most_mm").get<double>();
			if (s.contains("extinction")) { // (Stage 770)
				for (const auto &[name, f] : s.at("extinction").at("limits").items()) {
					Data::Limit l;
					l.co2 = f.at("co2").get<double>();
					if (f.contains("formula")) {
						const std::string formula = f.at("formula").get<std::string>();
						const std::regex atom("([A-Z][a-z]?)([0-9]*)");
						for (auto it = std::sregex_iterator(formula.begin(), formula.end(), atom); it != std::sregex_iterator(); ++it) {
							const double n = (*it)[2].length() > 0 ? std::stod((*it)[2].str()) : 1.0;
							(*it)[1] == "C" ? l.own.c += n : (*it)[1] == "H" ? l.own.h += n : (*it)[1] == "O" ? l.own.o += n : 0.0;
						}
						l.own.hf = f.at("hf_kj").get<double>() * 1e3;
					} else {
						l.species = name;
					}
					o.limits.push_back(l);
				}
			}
			if (s.contains("fuels")) { // (Stage 587) each other fuel's own; the rest its make's
				for (const auto &[name, f] : s.at("fuels").items()) {
					if (!f.is_object()) {
						continue; // (its note)
					}
					Spirit other = o.spirit;
					other.fuel = name;
					other.b_number = f.at("b_number").get<double>();
					other.film_k_over_cp = f.at("film_k_over_cp_kg_m_s").get<double>();
					other.autoignition = f.at("autoignition_c").get<double>() + 273.15;
					other.radiant_fraction = f.at("radiant_fraction").get<double>();
					other.plume_mol_s = f.at("plume_mol_s").get<double>();
					gas_of_its(other, "spirit_" + name, name);
					o.spirits.emplace(name, other);
				}
			}
		}
		return o;
	}();
	return d;
}

constexpr double SQRT_PI_ = 1.7724538509055160273;
// (Stage 1222) a line's Doppler width (nm, its 1/e half width) at a temperature: lambda sqrt(2 k T / m) / c
double doppler_nm(double nm, double mass_amu, double kelvin) {
	return nm * std::sqrt(2.0 * 1.380649e-23 * kelvin / (mass_amu * 1.66053906660e-27)) / 2.99792458e8;
}

// (Stage 1222) the lines the flame takes back, from the flame as it is fed: a flame photometer's feed (its uptake, the
// share that reaches the flame, its air) of the measured solution gives its atoms' density in the burnt gas at the
// burner's temperature, all free and neutral; through the bench burner's stream, as wide as its bore, their column; a
// line's depth at its centre 0.02654 f N (its lower level's share) over sqrt(pi) its Doppler width, which is its
// line_strength times one constant: `depth`, per unit of line_strength and per mol in the flame (a loop's drop the feed's
// column). No salt's colour sets it (Stage 1195's fit to potassium's is gone). And the light of a mol in the flame:
// sodium's lines at a loop's drop, each Planck's law at the burner's temperature times its equivalent width, over the
// room's white at 560 nm (D65 at ROOM_WHITE_CD_M2); sodium's Boltzmann sum there, the unit of brightness. Made at a
// flame's first metal, not at a lab's start (a lab without a flame test pays nothing).
struct Taken {
	double depth = 0.0, sodium = 1.0, per_mol = 0.0;
};

const Taken &taken() {
	static const Taken t = [] {
		const Data &o = data();
		Taken out;
		const std::array<double, 4> *d2 = nullptr; // (any line gives the one constant: sodium's strongest)
		for (const std::array<double, 4> &l : o.lines.at("Na")) {
			d2 = d2 == nullptr || l[1] * l[2] > (*d2)[1] * (*d2)[2] ? &l : d2;
		}
		const double molar = o.drop_mol / (o.drop * 1e-3); // the measured solution's
		const double n_cm3 = o.feed_ml_min * 1e-3 * o.feed_reaching / o.feed_air_l_min * molar * 6.02214076e23 * 1e-3 * o.feed_room_k / REFERENCE_K;
		const double path_cm = o.bunsen.bore * 100.0;
		const double lam_cm = (*d2)[0] * 1e-7, f = 1.4992 * lam_cm * lam_cm * (*d2)[2] * (*d2)[1] / o.ground_g.at("Na");
		const double dnu = doppler_nm((*d2)[0], o.mass.at("Na"), REFERENCE_K) / (*d2)[0] * 2.99792458e10 / lam_cm; // Hz
		const double tau = 0.026540 * f * n_cm3 * path_cm / (SQRT_PI_ * dnu); // (a resonance line: its lower level the ground)
		out.depth = tau / (o.drop_mol * line_strength(o.mass.at("Na"), o.ground_g.at("Na"), *d2, REFERENCE_K));
		// (Stage 1296) `depth` is a mol of free atoms'; sodium's drop holds beta of it free
		const double na_free = o.drop_mol * free_share("Na", REFERENCE_K);
		double sum = 0.0;
		for (const std::array<double, 4> &l : o.lines.at("Na")) {
			sum += l[2] * l[1] * chem::portable::exp(-HC_K * l[3] / REFERENCE_K) / l[0] * kept(out.depth * na_free * line_strength(o.mass.at("Na"), o.ground_g.at("Na"), l, REFERENCE_K), damping("Na", l, REFERENCE_K));
		}
		out.sodium = free_share("Na", REFERENCE_K) * sum / o.ground_g.at("Na");
		double lum = 0.0;
		for (size_t k = 0; k < chem::optics::d65().size(); ++k) {
			lum += chem::optics::d65()[k] * chem::optics::ybar()[k];
		}
		const double white = chem::optics::d65()[180] * ROOM_WHITE_CD_M2 / 683.002 / lum; // W / (m^2 sr nm) at 560 nm
		double na = 0.0;
		for (const std::array<double, 4> &l : o.lines.at("Na")) {
			const double depth = out.depth * na_free * line_strength(o.mass.at("Na"), o.ground_g.at("Na"), l, REFERENCE_K);
			na += chem::optics::planck(l[0], REFERENCE_K) * doppler_nm(l[0], o.mass.at("Na"), REFERENCE_K) * SQRT_PI_ * depth * kept(depth, damping("Na", l, REFERENCE_K));
		}
		out.per_mol = na / white / o.drop_mol;
		return out;
	}();
	return t;
}

double line_kept(const std::string &el, const std::array<double, 4> &l, double kelvin, double mol) {
	const Data &d = data();
	return kept(taken().depth * free_share(el, kelvin) * (mol >= 0.0 ? mol : d.drop_mol) * line_strength(d.mass.at(el), d.ground_g.at(el), l, kelvin), damping(el, l, kelvin));
}

// Boltzmann's sum over an element's lines at T: sum of g_k A_ki exp(-hc E_k / kT) / lambda, over its ground level's g,
// each line's as much as leaves the flame (Stage 1195); (Stage 1296) of its free atoms alone
double atom_sum(const std::string &el, double kelvin, double mol) {
	const Data &d = data();
	double sum = 0.0;
	for (const auto &l : d.lines.at(el)) {
		sum += l[2] * l[1] * chem::portable::exp(-HC_K * l[3] / kelvin) / l[0] * line_kept(el, l, kelvin, mol);
	}
	return free_share(el, kelvin) * sum / d.ground_g.at(el);
}

} // namespace

bool shows(const std::string &element) {
	return data().lines.count(element) != 0;
}

bool binds(const std::string &element) {
	return element == "Cl" && !data().chloride_of.empty();
}

bool chloride_shows(const std::string &element) {
	return data().chloride_of.count(element) != 0;
}

double damping_of(const std::string &element, double nm, double kelvin) {
	const Data &d = data();
	const auto found = d.lines.find(element);
	if (found == d.lines.end()) {
		return 0.0;
	}
	for (const std::array<double, 4> &l : found->second) {
		if (l[0] == nm) {
			return damping(element, l, kelvin);
		}
	}
	return 0.0;
}

double optical_depth(const std::string &element, double nm, double kelvin, double mol) {
	const Data &d = data();
	const auto found = d.lines.find(element);
	if (found == d.lines.end()) {
		return 0.0;
	}
	for (const std::array<double, 4> &l : found->second) {
		if (l[0] == nm) {
			return taken().depth * free_share(element, kelvin) * (mol >= 0.0 ? mol : d.drop_mol) * line_strength(d.mass.at(element), d.ground_g.at(element), l, kelvin);
		}
	}
	return 0.0;
}

double free_fraction(const std::string &element, double kelvin) {
	return free_share(element, kelvin);
}

double free_fraction(const std::string &element, double kelvin, const FuelAir &gas) {
	return free_in(element, burnt_gas(gas, kelvin), kelvin);
}

double fade_s() {
	return data().fade;
}

double drop_ml() {
	return data().drop;
}

// (Stage 498) how much of a metal's bands' light at the lab burner's 1927 C is its chloride's, beside `chloride_mol` in the
// flame: the chloride's light against the hydroxide's in proportion to it, their sum held
double chloride_share(const std::string &el, double chloride_mol) {
	const auto c = data().chloride_of.find(el);
	if (c == data().chloride_of.end() || !(chloride_mol > 0.0)) {
		return 0.0;
	}
	const double against = c->second.light * chloride_mol / c->second.at_mol;
	return against / (1.0 + against);
}

// each of an element's molecules' bands at T: its peak (nm), how far its hat falls to nought on either side (Stage 1195),
// and its light against sodium's atoms at the lab burner's 1927 C: its calibrated light there, times Boltzmann's factor
// for its photon's energy between there and T
struct BandLight {
	double nm = 0.0, left = 0.0, right = 0.0, light = 0.0;
};
std::vector<BandLight> band_lights(const std::string &el, double kelvin, double chloride_mol) {
	const Data &d = data();
	std::vector<BandLight> out;
	const auto light = d.band_light.find(el);
	if (light == d.band_light.end()) {
		return out;
	}
	const auto add = [&](const std::string &molecule, double whole) {
		const auto &hats = d.hats.at(molecule);
		double sum = 0.0;
		for (const auto &h : hats) {
			sum += h.light;
		}
		for (const auto &h : hats) {
			out.push_back(BandLight{ h.nm, h.left, h.right, whole * h.light / sum * chem::portable::exp(-HC_K * (1.0e7 / h.nm) * (1.0 / kelvin - 1.0 / REFERENCE_K)) });
		}
	};
	const double bound = chloride_share(el, chloride_mol);
	add(d.band_of.at(el), light->second * (1.0 - bound));
	if (bound > 0.0) {
		add(d.chloride_of.at(el).band, light->second * bound);
	}
	return out;
}

std::vector<Part> parts(const std::string &el, double kelvin, double chloride_mol, double mol) {
	const Data &d = data();
	std::vector<Part> out;
	if (!shows(el) || !(kelvin > 0.0)) {
		return out;
	}
	const double total = brightness(el, kelvin, chloride_mol, mol);
	for (const auto &l : d.lines.at(el)) {
		out.push_back(Part{ l[0], 0.0, free_share(el, kelvin) * l[2] * l[1] * chem::portable::exp(-HC_K * l[3] / kelvin) / l[0] * line_kept(el, l, kelvin, mol) / d.ground_g.at(el) / taken().sodium / total }); // (Stage 1296: its free atoms')
	}
	for (const BandLight &b : band_lights(el, kelvin, chloride_mol)) {
		out.push_back(Part{ b.nm, 0.5 * (b.left + b.right), b.light / total, b.left, b.right });
	}
	return out;
}

double brightness(const std::string &el, double kelvin, double chloride_mol, double mol) {
	if (!shows(el) || !(kelvin > 0.0)) {
		return 0.0;
	}
	// its atoms' light against sodium's at the lab burner's 1927 C (a loop's drop of it), and its molecule's bands beside them
	double bands = 0.0;
	for (const BandLight &b : band_lights(el, kelvin, chloride_mol)) {
		bands += b.light;
	}
	return atom_sum(el, kelvin, mol) / taken().sodium + bands;
}

// the chloride among what a flame holds, mol (Stage 498)
static double chloride(const std::vector<std::pair<std::string, double>> &elements_mol) {
	double mol = 0.0;
	for (const auto &[el, held] : elements_mol) {
		mol += binds(el) ? held : 0.0;
	}
	return mol;
}

std::array<double, NM> glow(const std::vector<std::pair<std::string, double>> &elements_mol, double kelvin) {
	std::array<double, NM> out{};
	const chem::optics::Spectrum &room = chem::optics::d65();
	const double bound = chloride(elements_mol);
	const double white = room[180]; // the room's light at 560 nm: the unit
	for (const auto &[el, mol] : elements_mol) {
		if (!(mol > 0.0) || !shows(el)) {
			continue;
		}
		const double light = taken().per_mol * mol * brightness(el, kelvin, bound, mol); // (Stage 1222) multiples of the room's white at 560 nm times nm, at the flame's middle
		for (const Part &p : parts(el, kelvin, bound, mol)) {
			const double energy = light * p.share;
			if (p.fwhm > 0.0) {
				// a band: its hat (Stage 1195: its spectrum straight from its peak to its neighbours') sampled at each
				// nanometre, its samples summing to its energy
				double sum = 0.0;
				std::array<double, NM> g{};
				for (int k = 0; k < NM; ++k) {
					const double u = 380.0 + k - p.nm;
					g[static_cast<size_t>(k)] = u < 0.0 ? std::max(1.0 + u / p.left, 0.0) : std::max(1.0 - u / p.right, 0.0);
					sum += g[static_cast<size_t>(k)];
				}
				for (int k = 0; sum > 0.0 && k < NM; ++k) {
					out[static_cast<size_t>(k)] += energy * g[static_cast<size_t>(k)] / sum;
				}
			} else {
				// a line: on the two nanometres about its centre, in shares that keep its whole and its centre
				const double x = p.nm - 380.0;
				const int k = static_cast<int>(std::floor(x));
				const double f = x - k;
				if (k >= 0 && k + 1 < NM) {
					out[static_cast<size_t>(k)] += energy * (1.0 - f);
					out[static_cast<size_t>(k + 1)] += energy * f;
				}
			}
		}
	}
	// as a multiple of the room's light at each nanometre
	for (int k = 0; k < NM; ++k) {
		out[static_cast<size_t>(k)] *= white / room[static_cast<size_t>(k)];
	}
	return out;
}

std::vector<std::pair<double, double>> spikes(const std::vector<std::pair<std::string, double>> &elements_mol, double kelvin, int most) {
	struct Run {
		double from, to, light;
	};
	std::vector<Run> runs;
	const double bound = chloride(elements_mol);
	for (const auto &[el, mol] : elements_mol) {
		if (!(mol > 0.0) || !shows(el)) {
			continue;
		}
		const double light = taken().per_mol * mol * brightness(el, kelvin, bound, mol);
		const std::vector<Part> made = parts(el, kelvin, bound, mol);
		const auto seen = [](const Part &p) { // (Stage 498) how much of it the eye takes
			const size_t i = static_cast<size_t>(std::clamp(std::lround(p.nm) - 380l, 0l, static_cast<long>(NM - 1)));
			return p.share * (chem::optics::xbar()[i] + chem::optics::ybar()[i] + chem::optics::zbar()[i]);
		};
		double all = 0.0;
		for (const Part &p : made) {
			all += seen(p);
		}
		for (const Part &p : made) {
			const double k = std::floor(p.nm);
			// (a band is wide enough for the points; a line of under a thousandth of its element's light, left to them, but one
			// the eye takes a thousandth of its colour from: potassium's violet, 1e-4 of its light and a tenth of what is seen;
			// left to the points it was a grain over its flame, Stage 498; Stage 1222: at the feed's depth its red pairs so
			// taken back that its 693 and 580 nm lines are a hundredth of what is seen, a grain of 24 left to the points)
			if (p.fwhm > 0.0 || !(p.share > 1e-3 || seen(p) > 1e-3 * all) || k < 381.0 || k + 2.0 > 780.0) {
				continue;
			}
			runs.push_back(Run{ k - 1.0, k + 2.0, light * p.share });
		}
	}
	std::sort(runs.begin(), runs.end(), [](const Run &a, const Run &b) { return a.from < b.from; });
	std::vector<Run> merged;
	for (const Run &r : runs) {
		if (!merged.empty() && r.from <= merged.back().to) {
			merged.back().to = std::max(merged.back().to, r.to);
			merged.back().light += r.light;
		} else {
			merged.push_back(r);
		}
	}
	std::sort(merged.begin(), merged.end(), [](const Run &a, const Run &b) { return a.light > b.light; });
	if (merged.size() > static_cast<size_t>(std::max(most, 0))) {
		merged.resize(static_cast<size_t>(std::max(most, 0)));
	}
	// (Stage 498) a run cut at each of its whole nanometres, where the cuts allow it, the brightest first: the glow is a
	// straight line between two, so a band's middle is its mean and the fixed estimate has the line exactly. Read at one
	// point over the whole run (nought at its ends, its line between) a pixel settled with what its few points had found
	// of it, unlike its neighbour: a grain over sodium's flame and potassium's
	size_t spare = static_cast<size_t>(std::max(most, 0)) - std::min(merged.size(), static_cast<size_t>(std::max(most, 0)));
	std::vector<std::pair<double, double>> out;
	for (const Run &r : merged) {
		const size_t pairs = (static_cast<size_t>(r.to - r.from) + 2) / 2;
		if (pairs - 1 > spare) {
			out.emplace_back(r.from, r.to);
			continue;
		}
		spare -= pairs - 1;
		for (double nm = r.from; nm <= r.to; nm += 2.0) {
			const double from = std::min(nm, r.to - 1.0); // (an odd one's last pair shares a cut with the one before: none of no width, whose
			out.emplace_back(from, from + 1.0); // shape at its own middle is nought over nought)
		}
	}
	std::sort(out.begin(), out.end());
	return out;
}

const Spirit &spirit() {
	return data().spirit;
}

const Spirit *spirit_of(const std::string &fuel) {
	if (fuel.empty() || fuel == spirit().fuel) {
		return &spirit();
	}
	const auto found = data().spirits.find(fuel);
	return found != data().spirits.end() ? &found->second : nullptr;
}

// (Stage 770, GAME_SPEC §7 A flame put out)
bool fuel_of(const chem::SpeciesTable &table, chem::SpeciesId id, Fuel &out) {
	if (!table.has(id) || !table.species(id).has_thermo) {
		return false;
	}
	const chem::SpeciesDef &d = table.species(id);
	const std::string formula(d.formula);
	Fuel f;
	const std::regex atom("([A-Z][a-z]?)([0-9]*)");
	for (auto it = std::sregex_iterator(formula.begin(), formula.end(), atom); it != std::sregex_iterator(); ++it) {
		const double n = (*it)[2].length() > 0 ? std::stod((*it)[2].str()) : 1.0;
		if ((*it)[1] == "C") {
			f.c += n;
		} else if ((*it)[1] == "H") {
			f.h += n;
		} else if ((*it)[1] == "O") {
			f.o += n;
		} else {
			return false;
		}
	}
	if (!(f.oxygen() > 0.0)) {
		return false;
	}
	f.hf = d.hf; // (a gas's; a liquid's own vapour is the table's gas of the same formula: the caller names it)
	out = f;
	return true;
}

double adiabatic_k(const chem::SpeciesTable &table, const Fuel &fuel, const std::vector<double> &x, double kelvin) {
	const chem::SpeciesDef &co2 = table.species(chem::builtin::carbon_dioxide), &steam = table.species(chem::builtin::steam);
	const size_t o2 = static_cast<size_t>(chem::builtin::oxygen.index);
	if (o2 >= x.size() || !(x[o2] > 0.0) || !(fuel.oxygen() > 0.0)) {
		return 0.0;
	}
	const double drawn = fuel.oxygen() / x[o2]; // mol of the gas a mole of the fuel draws
	// what is heated: what it makes, and the gas's others (its oxygen burnt)
	double heated = fuel.c * co2.cp + 0.5 * fuel.h * steam.cp;
	for (size_t s = 0; s < x.size(); ++s) {
		if (s != o2 && x[s] > 0.0) {
			heated += drawn * x[s] * table.species(chem::SpeciesId{ static_cast<int32_t>(s) }).cp;
		}
	}
	const double released = fuel.hf - fuel.c * co2.hf - 0.5 * fuel.h * steam.hf; // J a mole of it (oxygen's none)
	return heated > 0.0 ? kelvin + released / heated : 0.0;
}

std::vector<double> air_with_co2(const chem::SpeciesTable &table, double co2) {
	std::vector<double> x(static_cast<size_t>(table.species_count()), 0.0);
	x[static_cast<size_t>(chem::builtin::nitrogen.index)] = 0.79 * (1.0 - co2);
	x[static_cast<size_t>(chem::builtin::oxygen.index)] = 0.21 * (1.0 - co2);
	x[static_cast<size_t>(chem::builtin::carbon_dioxide.index)] += co2;
	return x;
}

double critical_k(const chem::SpeciesTable &table) {
	double sum = 0.0;
	int n = 0;
	for (const Data::Limit &l : data().limits) {
		Fuel f = l.own;
		if (!l.species.empty() && !fuel_of(table, table.find(l.species), f)) {
			continue;
		}
		sum += adiabatic_k(table, f, air_with_co2(table, l.co2), 298.15);
		++n;
	}
	return n > 0 ? sum / n : 0.0;
}

double co2_limit(const chem::SpeciesTable &table, const Fuel &fuel) {
	const double critical = critical_k(table);
	const auto t = [&](double co2) { return adiabatic_k(table, fuel, air_with_co2(table, co2), 298.15); };
	if (!(t(0.0) > critical)) {
		return 0.0;
	}
	if (t(0.999) > critical) {
		return 1.0;
	}
	double lo = 0.0, hi = 0.999;
	for (int i = 0; i < 60; ++i) {
		const double mid = 0.5 * (lo + hi);
		(t(mid) > critical ? lo : hi) = mid;
	}
	return 0.5 * (lo + hi);
}

double wick_share(const Spirit &s, double mm) {
	if (mm == s.wick_mm) {
		return 1.0; // (as it is made: to its bit)
	}
	const double r = s.wick_radius * 1e3, h = std::clamp(mm, 0.0, s.wick_most_mm), made = std::sqrt((r * s.wick_mm / 2.0 + r * r / 4.0) / (r * r));
	return std::sqrt((r * h / 2.0 + r * r / 4.0) / (r * r)) / made;
}

double wick_kg_s(const Spirit &s) {
	return 4.0 * 3.14159265358979323846 * s.wick_radius * s.film_k_over_cp * chem::portable::log(1.0 + s.b_number);
}

const Bunsen &bunsen() {
	return data().bunsen;
}

namespace {
constexpr double PI_ = 3.14159265358979323846, GAS_R = 8.314462618, ATM = 101325.0;
}

const Bunsen *gas_burner(const std::string &kind) {
	if (kind == "meker") { // (Stage 595)
		return data().meker.kind == "meker" ? &data().meker : nullptr;
	}
	return kind == "bunsen" ? &bunsen() : kind == "cartridge" && !data().cartridge.fuel.empty() && data().cartridge.kind == "cartridge" ? &data().cartridge : nullptr;
}

double jet_share(const Bunsen &b, double over_pa) {
	return b.rated_pa > 0.0 ? std::sqrt(std::max(over_pa, 0.0) / b.rated_pa) : 1.0;
}

const Safety &safety() { return data().safety; }

namespace {
// the heat coefficient with the air at the film's temperature given (the loop's step takes it once for all it needs of it)
double tip_w_in(const Safety &s, double tip_k, double gas_k, double speed_m_s, const walls::Air &a) {
	using chem::portable::pow;
	const double film = 0.5 * (tip_k + gas_k);
	const double third = 1.0 / 3.0;
	// forced: Churchill and Bernstein's (1977), a cylinder across a stream
	double forced = 0.0;
	if (speed_m_s > 0.0) {
		const double re = speed_m_s * s.diameter / a.nu;
		forced = 0.3 + 0.62 * std::sqrt(re) * pow(a.pr, third) / pow(1.0 + pow(0.4 / a.pr, 2.0 * third), 0.25) * pow(1.0 + pow(re / 282000.0, 0.625), 0.8);
	}
	// free: Churchill and Chu's (1975), a horizontal cylinder, its gas's expansion 1/T at the film's
	const double ra = chem::STANDARD_GRAVITY * std::abs(tip_k - gas_k) / film * s.diameter * s.diameter * s.diameter / (a.nu * a.alpha);
	const double free = pow(0.6 + 0.387 * pow(ra, 1.0 / 6.0) / pow(1.0 + pow(0.559 / a.pr, 9.0 / 16.0), 8.0 / 27.0), 2.0);
	return pow(forced * forced * forced + free * free * free, third) * a.k / s.diameter;
}
} // namespace

double tip_w_m2_k(const Safety &s, double tip_k, double gas_k, double speed_m_s) {
	if (!(s.diameter > 0.0) || !(tip_k > 0.0) || !(gas_k > 0.0)) {
		return 0.0;
	}
	return tip_w_in(s, tip_k, gas_k, speed_m_s, walls::air_at(0.5 * (tip_k + gas_k)));
}

double tip_after(const Safety &s, double tip_k, double gas_k, double speed_m_s, double room_k, double seconds) {
	if (!(s.capacity > 0.0) || !(seconds > 0.0)) {
		return tip_k;
	}
	constexpr double SIGMA = 5.670374419e-8; // W/m^2 K^4 (CODATA 2018)
	const int steps = std::clamp(static_cast<int>(std::ceil(seconds / 0.25)), 1, 1 << 20);
	const double dt = seconds / steps;
	double t = tip_k;
	for (int n = 0; n < steps; ++n) {
		const double gained = tip_w_m2_k(s, t, gas_k, speed_m_s) * s.area * (gas_k - t);
		const double radiated = s.emissivity * SIGMA * s.area * (t * t * t * t - room_k * room_k * room_k * room_k);
		const double down = s.down_w_k * (t - room_k);
		t += dt * (gained - radiated - down) / s.capacity;
	}
	return t;
}

namespace {
// (Stage 1575) an element's salt: its own, else `like`'s; none where neither is held
const Data::Salt *salt_of(const std::string &element) {
	const Data::Loop &l = data().loop;
	auto found = l.salts.find(element);
	if (found == l.salts.end()) {
		found = l.salts.find(l.like);
	}
	return found == l.salts.end() ? nullptr : &found->second;
}

void add_to(std::vector<std::pair<std::string, double>> &load, const std::string &element, double mol) {
	auto at = std::lower_bound(load.begin(), load.end(), element, [](const auto &e, const std::string &el) { return e.first < el; });
	if (at != load.end() && at->first == element) {
		at->second += mol;
	} else {
		load.emplace(at, element, mol);
	}
}
} // namespace

namespace {
double vapour_of(const Data::Salt *s, double kelvin) {
	if (s == nullptr || s->rows.size() < 2 || !(kelvin > 0.0)) {
		return 0.0;
	}
	size_t k = 0; // (the two rows about it, or the nearest two)
	while (k + 2 < s->rows.size() && s->rows[k + 1].first < kelvin) {
		++k;
	}
	const auto &[t0, y0] = s->rows[k];
	const auto &[t1, y1] = s->rows[k + 1];
	const double b = (y1 - y0) / (1.0 / t0 - 1.0 / t1); // (its heat of vaporisation over R ln 10)
	constexpr double LN10 = 2.302585092994046;
	return 1e5 * chem::portable::exp(LN10 * (y0 - b * (1.0 / kelvin - 1.0 / t0))); // (a bar, 1e5 Pa)
}
} // namespace

double salt_vapour_pa(const std::string &element, double kelvin) {
	return vapour_of(salt_of(element), kelvin);
}

namespace {
double kinetic_of(const Data::Salt *s, double kelvin) {
	if (s == nullptr || !(kelvin > 0.0)) {
		return 0.0;
	}
	return vapour_of(s, kelvin) / std::sqrt(2.0 * PI_ * s->kg_mol * GAS_R * kelvin);
}
} // namespace

double salt_leaves_mol_m2_s(const std::string &element, double kelvin) {
	return kinetic_of(salt_of(element), kelvin);
}

double loop_m() {
	return data().loop.loop_m;
}

double loop_wire_j_k() {
	return data().loop.wire_j_k;
}

std::vector<std::pair<double, double>> salt_rows(const std::string &element) {
	const auto found = data().loop.salts.find(element);
	return found == data().loop.salts.end() ? std::vector<std::pair<double, double>>{} : found->second.rows;
}

double loop_emissivity(double kelvin) {
	const auto &rows = data().loop.emissivity;
	if (rows.size() < 2) {
		return 0.0;
	}
	size_t k = 0; // (straight between the two rows about it, the nearest two past the ends)
	while (k + 2 < rows.size() && rows[k + 1].first < kelvin) {
		++k;
	}
	const auto &[t0, e0] = rows[k];
	const auto &[t1, e1] = rows[k + 1];
	return std::max(e0 + (e1 - e0) * (kelvin - t0) / (t1 - t0), 0.0);
}

namespace {
// Fuller's law's factor over the temperature's power for a salt: its constants, its pair's reduced mass and volumes
double fuller_factor(const Data::Salt *s) {
	const Data::Loop &l = data().loop;
	const double mass_a = s->kg_mol * 1e3, mass_ab = 2.0 / (1.0 / mass_a + 1.0 / l.air_mass);
	const double across = chem::portable::pow(l.vapour_volume, 1.0 / 3.0) + chem::portable::pow(l.air_volume, 1.0 / 3.0);
	return 1e-4 * l.fuller_constant / (1.01325 * std::sqrt(mass_ab) * across * across); // (cm2/s, bar: Stage 519's law)
}

// what crosses the wire's film for a vapour pressure `p` at the wire (mol/m2 s): the air `a` at the film's temperature
double film_of(double fuller, double p, double wire_k, double gas_k, double speed_m_s, const walls::Air &a) {
	using chem::portable::pow;
	const Data::Loop &l = data().loop;
	const double d = l.wire_m, film = 0.5 * (wire_k + gas_k), third = 1.0 / 3.0;
	const double diff = fuller * pow(film, l.fuller_power), sc = a.nu / diff;
	// Sherwood: Churchill and Bernstein's cylinder across a stream and Churchill and Chu's free one, the heat's laws with the
	// Schmidt number for the Prandtl (the analogy; Ra from the film's buoyancy over its viscosity and diffusivity)
	double forced = 0.0;
	if (speed_m_s > 0.0) {
		const double re = speed_m_s * d / a.nu;
		forced = 0.3 + 0.62 * std::sqrt(re) * pow(sc, third) / pow(1.0 + pow(0.4 / sc, 2.0 * third), 0.25) * pow(1.0 + pow(re / 282000.0, 0.625), 0.8);
	}
	const double ra = chem::STANDARD_GRAVITY * std::abs(wire_k - gas_k) / film * d * d * d / (a.nu * diff);
	const double free = pow(0.6 + 0.387 * pow(ra, 1.0 / 6.0) / pow(1.0 + pow(0.559 / sc, 9.0 / 16.0), 8.0 / 27.0), 2.0);
	const double sh = pow(forced * forced * forced + free * free * free, third);
	return sh * diff / d * p / (GAS_R * wire_k); // (the vapour's concentration at the surface, the bulk's none)
}
} // namespace

double salt_diffusivity_m2_s(const std::string &element, double kelvin) {
	const Data::Salt *s = salt_of(element);
	if (s == nullptr || !(kelvin > 0.0)) {
		return 0.0;
	}
	return fuller_factor(s) * chem::portable::pow(kelvin, data().loop.fuller_power);
}

double salt_film_mol_m2_s(const std::string &element, double wire_k, double gas_k, double speed_m_s) {
	const Data::Salt *s = salt_of(element);
	const double p = vapour_of(s, wire_k);
	if (!(p > 0.0) || !(gas_k > 0.0)) {
		return 0.0;
	}
	return film_of(fuller_factor(s), p, wire_k, gas_k, speed_m_s, walls::air_at(0.5 * (wire_k + gas_k)));
}

double salt_leaves_in_film_mol_m2_s(const std::string &element, double wire_k, double gas_k, double speed_m_s) {
	const double kinetic = salt_leaves_mol_m2_s(element, wire_k), film = salt_film_mol_m2_s(element, wire_k, gas_k, speed_m_s);
	return kinetic > 0.0 && film > 0.0 ? 1.0 / (1.0 / kinetic + 1.0 / film) : 0.0; // (resistances add)
}

void loop_after(Bead &bead, std::vector<std::pair<std::string, double>> &load, const DropWater &water, double gas_k, double speed_m_s, double seconds, double room_k, double steps_per_s) {
	if (bead.metals.empty() || !(seconds > 0.0)) {
		return;
	}
	const Data::Loop &l = data().loop;
	const int steps = std::clamp(static_cast<int>(std::ceil(seconds * steps_per_s)), 1, 1 << 20);
	const double dt = seconds / steps, keep = chem::portable::exp(-dt / fade_s());
	const double wire_m2 = PI_ * l.wire_m * PI_ * l.loop_m, film_m2 = 2.0 * 0.25 * PI_ * l.loop_m * l.loop_m;
	// (hoisted from the steps: the two heat films' sizes, each metal's salt and Fuller's factor, found once)
	Safety wire, film;
	wire.diameter = l.wire_m;
	film.diameter = l.loop_m;
	struct Own {
		const Data::Salt *salt;
		double fuller;
		double at_k = -1.0, rate = 0.0; // (its rate per m2 at the wire's temperature `at_k`: found again only where that moves)
	};
	std::map<std::string, Own> own;
	for (const auto &[el, mol] : bead.metals) {
		const Data::Salt *x = binds(el) ? nullptr : salt_of(el);
		own[el] = Own{ x, x != nullptr ? fuller_factor(x) : 0.0 };
	}
	// (the wire's heat at the temperature `heat_k`, wet or dry: a wet drop holds the wire at its boiling point for seconds,
	// every input of the heat and of the salt's rate the same step to step, so what was found is kept, bit for bit)
	double heat_k = -1.0, heat_w_k = 0.0;
	bool heat_wet = false;
	walls::Air air_here;
	double air_k = -1.0; // (the wire's temperature `air_here` is the film's air for)
	int n = 0;
	for (; n < steps && !bead.metals.empty(); ++n) {
		// its heat: through its wire, a cylinder across the burnt gas's stream, and wet, its drop's too, a film across the
		// loop (its two faces, the loop's breadth across the stream). Its water warms to its boiling point, then boils
		const bool wet = bead.water_mol > 0.0 && water.boil_k > 0.0 && water.boils_j_mol > 0.0; // (a table with no water or steam: the drop dries at once)
		if (!wet) {
			bead.water_mol = 0.0;
		}
		if (bead.kelvin != heat_k || wet != heat_wet) {
			air_here = walls::air_at(0.5 * (bead.kelvin + gas_k)); // (the film's air, once for the heat)
			air_k = bead.kelvin;
			heat_w_k = tip_w_in(wire, bead.kelvin, gas_k, speed_m_s, air_here) * wire_m2 + (wet ? tip_w_in(film, bead.kelvin, gas_k, speed_m_s, air_here) * film_m2 : 0.0);
			heat_k = bead.kelvin;
			heat_wet = wet;
		}
		const double w_k = heat_w_k;
		constexpr double SIGMA = 5.670374419e-8; // W/m^2 K^4 (CODATA 2018)
		const double room = room_k, t2 = bead.kelvin * bead.kelvin;
		double joules = (w_k * (gas_k - bead.kelvin) - loop_emissivity(bead.kelvin) * SIGMA * wire_m2 * (t2 * t2 - room * room * room * room)) * dt;
		if (wet) {
			const double c = l.wire_j_k + bead.water_mol * water.cp;
			if (bead.kelvin < water.boil_k) {
				const double warms = std::min(joules, (water.boil_k - bead.kelvin) * c);
				bead.kelvin += warms / c;
				joules -= warms;
			}
			if (joules > 0.0 && water.boils_j_mol > 0.0) {
				const double boiled = std::min(bead.water_mol, joules / water.boils_j_mol);
				bead.water_mol -= boiled;
				joules -= boiled * water.boils_j_mol;
				bead.kelvin = water.boil_k;
			}
			if (bead.water_mol > 0.0) {
				joules = 0.0;
			}
		}
		bead.kelvin += joules / l.wire_j_k;
		// what is in the flame fades; its salt leaves it, each metal's by its own vapour pressure, a chloride's chlorine
		// with its metals (their share that left)
		for (auto &[el, mol] : load) {
			mol *= keep;
		}
		double metals = 0.0, left = 0.0;
		for (auto &[el, mol] : bead.metals) {
			if (binds(el)) {
				continue;
			}
			Own &o = own.at(el);
			if (bead.kelvin != o.at_k) {
				const double kinetic = kinetic_of(o.salt, bead.kelvin), p = vapour_of(o.salt, bead.kelvin);
				if (bead.kelvin != air_k) { // (the film's air at the wire's temperature now, where the heat's was for the step's start)
					air_here = walls::air_at(0.5 * (bead.kelvin + gas_k));
					air_k = bead.kelvin;
				}
				const double across = p > 0.0 ? film_of(o.fuller, p, bead.kelvin, gas_k, speed_m_s, air_here) : 0.0;
				o.rate = kinetic > 0.0 && across > 0.0 ? 1.0 / (1.0 / kinetic + 1.0 / across) : 0.0; // (resistances add)
				o.at_k = bead.kelvin;
			}
			const double leaves = std::min(mol, o.rate * wire_m2 * dt);
			metals += mol;
			left += leaves;
			mol -= leaves;
			add_to(load, el, leaves);
		}
		for (auto &[el, mol] : bead.metals) {
			if (binds(el)) {
				const double leaves = metals > 0.0 && left < metals ? mol * left / metals : mol;
				mol -= leaves;
				add_to(load, el, leaves);
			}
		}
		std::erase_if(bead.metals, [](const auto &e) { return !(e.second > 0.0); });
	}
	if (n < steps) { // (spent within the step: what is in the flame fades over the rest of it)
		const double rest = chem::portable::exp(-(steps - n) * dt / fade_s());
		for (auto &[el, mol] : load) {
			mol *= rest;
		}
	}
	if (bead.metals.empty()) {
		bead = Bead{};
	}
}

Gas gas_at(double valve, double air, double ml_min) {
	return gas_at(bunsen(), valve, air, ml_min);
}

Gas gas_at(const Bunsen &b, double valve, double air, double ml_min) {
	Gas g;
	if (!(valve > 0.0) || !(ml_min > 0.0)) {
		return g;
	}
	const double open = std::min(valve, 1.0);
	g.mol_s = ml_min * 1e-6 / 60.0 * (b.least + (1.0 - b.least) * open) * ATM / (GAS_R * b.metered_k);
	g.air = b.primary_air * std::clamp(air, 0.0, 1.0);
	return g;
}

double strikes_back_per_s(double phi) {
	return strikes_back_per_s(bunsen(), phi);
}

double blows_off_per_s(double phi) {
	return blows_off_per_s(bunsen(), phi);
}

double strikes_back_per_s(const Bunsen &b, double phi) {
	const std::array<double, 3> &c = b.back;
	return phi > 0.0 ? std::max((c[0] * phi + c[1]) * phi + c[2], 0.0) * b.back_scale : 0.0;
}

double blows_off_per_s(const Bunsen &b, double phi) {
	const std::array<double, 2> &c = b.off;
	return phi > 0.0 ? std::max(c[0] * phi + c[1], 0.0) : 0.0;
}

Stream stream_at(const Gas &gas, double ml_min) {
	return stream_at(bunsen(), gas, ml_min);
}

Stream stream_at(const Bunsen &b, const Gas &gas, double ml_min) {
	Stream s;
	if (!(gas.mol_s > 0.0) || !(ml_min > 0.0)) {
		return s;
	}
	const double m3_s = gas.mol_s * (1.0 + b.air_per_mol * gas.air) * GAS_R * b.metered_k / ATM;
	s.phi = gas.air > 0.0 ? 1.0 / gas.air : 0.0;
	s.per_s = 4.0 * m3_s / (PI_ * 0.125 * b.bore * b.bore * b.bore * (ml_min / b.gas_ml_min)); // (its bore cubed as its gas)
	return s;
}

Holds holds(const Stream &s) {
	return holds(bunsen(), s);
}

Holds holds(const Bunsen &b, const Stream &s) {
	if (!(s.phi > 0.0) || !(s.per_s > 0.0)) {
		return Holds::Port; // (all fuel: a diffusion flame, at its mouth whatever its speed)
	}
	return s.per_s < strikes_back_per_s(b, s.phi) ? Holds::StrikesBack : s.per_s > blows_off_per_s(b, s.phi) ? Holds::BlowsOff : Holds::Port;
}

double methane_j_mol(const chem::SpeciesTable &t) {
	return -(t.species(chem::builtin::carbon_dioxide).hf + 2.0 * t.species(chem::builtin::steam).hf - t.species(chem::builtin::methane).hf - 2.0 * t.species(chem::builtin::oxygen).hf);
}

chem::SpeciesId fuel_gas(const chem::SpeciesTable &t, const std::string &fuel) {
	const chem::SpeciesId named = t.find(fuel);
	if (named.index >= 0 && t.species(named).phase == chem::Phase::Gas) {
		return named;
	}
	const chem::SpeciesId vapour = t.find(fuel + "_vapour");
	return vapour.index >= 0 && t.species(vapour).phase == chem::Phase::Gas ? vapour : chem::SpeciesId{};
}

double burnt_j_mol(const chem::SpeciesTable &t, const chem::SpeciesId &fuel) {
	if (fuel == chem::builtin::methane) {
		return methane_j_mol(t); // (to its last bit)
	}
	const auto count = [&](const char *symbol) {
		for (int e = 0; e < t.element_count(); ++e) {
			if (t.element(e).symbol == symbol) {
				return static_cast<double>(t.species(fuel).atoms[static_cast<size_t>(e)]);
			}
		}
		return 0.0;
	};
	const double c = count("C"), h = count("H"), o = count("O"), o2 = c + 0.25 * h - 0.5 * o;
	return -(c * t.species(chem::builtin::carbon_dioxide).hf + 0.5 * h * t.species(chem::builtin::steam).hf - t.species(fuel).hf - o2 * t.species(chem::builtin::oxygen).hf);
}

Flame burnt(const Gas &gas, double j_mol, double radiant, double air_k, double bore_m, double gap_m) {
	return burnt(bunsen(), gas, j_mol, radiant, air_k, gap_m, bore_m);
}

Flame burnt(const Bunsen &b, const Gas &gas, double j_mol, double radiant, double air_k, double gap_m) {
	return burnt(b, gas, j_mol, radiant, air_k, gap_m, b.bore);
}

namespace {
// a burnt gas, whatever burner's: what it releases, carries and radiates; how hot, fast and broad it meets what is over it
Flame burnt_gas(const Gas &gas, double j_mol, double radiant, double air_k, double bore_m, double gap_m, double adiabatic_k, double air_per_mol) {
	Flame f;
	if (!(gas.mol_s > 0.0) || !(air_k > 0.0) || !(bore_m > 0.0)) {
		return f;
	}
	f.released_w = gas.mol_s * j_mol;
	f.radiant = radiant;
	f.carries_w_k = f.released_w / (adiabatic_k - chem::T0);
	f.kelvin = air_k + (1.0 - radiant) * f.released_w / f.carries_w_k;
	const double cold = gas.mol_s * (1.0 + gas.air * air_per_mol) * GAS_R * air_k / ATM / (0.25 * PI_ * bore_m * bore_m);
	f.speed = std::sqrt(cold * cold + 2.0 * chem::STANDARD_GRAVITY * gap_m * (f.kelvin - air_k) / air_k);
	const double m3_s = gas.mol_s * (1.0 + air_per_mol) * GAS_R * f.kelvin / ATM; // (as many mol burnt as came)
	f.across = std::sqrt(4.0 * m3_s / (PI_ * f.speed));
	return f;
}
} // namespace

Flame burnt(const Bunsen &b, const Gas &gas, double j_mol, double radiant, double air_k, double gap_m, double bore_m) {
	return burnt_gas(gas, j_mol, radiant, air_k, bore_m, gap_m, b.adiabatic_k, b.air_per_mol);
}

Flame burnt(const Spirit &s, double mol_s, double j_mol, double radiant, double air_k) {
	return burnt_gas({ mol_s, 0.0 }, j_mol, radiant, air_k, 2.0 * s.wick_radius, s.gap, s.adiabatic_k, s.air_per_mol);
}

double stagnation_w_m2_k(const Flame &f, double wall_k) {
	if (!(f.kelvin > wall_k) || !(f.across > 0.0) || !(wall_k > 0.0)) {
		return 0.0;
	}
	constexpr double AIR_KG_MOL = 0.028964;
	const double film = 0.5 * (f.kelvin + wall_k);
	const walls::Air a = walls::air_at(film);
	const double rho = ATM * AIR_KG_MOL / (GAS_R * film), mu = rho * a.nu, cp = a.k / (rho * a.alpha);
	return bunsen().over_laminar * spirit().sibulkin * std::sqrt(f.speed / f.across * rho * mu) * chem::portable::pow(a.pr, -0.6) * cp;
}

namespace {
// a wall's rings added as they are met, from the middle of its base out and up: the area each is worth
struct Reach {
	double across, fall, s = 0.0, m2 = 0.0;
	void ring(double r0, double r1, double rise) { // m: its inner radius, its outer, how much higher it ends
		const double ds = std::sqrt((r1 - r0) * (r1 - r0) + rise * rise);
		m2 += PI_ * (r0 + r1) * ds * chem::portable::pow(1.0 + (s + 0.5 * ds) / across, -fall);
		s += ds;
	}
};
constexpr int RINGS = 16;
} // namespace

double reached_m2(const Flame &f, const glass::Vessel &g) {
	if (!(f.across > 0.0)) {
		return 0.0;
	}
	Reach reach{ f.across, bunsen().fall };
	const double foot = g.radius_outside(0.0) * 1e-2, rise = g.height * 1e-2 / (2 * RINGS);
	for (int k = 0; k < RINGS; ++k) {
		reach.ring(foot * k / RINGS, foot * (k + 1) / RINGS, 0.0);
	}
	double r = foot;
	for (int k = 1; k <= 2 * RINGS; ++k) {
		const double next = g.radius_outside(std::min(g.height, g.height * k / (2 * RINGS))) * 1e-2;
		reach.ring(r, next, rise);
		r = next;
	}
	return reach.m2;
}

double reached_m2(const Flame &f, double radius_m, double height_m) {
	if (!(f.across > 0.0)) {
		return 0.0;
	}
	Reach reach{ f.across, bunsen().fall };
	for (int k = 0; k < RINGS; ++k) {
		reach.ring(radius_m * k / RINGS, radius_m * (k + 1) / RINGS, 0.0);
	}
	for (int k = 0; k < 2 * RINGS; ++k) {
		reach.ring(radius_m, radius_m, height_m / (2 * RINGS));
	}
	return reach.m2;
}

double taken_share(const Flame &f, double reached, double wall_k) {
	return f.carries_w_k > 0.0 ? 1.0 - chem::portable::exp(-stagnation_w_m2_k(f, wall_k) * reached / f.carries_w_k) : 0.0;
}

double soot_drift_m_s(double kelvin, double k_per_m) { return bunsen().soot_drift * walls::air_at(kelvin).nu * k_per_m / kelvin; }

double soot_burnt_kg_m2_s(double kelvin, double oxygen_pa) {
	const std::array<double, 3> &b = bunsen().soot_burns;
	return kelvin > 0.0 ? b[0] * std::max(oxygen_pa, 0.0) / std::sqrt(kelvin) * chem::portable::exp(-b[1] / (GAS_R * kelvin)) : 0.0;
}

double soot_burnt_per_s(double kelvin, double oxygen_pa) { return soot_burnt_kg_m2_s(kelvin, oxygen_pa) * bunsen().soot_burns[2]; }

std::vector<double> soot_laid(const Flame &f, const glass::Vessel &g, const std::vector<double> &heights, double wall_k, const std::function<double(double)> &soot_share) {
	std::vector<double> laid(heights.size() + 1, 0.0);
	if (!(f.across > 0.0) || !(f.carries_w_k > 0.0) || !(f.kelvin > wall_k) || !(wall_k > 0.0)) {
		return laid;
	}
	const double film = 0.5 * (f.kelvin + wall_k), coefficient = stagnation_w_m2_k(f, wall_k);
	const walls::Air a = walls::air_at(film);
	const double rho = ATM * 0.028964 / (GAS_R * film);
	const double foot = g.radius_outside(0.0) * 1e-2, rise = g.height * 1e-2 / (2 * RINGS);
	Reach reach{ f.across, bunsen().fall };
	double taken = 0.0, r = foot;
	const auto piece = [&](double r0, double r1, double up, double low) { // (`low`: where a side's piece begins, m over the base)
		const double from = reach.s;
		reach.ring(r0, r1, up);
		const double now = 1.0 - chem::portable::exp(-coefficient * reach.m2 / f.carries_w_k);
		const double heat = (now - taken) * f.carries_w_k * (f.kelvin - wall_k); // W, into this piece
		// what is left of its soot: of the burnt gas's, the same law over the heat it gave on the way
		const double left = chem::portable::exp(-bunsen().soot_drift * a.pr * 0.5 * (now + taken) * (f.kelvin - wall_k) / film);
		taken = now;
		const double soot = rho * soot_drift_m_s(film, heat / a.k) * std::max(soot_share(0.5 * (from + reach.s)), 0.0) * left;
		if (!(up > 0.0) || heights.empty()) {
			laid[0] += soot;
			return;
		}
		// each ring's of it by how much of its height is the ring's, the last ring's all that is over it
		double at = low;
		for (size_t ring = 0; ring < heights.size() && at < low + up; ++ring) {
			const double to = ring + 1 < heights.size() ? std::min(heights[ring], low + up) : low + up;
			if (to > at) {
				laid[ring + 1] += soot * (to - at) / up;
				at = to;
			}
		}
	};
	for (int k = 0; k < RINGS; ++k) {
		piece(foot * k / RINGS, foot * (k + 1) / RINGS, 0.0, 0.0);
	}
	for (int k = 1; k <= 2 * RINGS; ++k) {
		const double next = g.radius_outside(std::min(g.height, g.height * k / (2 * RINGS))) * 1e-2;
		piece(r, next, rise, (k - 1) * rise);
		r = next;
	}
	return laid;
}

double left_by_barrel(const Flame &f, double barrel_k) {
	const Bunsen &b = bunsen();
	return f.carries_w_k > 0.0 && f.kelvin > barrel_k && barrel_k > 0.0 ? chem::portable::exp(-b.nusselt * PI_ * walls::air_at(0.5 * (f.kelvin + barrel_k)).k * b.barrel / f.carries_w_k) : 1.0;
}

} // namespace lab::flame
