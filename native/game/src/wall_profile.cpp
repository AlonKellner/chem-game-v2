// A vessel's wall as a profile (GAME_SPEC §6 "The wall", Stage 591)
#include "lab/wall_profile.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace lab::walls {

namespace {

using chem::portable::exp;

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
			pieces_.push_back(Piece{ from, split - from, g.along, exchange, far, g.heat, m });
			left -= split - from;
			from = split;
		}
		pieces_.push_back(Piece{ from, left, g.along, exchange, far, g.heat, m });
		s += g.length;
	}
	ends_.reserve(pieces_.size() + 1);
	for (const Piece &p : pieces_) {
		ends_.push_back(p.from);
	}
	ends_.push_back(s);
	split_ = std::clamp(split, 0.0, s);
	if (pieces_.empty()) {
		return;
	}
	// from the brim down: each junction's heat up the glass against its temperature, F = Y T + Z (the brim's F 0)
	const size_t n = pieces_.size();
	std::vector<double> y(n + 1, 0.0), z(n + 1, 0.0); // at each piece's foot (i) and the brim (n)
	for (size_t i = n; i-- > 0;) {
		const Piece &p = pieces_[i];
		const double top_y = y[i + 1], top_z = z[i + 1] + top_y * p.far; // (in theta = T - T_far)
		const double t = tanh_over_m(p.m, p.length), c = sech(p.m * p.length);
		const double k = p.along > 0.0 ? p.along : 1e-300;
		const double under = 1.0 + top_y * t / k;
		y[i] = (top_y + p.exchange * t) / under;
		z[i] = top_z * c / under - y[i] * p.far;
	}
	// then up from the foot, each piece's ends in theta
	double foot = foot_k;
	for (size_t i = 0; i < n; ++i) {
		Piece &p = pieces_[i];
		const double flux = y[i] * foot + z[i];
		p.theta0 = foot - p.far;
		p.flux0 = flux;
		const double top_y = y[i + 1], top_z = z[i + 1] + top_y * p.far;
		const double t = tanh_over_m(p.m, p.length), c = sech(p.m * p.length);
		const double k = p.along > 0.0 ? p.along : 1e-300;
		p.theta1 = (p.theta0 * c - top_z * t / k) / (1.0 + top_y * t / k);
		foot = p.far + p.theta1;
	}
	// each cell's slowest mode, scaled to a mean of one over its heat capacity, and its offset
	// each cell's m over its stretches, by their lengths
	const auto fin_m = [&](double from, double to) {
		double exchange = 0.0, along = 0.0;
		for (const Piece &p : pieces_) {
			const double a = std::max(from, p.from), b = std::min(to, p.from + p.length);
			if (b > a) {
				exchange += p.exchange * (b - a);
				along += p.along * (b - a);
			}
		}
		return along > 0.0 && exchange > 0.0 ? std::sqrt(exchange / along) : 0.0;
	};
	wet_ = Mode{ 0.0, split_, fin_m(0.0, split_), 1.0, 0.0, false };
	dry_ = Mode{ split_, s, fin_m(split_, s), 1.0, 0.0, true };
	for (Mode *w : { &wet_, &dry_ }) {
		const double one = mode_integral(*w, w->from, w->to, true);
		double capacity = 0.0;
		for (size_t i = 0; i < n; ++i) {
			const double a = std::max(pieces_[i].from, w->from), b = std::min(pieces_[i].from + pieces_[i].length, w->to);
			capacity += b > a ? pieces_[i].heat * (b - a) : 0.0;
		}
		w->scale = one > 0.0 ? capacity / one : 0.0;
		const double target = w == &wet_ ? wet_k : dry_k;
		w->offset = capacity > 0.0 && w->scale > 0.0 ? target - steady_integral(w->from, w->to, true) / capacity : 0.0;
	}
}

const Profile::Piece &Profile::piece(double s, size_t *index) const {
	const auto it = std::upper_bound(ends_.begin(), ends_.end() - 1, s);
	const size_t i = it == ends_.begin() ? 0 : std::min(static_cast<size_t>(it - ends_.begin()) - 1, pieces_.size() - 1);
	if (index != nullptr) {
		*index = i;
	}
	return pieces_[i];
}

double Profile::steady(double s) const {
	if (pieces_.empty()) {
		return 0.0;
	}
	const Piece &p = piece(s);
	const double x = std::clamp(s - p.from, 0.0, p.length), ml = p.m * p.length;
	const double k = p.along > 0.0 ? p.along : 1e-300;
	if (ml < 1.0) {
		const double ch = 1.0 + p.m * p.m * chm(p.m, x);
		return p.far + p.theta0 * ch - p.flux0 / k * shm(p.m, x);
	}
	// as two decaying waves, one from either end: nothing grows past what a double holds
	const double e = exp(-ml), det = 1.0 - e * e;
	const double a = (p.theta0 - p.theta1 * e) / det, b = (p.theta1 - p.theta0 * e) / det;
	return p.far + a * exp(-p.m * x) + b * exp(-p.m * (p.length - x));
}

namespace {

// (cosh(m c) - cosh(m u)) / (m^2 cosh(m c)) for |u| <= c, and its antiderivative in u: exact as m c goes to nought
// (the parabola (c^2 - u^2) / 2), and with nothing growing past what a double holds as it grows
double fin_shape(double m, double c, double u) {
	const double y = m * c;
	if (y < 1e-2) {
		const double u2 = u * u, c2 = c * c;
		return (c2 - u2) / 2.0 + m * m * ((c2 * c2 - u2 * u2) / 24.0 - c2 * (c2 - u2) / 4.0);
	}
	const double a = std::fabs(u);
	const double ratio = (exp(m * (a - c)) + exp(-m * (a + c))) / (1.0 + exp(-2.0 * y));
	return (1.0 - ratio) / (m * m);
}
double fin_integral(double m, double c, double u) {
	const double y = m * c;
	if (y < 1e-2) {
		const double c2 = c * c, u2 = u * u;
		return (c2 * u - u * u2 / 3.0) / 2.0 + m * m * ((c2 * c2 * u - u2 * u2 * u / 5.0) / 24.0 - c2 * (c2 * u - u * u2 / 3.0) / 4.0);
	}
	const double ratio = (exp(m * (u - c)) - exp(-m * (u + c))) / (1.0 + exp(-2.0 * y)); // sinh(m u) / cosh(m c)
	return (u - ratio / m) / (m * m);
}

} // namespace

double Profile::Mode::at(double s) const {
	if (!(to > from) || s < from || s > to) {
		return 0.0;
	}
	const double l = to - from, x = s - from;
	return scale * (free_top ? fin_shape(m, l, l - x) : fin_shape(m, l / 2.0, x - l / 2.0));
}

double Profile::Mode::integral(double a, double b) const {
	a = std::max(a, from);
	b = std::min(b, to);
	if (!(b > a)) {
		return 0.0;
	}
	const double l = to - from;
	if (free_top) {
		return scale * (fin_integral(m, l, l - (a - from)) - fin_integral(m, l, l - (b - from)));
	}
	return scale * (fin_integral(m, l / 2.0, b - from - l / 2.0) - fin_integral(m, l / 2.0, a - from - l / 2.0));
}

double Profile::at(double s) const {
	const Mode &w = s < split_ ? wet_ : dry_;
	return steady(s) + w.offset * w.at(s);
}

double Profile::piece_integral(const Piece &p, double x0, double x1) const {
	const double ml = p.m * p.length;
	const double k = p.along > 0.0 ? p.along : 1e-300;
	double theta = 0.0;
	if (ml < 1.0) {
		theta = p.theta0 * (shm(p.m, x1) - shm(p.m, x0)) - p.flux0 / k * (chm(p.m, x1) - chm(p.m, x0));
	} else {
		const double e = exp(-ml), det = 1.0 - e * e;
		const double a = (p.theta0 - p.theta1 * e) / det, b = (p.theta1 - p.theta0 * e) / det;
		theta = (a * (exp(-p.m * x0) - exp(-p.m * x1)) + b * (exp(-p.m * (p.length - x1)) - exp(-p.m * (p.length - x0)))) / p.m;
	}
	return theta + p.far * (x1 - x0);
}

double Profile::steady_integral(double from, double to, bool weighted) const {
	double sum = 0.0;
	for (const Piece &p : pieces_) {
		const double a = std::max(from, p.from), b = std::min(to, p.from + p.length);
		if (b > a) {
			sum += (weighted ? p.heat : 1.0) * piece_integral(p, a - p.from, b - p.from);
		}
	}
	return sum;
}

double Profile::mode_integral(const Mode &w, double from, double to, bool weighted) const {
	double sum = 0.0;
	for (const Piece &p : pieces_) {
		const double a = std::max(from, p.from), b = std::min(to, p.from + p.length);
		if (b > a) {
			sum += (weighted ? p.heat : 1.0) * w.integral(a, b);
		}
	}
	return sum;
}

double Profile::integral(double from, double to) const {
	return steady_integral(from, to, false) + wet_.offset * mode_integral(wet_, from, to, false) + dry_.offset * mode_integral(dry_, from, to, false);
}

double Profile::mean(double from, double to) const {
	double capacity = 0.0;
	for (const Piece &p : pieces_) {
		const double a = std::max(from, p.from), b = std::min(to, p.from + p.length);
		capacity += b > a ? p.heat * (b - a) : 0.0;
	}
	if (!(capacity > 0.0)) {
		return at(from);
	}
	return (steady_integral(from, to, true) + wet_.offset * mode_integral(wet_, from, to, true) + dry_.offset * mode_integral(dry_, from, to, true)) / capacity;
}

double Profile::steady_mean(double from, double to) const {
	double capacity = 0.0;
	for (const Piece &p : pieces_) {
		const double a = std::max(from, p.from), b = std::min(to, p.from + p.length);
		capacity += b > a ? p.heat * (b - a) : 0.0;
	}
	return capacity > 0.0 ? steady_integral(from, to, true) / capacity : steady(from);
}

double Profile::steady_heat(double s) const {
	if (pieces_.empty()) {
		return 0.0;
	}
	size_t i = 0;
	const Piece &p = piece(s, &i);
	const double x = std::clamp(s - p.from, 0.0, p.length), ml = p.m * p.length;
	if (ml < 1.0) {
		// F = -K theta', theta = theta0 cosh(m x) - F0/K sinh(m x)/m
		const double sh = p.m * p.m * shm(p.m, x);
		const double ch = 1.0 + p.m * p.m * chm(p.m, x);
		return -p.along * p.theta0 * sh + p.flux0 * ch;
	}
	const double e = exp(-ml), det = 1.0 - e * e;
	const double a = (p.theta0 - p.theta1 * e) / det, b = (p.theta1 - p.theta0 * e) / det;
	return -p.along * p.m * (-a * exp(-p.m * x) + b * exp(-p.m * (p.length - x)));
}

} // namespace lab::walls
