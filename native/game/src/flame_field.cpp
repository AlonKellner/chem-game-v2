// A flame's fields (GAME_SPEC §12.5, A flame's fields; Stage 313): the solver chem_flamegen runs at build time, and
// the ladders it made, read at a parameter.
#include "lab/flame_field.hpp"
#include "chem/math.hpp"
#include "chem/quantity.hpp"
#include "chem/optics.hpp"

#include "lab/flame_data.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>

namespace lab::flame_field {

namespace {

namespace pm = chem::portable;
constexpr double PI = 3.14159265358979323846;
constexpr double G = chem::STANDARD_GRAVITY; // (Stage 420: one constant)

struct Fuel {
	double diffusivity = 0.0, molar_mass = 0.0, oxygen_per_fuel = 0.0, air_mol_per_mol = 0.0, adiabatic_k = 0.0, soot_phi = 0.0, boils_k = 0.0;
	std::vector<double> speed_phi, speed_cm_s;
	double rich_limit = 0.0, cone_fade = 0.0;
};

struct Data {
	int cells = 4;
	double across = 5, least_high = 16, most_high = 48, corner = 0.01, coflow = 0.02, sponge = 0.2, settle = 0.3, average = 0.4;
	double air_k = 300, air_m = 28.97, air_o = 0.233, nu = 1.6e-5, exponent = 1.7, courant = 1.5;
	double sheet = 0.25;
	double soot_form = 40, soot_burn = 300, soot_from = 1350, soot_over = 300;
	Fuel methane, ethanol;
	double bore_mm = 10, gas_ml_min = 600, least = 0.2, primary_air = 0.85, cone_mm = 0.3;
	double puff_hz_sqrt_m = 1.5, cycle_near = 0.3; // (Stage 314) Cetegen and Ahmed's; (Stage 336) how near it a cycle puffs
	double wick_kg_s = 0.0, wick_radius = 0.0;
	double floor_across = 16, quench_m = 0.00095; // (Stage 320) a floored domain's width (bore radii); a cold wall's quench
};

const Data &data() {
	static const Data d = [] {
		Data o;
		const nlohmann::json j = nlohmann::json::parse(lab::flame::FLAME_JSON);
		const nlohmann::json &f = j.at("field");
		o.cells = f.at("cells").get<int>();
		o.across = f.at("across").get<double>();
		o.least_high = f.at("least_high").get<double>();
		o.most_high = f.at("most_high").get<double>();
		o.corner = f.at("corner").get<double>();
		o.coflow = f.at("coflow_m_s").get<double>();
		o.sponge = f.at("sponge").get<double>();
		o.settle = f.at("settle_s").get<double>();
		o.average = f.at("average_s").get<double>();
		o.puff_hz_sqrt_m = f.at("puff_hz_sqrt_m").get<double>();
		o.cycle_near = f.at("cycle_near").get<double>();
		o.floor_across = f.at("floor_across").get<double>();
		o.quench_m = 0.5 * f.at("quench_mm").get<double>() * 1e-3; // (one wall's layer: half the gap two walls quench)
		const nlohmann::json &a = f.at("air");
		o.air_k = a.at("kelvin").get<double>();
		o.air_m = a.at("molar_mass").get<double>();
		o.air_o = a.at("oxygen").get<double>();
		o.nu = a.at("nu_m2_s").get<double>();
		o.exponent = a.at("exponent").get<double>();
		o.courant = f.at("courant").get<double>();
		o.sheet = f.at("sheet").get<double>();
		const nlohmann::json &s = f.at("soot");
		o.soot_form = s.at("form").get<double>();
		o.soot_burn = s.at("burn").get<double>();
		o.soot_from = s.at("from_k").get<double>();
		o.soot_over = s.at("over_k").get<double>();
		const auto fuel = [](const nlohmann::json &x) {
			Fuel u;
			u.molar_mass = x.at("molar_mass").get<double>();
			u.diffusivity = x.at("diffusivity_m2_s").get<double>();
			u.oxygen_per_fuel = x.at("oxygen_per_fuel").get<double>();
			u.air_mol_per_mol = x.value("air_mol_per_mol", 0.0);
			u.adiabatic_k = x.at("adiabatic_k").get<double>();
			u.soot_phi = x.at("soot_phi").get<double>();
			u.boils_k = x.value("boils_k", 0.0);
			if (x.contains("flame_speed")) {
				u.speed_phi = x.at("flame_speed").at("phi").get<std::vector<double>>();
				u.speed_cm_s = x.at("flame_speed").at("cm_s").get<std::vector<double>>();
				u.rich_limit = x.at("rich_limit_phi").get<double>();
				u.cone_fade = x.at("cone_fade").get<double>();
			}
			return u;
		};
		o.methane = fuel(f.at("fuels").at("methane"));
		o.ethanol = fuel(f.at("fuels").at("ethanol"));
		const nlohmann::json &b = f.at("bunsen");
		o.bore_mm = b.at("bore_mm").get<double>();
		o.gas_ml_min = b.at("gas_ml_min").get<double>();
		o.least = b.at("least").get<double>();
		o.primary_air = b.at("primary_air").get<double>();
		o.cone_mm = b.at("cone_mm").get<double>();
		// the spirit burner's wick (Stage 124: flame::wick_kg_s, Spalding's 4 pi r (k/cp) ln(1 + B); test_flame_field.cpp
		// holds the two the same)
		const nlohmann::json &w = j.at("spirit");
		o.wick_radius = w.at("wick_radius_mm").get<double>() * 1e-3;
		o.wick_kg_s = 4.0 * PI * o.wick_radius * w.at("film_k_over_cp_kg_m_s").get<double>() * pm::log(1.0 + w.at("b_number").get<double>());
		return o;
	}();
	return d;
}

double smooth(double x) {
	x = std::clamp(x, 0.0, 1.0);
	return x * x * (3.0 - 2.0 * x);
}

} // namespace

double quench_share(double from_wall_m) { return smooth(from_wall_m / data().quench_m); }

namespace {

// ---- the solver: an axisymmetric buoyant jet at low Mach number (GAME_SPEC §12.5)
// u the radial speed at the radial faces, w the axial at the axial faces, the mixture fraction Z, the soot Y and the
// pressure at the centres; r across from the axis, z up from the burner. Each step: Z and Y carried by MacCormack's
// semi-Lagrangian step (limited), Z diffused, soot formed and burnt; the density from Z, and the expansion that its
// diffusion made (the flow's divergence); the speeds carried the same way, viscous, buoyant; then Dodd and Ferrante's
// projection: a Poisson equation of a constant coefficient, solved directly (a cosine transform of the fourth kind up
// the domain, open at its top; a tridiagonal solve across it, open at its side).
class Solver {
public:
	explicit Solver(const Stream &s, double floor_m = 0.0) : st(s), d(data()), floored(floor_m > 0.0) {
		zst = st.stoichiometric_z();
		R0 = st.bore_radius_m;
		h = R0 / d.cells;
		Nr = static_cast<int>((floored ? d.floor_across : d.across) * d.cells + 0.5);
		// twice Roper's height of the stream (its volume flow, the air it needs a volume of it)
		const double area = PI * R0 * R0, q = st.speed_m_s * area;
		const double air_need = std::max((1.0 / std::max(zst, 1e-6) - 1.0) * (d.air_m / st.molar_mass) * (st.kelvin / d.air_k), 1e-3);
		const double roper = 1330.0 * q * (d.air_k / st.kelvin) / pm::log(1.0 + 1.0 / air_need);
		Nz = static_cast<int>(std::clamp(2.0 * roper / R0, d.least_high, d.most_high) * d.cells + 0.5);
		if (floored) {
			Nz = std::max(static_cast<int>(floor_m / h + 0.5), 4); // (Stage 320) the wall across its top at the floor
		}
		Z.assign(static_cast<size_t>(Nr * Nz), 0.0);
		Y = Z;
		p = Z;
		p_old = Z;
		rho.assign(Z.size(), 1.0);
		u.assign(static_cast<size_t>((Nr + 1) * Nz), 0.0);
		w.assign(static_cast<size_t>(Nr * (Nz + 1)), 0.0);
		rc.resize(static_cast<size_t>(Nr));
		rf.resize(static_cast<size_t>(Nr + 1));
		for (int i = 0; i < Nr; ++i) {
			rc[static_cast<size_t>(i)] = (i + 0.5) * h;
		}
		for (int i = 0; i <= Nr; ++i) {
			rf[static_cast<size_t>(i)] = i * h;
		}
		// up the domain: open at its top, a cosine transform of the fourth kind (nought past the top); (Stage 320) closed by
		// a floor, of the second (no flux through it)
		cosines.resize(static_cast<size_t>(Nz * Nz));
		lambda.resize(static_cast<size_t>(Nz));
		for (int k = 0; k < Nz; ++k) {
			const double wave = floored ? static_cast<double>(k) : k + 0.5;
			for (int j = 0; j < Nz; ++j) {
				cosines[static_cast<size_t>(k * Nz + j)] = std::sqrt((floored && k == 0 ? 1.0 : 2.0) / Nz) * pm::cos(PI * wave * (j + 0.5) / Nz);
			}
			lambda[static_cast<size_t>(k)] = -(2.0 - 2.0 * pm::cos(PI * wave / Nz)) / (h * h);
		}
		for (int i = 0; i < Nr; ++i) {
			for (int j = 0; j <= Nz; ++j) {
				W(i, j) = inlet_w(rc[static_cast<size_t>(i)]);
			}
		}
	}

	const Stream st;
	const Data &d;
	const bool floored; // (Stage 320) a wall across its top
	double zst = 0.0, R0 = 0.0, h = 0.0;
	int Nr = 0, Nz = 0;
	std::vector<double> Z, Y, p, p_old, rho, u, w, rc, rf, cosines, lambda;

	double &U(int i, int j) { return u[static_cast<size_t>(i * Nz + j)]; }
	double &W(int i, int j) { return w[static_cast<size_t>(i * (Nz + 1) + j)]; }
	double c(const std::vector<double> &f, int i, int j) const { return f[static_cast<size_t>(i * Nz + j)]; }

	double inlet_w(double r) const {
		if (r < R0) {
			return 2.0 * st.speed_m_s * (1.0 - (r / R0) * (r / R0));
		}
		return r < R0 + h ? 0.0 : d.coflow; // the bore's rim, then the air drawn up past it
	}
	double inlet_z(double r) const { return r < R0 ? 1.0 : 0.0; }
	// Burke and Schumann's temperature: linear in Z from the air to the stoichiometric and on to the stream, the corner
	// smoothed (a hyperbola)
	double temperature(double z) const {
		const double lo = d.air_k + (st.adiabatic_k - d.air_k) * z / zst;
		const double hi = st.adiabatic_k - (st.adiabatic_k - st.kelvin) * (z - zst) / (1.0 - zst);
		const double s = d.corner * (st.adiabatic_k - d.air_k), dd = lo - hi;
		return 0.5 * (lo + hi) - 0.5 * std::sqrt(dd * dd + s * s);
	}
	// over the room's air's
	double density(double z) const {
		const double m = 1.0 / (z / st.molar_mass + (1.0 - z) / d.air_m);
		return (d.air_k / temperature(z)) * (m / d.air_m);
	}
	double grows(double k) const { return pm::pow(k / d.air_k, d.exponent); }

	double scalar(const std::vector<double> &f, double r, double z, double below) const {
		if (z < 0.0) {
			return below;
		}
		r = std::abs(r);
		const double fx0 = r / h - 0.5;
		if (fx0 > Nr - 1) {
			return 0.0;
		}
		const double x = std::clamp(fx0, 0.0, static_cast<double>(Nr - 1)), y = std::clamp(z / h - 0.5, 0.0, static_cast<double>(Nz - 1));
		const int i = std::min(static_cast<int>(x), Nr - 2), j = std::min(static_cast<int>(y), Nz - 2);
		const double fx = x - i, fy = y - j;
		return (1 - fx) * ((1 - fy) * c(f, i, j) + fy * c(f, i, j + 1)) + fx * ((1 - fy) * c(f, i + 1, j) + fy * c(f, i + 1, j + 1));
	}
	double radial(const std::vector<double> &uu, double r, double z) const {
		const double sign = r < 0.0 ? -1.0 : 1.0;
		r = std::abs(r);
		const double x = std::min(r / h, static_cast<double>(Nr)), y = std::clamp(z / h - 0.5, 0.0, static_cast<double>(Nz - 1));
		const int i = std::min(static_cast<int>(x), Nr - 1), j = std::min(static_cast<int>(y), Nz - 2);
		const double fx = x - i, fy = y - j;
		const auto at = [&](int a, int b) { return uu[static_cast<size_t>(a * Nz + b)]; };
		return sign * ((1 - fx) * ((1 - fy) * at(i, j) + fy * at(i, j + 1)) + fx * ((1 - fy) * at(i + 1, j) + fy * at(i + 1, j + 1)));
	}
	double axial(const std::vector<double> &ww, double r, double z) const {
		r = std::abs(r);
		if (z < 0.0) {
			return inlet_w(r);
		}
		const double x = std::clamp(r / h - 0.5, 0.0, static_cast<double>(Nr - 1)), y = std::min(z / h, static_cast<double>(Nz));
		const int i = std::min(static_cast<int>(x), Nr - 2), j = std::min(static_cast<int>(y), Nz - 1);
		const double fx = x - i, fy = y - j;
		const auto at = [&](int a, int b) { return ww[static_cast<size_t>(a * (Nz + 1) + b)]; };
		return (1 - fx) * ((1 - fy) * at(i, j) + fy * at(i, j + 1)) + fx * ((1 - fy) * at(i + 1, j) + fy * at(i + 1, j + 1));
	}
	// where the fluid at (r, z) was dt ago (the midpoint's speed)
	void back(double r, double z, double dt, double &r0, double &z0) const {
		const double a = radial(u, r, z), b = axial(w, r, z);
		const double rm = r - 0.5 * dt * a, zm = z - 0.5 * dt * b;
		r0 = r - dt * radial(u, rm, zm);
		z0 = z - dt * axial(w, rm, zm);
	}
	static double limited(double first, double old, double v) {
		const double lo = std::min(first, old) - std::abs(first - old), hi = std::max(first, old) + std::abs(first - old);
		return (v < lo || v > hi) ? first : v;
	}
	void carry(std::vector<double> &f, double dt, bool stream) const {
		std::vector<double> ahead(f.size()), out(f.size());
		for (int i = 0; i < Nr; ++i) {
			for (int j = 0; j < Nz; ++j) {
				double r0 = 0.0, z0 = 0.0;
				back(rc[static_cast<size_t>(i)], (j + 0.5) * h, dt, r0, z0);
				ahead[static_cast<size_t>(i * Nz + j)] = scalar(f, r0, z0, stream ? inlet_z(std::abs(r0)) : 0.0);
			}
		}
		for (int i = 0; i < Nr; ++i) {
			for (int j = 0; j < Nz; ++j) {
				double r0 = 0.0, z0 = 0.0;
				back(rc[static_cast<size_t>(i)], (j + 0.5) * h, -dt, r0, z0);
				const size_t k = static_cast<size_t>(i * Nz + j);
				const double again = scalar(ahead, r0, z0, stream ? inlet_z(std::abs(r0)) : 0.0);
				out[k] = limited(ahead[k], f[k], ahead[k] + 0.5 * (f[k] - again));
			}
		}
		f = std::move(out);
	}
	double diffusivity(double z) const { return st.diffusivity * grows(temperature(z)); }

	void step(double dt) {
		carry(Z, dt, true);
		for (double &v : Z) {
			v = std::clamp(v, 0.0, 1.0);
		}
		carry(Y, dt, false);
		std::vector<double> carried(Z.size());
		for (size_t k = 0; k < Z.size(); ++k) {
			carried[k] = density(Z[k]);
		}
		std::vector<double> next = Z;
		for (int i = 0; i < Nr; ++i) {
			for (int j = 0; j < Nz; ++j) {
				const double m = c(Z, i, j);
				const double e = i + 1 < Nr ? c(Z, i + 1, j) : 0.0, wv = i > 0 ? c(Z, i - 1, j) : m;
				const double n = j + 1 < Nz ? c(Z, i, j + 1) : m, s = j > 0 ? c(Z, i, j - 1) : 2.0 * inlet_z(rc[static_cast<size_t>(i)]) - m;
				const double lap = (rf[static_cast<size_t>(i + 1)] * (e - m) - rf[static_cast<size_t>(i)] * (m - wv)) / (rc[static_cast<size_t>(i)] * h * h) + (n - 2.0 * m + s) / (h * h);
				next[static_cast<size_t>(i * Nz + j)] = std::clamp(m + dt * diffusivity(m) * lap, 0.0, 1.0);
			}
		}
		Z = std::move(next);
		// soot: formed past its fuel's threshold where it is hot, burnt where the mixture is lean and hot
		for (size_t k = 0; k < Z.size(); ++k) {
			const double t = temperature(Z[k]), ph = st.phi(Z[k]);
			const double rich = std::clamp((ph - st.soot_phi) / (0.3 * st.soot_phi), 0.0, 1.0);
			const double hot = std::clamp((t - d.soot_from) / d.soot_over, 0.0, 1.0);
			const double lean = std::clamp((1.0 - ph) / 0.2, 0.0, 1.0);
			Y[k] = std::min((Y[k] + dt * d.soot_form * rich * hot) / (1.0 + dt * d.soot_burn * lean * hot), 1.0);
		}
		std::vector<double> expands(Z.size());
		for (size_t k = 0; k < Z.size(); ++k) {
			rho[k] = density(Z[k]);
			expands[k] = -(rho[k] - carried[k]) / (rho[k] * dt);
		}
		for (int i = 0; i < Nr; ++i) {
			for (int j = 0; j < Nz; ++j) {
				// (left off where the gas leaves: its open top; Stage 320: under a floor, its open side)
				expands[static_cast<size_t>(i * Nz + j)] *= floored ? std::clamp((Nr - 1 - i) / (d.sponge * Nr), 0.0, 1.0) : std::clamp((Nz - 1 - j) / (d.sponge * Nz), 0.0, 1.0);
			}
		}
		// the speeds carried
		std::vector<double> un(u.size(), 0.0), wn(w.size(), 0.0);
		{
			std::vector<double> ua(u.size(), 0.0), wa(w.size(), 0.0);
			for (int i = 1; i <= Nr; ++i) {
				for (int j = 0; j < Nz; ++j) {
					double r0 = 0.0, z0 = 0.0;
					back(rf[static_cast<size_t>(i)], (j + 0.5) * h, dt, r0, z0);
					ua[static_cast<size_t>(i * Nz + j)] = radial(u, r0, z0);
				}
			}
			for (int i = 0; i < Nr; ++i) {
				for (int j = 1; j <= Nz; ++j) {
					double r0 = 0.0, z0 = 0.0;
					back(rc[static_cast<size_t>(i)], j * h, dt, r0, z0);
					wa[static_cast<size_t>(i * (Nz + 1) + j)] = axial(w, r0, z0);
				}
				wa[static_cast<size_t>(i * (Nz + 1))] = inlet_w(rc[static_cast<size_t>(i)]);
			}
			for (int i = 1; i <= Nr; ++i) {
				for (int j = 0; j < Nz; ++j) {
					double r0 = 0.0, z0 = 0.0;
					back(rf[static_cast<size_t>(i)], (j + 0.5) * h, -dt, r0, z0);
					const size_t k = static_cast<size_t>(i * Nz + j);
					un[k] = limited(ua[k], u[k], ua[k] + 0.5 * (u[k] - radial(ua, r0, z0)));
				}
			}
			for (int i = 0; i < Nr; ++i) {
				for (int j = 1; j <= Nz; ++j) {
					double r0 = 0.0, z0 = 0.0;
					back(rc[static_cast<size_t>(i)], j * h, -dt, r0, z0);
					const size_t k = static_cast<size_t>(i * (Nz + 1) + j);
					wn[k] = limited(wa[k], w[k], wa[k] + 0.5 * (w[k] - axial(wa, r0, z0)));
				}
			}
		}
		for (int i = 0; i < Nr; ++i) {
			wn[static_cast<size_t>(i * (Nz + 1))] = inlet_w(rc[static_cast<size_t>(i)]);
		}
		for (int j = 0; j < Nz; ++j) {
			un[static_cast<size_t>(j)] = 0.0; // the axis
		}
		// viscous and buoyant
		const std::vector<double> us = un, ws = wn;
		const auto tk = [&](int i, int j) { return temperature(c(Z, i, j)); };
		for (int i = 1; i < Nr; ++i) {
			for (int j = 0; j < Nz; ++j) {
				const auto at = [&](int a, int b) { return us[static_cast<size_t>(a * Nz + b)]; };
				const double m = at(i, j), e = at(i + 1, j), wv = at(i - 1, j);
				const double n = j + 1 < Nz ? at(i, j + 1) : (floored ? -m : m), s = j > 0 ? at(i, j - 1) : -m; // (a floor: no slip)
				const double r = rf[static_cast<size_t>(i)];
				const double lap = (rc[static_cast<size_t>(i)] * (e - m) - rc[static_cast<size_t>(i - 1)] * (m - wv)) / (r * h * h) + (n - 2.0 * m + s) / (h * h) - m / (r * r);
				un[static_cast<size_t>(i * Nz + j)] = m + dt * d.nu * grows(0.5 * (tk(i, j) + tk(i - 1, j))) * lap;
			}
		}
		for (int j = 0; j < Nz; ++j) {
			un[static_cast<size_t>(Nr * Nz + j)] = un[static_cast<size_t>((Nr - 1) * Nz + j)]; // open at its side
		}
		for (int i = 0; i < Nr; ++i) {
			for (int j = 1; j < Nz; ++j) {
				const auto at = [&](int a, int b) { return ws[static_cast<size_t>(a * (Nz + 1) + b)]; };
				const double m = at(i, j);
				const double e = i + 1 < Nr ? at(i + 1, j) : m, wv = i > 0 ? at(i - 1, j) : m;
				const double lap = (rf[static_cast<size_t>(i + 1)] * (e - m) - rf[static_cast<size_t>(i)] * (m - wv)) / (rc[static_cast<size_t>(i)] * h * h) + (at(i, j + 1) - 2.0 * m + at(i, j - 1)) / (h * h);
				const double rho_f = 0.5 * (c(rho, i, j) + c(rho, i, j - 1));
				wn[static_cast<size_t>(i * (Nz + 1) + j)] = m + dt * (d.nu * grows(0.5 * (tk(i, j) + tk(i, j - 1))) * lap + G * (1.0 - rho_f) / rho_f);
			}
			// open at its top: nothing comes in; (Stage 320) a floor: nothing goes through
			wn[static_cast<size_t>(i * (Nz + 1) + Nz)] = floored ? 0.0 : std::max(wn[static_cast<size_t>(i * (Nz + 1) + Nz - 1)], 0.0);
		}
		project(un, wn, expands, dt);
		u = std::move(un);
		w = std::move(wn);
	}

	void project(std::vector<double> &un, std::vector<double> &wn, const std::vector<double> &expands, double dt) {
		const double rho0 = *std::min_element(rho.begin(), rho.end());
		std::vector<double> guess(p.size());
		for (size_t k = 0; k < p.size(); ++k) {
			guess[k] = 2.0 * p[k] - p_old[k];
		}
		// a pressure with its ghosts: nought at the open side's face and the top's; the floor's speeds are given
		const auto at = [&](const std::vector<double> &q, int i, int j) -> double {
			if (i >= Nr) {
				return -q[static_cast<size_t>((Nr - 1) * Nz + j)];
			}
			if (j >= Nz) {
				return floored ? q[static_cast<size_t>(i * Nz + Nz - 1)] : -q[static_cast<size_t>(i * Nz + Nz - 1)]; // (a floor: no flux)
			}
			return q[static_cast<size_t>(i * Nz + std::max(j, 0))];
		};
		const auto rho_at = [&](int a, int b) { return rho[static_cast<size_t>(std::min(a, Nr - 1) * Nz + std::clamp(b, 0, Nz - 1))]; };
		std::vector<double> rhs(p.size());
		for (int i = 0; i < Nr; ++i) {
			const double r_in = rf[static_cast<size_t>(i)], r_out = rf[static_cast<size_t>(i + 1)], r_c = rc[static_cast<size_t>(i)];
			for (int j = 0; j < Nz; ++j) {
				const double div = (r_out * un[static_cast<size_t>((i + 1) * Nz + j)] - r_in * un[static_cast<size_t>(i * Nz + j)]) / (r_c * h) +
								   (wn[static_cast<size_t>(i * (Nz + 1) + j + 1)] - wn[static_cast<size_t>(i * (Nz + 1) + j)]) / h;
				const double fe = r_out * (1.0 - rho0 / (0.5 * (rho_at(i, j) + rho_at(i + 1, j)))) * (at(guess, i + 1, j) - at(guess, i, j)) / h;
				const double fw = i > 0 ? r_in * (1.0 - rho0 / (0.5 * (rho_at(i, j) + rho_at(i - 1, j)))) * (at(guess, i, j) - at(guess, i - 1, j)) / h : 0.0;
				const double fn = (1.0 - rho0 / (0.5 * (rho_at(i, j) + rho_at(i, j + 1)))) * (at(guess, i, j + 1) - at(guess, i, j)) / h;
				const double fs = j > 0 ? (1.0 - rho0 / (0.5 * (rho_at(i, j) + rho_at(i, j - 1)))) * (at(guess, i, j) - at(guess, i, j - 1)) / h : 0.0;
				rhs[static_cast<size_t>(i * Nz + j)] = rho0 / dt * (div - expands[static_cast<size_t>(i * Nz + j)]) + (fe - fw) / (r_c * h) + (fn - fs) / h;
			}
		}
		p_old = p;
		p = poisson(rhs);
		for (int i = 1; i <= Nr; ++i) {
			for (int j = 0; j < Nz; ++j) {
				const double r = i < Nr ? 0.5 * (c(rho, i, j) + c(rho, i - 1, j)) : c(rho, i - 1, j);
				const double gp = (at(p, i, j) - at(p, i - 1, j)) / h, gg = (at(guess, i, j) - at(guess, i - 1, j)) / h;
				un[static_cast<size_t>(i * Nz + j)] -= dt * (gp / rho0 + (1.0 / r - 1.0 / rho0) * gg);
			}
		}
		for (int i = 0; i < Nr; ++i) {
			for (int j = 1; j <= (floored ? Nz - 1 : Nz); ++j) { // (a floor's face stays none)
				const double r = j < Nz ? 0.5 * (c(rho, i, j) + c(rho, i, j - 1)) : c(rho, i, j - 1);
				const double gp = (at(p, i, j) - at(p, i, j - 1)) / h, gg = (at(guess, i, j) - at(guess, i, j - 1)) / h;
				wn[static_cast<size_t>(i * (Nz + 1) + j)] -= dt * (gp / rho0 + (1.0 / r - 1.0 / rho0) * gg);
			}
		}
	}

	std::vector<double> poisson(const std::vector<double> &f) const {
		std::vector<double> modes(f.size()), x(f.size()), out(f.size(), 0.0);
		for (int i = 0; i < Nr; ++i) {
			for (int k = 0; k < Nz; ++k) {
				const double *cs = &cosines[static_cast<size_t>(k * Nz)];
				const double *ff = &f[static_cast<size_t>(i * Nz)];
				double s = 0.0;
				for (int j = 0; j < Nz; ++j) {
					s += cs[j] * ff[j];
				}
				modes[static_cast<size_t>(i * Nz + k)] = s;
			}
		}
		std::vector<double> a(static_cast<size_t>(Nr)), b(a.size()), cc(a.size()), dd(a.size());
		for (int k = 0; k < Nz; ++k) {
			for (int i = 0; i < Nr; ++i) {
				const size_t n = static_cast<size_t>(i);
				const double e = rf[n + 1] / (rc[n] * h * h), wv = rf[n] / (rc[n] * h * h);
				a[n] = wv;
				cc[n] = i + 1 < Nr ? e : 0.0;
				b[n] = -e - wv + lambda[static_cast<size_t>(k)] - (i + 1 < Nr ? 0.0 : e); // open: the ghost its negative
				dd[n] = modes[static_cast<size_t>(i * Nz + k)];
			}
			for (size_t n = 1; n < a.size(); ++n) {
				const double m = a[n] / b[n - 1];
				b[n] -= m * cc[n - 1];
				dd[n] -= m * dd[n - 1];
			}
			x[static_cast<size_t>((Nr - 1) * Nz + k)] = dd.back() / b.back();
			for (int i = Nr - 2; i >= 0; --i) {
				x[static_cast<size_t>(i * Nz + k)] = (dd[static_cast<size_t>(i)] - cc[static_cast<size_t>(i)] * x[static_cast<size_t>((i + 1) * Nz + k)]) / b[static_cast<size_t>(i)];
			}
		}
		for (int i = 0; i < Nr; ++i) {
			for (int k = 0; k < Nz; ++k) {
				const double v = x[static_cast<size_t>(i * Nz + k)];
				const double *cs = &cosines[static_cast<size_t>(k * Nz)];
				double *o = &out[static_cast<size_t>(i * Nz)];
				for (int j = 0; j < Nz; ++j) {
					o[j] += cs[j] * v;
				}
			}
		}
		return out;
	}

	double fastest() const {
		double m = 0.1;
		for (double v : u) {
			m = std::max(m, std::abs(v));
		}
		for (double v : w) {
			m = std::max(m, std::abs(v));
		}
		return m;
	}

	// what each channel emits at a cell, a volume's worth: the mantle by its sheet and its scalar dissipation, the
	// soot by its density, its share and Planck's ratio, the hot gas by how much lighter it is than the air
	void emits(std::vector<double> &mantle, std::vector<double> &soot, std::vector<double> &hot) const {
		for (int i = 0; i < Nr; ++i) {
			for (int j = 0; j < Nz; ++j) {
				const size_t k = static_cast<size_t>(i * Nz + j);
				const double z = Z[k];
				const double ln = pm::log(std::max(st.phi(z), 1e-9)) / d.sheet;
				const double zr = ((i + 1 < Nr ? c(Z, i + 1, j) : 0.0) - (i > 0 ? c(Z, i - 1, j) : z)) / (2.0 * h);
				const double zz = ((j + 1 < Nz ? c(Z, i, j + 1) : z) - (j > 0 ? c(Z, i, j - 1) : 2.0 * inlet_z(rc[static_cast<size_t>(i)]) - z)) / (2.0 * h);
				// (Stage 320) within a cold floor's quench layer no flame lives: its light faded to nothing at the wall
				const double lives = floored ? quench_share((Nz - (j + 0.5)) * h) : 1.0;
				mantle[k] = lives * pm::exp(-ln * ln) * 2.0 * diffusivity(z) * (zr * zr + zz * zz);
				const double t = temperature(z);
				soot[k] = lives * rho[k] * Y[k] * pm::exp(14387.77 / 0.6 / 2000.0 - 14387.77 / 0.6 / t);
				hot[k] = 1.0 - rho[k];
			}
		}
	}
};

// Abel's projection of a cell field: the column through each cell's x (m of path times the field)
std::vector<double> projected(const Solver &s, const std::vector<double> &f) {
	std::vector<double> col(f.size(), 0.0);
	const int fine = 4;
	for (int j = 0; j < s.Nz; ++j) {
		for (int ix = 0; ix < s.Nr; ++ix) {
			const double x = (ix + 0.5) * s.h;
			double sum = 0.0;
			for (int y = 0; y < 2 * fine * s.Nr; ++y) {
				const double yy = (y + 0.5) * s.h / fine, r = std::sqrt(x * x + yy * yy);
				const double fi = r / s.h - 0.5;
				if (fi > s.Nr - 1) {
					break;
				}
				const int i = std::max(0, static_cast<int>(std::floor(fi)));
				const double fx = std::clamp(fi - i, 0.0, 1.0);
				const double v = i + 1 < s.Nr ? (1.0 - fx) * s.c(f, i, j) + fx * s.c(f, i + 1, j) : s.c(f, i, j);
				sum += v * s.h / fine * 2.0;
			}
			col[static_cast<size_t>(ix * s.Nz + j)] = sum;
		}
	}
	return col;
}

} // namespace

double Stream::stoichiometric_z() const {
	const Data &d = data();
	return d.air_o / (oxygen_per_fuel * fuel - oxygen + d.air_o);
}

double Stream::phi(double z) const {
	return oxygen_per_fuel * z * fuel / std::max(z * oxygen + (1.0 - z) * data().air_o, 1e-12);
}

double flame_speed(double phi) {
	const Fuel &f = data().methane;
	if (f.speed_phi.size() != 3 || !(phi < f.rich_limit)) {
		return 0.0;
	}
	// ln S a parabola in phi through the three measured points
	const double x0 = f.speed_phi[0], x1 = f.speed_phi[1], x2 = f.speed_phi[2];
	const double y0 = pm::log(f.speed_cm_s[0]), y1 = pm::log(f.speed_cm_s[1]), y2 = pm::log(f.speed_cm_s[2]);
	const double l0 = (phi - x1) * (phi - x2) / ((x0 - x1) * (x0 - x2)), l1 = (phi - x0) * (phi - x2) / ((x1 - x0) * (x1 - x2)), l2 = (phi - x0) * (phi - x1) / ((x2 - x0) * (x2 - x1));
	return pm::exp(l0 * y0 + l1 * y1 + l2 * y2) * 0.01;
}

Stream bunsen(double valve) {
	const Data &d = data();
	const Fuel &f = d.methane;
	Stream s;
	s.bore_radius_m = 0.5 * d.bore_mm * 1e-3;
	const double area = PI * s.bore_radius_m * s.bore_radius_m;
	const double gas = d.gas_ml_min * 1e-6 / 60.0 * (d.least + (1.0 - d.least) * std::clamp(valve, 0.0, 1.0)); // m^3/s
	const double alpha = d.primary_air * std::clamp(valve, 0.0, 1.0); // its primary air, a share of the stoichiometric
	const double air_mol = alpha * f.air_mol_per_mol; // a mol of methane's
	const double mass = f.molar_mass + air_mol * d.air_m;
	s.fuel = f.molar_mass / mass;
	s.oxygen = air_mol * d.air_m * d.air_o / mass;
	s.molar_mass = mass / (1.0 + air_mol);
	s.oxygen_per_fuel = f.oxygen_per_fuel;
	s.adiabatic_k = f.adiabatic_k;
	s.soot_phi = f.soot_phi;
	s.diffusivity = f.diffusivity;
	s.kelvin = d.air_k;
	s.cold_speed_m_s = gas * (1.0 + air_mol) / area;
	s.speed_m_s = s.cold_speed_m_s;
	const double phi = alpha > 0.0 ? 1.0 / alpha : 1e9;
	if (phi < f.rich_limit) {
		// its inner cone burns it at once to the products Burke and Schumann's rich branch gives it (as pure methane's
		// mixture fraction its own fuel's share), which leave as hot as that, as fast as they expand
		const double z0 = d.air_o / (f.oxygen_per_fuel + d.air_o);
		s.kelvin = f.adiabatic_k - (f.adiabatic_k - d.air_k) * (s.fuel - z0) / (1.0 - z0);
		s.speed_m_s = s.cold_speed_m_s * s.kelvin / d.air_k;
		s.flame_speed_m_s = flame_speed(phi);
		s.cone_light = smooth((f.rich_limit - phi) / f.cone_fade);
	}
	return s;
}

Stream spirit(double share) {
	const Data &d = data();
	const Fuel &f = d.ethanol;
	Stream s;
	s.bore_radius_m = d.wick_radius;
	s.fuel = 1.0;
	s.oxygen = 0.0;
	s.molar_mass = f.molar_mass;
	s.oxygen_per_fuel = f.oxygen_per_fuel;
	s.adiabatic_k = f.adiabatic_k;
	s.soot_phi = f.soot_phi;
	s.diffusivity = f.diffusivity;
	s.kelvin = f.boils_k;
	const double vapour = 101325.0 * f.molar_mass * 1e-3 / (8.314462618 * f.boils_k); // kg/m^3
	s.speed_m_s = std::max(share, 0.0) * d.wick_kg_s / (vapour * PI * s.bore_radius_m * s.bore_radius_m);
	return s;
}

Rung solve(const Stream &s, double param, double floor_m) {
	const Data &d = data();
	Solver sv(s, floor_m);
	Rung out;
	out.param = param;
	std::vector<double> mantle(sv.Z.size(), 0.0), soot = mantle, hot = mantle, sum_m = mantle, sum_s = mantle, sum_h = mantle, axis_z(static_cast<size_t>(sv.Nz), 0.0);
	std::vector<double> times, signal;
	// (Stage 314) its frames: each channel's field averaged over each FRAME_S of the time it is averaged over
	constexpr double FRAME_S = 0.002;
	struct Frame {
		double t = 0.0; // its middle
		std::vector<float> m, s, h;
	};
	std::vector<Frame> frames;
	std::vector<double> bin_m(sv.Z.size(), 0.0), bin_s = bin_m, bin_h = bin_m;
	double bin_from = d.settle, bin_time = 0.0;
	double t = 0.0;
	int means = 0, steps = 0;
	while (t < d.settle + d.average) {
		const double dt = std::min(d.courant * sv.h / sv.fastest(), 2.0e-4);
		sv.step(dt);
		t += dt;
		++steps;
		if (t < d.settle) {
			continue;
		}
		sv.emits(mantle, soot, hot);
		double light = 0.0;
		for (size_t k = 0; k < mantle.size(); ++k) {
			sum_m[k] += mantle[k];
			sum_s[k] += soot[k];
			sum_h[k] += hot[k];
			bin_m[k] += mantle[k] * dt;
			bin_s[k] += soot[k] * dt;
			bin_h[k] += hot[k] * dt;
			light += (mantle[k] + soot[k]) * sv.rc[k / static_cast<size_t>(sv.Nz)];
		}
		bin_time += dt;
		if (t >= bin_from + FRAME_S) {
			Frame f;
			f.t = bin_from + 0.5 * bin_time;
			f.m.resize(bin_m.size());
			f.s.resize(bin_m.size());
			f.h.resize(bin_m.size());
			for (size_t k = 0; k < bin_m.size(); ++k) {
				f.m[k] = static_cast<float>(bin_m[k] / bin_time);
				f.s[k] = static_cast<float>(bin_s[k] / bin_time);
				f.h[k] = static_cast<float>(bin_h[k] / bin_time);
			}
			frames.push_back(std::move(f));
			std::fill(bin_m.begin(), bin_m.end(), 0.0);
			std::fill(bin_s.begin(), bin_s.end(), 0.0);
			std::fill(bin_h.begin(), bin_h.end(), 0.0);
			bin_from = t;
			bin_time = 0.0;
		}
		for (int j = 0; j < sv.Nz; ++j) {
			axis_z[static_cast<size_t>(j)] += sv.Z[static_cast<size_t>(j)];
		}
		++means;
		times.push_back(t);
		signal.push_back(light);
	}
	out.steps = steps;
	for (size_t k = 0; k < sum_m.size(); ++k) {
		sum_m[k] /= means;
		sum_s[k] /= means;
		sum_h[k] /= means;
	}
	// its flicker: the light's crossings of its mean, smoothed over 4 ms
	std::vector<double> cycle_ups;
	{
		std::vector<double> smoothed(signal.size());
		size_t lo = 0, hi = 0;
		double run = 0.0;
		for (size_t i = 0; i < signal.size(); ++i) {
			while (hi < signal.size() && times[hi] <= times[i] + 0.002) {
				run += signal[hi++];
			}
			while (times[lo] < times[i] - 0.002) {
				run -= signal[lo++];
			}
			smoothed[i] = run / static_cast<double>(hi - lo);
		}
		double mean = 0.0;
		for (double v : smoothed) {
			mean += v;
		}
		mean /= std::max<double>(1.0, static_cast<double>(smoothed.size()));
		double spread = 0.0;
		for (double v : smoothed) {
			spread = std::max(spread, std::abs(v - mean));
		}
		std::vector<double> ups;
		for (size_t i = 1; i < smoothed.size(); ++i) {
			if (smoothed[i - 1] < mean && smoothed[i] >= mean) {
				ups.push_back(times[i]);
			}
		}
		out.flicker_hz = ups.size() > 2 && spread > 0.02 * mean ? static_cast<double>(ups.size() - 1) / (ups.back() - ups.front()) : 0.0;
		cycle_ups = ups;
	}
	// (Stage 314) its cycle's harmonics: each frame's phase its share of the way from the rise before it to the next
	// (each cycle 0 to 1, however long), each harmonic the integral over its whole cycles of the field times its cosine
	// and sine, by each frame's share of its cycle, over the cycles; each corrected for the frame's own averaging
	// (sinc(pi n FRAME_S / its cycle))
	constexpr int MOST = 8; // (the study's: what the first n of these hold)
	std::vector<std::vector<double>> wave_m(2 * MOST), wave_s(2 * MOST), wave_h(2 * MOST);
	std::vector<double> frame_phase(frames.size(), -1.0), frame_weight(frames.size(), 0.0);
	if (out.flicker_hz > 0.0) {
		for (size_t f = 0; f < frames.size(); ++f) {
			const double ft = frames[f].t;
			const auto after = std::upper_bound(cycle_ups.begin(), cycle_ups.end(), ft);
			if (after == cycle_ups.begin() || after == cycle_ups.end()) {
				continue;
			}
			const double from = *(after - 1), to = *after;
			frame_phase[f] = (ft - from) / (to - from);
			frame_weight[f] = FRAME_S / (to - from);
		}
		const double cycles = static_cast<double>(cycle_ups.size() - 1);
		for (int n = 0; n < MOST; ++n) {
			for (int part = 0; part < 2; ++part) {
				std::vector<double> &wm = wave_m[static_cast<size_t>(2 * n + part)], &ws = wave_s[static_cast<size_t>(2 * n + part)], &wh = wave_h[static_cast<size_t>(2 * n + part)];
				wm.assign(sum_m.size(), 0.0);
				ws.assign(sum_m.size(), 0.0);
				wh.assign(sum_m.size(), 0.0);
				for (size_t f = 0; f < frames.size(); ++f) {
					if (frame_phase[f] < 0.0) {
						continue;
					}
					const double angle = 2.0 * PI * (n + 1) * frame_phase[f];
					const double w = 2.0 * frame_weight[f] / cycles / std::max(sinc_pi((n + 1) * frame_weight[f]), 0.5) * (part == 0 ? pm::cos(angle) : pm::sin(angle));
					for (size_t k = 0; k < wm.size(); ++k) {
						wm[k] += w * frames[f].m[k];
						ws[k] += w * frames[f].s[k];
						wh[k] += w * frames[f].h[k];
					}
				}
			}
		}
		// what the first n hold of its light's fluctuation (its mantle's and soot's, by the cells' rings) over its cycles
		double whole = 0.0;
		std::vector<double> left(MOST, 0.0);
		for (size_t f = 0; f < frames.size(); ++f) {
			if (frame_phase[f] < 0.0) {
				continue;
			}
			std::vector<double> c(static_cast<size_t>(MOST), 0.0), sn(static_cast<size_t>(MOST), 0.0);
			for (int n = 0; n < MOST; ++n) {
				c[static_cast<size_t>(n)] = pm::cos(2.0 * PI * (n + 1) * frame_phase[f]);
				sn[static_cast<size_t>(n)] = pm::sin(2.0 * PI * (n + 1) * frame_phase[f]);
			}
			for (size_t k = 0; k < sum_m.size(); ++k) {
				const double ring = sv.rc[k / static_cast<size_t>(sv.Nz)];
				double v = frames[f].m[k] + frames[f].s[k] - sum_m[k] - sum_s[k];
				whole += v * v * ring * frame_weight[f];
				for (int n = 0; n < MOST; ++n) {
					v -= c[static_cast<size_t>(n)] * (wave_m[static_cast<size_t>(2 * n)][k] + wave_s[static_cast<size_t>(2 * n)][k]) + sn[static_cast<size_t>(n)] * (wave_m[static_cast<size_t>(2 * n + 1)][k] + wave_s[static_cast<size_t>(2 * n + 1)][k]);
					left[static_cast<size_t>(n)] += v * v * ring * frame_weight[f];
				}
			}
		}
		for (int n = 0; n < MOST; ++n) {
			out.captured.push_back(whole > 0.0 ? 1.0 - left[static_cast<size_t>(n)] / whole : 1.0);
		}
	}
	// (Stage 336) a flame puffs where its fluctuation's frequency is near its bore's (Cetegen and Ahmed's, within
	// `cycle_near` of it): its cycle's harmonics are what of it repeats, however much of it that is (the rest, which
	// does not, is not drawn); a fluctuation far from it is the solver's noise, not a puff, and it is drawn standing still
	const double bore_hz = d.puff_hz_sqrt_m / std::sqrt(2.0 * s.bore_radius_m);
	const bool cycle = out.flicker_hz > 0.0 && out.captured.size() >= static_cast<size_t>(HARMONICS) && std::abs(out.flicker_hz - bore_hz) <= d.cycle_near * bore_hz;
	frames.clear();
	for (int j = 0; j < sv.Nz; ++j) {
		if (axis_z[static_cast<size_t>(j)] / means > sv.zst) {
			out.stoichiometric_m = (j + 1) * sv.h;
		}
	}
	const std::vector<double> pm_ = projected(sv, sum_m), ps = projected(sv, sum_s), ph = projected(sv, sum_h);
	std::vector<std::array<std::vector<double>, 3>> pw(static_cast<size_t>(WAVES)); // (Stage 314) each harmonic's columns
	for (int w = 0; w < WAVES && cycle; ++w) {
		pw[static_cast<size_t>(w)] = { projected(sv, wave_m[static_cast<size_t>(w)]), projected(sv, wave_s[static_cast<size_t>(w)]), projected(sv, wave_h[static_cast<size_t>(w)]) };
	}
	// the inner cone: where Poiseuille's profile's speed normal to the front is the flame's speed, from the rim in
	const int cone_n = 400;
	std::vector<double> front(static_cast<size_t>(cone_n + 1), 0.0); // its height at r = R0 (1 - k / n)
	const double R0 = s.bore_radius_m, thick = data().cone_mm * 1e-3;
	const bool cone = s.flame_speed_m_s > 0.0 && s.cone_light > 0.0;
	if (cone) {
		for (int k = 1; k <= cone_n; ++k) {
			const double r = R0 * (1.0 - (k - 0.5) / cone_n);
			const double speed = 2.0 * s.cold_speed_m_s * (1.0 - (r / R0) * (r / R0));
			const double q = speed / s.flame_speed_m_s;
			front[static_cast<size_t>(k)] = front[static_cast<size_t>(k - 1)] + std::sqrt(std::max(q * q - 1.0, 0.0)) * R0 / cone_n;
		}
	}
	const auto cone_at = [&](double r, double z) {
		// its light at (r, z): a shell of `thick` about the front, by its distance normal to it
		const double fk = std::clamp((1.0 - r / R0) * cone_n, 0.0, static_cast<double>(cone_n));
		const int k = std::min(static_cast<int>(fk), cone_n - 1);
		const double zf = front[static_cast<size_t>(k)] + (fk - k) * (front[static_cast<size_t>(k + 1)] - front[static_cast<size_t>(k)]);
		const double slope = (front[static_cast<size_t>(k + 1)] - front[static_cast<size_t>(k)]) * cone_n / R0;
		const double dn = (z - zf) / std::sqrt(1.0 + slope * slope) / thick;
		// (Stage 320) under a floor, faded to nothing within its quench layer of it, as the mantle
		const double lives = floor_m > 0.0 ? quench_share(floor_m - z) : 1.0;
		return r > R0 ? 0.0 : lives * pm::exp(-dn * dn);
	};
	// its box: where any channel's column passes 1 % of its most, a tenth more
	double most_m = 0.0, most_s = 0.0, most_h = 0.0;
	for (size_t k = 0; k < pm_.size(); ++k) {
		most_m = std::max(most_m, pm_[k]);
		most_s = std::max(most_s, ps[k]);
		most_h = std::max(most_h, ph[k]);
	}
	double wide = R0, high = cone ? front.back() + 2.0 * thick : 0.0;
	for (int i = 0; i < sv.Nr; ++i) {
		for (int j = 0; j < sv.Nz; ++j) {
			const size_t k = static_cast<size_t>(i * sv.Nz + j);
			if (pm_[k] > 0.01 * most_m || ps[k] > 0.01 * most_s) {
				wide = std::max(wide, (i + 1) * sv.h);
				high = std::max(high, (j + 1) * sv.h);
			}
		}
	}
	out.half_width_m = std::min(1.1 * wide, sv.Nr * sv.h);
	out.height_m = std::min(1.1 * high, sv.Nz * sv.h);
	if (floor_m > 0.0) {
		out.height_m = floor_m; // (Stage 320) its box's top the floor (its wall within half a cell of it)
	}
	// each output cell the mean of 4 x 4 samples of the projections (bilinear between the solver's cells) and of the
	// cone's column (its shell integrated along the line of sight)
	const auto sample = [&](const std::vector<double> &col, double x, double z) {
		const double fx = std::clamp(x / sv.h - 0.5, 0.0, static_cast<double>(sv.Nr - 1)), fz = std::clamp(z / sv.h - 0.5, 0.0, static_cast<double>(sv.Nz - 1));
		const int i = std::min(static_cast<int>(fx), sv.Nr - 2), j = std::min(static_cast<int>(fz), sv.Nz - 2);
		const double ax = fx - i, az = fz - j;
		const auto at = [&](int a, int b) { return col[static_cast<size_t>(a * sv.Nz + b)]; };
		return (1 - ax) * ((1 - az) * at(i, j) + az * at(i, j + 1)) + ax * ((1 - az) * at(i + 1, j) + az * at(i + 1, j + 1));
	};
	const double cone_brightness = cone ? s.cone_light * s.flame_speed_m_s / 0.36 : 0.0;
	for (int gz = 0; gz < GRID_Z; ++gz) {
		for (int gx = 0; gx < GRID_X; ++gx) {
			double acc[CHANNELS] = { 0.0, 0.0, 0.0, 0.0 };
			for (int a = 0; a < 4; ++a) {
				for (int b = 0; b < 4; ++b) {
					const double x = (gx + (a + 0.5) / 4.0) / GRID_X * out.half_width_m, z = (gz + (b + 0.5) / 4.0) / GRID_Z * out.height_m;
					acc[MANTLE] += sample(pm_, x, z);
					acc[SOOT] += sample(ps, x, z);
					acc[HOT] += sample(ph, x, z);
					if (cone && x < R0 + thick) {
						double col = 0.0;
						const double dy = thick / 4.0;
						for (double y = 0.5 * dy; y * y + x * x < (R0 + thick) * (R0 + thick); y += dy) {
							col += cone_at(std::sqrt(x * x + y * y), z) * dy * 2.0;
						}
						acc[INNER] += col * cone_brightness;
					}
				}
			}
			for (int ch = 0; ch < CHANNELS; ++ch) {
				// (Stage 320) none under nought: the scheme's undershoot at a sharp edge (soot's, most under a floor) is no
				// light taken away
				out.mean[static_cast<size_t>((gz * GRID_X + gx) * CHANNELS + ch)] = static_cast<float>(std::max(acc[ch] / 16.0, 0.0));
			}
			for (int w = 0; w < WAVES && cycle; ++w) {
				// (Stage 314) its harmonics on the same grid (the inner cone stands still: none)
				double wacc[3] = { 0.0, 0.0, 0.0 };
				for (int a = 0; a < 4; ++a) {
					for (int b = 0; b < 4; ++b) {
						const double x = (gx + (a + 0.5) / 4.0) / GRID_X * out.half_width_m, z = (gz + (b + 0.5) / 4.0) / GRID_Z * out.height_m;
						for (int c = 0; c < 3; ++c) {
							wacc[c] += sample(pw[static_cast<size_t>(w)][static_cast<size_t>(c)], x, z);
						}
					}
				}
				std::array<float, GRID> &g = out.wave[static_cast<size_t>(w)];
				g[static_cast<size_t>((gz * GRID_X + gx) * CHANNELS + MANTLE)] = static_cast<float>(wacc[0] / 16.0);
				g[static_cast<size_t>((gz * GRID_X + gx) * CHANNELS + SOOT)] = static_cast<float>(wacc[1] / 16.0);
				g[static_cast<size_t>((gz * GRID_X + gx) * CHANNELS + HOT)] = static_cast<float>(wacc[2] / 16.0);
			}
		}
	}
	return out;
}

// ---- the ladders, read

#ifndef CHEM_FLAMEGEN
#include "lab/flame_field_built.inc"
#endif

const std::vector<Kind> &table() {
#ifdef CHEM_FLAMEGEN
	static const std::vector<Kind> none;
	return none;
#else
	static const std::vector<Kind> kinds = [] {
		std::vector<Kind> k;
		built_kinds(k);
		return k;
	}();
	return kinds;
#endif
}

const Kind *kind(const std::string &name) {
	for (const Kind &k : table()) {
		if (k.name == name) {
			return &k;
		}
	}
	return nullptr;
}

double Field::read(int c, double across, double up) const {
	const double fx = std::clamp(std::abs(across) * GRID_X - 0.5, 0.0, static_cast<double>(GRID_X - 1));
	const double fz = std::clamp(up * GRID_Z - 0.5, 0.0, static_cast<double>(GRID_Z - 1));
	if (std::abs(across) > 1.0 || up < 0.0 || up > 1.0) {
		return 0.0;
	}
	const int i = std::min(static_cast<int>(fx), GRID_X - 2), j = std::min(static_cast<int>(fz), GRID_Z - 2);
	const double ax = fx - i, az = fz - j;
	return (1 - ax) * ((1 - az) * at(i, j, c) + az * at(i, j + 1, c)) + ax * ((1 - az) * at(i + 1, j, c) + az * at(i + 1, j + 1, c));
}

double Field::total(int c) const {
	double s = 0.0;
	for (int z = 0; z < GRID_Z; ++z) {
		for (int x = 0; x < GRID_X; ++x) {
			s += at(x, z, c);
		}
	}
	return s / (GRID_X * GRID_Z);
}

namespace {

// a list of rungs (by their parameter, rising) read at a parameter
Field at_rungs(const std::vector<Rung> &r, double param) {
	Field f;
	if (r.empty()) {
		return f;
	}
	size_t hi = 0;
	while (hi < r.size() && r[hi].param < param) {
		++hi;
	}
	if (hi == 0 || hi == r.size()) {
		// beyond its ladder: its end's; below its first, shrunk to nothing toward nought (its columns as its box)
		const Rung &e = r[hi == 0 ? 0 : r.size() - 1];
		const double scale = hi == 0 ? std::clamp(param / e.param, 0.0, 1.0) : 1.0;
		f.half_width_m = e.half_width_m * scale;
		f.height_m = e.height_m * scale;
		for (size_t i = 0; i < f.grid.size(); ++i) {
			f.grid[i] = static_cast<float>(e.mean[i] * scale);
			for (int w = 0; w < WAVES; ++w) {
				f.wave[static_cast<size_t>(w)][i] = static_cast<float>(e.wave[static_cast<size_t>(w)][i] * scale);
			}
		}
		return f;
	}
	const Rung &a = r[hi - 1], &b = r[hi];
	const double t = (param - a.param) / (b.param - a.param);
	f.half_width_m = a.half_width_m + t * (b.half_width_m - a.half_width_m);
	f.height_m = a.height_m + t * (b.height_m - a.height_m);
	for (size_t i = 0; i < f.grid.size(); ++i) {
		f.grid[i] = static_cast<float>(a.mean[i] + t * (b.mean[i] - a.mean[i]));
		for (size_t w = 0; w < static_cast<size_t>(WAVES); ++w) {
			f.wave[w][i] = static_cast<float>(a.wave[w][i] + t * (b.wave[w][i] - a.wave[w][i]));
		}
	}
	return f;
}

// two fields of one burner mixed: t of the way from a to b, their boxes and their grids
Field mixed(const Field &a, const Field &b, double t) {
	Field f;
	f.half_width_m = a.half_width_m + t * (b.half_width_m - a.half_width_m);
	f.height_m = a.height_m + t * (b.height_m - a.height_m);
	for (size_t i = 0; i < f.grid.size(); ++i) {
		f.grid[i] = static_cast<float>(a.grid[i] + t * (b.grid[i] - a.grid[i]));
		for (size_t w = 0; w < static_cast<size_t>(WAVES); ++w) {
			f.wave[w][i] = static_cast<float>(a.wave[w][i] + t * (b.wave[w][i] - a.wave[w][i]));
		}
	}
	return f;
}

} // namespace

Field at(const Kind &k, double param) {
	return at_rungs(k.rungs, param);
}

Field at(const Kind &k, double param, double gap_m) {
	const Field free = at_rungs(k.rungs, param);
	if (!(gap_m > 0.0) || k.floors.empty() || k.floors.size() != k.floor_shares.size() || !(free.height_m > 0.0)) {
		return free;
	}
	const double share = gap_m / free.height_m;
	if (share >= 1.0) {
		return free;
	}
	// its levels: the free field at a share of 1, then each floor's, falling
	double upper = 1.0;
	Field above = free;
	for (size_t n = 0; n < k.floors.size(); ++n) {
		const double lower = k.floor_shares[n];
		Field below = at_rungs(k.floors[n], param);
		if (share >= lower) {
			Field f = mixed(above, below, (upper - share) / (upper - lower));
			f.height_m = gap_m; // (its top the floor: each level's is its share of the free box's, so this is theirs mixed)
			return f;
		}
		upper = lower;
		above = std::move(below);
	}
	above.height_m = gap_m; // (under its last floor: the last's, its box's top the floor)
	return above;
}

double sinc_pi(double x) {
	const double a = PI * x;
	return std::abs(a) < 1e-4 ? 1.0 - a * a / 6.0 : pm::sin(a) / a;
}

Field Field::at_phase(double cycles, double span) const {
	Field f = *this;
	const double middle = cycles - 0.5 * span;
	std::array<double, WAVES> by{};
	for (int n = 0; n < HARMONICS; ++n) {
		const double damp = sinc_pi((n + 1) * span), angle = 2.0 * PI * (n + 1) * (middle - std::floor(middle));
		by[static_cast<size_t>(2 * n)] = damp * pm::cos(angle);
		by[static_cast<size_t>(2 * n + 1)] = damp * pm::sin(angle);
	}
	for (size_t i = 0; i < f.grid.size(); ++i) {
		double v = grid[i];
		for (size_t w = 0; w < static_cast<size_t>(WAVES); ++w) {
			v += by[w] * wave[w][i];
		}
		f.grid[i] = static_cast<float>(std::max(v, 0.0));
	}
	f.wave = {};
	return f;
}

double flicker_hz(const std::string &kind) {
	const Data &d = data();
	return puff_hz(kind == "spirit" ? 2.0 * d.wick_radius : d.bore_mm * 1e-3);
}

double puff_hz(double diameter_m) {
	return diameter_m > 0.0 ? std::round(data().puff_hz_sqrt_m / std::sqrt(diameter_m) * 64.0) / 64.0 : 0.0;
}

// ---- how it is drawn

namespace {

struct Match {
	double radius = 0.0, height = 0.0, height_open = 0.0; // the cone's (m)
	double inner_light = 0.0, soot_at = 0.0, soot_share = 0.0;
	double drawn = 1.0, reference = 1.0;
};

Match match_of(const std::string &kind) {
	const nlohmann::json j = nlohmann::json::parse(lab::flame::FLAME_JSON).at("field").at(kind);
	const nlohmann::json &m = j.at("match");
	Match o;
	o.radius = m.at("radius_mm").get<double>() * 1e-3;
	o.height = m.at("height_mm").get<double>() * 1e-3;
	o.height_open = m.value("height_open_mm", 0.0) * 1e-3;
	o.inner_light = m.value("inner_light", 0.0);
	o.soot_at = m.value("soot_at", -1.0);
	o.soot_share = m.value("soot_share", 0.0);
	o.drawn = j.at("drawn").get<double>();
	o.reference = j.at("reference").get<double>();
	return o;
}

// an emitter's luminance (its light against the room's, weighed by the eye's)
double luminance(const char *name) {
	const chem::optics::Spectrum *e = chem::optics::emitter(name);
	double y = 0.0;
	for (size_t i = 0; e != nullptr && i < e->size(); ++i) {
		y += (*e)[i] * chem::optics::ybar()[i] * chem::optics::d65()[i];
	}
	return y;
}

} // namespace

double cone_volume_m3(const std::string &kind, double param) {
	const Match m = match_of(kind);
	return PI / 3.0 * m.radius * m.radius * (m.height + m.height_open * param);
}

double cone_soot_share(const std::string &kind, double param) {
	const Match m = match_of(kind);
	return m.soot_at >= 0.0 ? 1.0 - param : m.soot_share; // (a Bunsen's from sooty to blue by its valve; a spirit's fixed)
}

const Look &look(const std::string &name) {
	static std::mutex lock;
	static std::map<std::string, Look> made; // (a map: what it gave out stays where it was)
	const std::lock_guard<std::mutex> hold(lock);
	if (const auto found = made.find(name); found != made.end()) {
		return found->second;
	}
	const nlohmann::json e = nlohmann::json::parse(lab::flame::FLAME_JSON).at("field").at("emitters");
	static std::vector<std::string> names; // (the emitters' names, kept for their pointers; then the cone's)
	if (names.empty()) {
		names = { e.at("inner").get<std::string>(), e.at("mantle").get<std::string>(), e.at("soot").get<std::string>(), e.at("was").at(0).get<std::string>(), e.at("was").at(1).get<std::string>() };
	}
	Look l;
	const Match m = match_of(name);
	l.drawn = m.drawn;
	l.emitter = { names[0].c_str(), names[1].c_str(), names[2].c_str(), nullptr };
	const Kind *k = kind(name);
	if (k != nullptr && !k->rungs.empty()) {
		l.luminance = { luminance(names[0].c_str()), luminance(names[1].c_str()), luminance(names[2].c_str()), 0.0 }; // (Stage 314)
		// what is bright of each channel's columns (m times its unit, a line of sight's), at the size it is drawn
		// (a 95th percentile of the grid's columns: what is bright of it, not one cell)
		const auto bright = [](std::vector<double> v) {
			std::sort(v.begin(), v.end());
			return v.empty() ? 0.0 : v[static_cast<size_t>(0.95 * static_cast<double>(v.size() - 1))];
		};
		const auto most = [&](double param, int c) {
			const Field f = at(*k, param);
			std::vector<double> v;
			for (int z = 0; z < GRID_Z; ++z) {
				for (int x = 0; x < GRID_X; ++x) {
					v.push_back(f.at(x, z, c));
				}
			}
			return bright(v) * m.drawn;
		};
		// the cone's on the same grid over its own box: its chord, its apex at the top, its base at the bottom
		std::vector<double> chords;
		for (int z = 0; z < GRID_Z; ++z) {
			for (int x = 0; x < GRID_X; ++x) {
				const double reach = m.radius * (1.0 - (z + 0.5) / GRID_Z), from = (x + 0.5) / GRID_X * m.radius;
				chords.push_back(2.0 * std::sqrt(std::max(reach * reach - from * from, 0.0)));
			}
		}
		// (each against the cone's light by luminance: its blue the inner cone's and the mantle's, its soot the soot's)
		const auto ratio = [&](size_t was, size_t now) { return luminance(names[was].c_str()) / std::max(luminance(names[now].c_str()), 1e-30); };
		// (the cone's bright lines of sight)
		const double across = bright(chords);
		const double soot_param = m.soot_at >= 0.0 ? m.soot_at : m.reference;
		const auto put = [&](int c, double want, double have) { l.light[static_cast<size_t>(c)] = have > 0.0 ? want / have : 0.0; };
		put(MANTLE, (1.0 - cone_soot_share(name, m.reference)) * across * ratio(4, 1), most(m.reference, MANTLE));
		put(INNER, m.inner_light * (1.0 - cone_soot_share(name, m.reference)) * across * ratio(4, 0), most(m.reference, INNER));
		put(SOOT, cone_soot_share(name, soot_param) * across * ratio(3, 2), most(soot_param, SOOT));
		put(HOT, across, most(m.reference, HOT));
	}
	return made.emplace(name, l).first->second;
}

} // namespace lab::flame_field
