// A vessel's wall as a profile (GAME_SPEC §6 "The wall", Stage 591)
#include "lab/wall_profile.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

namespace lab::walls {

namespace {

using chem::portable::exp;
using Piece = Profile::Piece;

// sinh(m x) / m and (cosh(m x) - 1) / m^2, each exact as m x goes to nought (x and x^2 / 2 at m 0)
double shm(double m, double x) {
	const double y = m * x;
	if (std::fabs(y) < 1e-4) {
		return x * (1.0 + y * y / 6.0);
	}
	return (exp(y) - exp(-y)) / 2.0 / m;
}
double chm(double m, double x) {
	const double y = m * x;
	if (std::fabs(y) < 1e-4) {
		return x * x / 2.0 * (1.0 + y * y / 12.0);
	}
	return ((exp(y) + exp(-y)) / 2.0 - 1.0) / (m * m);
}
// tanh(m L) / m (L at m 0) and 1 / cosh(m L), neither overflowing however long the stretch
double tanh_over_m(double m, double l) {
	const double y = m * l;
	if (y < 1e-4) {
		return l * (1.0 - y * y / 3.0);
	}
	return chem::portable::tanh(y) / m;
}
double sech(double y) {
	const double e = exp(-y);
	return 2.0 * e / (1.0 + e * e);
}
double along_of(const Piece &p) { return p.along > 0.0 ? p.along : 1e-300; }

// the pieces' ends from their foot at `foot_k` (K): from the brim down each junction's heat up the glass against its
// temperature, F = Y T + Z (the brim's F nought), then up from the foot
void solve(std::vector<Piece> &pieces, double foot_k) {
	const size_t n = pieces.size();
	std::vector<double> y(n + 1, 0.0), z(n + 1, 0.0); // at each piece's foot (i) and the brim (n)
	for (size_t i = n; i-- > 0;) {
		const Piece &p = pieces[i];
		const double top_y = y[i + 1], top_z = z[i + 1] + top_y * p.far; // (in theta = T - T_far)
		const double t = tanh_over_m(p.m, p.length), c = sech(p.m * p.length), k = along_of(p);
		const double under = 1.0 + top_y * t / k;
		y[i] = (top_y + p.exchange * t) / under;
		// (a source with nowhere to go but along: what it adds to the heat up the glass, and to the fall of T)
		const double q = p.src * k, l = p.length;
		z[i] = (top_z * c - q * l - top_y * p.src * l * l / 2.0) / under - y[i] * p.far;
	}
	double foot = foot_k;
	for (size_t i = 0; i < n; ++i) {
		Piece &p = pieces[i];
		p.theta0 = foot - p.far;
		p.flux0 = y[i] * foot + z[i];
		const double k = along_of(p);
		if (p.src != 0.0) {
			p.theta1 = p.theta0 - p.flux0 * p.length / k - p.src * p.length * p.length / 2.0;
		} else {
			const double top_y = y[i + 1], top_z = z[i + 1] + top_y * p.far;
			const double t = tanh_over_m(p.m, p.length), c = sech(p.m * p.length);
			p.theta1 = (p.theta0 * c - top_z * t / k) / (1.0 + top_y * t / k);
		}
		foot = p.far + p.theta1;
	}
}

const Piece &piece_at(const std::vector<Piece> &pieces, const std::vector<double> &ends, double s) {
	const auto it = std::upper_bound(ends.begin(), ends.end() - 1, s);
	const size_t i = it == ends.begin() ? 0 : std::min(static_cast<size_t>(it - ends.begin()) - 1, pieces.size() - 1);
	return pieces[i];
}

double value(const Piece &p, double x) {
	x = std::clamp(x, 0.0, p.length);
	const double ml = p.m * p.length;
	if (ml < 1.0) {
		return p.far + p.theta0 * (1.0 + p.m * p.m * chm(p.m, x)) - p.flux0 / along_of(p) * shm(p.m, x) - p.src * x * x / 2.0;
	}
	// as two decaying waves, one from either end: nothing grows past what a double holds
	const double e = exp(-ml), det = 1.0 - e * e;
	const double a = (p.theta0 - p.theta1 * e) / det, b = (p.theta1 - p.theta0 * e) / det;
	return p.far + a * exp(-p.m * x) + b * exp(-p.m * (p.length - x));
}

double flux(const Piece &p, double x) {
	x = std::clamp(x, 0.0, p.length);
	const double ml = p.m * p.length;
	if (ml < 1.0) {
		// F = -K theta', theta = theta0 cosh(m x) - F0/K sinh(m x)/m - src x^2 / 2
		return -p.along * p.theta0 * p.m * p.m * shm(p.m, x) + p.flux0 * (1.0 + p.m * p.m * chm(p.m, x)) + p.along * p.src * x;
	}
	const double e = exp(-ml), det = 1.0 - e * e;
	const double a = (p.theta0 - p.theta1 * e) / det, b = (p.theta1 - p.theta0 * e) / det;
	return -p.along * p.m * (-a * exp(-p.m * x) + b * exp(-p.m * (p.length - x)));
}

double integral_of(const Piece &p, double x0, double x1) {
	const double ml = p.m * p.length;
	double theta = 0.0;
	if (ml < 1.0) {
		theta = p.theta0 * (shm(p.m, x1) - shm(p.m, x0)) - p.flux0 / along_of(p) * (chm(p.m, x1) - chm(p.m, x0)) - p.src * (x1 * x1 * x1 - x0 * x0 * x0) / 6.0;
	} else {
		const double e = exp(-ml), det = 1.0 - e * e;
		const double a = (p.theta0 - p.theta1 * e) / det, b = (p.theta1 - p.theta0 * e) / det;
		theta = (a * (exp(-p.m * x0) - exp(-p.m * x1)) + b * (exp(-p.m * (p.length - x1)) - exp(-p.m * (p.length - x0)))) / p.m;
	}
	return theta + p.far * (x1 - x0);
}

// over a stretch, the integral of T, weighted by the glass's heat capacity or plain; and the capacity
double integral(const std::vector<Piece> &pieces, double from, double to, bool weighted) {
	double sum = 0.0;
	for (const Piece &p : pieces) {
		const double a = std::max(from, p.from), b = std::min(to, p.from + p.length);
		if (b > a) {
			sum += (weighted ? p.heat : 1.0) * integral_of(p, a - p.from, b - p.from);
		}
	}
	return sum;
}
double capacity(const std::vector<Piece> &pieces, double from, double to) {
	double sum = 0.0;
	for (const Piece &p : pieces) {
		const double a = std::max(from, p.from), b = std::min(to, p.from + p.length);
		sum += b > a ? p.heat * (b - a) : 0.0;
	}
	return sum;
}

// the pieces with a source of q_wet below the split and q_dry over it (W/m) and nothing else: their far the source
// over what they exchange, or, exchanging nothing, the source along
std::vector<Piece> sourced(std::vector<Piece> pieces, double split, double q_wet, double q_dry, bool keep_far) {
	for (Piece &p : pieces) {
		const double q = p.from < split ? q_wet : q_dry;
		const double far = keep_far ? p.far : 0.0;
		p.far = p.exchange > 0.0 ? far + q / p.exchange : far;
		p.src = p.exchange > 0.0 ? 0.0 : q / along_of(p);
	}
	return pieces;
}

} // namespace

Profile::Profile(std::vector<Segment> segments, double foot_k, double split, double wet_k, double dry_k) {
	// the segments as pieces, cut at the split so that no piece lies in both cells
	double s = 0.0;
	for (const Segment &g : segments) {
		if (!(g.length > 0.0)) {
			continue;
		}
		const double exchange = g.inside + g.outside;
		const double far = exchange > 0.0 ? (g.inside * g.inside_k + g.outside * g.outside_k) / exchange : 0.0;
		const double m = g.along > 0.0 && exchange > 0.0 ? std::sqrt(exchange / g.along) : 0.0;
		double from = s, left = g.length;
		if (split > from && split < from + left) {
			steady_.push_back(Piece{ from, split - from, g.along, exchange, far, g.heat, m });
			left -= split - from;
			from = split;
		}
		steady_.push_back(Piece{ from, left, g.along, exchange, far, g.heat, m });
		s += g.length;
	}
	ends_.reserve(steady_.size() + 1);
	for (const Piece &p : steady_) {
		ends_.push_back(p.from);
	}
	ends_.push_back(s);
	split_ = std::clamp(split, 0.0, s);
	if (steady_.empty()) {
		return;
	}
	solve(steady_, foot_k);
	// each cell's response to a source of one watt a metre in it alone (its foot held, nothing else given), and the
	// two sources that bring the cells' means to theirs
	std::vector<Piece> wet_one = sourced(steady_, split_, 1.0, 0.0, false), dry_one = sourced(steady_, split_, 0.0, 1.0, false);
	solve(wet_one, 0.0);
	solve(dry_one, 0.0);
	const double c_wet = capacity(steady_, 0.0, split_), c_dry = capacity(steady_, split_, s);
	const auto mean = [&](const std::vector<Piece> &p, bool wet) {
		const double c = wet ? c_wet : c_dry;
		return c > 0.0 ? (wet ? walls::integral(p, 0.0, split_, true) : walls::integral(p, split_, s, true)) / c : 0.0;
	};
	const double want_wet = c_wet > 0.0 ? wet_k - mean(steady_, true) : 0.0, want_dry = c_dry > 0.0 ? dry_k - mean(steady_, false) : 0.0;
	const double a = mean(wet_one, true), b = mean(dry_one, true), c = mean(wet_one, false), d = mean(dry_one, false);
	if (c_wet > 0.0 && c_dry > 0.0) {
		const double det = a * d - b * c;
		if (std::fabs(det) > 1e-300) {
			wet_q_ = (want_wet * d - b * want_dry) / det;
			dry_q_ = (a * want_dry - c * want_wet) / det;
		}
	} else if (c_wet > 0.0 && std::fabs(a) > 1e-300) {
		wet_q_ = want_wet / a;
	} else if (c_dry > 0.0 && std::fabs(d) > 1e-300) {
		dry_q_ = want_dry / d;
	}
	pieces_ = sourced(steady_, split_, wet_q_, dry_q_, true);
	solve(pieces_, foot_k);
}

double Profile::at(double s) const {
	if (pieces_.empty()) {
		return 0.0;
	}
	const Piece &p = piece_at(pieces_, ends_, s);
	return value(p, s - p.from);
}

double Profile::steady(double s) const {
	if (steady_.empty()) {
		return 0.0;
	}
	const Piece &p = piece_at(steady_, ends_, s);
	return value(p, s - p.from);
}

double Profile::integral(double from, double to) const { return walls::integral(pieces_, from, to, false); }

double Profile::mean(double from, double to) const {
	const double c = capacity(pieces_, from, to);
	return c > 0.0 ? walls::integral(pieces_, from, to, true) / c : at(from);
}

double Profile::steady_mean(double from, double to) const {
	const double c = capacity(steady_, from, to);
	return c > 0.0 ? walls::integral(steady_, from, to, true) / c : steady(from);
}

double Profile::heat(double s) const {
	if (pieces_.empty()) {
		return 0.0;
	}
	const Piece &p = piece_at(pieces_, ends_, s);
	return flux(p, s - p.from);
}

double Profile::steady_heat(double s) const {
	if (steady_.empty()) {
		return 0.0;
	}
	const Piece &p = piece_at(steady_, ends_, s);
	return flux(p, s - p.from);
}

std::string check_WP1(const std::function<double(double)> &at, const std::function<double(double)> &heat, const std::function<double(double, double)> &mean, double split,
		double length, double wet_k, double dry_k) {
	char out[200];
	if (split > 0.0 && std::fabs(mean(0.0, split) - wet_k) > 1e-9) {
		std::snprintf(out, sizeof out, "WP1: the wet wall's profile has a mean of %.9f K, its cell %.9f K", mean(0.0, split), wet_k);
		return out;
	}
	if (length > split && std::fabs(mean(split, length) - dry_k) > 1e-9) {
		std::snprintf(out, sizeof out, "WP1: the dry wall's profile has a mean of %.9f K, its cell %.9f K", mean(split, length), dry_k);
		return out;
	}
	// each side read at the split itself, straight from two points a picometre apart: a cell's own source may slope
	// its heat steeply (an empty crucible's millimetre of wet wall over a flame: some 1e4 W/m), a slope that is no step
	constexpr double EPS = 1e-12;
	const auto under_of = [&](const std::function<double(double)> &f) { return 2.0 * f(split - EPS) - f(split - 2.0 * EPS); };
	const auto over_of = [&](const std::function<double(double)> &f) { return 2.0 * f(split + EPS) - f(split + 2.0 * EPS); };
	if (split > 2.0 * EPS && length - split > 2.0 * EPS) {
		const double below = under_of(at), above = over_of(at);
		if (std::fabs(below - above) > 1e-6) {
			std::snprintf(out, sizeof out, "WP1: the profile parts at the split, %.9f K under it and %.9f K over it", below, above);
			return out;
		}
		const double under = under_of(heat), over = over_of(heat);
		if (std::fabs(under - over) > 1e-6 * std::max(std::fabs(under), std::fabs(over)) + 1e-12) {
			std::snprintf(out, sizeof out, "WP1: the heat along the glass parts at the split, %.9g W under it and %.9g W over it", under, over);
			return out;
		}
	}
	if (length > 0.0 && std::fabs(heat(length)) > 1e-9) {
		std::snprintf(out, sizeof out, "WP1: the brim passes %.9g W along the glass", heat(length));
		return out;
	}
	return "";
}

std::string check_WP1(const Profile &p, double wet_k, double dry_k) {
	return check_WP1([&](double s) { return p.at(s); }, [&](double s) { return p.heat(s); }, [&](double a, double b) { return p.mean(a, b); }, p.split(), p.length(), wet_k, dry_k);
}

} // namespace lab::walls
