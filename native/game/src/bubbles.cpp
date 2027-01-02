// Boiling's bubbles (GAME_SPEC §11, Stage 45): lab/bubbles.hpp.
#include "lab/bubbles.hpp"
#include "chem/math.hpp"

#include "lab/boiling_data.hpp"
#include "lab/tables.hpp"
#include "lab/walls.hpp"

#include "chem/builtin_ids.hpp"
#include "chem/conduit.hpp"
#include "chem/optics.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <vector>

namespace lab::bubbles {

namespace {

constexpr double G = chem::STANDARD_GRAVITY; // m/s^2 (Stage 420: one constant)
constexpr double PI = 3.14159265358979323846;
constexpr double KELVIN = 273.15;

struct Data {
	double c0 = 0.0, bubbly = 0.0, slug = 0.0; // (Stage 768) the drift flux's
	double foam_s = 0.0, foam_gas = 0.0; // (Stage 881) a soap's foam's lifetime and gas share
	double held_k = 0.0, air_sites = 0.0, diffusivity = 0.0; // (Stage 802) bumping's
	std::map<std::string, Surface, std::less<>> surfaces;
	double film = 0.0, latent_a = 0.0, latent_b = 0.0, radiant = 0.0; // (Stage 1856) film boiling's
	std::vector<std::array<double, 6>> steam; // K, kg/m^3, J/(kg K), 1e-6 kg/(m s), W/(m K), Pr
};

const Data &data() {
	static const Data d = [] {
		Data out;
		const nlohmann::json j = nlohmann::json::parse(BOILING_JSON);
		const nlohmann::json &drift = j.at("drift_flux");
		out.c0 = drift.at("c0").get<double>();
		out.bubbly = drift.at("bubbly").get<double>();
		out.slug = drift.at("slug").get<double>();
		const nlohmann::json &foam = j.at("foam");
		out.foam_s = foam.at("half_life_s").get<double>() / 0.69314718055994530942; // ln 2
		out.foam_gas = foam.at("gas_share").get<double>();
		const nlohmann::json &bump = j.at("bumping");
		out.held_k = bump.at("held_k").get<double>();
		out.air_sites = bump.at("air_sites").get<double>();
		out.diffusivity = bump.at("diffusivity_m2_s").get<double>();
		const nlohmann::json &film = j.at("film");
		out.film = film.at("constant").get<double>();
		out.latent_a = film.at("latent_a").get<double>();
		out.latent_b = film.at("latent_b").get<double>();
		out.radiant = film.at("radiant").get<double>();
		out.steam = film.at("steam").get<std::vector<std::array<double, 6>>>();
		for (const auto &[name, v] : j.at("surfaces").items()) {
			out.surfaces[name] = Surface{ v.at("cavity_um").get<double>() * 1e-6, v.at("contact_deg").get<double>(), v.at("csf").get<double>(), v.at("s").get<double>() };
		}
		return out;
	}();
	return d;
}

// (Stage 148) water's and steam's rows of the table the caller reads by: the lab's (Floor::table, or the one a
// function is given), found once by each public function (lab/tables.hpp: table_of)
const chem::SpeciesDef &liquid_water(const chem::SpeciesTable &t) {
	return t.species(chem::builtin::water);
}
const chem::SpeciesDef &steam(const chem::SpeciesTable &t) {
	return t.species(chem::builtin::steam);
}
double molar_mass(const chem::SpeciesTable &t) { // kg/mol
	return static_cast<double>(t.molar_mass_ug(chem::builtin::water)) * 1e-9;
}

// the latent heat the table gives water at a temperature, J/kg
double latent(const chem::SpeciesTable &t, double kelvin) {
	return ((steam(t).hf - liquid_water(t).hf) + (steam(t).cp - liquid_water(t).cp) * (kelvin - chem::T0)) / molar_mass(t);
}

// a temperature where f rises through zero, between lo and hi
template <typename F>
double root(F f, double lo, double hi) {
	for (int i = 0; i < 60; ++i) { // a 400 K range to 4e-16 of it
		const double middle = 0.5 * (lo + hi);
		(f(middle) < 0.0 ? lo : hi) = middle;
	}
	return 0.5 * (lo + hi);
}

} // namespace

Water water_at(double celsius, const chem::SpeciesTable *table) {
	// the core's own (data/solutions.json's solvent: by the IAPWS releases; Stage 47)
	const chem::SolventPoint p = chem::solvent_at(table_of(table), celsius + KELVIN);
	return Water{ p.rho, p.cp, p.k, p.alpha, p.nu, p.pr, p.beta };
}

// bubbles as the optics has them (data/optics/media.json: scatterers)
const chem::optics::Scatterer &medium() {
	static const chem::optics::Scatterer *const s = chem::optics::scatterer("bubbles");
	return *s;
}

double asymmetry() {
	return medium().asymmetry;
}

double efficiency() {
	return medium().efficiency;
}

// (Stage 1452) water's against its vapour: the core's, data/flow.json's IAPWS release, its one home (it stood in
// data/boiling.json too, the same formula and numbers in mN/m)
double surface_tension(double kelvin) {
	return chem::surface_tension(kelvin);
}

const Surface &surface(std::string_view name) {
	const auto &s = data().surfaces;
	const auto found = s.find(name);
	return found != s.end() ? found->second : s.at("glass");
}

double convection(double floor_m2, double perimeter_m, double floor_c, double bulk_c, const chem::SpeciesTable *table) {
	const double dt = floor_c - bulk_c;
	if (!(dt > 0.0) || !(floor_m2 > 0.0) || !(perimeter_m > 0.0)) {
		return 0.0;
	}
	const Water w = water_at(0.5 * (floor_c + bulk_c), table);
	const double length = floor_m2 / perimeter_m;
	const double ra = G * w.beta * dt * length * length * length / (w.nu * w.alpha);
	return walls::unstable_plate(ra, w.pr) * w.k / length; // (eqs. 8.37a-b, 8.35: Stage 73, the correction at every Nu)
}

double rohsenow(double superheat, const Water &liquid, double sigma, double h_fg, double rho_v, const Surface &surface) {
	if (!(superheat > 0.0)) {
		return 0.0;
	}
	// c_p dT / (h_fg Pr^s) = C_sf [q / (mu h_fg) sqrt(sigma / g drho)]^0.33
	const double mu = liquid.nu * liquid.rho;
	const double left = liquid.cp * superheat / (h_fg * chem::portable::pow(liquid.pr, surface.s)) / surface.csf;
	return chem::portable::pow(left, 1.0 / 0.33) * mu * h_fg / std::sqrt(sigma / (G * (liquid.rho - rho_v)));
}

double film_boiling(double wall_k, double sat_k, double emittance, const chem::SpeciesTable *table) {
	if (!(wall_k > sat_k) || !(sat_k > 0.0)) {
		return 0.0;
	}
	const Data &d = data();
	const double over = wall_k - sat_k, mean = std::clamp(0.5 * (wall_k + sat_k), d.steam.front()[0], d.steam.back()[0]);
	size_t i = 1;
	while (i + 1 < d.steam.size() && d.steam[i][0] < mean) {
		++i;
	}
	const auto at = [&](size_t of) {
		const std::array<double, 6> &a = d.steam[i - 1], &b = d.steam[i];
		return a[of] + (b[of] - a[of]) * (mean - a[0]) / (b[0] - a[0]);
	};
	const double rho = at(1), mu = at(3) * 1e-6, k = at(4);
	const double excess = water_at(sat_k - KELVIN, table).rho - rho, h_fg = latent(table_of(table), sat_k);
	const double corrected = h_fg + (d.latent_a - d.latent_b / at(5)) * at(2) * over;
	// lambda_d1 / sqrt(3), lambda_d1 = 2 pi sqrt(3) sqrt(sigma / g drho)
	const double length = 2.0 * PI * std::sqrt(surface_tension(sat_k) / (G * excess));
	const double film = d.film * std::sqrt(std::sqrt(rho * excess * G * corrected * k * k * k / (mu * over * length)));
	return film + d.radiant * walls::radiation(emittance, wall_k, sat_k);
}

double departure(double contact_deg, double sigma, double drho) {
	return 0.0208 * contact_deg * std::sqrt(sigma / (G * drho));
}

double rise(double d, const Water &liquid, double sigma) {
	if (!(d > 0.0)) {
		return 0.0;
	}
	const double mu = liquid.nu * liquid.rho;
	// eq. 2, the potential flow's; eq. 6, with the viscous correction; eq. 8, Lehrer's wave analogy; eq. 1
	const double pot = liquid.rho * G * d * d / (36.0 * mu);
	const double viscous = pot * std::sqrt(1.0 + 0.73667 * std::sqrt(G * d) / pot);
	const double tension = std::sqrt(3.0 * sigma / (liquid.rho * d) + G * d / 2.0);
	return 1.0 / std::sqrt(1.0 / (viscous * viscous) + 1.0 / (tension * tension));
}

double condensing(double d, double u, const Water &liquid) {
	if (!(d > 0.0)) {
		return 0.0;
	}
	const double re = u * d / liquid.nu;
	return liquid.k / d * 0.185 * chem::portable::pow(re, 0.7) * std::sqrt(liquid.pr);
}

double saturation_pressure(double kelvin, const chem::SpeciesTable *table) {
	const chem::SpeciesTable &t = table_of(table);
	const double dh = (steam(t).hf - liquid_water(t).hf) + (steam(t).cp - liquid_water(t).cp) * (kelvin - chem::T0);
	const double ds = (steam(t).s0 - liquid_water(t).s0) + (steam(t).cp - liquid_water(t).cp) * chem::portable::log(kelvin / chem::T0);
	return chem::P_STANDARD * chem::portable::exp(-(dh - kelvin * ds) / (chem::GAS_CONSTANT * kelvin));
}

double boiling_point(double pressure_pa, double water_activity, const chem::SpeciesTable *table) {
	const chem::SpeciesTable *t = &table_of(table); // (found once: the root asks many times)
	const double a = water_activity > 0.0 ? water_activity : 1.0;
	return root([&](double k) { return a * saturation_pressure(k, t) - pressure_pa; }, 250.0, 650.0);
}

double Bubbles::extinction_at(double z_m) const {
	double out = gas_extinction;
	if (extinction_floor > 0.0 && end_m > 0.0 && z_m >= 0.0 && z_m < end_m) {
		out += extinction_floor * chem::portable::pow(1.0 - z_m / end_m, exponent);
	}
	return out;
}

double floor_flux(const Floor &f, double floor_c) {
	return floor_through(f, floor_c, 0.0).heat_w;
}

Through floor_through(const Floor &f, double middle_c, double resistance) {
	Through out;
	out.surface_c = middle_c;
	if (!(f.depth_m > 0.0) || !(f.floor_m2 > 0.0) || !(middle_c > f.bulk_c)) {
		return out;
	}
	const chem::SpeciesTable *table = &table_of(f.table); // (Stage 148: the floor's lab's)
	const Water bulk = water_at(f.bulk_c, table);
	const double floor_pa = f.level ? f.pressure_pa : f.pressure_pa + bulk.rho * G * f.depth_m; // (Stage 428: V5 off, no head)
	const double a_w = f.water_activity > 0.0 ? f.water_activity : 1.0;
	// what the floor's surface at a temperature passes: convection, and past the onset Rohsenow's boiling (the onset
	// found once: no surface warmer than the glass's middle, and under its boiling point there none boils)
	double onset_k = 1e300, floor_k = 0.0;
	const Surface &surf = surface(f.surface);
	if (a_w * saturation_pressure(middle_c + KELVIN, table) > floor_pa) {
		floor_k = boiling_point(floor_pa, f.water_activity, table);
		onset_k = f.nucleating ? floor_k : root([&](double t) { return a_w * saturation_pressure(t, table) - floor_pa - 2.0 * surface_tension(t) / surf.cavity; }, floor_k, floor_k + 150.0);
	}
	const double film_k = f.held_off ? boiling_point(floor_pa, f.water_activity, table) : 0.0;
	const auto flux = [&](double t_c) {
		if (f.held_off) { // (Stage 1856)
			return f.floor_m2 * film_boiling(t_c + KELVIN, film_k, f.emittance, table) * std::max(t_c + KELVIN - film_k, 0.0);
		}
		double q = convection(f.floor_m2, f.perimeter_m, t_c, f.bulk_c, table) * f.floor_m2 * (t_c - f.bulk_c);
		if (t_c + KELVIN > onset_k) {
			const double sat_c = floor_k - KELVIN, sigma = surface_tension(floor_k);
			const double h_fg = latent(*table, floor_k), rho_v = floor_pa * molar_mass(*table) / (chem::GAS_CONSTANT * floor_k);
			q += f.floor_m2 * rohsenow(t_c - sat_c, water_at(sat_c, table), sigma, h_fg, rho_v, surf);
		}
		return q;
	};
	if (!(resistance > 0.0)) {
		out.heat_w = flux(middle_c);
		return out;
	}
	// through half the glass in series: the surface where what crosses the glass is what the surface passes on (the
	// one between the bulk and the middle: the flux grows with the surface's temperature, what crosses falls), to a
	// bracket of 1e-9 K, as the bisection it replaced (Stage 72). By ITP (Oliveira and Takahashi 2020, ACM TOMS 47(1)
	// 5): regula falsi's point, truncated towards the middle and projected into a ball about it that shrinks as a
	// bisection's would, so it takes never more than one step past the bisection's count (where the root is the
	// onset, the flux's step where boiling starts) and a few where the flux is smooth; k1 0.2 / width, k2 2, n0 1.
	const auto excess = [&](double t_c) { return flux(t_c) - (middle_c - t_c) / resistance; }; // rises through 0
	constexpr double HALF_TOLERANCE = 0.5e-9;
	double lo = f.bulk_c, hi = middle_c;
	double e_lo = excess(lo), e_hi = excess(hi);
	double surface = 0.5 * (lo + hi);
	if (!(e_lo < 0.0)) {
		surface = lo;
	} else if (!(e_hi > 0.0)) {
		surface = hi;
	} else {
		int most = 0; // the bisection's count, and one
		for (double w = hi - lo; w > 2.0 * HALF_TOLERANCE && most < 2000; w *= 0.5) {
			++most;
		}
		++most;
		const double k1 = 0.2 / (hi - lo);
		for (int j = 0; hi - lo > 2.0 * HALF_TOLERANCE && j < most + 2; ++j) {
			const double width = hi - lo, middle = 0.5 * (lo + hi);
			const double falsi = (e_hi * lo - e_lo * hi) / (e_hi - e_lo);
			const double toward = middle >= falsi ? 1.0 : -1.0;
			const double delta = k1 * width * width;
			const double truncated = delta <= std::fabs(middle - falsi) ? falsi + toward * delta : middle;
			const double ball = std::ldexp(HALF_TOLERANCE, most - j) - 0.5 * width;
			double t = std::fabs(truncated - middle) <= ball ? truncated : middle - toward * ball;
			if (!(t > lo && t < hi)) {
				t = middle;
			}
			const double e = excess(t);
			if (e > 0.0) {
				hi = t;
				e_hi = e;
			} else if (e < 0.0) {
				lo = t;
				e_lo = e;
			} else {
				lo = hi = t; // exactly on it
			}
		}
		surface = 0.5 * (lo + hi);
	}
	out.surface_c = surface;
	out.heat_w = (middle_c - out.surface_c) / resistance;
	return out;
}

bool floor_nucleates(const Floor &f, double floor_c) {
	if (!(f.depth_m > 0.0)) {
		return false;
	}
	const chem::SpeciesTable *table = &table_of(f.table); // (Stage 148)
	const double floor_pa = f.level ? f.pressure_pa : f.pressure_pa + water_at(f.bulk_c, table).rho * G * f.depth_m; // (Stage 428: V5 off, no head)
	const double a_w = f.water_activity > 0.0 ? f.water_activity : 1.0;
	if (a_w * saturation_pressure(floor_c + KELVIN, table) <= floor_pa) {
		return false; // under its boiling point: its nuclei condense
	}
	if (f.nucleating) {
		return true;
	}
	const double floor_k = boiling_point(floor_pa, f.water_activity, table);
	const Surface &surf = surface(f.surface);
	return floor_c + KELVIN > root([&](double t) { return a_w * saturation_pressure(t, table) - floor_pa - 2.0 * surface_tension(t) / surf.cavity; }, floor_k, floor_k + 150.0);
}

double vapour_share(double j, double bore_m, double celsius, const chem::SpeciesTable *table) {
	if (!(j > 0.0)) {
		return 0.0;
	}
	return j / (data().c0 * j + drift(bore_m, celsius, table));
}

double slug_drift(double bore_m) {
	return bore_m > 0.0 ? data().slug * std::sqrt(G * bore_m) : 0.0;
}

double bump_held_k() {
	return data().held_k;
}

double bump_air_sites() {
	return data().air_sites;
}

double burst_s(double depth_m, double jakob) {
	// Plesset and Zwick's bubble in a superheated liquid, R = 2 sqrt(3/pi) Ja sqrt(alpha t), to half its column's depth
	return jakob > 0.0 ? depth_m * depth_m * PI / (48.0 * jakob * jakob * data().diffusivity) : 0.0;
}

double distribution() {
	return data().c0;
}

double foam_lifetime_s() {
	return data().foam_s;
}

double foam_gas_share() {
	return data().foam_gas;
}

double drift(double bore_m, double celsius, const chem::SpeciesTable *table) {
	const Data &d = data();
	const chem::SpeciesTable &t = table_of(table);
	const double kelvin = celsius + KELVIN;
	const Water liquid = water_at(celsius, &t);
	const double rho_v = 101325.0 * molar_mass(t) / (chem::GAS_CONSTANT * kelvin), sigma = surface_tension(kelvin);
	const double bubbly = d.bubbly * chem::portable::pow(G * sigma * (liquid.rho - rho_v) / (liquid.rho * liquid.rho), 0.25);
	const double slug = bore_m > 0.0 ? d.slug * std::sqrt(G * bore_m) : 0.0;
	return std::max(bubbly, slug);
}

double steam_per_joule(double celsius, const chem::SpeciesTable *table) {
	const chem::SpeciesTable &t = table_of(table);
	const double kelvin = celsius + KELVIN;
	return chem::GAS_CONSTANT * kelvin / (101325.0 * molar_mass(t) * latent(t, kelvin));
}

Bubbles boil(const Floor &f) {
	Bubbles b;
	b.floor_c = f.bulk_c;
	if (!(f.depth_m > 0.0) || !(f.floor_m2 > 0.0) || (!(f.heat_w > 0.0) && !(f.gas_m3_s > 0.0))) {
		return b; // (no heat through its floor and no gas: nothing to work out, every frame, for every vessel)
	}
	const chem::SpeciesTable *table = &table_of(f.table); // (Stage 148)
	const double bulk_k = f.bulk_c + KELVIN;
	const Water bulk = water_at(f.bulk_c, table);
	const double floor_pa = f.level ? f.pressure_pa : f.pressure_pa + bulk.rho * G * f.depth_m; // (Stage 428: V5 off, no head)
	const double top_k = boiling_point(f.pressure_pa, f.water_activity, table), floor_k = boiling_point(floor_pa, f.water_activity, table);
	b.saturation_top_c = top_k - KELVIN;
	b.saturation_floor_c = floor_k - KELVIN;
	const Surface &surf = surface(f.surface);
	const double a_w = f.water_activity > 0.0 ? f.water_activity : 1.0;
	// the onset: the superheat at which the floor's largest cavity holds a nucleus, 2 sigma / r = p_v - p
	const double onset_k = root([&](double t) { return a_w * saturation_pressure(t, table) - floor_pa - 2.0 * surface_tension(t) / surf.cavity; }, floor_k, floor_k + 150.0);
	b.onset_c = onset_k - KELVIN;
	// a reaction's gas leaves from the floor in bubbles of its own, rising to the surface (it does not condense)
	if (f.gas_m3_s > 0.0) {
		const double sigma = surface_tension(bulk_k), d = departure(surf.contact_deg, sigma, bulk.rho);
		const double u = rise(d, bulk, sigma), n = f.gas_m3_s / (PI * d * d * d / 6.0) / (u * f.floor_m2);
		b.gas_diameter_m = d;
		b.gas_rise = u;
		b.gas_number = n;
		b.gas_extinction = efficiency() * n * PI * d * d / 4.0;
		b.gas_holdup = std::min(n * PI * d * d * d / 6.0, 0.99);
	}
	if (!(f.heat_w > 0.0)) {
		return b;
	}
	const auto carried = [&](double t_c) { return convection(f.floor_m2, f.perimeter_m, t_c, f.bulk_c, table) * f.floor_m2 * (t_c - f.bulk_c); };
	// (Stage 53) a nucleating floor boils from its boiling point: past it the bubbles take their share
	const double floor_lo = f.bulk_c, onset = f.nucleating ? std::max(b.saturation_floor_c, f.bulk_c) : b.onset_c;
	if (f.heat_w <= carried(onset)) {
		// convection alone takes it: the floor stands where it carries the heat, and nothing boils
		b.floor_c = root([&](double t) { return carried(t) - f.heat_w; }, floor_lo, onset);
		return b;
	}
	// boiling: the floor's heat split between convection and the bubbles (Rohsenow's superheat over the floor's
	// boiling point, the liquid's properties there)
	const double sat_c = b.saturation_floor_c, sigma = surface_tension(floor_k);
	const Water at_sat = water_at(sat_c, table);
	const double h_fg = latent(*table, floor_k), rho_v = floor_pa * molar_mass(*table) / (chem::GAS_CONSTANT * floor_k);
	const auto boiled = [&](double t_c) { return f.floor_m2 * rohsenow(t_c - sat_c, at_sat, sigma, h_fg, rho_v, surf); };
	b.floor_c = root([&](double t) { return carried(t) + boiled(t) - f.heat_w; }, std::max(floor_lo, sat_c), onset + 200.0);
	b.boiling_w = std::min(boiled(b.floor_c), f.heat_w);
	const double d0 = departure(surf.contact_deg, sigma, at_sat.rho - rho_v);
	// (Stage 1192) a bubble leaves a pool at least as deep as it is wide: a shallower film of liquid boils off its
	// surface without departing bubbles (thin-film boiling). The user's beaker boiled dry, its salts at 540 C, said
	// 13,000 bubbles a second over micrograms of water
	// (Stage 1413, GAME_SPEC §18 SM1) not all at once: of each bubble, what its film holds, a sphere's share under a
	// height x of its diameter, x^2 (3 - 2x); the rest of its vapour leaves through the surface it breaks as it grows. The
	// user's nickel salt boiled down to a film of its bubble's width, and its bubbles were gone in a frame
	// (Stage 1192's dry salts: a film that makes under one bubble a second makes none)
	const double film = f.water_kg >= 0.0 ? std::clamp(f.water_kg / at_sat.rho / f.floor_m2 / d0, 0.0, 1.0) : 1.0;
	b.boiling_w *= film * film * (3.0 - 2.0 * film);
	const double vapour = b.boiling_w / h_fg / rho_v, per_second = vapour / (PI * d0 * d0 * d0 / 6.0);
	if (!(b.boiling_w > 0.0) || (film < 1.0 && per_second < 1.0)) {
		b.boiling_w = 0.0;
		return b;
	}
	b.boiling = true;
	b.diameter_m = d0;
	b.vapour_m3_s = vapour;
	b.per_second = per_second;
	// up the column: each bubble rises at its speed and, where the bulk is under its boiling point at that
	// height, gives it the latent heat of what condenses (Chen and Mayinger), shrinking
	// (Stage 1077) in a layered column each layer's own temperature: what is under its boiling point there
	const auto bulk_at = [&](double z_m) {
		for (const std::array<double, 3> &layer : f.layers) {
			if (z_m <= layer[0]) {
				return layer[1];
			}
		}
		return f.layers.empty() ? f.bulk_c : f.layers.back()[1];
	};
	// (Stage 1192) each layer's own boiling point, its solution's at the pressure at its height (linear in the head
	// between its foot and its top): the column's floor's and surface's saturation drawn straight through a salt's
	// layer put the fresher one over it half a kelvin under its boiling point, its bubbles condensing a centimetre
	// under the surface it boiled at (the user's hard line, 2026-12-24)
	std::vector<std::array<double, 3>> own; // each layer's top, its saturation at its foot and at its top, C
	for (size_t k = 0; k < f.layers.size(); ++k) {
		const double foot = k == 0 ? 0.0 : f.layers[k - 1][0], top = f.layers[k][0];
		const double a = f.layers[k][2] > 0.0 ? f.layers[k][2] : f.water_activity;
		const auto at = [&](double z_m) { return f.level ? f.pressure_pa : f.pressure_pa + bulk.rho * G * std::max(f.depth_m - z_m, 0.0); };
		own.push_back({ top, boiling_point(at(foot), a, table) - KELVIN, boiling_point(at(top), a, table) - KELVIN });
	}
	const auto saturation_at = [&](double z_m) {
		double foot = 0.0;
		for (const std::array<double, 3> &layer : own) {
			if (z_m <= layer[0] || &layer == &own.back()) {
				const double span = layer[0] - foot;
				return span > 0.0 ? layer[1] + (layer[2] - layer[1]) * std::clamp((z_m - foot) / span, 0.0, 1.0) : layer[2];
			}
			foot = layer[0];
		}
		return sat_c;
	};
	const double h = f.depth_m, sub_floor = sat_c - f.bulk_c, sub_top = b.saturation_top_c - f.bulk_c;
	double z = 0.0, d = d0, area = 0.0; // area: the extinction's integral up the column
	const auto extinction = [&](double dd, double u) { return efficiency() * (b.per_second / (u * f.floor_m2)) * PI * dd * dd / 4.0; };
	const double u0 = rise(d0, bulk, sigma);
	b.rise_floor = u0;
	b.number_floor = b.per_second / (u0 * f.floor_m2);
	b.extinction_floor = extinction(d0, u0);
	b.holdup_floor = std::min(b.per_second / (u0 * f.floor_m2) * PI * d0 * d0 * d0 / 6.0, 0.99);
	double previous = b.extinction_floor;
	for (int i = 0; i < 4000 && z < h; ++i) {
		const double u = rise(d, bulk, sigma);
		const double sub = f.layers.empty() ? sub_floor + (sub_top - sub_floor) * (z / h) : saturation_at(z) - bulk_at(z);
		double dz = h / 400.0;
		if (sub > 0.0) {
			const double shrink = 2.0 * condensing(d, u, bulk) * sub / (rho_v * h_fg); // m/s of diameter
			dz = std::min(dz, 0.02 * d0 * u / shrink);
			d -= shrink * dz / u;
		}
		z = std::min(z + dz, h);
		if (d <= 0.05 * d0) {
			area += 0.5 * previous * dz;
			b.end_m = z;
			break;
		}
		const double now = extinction(d, rise(d, bulk, sigma));
		area += 0.5 * (previous + now) * dz;
		previous = now;
		b.end_m = z;
	}
	b.surface = b.end_m >= h - 1e-12;
	// the profile as the shader reads it: (1 - z / end)^p with p keeping its integral up the column
	b.exponent = area > 0.0 ? std::clamp(b.extinction_floor * b.end_m / area - 1.0, 0.0, 20.0) : 0.0;
	return b;
}

std::string check_B1(const Floor &f, const Bubbles &b) {
	char text[240];
	if (!(b.end_m >= 0.0) || b.end_m > f.depth_m * (1.0 + 1e-9) || !(b.extinction_floor >= 0.0) || !(b.gas_extinction >= 0.0) || !(b.exponent >= 0.0)) {
		std::snprintf(text, sizeof text, "B1: the bubbles end at %g m in %g m of liquid, with extinctions %g and %g a metre", b.end_m, f.depth_m, b.extinction_floor, b.gas_extinction);
		return text;
	}
	if (!(b.holdup_floor >= 0.0 && b.holdup_floor < 1.0) || !(b.gas_holdup >= 0.0 && b.gas_holdup < 1.0)) {
		std::snprintf(text, sizeof text, "B1: a holdup outside [0, 1): %g, %g", b.holdup_floor, b.gas_holdup);
		return text;
	}
	if (b.boiling_w > std::max(f.heat_w, 0.0) * (1.0 + 1e-9) || (b.boiling && !(b.boiling_w > 0.0))) {
		std::snprintf(text, sizeof text, "B1: the bubbles take %g W of the %g W the floor took", b.boiling_w, f.heat_w);
		return text;
	}
	return "";
}

} // namespace lab::bubbles
