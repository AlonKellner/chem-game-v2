// (Stage 1041) Shapes against the grid: can a few-parameter profile of a known shape hold what Stage 546's 512 shares
// (lamm::carry) hold down a spun column, and with how many parameters? (docs/TDD_1041_FIELD_PROFILE.md, "Shapes against
// the grid (measured)"). Research code only: nothing of the lab reads it.
//
// Stage 1041 removed lamm::carry from the kernel (its shapes, chem/sediment.hpp, in its place): this study builds only
// against a checkout before it, at its commit f2ed9110af (`git worktree add /tmp/pre1041 f2ed9110af`, then `make core`
// there), its rest_exponents then without the activity's factor. Built from that checkout's native/build-core:
//   c++ -std=c++20 -O2 -I native/core/include -I native/build-core/generated/include \
//       tools/research/sedimentation_shapes.cpp native/build-core/libchem_core.a -o /tmp/sedimentation_shapes
//   /tmp/sedimentation_shapes        (about half a minute)
//
// The kernel's own, called: lamm::carry (the grid, 512 parts, Scharfetter-Gummel, two implicit stages, closed ends);
// for sucrose and caesium chloride liquid_density, rest_exponents, activity and diffusion of a brine's CellState. BSA's
// constants are the brief's (M 66.5 kg/mol, v 0.733 mL/g, D 6e-11 m^2/s), in water at 25 C (997.05 kg/m^3).
//
// The limits, set before any run (the brief's): a shape holds where the L1 of its 512 shares against the grid's is
// under 0.01 (and, for caesium chloride, under 0.03); every share sums to one, so L1 is the fraction of the solute
// placed wrong. Also reported, with no limit of its own: that L1 over the grid's own departure from uniform (how much of
// the profile's structure is wrong). Nothing is fitted: every coefficient is a projection or a closed form.
#include "chem/builtin_ids.hpp"
#include "chem/lamm.hpp"
#include "chem/quantity.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double PI = 3.14159265358979323846, T25 = 298.15, G0 = 9.80665;
constexpr size_t P = lamm::PARTS;
using Clock = std::chrono::steady_clock;

// ---- quadrature: Gauss-Legendre's n points on [-1, 1]
struct Rule {
	std::vector<double> x, w;
};
Rule legendre(int n) {
	Rule r{ std::vector<double>(n), std::vector<double>(n) };
	for (int i = 0; i < n; ++i) {
		double x = std::cos(PI * (i + 0.75) / (n + 0.5));
		for (int it = 0; it < 100; ++it) {
			double p0 = 1.0, p1 = x;
			for (int k = 2; k <= n; ++k) {
				const double p2 = ((2.0 * k - 1.0) * x * p1 - (k - 1.0) * p0) / k;
				p0 = p1, p1 = p2;
			}
			const double dp = n * (x * p1 - p0) / (x * x - 1.0), dx = p1 / dp;
			x -= dx;
			if (std::fabs(dx) < 1e-16) {
				break;
			}
		}
		double p0 = 1.0, p1 = x;
		for (int k = 2; k <= n; ++k) {
			const double p2 = ((2.0 * k - 1.0) * x * p1 - (k - 1.0) * p0) / k;
			p0 = p1, p1 = p2;
		}
		const double dp = n * (x * p1 - p0) / (x * x - 1.0);
		r.x[i] = x, r.w[i] = 2.0 / ((1.0 - x * x) * dp * dp);
	}
	return r;
}
const Rule G4 = legendre(4), G8 = legendre(8);

// e^(y^2) erfc(y), y >= 0
double erfcx(double y) {
	if (y < 25.0) {
		return std::exp(y * y) * std::erfc(y);
	}
	const double y2 = y * y;
	return (1.0 - 0.5 / y2 + 0.75 / (y2 * y2)) / (y * std::sqrt(PI));
}

// the shares of a profile c(z) on [0, h] (z down from the top), each part by four Gauss points, over `total`
std::vector<double> shares_of(const std::function<double(double)> &c, double h, double total) {
	std::vector<double> s(P);
	const double d = h / P;
	for (size_t k = 0; k < P; ++k) {
		double sum = 0.0;
		for (int q = 0; q < 4; ++q) {
			sum += G4.w[q] * c((k + 0.5 + 0.5 * G4.x[q]) * d);
		}
		s[k] = 0.5 * d * sum / total;
	}
	return s;
}

double l1(const std::vector<double> &a, const std::vector<double> &b) {
	double s = 0.0;
	for (size_t k = 0; k < a.size(); ++k) {
		s += std::fabs(a[k] - b[k]);
	}
	return s;
}
std::vector<double> uniform() {
	return std::vector<double>(P, 1.0 / P);
}

// ---- the grid: lamm::carry on a column of constant cross-section, `sigma_of` each gap's rest exponent from the shares
struct Grid {
	double h, d;
	std::function<void(const std::vector<double> &, std::vector<double> &)> sigma_of; // (shares, per gap)
	std::vector<double> share = uniform();
	lamm::Path path;
	double t = 0.0;
	Grid(double h_, double d_, std::function<void(const std::vector<double> &, std::vector<double> &)> f) : h(h_), d(d_), sigma_of(std::move(f)) {
		path.volume = h / P;
		path.across.assign(P - 1, 1.0);
		path.apart.assign(P - 1, h / P);
		path.sigma.assign(P - 1, 0.0);
	}
	void call(double dt) {
		sigma_of(share, path.sigma); // (lagged: the step's start, as the design's 1041.3)
		lamm::carry(share, path, d, dt);
		t += dt;
	}
	void run_to(double until, int calls) {
		const double dt = (until - t) / calls;
		for (int i = 0; i < calls && dt > 0.0; ++i) {
			call(dt);
		}
		t = until;
	}
};

// ---- dilute: Mason and Weaver (1924) on a closed layer h, sigma uniform, z down from the top; c's mean 1
// c = a0 e^(sigma (z - h)) + sum_n a_n e^(-lambda_n t) e^(sigma (z - h) / 2) u_n(z), u_n = cos k z + (sigma / 2k) sin k z,
// k = n pi / h, lambda_n = D (k^2 + sigma^2 / 4): the weighted (e^(-sigma z)) projection of the uniform start, closed form
struct Dilute {
	const char *name;
	double sigma, d, h;
};
double rest_a0(double sigma, double h) {
	return std::fabs(sigma * h) < 1e-9 ? 1.0 : sigma * h / -std::expm1(-sigma * h);
}
// the profile with modes 1..N-1 (N parameters: the rest and N - 1 modes), at z and t; one point, every checkpoint
void series_at(const Dilute &c, double z, double t, const std::vector<int> &checks, std::vector<double> &out) {
	const double s = c.sigma, h = c.h;
	double sum = rest_a0(s, h) * std::exp(s * (z - h));
	size_t at = 0;
	const int most = checks.back();
	for (int n = 1; n <= most; ++n) {
		while (at < checks.size() && checks[at] == n) {
			out[at++] = sum;
		}
		const double k = n * PI / h, q = s * s / 4.0 + k * k, lam = c.d * q;
		const double amp = 2.0 * s * k * k / (h * q * q), sign = (n % 2) ? -1.0 : 1.0;
		const double u = std::cos(k * z) + s / (2.0 * k) * std::sin(k * z);
		// a_n e^(sigma (z-h)/2) = amp (e^(sigma h/2) - (-1)^n) e^(sigma (z-h)/2)
		sum += amp * (std::exp(s * z / 2.0 - lam * t) - sign * std::exp(s * (z - h) / 2.0 - lam * t)) * u;
	}
	while (at < checks.size()) {
		out[at++] = sum;
	}
}
std::vector<std::vector<double>> series_shares(const Dilute &c, double t, const std::vector<int> &checks) {
	// checks are counts of parameters N: N = 1 the rest alone. series_at's checkpoint n holds modes < n
	std::vector<std::vector<double>> s(checks.size(), std::vector<double>(P, 0.0));
	std::vector<double> v(checks.size());
	const double d = c.h / P;
	for (size_t k = 0; k < P; ++k) {
		for (int q = 0; q < 4; ++q) {
			series_at(c, (k + 0.5 + 0.5 * G4.x[q]) * d, t, checks, v);
			for (size_t i = 0; i < checks.size(); ++i) {
				s[i][k] += 0.5 * d * G4.w[q] * v[i] / c.h;
			}
		}
	}
	return s;
}

// the half-line's exact profile (Laplace's): a wall at x = 0, uniform 1 at t = 0, drifting u (m/s, + away from the wall)
// 1 - erfc(Y-)/2 + (1/2 + u x / 2D + u^2 t / 2D) e^(u x / D) erfc(Y+) - u sqrt(t / pi D) e^(-Y-^2), Y-+ = (x -+ u t) / 2 sqrt(D t)
double half_line(double x, double t, double u, double d) {
	if (!(t > 0.0)) {
		return 1.0;
	}
	const double r = 2.0 * std::sqrt(d * t), ym = (x - u * t) / r, yp = (x + u * t) / r;
	const double e = yp > 0.0 ? erfcx(yp) * std::exp(-ym * ym) : std::exp(u * x / d) * std::erfc(yp);
	return 1.0 - 0.5 * std::erfc(ym) + (0.5 + u * x / (2.0 * d) + u * u * t / (2.0 * d)) * e - u * std::sqrt(t / (PI * d)) * std::exp(-ym * ym);
}
// the early column: the meniscus's and the floor's half-lines laid over one another
double early(const Dilute &c, double z, double t) {
	const double u = c.d * c.sigma;
	return half_line(z, t, u, c.d) + half_line(c.h - z, t, -u, c.d) - 1.0;
}

// ---- spin, then stop: cosines (sigma nought) from piecewise-constant shares; their own shares exactly (sin's integral)
struct Cosines {
	double h, d;
	std::vector<double> b; // c = sum b_n cos(n pi z / h), c in shares per metre
	Cosines(const std::vector<double> &share, double h_, double d_, int most) : h(h_), d(d_), b(most, 0.0) {
		const double dz = h / P;
		for (int n = 0; n < most; ++n) {
			const double k = n * PI / h;
			double sum = 0.0;
			for (size_t i = 0; i < P; ++i) {
				const double c = share[i] / dz;
				sum += n == 0 ? c * dz : c * (std::sin(k * (i + 1) * dz) - std::sin(k * i * dz)) / k;
			}
			b[n] = (n == 0 ? 1.0 : 2.0) * sum / h;
		}
	}
	std::vector<double> shares(int n_modes, double t) const {
		std::vector<double> s(P, 0.0);
		const double dz = h / P;
		for (int n = 0; n < n_modes; ++n) {
			const double k = n * PI / h, f = b[n] * std::exp(-d * k * k * t);
			for (size_t i = 0; i < P; ++i) {
				s[i] += n == 0 ? f * dz : f * (std::sin(k * (i + 1) * dz) - std::sin(k * i * dz)) / k;
			}
		}
		return s;
	}
};
// the floor's exponential e^(-sigma x) (x up from the floor) let diffuse against the closed floor, its image's: the early stop
double stop_floor(double x, double t, double sigma, double d) {
	if (!(t > 0.0)) {
		return std::exp(-sigma * x);
	}
	const double r = 2.0 * std::sqrt(d * t), a = sigma * std::sqrt(d * t), g = std::exp(-x * x / (r * r));
	const double y1 = a - x / r, y2 = a + x / r; // e^(s^2 D t - s x) erfc(y1) and e^(s^2 D t + s x) erfc(y2)
	const double t1 = y1 > 0.0 ? erfcx(y1) * g : std::exp(a * a - sigma * x) * std::erfc(y1);
	const double t2 = erfcx(y2) * g;
	return 0.5 * (t1 + t2);
}

// ---- caesium chloride, from the kernel: a kilogram of water and m mol of the salt
int64_t quanta(double n) {
	bool ok = false;
	return amount_from_mol(n, ok).quanta;
}
CellState brine(double m) {
	const auto n = static_cast<size_t>(builtin_species().species_count());
	CellState c{ std::vector<int64_t>(n, 0), 0, std::vector<int64_t>(n, 0) };
	c.amount[static_cast<size_t>(builtin::water.index)] = quanta(1000.0 / 18.015);
	c.amount[static_cast<size_t>(builtin::caesium_ion.index)] = quanta(m);
	c.amount[static_cast<size_t>(builtin::chloride_ion.index)] = quanta(m);
	return c;
}
constexpr double SALT_KG = 0.16836;
struct BrinePoint {
	double m, c, rho, sigma1, ln_a; // mol/kg, mol/m^3, kg/m^3, an ion's rest exponent at 1 m/s^2 (1/m), ln a+-
};
BrinePoint brine_at(double m) {
	const SpeciesTable &t = builtin_species();
	const CellState c = brine(m);
	BrinePoint p{ m, 0, 0, 0, 0 };
	liquid_density(t, c, T25, p.rho);
	const double v = (1.0 + m * SALT_KG) / p.rho;
	p.c = m / v;
	p.sigma1 = rest_exponents(t, c, T25, v, 1.0)[static_cast<size_t>(builtin::caesium_ion.index)];
	p.ln_a = 0.5 * std::log(activity(t, c, builtin::caesium_ion) * activity(t, c, builtin::chloride_ion));
	return p;
}
// the salt's rest exponent in c per unit field, s(c) = sigma_ion / (d ln a+- / d ln c): d ln c / dr = s(c) w^2 r is the
// equilibrium ODE d ln a2 / dr = M (1 - v rho) w^2 r / RT (a2 = a+-^2, sigma_ion half the salt's); tabled in c
struct Salt {
	double c0, c1, step;
	std::vector<double> s, rho, raw; // (raw: rest_exponents' alone, without the activity's factor)
	double at(const std::vector<double> &v, double c) const {
		double f = (c - c0) / step;
		f = std::clamp(f, 0.0, static_cast<double>(v.size() - 1) - 1e-9);
		const auto i = static_cast<size_t>(f);
		return v[i] + (f - i) * (v[i + 1] - v[i]);
	}
};
Salt salt_table(double m_lo, double m_hi) {
	const int n = 1200;
	std::vector<BrinePoint> rows;
	std::vector<double> raws;
	for (int i = 0; i <= n; ++i) {
		const double m = m_lo + (m_hi - m_lo) * i / n, dm = 1e-3;
		BrinePoint p = brine_at(m);
		const BrinePoint lo = brine_at(m - dm), hi = brine_at(m + dm);
		const double gamma = (hi.ln_a - lo.ln_a) / (std::log(hi.c) - std::log(lo.c));
		raws.push_back(p.sigma1);
		p.sigma1 /= gamma; // (now s(c))
		rows.push_back(p);
	}
	Salt s{ rows.front().c, rows.back().c, 0.0, {}, {} };
	const int k = 4000;
	s.step = (s.c1 - s.c0) / k;
	size_t j = 0;
	for (int i = 0; i <= k; ++i) {
		const double c = s.c0 + s.step * i;
		while (j + 2 < rows.size() && rows[j + 1].c < c) {
			++j;
		}
		const double f = (c - rows[j].c) / (rows[j + 1].c - rows[j].c);
		s.s.push_back(rows[j].sigma1 + f * (rows[j + 1].sigma1 - rows[j].sigma1));
		s.rho.push_back(rows[j].rho + f * (rows[j + 1].rho - rows[j].rho));
		s.raw.push_back(raws[j] + f * (raws[j + 1] - raws[j]));
	}
	return s;
}

// ---- the Galerkin projection of the nonlinear Lamm equation onto N Mason-Weaver modes of a reference sigma_b:
// c = sum a_n psi_n, psi_0 = e^(sb (z - h)), psi_n = e^(sb (z - h) / 2) u_n; tested with w psi_m, w = e^(-sb (z - h)):
// da_m/dt = -lambda_m a_m + D / N_m int (w psi_m)' (sigma(z, c) - sb) c dz (the ends' flux nought, weakly; mass exact)
struct Galerkin {
	int n;
	double sb, d, h;
	std::function<double(double, double)> sigma; // (z, c)
	std::vector<double> lam, a, zq;
	std::vector<double> psi, bt; // [q * n + m]
	size_t nq = 0;
	Galerkin(int n_, double sb_, double d_, double h_, std::function<double(double, double)> sig, double cbar) : n(n_), sb(sb_), d(d_), h(h_), sigma(std::move(sig)), lam(n_), a(n_) {
		const int panels = std::max(2, (n + 1) / 2);
		nq = static_cast<size_t>(panels) * 8;
		zq.resize(nq);
		psi.resize(nq * n);
		bt.resize(nq * n);
		std::vector<double> norm(n);
		norm[0] = std::fabs(sb * h) < 1e-12 ? h : -std::expm1(-sb * h) / sb;
		for (int m = 1; m < n; ++m) {
			const double k = m * PI / h;
			lam[m] = d * (k * k + sb * sb / 4.0);
			norm[m] = 0.5 * h * (1.0 + sb * sb / (4.0 * k * k));
		}
		for (int p = 0; p < panels; ++p) {
			for (int i = 0; i < 8; ++i) {
				const size_t q = static_cast<size_t>(p) * 8 + i;
				const double z = (p + 0.5 + 0.5 * G8.x[i]) * h / panels, wq = 0.5 * G8.w[i] * h / panels;
				zq[q] = z;
				psi[q * n] = std::exp(sb * (z - h));
				bt[q * n] = 0.0;
				for (int m = 1; m < n; ++m) {
					const double k = m * PI / h;
					psi[q * n + m] = std::exp(sb * (z - h) / 2.0) * (std::cos(k * z) + sb / (2.0 * k) * std::sin(k * z));
					bt[q * n + m] = -wq * d / norm[m] * std::exp(-sb * (z - h) / 2.0) * (k + sb * sb / (4.0 * k)) * std::sin(k * z);
				}
			}
		}
		// the uniform start, projected (closed forms)
		a[0] = cbar * h / norm[0];
		for (int m = 1; m < n; ++m) {
			const double k = m * PI / h, q = sb * sb / 4.0 + k * k, sign = (m % 2) ? -1.0 : 1.0;
			a[m] = cbar * sb * (std::exp(sb * h / 2.0) - sign) / q / norm[m];
		}
	}
	std::vector<double> cq, fq;
	void rhs(const std::vector<double> &x, std::vector<double> &f) {
		cq.assign(nq, 0.0);
		f.assign(n, 0.0);
		for (size_t q = 0; q < nq; ++q) {
			double c = 0.0;
			for (int m = 0; m < n; ++m) {
				c += psi[q * n + m] * x[m];
			}
			const double g = (sigma(zq[q], c) - sb) * c;
			for (int m = 1; m < n; ++m) {
				f[m] += bt[q * n + m] * g;
			}
		}
	}
	// Cox and Matthews' ETD2RK: the linear part exact, the nonlinear second order
	std::vector<double> f0, f1, as;
	void step(double dt) {
		rhs(a, f0);
		as = a;
		for (int m = 1; m < n; ++m) {
			const double z = -lam[m] * dt, e = std::exp(z), p1 = std::fabs(z) < 1e-8 ? 1.0 : std::expm1(z) / z;
			as[m] = e * a[m] + dt * p1 * f0[m];
		}
		rhs(as, f1);
		for (int m = 1; m < n; ++m) {
			const double z = -lam[m] * dt, p2 = std::fabs(z) < 1e-5 ? 0.5 + z / 6.0 : (std::expm1(z) - z) / (z * z);
			as[m] += dt * p2 * (f1[m] - f0[m]);
		}
		a = as;
	}
	double at(double z) const {
		double c = std::exp(sb * (z - h)) * a[0];
		for (int m = 1; m < n; ++m) {
			const double k = m * PI / h;
			c += a[m] * std::exp(sb * (z - h) / 2.0) * (std::cos(k * z) + sb / (2.0 * k) * std::sin(k * z));
		}
		return c;
	}
};

template <typename F>
double best_us(F &&f, int reps) {
	double best = 1e30;
	for (int again = 0; again < 7; ++again) {
		const auto a = Clock::now();
		for (int i = 0; i < reps; ++i) {
			f();
		}
		best = std::min(best, std::chrono::duration<double, std::micro>(Clock::now() - a).count() / reps);
	}
	return best;
}

const std::vector<double> TAUS = { 1e-4, 3e-4, 1e-3, 3e-3, 0.005, 0.007, 0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1.0, 2.0 }; // t D / h^2
const std::vector<int> CHECKS = { 1, 2, 3, 4, 5, 6, 8, 10, 12, 16, 20, 24, 32, 48, 64, 96, 128, 192, 256, 384, 512 };

// ---- 1. dilute: the rest, Mason-Weaver's series, the early half-lines; 3. their stop
void dilute_case(const Dilute &c) {
	const double tc = c.h * c.h / c.d;
	std::printf("\n## %s: sigma %.4g 1/m, sigma h %.4g, D %.3g m^2/s, h %.3g m; h^2/D %.4g s\n", c.name, c.sigma, c.sigma * c.h, c.d, c.h, tc);
	const auto flat = [&](const std::vector<double> &, std::vector<double> &s) { s.assign(P - 1, c.sigma); };
	Grid g(c.h, c.d, flat), g2(c.h, c.d, flat);
	// the rest: Boltzmann's, one parameter, against the grid run long (L-stable: steps of h^2/D)
	{
		Grid r(c.h, c.d, flat);
		r.run_to(20.0 * tc, 200);
		const auto rest = shares_of([&](double z) { return rest_a0(c.sigma, c.h) * std::exp(c.sigma * (z - c.h)); }, c.h, c.h);
		std::printf("rest: Boltzmann (1 parameter) against the grid at 20 h^2/D: L1 %.2e\n", l1(rest, r.share));
	}
	std::printf("\ntransient, uniform start. L1 of the shares against the grid; N = the rest and N-1 modes\n");
	std::printf("| t D/h^2 | grid's own (steps x4) | grid vs uniform | early half-lines | N=1 | N=2 | N=4 | N=8 | N=16 | N=32 | N=64 | N=128 | N=256 | N=512 | least N <1%% | least N <3%% |\n|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|\n");
	std::vector<int> need1, need3;
	for (double tau : TAUS) {
		const double t = tau * tc;
		g.run_to(t, 400);
		g2.run_to(t, 100);
		const auto modes = series_shares(c, t, CHECKS);
		const auto half = shares_of([&](double z) { return early(c, z, t); }, c.h, c.h);
		std::printf("| %g | %.1e | %.3f | %.4f |", tau, l1(g.share, g2.share), l1(g.share, uniform()), l1(half, g.share));
		int n1 = -1, n3 = -1;
		for (size_t i = 0; i < CHECKS.size(); ++i) {
			const double e = l1(modes[i], g.share);
			const int n = CHECKS[i];
			if (n == 1 || n == 2 || n == 4 || n == 8 || n == 16 || n == 32 || n == 64 || n == 128 || n == 256 || n == 512) {
				std::printf(e < 10.0 ? " %.4f |" : " %.1e |", e);
			}
			if (n1 < 0 && e < 0.01) {
				n1 = n;
			}
			if (n3 < 0 && e < 0.03) {
				n3 = n;
			}
		}
		std::printf(" %s | %s |\n", n1 < 0 ? "none" : std::to_string(n1).c_str(), n3 < 0 ? "none" : std::to_string(n3).c_str());
	}
	// 3. spin, then stop: from the rest (Scharfetter-Gummel's rest is the exponential's shares exactly), the field off
	const auto rest = shares_of([&](double z) { return rest_a0(c.sigma, c.h) * std::exp(c.sigma * (z - c.h)); }, c.h, c.h);
	Grid s(c.h, c.d, [](const std::vector<double> &, std::vector<double> &x) { x.assign(P - 1, 0.0); });
	s.share = rest;
	const Cosines cs(rest, c.h, c.d, 512);
	std::printf("\nspin, then stop: from the rest, the field off; cosines (N terms) and the floor's image (2 parameters: amount, sigma)\n");
	std::printf("| t D/h^2 | grid vs uniform | floor's image | N=2 | N=4 | N=8 | N=16 | N=32 | N=64 | N=128 | N=256 | least N <1%% |\n|---|---|---|---|---|---|---|---|---|---|---|---|\n");
	const double a0 = rest_a0(c.sigma, c.h);
	for (double tau : TAUS) {
		const double t = tau * tc;
		s.run_to(t, 400);
		const auto img = shares_of([&](double z) { return a0 * stop_floor(c.h - z, t, c.sigma, c.d); }, c.h, c.h);
		std::printf("| %g | %.3f | %.4f |", tau, l1(s.share, uniform()), l1(img, s.share));
		int n1 = -1;
		for (int n : { 1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128, 192, 256, 384, 512 }) {
			const double e = l1(cs.shares(n, t), s.share);
			if (n == 2 || n == 4 || n == 8 || n == 16 || n == 32 || n == 64 || n == 128 || n == 256) {
				std::printf(" %.4f |", e);
			}
			if (n1 < 0 && e < 0.01) {
				n1 = n;
			}
		}
		std::printf(" %s |\n", n1 < 0 ? "none" : std::to_string(n1).c_str());
	}
	// the half-line's own check: what it conserves (its excess over 1 integrates to nought)
	{
		const double t = 0.003 * tc, u = c.d * c.sigma;
		double top = 0.0, bottom = 0.0;
		const double span = 50.0 * (std::sqrt(c.d * t) + u * t), dx = span / 200000.0;
		for (int i = 0; i < 200000; ++i) {
			const double x = (i + 0.5) * dx;
			top += (half_line(x, t, u, c.d) - 1.0) * dx;
			bottom += (half_line(x, t, -u, c.d) - 1.0) * dx;
		}
		std::printf("\nhalf-lines' own check at 0.003 h^2/D: what each gains, over what the field swept (u t): meniscus %.6f, floor %.6f (-1 and 1: the solute kept)\n", top / (u * t + 1e-300), bottom / (u * t + 1e-300));
	}
}

} // namespace

int main() {
	const SpeciesTable &table = builtin_species();
	// ---- 1. the dilute cases
	{
		// sucrose, the kernel's own: rest_exponents and diffusion of a dilute solution at 4,000 g
		const auto n = static_cast<size_t>(table.species_count());
		CellState c{ std::vector<int64_t>(n, 0), 0, std::vector<int64_t>(n, 0) };
		c.amount[static_cast<size_t>(builtin::water.index)] = quanta(1000.0 / 18.015);
		c.amount[static_cast<size_t>(builtin::sucrose_aq.index)] = quanta(0.01);
		double rho = 0.0;
		liquid_density(table, c, T25, rho);
		const double v = (1.0 + 0.01 * 0.34230) / rho;
		const double sigma = rest_exponents(table, c, T25, v, 4000.0 * G0)[static_cast<size_t>(builtin::sucrose_aq.index)];
		dilute_case({ "sucrose, 4,000 g, 5 cm (the kernel's sigma and D)", sigma, diffusion(table, builtin::sucrose_aq, T25), 0.05 });
		// BSA, the brief's constants
		const double bsa = 66.5 * (1.0 - 0.733e-3 * 997.05) * 1e5 * G0 / (GAS_CONSTANT * T25);
		dilute_case({ "BSA, 100,000 g, 1.2 cm", bsa, 6e-11, 0.012 });
	}

	// ---- 2. caesium chloride, concentrated: 44,000 rpm, its column 5.9 to 7.1 cm of the axis, a tube (one cross-section)
	const double w = 44000.0 * 2.0 * PI / 60.0, w2 = w * w, r_top = 0.059, h = 0.012;
	const Salt salt = salt_table(3.0, 11.0);
	double m_lo = 3.0, m_hi = 11.0; // the mean's: 1.7 g/mL
	for (int i = 0; i < 60; ++i) {
		const double mid = 0.5 * (m_lo + m_hi);
		(brine_at(mid).rho < 1700.0 ? m_lo : m_hi) = mid;
	}
	const BrinePoint mean = brine_at(0.5 * (m_lo + m_hi));
	const double dp = diffusion(table, builtin::caesium_ion, T25), dm = diffusion(table, builtin::chloride_ion, T25);
	const double d = 2.0 * dp * dm / (dp + dm), tc = h * h / d, cbar = mean.c;
	const auto sigma_at = [&](double z, double c) { return salt.at(salt.s, c) * w2 * (r_top + z); };
	std::printf("\n## caesium chloride: 1.7 g/mL mean (%.3f mol/kg, %.1f mol/m^3), 44,000 rpm, %.1f to %.1f cm; D (Nernst-Hartley, the kernel's ions) %.3g m^2/s; h^2/D %.4g s\n",
			mean.m, cbar, r_top * 100, (r_top + h) * 100, d, tc);
	std::printf("the kernel's at 65.64 %% (saturated, 25 C): %.4f g/mL (Stage 508 holds it to 1.918)\n", brine_at(65.64 / 34.36 / SALT_KG).rho * 1e-3);
	const double sb = sigma_at(0.5 * h, cbar);
	std::printf("sigma at the mean, mid-column: %.3f 1/m (sigma h %.3f); its rest exponent before the activity's factor %.3f 1/m\n", sb, sb * h, brine_at(mean.m).sigma1 * w2 * (r_top + 0.5 * h));
	const auto grid_sigma = [&](const std::vector<double> &share, std::vector<double> &s) {
		const double scale = cbar * P; // shares to mol/m^3: share * cbar h / (h / P)
		s.resize(P - 1);
		for (size_t i = 0; i + 1 < P; ++i) {
			s[i] = sigma_at((i + 1.0) * h / P, 0.5 * (share[i] + share[i + 1]) * scale);
		}
	};
	// the rest: the grid run long, against the ODE's (shot to the mean), Boltzmann's at sigma_b, and sigma growing with r
	Grid rest(h, d, grid_sigma);
	rest.run_to(6.0 * tc, 600);
	auto before = rest.share;
	rest.run_to(8.0 * tc, 200);
	std::printf("the grid's rest: moved %.1e (L1) from 6 to 8 h^2/D; top %.4f g/mL, foot %.4f\n", l1(before, rest.share), salt.at(salt.rho, rest.share.front() * cbar * P) * 1e-3,
			salt.at(salt.rho, rest.share.back() * cbar * P) * 1e-3);
	const auto ode = [&](double c_top, std::vector<double> &profile) { // RK4 in ln c, 8 steps a part
		const int steps = static_cast<int>(P) * 8;
		const double dz = h / steps;
		profile.assign(steps + 1, 0.0);
		double y = std::log(c_top);
		profile[0] = c_top;
		for (int i = 0; i < steps; ++i) {
			const double z = i * dz;
			const auto f = [&](double zz, double yy) { return sigma_at(zz, std::exp(yy)); };
			const double k1 = f(z, y), k2 = f(z + dz / 2, y + dz / 2 * k1), k3 = f(z + dz / 2, y + dz / 2 * k2), k4 = f(z + dz, y + dz * k3);
			y += dz / 6 * (k1 + 2 * k2 + 2 * k3 + k4);
			profile[i + 1] = std::exp(y);
		}
	};
	std::vector<double> prof;
	double lo = 0.5 * cbar, hi = cbar;
	for (int i = 0; i < 60; ++i) {
		const double mid = 0.5 * (lo + hi);
		ode(mid, prof);
		double sum = 0.0;
		for (size_t j = 0; j + 1 < prof.size(); ++j) {
			sum += 0.5 * (prof[j] + prof[j + 1]);
		}
		(sum / (prof.size() - 1) < cbar ? lo : hi) = mid;
	}
	ode(0.5 * (lo + hi), prof);
	std::vector<double> ode_shares(P, 0.0);
	for (size_t k = 0; k < P; ++k) { // Simpson's over each part's eight steps
		double sum = 0.0;
		for (int j = 0; j < 8; j += 2) {
			sum += prof[k * 8 + j] + 4 * prof[k * 8 + j + 1] + prof[k * 8 + j + 2];
		}
		ode_shares[k] = sum * (h / (P * 8)) / 3.0 / (cbar * h);
	}
	const auto boltz = shares_of([&](double z) { return rest_a0(sb, h) * std::exp(sb * (z - h)); }, h, h);
	const double sr = salt.at(salt.s, cbar) * w2; // sigma = sr r: c ~ e^(sr r^2 / 2)
	double norm = 0.0;
	for (int i = 0; i < 10000; ++i) {
		const double z = (i + 0.5) * h / 10000;
		norm += std::exp(sr * ((r_top + z) * (r_top + z) - (r_top + h) * (r_top + h)) / 2.0) * h / 10000;
	}
	const auto gauss = shares_of([&](double z) { return std::exp(sr * ((r_top + z) * (r_top + z) - (r_top + h) * (r_top + h)) / 2.0) / norm * h; }, h, h);
	{ // what the activity's factor does: the grid's rest with rest_exponents' sigma alone
		Grid raw(h, d, [&](const std::vector<double> &share, std::vector<double> &s) {
			s.resize(P - 1);
			for (size_t i = 0; i + 1 < P; ++i) {
				s[i] = salt.at(salt.raw, 0.5 * (share[i] + share[i + 1]) * cbar * P) * w2 * (r_top + (i + 1.0) * h / P);
			}
		});
		raw.run_to(8.0 * tc, 800);
		std::printf("with rest_exponents' sigma alone (no activity factor) the grid rests from %.4f to %.4f g/mL: the rise %.2f times the ODE's\n", salt.at(salt.rho, raw.share.front() * cbar * P) * 1e-3,
				salt.at(salt.rho, raw.share.back() * cbar * P) * 1e-3,
				(salt.at(salt.rho, raw.share.back() * cbar * P) - salt.at(salt.rho, raw.share.front() * cbar * P)) / (salt.at(salt.rho, rest.share.back() * cbar * P) - salt.at(salt.rho, rest.share.front() * cbar * P)));
	}
	const double depart = l1(rest.share, uniform());
	std::printf("\nrest, L1 against the grid's (the grid's own departure from uniform %.4f):\n| shape | parameters | L1 | over the departure |\n|---|---|---|---|\n", depart);
	std::printf("| Boltzmann at sigma_b (uniform sigma) | 1 | %.2e | %.3f |\n", l1(boltz, rest.share), l1(boltz, rest.share) / depart);
	std::printf("| sigma grows with r, s(c) at the mean (c ~ e^(s w^2 r^2 / 2)) | 1 | %.2e | %.3f |\n", l1(gauss, rest.share), l1(gauss, rest.share) / depart);
	std::printf("| the equilibrium ODE, the kernel's density and activity | 1 (its mass) + the salt's table | %.2e | %.3f |\n", l1(ode_shares, rest.share), l1(ode_shares, rest.share) / depart);

	// the transient: Galerkin against the grid (sigma from each part's own concentration, each call)
	std::printf("\ntransient, uniform start: the Galerkin projection on N Mason-Weaver modes of sigma_b (N parameters), ETD2RK\n");
	const std::vector<double> cs_taus = { 1e-3, 3e-3, 0.01, 0.03, 0.1, 0.3, 1.0, 3.0 };
	const std::vector<int> ns = { 1, 2, 3, 4, 5, 6, 8, 12, 16, 24, 32 };
	std::vector<std::vector<double>> grid_at, grid2_at;
	{
		Grid g(h, d, grid_sigma), g2(h, d, grid_sigma);
		for (double tau : cs_taus) {
			g.run_to(tau * tc, 400);
			g2.run_to(tau * tc, 100);
			grid_at.push_back(g.share);
			grid2_at.push_back(g2.share);
		}
	}
	std::vector<std::vector<double>> err(ns.size(), std::vector<double>(cs_taus.size()));
	double dt_check = 0.0;
	for (size_t j = 0; j < ns.size(); ++j) {
		for (int halve = 0; halve < (ns[j] == 8 ? 2 : 1); ++halve) {
			Galerkin gk(ns[j], sb, d, h, sigma_at, cbar);
			double t = 0.0;
			for (size_t i = 0; i < cs_taus.size(); ++i) {
				const double until = cs_taus[i] * tc, dt = std::min(until - t, 1e-4 * tc) / (halve ? 2.0 : 1.0);
				const int steps = static_cast<int>(std::ceil((until - t) / dt - 1e-9));
				for (int k = 0; k < steps; ++k) {
					gk.step((until - t) / steps);
				}
				t = until;
				const auto sh = shares_of([&](double z) { return gk.at(z); }, h, cbar * h);
				const double e = l1(sh, grid_at[i]);
				if (halve) {
					dt_check = std::max(dt_check, std::fabs(e - err[j][i]));
				} else {
					err[j][i] = e;
				}
			}
		}
	}
	std::printf("| t D/h^2 | grid's own (steps x4) | grid vs uniform |");
	for (int n : ns) {
		std::printf(" N=%d |", n);
	}
	std::printf(" least N <1%% | least N <3%% |\n|---|---|---|");
	for (size_t j = 0; j < ns.size() + 2; ++j) {
		std::printf("---|");
	}
	std::printf("\n");
	for (size_t i = 0; i < cs_taus.size(); ++i) {
		std::printf("| %g | %.1e | %.4f |", cs_taus[i], l1(grid_at[i], grid2_at[i]), l1(grid_at[i], uniform()));
		int n1 = -1, n3 = -1;
		for (size_t j = 0; j < ns.size(); ++j) {
			std::printf(" %.4f |", err[j][i]);
			if (n1 < 0 && err[j][i] < 0.01) {
				n1 = ns[j];
			}
			if (n3 < 0 && err[j][i] < 0.03) {
				n3 = ns[j];
			}
		}
		std::printf(" %d | %d |\n", n1, n3);
	}
	std::printf("the Galerkin's own steps halved (N 8): the L1 moves at most %.1e\n", dt_check);
	{ // the nonlinearity's own size: Mason-Weaver's linear series at sigma_b (no density read), N 8
		Galerkin lin(8, sb, d, h, [&](double, double) { return sb; }, cbar);
		double t = 0.0, worst = 0.0;
		for (size_t i = 0; i < cs_taus.size(); ++i) {
			const double until = cs_taus[i] * tc;
			const int steps = static_cast<int>(std::ceil((until - t) / (1e-4 * tc) - 1e-9));
			for (int k = 0; k < steps; ++k) {
				lin.step((until - t) / steps);
			}
			t = until;
			const double e = l1(shares_of([&](double z) { return lin.at(z); }, h, cbar * h), grid_at[i]);
			std::printf("linear Mason-Weaver at sigma_b, N 8, t %g: L1 %.1e\n", cs_taus[i], e);
			worst = std::max(worst, e);
		}
		std::printf("linear Mason-Weaver at sigma_b, N 8: at most %.1e against the nonlinear grid\n", worst);
	}
	// relative to the departure: the least N within 1 %, 3 % of the profile's structure, every time
	std::printf("over the grid's departure from uniform, by time: least N within 1 %%, within 3 %%:");
	for (size_t i = 0; i < cs_taus.size(); ++i) {
		int a = -1, b = -1;
		const double dep = l1(grid_at[i], uniform());
		for (size_t j = ns.size(); j-- > 0;) {
			a = err[j][i] < 0.01 * dep ? ns[j] : a;
			b = err[j][i] < 0.03 * dep ? ns[j] : b;
		}
		std::printf(" t %g: %d, %d (N 32 %.1e);", cs_taus[i], a, b, err.back()[i] / dep);
	}
	std::printf("\n");
	for (double lim : { 0.01, 0.03 }) {
		int least = -1;
		for (size_t j = 0; j < ns.size() && least < 0; ++j) {
			bool ok = true;
			for (size_t i = 0; i < cs_taus.size(); ++i) {
				ok = ok && err[j][i] < lim * l1(grid_at[i], uniform());
			}
			least = ok ? ns[j] : -1;
		}
		std::printf("least N within %.0f %% of the grid's departure from uniform at every time: %d\n", lim * 100, least);
	}

	// 3. caesium chloride's stop: from the grid's rest, the field off (diffusion alone: cosines are exact modes)
	{
		Grid s(h, d, [](const std::vector<double> &, std::vector<double> &x) { x.assign(P - 1, 0.0); });
		s.share = rest.share;
		const Cosines cs(rest.share, h, d, 64);
		std::printf("\nspin, then stop: from the grid's rest, the field off; cosines\n| t D/h^2 | grid vs uniform | N=1 | N=2 | N=3 | N=4 | N=6 | N=8 |\n|---|---|---|---|---|---|---|---|\n");
		for (double tau : cs_taus) {
			s.run_to(tau * tc, 400);
			std::printf("| %g | %.4f |", tau, l1(s.share, uniform()));
			for (int n : { 1, 2, 3, 4, 6, 8 }) {
				std::printf(" %.4f |", l1(cs.shares(n, tau * tc), s.share));
			}
			std::printf("\n");
		}
	}

	// ---- 4. cost of a step
	std::printf("\n## cost of a step (the least of seven runs; this machine, -O2)\n");
	{
		Grid g(h, d, grid_sigma);
		const double one = 1e-6 * tc; // (one sub-step of carry's)
		const double carry_us = best_us([&] { lamm::carry(g.share, g.path, d, one); }, 2000);
		std::vector<double> sg(P - 1);
		const double sig_us = best_us([&] { grid_sigma(g.share, sg); }, 2000);
		const CellState b = brine(mean.m);
		volatile double sink = 0.0;
		const double kernel_us = best_us(
				[&] {
					double rho = 0.0;
					liquid_density(table, b, T25, rho);
					sink = sink + rest_exponents(table, b, T25, 1e-3, 1.0)[0] + activity(table, b, builtin::caesium_ion) + rho;
				},
				200);
		std::printf("grid, 512 parts: lamm::carry %.2f us a sub-step (two Thomas solves; a call takes 1 + D sigma dt / (2 parts) sub-steps)\n", carry_us);
		std::printf("grid's sigma from its parts: %.2f us from the salt's table (511 gaps); the kernel's own per part (liquid_density, rest_exponents, activity): %.2f us, so %.0f us for 512 parts\n", sig_us, kernel_us,
				kernel_us * 512);
		for (int n : { 4, 8, 16, 32 }) {
			Galerkin gk(n, sb, d, h, sigma_at, cbar);
			const double us = best_us([&] { gk.step(1e-4 * tc); }, n > 16 ? 200 : 1000);
			std::printf("Galerkin N %d: %.2f us a step (ETD2RK: two evaluations at %zu points; %zu sigma reads, or %.0f us were each the kernel's)\n", n, us, gk.nq, 2 * gk.nq, 2.0 * gk.nq * kernel_us);
		}
		for (int n : { 8, 32, 128 }) {
			std::vector<double> a(n, 1.0), f(n);
			for (int i = 0; i < n; ++i) {
				f[i] = std::exp(-1e-3 * i * i);
			}
			const double adv = best_us(
					[&] {
						for (int i = 0; i < n; ++i) {
							a[i] *= f[i];
						}
					},
					100000);
			std::vector<double> mat(static_cast<size_t>(n) * P, 0.5), out(P);
			const double read = best_us(
					[&] {
						for (size_t k = 0; k < P; ++k) {
							double s = 0.0;
							for (int i = 0; i < n; ++i) {
								s += mat[k * n + i] * a[i];
							}
							out[k] = s;
						}
						sink = sink + out[P / 2];
					},
					2000);
			std::printf("Mason-Weaver series N %d (dilute, exact in time): %.3f us a step; reading all 512 shares from it %.2f us (a stored matrix)\n", n, adv, read);
		}
		std::printf("(sink %g)\n", static_cast<double>(sink) * 0.0);
	}
	return 0;
}
