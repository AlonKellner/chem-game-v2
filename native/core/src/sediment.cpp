#include "chem/sediment.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>

// (Stage 1041, GAME_SPEC §6 "Cells and profiles") The shapes a field-ordered layer's species stand in: the forms measured
// against Stage 546's 512-part grid in tools/research/sedimentation_shapes.cpp (docs/TDD_1041_FIELD_PROFILE.md "Shapes
// against the grid"), each held to BOUND, nothing fitted.
namespace chem::sediment {

// (Stage 1041) The complementary error function and its scaled form: fdlibm's s_erf.c (its notice in math.cpp), its
// rational approximations on [0, 0.84375), [0.84375, 1.25), [1.25, 1/0.35) and [1/0.35, 28), exp the core's own
namespace {

constexpr double ERX = 8.45062911510467529297e-01;
constexpr double PP[5] = { 1.28379167095512558561e-01, -3.25042107247001499370e-01, -2.84817495755985104766e-02, -5.77027029648944159157e-03, -2.37630166566501626084e-05 };
constexpr double QQ[5] = { 3.97917223959155352819e-01, 6.50222499887672944485e-02, 5.08130628187576562776e-03, 1.32494738004321644526e-04, -3.96022827877536812320e-06 };
constexpr double PA[7] = { -2.36211856075265944077e-03, 4.14856118683748331666e-01, -3.72207876035701323847e-01, 3.18346619901161753674e-01, -1.10894694282396677476e-01, 3.54783043256182359371e-02, -2.16637559486879084300e-03 };
constexpr double QA[6] = { 1.06420880400844228286e-01, 5.40397917702171048937e-01, 7.18286544141962662868e-02, 1.26171219808761642112e-01, 1.36370839120290507362e-02, 1.19844998467991074170e-02 };
constexpr double RA[8] = { -9.86494403484714822705e-03, -6.93858572707181764372e-01, -1.05586262253232909814e+01, -6.23753324503260060396e+01, -1.62396669462573470355e+02, -1.84605092906711035994e+02, -8.12874355063065934246e+01, -9.81432934416914548592e+00 };
constexpr double SA[8] = { 1.96512716674392571292e+01, 1.37657754143519042600e+02, 4.34565877475229228821e+02, 6.45387271733267880336e+02, 4.29008140027567833386e+02, 1.08635005541779435134e+02, 6.57024977031928170135e+00, -6.04244152148580987438e-02 };
constexpr double RB[7] = { -9.86494292470009928597e-03, -7.99283237680523006574e-01, -1.77579549177547519889e+01, -1.60636384855821916062e+02, -6.37566443368389627722e+02, -1.02509513161107724954e+03, -4.83519191608651397019e+02 };
constexpr double SB[7] = { 3.03380607434824582924e+01, 3.25792512996573918826e+02, 1.53672958608443695994e+03, 3.19985821950859553908e+03, 2.55305040643316442583e+03, 4.74528541206955367215e+02, -2.24409524465858183362e+01 };

// x with the low 32 bits of its significand cleared (s_erf.c's SET_LOW_WORD(z, 0))
double high_word(double x) {
	return std::bit_cast<double>(std::bit_cast<uint64_t>(x) & 0xffffffff00000000ull);
}

// erfc(x) e^(x^2) for x >= 1.25, as -0.5625 + R/S over x: the tail's form, whose e^(-x^2) is taken out
double tail_over(double x, double &r_over_s) {
	const double s = 1.0 / (x * x);
	double r = 0.0, q = 0.0;
	if (x < 1.0 / 0.35) {
		r = RA[0] + s * (RA[1] + s * (RA[2] + s * (RA[3] + s * (RA[4] + s * (RA[5] + s * (RA[6] + s * RA[7]))))));
		q = 1.0 + s * (SA[0] + s * (SA[1] + s * (SA[2] + s * (SA[3] + s * (SA[4] + s * (SA[5] + s * (SA[6] + s * SA[7])))))));
	} else {
		r = RB[0] + s * (RB[1] + s * (RB[2] + s * (RB[3] + s * (RB[4] + s * (RB[5] + s * RB[6])))));
		q = 1.0 + s * (SB[0] + s * (SB[1] + s * (SB[2] + s * (SB[3] + s * (SB[4] + s * (SB[5] + s * SB[6]))))));
	}
	r_over_s = r / q;
	return r_over_s;
}

} // namespace

double erfc(double x) {
	if (x != x) {
		return x;
	}
	const double ax = std::fabs(x);
	if (ax < 0.84375) {
		if (ax < 1.3877787807814457e-17) { // 2^-56
			return 1.0 - x;
		}
		const double z = x * x;
		const double r = PP[0] + z * (PP[1] + z * (PP[2] + z * (PP[3] + z * PP[4])));
		const double s = 1.0 + z * (QQ[0] + z * (QQ[1] + z * (QQ[2] + z * (QQ[3] + z * QQ[4]))));
		const double y = r / s;
		if (x < 0.25) {
			return 1.0 - (x + x * y);
		}
		return 0.5 - (x * y + (x - 0.5));
	}
	if (ax < 1.25) {
		const double s = ax - 1.0;
		const double p = PA[0] + s * (PA[1] + s * (PA[2] + s * (PA[3] + s * (PA[4] + s * (PA[5] + s * PA[6])))));
		const double q = 1.0 + s * (QA[0] + s * (QA[1] + s * (QA[2] + s * (QA[3] + s * (QA[4] + s * QA[5])))));
		return x >= 0.0 ? 1.0 - ERX - p / q : 1.0 + (ERX + p / q);
	}
	if (ax < 28.0) {
		if (x < -6.0) {
			return 2.0;
		}
		double rs = 0.0;
		tail_over(ax, rs);
		const double z = high_word(ax);
		const double r = exp(-z * z - 0.5625) * exp((z - ax) * (z + ax) + rs);
		return x > 0.0 ? r / ax : 2.0 - r / ax;
	}
	return x > 0.0 ? 0.0 : 2.0;
}

double erfcx(double x) {
	if (x < 1.25) {
		return exp(x * x) * erfc(x); // (x under nought: e^(x^2) erfc(x) grows as 2 e^(x^2): overflows past 26.6)
	}
	if (x < 28.0) {
		double rs = 0.0;
		tail_over(x, rs);
		return exp(-0.5625 + rs) / x;
	}
	const double s = 1.0 / (x * x);
	return (1.0 - s * (0.5 - s * (0.75 - s * 1.875))) * 0.56418958354775628695 / x; // (1/sqrt(pi): the asymptotic series)
}

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double BOLTZMANN = 1.380649e-23; // J/K (SI's, exact)
constexpr double LN_HUGE = 700.0; // (e^700: past it a double overflows)

// (e^x - 1) / x, its series near nought
double grown(double x) {
	if (std::fabs(x) < 1e-6) {
		return 1.0 + 0.5 * x;
	}
	return (exp(x) - 1.0) / x;
}

// ln((e^x - 1) / x) for any x, no overflow
double ln_grown(double x) {
	if (x > 30.0) {
		return x - log(x) + log(1.0 - exp(-x));
	}
	return log(grown(x));
}

// the half-line's profile (Laplace's): a wall at x = 0, uniform 1 at t = 0, drifting u (m/s, + away from the wall)
double half_line(double x, double t, double u, double d) {
	if (!(t > 0.0) || !(d > 0.0)) {
		return 1.0;
	}
	const double r = 2.0 * std::sqrt(d * t), ym = (x - u * t) / r, yp = (x + u * t) / r;
	const double gauss = exp(-ym * ym);
	const double e = yp > 0.0 ? erfcx(yp) * gauss : exp(u * x / d) * erfc(yp);
	return 1.0 - 0.5 * erfc(ym) + (0.5 + u * x / (2.0 * d) + u * u * t / (2.0 * d)) * e - u * std::sqrt(t / (PI * d)) * gauss;
}

// the floor's exponential e^(-sigma x), sigma > 0, let diffuse against the closed floor (its image's) `t` on
double floor_image(double x, double t, double sigma, double d) {
	if (!(t > 0.0) || !(d > 0.0)) {
		return exp(-sigma * x);
	}
	const double r = 2.0 * std::sqrt(d * t), a = sigma * std::sqrt(d * t), g = exp(-x * x / (r * r));
	const double y1 = a - x / r, y2 = a + x / r;
	const double t1 = y1 > 0.0 ? erfcx(y1) * g : exp(a * a - sigma * x) * erfc(y1);
	return 0.5 * (t1 + erfcx(y2) * g);
}

// Mason and Weaver's term n from uniform at `age`, at z, and its L1 bound over the layer
struct Term {
	double k = 0.0, kk = 0.0, scale = 0.0; // k, k^2 + b^2, 4 b k / (h kk^2)
};
Term term(double sigma, double h, int n) {
	const double b = 0.5 * sigma, k = n * PI / h, kk = k * k + b * b;
	return Term{ k, kk, 4.0 * b * k / (h * kk * kk) };
}

} // namespace

const std::array<double, PARTS> GAUSS_X = { -0.9602898564975363, -0.7966664774136267, -0.5255324099163290, -0.1834346424956498,
	0.1834346424956498, 0.5255324099163290, 0.7966664774136267, 0.9602898564975363 };
const std::array<double, PARTS> GAUSS_W = { 0.1012285362903763, 0.2223810344533745, 0.3137066458778873, 0.3626837833783620,
	0.3626837833783620, 0.3137066458778873, 0.2223810344533745, 0.1012285362903763 };

double rest(double sigma, double h, double z) {
	if (!(h > 0.0)) {
		return 1.0;
	}
	z = std::clamp(z, 0.0, h);
	const double a = sigma * h;
	if (std::fabs(a) < 1e-6) {
		return 1.0 + sigma * (0.5 * h - z);
	}
	if (!(std::fabs(a) < SPAN_MOST)) {
		return 1.0;
	}
	return a * exp(-sigma * z) / (1.0 - exp(-a));
}

double structure(double sigma, double h) {
	const double a = sigma * h;
	if (!(h > 0.0) || std::fabs(a) < 1e-9) {
		return std::fabs(a) / 4.0;
	}
	if (!(std::fabs(a) < SPAN_MOST)) {
		return 2.0;
	}
	// rest - 1 is nought at z* = ln(a / (1 - e^(-a))) / sigma: twice what lies under z* past uniform
	const double lead = a / (1.0 - exp(-a)), z = log(lead) / sigma;
	return std::fabs(2.0 * ((1.0 - exp(-sigma * z)) / (1.0 - exp(-a)) - z / h));
}

double series_tail(const Series &s, int from) {
	double sum = 0.0;
	const double b = 0.5 * s.sigma, bh = b * s.h;
	// the envelope's means over the layer: e^(b (h - z)) and e^(-b z)
	const double ln_m1 = ln_grown(bh), ln_m2 = ln_grown(-bh);
	for (int n = std::max(from, 1); n <= MOST_MODES; ++n) {
		const Term t = term(s.sigma, s.h, n);
		const double fade = s.d * t.kk * s.age;
		const double ln_c = log(std::fabs(t.scale) * std::sqrt(t.kk) + 1e-300) - fade;
		if (ln_c + std::max(ln_m1, ln_m2) < -LN_HUGE) {
			break;
		}
		sum += exp(std::min(ln_c + ln_m1, LN_HUGE)) + exp(std::min(ln_c + ln_m2, LN_HUGE));
	}
	return sum;
}

Series series(double sigma, double d, double h, double age, double stretch, double widening) {
	Series s{ sigma, d, h, age, false, true, 0 };
	if (!(h > 0.0) || !(age > 0.0) || !(d > 0.0) || !(std::fabs(sigma * h) < SPAN_MOST)) {
		return s;
	}
	s.uniform = false;
	if (d * age / (h * h) < EARLY) {
		s.early = true;
		if ((stretch != 0.0 || widening != 0.0) && sigma != 0.0) {
			// (u its speed at the middle, down; the end it leaves the top where it sinks, the floor where it rises)
			const double u = d * sigma, speed = std::fabs(u), g = u * stretch, gt = g * age, dir = u > 0.0 ? 1.0 : -1.0;
			const double leave_u = speed * (1.0 - dir * 0.5 * stretch * h);
			s.rotor = true;
			s.arrive_u = speed * (1.0 + dir * 0.5 * stretch * h);
			s.reach = std::fabs(gt) > 1e-12 ? leave_u * expm1(gt) / g : leave_u * age;
			s.spread_t = std::fabs(gt) > 1e-12 ? expm1(2.0 * gt) / (2.0 * g) : age;
			s.plateau = exp(-(g + u * widening) * age);
			// the end it comes to holds what the rest lost: its area's integrals (A = e^(widening (depth - h / 2))), by the
			// distance from the end it leaves
			const double lam = dir * widening; // (d ln A / d distance from the end it leaves)
			const auto area = [&](double a, double b) { // A over [a, b] of that distance
				return std::fabs(lam) > 1e-12 ? (exp(lam * (b - 0.5 * h)) - exp(lam * (a - 0.5 * h))) / lam : b - a;
			};
			const double reached = std::min(s.reach, h), came = exp(lam * 0.5 * h) * s.arrive_u * age;
			s.share = came > 0.0 ? std::max((area(0.0, h) - s.plateau * area(reached, h)) / came, 0.0) : 1.0;
		}
		return s;
	}
	// N by the bound: the terms' bounds, the tail from the last, the least N whose tail is under it
	std::vector<double> bound;
	const double b = 0.5 * sigma, bh = b * h, ln_m1 = ln_grown(bh), ln_m2 = ln_grown(-bh);
	for (int n = 1; n <= MOST_MODES; ++n) {
		const Term t = term(sigma, h, n);
		const double ln_c = log(std::fabs(t.scale) * std::sqrt(t.kk) + 1e-300) - d * t.kk * age;
		if (ln_c + std::max(ln_m1, ln_m2) < -LN_HUGE) {
			break;
		}
		bound.push_back(exp(std::min(ln_c + ln_m1, LN_HUGE)) + exp(std::min(ln_c + ln_m2, LN_HUGE)));
	}
	double tail = 0.0;
	int n = static_cast<int>(bound.size());
	// (of the profile's own structure, where it is under one: the rest's, or while it forms what has moved, 2 sigma D t / h)
	const double most = BOUND * std::min({ 1.0, structure(sigma, h), 2.0 * std::fabs(sigma) * d * age / h });
	while (n > 0 && tail + bound[static_cast<size_t>(n - 1)] <= most) {
		tail += bound[static_cast<size_t>(n - 1)];
		--n;
	}
	s.modes = n;
	return s;
}

double Series::at(double z) const {
	if (uniform) {
		return 1.0;
	}
	z = std::clamp(z, 0.0, h);
	if (early && rotor) {
		const double leave = sigma > 0.0 ? h - z : z; // (from the end it leaves)
		const double p = plateau * half_line(leave, spread_t, reach / spread_t, d) + share * (half_line(h - leave, age, -arrive_u, d) - 1.0);
		return p > 0.0 ? p : 0.0;
	}
	if (early) {
		const double u = d * sigma, p = half_line(h - z, age, u, d) + half_line(z, age, -u, d) - 1.0;
		return p > 0.0 ? p : 0.0;
	}
	double p = rest(sigma, h, z);
	const double b = 0.5 * sigma;
	for (int n = 1; n <= modes; ++n) {
		const Term t = term(sigma, h, n);
		const double fade = d * t.kk * age;
		// A_n e^(-lambda t) e^(-b z) = scale ((-1)^n e^(b (h - z) - lambda t) - e^(-b z - lambda t)): exponents joined (no overflow)
		const double shape = t.k * cos(t.k * z) - b * sin(t.k * z);
		p += t.scale * ((n % 2 == 0 ? 1.0 : -1.0) * exp(std::min(b * (h - z) - fade, LN_HUGE)) - exp(std::min(-b * z - fade, LN_HUGE))) * shape;
	}
	return p > 0.0 ? p : 0.0;
}

Relaxing image(double held, double d, double h, double t) {
	Relaxing r;
	r.d = d;
	r.h = h;
	r.t = t;
	r.image = true;
	r.held_sigma = held;
	return r;
}

Relaxing relax(std::function<double(double)> start, double start_steep, double sigma, double d, double h, double t) {
	Relaxing r{ sigma, d, h, t, {}, false, 0.0, {}, 0.0, 0.0 };
	if (!(h > 0.0) || !(d > 0.0) || !(std::fabs(sigma * h) < SPAN_MOST)) {
		return r;
	}
	if (d * t / (h * h) < EARLY_RELAX) {
		// young: the start, its flux at each end (f' by a step of a ten-thousandth of the layer, one-sided)
		const double dz = 1e-4 * h, f0 = start(0.0), fh = start(h);
		r.g_floor = (start(dz) - f0) / dz + sigma * (f0 - 1.0); // (the departure's flux: uniform's is this field's series')
		r.g_top = (fh - start(h - dz)) / dz + sigma * (fh - 1.0);
		r.start = std::move(start);
		return r;
	}
	// the start less uniform, at panels that resolve its steepness and this field's (an e-fold over two at most)
	const int panels = std::clamp(static_cast<int>(std::ceil(std::max(std::fabs(start_steep), std::fabs(sigma)) * h / 2.0)), 8, 64);
	const double width = h / panels, b = 0.5 * sigma;
	std::vector<double> z, w;
	double departs = 0.0; // the start's L1 from uniform
	for (int p = 0; p < panels; ++p) {
		for (int q = 0; q < PARTS; ++q) {
			const double at = (p + 0.5 + 0.5 * GAUSS_X[static_cast<size_t>(q)]) * width, off = start(at) - 1.0;
			z.push_back(at);
			// (start - 1) e^(b z): the weight e^(sigma z) on the mode's e^(-b z)
			w.push_back(0.5 * width * GAUSS_W[static_cast<size_t>(q)] * off * exp(std::min(b * at, LN_HUGE)));
			departs += 0.5 * width * GAUSS_W[static_cast<size_t>(q)] * std::fabs(off) / h;
		}
	}
	// N by the bound: each mode's projection, faded, times its L1 over the layer, the least N whose tail is under it
	const double env = exp(ln_grown(-b * h)); // the mean of e^(-b z)
	std::vector<double> bound;
	for (int n = 1; n <= PROJECTED; ++n) {
		const double k = n * PI / h, kk = k * k + b * b, fade = d * kk * t;
		if (fade > LN_HUGE) {
			break;
		}
		double sum = 0.0;
		for (size_t i = 0; i < z.size(); ++i) {
			sum += w[i] * (k * cos(k * z[i]) - b * sin(k * z[i]));
		}
		const double bn = sum / (0.5 * h * kk) * exp(-fade);
		r.b.push_back(bn);
		bound.push_back(std::fabs(bn) * std::sqrt(kk) * env);
	}
	double tail = 0.0;
	size_t n = bound.size();
	const double most = BOUND * std::min(1.0, departs);
	while (n > 0 && tail + bound[n - 1] <= most) {
		tail += bound[n - 1];
		--n;
	}
	r.b.resize(n);
	return r;
}

Relaxing let_go(const Series &held, double sigma, double t) {
	const double h = held.h, d = held.d, until = h * h / (72.0 * (d > 0.0 ? d : 1.0)); // (sqrt(2 D t) = h / 6)
	if (!(h > 0.0) || !(d > 0.0) || !held.early || held.uniform) {
		return Relaxing{ sigma, d, h, t, {}, false, 0.0, {}, 0.0, 0.0 };
	}
	Relaxing r{ sigma, d, h, std::min(t, until), {}, false, 0.0, {}, 0.0, 0.0 };
	r.letting = true;
	r.held = held;
	if (t <= until) {
		return r;
	}
	return relax([r](double z) { return r.at(z) + 1.0; }, 64.0 / h, sigma, d, h, t - until);
}

double Relaxing::at(double z) const {
	if (!(h > 0.0)) {
		return 0.0;
	}
	z = std::clamp(z, 0.0, h);
	if (letting) {
		const Series &s = held;
		const double speed = std::fabs(s.d * s.sigma);
		const double reach = s.rotor ? s.reach : speed * s.age, spread = s.rotor ? s.spread_t : s.age;
		const double plateau = s.rotor ? s.plateau : 1.0, share = s.rotor ? s.share : 1.0, arrive = s.rotor ? s.arrive_u : speed;
		const double leave = s.sigma > 0.0 ? h - z : z, later = spread + t;
		const double sa = arrive / d, pile = share * arrive * s.age; // (what its pile holds, concentration times length)
		return plateau * half_line(leave, later, reach / later, d) + (sa > 0.0 ? pile * sa * floor_image(h - leave, t, sa, d) : 0.0) - 1.0;
	}
	if (start) {
		// (young) the start less uniform, moved by D t (f'' + sigma f') inside, each end's flux let go into its wall
		const double dz = 1e-4 * h, lo = std::max(z - dz, 0.0), hi = std::min(z + dz, h), mid = 0.5 * (lo + hi), f = start(z);
		const double fl = start(lo), fm = start(mid), fh = start(hi), step = 0.5 * (hi - lo);
		const double slope = (fh - fl) / (hi - lo), bend = (fh - 2.0 * fm + fl) / (step * step);
		const double r = 2.0 * std::sqrt(d * t);
		const auto ierfc = [](double x) { return exp(-x * x) / std::sqrt(PI) - x * erfc(x); };
		return f - 1.0 + d * t * (bend + sigma * slope) + (r > 0.0 ? g_floor * r * ierfc(z / r) - g_top * r * ierfc((h - z) / r) : 0.0);
	}
	if (image) {
		// a rest of held_sigma let go at no field: Boltzmann's amplitude times the floor's (or, rising, the surface's) image
		const double s = std::fabs(held_sigma), x = held_sigma >= 0.0 ? z : h - z, a = s * h;
		const double amplitude = a / (1.0 - exp(-a));
		return amplitude * floor_image(x, t, s, d) - 1.0;
	}
	const double half = 0.5 * sigma, decay = exp(std::min(-half * z, LN_HUGE));
	double sum = 0.0;
	for (size_t i = 0; i < b.size(); ++i) {
		const double k = static_cast<double>(i + 1) * PI / h;
		sum += b[i] * (k * cos(k * z) - half * sin(k * z));
	}
	return decay * sum;
}

namespace {

double norm0(double sb, double h) {
	return std::fabs(sb * h) < 1e-9 ? h : (1.0 - exp(-sb * h)) / sb;
}
double norm_m(double sb, double h, int m) {
	const double k = m * PI / h;
	return 0.5 * h * (1.0 + sb * sb / (4.0 * k * k));
}
double psi(double sb, double h, int m, double y) {
	if (m == 0) {
		return exp(sb * (y - h));
	}
	const double k = m * PI / h;
	return exp(0.5 * sb * (y - h)) * (cos(k * y) + sb / (2.0 * k) * sin(k * y));
}
// psi_m's slope
double psi_slope(double sb, double h, int m, double y) {
	if (m == 0) {
		return sb * exp(sb * (y - h));
	}
	const double k = m * PI / h;
	return exp(0.5 * sb * (y - h)) * (sb * cos(k * y) + (sb * sb / (4.0 * k) - k) * sin(k * y));
}
// x of a x = b by Gauss's elimination with partial pivoting (a n by n, row by row; a and b used up)
void solve(std::vector<double> &a, std::vector<double> &b, int n) {
	for (int c = 0; c < n; ++c) {
		int best = c;
		for (int r = c + 1; r < n; ++r) {
			if (std::fabs(a[static_cast<size_t>(r * n + c)]) > std::fabs(a[static_cast<size_t>(best * n + c)])) {
				best = r;
			}
		}
		if (best != c) {
			for (int j = 0; j < n; ++j) {
				std::swap(a[static_cast<size_t>(c * n + j)], a[static_cast<size_t>(best * n + j)]);
			}
			std::swap(b[static_cast<size_t>(c)], b[static_cast<size_t>(best)]);
		}
		const double pivot = a[static_cast<size_t>(c * n + c)];
		if (pivot == 0.0) {
			continue;
		}
		for (int r = c + 1; r < n; ++r) {
			const double f = a[static_cast<size_t>(r * n + c)] / pivot;
			if (f == 0.0) {
				continue;
			}
			for (int j = c; j < n; ++j) {
				a[static_cast<size_t>(r * n + j)] -= f * a[static_cast<size_t>(c * n + j)];
			}
			b[static_cast<size_t>(r)] -= f * b[static_cast<size_t>(c)];
		}
	}
	for (int r = n - 1; r >= 0; --r) {
		double v = b[static_cast<size_t>(r)];
		for (int j = r + 1; j < n; ++j) {
			v -= a[static_cast<size_t>(r * n + j)] * b[static_cast<size_t>(j)];
		}
		const double pivot = a[static_cast<size_t>(r * n + r)];
		b[static_cast<size_t>(r)] = pivot != 0.0 ? v / pivot : 0.0;
	}
}
// the test function's slope, (w psi_m)', w = e^(-sb (y - h))
double tested(double sb, double h, int m, double y) {
	const double k = m * PI / h;
	return -exp(-0.5 * sb * (y - h)) * (k + sb * sb / (4.0 * k)) * sin(k * y);
}

} // namespace

double Galerkin::at(double down) const {
	if (a.empty() || !(h > 0.0)) {
		return 1.0;
	}
	down = std::clamp(down, 0.0, h);
	double p = 0.0;
	for (size_t m = 0; m < a.size(); ++m) {
		p += a[m] * psi(sb, h, static_cast<int>(m), down);
	}
	return p > 0.0 ? p : 0.0;
}

Galerkin galerkin_uniform(double sb, double h, int n) {
	Galerkin g{ sb, h, std::vector<double>(static_cast<size_t>(std::max(n, 1)), 0.0) };
	g.a[0] = h / norm0(sb, h);
	for (int m = 1; m < n; ++m) {
		const double k = m * PI / h, q = sb * sb / 4.0 + k * k;
		g.a[static_cast<size_t>(m)] = sb * (exp(0.5 * sb * h) - (m % 2 == 0 ? 1.0 : -1.0)) / q / norm_m(sb, h, m);
	}
	return g;
}

Galerkin galerkin_of(double sb, double h, int n, const std::function<double(double)> &p_down) {
	Galerkin g{ sb, h, std::vector<double>(static_cast<size_t>(std::max(n, 1)), 0.0) };
	g.a[0] = h / norm0(sb, h); // (the mean is 1: the modes' means are nought)
	constexpr int PANELS = 16;
	const double width = h / PANELS;
	for (int p = 0; p < PANELS; ++p) {
		for (int q = 0; q < PARTS; ++q) {
			const double y = (p + 0.5 + 0.5 * GAUSS_X[static_cast<size_t>(q)]) * width, wq = 0.5 * width * GAUSS_W[static_cast<size_t>(q)];
			const double value = p_down(y) * exp(-sb * (y - h));
			for (int m = 1; m < n; ++m) {
				g.a[static_cast<size_t>(m)] += wq * value * psi(sb, h, m, y);
			}
		}
	}
	for (int m = 1; m < n; ++m) {
		g.a[static_cast<size_t>(m)] /= norm_m(sb, h, m);
	}
	return g;
}

namespace {

// (Stage 1041) In a section that varies: M a' = -K a, M_ij = int A chi_i psi_j, K_ij = int A chi_i' d (psi_j' - sigma
// psi_j), chi_0 = 1 (its row of K nought: what it holds kept), chi_m = w psi_m; Alexander's SDIRK2 (gamma 1 - 1/sqrt 2)
// on each part's sigma, frozen at the part's start
void galerkin_step_in(Galerkin &g, double d, double dt, const Sigma &sigma, const Section &section) {
	const int n = static_cast<int>(g.a.size());
	const double sb = g.sb, h = g.h;
	const int panels = std::max(8, (n + 1) / 2);
	const size_t nq = static_cast<size_t>(panels) * PARTS, un = static_cast<size_t>(n);
	std::vector<double> yq(nq), wq(nq), area(nq), basis(nq * un), slope(nq * un), test(nq * un), tslope(nq * un);
	for (int p = 0; p < panels; ++p) {
		for (int i = 0; i < PARTS; ++i) {
			const size_t q = static_cast<size_t>(p) * PARTS + static_cast<size_t>(i);
			const double y = (p + 0.5 + 0.5 * GAUSS_X[static_cast<size_t>(i)]) * h / panels;
			yq[q] = y;
			wq[q] = 0.5 * GAUSS_W[static_cast<size_t>(i)] * h / panels;
			area[q] = std::max(section(y), 0.0);
			for (int m = 0; m < n; ++m) {
				const size_t at = q * un + static_cast<size_t>(m);
				basis[at] = psi(sb, h, m, y);
				slope[at] = psi_slope(sb, h, m, y);
				test[at] = m == 0 ? 1.0 : exp(-sb * (y - h)) * basis[at];
				tslope[at] = m == 0 ? 0.0 : tested(sb, h, m, y);
			}
		}
	}
	std::vector<double> mass(un * un, 0.0);
	for (size_t q = 0; q < nq; ++q) {
		const double aw = area[q] * wq[q];
		for (size_t i = 0; i < un; ++i) {
			for (size_t j = 0; j < un; ++j) {
				mass[i * un + j] += aw * test[q * un + i] * basis[q * un + j];
			}
		}
	}
	const double lam1 = d * (PI * PI / (h * h) + sb * sb / 4.0);
	const int parts = std::clamp(static_cast<int>(std::ceil(2.0 * dt * lam1)), 1, 64);
	const double tau = dt / parts, gamma = 1.0 - 0.70710678118654752440;
	std::vector<double> stiff(un * un), lhs, rhs, y1;
	for (int s = 0; s < parts; ++s) {
		stiff.assign(un * un, 0.0);
		for (size_t q = 0; q < nq; ++q) {
			double p = 0.0;
			for (size_t m = 0; m < un; ++m) {
				p += basis[q * un + m] * g.a[m];
			}
			const double sq = sigma(yq[q], p > 0.0 ? p : 0.0), aw = area[q] * wq[q] * d;
			for (size_t i = 1; i < un; ++i) {
				const double ti = aw * tslope[q * un + i];
				for (size_t j = 0; j < un; ++j) {
					stiff[i * un + j] += ti * (slope[q * un + j] - sq * basis[q * un + j]);
				}
			}
		}
		std::vector<double> ma(un, 0.0);
		for (size_t i = 0; i < un; ++i) {
			for (size_t j = 0; j < un; ++j) {
				ma[i] += mass[i * un + j] * g.a[j];
			}
		}
		const auto system = [&] {
			lhs = mass;
			for (size_t k = 0; k < un * un; ++k) {
				lhs[k] += gamma * tau * stiff[k];
			}
		};
		system();
		y1 = ma;
		solve(lhs, y1, n);
		system();
		rhs = ma;
		for (size_t i = 0; i < un; ++i) {
			for (size_t j = 0; j < un; ++j) {
				rhs[i] -= (1.0 - gamma) * tau * stiff[i * un + j] * y1[j];
			}
		}
		solve(lhs, rhs, n);
		g.a = rhs;
	}
}

} // namespace

void galerkin_step(Galerkin &g, double d, double dt, const Sigma &sigma, const Section &section) {
	const int n = static_cast<int>(g.a.size());
	if (n < 2 || !(dt > 0.0) || !(d > 0.0) || !(g.h > 0.0)) {
		return;
	}
	if (section) {
		galerkin_step_in(g, d, dt, sigma, section);
		return;
	}
	const double sb = g.sb, h = g.h;
	const int panels = std::max(2, (n + 1) / 2);
	const size_t nq = static_cast<size_t>(panels) * PARTS;
	std::vector<double> yq(nq), basis(nq * static_cast<size_t>(n)), slope(nq * static_cast<size_t>(n), 0.0), lam(static_cast<size_t>(n), 0.0);
	for (int m = 1; m < n; ++m) {
		const double k = m * PI / h;
		lam[static_cast<size_t>(m)] = d * (k * k + sb * sb / 4.0);
	}
	for (int p = 0; p < panels; ++p) {
		for (int i = 0; i < PARTS; ++i) {
			const size_t q = static_cast<size_t>(p) * PARTS + static_cast<size_t>(i);
			const double y = (p + 0.5 + 0.5 * GAUSS_X[static_cast<size_t>(i)]) * h / panels, wq = 0.5 * GAUSS_W[static_cast<size_t>(i)] * h / panels;
			yq[q] = y;
			for (int m = 0; m < n; ++m) {
				basis[q * static_cast<size_t>(n) + static_cast<size_t>(m)] = psi(sb, h, m, y);
				if (m > 0) {
					slope[q * static_cast<size_t>(n) + static_cast<size_t>(m)] = wq * d / norm_m(sb, h, m) * tested(sb, h, m, y);
				}
			}
		}
	}
	// da_m/dt = -lambda_m a_m + d / N_m int (w psi_m)' (sigma(y, p) - sb) p dy: the ends' flux nought weakly, the mean exactly
	const auto rhs = [&](const std::vector<double> &x, std::vector<double> &f) {
		f.assign(static_cast<size_t>(n), 0.0);
		for (size_t q = 0; q < nq; ++q) {
			double p = 0.0;
			for (int m = 0; m < n; ++m) {
				p += basis[q * static_cast<size_t>(n) + static_cast<size_t>(m)] * x[static_cast<size_t>(m)];
			}
			const double gq = (sigma(yq[q], p) - sb) * p;
			for (int m = 1; m < n; ++m) {
				f[static_cast<size_t>(m)] += slope[q * static_cast<size_t>(n) + static_cast<size_t>(m)] * gq;
			}
		}
	};
	const int parts = std::clamp(static_cast<int>(std::ceil(dt * lam[1] / 2.0)), 1, 64);
	const double step = dt / parts;
	std::vector<double> f0, f1, as;
	for (int s = 0; s < parts; ++s) {
		rhs(g.a, f0);
		as = g.a;
		for (int m = 1; m < n; ++m) {
			const double z = -lam[static_cast<size_t>(m)] * step, e = exp(z), p1 = std::fabs(z) < 1e-8 ? 1.0 : (e - 1.0) / z;
			as[static_cast<size_t>(m)] = e * g.a[static_cast<size_t>(m)] + step * p1 * f0[static_cast<size_t>(m)];
		}
		rhs(as, f1);
		for (int m = 1; m < n; ++m) {
			const double z = -lam[static_cast<size_t>(m)] * step, p2 = std::fabs(z) < 1e-4 ? 0.5 + z / 6.0 : (exp(z) - 1.0 - z) / (z * z);
			as[static_cast<size_t>(m)] += step * p2 * (f1[static_cast<size_t>(m)] - f0[static_cast<size_t>(m)]);
		}
		g.a = as;
	}
}

double galerkin_structure(const Galerkin &g) {
	double sum = 0.0;
	constexpr int PANELS = 8;
	for (int p = 0; p < PANELS; ++p) {
		for (int q = 0; q < PARTS; ++q) {
			sum += 0.5 * GAUSS_W[static_cast<size_t>(q)] / PANELS * std::fabs(g.at((p + 0.5 + 0.5 * GAUSS_X[static_cast<size_t>(q)]) * g.h / PANELS) - 1.0);
		}
	}
	return sum;
}

int galerkin_trim(Galerkin &g) {
	const double env = exp(ln_grown(-0.5 * g.sb * g.h)); // the mean of e^(sb (y - h) / 2) over the layer
	const double most = 0.1 * BOUND * std::min(1.0, galerkin_structure(g));
	double tail = 0.0;
	while (g.a.size() > 1) {
		const int m = static_cast<int>(g.a.size()) - 1;
		const double k = m * PI / g.h, l1 = std::fabs(g.a.back()) * std::sqrt(1.0 + g.sb * g.sb / (4.0 * k * k)) * env;
		if (tail + l1 > most) {
			break;
		}
		tail += l1;
		g.a.pop_back();
	}
	return static_cast<int>(g.a.size());
}

int galerkin_fit(Galerkin &g) {
	const size_t was = g.a.size();
	galerkin_trim(g);
	if (g.a.size() == was && was >= 2 && was < static_cast<size_t>(MOST_GALERKIN)) {
		g.a.resize(std::min(was + 2, static_cast<size_t>(MOST_GALERKIN)), 0.0);
	}
	return static_cast<int>(g.a.size());
}

Rest equilibrium(double h, const Sigma &sigma) {
	Rest r{ h, std::vector<double>(RESTS + 1, 0.0) };
	if (!(h > 0.0)) {
		return r;
	}
	const double dy = h / RESTS;
	const double s0 = sigma(0.5 * h, 1.0);
	double top = std::fabs(s0 * h) < 1e-9 ? 0.0 : log(1.0 / grown(s0 * h)); // Boltzmann's at the top, the first guess
	for (int round = 0; round < 8; ++round) {
		// d ln p / dy = sigma(y, p) by Runge and Kutta's fourth order, then its mean by Simpson's
		double ln = top;
		r.ln_p[0] = ln;
		for (int j = 0; j < RESTS; ++j) {
			const double y = j * dy;
			const double k1 = sigma(y, exp(ln)), k2 = sigma(y + 0.5 * dy, exp(ln + 0.5 * dy * k1)), k3 = sigma(y + 0.5 * dy, exp(ln + 0.5 * dy * k2));
			const double k4 = sigma(y + dy, exp(ln + dy * k3));
			ln += dy / 6.0 * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
			r.ln_p[static_cast<size_t>(j + 1)] = ln;
		}
		double mean = 0.0;
		for (int j = 0; j <= RESTS; ++j) {
			mean += (j == 0 || j == RESTS ? 1.0 : (j % 2 == 1 ? 4.0 : 2.0)) * exp(r.ln_p[static_cast<size_t>(j)]);
		}
		mean *= dy / 3.0 / h;
		top -= log(mean);
	}
	// its last round's profile moved to the mean found
	double ln = top;
	r.ln_p[0] = ln;
	for (int j = 0; j < RESTS; ++j) {
		const double y = j * dy;
		const double k1 = sigma(y, exp(ln)), k2 = sigma(y + 0.5 * dy, exp(ln + 0.5 * dy * k1)), k3 = sigma(y + 0.5 * dy, exp(ln + 0.5 * dy * k2));
		const double k4 = sigma(y + dy, exp(ln + dy * k3));
		ln += dy / 6.0 * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
		r.ln_p[static_cast<size_t>(j + 1)] = ln;
	}
	return r;
}

double Rest::at(double down) const {
	if (ln_p.size() < 2 || !(h > 0.0)) {
		return 1.0;
	}
	const double at = std::clamp(down / h, 0.0, 1.0) * RESTS;
	const auto j = std::min(static_cast<size_t>(at), static_cast<size_t>(RESTS - 1));
	const double f = at - static_cast<double>(j);
	return exp(ln_p[j] + f * (ln_p[j + 1] - ln_p[j]));
}

Band band(const std::function<double(double)> &rho, double h, double own, double particle_m3, double field, double kelvin, double amount) {
	Band out;
	out.amount = amount;
	if (!(h > 0.0)) {
		out.at = Band::At::Floor;
		return out;
	}
	std::vector<double> r(RESTS + 1);
	for (int j = 0; j <= RESTS; ++j) {
		r[static_cast<size_t>(j)] = rho(h * j / RESTS);
	}
	if (own >= r[0]) {
		out.at = Band::At::Floor;
		return out;
	}
	for (int j = 0; j < RESTS; ++j) {
		const double lo = r[static_cast<size_t>(j)], hi = r[static_cast<size_t>(j + 1)];
		if (own <= lo && own > hi) {
			const double dz = h / RESTS, f = (lo - own) / (lo - hi), slope = (lo - hi) / dz;
			out.centre = (j + f) * dz;
			out.width = particle_m3 > 0.0 && field > 0.0 && kelvin > 0.0 ? std::sqrt(BOLTZMANN * kelvin / (particle_m3 * slope * field)) : 0.0;
			return out;
		}
	}
	out.at = Band::At::Surface;
	out.centre = h;
	return out;
}

} // namespace chem::sediment
