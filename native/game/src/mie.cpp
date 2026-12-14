#include "lab/mie.hpp"

#include "chem/math.hpp"
#include "lab/grains_data.hpp"
#include "nlohmann/json.hpp"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace lab::mie {

namespace {

// a complex number of its own: std::complex's functions reach the C library's (ctest lab_no_libm)
struct C {
	double re = 0.0, im = 0.0;
};
C operator+(C a, C b) { return { a.re + b.re, a.im + b.im }; }
C operator-(C a, C b) { return { a.re - b.re, a.im - b.im }; }
C operator*(C a, C b) { return { a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re }; }
C operator*(double s, C a) { return { s * a.re, s * a.im }; }
C operator/(C a, C b) {
	const double d = b.re * b.re + b.im * b.im;
	return { (a.re * b.re + a.im * b.im) / d, (a.im * b.re - a.re * b.im) / d };
}
C operator/(double s, C b) { return C{ s, 0.0 } / b; }
double norm(C a) { return a.re * a.re + a.im * a.im; }
double re_conj(C a, C b) { return a.re * b.re + a.im * b.im; } // Re(a conj b)

} // namespace

Scattering sphere(double x, double n, double k) {
	// (Bohren and Huffman's BHMIE, its terms to x + 4 x^(1/3) + 2, the logarithmic derivative D_n(mx) from far past them
	// downward: stable for any index)
	Scattering out;
	if (!(x > 0.0)) {
		return out;
	}
	const C m{ n, k }, y = x * m;
	const double ymod = chem::portable::hypot(y.re, y.im);
	const int nstop = static_cast<int>(x + 4.0 * chem::portable::cbrt(x) + 2.0);
	const int nmx = static_cast<int>(std::max(static_cast<double>(nstop), ymod)) + 15;
	std::vector<C> d(static_cast<size_t>(nmx) + 1);
	for (int j = nmx; j >= 2; --j) {
		const C en_y = static_cast<double>(j) / y;
		d[static_cast<size_t>(j - 1)] = en_y - 1.0 / (d[static_cast<size_t>(j)] + en_y);
	}
	double psi0 = chem::portable::cos(x), psi1 = chem::portable::sin(x);
	double chi0 = -chem::portable::sin(x), chi1 = chem::portable::cos(x);
	C xi1{ psi1, -chi1 };
	C an1{}, bn1{};
	double qsca = 0.0, qext = 0.0, gsca = 0.0;
	for (int j = 1; j <= nstop; ++j) {
		const double en = j;
		const double psi = (2.0 * en - 1.0) * psi1 / x - psi0;
		const double chi = (2.0 * en - 1.0) * chi1 / x - chi0;
		const C xi{ psi, -chi };
		const C da = d[static_cast<size_t>(j)] / m + C{ en / x, 0.0 };
		const C db = m * d[static_cast<size_t>(j)] + C{ en / x, 0.0 };
		const C an = (psi * da - C{ psi1, 0.0 }) / (da * xi - xi1);
		const C bn = (psi * db - C{ psi1, 0.0 }) / (db * xi - xi1);
		qsca += (2.0 * en + 1.0) * (norm(an) + norm(bn));
		qext += (2.0 * en + 1.0) * (an.re + bn.re);
		gsca += (2.0 * en + 1.0) / (en * (en + 1.0)) * re_conj(an, bn);
		if (j > 1) {
			gsca += (en - 1.0) * (en + 1.0) / en * (re_conj(an1, an) + re_conj(bn1, bn));
		}
		psi0 = psi1;
		psi1 = psi;
		chi0 = chi1;
		chi1 = chi;
		xi1 = C{ psi1, -chi1 };
		an1 = an;
		bn1 = bn;
	}
	out.q_sca = 2.0 / (x * x) * qsca;
	out.q_ext = 2.0 / (x * x) * qext;
	out.g = out.q_sca > 0.0 ? 4.0 / (x * x) * gsca / out.q_sca : 0.0;
	return out;
}

double index_of(const char *species) {
	static const std::map<std::string, double> grains = [] {
		std::map<std::string, double> out;
		const nlohmann::json j = nlohmann::json::parse(GRAINS_JSON);
		for (const auto &[id, n] : j.at("grains").items()) {
			out[id] = n.get<double>();
		}
		return out;
	}();
	const auto it = grains.find(species);
	return it == grains.end() ? 0.0 : it->second;
}

double placed_in(const char *species) {
	static const std::map<std::string, double> placed = [] {
		std::map<std::string, double> out;
		const nlohmann::json j = nlohmann::json::parse(GRAINS_JSON);
		if (j.contains("placed_in")) {
			for (const auto &[id, n] : j.at("placed_in").items()) {
				out[id] = n.get<double>();
			}
		}
		return out;
	}();
	const auto it = placed.find(species);
	return it == placed.end() ? 1.0 : it->second;
}

namespace {
double transport(double x, double m) {
	const Scattering s = sphere(x, m);
	return s.q_sca * (1.0 - s.g);
}
} // namespace

double inner_per_um(double volume_fraction, double radius_um, double inner_n, double grain_n) {
	if (!(volume_fraction > 0.0) || !(radius_um > 0.0) || !(inner_n > 0.0) || !(grain_n > 0.0)) {
		return 0.0;
	}
	// (Stage 490) a grain D across holds volume_fraction D^3 / (8 r^3) spheres, each turning aside pi r^2 Q_sca (1 - g):
	// over its shadow pi D^2 / 4, volume_fraction D Q_sca (1 - g) / (2 r), the same as k_sca (1 - g) 2D/3 with
	// k_sca = 1.5 volume_fraction Q_sca / (2 r) (Mullen and Warren's 1.5 V_f / r where Q_sca is 2)
	const double pi = 3.14159265358979323846;
	return volume_fraction * transport(2.0 * pi * radius_um * grain_n / 0.589, inner_n / grain_n) / (2.0 * radius_um);
}

double inner_per_um(const char *species) {
	static const std::map<std::string, double> inner = [] {
		std::map<std::string, double> out;
		const nlohmann::json j = nlohmann::json::parse(GRAINS_JSON);
		if (j.contains("inner")) {
			for (const auto &[id, in] : j.at("inner").items()) {
				out[id] = inner_per_um(in.at("volume_fraction").get<double>(), in.at("radius_um").get<double>(), in.at("index").get<double>(), j.at("grains").at(id).get<double>());
			}
		}
		return out;
	}();
	const auto it = inner.find(species);
	return it == inner.end() ? 0.0 : it->second;
}

double wet_reflectance(double dry, double ratio) {
	if (!(dry > 0.0) || !(dry < 1.0) || !(ratio >= 0.0)) {
		return dry;
	}
	const double s = (1.0 - dry) / (1.0 + dry), s2 = s * s;
	const double wet2 = s2 / (s2 + (1.0 - s2) * ratio);
	const double s_wet = chem::portable::pow(wet2, 0.5);
	return (1.0 - s_wet) / (1.0 + s_wet);
}

std::vector<double> scatter_ratio(double n, double d_um, double liquid, double first_nm, int count, double per_um) {
	struct Kept {
		double n = 0.0, d = 0.0, liquid = 0.0, first = 0.0, inner = 0.0;
		int count = 0;
		std::vector<double> ratio;
	};
	thread_local std::vector<Kept> kept;
	const double d = chem::portable::exp(static_cast<double>(static_cast<long long>(chem::portable::log(d_um) * 200.0 + (d_um >= 1.0 ? 0.5 : -0.5))) / 200.0);
	const double lq = static_cast<double>(static_cast<long long>(liquid * 1000.0 + 0.5)) / 1000.0;
	for (const Kept &k : kept) {
		if (k.n == n && k.d == d && k.liquid == lq && k.first == first_nm && k.count == count && k.inner == per_um) {
			return k.ratio;
		}
	}
	if (kept.size() >= 64) {
		kept.erase(kept.begin());
	}
	Kept k{ n, d, lq, first_nm, per_um, count, std::vector<double>(static_cast<size_t>(count), 1.0) };
	const double pi = 3.14159265358979323846, step = 20.0, inner = per_um * d;
	const int points = static_cast<int>((count - 1) / step) + 2;
	std::vector<double> at(static_cast<size_t>(points));
	for (int j = 0; j < points; ++j) {
		const double nm = first_nm + step * j, air = transport(pi * d * 1000.0 / nm, n);
		if (inner > 0.0) { // (Stage 490: what it turns aside within it, the same in either)
			at[static_cast<size_t>(j)] = (transport(pi * d * 1000.0 * lq / nm, n / lq) + inner) / (air + inner);
			continue;
		}
		at[static_cast<size_t>(j)] = air > 0.0 ? transport(pi * d * 1000.0 * lq / nm, n / lq) / air : 1.0;
	}
	for (int i = 0; i < count; ++i) {
		const double u = i / step;
		const int j = std::min(static_cast<int>(u), points - 2);
		const double f = u - j;
		k.ratio[static_cast<size_t>(i)] = at[static_cast<size_t>(j)] * (1.0 - f) + at[static_cast<size_t>(j + 1)] * f;
	}
	kept.push_back(std::move(k));
	return kept.back().ratio;
}

namespace {
struct Absorption {
	double first = 0.0, step = 0.0;
	std::vector<double> k;
};
const std::map<std::string, Absorption> &absorptions() {
	static const std::map<std::string, Absorption> out = [] {
		std::map<std::string, Absorption> m;
		const nlohmann::json j = nlohmann::json::parse(GRAINS_JSON);
		if (j.contains("absorption")) {
			for (const auto &[id, a] : j.at("absorption").items()) {
				m[id] = Absorption{ a.at("first_nm").get<double>(), a.at("step_nm").get<double>(), a.at("k").get<std::vector<double>>() };
			}
		}
		return m;
	}();
	return out;
}
double k_at(const Absorption &a, double nm) {
	const double u = (nm - a.first) / a.step;
	if (!(u > 0.0)) {
		return a.k.front();
	}
	const size_t j = static_cast<size_t>(u);
	if (j + 1 >= a.k.size()) {
		return a.k.back();
	}
	const double f = u - static_cast<double>(j);
	return a.k[j] * (1.0 - f) + a.k[j + 1] * f;
}
} // namespace

bool absorbs(const char *species) {
	return absorptions().count(species) > 0;
}

double absorption_share(double m) {
	if (!(m > 1.0)) {
		return 1.0;
	}
	const double c = 1.0 - 1.0 / (m * m);
	return m * m * (1.0 - c * chem::portable::pow(c, 0.5));
}

std::vector<double> grain_reflectance(const char *species, double n, double d_um, double around, double first_nm, int count, double per_um) {
	const auto it = absorptions().find(species);
	if (it == absorptions().end() || !(n > 0.0) || !(d_um > 0.0) || !(around >= 1.0) || count <= 0) {
		return {};
	}
	struct Kept {
		std::string id;
		double d = 0.0, around = 0.0, first = 0.0, per_um = 0.0;
		int count = 0;
		std::vector<double> r;
	};
	thread_local std::vector<Kept> kept;
	const double d = chem::portable::exp(static_cast<double>(static_cast<long long>(chem::portable::log(d_um) * 200.0 + (d_um >= 1.0 ? 0.5 : -0.5))) / 200.0);
	const double lq = static_cast<double>(static_cast<long long>(around * 1000.0 + 0.5)) / 1000.0;
	for (const Kept &k : kept) {
		if (k.id == species && k.d == d && k.around == lq && k.first == first_nm && k.count == count && k.per_um == per_um) {
			return k.r;
		}
	}
	if (kept.size() >= 64) {
		kept.erase(kept.begin());
	}
	const double pi = 3.14159265358979323846, step = 20.0, share = absorption_share(n / lq), chord_cm = 2.0 * d * 1e-4 / 3.0;
	const int points = static_cast<int>((count - 1) / step) + 2;
	std::vector<double> at(static_cast<size_t>(points));
	for (int j = 0; j < points; ++j) {
		const double nm = first_nm + step * j;
		const double t = transport(pi * d * 1000.0 * lq / nm, n / lq) + per_um * d;
		const double takes = 4.0 * pi * k_at(it->second, nm) / (nm * 1e-7) * chord_cm * share;
		const double s = takes + t > 0.0 ? chem::portable::pow(takes / (takes + t), 0.5) : 1.0;
		at[static_cast<size_t>(j)] = (1.0 - s) / (1.0 + s);
	}
	Kept k{ species, d, lq, first_nm, per_um, count, std::vector<double>(static_cast<size_t>(count)) };
	for (int i = 0; i < count; ++i) {
		const double u = i / step;
		const int j = std::min(static_cast<int>(u), points - 2);
		const double f = u - j;
		k.r[static_cast<size_t>(i)] = at[static_cast<size_t>(j)] * (1.0 - f) + at[static_cast<size_t>(j + 1)] * f;
	}
	kept.push_back(std::move(k));
	return kept.back().r;
}

double grain_transport(double n, double d_um, double around, double per_um) {
	if (!(n > 0.0) || !(d_um > 0.0) || !(around >= 1.0)) {
		return 0.0;
	}
	struct Kept {
		double n = 0.0, d = 0.0, around = 0.0, per_um = 0.0, t = 0.0;
	};
	thread_local std::vector<Kept> kept;
	const double d = chem::portable::exp(static_cast<double>(static_cast<long long>(chem::portable::log(d_um) * 200.0 + (d_um >= 1.0 ? 0.5 : -0.5))) / 200.0);
	const double lq = static_cast<double>(static_cast<long long>(around * 1000.0 + 0.5)) / 1000.0;
	for (const Kept &k : kept) {
		if (k.n == n && k.d == d && k.around == lq && k.per_um == per_um) {
			return k.t;
		}
	}
	if (kept.size() >= 64) {
		kept.erase(kept.begin());
	}
	const double pi = 3.14159265358979323846;
	kept.push_back({ n, d, lq, per_um, transport(pi * d * 1000.0 * lq / 589.0, n / lq) + per_um * d });
	return kept.back().t;
}

double under_liquid(double dry, double d_um, double nm, double n, double liquid) {
	if (!(n > 0.0) || !(liquid > 1.0) || !(d_um > 0.0) || !(nm > 0.0) || !(dry > 0.0) || !(dry < 1.0)) {
		return dry; // (no index, no liquid: as dry; black or white the same under any)
	}
	const double pi = 3.14159265358979323846;
	const Scattering air = sphere(pi * d_um * 1000.0 / nm, n), wet = sphere(pi * d_um * 1000.0 * liquid / nm, n / liquid);
	const double t_air = air.q_sca * (1.0 - air.g), t_wet = wet.q_sca * (1.0 - wet.g); // (over the same grain's shadow)
	const double s_dry = (1.0 - dry) / (1.0 + dry), s2 = s_dry * s_dry;
	const double takes = t_air * s2 / (1.0 - s2); // (its absorption, in the dry grain's cross-sections)
	if (!(t_wet > 0.0)) {
		return 0.0;
	}
	const double s_wet = chem::portable::pow(takes / (takes + t_wet), 0.5);
	return (1.0 - s_wet) / (1.0 + s_wet);
}

} // namespace lab::mie

