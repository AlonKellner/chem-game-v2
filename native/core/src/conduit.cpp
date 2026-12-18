// (Stage 89, GAME_SPEC §6, Flow between vessels) A conduit's flow law: chem/conduit.hpp.
#include "chem/conduit.hpp"

#include "chem/math.hpp"
#include "chem/thermo.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cmath>
#include <limits>

namespace chem {
namespace {

constexpr double PI = 3.14159265358979323846;

double area(const Piece &p) {
	return 0.25 * PI * p.bore * p.bore;
}

// x^n for a whole n >= 0, by squaring
double power(double x, int n) {
	double out = 1.0;
	for (double square = x; n > 0; n >>= 1, square *= square) {
		if ((n & 1) != 0) {
			out *= square;
		}
	}
	return out;
}

// (a^n + b^n)^(1/n) for a, b >= 0: the larger, a little more where they are near
double joined(double a, double b, double n) {
	const double high = std::max(a, b), low = std::min(a, b);
	if (!(high > 0.0)) {
		return 0.0;
	}
	const double ratio = low / high;
	if (ratio < 1e-3) {
		return high;
	}
	// (Stage 132) a whole exponent (Churchill's 12) by squaring: a third of a tube's closure went to its pow
	const int whole = static_cast<int>(n);
	const double u = static_cast<double>(whole) == n && whole > 0 ? power(ratio, whole) : pow(ratio, n);
	if (u < 1e-5) {
		// (1 + u)^(1/n) by its series to u^3 (the next term under 1e-21 here)
		const double k = 1.0 / n;
		return high * (1.0 + u * k * (1.0 + u * (k - 1.0) / 2.0 * (1.0 + u * (k - 2.0) / 3.0)));
	}
	return high * pow(1.0 + u, 1.0 / n);
}

} // namespace

bool good(const Conduit &conduit) {
	if (conduit.count < 0 || conduit.count > MAX_PIECES) {
		return false;
	}
	for (int i = 0; i < conduit.count; ++i) {
		const Piece &p = conduit.pieces[static_cast<size_t>(i)];
		if (!(p.bore > 0.0) || !(p.length > 0.0) || p.bore - p.bore != 0.0 || p.length - p.length != 0.0) {
			return false;
		}
	}
	return true;
}

double friction_factor(double reynolds) {
	const FlowLaw &law = builtin_flow();
	if (!(reynolds > 0.0)) {
		return std::numeric_limits<double>::infinity();
	}
	const double laminar = law.laminar * law.laminar / reynolds; // 64 / Re
	if (reynolds < 100.0) {
		return laminar; // (Churchill's other terms are nothing here: under 1e-13 of it)
	}
	const int n = static_cast<int>(law.power), join = static_cast<int>(law.join);
	const double a = power(law.log * log(1.0 / pow(law.smooth / reynolds, law.smooth_power)), n);
	const double b = power(law.transition / reynolds, n);
	const double sum = a + b; // (A + B)^(-3/2) below
	return law.laminar * pow(power(law.laminar / reynolds, join) + 1.0 / (sum * std::sqrt(sum)), 1.0 / law.join);
}

double entrance_drop(double x) {
	const FlowLaw &law = builtin_flow();
	return x > 0.0 ? 4.0 * law.developed * x + entrance_excess(x) : 0.0;
}

double entrance_excess(double x) {
	const FlowLaw &law = builtin_flow();
	if (!(x > 0.0)) {
		return 0.0;
	}
	const double thin = 4.0 * law.entrance * std::sqrt(x); // the boundary layer's: 13.76 sqrt(x)
	const double developed = 4.0 * law.developed * x; // 64 x
	const double short_share = law.c / (x * x + law.c); // (c / x^2) / (1 + c / x^2)
	return (thin - developed) * short_share + law.excess * (1.0 - short_share);
}

double conduit_drive(const Conduit &conduit, double rate, double viscosity, bool back) {
	if (conduit.count <= 0 || !(rate > 0.0) || !(viscosity > 0.0)) {
		return 0.0;
	}
	const FlowLaw &law = builtin_flow();
	const int n = conduit.count;
	const auto piece = [&](int i) -> const Piece & { return conduit.pieces[static_cast<size_t>(back ? n - 1 - i : i)]; };
	double sum = 0.0;
	for (int i = 0; i < n; ++i) {
		const Piece &p = piece(i);
		const double a = area(p), head = rate * rate / (2.0 * a * a);
		const double reynolds = rate * p.bore / (a * viscosity), slender = p.length / p.bore;
		// entered through a contraction (from a vessel: all of it), left through an expansion (into a vessel: all)
		const double before = i > 0 ? area(piece(i - 1)) : std::numeric_limits<double>::infinity();
		const double after = i + 1 < n ? area(piece(i + 1)) : std::numeric_limits<double>::infinity();
		const double contraction = before > a ? law.contraction * (1.0 - a / before) : 0.0;
		const double widening = after > a ? (1.0 - a / after) * (1.0 - a / after) : 0.0;
		// Poiseuille's drop, and over it the entrance: attached (Shah's excess) or separated (the contraction's loss, and
		// what the friction has over Poiseuille's once it is turbulent)
		const double poiseuille = law.laminar * law.laminar / reynolds;
		const double attached = entrance_excess(slender / reynolds);
		const double separated = contraction + std::max(friction_factor(reynolds) - poiseuille, 0.0) * slender;
		sum += head * (poiseuille * slender + joined(attached, separated, law.join) + widening);
	}
	return sum;
}

namespace {

// The root of takes(rate) = drive for a law rising with the rate, from `hi`, a rate no lower than the root (where
// the law's least drop at a rate already takes the drive): down by quarters to a bracket, then regula falsi
// (Illinois'). From below: never more than the law passes.
template <class Takes>
double rising_root(const Takes &takes, double drive, double hi);

} // namespace

double conduit_rate(const Conduit &conduit, double drive, double viscosity, bool back, double give) {
	if (conduit.count <= 0 || !(drive > 0.0) || !(viscosity > 0.0) || drive - drive != 0.0 || !(give >= 0.0)) {
		return 0.0;
	}
	const auto takes = [&](double rate) { return conduit_drive(conduit, rate, viscosity, back) + give * rate; };
	// no more than Poiseuille's through every piece (the law's least drop at a rate: 32 m L mu / (A D^2) a piece)
	double poiseuille = 0.0;
	for (int i = 0; i < conduit.count; ++i) {
		const Piece &p = conduit.pieces[static_cast<size_t>(i)];
		poiseuille += 32.0 * p.length * viscosity / (area(p) * p.bore * p.bore);
	}
	return rising_root(takes, drive, drive / (poiseuille + give));
}

namespace {

template <class Takes>
double rising_root(const Takes &takes, double drive, double hi) {
	double f_hi = takes(hi) - drive;
	if (!(f_hi > 0.0)) {
		return hi;
	}
	double lo = hi, f_lo = f_hi;
	// (Stage 132) where the law takes at least in proportion to the rate (its drop a rate rising with the rate, as
	// Poiseuille's, an entrance's and a turbulent friction's do), the rate the drive would be at that proportion is
	// under the root: tried first, kept only if it is (else down by quarters as before)
	const double below = hi * drive / (f_hi + drive);
	if (below > 0.0 && below < hi) {
		const double f = takes(below) - drive;
		if (f == 0.0) {
			return below;
		}
		if (f > 0.0) {
			hi = below;
			f_hi = f;
			lo = below;
			f_lo = f;
		} else {
			lo = below;
			f_lo = f;
		}
	}
	for (int i = 0; i < 400 && f_lo > 0.0; ++i) {
		hi = lo;
		f_hi = f_lo;
		lo *= 0.25;
		f_lo = takes(lo) - drive;
	}
	if (f_lo > 0.0) {
		return 0.0;
	}
	// regula falsi (Illinois') between them
	int side = 0;
	for (int i = 0; i < 200 && hi - lo > 1e-14 * hi; ++i) {
		double middle = (lo * f_hi - hi * f_lo) / (f_hi - f_lo);
		if (!(middle > lo && middle < hi)) {
			middle = 0.5 * (lo + hi);
		}
		const double f = takes(middle) - drive;
		if (f == 0.0) {
			return middle;
		}
		if (f > 0.0) {
			hi = middle;
			f_hi = f;
			f_lo *= side == 1 ? 0.5 : 1.0;
			side = 1;
		} else {
			lo = middle;
			f_lo = f;
			f_hi *= side == -1 ? 0.5 : 1.0;
			side = -1;
		}
	}
	return lo; // (from below: never more than the law passes)
}

// the bore's section, and Poiseuille's slope of a stretch: rho dP per kg/s, 32 L mu / (A D^2)
double section(double bore) {
	return 0.25 * PI * bore * bore;
}

double least_slope(const Stretch &s, double viscosity) {
	return 32.0 * (s.to - s.from) * viscosity / (section(s.bore) * s.bore * s.bore);
}

// what holds a flow at no length: the inlet's contraction and the outlet's head, in heads
double ends_heads(const Stretch &s) {
	return (s.from > 0.0 ? 0.0 : builtin_flow().contraction) + (s.out ? 1.0 : 0.0);
}

bool good(const Stretch &s) {
	return s.bore > 0.0 && s.from >= 0.0 && s.to >= s.from && s.to - s.to == 0.0;
}

} // namespace

double dean_ratio(double dean) {
	const FlowLaw &law = builtin_flow();
	if (!(dean > law.dean_onset)) {
		return 1.0;
	}
	// 1 / C = 1 - (1 - (11.6 / De)^0.45)^(1 / 0.45)
	const double inner = 1.0 - pow(law.dean_onset / dean, law.dean_power);
	return 1.0 / (1.0 - pow(inner, 1.0 / law.dean_power));
}

namespace {

// (Stage 571) Churchill's turbulent sum at a Reynolds number, (A^n + B^n): friction_factor's and a turn's, the same
// operations in the same order, so a stretch works it out once for all its turns
double churchill_sum(double reynolds) {
	const FlowLaw &law = builtin_flow();
	const int n = static_cast<int>(law.power);
	return power(law.log * log(1.0 / pow(law.smooth / reynolds, law.smooth_power)), n) + power(law.transition / reynolds, n);
}

// curved_friction with the straight pipe's friction at its Reynolds number given, and its Churchill sum, or NaN: worked
// out here where a turn is turbulent, and kept in `sum`
double curved_with(double reynolds, double curvature, double straight, double &sum) {
	const FlowLaw &law = builtin_flow();
	if (!(reynolds > 0.0) || !(curvature > 0.0)) {
		return straight;
	}
	const double laminar = law.laminar * law.laminar / reynolds * dean_ratio(reynolds * std::sqrt(curvature));
	// turbulent: Ito's ratio on the straight pipe's turbulent friction alone (Churchill's without its laminar term:
	// nothing below the transition, so a slow flow is never read as turbulent)
	const double x = reynolds * curvature * curvature;
	double turbulent = 0.0;
	if (x > law.curved_onset && reynolds >= 100.0) {
		if (sum != sum) {
			sum = churchill_sum(reynolds);
		}
		const double fall = pow(x, -law.curved_power);
		turbulent = law.laminar * pow(1.0 / (sum * std::sqrt(sum)), 1.0 / law.join) * std::max((law.curved + law.curved_slope * fall) / (law.curved_straight * fall), 1.0);
	}
	return std::max(straight, std::max(laminar, turbulent));
}

double turn_heads_with(double bore, double radius, double length, double reynolds, double straight, double &sum) {
	if (!(bore > 0.0) || !(radius > 0.0) || !(length > 0.0) || !(reynolds > 0.0)) {
		return 0.0;
	}
	return std::max(curved_with(reynolds, 0.5 * bore / radius, straight, sum) - straight, 0.0) * length / bore;
}

} // namespace

double curved_friction(double reynolds, double curvature) {
	double sum = std::numeric_limits<double>::quiet_NaN();
	return curved_with(reynolds, curvature, friction_factor(reynolds), sum);
}

double turn_heads(double bore, double radius, double length, double reynolds) {
	double sum = std::numeric_limits<double>::quiet_NaN();
	return turn_heads_with(bore, radius, length, reynolds, reynolds > 0.0 ? friction_factor(reynolds) : 0.0, sum);
}

namespace {

// tube_heads with the friction factor at its Reynolds number given (Stage 132: a stretch's two ends share it)
double heads_with(double bore, double distance, double reynolds, double friction) {
	const FlowLaw &law = builtin_flow();
	if (!(bore > 0.0) || !(reynolds > 0.0) || !(distance >= 0.0)) {
		return 0.0;
	}
	const double slender = distance / bore;
	const double poiseuille = law.laminar * law.laminar / reynolds;
	const double attached = entrance_excess(slender / reynolds);
	const double separated = law.contraction + std::max(friction - poiseuille, 0.0) * slender;
	return poiseuille * slender + joined(attached, separated, law.join);
}

} // namespace

double tube_heads(double bore, double distance, double reynolds) {
	return reynolds > 0.0 ? heads_with(bore, distance, reynolds, friction_factor(reynolds)) : 0.0;
}

double stretch_drive(const Stretch &s, double rate, double viscosity) {
	if (!good(s) || !(rate > 0.0) || !(viscosity > 0.0)) {
		return 0.0;
	}
	const double a = section(s.bore), head = rate * rate / (2.0 * a * a);
	const double reynolds = rate * s.bore / (a * viscosity);
	const double friction = friction_factor(reynolds);
	double heads = std::max(heads_with(s.bore, s.to, reynolds, friction) - (s.from > 0.0 ? heads_with(s.bore, s.from, reynolds, friction) : 0.0), 0.0);
	double sum = std::numeric_limits<double>::quiet_NaN(); // (Stage 571) Churchill's sum, once for all the turns
	for (const Turn &t : s.turns) {
		heads += turn_heads_with(s.bore, t.radius, t.length, reynolds, friction, sum);
	}
	return head * (heads + (s.out ? 1.0 : 0.0));
}

static double stretch_rate_solved(const Stretch &s, double drive, double viscosity, double give) {
	if (!good(s) || !(drive > 0.0) || !(viscosity > 0.0) || drive - drive != 0.0 || !(give >= 0.0)) {
		return 0.0;
	}
	const auto takes = [&](double rate) { return stretch_drive(s, rate, viscosity) + give * rate; };
	const double slope = least_slope(s, viscosity) + give;
	if (slope > 0.0) {
		return rising_root(takes, drive, drive / slope);
	}
	// no length and no give: its ends alone hold it, m^2 k / (2 A^2) = drive
	const double k = ends_heads(s);
	return k > 0.0 ? rising_root(takes, drive, 1.000001 * section(s.bore) * std::sqrt(2.0 * drive / k)) : 0.0;
}

double stretch_gas_rate(const Stretch &s, double from, double to, double kelvin, double molar_mass, double gamma, double viscosity) {
	if (!(from > to) || !(to >= 0.0) || !(kelvin > 0.0) || !(molar_mass > 0.0) || !(gamma > 1.0) || !good(s)) {
		return 0.0;
	}
	const double rate = stretch_rate(s, molar_mass * (from * from - to * to) / (2.0 * GAS_CONSTANT * kelvin), viscosity);
	const double choked = section(s.bore) * from * std::sqrt(gamma * molar_mass / (GAS_CONSTANT * kelvin)) * pow(2.0 / (gamma + 1.0), (gamma + 1.0) / (2.0 * (gamma - 1.0)));
	return rate > 0.0 ? std::min(rate, choked) : 0.0;
}

static double interface_rate_solved(const Stretch &a, double density_a, double viscosity_a, const Stretch &b, double density_b, double viscosity_b, double drive, double give) {
	if (!good(a) || !good(b) || !(drive > 0.0) || drive - drive != 0.0 || !(give >= 0.0) || !(density_a > 0.0) || !(density_b > 0.0) || !(viscosity_a > 0.0) ||
			!(viscosity_b > 0.0)) {
		return 0.0;
	}
	const auto takes = [&](double q) {
		return stretch_drive(a, density_a * q, viscosity_a) / density_a + stretch_drive(b, density_b * q, viscosity_b) / density_b + give * q;
	};
	// (Poiseuille's through both: Pa per m^3/s)
	const double slope = least_slope(a, viscosity_a) + least_slope(b, viscosity_b) + give;
	if (slope > 0.0) {
		return rising_root(takes, drive, drive / slope);
	}
	// no length and no give: the ends alone hold it, (rho_a k_a / (2 A_a^2) + rho_b k_b / (2 A_b^2)) q^2 = drive
	const double k = ends_heads(a) * density_a / (2.0 * section(a.bore) * section(a.bore)) + ends_heads(b) * density_b / (2.0 * section(b.bore) * section(b.bore));
	return k > 0.0 ? rising_root(takes, drive, 1.000001 * std::sqrt(drive / k)) : 0.0;
}

// (Stage 132) The roots above, kept: a closure's Newton takes its slopes a node at a time, and every crossing and
// interface away from that node is asked again exactly as it was (a thermometer's: a third of its rate roots). A
// root is a pure function of its arguments, so one kept by every bit of them is the one it would find again: a small
// table on each thread, a slot by the arguments' hash, overwritten as it goes.
namespace {

struct RootKey {
	static constexpr size_t WORDS = 48;
	std::array<uint64_t, WORDS> w{};
	size_t n = 0;
	bool ok = true;
	void add(double x) {
		if (n < WORDS) {
			w[n++] = std::bit_cast<uint64_t>(x);
		} else {
			ok = false;
		}
	}
	void add(const Stretch &s) {
		add(s.bore);
		add(s.from);
		add(s.to);
		add(s.out ? 1.0 : 0.0);
		add(static_cast<double>(s.turns.size()));
		for (const Turn &t : s.turns) {
			add(t.radius);
			add(t.length);
		}
	}
};

template <class Solve>
double kept_root(const RootKey &key, const Solve &solve) {
	if (!key.ok) {
		return solve();
	}
	struct Slot {
		RootKey key;
		double value = 0.0;
	};
	static constexpr size_t SLOTS = 64;
	thread_local std::array<Slot, SLOTS> slots;
	uint64_t hash = 1469598103934665603ull;
	for (size_t i = 0; i < key.n; ++i) {
		hash = (hash ^ key.w[i]) * 1099511628211ull;
		hash ^= hash >> 29;
	}
	Slot &slot = slots[hash % SLOTS];
	if (slot.key.n == key.n && std::equal(key.w.begin(), key.w.begin() + static_cast<std::ptrdiff_t>(key.n), slot.key.w.begin())) {
		return slot.value;
	}
	const double value = solve();
	slot.key = key;
	slot.value = value;
	return value;
}

} // namespace

double stretch_rate(const Stretch &s, double drive, double viscosity, double give) {
	RootKey key;
	key.add(0.0); // (which root)
	key.add(s);
	key.add(drive);
	key.add(viscosity);
	key.add(give);
	return kept_root(key, [&] { return stretch_rate_solved(s, drive, viscosity, give); });
}

double interface_rate(const Stretch &a, double density_a, double viscosity_a, const Stretch &b, double density_b, double viscosity_b, double drive, double give) {
	RootKey key;
	key.add(1.0);
	key.add(a);
	key.add(density_a);
	key.add(viscosity_a);
	key.add(b);
	key.add(density_b);
	key.add(viscosity_b);
	key.add(drive);
	key.add(give);
	return kept_root(key, [&] { return interface_rate_solved(a, density_a, viscosity_a, b, density_b, viscosity_b, drive, give); });
}

double liquid_rate(const Conduit &conduit, double from, double to, double density, double viscosity, bool back, double give) {
	if (!(from > to) || !(density > 0.0)) {
		return 0.0;
	}
	return conduit_rate(conduit, density * (from - to), viscosity, back, give);
}

double gas_rate(const Conduit &conduit, double from, double to, double kelvin, double molar_mass, double gamma, double viscosity, bool back) {
	if (!(from > to) || !(to >= 0.0) || !(kelvin > 0.0) || !(molar_mass > 0.0) || !(gamma > 1.0) || conduit.count <= 0) {
		return 0.0;
	}
	const double rate = conduit_rate(conduit, molar_mass * (from * from - to * to) / (2.0 * GAS_CONSTANT * kelvin), viscosity, back);
	double narrowest = std::numeric_limits<double>::infinity();
	for (int i = 0; i < conduit.count; ++i) {
		narrowest = std::min(narrowest, area(conduit.pieces[static_cast<size_t>(i)]));
	}
	const double choked = narrowest * from * std::sqrt(gamma * molar_mass / (GAS_CONSTANT * kelvin)) * pow(2.0 / (gamma + 1.0), (gamma + 1.0) / (2.0 * (gamma - 1.0)));
	return std::min(rate, choked);
}

// (Stage 98, GAME_SPEC §6, Tubes: the lighter passing the heavier)
double surface_tension(double kelvin) {
	const std::array<double, 4> &t = builtin_flow().tension; // B, b, mu, Tc
	const double tau = 1.0 - kelvin / t[3];
	return tau > 0.0 ? t[0] * pow(tau, t[2]) * (1.0 + t[1] * tau) : 0.0;
}

double bubble_froude(double eotvos, double reynolds) {
	if (!(eotvos > 0.0) || !(reynolds > 0.0)) {
		return 0.0;
	}
	const std::array<double, 13> &v = builtin_flow().viana;
	const auto logistic = [](double x, double a, double b, double c, double g) { return a / pow(1.0 + pow(x / b, c), g); };
	const double a = logistic(eotvos, v[0], v[1], v[2], v[3]), b = logistic(eotvos, v[4], v[5], v[6], v[7]), c = logistic(eotvos, v[8], v[9], v[10], v[11]);
	return logistic(reynolds, a, b, c, v[12] / c);
}

namespace {

constexpr double BUBBLE_PI = 3.14159265358979323846;

// the tube's angle from level, degrees, by its rise's sine
double bubble_degrees(double sine) {
	const double s = std::clamp(std::fabs(sine), 0.0, 1.0);
	return atan2(s, std::sqrt(1.0 - s * s)) * 180.0 / BUBBLE_PI;
}

} // namespace

double bubble_least(double sine) {
	const FlowLaw &law = builtin_flow();
	const double alpha = bubble_degrees(sine), off = (alpha - law.marcotte[1]) * BUBBLE_PI / 180.0;
	// (of the radius; the Eotvos number is the diameter's: four times it). Upright it is Bretherton's own
	const double aslant = law.marcotte[0] * (1.0 + law.marcotte[2] * off * off + law.marcotte[3] * off * off * off * off);
	return 4.0 * (alpha >= 90.0 - 1e-9 ? law.bubble_least : aslant);
}

double bubble_rise(double bore, double sine, double density, double lighter, double viscosity, double tension) {
	if (!(bore > 0.0) || !(density > lighter) || !(lighter >= 0.0) || !(viscosity > 0.0) || !(tension > 0.0) || !(std::fabs(sine) > 0.0)) {
		return 0.0;
	}
	const FlowLaw &law = builtin_flow();
	const double g = STANDARD_GRAVITY; // (Stage 420: what joins vessels)
	const double eotvos = g * density * bore * bore / tension, least = bubble_least(sine);
	if (!(eotvos > least)) {
		return 0.0; // (surface tension holds it)
	}
	const double x = (eotvos - least) / law.bubble_fade, fade = 1.0 - exp(-x * x);
	const double reynolds = std::sqrt(bore * bore * bore * g * (density - lighter) * density) / viscosity;
	// Zukoski's part for the angle: his curve between its points, in w = Fr sqrt 2
	const double alpha = bubble_degrees(sine);
	const std::array<double, 20> &curve = law.zukoski;
	double part = curve[1];
	for (size_t k = 0; k + 3 < curve.size(); k += 2) {
		if (alpha >= curve[k]) {
			const double share = std::clamp((alpha - curve[k]) / (curve[k + 2] - curve[k]), 0.0, 1.0);
			part = curve[k + 1] + share * (curve[k + 3] - curve[k + 1]);
		}
	}
	double froude = bubble_froude(eotvos, reynolds) + part / std::sqrt(2.0);
	if (alpha < law.zukoski_from) {
		froude *= alpha / law.zukoski_from; // (toward level: a closed tube, nothing drives it)
	}
	return froude > 0.0 ? fade * froude * std::sqrt(g * bore * (density - lighter) / density) : 0.0;
}

} // namespace chem
